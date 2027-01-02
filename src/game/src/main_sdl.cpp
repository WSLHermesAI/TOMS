// main_sdl.cpp -- toms_game: the shipped game (SDL3 window + bgfx). No Qt here.
// One source for both targets:
//   desktop  a normal while-loop around appFrame()
//   web      (Emscripten) the browser drives appFrame() through requestAnimationFrame; bgfx runs on
//            WebGPU (only: docs/engine/27 §5); saves persist in IndexedDB (IDBFS at /save); page options come from the URL.
//
// Options (desktop: command line; web: URL query, e.g. toms_game.html?stage=stage03&keys=enter@60):
//   --renderer=auto|d3d11|d3d12|vulkan|opengl   pick the bgfx backend (desktop; default: auto)
//   --assets=<dir>        the TOMS assets folder (default: env ASSET_DIR, else ../assets of the repo)
//   --stage=<id>          first stage to load (default stage01)
//   --no-vsync            uncapped frame rate (desktop)
//   --stats               bgfx's on-screen stats overlay
//   --sprite-path=<p>     how the sprite batch makes its vertices: auto (default: instancing, else compute,
//                         else cpu) | instancing | compute | cpu (bgfx_renderer.h); --no-instancing = cpu
//   --fps                 start with the F3 performance line on (FPS, backend, GPU / CPU sprite path)
//   --fx-gpu-threshold=N  particle emitters above N particles run on the GPU (0 = never); this run only,
//                         the saved setting (particleGpuThreshold: desktop 5000, phones 3000) is unchanged
//   --title-scene=<f|none|ocean> the 3D scene behind the title: a .glb / .gltf, none, or the sea (default on the desktop and the
//                         web: in turns at each start, the sea first, then assets/media/models/VirtualCity.glb; with --frames
//                         or --fixed-dt, and on Android, always that model; docs/engine/08_GLTF.md §3)
//   --battle-3d=<on|off>  the battle on its 3D stage (battle.json "stages3d", docs/gameplay/21): on in normal play on the
//                         desktop and the web, off in scripted runs (--frames / --fixed-dt) and on Android unless on
//   --battle-3d-wait=<on|off>  wait for the 3D stage to load before going on (default: on in scripted runs; off = as in
//                         normal play, loaded in the background)
//   --frames=<n>          quit after n frames (automated tests; desktop)
//   --screenshot=<png>    save the last frame to a PNG (with --frames; desktop). The window stays hidden.
//   --record=<folder>     save frames as <folder>/frame_00000.png, ... (desktop; the window stays hidden): every frame
//                         from --record-from=<n> (default 0), or every --record-step=<n>th; with --frames and
//                         --fixed-dt, a clip or a battle as pictures, merged by tools/frames_to_gif.py
//   --keys=<k@f,...>      press key k at frame f, e.g. enter@30,enter@60 (automated tests)
//   --clicks=<x:y@f,...>  left-click at design point (x,y) (1024x768 space) at frame f (tests)
//   --drag=<x0:y0:x1:y1:n@f,...> press at (x0,y0) at frame f, move to (x1,y1) over n frames, let go (tests);
//                               "o:cx:cy:r:turns:n@f" goes round a circle instead (turns < 0: anticlockwise)
//   --wheel=<x:y:d@f,...> turn the mouse wheel by d at design point (x,y) at frame f (tests)
//   --tilt=<deg@f,...>    a phone tilted so many degrees to its right from frame f on (tests; docs/gameplay/50 section 2.3)
//   --fixed-dt=<ms>       every frame advances exactly this long, so a scripted run is identical
//                         every time (screenshot smoke tests, tests/CMakeLists.txt)
//   --anim=<file>#<clip>  play one clip of an .anim file over the screen (anim_clip.h; tests)
//   --ui-scale=<x>        the small-screen UI scale (the web build uses 1.5 on phones), to test it on desktop
//   --phone               play as a phone: Settings > Graphics' "Auto" is the phone's (720 3D, simple light and fog, one
//                         stair light; docs/engine/27), to test it on desktop
//   --battle-tuning=default  the battle bars' built-in values instead of data/battle.json (tests: smoke.battle)
//   --perf-dump=on|off|exit  the performance checker's dump when slower than 30 fps for a whole second (log/perf_dumps/; F4 shows
//                         it live; docs/engine/25). Default: on, off in scripted runs (--frames / --fixed-dt)
//   --battle-log          each battle event (hits, falls, the target, the win) as a line on stderr
//   --window=<W>x<H>      the window's size (default 1280x720; e.g. 540x1200 to see the portrait layout on desktop)
//   --resize=<frame>:<W>x<H>  resize the window at that frame (tests: the layout switches while the game runs)
//   --design=<W>x<H>      a fixed design canvas, letterboxed (canvas.h). "default": the default canvas, which the screenshot tests pin
//                         and --scenario-test uses. Without it the canvas follows the window's shape, landscape or portrait
//   --fx=<file>#<effect>  play one particle effect of a .particle file over the screen (particle_fx.h)
//   --mesh-test=<sprite>  draw that game-atlas sprite as a waving triangle mesh beside the plain sprite (IRenderer::drawMesh)
//   --anim-crowd=<N>      with --anim: the clip N times in a grid, each its own AnimPlayer (a benchmark)
//   --bench               every 120 frames, the average frame CPU time, the clips' draw time and the draw calls (stderr)
//   --character=<sprite>  with --anim: play a character clip (body / hand nodes) as this character (fitCharacter)
//   --held=<file.anim>    with --anim: draw that file's clip of the same name at the character clip's hand (CharacterRig)
//   --hot-reload          read changed art, clips and effects again while playing (on by default in debug builds)
//   --cloud=<json>        the cloud saves with these rules instead of data/cloud.json's, in a scripted run too (a fake server; docs/gameplay/59 §6)
//   --skip-start-story    New Game goes straight to stage 1, skipping the weapon master (docs/gameplay/07 phase 3; the screenshot tests)
//   --give=<id,...>       when the title first closes, hand the player these items (data/items.json ids;
//                         gear is owned, not worn), gold:<n>, exp:<n>, points:<n> -- tests of the player menu (tests/CMakeLists.txt)
//   --stair-lock=<floor>:<event>  lock that floor's first stair up until the event is finished (locked stairs, Q7)
//   --events-done=<id,...>        when the title first closes, finish these events as the player would (tests)
//   --goto=<floor>                when the title first closes, go to that floor (e.g. F04; tests)
//   --stream-test=<folder>        play as the web build: the core only, the other files "downloaded" from <folder> (made by
//                                 tools/web/file_plan.py), slowly, so the boxes show; a file read before it was asked for
//                                 is an error: exit code 4 (docs/engine/26_WEB_DOWNLOAD_ON_DEMAND.md §6.2)
//   --stream-speed=<MB/s>         how fast --stream-test "downloads" (default 2; 50 or more: no wait per file)
//   --stream-astc=off             --stream-test as a device without ASTC (bgfx's emulated ASTC not offered)
//   --scenario=<folder|file>      start straight in one scene from a scenario file (docs/gameplay/08_TEST_SCENARIOS.md;
//                                 a folder means its scenario.json). Nothing is saved.
//   --arena=<enemy,...>[:<weapon>]  the weapon test arena: fight these enemies in turn, again and again, with this
//                                 weapon (an items.json id; none = unarmed). No rewards, nothing saved (docs/gameplay/08)
//   --leak-trace=<n,m,...>        Windows Debug builds: add the call stacks of heap allocations n, m (the {n} of
//                                 toms_leaks.log entries) to the report (docs/engine/15_LEAK_CHECK.md)
//   --leak-break=<n>              Windows Debug builds: stop in the debugger at heap allocation n
//   --show-window                 a scripted run (--scenario-test, --frames, --fixed-dt, --record...) is hidden; this shows it
//   --scenario-test               also run the scenario's "test" frames and keys, then exit 3 when the scene it
//                                 expects is not showing (ctest scenario.*)
#include "main_sdl/app.h"

#include "crash_report.h"   // Windows: a crash's call stack into the log (a hidden run's run.log)
#include "Audio.h"          // jsPageAway
#include "game.h"
#include "job_system.h"
#include "leak_check.h"     // Windows Debug builds: what is still allocated at exit (docs/engine/15)
#include "object.h"
#include "singletons.h"     // f_ReleaseSingletons() at the end of main
#if defined(__ANDROID__)
#  include <android/log.h>
#  include <unistd.h>
#  include <thread>
#else
#  define SDL_MAIN_HANDLED   // keep our own main(); SDL_SetMainReady() (app_start.cpp) tells SDL
#endif                       // Android: SDL_main.h renames main() to SDL_main, which SDLActivity calls
#include <SDL3/SDL_main.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#endif

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace toms::next;

namespace {

sApp* g_pApp = nullptr;

#ifdef __EMSCRIPTEN__
// ?stage=stage03&keys=enter@60&stats -> {"--stage=stage03", "--keys=enter@60", "--stats"}
std::vector<std::string> f_UrlArgs() {
    char* l_pszQ = (char*)EM_ASM_PTR({
        // No regex here: EM_ASM turns this into a C string, so backslash escapes would be lost.
        var s = (typeof location !== 'undefined' && location.search) ? location.search.substring(1) : '';
        return stringToNewUTF8(s);
    });
    std::string l_strQuery = l_pszQ ? l_pszQ : "";
    free(l_pszQ);
    std::vector<std::string> l_vOut;
    size_t l_nPos = 0;
    while (l_nPos < l_strQuery.size()) {
        size_t l_nAmp = l_strQuery.find('&', l_nPos);
        std::string l_strKv = l_strQuery.substr(l_nPos, l_nAmp == std::string::npos ? std::string::npos : l_nAmp - l_nPos);
        if (!l_strKv.empty()) l_vOut.push_back("--" + l_strKv);
        if (l_nAmp == std::string::npos) break;
        l_nPos = l_nAmp + 1;
    }
    return l_vOut;
}
#endif

#ifdef __EMSCRIPTEN__
void f_WebFrame(void*) {
    if (!g_pApp) return;
    // Settings > Graphics > Frame rate: the browser calls at the screen's rate; a frame due later is skipped (1.5 ms early
    // counts: the screen's beats are not exact). 30 on a 60 Hz phone: every other call.
    static double l_dNextMs = 0.0;
    if (const int l_iFps = f_FrameRateCap(*g_pApp); l_iFps > 0) {
        const double l_dNow = emscripten_get_now(), l_dStep = 1000.0 / (double)l_iFps;
        if (l_dNow + 1.5 < l_dNextMs) return;
        l_dNextMs = (l_dNow - l_dNextMs > l_dStep) ? l_dNow + l_dStep : l_dNextMs + l_dStep;
    }
    f_AppFrame(*g_pApp);
}
#endif

}  // namespace

#ifdef __EMSCRIPTEN__
// ---- JavaScript hooks (called from shell.html with Module.ccall) ----
extern "C" {
// IDBFS finished loading /save: re-read the save slots so the title's Continue list is right.
// The page is being hidden or closed (pagehide / visibilitychange below): write the run now; the save code then
// starts its IndexedDB flush.
EMSCRIPTEN_KEEPALIVE void jsFlushSave() {
    if (g_pApp)
        if (::cGame* l_pG = g_pApp->m_oSession.f_Game()) l_pG->f_FlushSave();
}

// The page is hidden or lost the focus (another tab or app, the phone's home screen): silent at once, since a hidden page
// draws no more frames. The next frame drawn once it is back turns the sound on (app_frame.cpp f_MuteInBackground).
EMSCRIPTEN_KEEPALIVE void jsPageAway() { sAudio::f_SetBackgroundMuted(true); }

// IDBFS finished loading /dlcache too: the downloaded files kept from an earlier visit count (docs/engine/26 §4.1).
EMSCRIPTEN_KEEPALIVE void jsDownloadsReady() {
    if (g_pApp) g_pApp->m_oSession.f_DownloadsCacheReady();
}

EMSCRIPTEN_KEEPALIVE void jsRefreshSlots() {
    if (g_pApp && g_pApp->m_oSession.f_Game()) g_pApp->m_oSession.f_Game()->f_RefreshSlots();
}
// Opens (or closes) the player menu's Items tab -- for page tests; the page itself has no buttons.
EMSCRIPTEN_KEEPALIVE void jsInventory() {
    if (g_pApp && g_pApp->m_oSession.f_Game()) g_pApp->m_oSession.f_Game()->f_ToggleInventory();
}
// For page tests: frames drawn so far and whether the title screen is up.
EMSCRIPTEN_KEEPALIVE int jsFrameCount() { return g_pApp ? g_pApp->m_iFrameNo : 0; }
// Job-system worker threads (0 in the single-threaded build, see docs/engine/02_THREADS.md).
EMSCRIPTEN_KEEPALIVE int jsWorkerCount() { return toms::cJobSystem::f_Workers(); }
EMSCRIPTEN_KEEPALIVE int jsTitleOpen() {
    return (g_pApp && g_pApp->m_oSession.f_Game() && g_pApp->m_oSession.f_Game()->f_TitleOpen()) ? 1 : 0;
}
}
#endif

#if defined(__ANDROID__)
// On Android stderr goes nowhere, but much of the game reports with fprintf(stderr) ("[jobs] ...",
// "[rmlui] ..."): pipe it into logcat, one entry per line, tag "toms". (The logger's own lines reach
// logcat directly, log.h; they go to stdout, which is left alone so nothing is logged twice.)
static void f_PipeStderrToLogcat() {
    static int l_arrFds[2];
    if (pipe(l_arrFds) != 0) return;
    setvbuf(stderr, nullptr, _IONBF, 0);
    dup2(l_arrFds[1], STDERR_FILENO);
    std::thread([] {
        char l_pszBuf[512];
        std::string l_strLine;
        ssize_t l_iN;
        while ((l_iN = read(l_arrFds[0], l_pszBuf, sizeof l_pszBuf)) > 0) {
            for (ssize_t l_iI = 0; l_iI < l_iN; l_iI++) {
                if (l_pszBuf[l_iI] != '\n') { l_strLine += l_pszBuf[l_iI]; continue; }
                __android_log_write(ANDROID_LOG_INFO, "toms", l_strLine.c_str());
                l_strLine.clear();
            }
        }
    }).detach();
}
#endif

int main(int l_iArgc, char** l_pArgv) {
#if defined(__ANDROID__)
    f_PipeStderrToLogcat();
#endif
    std::vector<std::string> l_vArgList(l_pArgv + 1, l_pArgv + l_iArgc);
    {   // a hidden or scripted run: a Debug build's failed assert goes to the log, no box waits for a click
        bool l_bQuiet = false;
        for (const std::string& l_strA : l_vArgList)
            for (const char* l_pszQuiet : {"--sim", "--autoplay-quit", "--replay-check", "--scenario-test", "--frames=", "--fixed-dt=", "--screenshot=", "--record=", "--bench"})
                l_bQuiet = l_bQuiet || l_strA.rfind(l_pszQuiet, 0) == 0;   // name-ok (command-line options)
        toms::f_CrashReportInstall(l_bQuiet);
    }
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
    // Windows Debug builds: track every heap block from here; the report is written when the game exits.
    long l_iLeakBreak = 0;
    std::string l_strLeakTrace;
    for (const std::string& l_strA : l_vArgList) {
        if (l_strA.rfind("--leak-break=", 0) == 0) l_iLeakBreak = std::atol(l_strA.c_str() + 13);
        if (l_strA.rfind("--leak-trace=", 0) == 0) l_strLeakTrace = l_strA.substr(13);
    }
    toms::f_LeakCheckBegin(l_iLeakBreak, l_strLeakTrace.c_str());
#endif
#ifdef __EMSCRIPTEN__
    for (auto& l_strS : f_UrlArgs()) l_vArgList.push_back(l_strS);

    // Saves that survive a page reload: the core save code writes /save/*.json and calls
    // Module.__tomsSyncfs(false) after each save (src/game/save/save_slots.cpp). Mount IndexedDB
    // there. Without IndexedDB (private browsing) the mount fails and saves last for the session.
    EM_ASM({
        try {
            try { FS.mkdir('/save'); } catch (e) {}
            FS.mount(IDBFS, {}, '/save');
            // the downloaded files (docs/engine/26 §4.1), kept the same way; one syncfs covers both mounts
            try { FS.mkdir('/dlcache'); FS.mount(IDBFS, {}, '/dlcache'); } catch (e) { console.warn('[TOMS] no download cache', e); }
            Module.__tomsSyncfs = function(load) {
                if (!load && !Module.__tomsLoaded) return;   // nothing is written over the saves before they are read
                try {
                    FS.syncfs(!!load, function(err) {
                        if (load) Module.__tomsLoaded = true;
                        if (load) { try { Module.ccall('jsDownloadsReady', null, [], []); } catch (e) {} }
                        if (err) { console.warn('[TOMS] syncfs', err); return; }
                        if (load) { try { Module.ccall('jsRefreshSlots', null, [], []); } catch (e) {} }
                    });
                } catch (e) { if (load) Module.__tomsLoaded = true; console.warn('[TOMS] syncfs failed', e); }
            };
            Module.__tomsSyncfs(true);
            Module.__tomsRelaunch = function() {   // Settings > Download quality: write IndexedDB, then start again
                try { FS.syncfs(false, function() { location.reload(); }); } catch (e) { location.reload(); }
            };
            var flush = function() { try { Module.ccall('jsFlushSave', null, [], []); } catch (e) {} };
            window.addEventListener('pagehide', flush);
            document.addEventListener('visibilitychange', function() { if (document.visibilityState === 'hidden') flush(); });
        } catch (e) {
            console.warn('[TOMS] IndexedDB unavailable; saves last for this session only', e);
            setTimeout(function() { try { Module.ccall('jsDownloadsReady', null, [], []); } catch (e2) {} }, 0);   // downloads still work, kept for this visit only
        }
    });

    EM_ASM({
        var away = function() { Module.__tomsAway = true; try { Module.ccall('jsPageAway', null, [], []); } catch (e) {} };
        var back = function() { if (!document.hidden) Module.__tomsAway = false; };
        document.addEventListener('visibilitychange', function() { if (document.hidden) away(); else back(); });
        document.addEventListener('freeze', away);
        window.addEventListener('pagehide', away);
        window.addEventListener('blur', away);
        window.addEventListener('focus', back);
        window.addEventListener('pageshow', back);
        window.addEventListener('pointerdown', back, true);   // (these three: a browser that sends no focus)
        window.addEventListener('touchstart', back, true);
        window.addEventListener('keydown', back, true);
    });

    g_pApp = new sApp();
    g_pApp->m_oArgs = f_ParseArgs(l_vArgList);
    if (!f_AppInit(*g_pApp)) return 1;
    emscripten_set_main_loop_arg(f_WebFrame, nullptr, 0, false);   // 0 = the browser's display rate
    return 0;
#else
    int l_iRc = 0;
    {
        sApp l_oApp;
        g_pApp = &l_oApp;
        l_oApp.m_oArgs = f_ParseArgs(l_vArgList);
        if (f_AppInit(l_oApp)) {
            while (f_AppFrame(l_oApp)) {}
        } else {
            l_iRc = 1;
        }
        if (l_iRc == 0) l_iRc = l_oApp.m_iExitCode;
        f_AppShutdown(l_oApp);
        g_pApp = nullptr;
    }
    toms::f_ReleaseSingletons();   // the job system and other singletons, now that the game is gone
    cObject::f_DumpLeaks();   // same leak report as the old executable
    toms::f_LeakCheckEnd();  // Windows Debug: the leak report, written once the statics are destroyed (docs/engine/15)
    return l_iRc;
#endif
}
