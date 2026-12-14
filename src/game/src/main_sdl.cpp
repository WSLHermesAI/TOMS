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
//   --design=<W>x<H>      a fixed design canvas, letterboxed (canvas.h; the screenshot tests pin 1024x768). Without it
//                         the canvas follows the window's shape, landscape or portrait
//   --fx=<file>#<effect>  play one particle effect of a .particle file over the screen (particle_fx.h)
//   --mesh-test=<sprite>  draw that game-atlas sprite as a waving triangle mesh beside the plain sprite (IRenderer::drawMesh)
//   --anim-crowd=<N>      with --anim: the clip N times in a grid, each its own AnimPlayer (a benchmark)
//   --bench               every 120 frames, the average frame CPU time, the clips' draw time and the draw calls (stderr)
//   --character=<sprite>  with --anim: play a character clip (body / hand nodes) as this character (fitCharacter)
//   --held=<file.anim>    with --anim: draw that file's clip of the same name at the character clip's hand (CharacterRig)
//   --hot-reload          read changed art, clips and effects again while playing (on by default in debug builds)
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
//   --scenario-test               also run the scenario's "test" frames and keys, then exit 3 when the scene it
//                                 expects is not showing (ctest scenario.*)
#include "perf.h"   // toms::perf: the performance checker (F4)
#include "field_keys.h"    // toms::field: every data field by its constant
#include "bgfx_host.h"
#include "bgfx_renderer.h"
#include "../../core/engine/vfs.h"   // toms::vfsInit: APK entries need the AAssetManager
#if defined(__ANDROID__)
#  include <jni.h>
#  include <android/asset_manager_jni.h>
#  include <SDL3/SDL_system.h>      // SDL_GetAndroidJNIEnv / SDL_GetAndroidActivity
#  include <SDL3/SDL_filesystem.h>  // SDL_GetPrefPath (app-private save dir)
#  include <android/log.h>
#  include <unistd.h>
#  include <thread>
#endif
#include "game_session.h"
#include "downloads.h"   // the stream test's check (--stream-test, docs/engine/26 §6.2)
#include "leak_check.h"
#include "crash_report.h"   // Windows: a crash's call stack into the log (a hidden run's run.log)
#include "singletons.h"    // releaseSingletons() at the end of main    // Windows Debug builds: what is still allocated at exit (docs/engine/15)
#include "game.h"
#include "job_system.h"
#include "object.h"

#if !defined(__ANDROID__)
#define SDL_MAIN_HANDLED        // keep our own main(); SDL_SetMainReady() below tells SDL
#endif                          // Android: SDL_main.h renames main() to SDL_main, which SDLActivity calls
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#endif

#include <algorithm>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace toms::next;

namespace {

struct sArgs {
    std::string m_strRenderer = "auto", m_strAssets, m_strStage = "stage01", m_strScreenshot, m_strAnim, m_strFx, m_strMeshTest, m_strCharacter, m_strHeld;
    int m_iFrames = 0;
    std::string m_strRecord;                // --record=<folder>
    int m_iRecordFrom = 0, m_iRecordStep = 1;   // --record-from=<n>, --record-step=<n>
    int m_iAnimCrowd = 0;                 // --anim-crowd=N
    bool m_bBench = false;                // --bench
    std::string m_strPerfDump;            // --perf-dump=on|off (empty: on, off in scripted runs)
    bool m_bVsync = true, m_bStats = false, m_bFps = false;
    bool m_bHotReload = false;   // --hot-reload
    bool m_bSkipStartStory = false;   // --skip-start-story: New Game goes straight to stage 1 (the screenshot tests)
    std::string m_strSpritePath = "auto";
    int m_iFxGpuThreshold = -1;
    bool m_bDefaultBattleTuning = false;  // --battle-tuning=default
    bool m_bBattleLog = false;            // --battle-log
    std::string m_strTitleScene;            // --title-scene=<file|none|ocean>
    std::string m_strBattle3D;              // --battle-3d=on|off (empty: on in normal play, off in scripted runs)
    std::string m_strBattle3DWait;          // --battle-3d-wait=on|off (empty: on in scripted runs)
    float m_fUiScale = 0.0f;              // --ui-scale=<x>: the phone UI scale on desktop (testing the web build's small-screen layout)
    bool m_bPhone = false;                // --phone: the phone's graphics defaults on desktop (docs/engine/27)
    int m_iWindowW = 1280, m_iWindowH = 720;   // --window=WxH
    int m_iResizeFrame = -1, m_iResizeW = 0, m_iResizeH = 0;   // --resize=frame:WxH
    uint32_t m_uDesignW = 0, m_uDesignH = 0;   // --design=WxH (0: follow the window)
    int m_iFixedDtMs = 0;       // > 0: deterministic frame time (tests)
    struct sPress { eKey m_eKey; int m_iFrame; };
    std::vector<sPress> m_vPresses;
    struct sClick { float m_fX, m_fY; int m_iFrame; };
    std::vector<sClick> m_vClicks;
    struct sWheel { float m_fX, m_fY, m_fDelta; int m_iFrame; };
    struct sDrag { float m_fX0, m_fY0, m_fX1, m_fY1; int m_iFrames, m_iFrame; bool m_bCircle = false; };   // a circle: centre x0,y0, radius x1, turns y1
    std::vector<sDrag> m_vDrags;     // --drag=<x0:y0:x1:y1:frames@f,...>: press, move, let go (tests)
    std::vector<sWheel> m_vWheels;   // --wheel=<x:y:delta@f,...>: the mouse wheel at a design point (tests)
    std::vector<std::string> m_vGive;     // --give=<id,...>
    std::string m_strStairLock;             // --stair-lock=<floor>:<event>
    std::vector<std::string> m_vEventsDone;   // --events-done=<id,...>
    std::string m_strGotoFloor;             // --goto=<floor>: after the title closes, go to that floor (tests)
    std::string m_strStreamTest;            // --stream-test=<folder>: the web's downloads on the desktop (docs/engine/26 §6.2)
    double m_dStreamMbPerSec = 2.0;         // --stream-speed=<MB/s>
    bool m_bStreamAstc = true;              // --stream-astc=off
    std::string m_strScenario;              // --scenario=<folder|file>
    std::string m_strArena;                 // --arena=<enemy,...>[:<weapon>]
    bool m_bScenarioTest = false;         // --scenario-test
    // Auto-play (docs/gameplay/34 §3, §8): --autoplay=<settings.json> plays a new game by itself; --autoplay-out=<folder>
    // gets its result.json and run.txt; --sim runs it hidden and silent, as fast as it goes, and ends when it stops
    // (the Auto-play panel's offscreen runs, auto_launch.h).
    std::string m_strAutoplay, m_strAutoplayOut;
    bool m_bSim = false;
    bool m_bSimDraw = false;     // --sim-draw: an offscreen run that still draws each frame (as before 2026-12-14; to compare)
    bool m_bAutoplayQuit = false;   // --autoplay-quit: a shown auto-play run (the battle editor's "Show the runs") closes at its end
    long long m_llSimSeed = -1;  // --sim-seed=N: the run's seed (the profile's otherwise)
    std::string m_strReplay;     // --replay=<run folder>: the run's record played back, drawn, with its bar (docs/gameplay/34 §6.2);
                                 // --replay alone, or a folder of runs: the list of runs to pick from (§6.5)
    std::vector<int> m_vReplayAtMs;   // --replay-at=<m:ss or h:mm:ss>[,...]: the replay starts with a jump to that moment of the
                                      // run; more, comma-separated: each jump after the one before it ends (to try jumps, §6.7)
    bool m_bReplayCheck = false; // --replay-check: hidden, nothing drawn, the whole record at once; exit 4 when the game went another way
    bool m_bReplayCheckStates = false;   // --replay-check-states: the same from each of the record's saved states in turn (docs/gameplay/34 §6.7)
};

// (f_KeyFromName: game_session.cpp, shared with data/keymap.json)

void f_ParseKeys(const std::string& l_strList, sArgs& l_oA) {
    size_t l_nPos = 0;
    while (l_nPos < l_strList.size()) {
        size_t l_nComma = l_strList.find(',', l_nPos);
        std::string l_strItem = l_strList.substr(l_nPos, l_nComma == std::string::npos ? std::string::npos : l_nComma - l_nPos);
        size_t l_nAt = l_strItem.find('@');
        eKey l_eK;
        if (l_nAt != std::string::npos && f_KeyFromName(l_strItem.substr(0, l_nAt), l_eK))
            l_oA.m_vPresses.push_back({l_eK, std::atoi(l_strItem.c_str() + l_nAt + 1)});
        if (l_nComma == std::string::npos) break;
        l_nPos = l_nComma + 1;
    }
}

void f_ParseClicks(const std::string& l_strList, sArgs& l_oA) {
    size_t l_nPos = 0;
    while (l_nPos < l_strList.size()) {
        size_t l_nComma = l_strList.find(',', l_nPos);
        std::string l_strItem = l_strList.substr(l_nPos, l_nComma == std::string::npos ? std::string::npos : l_nComma - l_nPos);
        float l_fX = 0, l_fY = 0; int l_iF = 0;
        if (std::sscanf(l_strItem.c_str(), "%f:%f@%d", &l_fX, &l_fY, &l_iF) == 3) l_oA.m_vClicks.push_back({l_fX, l_fY, l_iF});
        if (l_nComma == std::string::npos) break;
        l_nPos = l_nComma + 1;
    }
}

void f_ParseDrags(const std::string& l_strList, sArgs& l_oA) {
    size_t l_nPos = 0;
    while (l_nPos < l_strList.size()) {
        size_t l_nComma = l_strList.find(',', l_nPos);
        std::string l_strItem = l_strList.substr(l_nPos, l_nComma == std::string::npos ? std::string::npos : l_nComma - l_nPos);
        sArgs::sDrag l_oD{};
        if (l_strItem.rfind("o:", 0) == 0) {   // "o:cx:cy:r:turns:frames@f": round a circle from its right, turns < 0 anticlockwise
            l_oD.m_bCircle = true;
            if (std::sscanf(l_strItem.c_str() + 2, "%f:%f:%f:%f:%d@%d", &l_oD.m_fX0, &l_oD.m_fY0, &l_oD.m_fX1, &l_oD.m_fY1, &l_oD.m_iFrames, &l_oD.m_iFrame) == 6) l_oA.m_vDrags.push_back(l_oD);
        } else if (std::sscanf(l_strItem.c_str(), "%f:%f:%f:%f:%d@%d", &l_oD.m_fX0, &l_oD.m_fY0, &l_oD.m_fX1, &l_oD.m_fY1, &l_oD.m_iFrames, &l_oD.m_iFrame) == 6) l_oA.m_vDrags.push_back(l_oD);
        if (l_nComma == std::string::npos) break;
        l_nPos = l_nComma + 1;
    }
}

void f_ParseWheels(const std::string& l_strList, sArgs& l_oA) {
    size_t l_nPos = 0;
    while (l_nPos < l_strList.size()) {
        size_t l_nComma = l_strList.find(',', l_nPos);
        std::string l_strItem = l_strList.substr(l_nPos, l_nComma == std::string::npos ? std::string::npos : l_nComma - l_nPos);
        float l_fX = 0, l_fY = 0, l_fD = 0; int l_iF = 0;
        if (std::sscanf(l_strItem.c_str(), "%f:%f:%f@%d", &l_fX, &l_fY, &l_fD, &l_iF) == 4) l_oA.m_vWheels.push_back({l_fX, l_fY, l_fD, l_iF});
        if (l_nComma == std::string::npos) break;
        l_nPos = l_nComma + 1;
    }
}

sArgs f_ParseArgs(const std::vector<std::string>& l_vArgv) {
    sArgs l_oA;
    auto l_fnValue = [](const std::string& l_strArg, const char* l_pszPrefix) -> const char* {
        size_t l_nN = std::strlen(l_pszPrefix);
        return l_strArg.compare(0, l_nN, l_pszPrefix) == 0 ? l_strArg.c_str() + l_nN : nullptr;
    };
    for (const std::string& l_strS : l_vArgv) {
        if (const char* l_pszV = l_fnValue(l_strS, "--renderer="))   l_oA.m_strRenderer = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--assets=")) l_oA.m_strAssets = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--stage="))  l_oA.m_strStage = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--frames=")) l_oA.m_iFrames = std::atoi(l_pszV);
        else if (const char* l_pszV = l_fnValue(l_strS, "--screenshot=")) l_oA.m_strScreenshot = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--record=")) l_oA.m_strRecord = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--record-from=")) l_oA.m_iRecordFrom = std::max(0, std::atoi(l_pszV));
        else if (const char* l_pszV = l_fnValue(l_strS, "--record-step=")) l_oA.m_iRecordStep = std::max(1, std::atoi(l_pszV));
        else if (const char* l_pszV = l_fnValue(l_strS, "--keys=")) f_ParseKeys(l_pszV, l_oA);
        else if (const char* l_pszV = l_fnValue(l_strS, "--clicks=")) f_ParseClicks(l_pszV, l_oA);
        else if (const char* l_pszV = l_fnValue(l_strS, "--wheel=")) f_ParseWheels(l_pszV, l_oA);
        else if (const char* l_pszV = l_fnValue(l_strS, "--drag=")) f_ParseDrags(l_pszV, l_oA);
        else if (const char* l_pszV = l_fnValue(l_strS, "--fixed-dt=")) l_oA.m_iFixedDtMs = std::atoi(l_pszV);
        else if (const char* l_pszV = l_fnValue(l_strS, "--anim=")) l_oA.m_strAnim = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--anim-crowd=")) l_oA.m_iAnimCrowd = std::atoi(l_pszV);
        else if (l_strS == "--bench") l_oA.m_bBench = true;
        else if (const char* l_pszV = l_fnValue(l_strS, "--perf-dump=")) l_oA.m_strPerfDump = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--fx=")) l_oA.m_strFx = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--mesh-test=")) l_oA.m_strMeshTest = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--character=")) l_oA.m_strCharacter = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--held=")) l_oA.m_strHeld = l_pszV;
        else if (l_strS == "--no-vsync") l_oA.m_bVsync = false;
        else if (l_strS == "--stats") l_oA.m_bStats = true;
        else if (l_strS == "--no-instancing") l_oA.m_strSpritePath = "cpu";
        else if (const char* l_pszV = l_fnValue(l_strS, "--sprite-path=")) l_oA.m_strSpritePath = l_pszV;
        else if (l_strS == "--fps") l_oA.m_bFps = true;
        else if (l_strS == "--hot-reload") l_oA.m_bHotReload = true;
        else if (l_strS == "--skip-start-story") l_oA.m_bSkipStartStory = true;
        else if (const char* l_pszV = l_fnValue(l_strS, "--fx-gpu-threshold=")) l_oA.m_iFxGpuThreshold = std::max(0, std::atoi(l_pszV));
        else if (const char* l_pszV = l_fnValue(l_strS, "--title-scene=")) l_oA.m_strTitleScene = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--battle-3d=")) l_oA.m_strBattle3D = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--battle-3d-wait=")) l_oA.m_strBattle3DWait = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--ui-scale=")) l_oA.m_fUiScale = (float)std::atof(l_pszV);
        else if (l_strS == "--phone") l_oA.m_bPhone = true;
        else if (const char* l_pszV = l_fnValue(l_strS, "--resize=")) { int l_iF = 0, l_iW = 0, l_iH = 0; if (std::sscanf(l_pszV, "%d:%dx%d", &l_iF, &l_iW, &l_iH) == 3 && l_iW >= 200 && l_iH >= 200) { l_oA.m_iResizeFrame = l_iF; l_oA.m_iResizeW = l_iW; l_oA.m_iResizeH = l_iH; } }
        else if (const char* l_pszV = l_fnValue(l_strS, "--window=")) { int l_iW = 0, l_iH = 0; if (std::sscanf(l_pszV, "%dx%d", &l_iW, &l_iH) == 2 && l_iW >= 200 && l_iH >= 200) { l_oA.m_iWindowW = l_iW; l_oA.m_iWindowH = l_iH; } }
        else if (const char* l_pszV = l_fnValue(l_strS, "--design=")) { unsigned l_uW = 0, l_uH = 0; if (std::sscanf(l_pszV, "%ux%u", &l_uW, &l_uH) == 2 && l_uW >= 320 && l_uH >= 320) { l_oA.m_uDesignW = l_uW; l_oA.m_uDesignH = l_uH; } }
        else if (const char* l_pszV = l_fnValue(l_strS, "--battle-tuning=")) l_oA.m_bDefaultBattleTuning = std::string(l_pszV) == "default";
        else if (l_strS == "--battle-log") l_oA.m_bBattleLog = true;
        else if (const char* l_pszV = l_fnValue(l_strS, "--stair-lock=")) l_oA.m_strStairLock = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--goto=")) l_oA.m_strGotoFloor = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--stream-test=")) l_oA.m_strStreamTest = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--stream-speed=")) l_oA.m_dStreamMbPerSec = std::atof(l_pszV);
        else if (const char* l_pszV = l_fnValue(l_strS, "--stream-astc=")) l_oA.m_bStreamAstc = std::string(l_pszV) != "off";
        else if (const char* l_pszV = l_fnValue(l_strS, "--scenario=")) l_oA.m_strScenario = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--arena=")) l_oA.m_strArena = l_pszV;
        else if (l_strS == "--scenario-test") l_oA.m_bScenarioTest = true;
        else if (const char* l_pszV = l_fnValue(l_strS, "--autoplay=")) l_oA.m_strAutoplay = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--autoplay-out=")) l_oA.m_strAutoplayOut = l_pszV;
        else if (l_strS == "--sim") l_oA.m_bSim = true;
        else if (l_strS == "--sim-draw") { l_oA.m_bSim = true; l_oA.m_bSimDraw = true; }
        else if (l_strS == "--autoplay-quit") l_oA.m_bAutoplayQuit = true;
        else if (const char* l_pszV = l_fnValue(l_strS, "--sim-seed=")) l_oA.m_llSimSeed = std::atoll(l_pszV);
        else if (const char* l_pszV = l_fnValue(l_strS, "--replay=")) l_oA.m_strReplay = l_pszV;
        else if (l_strS == "--replay-check") l_oA.m_bReplayCheck = true;
        else if (const char* l_pszV = l_fnValue(l_strS, "--replay-check=")) { l_oA.m_strReplay = l_pszV; l_oA.m_bReplayCheck = true; }   // the same, the run named
    else if (l_strS == "--replay-check-states") l_oA.m_bReplayCheck = l_oA.m_bReplayCheckStates = true;
    else if (const char* l_pszV = l_fnValue(l_strS, "--replay-check-states=")) { l_oA.m_strReplay = l_pszV; l_oA.m_bReplayCheck = l_oA.m_bReplayCheckStates = true; }
        else if (const char* l_pszV = l_fnValue(l_strS, "--replay-at=")) {   // 23:10 or 1:02:03, or a list: 45:00,20:00
            std::string l_strList = l_pszV;
            for (size_t l_nAt = 0; l_nAt <= l_strList.size();) {
                size_t l_nEnd = l_strList.find(',', l_nAt);
                if (l_nEnd == std::string::npos) l_nEnd = l_strList.size();
                int l_iA = 0, l_iB = 0, l_iC = 0;
                const int l_iN = std::sscanf(l_strList.substr(l_nAt, l_nEnd - l_nAt).c_str(), "%d:%d:%d", &l_iA, &l_iB, &l_iC);
                const int l_iMs = 1000 * (l_iN == 3 ? l_iA * 3600 + l_iB * 60 + l_iC : l_iN == 2 ? l_iA * 60 + l_iB : l_iA);
                if (l_iN > 0 && l_iMs >= 0) l_oA.m_vReplayAtMs.push_back(l_iMs);
                l_nAt = l_nEnd + 1;
            }
        }
        else if (l_strS == "--replay") l_oA.m_strReplay = "log/autoplay";   // name-ok (the auto-play runs' folder)
        else if (const char* l_pszV = l_fnValue(l_strS, "--events-done=")) {
            std::string l_strList = l_pszV;
            for (size_t l_nPos = 0; l_nPos <= l_strList.size();) {
                const size_t l_nComma = std::min(l_strList.find(',', l_nPos), l_strList.size());
                if (l_nComma > l_nPos) l_oA.m_vEventsDone.push_back(l_strList.substr(l_nPos, l_nComma - l_nPos));
                l_nPos = l_nComma + 1;
            }
        }
        else if (const char* l_pszV = l_fnValue(l_strS, "--give=")) {
            std::string l_strList = l_pszV;
            for (size_t l_nPos = 0; l_nPos <= l_strList.size();) {
                const size_t l_nComma = std::min(l_strList.find(',', l_nPos), l_strList.size());
                if (l_nComma > l_nPos) l_oA.m_vGive.push_back(l_strList.substr(l_nPos, l_nComma - l_nPos));
                l_nPos = l_nComma + 1;
            }
        }
    }
    if (!l_oA.m_strReplay.empty()) {   // a replay is set up as its run was (below): no 3D battle stage, no opening story, its canvas
        if (l_oA.m_strBattle3D.empty()) l_oA.m_strBattle3D = "off";
        l_oA.m_bSkipStartStory = true;
        if (l_oA.m_uDesignW == 0) { l_oA.m_uDesignW = 1280; l_oA.m_uDesignH = 720; }
        if (l_oA.m_bReplayCheck) l_oA.m_bVsync = false;
    }
    if (l_oA.m_bSim) {   // an offscreen run: a fixed step (no frame cap), no 3D battle stage, no opening story
        if (l_oA.m_iFixedDtMs <= 0) l_oA.m_iFixedDtMs = 33;
        if (l_oA.m_strBattle3D.empty()) l_oA.m_strBattle3D = "off";
        l_oA.m_bSkipStartStory = true;
        l_oA.m_bVsync = false;
        // one design canvas for every run and its replay: the battle reads the UI's layout (docs/gameplay/34 §4)
        if (l_oA.m_uDesignW == 0) { l_oA.m_uDesignW = 1280; l_oA.m_uDesignH = 720; }
    }
    return l_oA;
}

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

// `pressed`: keys that went down during this frame's events. A key pressed AND released between two
// frames (a quick tap, adb input, some on-screen keyboards) is not down in SDL_GetKeyboardState any
// more, but still counts as down for one frame.
void f_ReadKeyboard(sInputState& l_oIn, const bool* l_pPressed) {
    const bool* l_pSdlKeys = SDL_GetKeyboardState(nullptr);
    bool l_arrKs[SDL_SCANCODE_COUNT];
    for (int l_iI = 0; l_iI < SDL_SCANCODE_COUNT; ++l_iI) l_arrKs[l_iI] = l_pSdlKeys[l_iI] || l_pPressed[l_iI];
    l_arrKs[SDL_SCANCODE_ESCAPE] = l_arrKs[SDL_SCANCODE_ESCAPE] || l_arrKs[SDL_SCANCODE_AC_BACK];   // Android's Back
    auto l_fnSet = [&](eKey l_eK, SDL_Scancode l_eSc) { l_oIn.m_arrDown[(size_t)l_eK] = l_arrKs[l_eSc]; };
    l_fnSet(eKey::Up, SDL_SCANCODE_UP);       l_fnSet(eKey::Down, SDL_SCANCODE_DOWN);
    l_fnSet(eKey::Left, SDL_SCANCODE_LEFT);   l_fnSet(eKey::Right, SDL_SCANCODE_RIGHT);
    l_fnSet(eKey::W, SDL_SCANCODE_W); l_fnSet(eKey::A, SDL_SCANCODE_A); l_fnSet(eKey::S, SDL_SCANCODE_S); l_fnSet(eKey::D, SDL_SCANCODE_D);
    l_oIn.m_arrDown[(size_t)eKey::Enter] = l_arrKs[SDL_SCANCODE_RETURN] || l_arrKs[SDL_SCANCODE_KP_ENTER];
    l_fnSet(eKey::Space, SDL_SCANCODE_SPACE); l_fnSet(eKey::Escape, SDL_SCANCODE_ESCAPE); l_fnSet(eKey::Tab, SDL_SCANCODE_TAB);
    l_fnSet(eKey::F1, SDL_SCANCODE_F1); l_fnSet(eKey::F2, SDL_SCANCODE_F2); l_fnSet(eKey::F3, SDL_SCANCODE_F3); l_fnSet(eKey::F4, SDL_SCANCODE_F4);
    l_fnSet(eKey::F5, SDL_SCANCODE_F5); l_fnSet(eKey::F7, SDL_SCANCODE_F7); l_fnSet(eKey::F8, SDL_SCANCODE_F8); l_fnSet(eKey::F9, SDL_SCANCODE_F9);
    l_oIn.m_arrDown[(size_t)eKey::Ctrl] = l_arrKs[SDL_SCANCODE_LCTRL] || l_arrKs[SDL_SCANCODE_RCTRL];
    l_oIn.m_arrDown[(size_t)eKey::Plus] = l_arrKs[SDL_SCANCODE_EQUALS] || l_arrKs[SDL_SCANCODE_KP_PLUS];   // the = / + key
    l_oIn.m_arrDown[(size_t)eKey::Minus] = l_arrKs[SDL_SCANCODE_MINUS] || l_arrKs[SDL_SCANCODE_KP_MINUS];
    l_fnSet(eKey::F, SDL_SCANCODE_F); l_fnSet(eKey::G, SDL_SCANCODE_G); l_fnSet(eKey::H, SDL_SCANCODE_H);
    l_fnSet(eKey::I, SDL_SCANCODE_I); l_fnSet(eKey::B, SDL_SCANCODE_B);
    l_fnSet(eKey::C, SDL_SCANCODE_C); l_fnSet(eKey::Q, SDL_SCANCODE_Q); l_fnSet(eKey::E, SDL_SCANCODE_E);
    const SDL_Scancode l_arrNums[9] = {SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3, SDL_SCANCODE_4, SDL_SCANCODE_5,
                                  SDL_SCANCODE_6, SDL_SCANCODE_7, SDL_SCANCODE_8, SDL_SCANCODE_9};
    for (int l_iI = 0; l_iI < 9; ++l_iI) l_oIn.m_arrDown[(size_t)eKey::Num1 + l_iI] = l_arrKs[l_arrNums[l_iI]];
    const SDL_Scancode l_arrKp[9] = {SDL_SCANCODE_KP_1, SDL_SCANCODE_KP_2, SDL_SCANCODE_KP_3, SDL_SCANCODE_KP_4, SDL_SCANCODE_KP_5,
                                SDL_SCANCODE_KP_6, SDL_SCANCODE_KP_7, SDL_SCANCODE_KP_8, SDL_SCANCODE_KP_9};
    for (int l_iI = 0; l_iI < 9; ++l_iI) l_oIn.m_arrDown[(size_t)eKey::Kp1 + l_iI] = l_arrKs[l_arrKp[l_iI]];
}

// Everything one running game needs. Heap-allocated: on the web, main() returns while the
// browser keeps calling appFrame(), so nothing may live on main()'s stack.
struct sApp {
    bool m_bSuspended = false;     // Android: set while backgrounded, so we do not render a suspended app
    bool m_bResumed = false;       // Android: back in the foreground -- the surface is a new one
    void* m_pNativeWindow = nullptr;   // the window handle bgfx draws on
    sArgs m_oArgs;
    SDL_Window* m_pWindow = nullptr;
    cGameSession m_oSession;
    sInputState m_oIn;
    uint64_t m_u64LastTicks = 0;
    uint64_t m_u64NextFrameNs = 0;   // Settings > Graphics > Frame rate: the next frame starts no sooner (f_CapFrameRate)
    int m_iFrameNo = 0;
    bool m_bGave = false;          // --give applied
    bool m_bScenarioStarted = false;   // --scenario applied
    bool m_bAutoStarted = false;       // --autoplay applied
    int m_iExitCode = 0;           // 3: --scenario-test found the scene it expected not showing
    int m_iBackW = 0, m_iBackH = 0;   // size bgfx was last initialized/reset with
    bool m_arrPressedKeys[SDL_SCANCODE_COUNT] = {};   // went down during this frame's events (readKeyboard)
    bool m_bPressedLeft = false;                    // the same for the left button / a touch
    bool m_bPressQueued = false;                    // a touch: hovered this frame, pressed the next
    float m_fLastMx = -1, m_fLastMy = -1;
};

sApp* g_pApp = nullptr;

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
    // A run that only takes pictures draws into a hidden window: no window flashing open and shut on the desktop.
    if (!l_oArgs.m_strScreenshot.empty() || !l_oArgs.m_strRecord.empty() || l_oArgs.m_bSim || l_oArgs.m_bReplayCheck) l_u64Flags |= SDL_WINDOW_HIDDEN;
#endif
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

// One frame. Returns false when the game should end (desktop only).
bool f_AppFrame(sApp& l_oApp) {
    const sArgs& l_oArgs = l_oApp.m_oArgs;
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
    {   // A project rule (CLAUDE.md): nothing is heard from a run in the background, or from a scripted run.
        const SDL_WindowFlags l_u64Window = SDL_GetWindowFlags(l_oApp.m_pWindow);
        bool l_bBackground = l_oApp.m_bSuspended || (l_u64Window & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED | SDL_WINDOW_OCCLUDED)) != 0 ||
                             l_oArgs.m_iFixedDtMs > 0 || l_oArgs.m_iFrames > 0 || l_oArgs.m_bScenarioTest || l_oArgs.m_bBench ||
                             l_oArgs.m_bSim || l_oArgs.m_bReplayCheck || l_oArgs.m_bAutoplayQuit;   // (an auto-play run, a replay's check: scripted too)
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
        l_bBackground = l_bBackground || (l_u64Window & SDL_WINDOW_INPUT_FOCUS) == 0;   // alt-tabbed away (a page or a phone: the flags above)
#endif
        sAudio::f_SetBackgroundMuted(l_bBackground);
    }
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
    f_ReadKeyboard(l_oIn, l_oApp.m_arrPressedKeys);
    std::fill(std::begin(l_oApp.m_arrPressedKeys), std::end(l_oApp.m_arrPressedKeys), false);
    for (const auto& l_oP : l_oArgs.m_vPresses)                       // scripted presses (tests)
        if (l_oApp.m_iFrameNo >= l_oP.m_iFrame && l_oApp.m_iFrameNo < l_oP.m_iFrame + 2) l_oIn.m_arrDown[(size_t)l_oP.m_eKey] = true;

    float l_fMx = 0, l_fMy = 0;
    const SDL_MouseButtonFlags l_uButtons = SDL_GetMouseState(&l_fMx, &l_fMy);
    if (l_oApp.m_iFrameNo == l_oArgs.m_iResizeFrame) SDL_SetWindowSize(l_oApp.m_pWindow, l_oArgs.m_iResizeW, l_oArgs.m_iResizeH);   // --resize (tests)
    int l_iWw = 1, l_iWh = 1, l_iPw = 1, l_iPh = 1;
    SDL_GetWindowSize(l_oApp.m_pWindow, &l_iWw, &l_iWh);
    SDL_GetWindowSizeInPixels(l_oApp.m_pWindow, &l_iPw, &l_iPh);
    // Keep bgfx's backbuffer equal to the real drawable size even if a resize event was missed.
    if (l_iPw > 0 && l_iPh > 0 && (l_iPw != l_oApp.m_iBackW || l_iPh != l_oApp.m_iBackH)) {
        f_BgfxHostReset((uint32_t)l_iPw, (uint32_t)l_iPh);
        l_oApp.m_iBackW = l_iPw; l_oApp.m_iBackH = l_iPh;
    }
    l_oIn.m_fMouseX = l_fMx * (float)l_iPw / (float)(l_iWw > 0 ? l_iWw : 1);   // window points -> pixels (HiDPI)
    l_oIn.m_fMouseY = l_fMy * (float)l_iPh / (float)(l_iWh > 0 ? l_iWh : 1);
    // A press that went down during the events counts even if it is already up again (a quick tap).
    // A touch moves the pointer and presses at once, but the UI (like a mouse) expects the pointer to
    // hover before it presses: then this frame only hovers, and the press follows next frame.
    bool l_bLeft = (l_uButtons & SDL_BUTTON_LMASK) != 0 || l_oApp.m_bPressedLeft;
    if (l_oApp.m_bPressQueued) { l_bLeft = true; l_oApp.m_bPressQueued = false; }
    else if (l_oApp.m_bPressedLeft && (l_fMx != l_oApp.m_fLastMx || l_fMy != l_oApp.m_fLastMy)) { l_bLeft = false; l_oApp.m_bPressQueued = true; }
    l_oApp.m_bPressedLeft = false;
    l_oApp.m_fLastMx = l_fMx; l_oApp.m_fLastMy = l_fMy;
    l_oIn.m_bMouseLeft   = l_bLeft;
    l_oIn.m_bMouseRight  = (l_uButtons & SDL_BUTTON_RMASK) != 0;
    l_oIn.m_bMouseMiddle = (l_uButtons & SDL_BUTTON_MMASK) != 0;
#if defined(__EMSCRIPTEN__) || defined(__ANDROID__)
    l_oIn.m_bHasMouse = true;   // touch arrives as mouse events; there is no "mouse focus" on a phone
#else
    l_oIn.m_bHasMouse = (SDL_GetWindowFlags(l_oApp.m_pWindow) & SDL_WINDOW_MOUSE_FOCUS) != 0;
#endif
    if (l_oArgs.m_iFixedDtMs > 0) {   // a scripted test run: only the scripted keys and clicks count
        l_oIn = sInputState{};
        for (const auto& l_oP : l_oArgs.m_vPresses)
            if (l_oApp.m_iFrameNo >= l_oP.m_iFrame && l_oApp.m_iFrameNo < l_oP.m_iFrame + 2) l_oIn.m_arrDown[(size_t)l_oP.m_eKey] = true;
    }
    for (const auto& l_oC : l_oArgs.m_vClicks) {                      // scripted clicks (tests)
        const int l_iD = l_oApp.m_iFrameNo - l_oC.m_iFrame;                 // hover 2 frames, press 2, release, stay
        if (l_iD < -2 || l_iD > 4) continue;
        const auto l_oVp = cBgfxRenderer::f_ComputeAspectFitViewport((uint32_t)l_iPw, (uint32_t)l_iPh,
                                                               cBgfxRenderer::m_uDesignW, cBgfxRenderer::m_uDesignH);
        l_oIn.m_fMouseX = l_oVp.m_fX + l_oC.m_fX * l_oVp.m_fWidth / (float)cBgfxRenderer::m_uDesignW;
        l_oIn.m_fMouseY = l_oVp.m_fY + l_oC.m_fY * l_oVp.m_fHeight / (float)cBgfxRenderer::m_uDesignH;
        l_oIn.m_bMouseLeft = (l_iD == 0 || l_iD == 1);
        l_oIn.m_bHasMouse = true;
    }

    for (const auto& l_oD : l_oArgs.m_vDrags) {                       // scripted drags (tests): hover 2 frames, press, move, let go
        const int l_iF = l_oApp.m_iFrameNo - l_oD.m_iFrame, l_iN = std::max(1, l_oD.m_iFrames);
        if (l_iF < -2 || l_iF > l_iN + 1) continue;
        const float l_fK = std::clamp((float)l_iF / (float)l_iN, 0.0f, 1.0f);
        const auto l_oVp = cBgfxRenderer::f_ComputeAspectFitViewport((uint32_t)l_iPw, (uint32_t)l_iPh,
                                                               cBgfxRenderer::m_uDesignW, cBgfxRenderer::m_uDesignH);
        const float l_fAng = l_oD.m_fY1 * 6.2831853f * l_fK;   // a circle: this far round (screen y down: + is clockwise)
        const float l_fPx = l_oD.m_bCircle ? l_oD.m_fX0 + l_oD.m_fX1 * std::cos(l_fAng) : l_oD.m_fX0 + (l_oD.m_fX1 - l_oD.m_fX0) * l_fK;
        const float l_fPy = l_oD.m_bCircle ? l_oD.m_fY0 + l_oD.m_fX1 * std::sin(l_fAng) : l_oD.m_fY0 + (l_oD.m_fY1 - l_oD.m_fY0) * l_fK;
        l_oIn.m_fMouseX = l_oVp.m_fX + l_fPx * l_oVp.m_fWidth / (float)cBgfxRenderer::m_uDesignW;
        l_oIn.m_fMouseY = l_oVp.m_fY + l_fPy * l_oVp.m_fHeight / (float)cBgfxRenderer::m_uDesignH;
        l_oIn.m_bMouseLeft = l_iF >= 0 && l_iF <= l_iN;
        l_oIn.m_bHasMouse = true;
    }
    for (const auto& l_oW : l_oArgs.m_vWheels) {                      // scripted wheel (tests): hover 2 frames, then turn it
        const int l_iD = l_oApp.m_iFrameNo - l_oW.m_iFrame;
        if (l_iD < -2 || l_iD > 0) continue;
        const auto l_oVp = cBgfxRenderer::f_ComputeAspectFitViewport((uint32_t)l_iPw, (uint32_t)l_iPh,
                                                               cBgfxRenderer::m_uDesignW, cBgfxRenderer::m_uDesignH);
        l_oIn.m_fMouseX = l_oVp.m_fX + l_oW.m_fX * l_oVp.m_fWidth / (float)cBgfxRenderer::m_uDesignW;
        l_oIn.m_fMouseY = l_oVp.m_fY + l_oW.m_fY * l_oVp.m_fHeight / (float)cBgfxRenderer::m_uDesignH;
        l_oIn.m_bHasMouse = true;
        if (l_iD == 0) l_oIn.m_fWheel = l_oW.m_fDelta;
    }

    if (l_oArgs.m_bSkipStartStory)
        if (::cGame* l_pG = l_oApp.m_oSession.f_Game()) l_pG->f_SetSkipStartStory(true);
    // --scenario: once the game is up, straight into the scene (the title closes, unless the scenario is the title).
    if ((!l_oArgs.m_strScenario.empty() || !l_oArgs.m_strArena.empty()) && !l_oApp.m_bScenarioStarted && l_oApp.m_oSession.f_Game()) {
        l_oApp.m_bScenarioStarted = true;
        std::string l_strErr;
        ::cGame* l_pG = l_oApp.m_oSession.f_Game();
        bool l_bStarted = false;
        if (!l_oArgs.m_strScenario.empty()) {
            l_bStarted = l_pG->f_StartScenario(l_oArgs.m_strScenario, l_strErr);
        } else {   // --arena=slime,bat:wand -> the same as a scenario with scene "arena"
            const size_t l_nColon = l_oArgs.m_strArena.find(':');
            const std::string l_strList = l_oArgs.m_strArena.substr(0, l_nColon);
            const std::string l_strWeapon = l_nColon == std::string::npos ? std::string() : l_oArgs.m_strArena.substr(l_nColon + 1);
            nlohmann::json l_jSc = {{toms::field::g_pszScene, "arena"}, {toms::field::g_pszBattle, {{toms::field::g_pszEnemies, nlohmann::json::array()}}}};
            for (size_t l_nPos = 0; l_nPos <= l_strList.size();) {
                const size_t l_nComma = std::min(l_strList.find(',', l_nPos), l_strList.size());
                if (l_nComma > l_nPos) l_jSc[toms::field::g_pszBattle][toms::field::g_pszEnemies].push_back(l_strList.substr(l_nPos, l_nComma - l_nPos));
                l_nPos = l_nComma + 1;
            }
            if (!l_strWeapon.empty() && l_strWeapon != "unarmed") l_jSc[toms::field::g_pszPlayer] = {{toms::field::g_pszEquip, {l_strWeapon}}};
            else l_jSc[toms::field::g_pszPlayer] = {{toms::field::g_pszUnarmed, true}};   // no weapon named: unarmed (a new game would wear the bow)
            l_bStarted = l_pG->f_StartScenarioJson(l_jSc, toms::field::g_pszArena, l_strErr);
        }
        if (!l_bStarted) {
            std::fprintf(stderr, "[scenario] %s\n", l_strErr.c_str());
            l_oApp.m_iExitCode = 3;
            l_bQuit = true;
        } else if (l_oArgs.m_bScenarioTest) {   // the scenario's own frames and keys, counted from now
            if (l_oApp.m_oArgs.m_iFrames == 0) l_oApp.m_oArgs.m_iFrames = l_oApp.m_iFrameNo + std::max(1, l_pG->f_ScenarioTestFrames());
            const size_t l_nBefore = l_oApp.m_oArgs.m_vPresses.size();
            f_ParseKeys(l_pG->f_ScenarioTestKeys(), l_oApp.m_oArgs);
            for (size_t l_nI = l_nBefore; l_nI < l_oApp.m_oArgs.m_vPresses.size(); ++l_nI) l_oApp.m_oArgs.m_vPresses[l_nI].m_iFrame += l_oApp.m_iFrameNo;
            const size_t l_nDragsBefore = l_oApp.m_oArgs.m_vDrags.size();   // and its drags ("test": { "drags": "x0:y0:x1:y1:frames@f,..." })
            f_ParseDrags(l_pG->f_ScenarioTestDrags(), l_oApp.m_oArgs);
            for (size_t l_nI = l_nDragsBefore; l_nI < l_oApp.m_oArgs.m_vDrags.size(); ++l_nI) l_oApp.m_oArgs.m_vDrags[l_nI].m_iFrame += l_oApp.m_iFrameNo;
            const size_t l_nClicksBefore = l_oApp.m_oArgs.m_vClicks.size();   // and its clicks ("test": { "clicks": "x:y@f,..." })
            f_ParseClicks(l_pG->f_ScenarioTestClicks(), l_oApp.m_oArgs);
            for (size_t l_nI = l_nClicksBefore; l_nI < l_oApp.m_oArgs.m_vClicks.size(); ++l_nI) l_oApp.m_oArgs.m_vClicks[l_nI].m_iFrame += l_oApp.m_iFrameNo;
        }
    }
    // --autoplay: once the game is up, a new game played by itself (docs/gameplay/34 §3)
    if (!l_oArgs.m_strAutoplay.empty() && !l_oApp.m_bAutoStarted && l_oApp.m_oSession.f_Game()) {
        l_oApp.m_bAutoStarted = true;
        nlohmann::json l_jP;
        try { std::ifstream l_oF(l_oArgs.m_strAutoplay); l_jP = nlohmann::json::parse(l_oF); } catch (...) { l_jP = nlohmann::json(); }
        if (!l_jP.is_object()) {
            std::fprintf(stderr, "[autoplay] cannot read the settings %s\n", l_oArgs.m_strAutoplay.c_str());
            l_oApp.m_iExitCode = 3;
            l_bQuit = true;
        } else {
            if (l_oArgs.m_llSimSeed >= 0) l_jP[toms::field::g_pszSeed] = (uint32_t)l_oArgs.m_llSimSeed;   // --sim-seed
            l_oApp.m_oSession.f_Game()->f_AutoBegin(toms::f_AutoProfileFromJson(l_jP), l_oArgs.m_strAutoplayOut, true);
        }
    }
    if (l_oApp.m_bAutoStarted && (l_oArgs.m_bSim || l_oArgs.m_bAutoplayQuit) && l_oApp.m_oSession.f_Game() && l_oApp.m_oSession.f_Game()->f_AutoFinished())
        l_bQuit = true;   // its result written
    // --replay: once the game is up, the run played back (docs/gameplay/34 §6.2)
    if (!l_oArgs.m_strReplay.empty() && !l_oApp.m_bAutoStarted && l_oApp.m_oSession.f_Game()) {
        l_oApp.m_bAutoStarted = true;
        std::string l_strErr;
        std::error_code l_oEc;
        const bool l_bOneRun = std::filesystem::exists(std::filesystem::u8path(l_oArgs.m_strReplay) / "run.sqlite", l_oEc);   // name-ok (a run's record)
        if (!l_bOneRun && !l_oArgs.m_bReplayCheck) l_oApp.m_oSession.f_Game()->f_ReplayBrowserOpen(l_oArgs.m_strReplay);   // a folder of runs: the list
        else if (!l_oApp.m_oSession.f_Game()->f_ReplayBegin(l_oArgs.m_strReplay, l_strErr)) {
            std::fprintf(stderr, "[replay] %s\n", l_strErr.c_str());
            if (!l_oArgs.m_bReplayCheck) f_FatalBox(l_oApp.m_pWindow, "TOMS: the replay cannot start", l_strErr);
            l_oApp.m_iExitCode = 3;
            l_bQuit = true;
        } else if (l_oArgs.m_bReplayCheck) l_oApp.m_oSession.f_Game()->f_ReplayCheckStart(l_oArgs.m_bReplayCheckStates);
        else if (!l_bOneRun) l_oApp.m_oArgs.m_vReplayAtMs.clear();
    } else if (!l_oArgs.m_strReplay.empty() && !l_oArgs.m_bReplayCheck && !l_oArgs.m_vReplayAtMs.empty() && l_oApp.m_oSession.f_Game()) {
        // --replay-at: each jump in turn (off screen, the waiting circle), the next once the one before has ended; then paused
        toms::cRunReplay& l_oR = l_oApp.m_oSession.f_Game()->f_ReplayCtl();
        if (l_oR.f_Active() && !l_oR.f_Seeking()) {
            l_oR.f_SeekTo(l_oArgs.m_vReplayAtMs.front() / std::max(1, l_oR.f_DtMs()));
            l_oApp.m_oArgs.m_vReplayAtMs.erase(l_oApp.m_oArgs.m_vReplayAtMs.begin());
        }
    }
    if (l_oArgs.m_bReplayCheck && l_oApp.m_bAutoStarted && l_oApp.m_iExitCode == 0 && l_oApp.m_oSession.f_Game() && l_oApp.m_oSession.f_Game()->f_ReplayCheckStep()) {
        const std::string l_strWhy = l_oApp.m_oSession.f_Game()->f_ReplayCheckResult();
        std::fprintf(stderr, "[replay] %s\n", l_strWhy.empty() ? "the game went the same way to the end" : ("the game went another way: " + l_strWhy).c_str());
        if (!l_strWhy.empty()) l_oApp.m_iExitCode = 4;
        l_bQuit = true;
    }
    if (!l_oApp.m_bGave && (!l_oArgs.m_vGive.empty() || !l_oArgs.m_strStairLock.empty() || !l_oArgs.m_vEventsDone.empty() || !l_oArgs.m_strGotoFloor.empty()) &&
        l_oApp.m_oSession.f_Game() &&
        !l_oApp.m_oSession.f_Game()->f_TitleOpen()) {
        ::cGame* l_pG = l_oApp.m_oSession.f_Game();
        for (const std::string& l_strId : l_oArgs.m_vGive) l_pG->f_DebugGive(l_strId);
        if (const size_t l_nColon = l_oArgs.m_strStairLock.find(':'); l_nColon != std::string::npos)
            l_pG->f_DebugLockStairs(l_oArgs.m_strStairLock.substr(0, l_nColon), l_oArgs.m_strStairLock.substr(l_nColon + 1));
        for (const std::string& l_strId : l_oArgs.m_vEventsDone) l_pG->f_DebugFinishEvent(l_strId);
        if (!l_oArgs.m_strGotoFloor.empty()) l_pG->f_LoadStage(l_oArgs.m_strGotoFloor);
        l_oApp.m_bGave = true;
    }
    // Fullscreen is the host's: the player menu's System tab shows the row and asks; this switches.
    // Web: the page does it (shell.html's tomsToggleFullscreen), inside the click's user activation.
    // Android: always full screen, so the row is hidden.
    if (::cGame* l_pGame = l_oApp.m_oSession.f_Game()) {
#if defined(__EMSCRIPTEN__)
        const bool l_bFsOn = EM_ASM_INT({ return document.fullscreenElement || document.webkitFullscreenElement ? 1 : 0; }) != 0;
        l_pGame->f_SetFullscreenState(true, l_bFsOn);
        if (l_pGame->f_TakeFullscreenRequest()) EM_ASM({ if (window.tomsToggleFullscreen) window.tomsToggleFullscreen(); });
        // Settings > Download format (docs/engine/26 §4.6): the settings and the run are written; once IndexedDB has
        // them, the page loads again and downloads in the new format
        if (l_pGame->f_TakeRelaunchRequest()) EM_ASM({ if (Module.__tomsRelaunch) Module.__tomsRelaunch(); else location.reload(); });
#elif defined(__ANDROID__)
        l_pGame->f_SetFullscreenState(false, true);
        l_pGame->f_TakeFullscreenRequest();
#else
        const bool l_bFsOn = (SDL_GetWindowFlags(l_oApp.m_pWindow) & SDL_WINDOW_FULLSCREEN) != 0;
        l_pGame->f_SetFullscreenState(true, l_bFsOn);
        if (l_pGame->f_TakeFullscreenRequest()) SDL_SetWindowFullscreen(l_oApp.m_pWindow, !l_bFsOn);
        // Settings > Download format, only offered with --stream-test: the desktop cannot reload itself, so it ends;
        // the next run starts with the saved format (docs/engine/26 §4.6)
        if (l_pGame->f_TakeRelaunchRequest()) {
            std::fprintf(stderr, "[download] relaunch asked: the desktop run ends (start it again for the new format)\n");
            l_bQuit = true;
        }
#endif
    }

    const uint64_t l_u64Now = SDL_GetTicks();
    const int l_iDtMs = l_oArgs.m_iFixedDtMs > 0 ? l_oArgs.m_iFixedDtMs : (int)(l_u64Now - l_oApp.m_u64LastTicks);
    l_oApp.m_u64LastTicks = l_u64Now;
    const uint64_t l_u64BenchT0 = SDL_GetPerformanceCounter();
    const bool l_bMore = l_oApp.m_oSession.f_Frame(l_iDtMs, l_oIn, (uint32_t)l_iPw, (uint32_t)l_iPh);
    if (!l_bMore) {
#ifndef __EMSCRIPTEN__
        l_bQuit = true;   // Esc on the title menu; a web page just stays on the title
#endif
    }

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
    { toms::perf::cScope l_oP(toms::perf::section::g_pszFramePresent); f_BgfxHostFrame(); }
    l_oApp.m_oSession.f_EndPerfFrame();   // the frame's numbers to the performance checker (F4; a dump when slow)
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
    ++l_oApp.m_iFrameNo;
    if (l_oArgs.m_iFrames > 0 && l_oApp.m_iFrameNo > l_oArgs.m_iFrames + (l_oArgs.m_strScreenshot.empty() && l_oArgs.m_strRecord.empty() ? 0 : 3)) l_bQuit = true;
    if (l_bQuit && !l_oArgs.m_strStreamTest.empty() && l_oApp.m_iExitCode == 0 && l_oApp.m_oSession.f_Downloads()) {
        // the stream test (docs/engine/26 §6.2): every file read was asked for first, by the file list's needs
        const std::vector<std::string> l_vMissed = l_oApp.m_oSession.f_Downloads()->f_TakeUnlisted();
        for (const std::string& l_strF : l_vMissed) std::fprintf(stderr, "[stream-test] read before it was asked for: %s\n", l_strF.c_str());
        if (!l_vMissed.empty()) l_oApp.m_iExitCode = 4;
        else std::fprintf(stderr, "[stream-test] every file read had been asked for\n");
    }
    if (l_bQuit && l_oArgs.m_bScenarioTest && l_oApp.m_iExitCode == 0 && l_oApp.m_bScenarioStarted && l_oApp.m_oSession.f_Game()) {
        std::string l_strReport;
        if (!l_oApp.m_oSession.f_Game()->f_ScenarioCheck(l_strReport)) l_oApp.m_iExitCode = 3;
        std::fprintf(stderr, "%s\n", l_strReport.c_str());
    }
#ifndef __EMSCRIPTEN__
    if (!l_bQuit) f_CapFrameRate(l_oApp);
#endif
    return !l_bQuit;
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
    SDL_Quit();
}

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
                try {
                    FS.syncfs(!!load, function(err) {
                        if (load) { try { Module.ccall('jsDownloadsReady', null, [], []); } catch (e) {} }
                        if (err) { console.warn('[TOMS] syncfs', err); return; }
                        if (load) { try { Module.ccall('jsRefreshSlots', null, [], []); } catch (e) {} }
                    });
                } catch (e) { console.warn('[TOMS] syncfs failed', e); }
            };
            Module.__tomsSyncfs(true);
            Module.__tomsRelaunch = function() {   // Settings > Download format: write IndexedDB, then start again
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
