// app_start.cpp -- see app.h: the window, bgfx and the game session, started and stopped.
#include "app.h"

#include "bgfx_host.h"
#include "game.h"
#include "job_system.h"
#include "perf.h"
#include "../../core/engine/vfs.h"   // f_VfsInit: APK entries need the AAssetManager
#if defined(__ANDROID__)
#  include <jni.h>
#  include <android/asset_manager_jni.h>
#  include <SDL3/SDL_system.h>      // SDL_GetAndroidJNIEnv / SDL_GetAndroidActivity
#  include <SDL3/SDL_filesystem.h>  // SDL_GetPrefPath (app-private save dir)
#endif
#define SDL_MAIN_NOIMPL   // SDL_SetMainReady only: main() is main_sdl.cpp's
#include <SDL3/SDL_main.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include <cstdio>
#include <cstdlib>
#include <filesystem>

namespace toms::next {

void f_FatalBox(SDL_Window* l_pWindow, const std::string& l_strTitle, const std::string& l_strText) {
    std::fprintf(stderr, "[toms] %s\n%s\n", l_strTitle.c_str(), l_strText.c_str());
#ifdef __EMSCRIPTEN__
    (void)l_pWindow;
    EM_ASM({ if (typeof tomsShowError === 'function') tomsShowError(UTF8ToString($0), UTF8ToString($1)); },
           l_strTitle.c_str(), l_strText.c_str());
#else
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, l_strTitle.c_str(), l_strText.c_str(), l_pWindow);
#endif
}

bool f_AppInit(sApp& l_oApp) {
    const sArgs& l_oArgs = l_oApp.m_oArgs;
    SDL_SetMainReady();
#if defined(__ANDROID__)
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");   // Back arrives as a key (= Esc) instead of closing the app
#endif
#ifdef __EMSCRIPTEN__
    // SDL never pauses the page itself (SDL_Delay, its message box): the build has Asyncify only for WebGPU's start-up
    // (src/game/web/asyncify_only.txt), and a pause in any other function would crash.
    SDL_SetHint(SDL_HINT_EMSCRIPTEN_ASYNCIFY, "0");
#endif
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        f_FatalBox(nullptr, "TOMS: SDL could not start", SDL_GetError());
        return false;
    }
    // Web: no SDL_WINDOW_FILL_DOCUMENT. shell.html sizes the canvas with CSS (full viewport) and SDL
    // follows that; fill-document mode depended on a probe that fails at fractional display scaling
    // (the canvas stayed 1x1) and it also hid the page's own buttons.
    SDL_WindowFlags l_u64Flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
    // A scripted run draws into a hidden window: nothing flashes on the desktop, and nobody closes a test by accident (the
    // owner, 2026-12-24). --show-window shows it; --bench alone shows too (Windows slows hidden windows).
    const bool l_bScripted = !l_oArgs.m_strScreenshot.empty() || !l_oArgs.m_strRecord.empty() || l_oArgs.m_bSim || l_oArgs.m_bReplayCheck ||
                             l_oArgs.m_bScenarioTest || l_oArgs.m_iFrames > 0 || l_oArgs.m_iFixedDtMs > 0;
    if (l_bScripted && !l_oArgs.m_bShowWindow) l_u64Flags |= SDL_WINDOW_HIDDEN;
#else
    const bool l_bScripted = false;
#endif
    if (!l_bScripted && !SDL_InitSubSystem(SDL_INIT_GAMEPAD)) SDL_Log("[gamepad] none can be used: %s", SDL_GetError());   // (a test: its own keys only)
    l_oApp.m_pWindow = SDL_CreateWindow("Tower of the Sorcerer (bgfx)", l_oArgs.m_iWindowW, l_oArgs.m_iWindowH, l_u64Flags);
    if (!l_oApp.m_pWindow) {
        f_FatalBox(nullptr, "TOMS: no window", SDL_GetError());
        return false;
    }

    sBgfxHostConfig l_oCfg;
#if defined(__EMSCRIPTEN__)
    // bgfx's WebGPU backend takes the canvas CSS selector as its "window handle".
    static std::string l_strCanvas;
    const char* l_pszId = SDL_GetStringProperty(SDL_GetWindowProperties(l_oApp.m_pWindow),
                                           SDL_PROP_WINDOW_EMSCRIPTEN_CANVAS_ID_STRING, "#canvas");
    l_strCanvas = (l_pszId && l_pszId[0] == '#') ? l_pszId : std::string("#") + (l_pszId ? l_pszId : "canvas");
    l_oCfg.m_pNativeWindow = (void*)l_strCanvas.c_str();
#elif defined(_WIN32)
    l_oCfg.m_pNativeWindow = SDL_GetPointerProperty(SDL_GetWindowProperties(l_oApp.m_pWindow), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
#elif defined(__ANDROID__)
    // The ANativeWindow of SDLActivity's surface; bgfx makes its EGL (or Vulkan) surface on it.
    l_oCfg.m_pNativeWindow = SDL_GetPointerProperty(SDL_GetWindowProperties(l_oApp.m_pWindow), SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER, nullptr);
#endif
    l_oApp.m_pNativeWindow = l_oCfg.m_pNativeWindow;
    int l_iPw = 0, l_iPh = 0;
    SDL_GetWindowSizeInPixels(l_oApp.m_pWindow, &l_iPw, &l_iPh);
    l_oCfg.m_uWidth = (uint32_t)l_iPw; l_oCfg.m_uHeight = (uint32_t)l_iPh;
    l_oApp.m_iBackW = l_iPw; l_oApp.m_iBackH = l_iPh;
    l_oCfg.m_strRenderer = l_oArgs.m_strRenderer;
    l_oCfg.m_bVsync = l_oArgs.m_bVsync;
    l_oCfg.m_bDebugText = l_oArgs.m_bStats;
    std::string l_strErr;
    if (!f_BgfxHostInit(l_oCfg, l_strErr)) {
        f_FatalBox(l_oApp.m_pWindow, "TOMS: graphics could not start", l_strErr);
        return false;
    }

#if defined(__ANDROID__)
    // Everything the game ships with lives INSIDE the APK, so vfs must have the AAssetManager before the
    // first file is read -- without this every read silently falls back to stdio and finds nothing
    // (a black screen with no assets). SDL3 exposes the JNI environment and the activity, and
    // AAssetManager_fromJava is the NDK's documented way to get the manager from the activity.
    {
        JNIEnv* l_pEnv = (JNIEnv*)SDL_GetAndroidJNIEnv();
        jobject l_pActivity = l_pEnv ? (jobject)SDL_GetAndroidActivity() : nullptr;
        if (l_pEnv && l_pActivity) {
            jclass l_pCls = l_pEnv->GetObjectClass(l_pActivity);
            jmethodID l_pGetAssets = l_pCls ? l_pEnv->GetMethodID(l_pCls, "getAssets", "()Landroid/content/res/AssetManager;") : nullptr;
            jobject l_pAssets = l_pGetAssets ? l_pEnv->CallObjectMethod(l_pActivity, l_pGetAssets) : nullptr;
            // A failed lookup leaves a Java exception pending, and the NEXT JNI call (SDL's own) would
            // then abort the app; clear it so a failure shows up as the log line below instead.
            if (l_pEnv->ExceptionCheck()) { l_pEnv->ExceptionDescribe(); l_pEnv->ExceptionClear(); }
            if (l_pAssets) toms::f_VfsInit(AAssetManager_fromJava(l_pEnv, l_pAssets));
        }
        fprintf(stderr, "[android] vfs assets: %s\n",
                toms::g_pVfsAssetManager ? "ready" : "MISSING -- assets will not load");
        // Saves cannot live beside the binary on Android: app-private storage, via SDL, and tell the
        // save layer through the override defaultSaveDir() reads. Done here, before any save is touched.
        if (char* l_pszPref = SDL_GetPrefPath("WSLHermesAI", "TOMS")) {
            setenv("TOMS_SAVE_DIR", l_pszPref, 1);
            fprintf(stderr, "[android] saves: %s\n", l_pszPref);
            SDL_free(l_pszPref);
        }
    }
#endif
    sSessionOptions l_oOpts;
    l_oOpts.m_strAssetDir = l_oArgs.m_strAssets.empty() ? cGameSession::f_DefaultAssetDir() : l_oArgs.m_strAssets;
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
    // A packaged game (tools\release_windows.cmd) carries its content next to the exe: <exe dir>/assets/media
    // (+ assets/data). That wins over the path baked in at build time, unless --assets / ASSET_DIR
    // say otherwise.
    if (l_oArgs.m_strAssets.empty() && !std::getenv("ASSET_DIR")) {
        if (const char* l_pszBase = SDL_GetBasePath()) {
            const std::string l_strPackaged = std::string(l_pszBase) + "assets/media";
            if (std::filesystem::exists(l_strPackaged + "/sprites")) l_oOpts.m_strAssetDir = l_strPackaged;
        }
    }
#endif
    l_oOpts.m_strStartStage = l_oArgs.m_strStage;
    l_oOpts.m_strPreviewAnim = l_oArgs.m_strAnim;
    l_oOpts.m_strPreviewFx = l_oArgs.m_strFx;
    l_oOpts.m_strPreviewMesh = l_oArgs.m_strMeshTest;
    l_oOpts.m_strPreviewCharacter = l_oArgs.m_strCharacter;
    l_oOpts.m_strPreviewHeld = l_oArgs.m_strHeld;
    l_oOpts.m_iPreviewCrowd = l_oArgs.m_iAnimCrowd;
    l_oOpts.m_strSpritePath = l_oArgs.m_strSpritePath;
    l_oOpts.m_bShowFps = l_oArgs.m_bFps;
#if !defined(NDEBUG) && !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
    l_oOpts.m_bHotReload = true;   // a debug build on a desktop: art edited while playing shows up
#else
    l_oOpts.m_bHotReload = l_oArgs.m_bHotReload;
#endif
    l_oOpts.m_iFxGpuThreshold = l_oArgs.m_iFxGpuThreshold;
    l_oOpts.m_bDefaultBattleTuning = l_oArgs.m_bDefaultBattleTuning;
    l_oOpts.m_bBattleLog = l_oArgs.m_bBattleLog;
    l_oOpts.m_strTitleScene = l_oArgs.m_strTitleScene;
    l_oOpts.m_strStreamTest = l_oArgs.m_strStreamTest;
    l_oOpts.m_dStreamMbPerSec = l_oArgs.m_dStreamMbPerSec;
    l_oOpts.m_bStreamAstc = l_oArgs.m_bStreamAstc;
    l_oOpts.m_bNoDraw = (l_oArgs.m_bSim && !l_oArgs.m_bSimDraw) || l_oArgs.m_bReplayCheck;   // an offscreen auto-play run: updates only (docs/gameplay/34 §4)
#ifdef __EMSCRIPTEN__
    // the web's title is the sea only (the owner, 2026-11-30, Q151b): the city model is not in the web package
    if (l_oOpts.m_strTitleScene.empty()) l_oOpts.m_strTitleScene = "ocean";
#endif
    l_oOpts.m_bShowVersion = l_oArgs.m_iFixedDtMs == 0;   // a scripted test's picture must not change with each publish
    // The battle on a 3D stage (docs/gameplay/21): the desktop's normal play; a scripted run keeps the painted backdrop
    // (its reference pictures) unless it asks; Android keeps it until the owner asks for it (Q92; the web: on since 2026-11-11).
#if defined(__ANDROID__)
    l_oOpts.m_bBattle3D = l_oArgs.m_strBattle3D == "on";   // Android: the painted backdrop until the owner asks (Q92)
#else   // the desktop and, since 2026-11-11, the browser (the owner: "turn it on")
    l_oOpts.m_bBattle3D = l_oArgs.m_strBattle3D == "on" || (l_oArgs.m_strBattle3D.empty() && l_oArgs.m_iFrames == 0 && l_oArgs.m_iFixedDtMs == 0);
#endif
    // The 3D hero and monsters (docs/engine/29 §4): the same rule. Android does not carry their files yet: only when asked.
#if defined(__ANDROID__)
    l_oOpts.m_bActors3D = l_oArgs.m_strActors3D == "on";
#else
    l_oOpts.m_bActors3D = l_oArgs.m_strActors3D == "on" || (l_oArgs.m_strActors3D.empty() && l_oArgs.m_iFrames == 0 && l_oArgs.m_iFixedDtMs == 0);
#endif
    l_oOpts.m_bBattle3DWait = l_oArgs.m_strBattle3DWait == "on" ||
                              (l_oArgs.m_strBattle3DWait.empty() && (l_oArgs.m_iFrames > 0 || l_oArgs.m_iFixedDtMs > 0));   // a scripted run: the same picture every time
#ifndef __ANDROID__
    l_oOpts.m_bTitleSceneInTurns = l_oArgs.m_iFrames == 0 && l_oArgs.m_iFixedDtMs == 0;   // a test draws the same picture every time
#endif
    if (l_oArgs.m_fUiScale > 0.0f) l_oOpts.m_fUiScale = l_oArgs.m_fUiScale;
#if defined(__ANDROID__) || defined(TOMS_IOS)
    l_oOpts.m_bPhone = true;
#else
    l_oOpts.m_bPhone = l_oArgs.m_bPhone;
#endif
    l_oOpts.m_uDesignW = l_oArgs.m_uDesignW;
    l_oOpts.m_uDesignH = l_oArgs.m_uDesignH;
#ifdef __EMSCRIPTEN__
    l_oOpts.m_bEnableDebugUi = true;
    // Small screens (phones): grow the UI objects, keep the game resolution -- same thresholds and
    // factors as the old web entry (emscripten_main.cpp, removed 2026-09-27).
    const int l_iCssW = EM_ASM_INT({ return window.innerWidth; });
    const int l_iCssH = EM_ASM_INT({ return window.innerHeight; });
    if (l_iCssW < 900 || l_iCssH < 560) {
        l_oOpts.m_fUiScale = 1.5f;
        std::fprintf(stderr, "[web] small screen (%dx%d css): pad x1.20, UI x1.50\n", l_iCssW, l_iCssH);
    }
    // A phone or a tablet (Settings > Graphics' defaults, docs/engine/27): a small screen, or a touch screen as the main
    // pointer (a coarse pointer: a finger).
    const bool l_bCoarse = EM_ASM_INT({ return (window.matchMedia && window.matchMedia('(pointer: coarse)').matches) ? 1 : 0; }) != 0;
    l_oOpts.m_bPhone = l_oOpts.m_bPhone || l_bCoarse || l_iCssW < 900 || l_iCssH < 560;
    if (l_oOpts.m_bPhone) std::fprintf(stderr, "[web] a phone or a tablet: its graphics defaults (720 3D)\n");
#endif
    if (!l_oApp.m_oSession.f_Start(l_oOpts, l_strErr)) {
        f_FatalBox(l_oApp.m_pWindow, "TOMS: the game could not start", l_strErr);
        return false;
    }
    toms::perf::cProfiler::f_Get().f_SetAutoDump(l_oArgs.m_strPerfDump == "on" ||
        (l_oArgs.m_strPerfDump.empty() && l_oArgs.m_iFrames == 0 && l_oArgs.m_iFixedDtMs == 0));   // a test's slowness is not a dump
    toms::perf::cProfiler::f_Get().f_SetDumpAtExit(l_oArgs.m_strPerfDump == "exit");   // the last 2 s, when the run ends
    std::printf("TOMS on bgfx (%s). Arrows/WASD or click a tile to move, Enter interacts, I inventory, B store, "
                "Tab stage select, F1 debug, Esc menu.\n", f_BgfxHostRendererName().c_str());
    l_oApp.m_u64LastTicks = SDL_GetTicks();
    return true;
}

void f_AppShutdown(sApp& l_oApp) {
    if (toms::perf::cProfiler::f_Get().f_DumpAtExit()) {
        const std::string l_strPath = toms::perf::cProfiler::f_Get().f_Dump("the run ended (--perf-dump=exit)", 2.0);
        std::fprintf(stderr, "[perf] dumped: %s\n", l_strPath.empty() ? "(could not be written)" : l_strPath.c_str());
    }
    l_oApp.m_oSession.f_Stop();
    toms::cJobSystem::f_Stop();   // join the worker threads before the process exits
    f_BgfxHostShutdown();
    if (l_oApp.m_pWindow) SDL_DestroyWindow(l_oApp.m_pWindow);
    if (l_oApp.m_pGamepad) SDL_CloseGamepad(l_oApp.m_pGamepad);
    l_oApp.m_pGamepad = nullptr;
    SDL_Quit();
}

}  // namespace toms::next
