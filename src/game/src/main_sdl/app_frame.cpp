// app_frame.cpp -- see app.h: one frame of the running program.
#include "app.h"

#include "bgfx_host.h"
#include "bgfx_renderer.h"
#include "downloads.h"   // the stream test's check (--stream-test, docs/engine/26 §6.2)
#include "game.h"
#include "perf.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include <cstdio>
#include <filesystem>

namespace toms::next {

// Settings > Graphics > Frame rate (docs/engine/27): 0 = the screen's (vsync), else at most that many frames a second.
// Never in a scripted run or a benchmark (their frames are counted, not timed).
int f_FrameRateCap(sApp& l_oApp) {
    const sArgs& l_oArgs = l_oApp.m_oArgs;
    if (l_oArgs.m_iFixedDtMs > 0 || l_oArgs.m_iFrames > 0 || l_oArgs.m_bBench) return 0;
    const ::cGame* l_pG = l_oApp.m_oSession.f_Game();
    return l_pG ? l_pG->f_Gfx().m_iFps : 0;
}

#ifndef __EMSCRIPTEN__
// The desktop (and Android): after a frame, wait until the next one is due (a frame late: start counting again).
void f_CapFrameRate(sApp& l_oApp) {
    const int l_iFps = f_FrameRateCap(l_oApp);
    if (l_iFps <= 0) { l_oApp.m_u64NextFrameNs = 0; return; }
    const uint64_t l_u64Step = 1000000000ull / (uint64_t)l_iFps, l_u64Now = SDL_GetTicksNS();
    if (l_oApp.m_u64NextFrameNs > l_u64Now && l_oApp.m_u64NextFrameNs - l_u64Now <= l_u64Step) SDL_DelayPrecise(l_oApp.m_u64NextFrameNs - l_u64Now);
    else l_oApp.m_u64NextFrameNs = l_u64Now;
    l_oApp.m_u64NextFrameNs += l_u64Step;
}
#endif

namespace {

// What the system sent since the last frame. True: the window was closed.
bool f_Events(sApp& l_oApp) {
    sInputState& l_oIn = l_oApp.m_oIn;
    bool l_bQuit = false;
    l_oIn.m_fWheel = 0;
    SDL_Event l_oE;
    while (SDL_PollEvent(&l_oE)) {
        if (l_oE.type == SDL_EVENT_QUIT) {
            l_bQuit = true;
            if (::cGame* l_pG = l_oApp.m_oSession.f_Game()) l_pG->f_FlushSave();   // the autosave's last seconds (docs/gameplay/05)
        }
        // Android (and any mobile OS) suspends the app: stop drawing while backgrounded, and resync the
        // drawable size on return -- a suspended app can come back at a different size, and its GL context
        // may have been lost. These events never fire on desktop, so this is inert there.
        else if (l_oE.type == SDL_EVENT_WILL_ENTER_BACKGROUND) {
            l_oApp.m_bSuspended = true;
            if (::cGame* l_pG = l_oApp.m_oSession.f_Game()) l_pG->f_FlushSave();   // Android may end a backgrounded app without notice
        }
        else if (l_oE.type == SDL_EVENT_DID_ENTER_FOREGROUND) {
            l_oApp.m_bSuspended = false;      // the per-frame drawable-size compare handles the rest
            l_oApp.m_bResumed = true;
        }
        else if (l_oE.type == SDL_EVENT_MOUSE_WHEEL) l_oIn.m_fWheel += l_oE.wheel.y;
        else if (l_oE.type == SDL_EVENT_KEY_DOWN && l_oE.key.scancode < SDL_SCANCODE_COUNT) l_oApp.m_arrPressedKeys[l_oE.key.scancode] = true;
        else if (l_oE.type == SDL_EVENT_MOUSE_BUTTON_DOWN && l_oE.button.button == SDL_BUTTON_LEFT) l_oApp.m_bPressedLeft = true;
    }
    return l_bQuit;
}

void f_MuteInBackground(sApp& l_oApp) {
    const sArgs& l_oArgs = l_oApp.m_oArgs;
    {   // A project rule (CLAUDE.md): nothing is heard from a run in the background, or from a scripted run.
        const SDL_WindowFlags l_u64Window = SDL_GetWindowFlags(l_oApp.m_pWindow);
        bool l_bBackground = l_oApp.m_bSuspended || (l_u64Window & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED | SDL_WINDOW_OCCLUDED)) != 0 ||
                             l_oArgs.m_iFixedDtMs > 0 || l_oArgs.m_iFrames > 0 || l_oArgs.m_bScenarioTest || l_oArgs.m_bBench ||
                             l_oArgs.m_bSim || l_oArgs.m_bReplayCheck || l_oArgs.m_bAutoplayQuit;   // (an auto-play run, a replay's check: scripted too)
#ifdef __EMSCRIPTEN__
        l_bBackground = l_bBackground || EM_ASM_INT({ return document.hidden || Module.__tomsAway ? 1 : 0; }) != 0;   // (main_sdl.cpp: jsPageAway)
#endif
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
        l_bBackground = l_bBackground || (l_u64Window & SDL_WINDOW_INPUT_FOCUS) == 0;   // alt-tabbed away (a page or a phone: the flags above)
#endif
        sAudio::f_SetBackgroundMuted(l_bBackground);
    }
}

// Fullscreen is the host's: the player menu's System tab shows the row and asks; this switches.
// Web: the page does it (shell.html's tomsToggleFullscreen), inside the click's user activation.
// Android: always full screen, so the row is hidden.
// True: the run ends (the desktop's relaunch).
bool f_WindowRequests(sApp& l_oApp) {
    bool l_bQuit = false;
    if (::cGame* l_pGame = l_oApp.m_oSession.f_Game()) {
#if defined(__EMSCRIPTEN__)
        const bool l_bFsOn = EM_ASM_INT({ return document.fullscreenElement || document.webkitFullscreenElement ? 1 : 0; }) != 0;
        l_pGame->f_SetFullscreenState(true, l_bFsOn);
        if (l_pGame->f_TakeFullscreenRequest()) EM_ASM({ if (window.tomsToggleFullscreen) window.tomsToggleFullscreen(); });
        // Settings > Download quality (docs/engine/32 §7): the settings and the run are written; once IndexedDB has
        // them, the page loads again and downloads in the new format
        if (l_pGame->f_TakeRelaunchRequest()) EM_ASM({ if (Module.__tomsRelaunch) Module.__tomsRelaunch(); else location.reload(); });
#elif defined(__ANDROID__)
        l_pGame->f_SetFullscreenState(false, true);
        l_pGame->f_TakeFullscreenRequest();
#else
        const bool l_bFsOn = (SDL_GetWindowFlags(l_oApp.m_pWindow) & SDL_WINDOW_FULLSCREEN) != 0;
        l_pGame->f_SetFullscreenState(true, l_bFsOn);
        if (l_pGame->f_TakeFullscreenRequest()) SDL_SetWindowFullscreen(l_oApp.m_pWindow, !l_bFsOn);
        // Settings > Download quality, only offered with --stream-test: the desktop cannot reload itself, so it ends;
        // the next run starts with the saved format (docs/engine/26 §4.6)
        if (l_pGame->f_TakeRelaunchRequest()) {
            std::fprintf(stderr, "[download] relaunch asked: the desktop run ends (start it again for the new format)\n");
            l_bQuit = true;
        }
#endif
    }
    return l_bQuit;
}

// --screenshot, --record
void f_Capture(sApp& l_oApp) {
    const sArgs& l_oArgs = l_oApp.m_oArgs;
    if (l_oArgs.m_iFrames > 0 && !l_oArgs.m_strScreenshot.empty() && l_oApp.m_iFrameNo == l_oArgs.m_iFrames)
        l_oApp.m_oSession.f_Renderer()->f_SavePNG(l_oArgs.m_strScreenshot);
    if (!l_oArgs.m_strRecord.empty() && l_oApp.m_iFrameNo >= l_oArgs.m_iRecordFrom && (l_oApp.m_iFrameNo - l_oArgs.m_iRecordFrom) % l_oArgs.m_iRecordStep == 0 &&
        (l_oArgs.m_iFrames <= 0 || l_oApp.m_iFrameNo <= l_oArgs.m_iFrames)) {
        static int l_iRecorded = 0;
        if (l_iRecorded == 0) std::filesystem::create_directories(l_oArgs.m_strRecord);
        char l_pszName[32];
        std::snprintf(l_pszName, sizeof l_pszName, "/frame_%05d.png", l_iRecorded++);
        l_oApp.m_oSession.f_Renderer()->f_SavePNG(l_oArgs.m_strRecord + l_pszName);
    }
}

// --bench
void f_Bench(sApp& l_oApp, uint64_t l_u64BenchT0) {
    const sArgs& l_oArgs = l_oApp.m_oArgs;
    if (l_oArgs.m_bBench && l_oApp.m_oSession.f_Renderer()) {   // every 120 frames: the averages (stderr)
        static double l_dSumFrame = 0, l_dSumAnim = 0, l_dSumCalls = 0, l_dSumGpu = 0, l_dSumTris = 0, l_dSumDraws = 0;
        static int l_iCount = 0;
        l_dSumFrame += double(SDL_GetPerformanceCounter() - l_u64BenchT0) * 1000.0 / double(SDL_GetPerformanceFrequency());
        l_dSumAnim += l_oApp.m_oSession.f_Game() ? l_oApp.m_oSession.f_Game()->f_PreviewDrawMs() : 0.0;
        l_dSumCalls += l_oApp.m_oSession.f_Renderer()->f_LastDrawCalls();
        l_dSumGpu += f_BgfxHostGpuMs();
        { sBgfxFrameStats l_oFs; f_BgfxHostFrameStats(l_oFs); l_dSumTris += (double)l_oFs.m_u64Triangles; l_dSumDraws += l_oFs.m_uDrawCalls; }   // (the GPU's, every pass)
        if (++l_iCount == 120) {
            std::fprintf(stderr, "[bench] frame (update + draw + bgfx::frame) %.2f ms, clips' draw %.2f ms, draw calls %.0f, GPU %.2f ms, triangles %.0f, bgfx draws %.0f\n",
                         l_dSumFrame / l_iCount, l_dSumAnim / l_iCount, l_dSumCalls / l_iCount, l_dSumGpu / l_iCount, l_dSumTris / l_iCount,
                         l_dSumDraws / l_iCount);
            l_dSumFrame = l_dSumAnim = l_dSumCalls = l_dSumGpu = l_dSumTris = l_dSumDraws = 0;
            l_iCount = 0;
        }
    }
}

// The end of a run: what its test found (the exit code).
void f_EndChecks(sApp& l_oApp) {
    const sArgs& l_oArgs = l_oApp.m_oArgs;
    if (!l_oArgs.m_strStreamTest.empty() && l_oApp.m_iExitCode == 0 && l_oApp.m_oSession.f_Downloads()) {
        // the stream test (docs/engine/26 §6.2): every file read was asked for first, by the file list's needs
        const std::vector<std::string> l_vMissed = l_oApp.m_oSession.f_Downloads()->f_TakeUnlisted();
        for (const std::string& l_strF : l_vMissed) std::fprintf(stderr, "[stream-test] read before it was asked for: %s\n", l_strF.c_str());
        if (!l_vMissed.empty()) l_oApp.m_iExitCode = 4;
        else std::fprintf(stderr, "[stream-test] every file read had been asked for\n");
    }
    if (l_oArgs.m_bScenarioTest && l_oApp.m_iExitCode == 0 && l_oApp.m_bScenarioStarted && l_oApp.m_oSession.f_Game()) {
        std::string l_strReport;
        if (!l_oApp.m_oSession.f_Game()->f_ScenarioCheck(l_strReport)) l_oApp.m_iExitCode = 3;
        std::fprintf(stderr, "%s\n", l_strReport.c_str());
    }
}

}  // namespace

bool f_AppFrame(sApp& l_oApp) {
    const sArgs& l_oArgs = l_oApp.m_oArgs;
    bool l_bQuit = false;
    if (f_Events(l_oApp)) l_bQuit = true;
    f_MuteInBackground(l_oApp);
#if defined(__ANDROID__)
    // In the background there is no surface to draw on: skip the frame (SDL blocks the loop while the
    // activity is paused anyway). Back in the foreground the surface is NEW, and bgfx must make its
    // EGL surface on it, or every frame fails with EGL_BAD_SURFACE.
    if (l_oApp.m_bSuspended) { SDL_Delay(16); return !l_bQuit; }
    if (void* l_pNwh = SDL_GetPointerProperty(SDL_GetWindowProperties(l_oApp.m_pWindow), SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER, nullptr)) {
        if (l_pNwh != l_oApp.m_pNativeWindow || l_oApp.m_bResumed) {
            int l_iSw = 1, l_iSh = 1;
            SDL_GetWindowSizeInPixels(l_oApp.m_pWindow, &l_iSw, &l_iSh);
            f_BgfxHostSetWindow(l_pNwh, (uint32_t)l_iSw, (uint32_t)l_iSh);
            l_oApp.m_pNativeWindow = l_pNwh;
            l_oApp.m_iBackW = l_iSw; l_oApp.m_iBackH = l_iSh;
            l_oApp.m_bResumed = false;
            l_oApp.m_u64LastTicks = SDL_GetTicks();   // no giant frame time for the time spent away
        }
    }
#endif
    int l_iPw = 1, l_iPh = 1;
    f_AppInput(l_oApp, l_iPw, l_iPh);
    if (f_AppRunOptions(l_oApp)) l_bQuit = true;
    if (f_WindowRequests(l_oApp)) l_bQuit = true;

    const uint64_t l_u64Now = SDL_GetTicks();
    const int l_iDtMs = l_oArgs.m_iFixedDtMs > 0 ? l_oArgs.m_iFixedDtMs : (int)(l_u64Now - l_oApp.m_u64LastTicks);
    l_oApp.m_u64LastTicks = l_u64Now;
    const uint64_t l_u64BenchT0 = SDL_GetPerformanceCounter();
    const bool l_bMore = l_oApp.m_oSession.f_Frame(l_iDtMs, l_oApp.m_oIn, (uint32_t)l_iPw, (uint32_t)l_iPh);
    if (!l_bMore) {
#ifndef __EMSCRIPTEN__
        l_bQuit = true;   // Esc on the title menu; a web page just stays on the title
#endif
    }

    f_Capture(l_oApp);
    const double l_dWorkMs = double(SDL_GetPerformanceCounter() - l_u64BenchT0) * 1000.0 / double(SDL_GetPerformanceFrequency());
    l_oApp.m_oPerfRun.f_BeforePresent();
    { toms::perf::cScope l_oP(toms::perf::section::g_pszFramePresent); f_BgfxHostFrame(); }
    l_oApp.m_oSession.f_EndPerfFrame();   // the frame's numbers to the performance checker (F4; a dump when slow)
    l_oApp.m_oPerfRun.f_Frame(l_oApp.m_oSession.f_Game(), l_dWorkMs, (SDL_GetWindowFlags(l_oApp.m_pWindow) & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN)) != 0);
    f_Bench(l_oApp, l_u64BenchT0);
    ++l_oApp.m_iFrameNo;
    if (l_oArgs.m_iFrames > 0 && l_oApp.m_iFrameNo > l_oArgs.m_iFrames + (l_oArgs.m_strScreenshot.empty() && l_oArgs.m_strRecord.empty() ? 0 : 3)) l_bQuit = true;
    if (l_bQuit) f_EndChecks(l_oApp);
#ifndef __EMSCRIPTEN__
    if (!l_bQuit) f_CapFrameRate(l_oApp);
#endif
    return !l_bQuit;
}

}  // namespace toms::next
