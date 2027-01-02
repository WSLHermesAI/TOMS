// launch_args.h -- what the game was started with (main_sdl.cpp lists the options): the command line, or the web page's URL.
#pragma once
#include "game_session.h"   // eKey

#include <cstdint>
#include <string>
#include <vector>

namespace toms::next {

struct sArgs {
    std::string m_strRenderer = "auto", m_strAssets, m_strStage = "stage01", m_strScreenshot, m_strAnim, m_strFx, m_strMeshTest, m_strCharacter, m_strHeld;
    int m_iFrames = 0;
    std::string m_strRecord;                // --record=<folder>
    int m_iRecordFrom = 0, m_iRecordStep = 1;   // --record-from=<n>, --record-step=<n>
    int m_iAnimCrowd = 0;                 // --anim-crowd=N
    bool m_bBench = false;                // --bench
    int m_iVramLimitMb = 0;               // --vram-limit=<MB>: as on a card with only this much (docs/engine/33)
    std::string m_strPerfDump;            // --perf-dump=on|off (empty: on, off in scripted runs)
    bool m_bVsync = true, m_bStats = false, m_bFps = false;
    bool m_bHotReload = false;   // --hot-reload
    std::string m_strCloud;           // --cloud=<json>: the cloud saves with these rules, in a scripted run too (docs/gameplay/59 §6)
    bool m_bSkipStartStory = false;   // --skip-start-story: New Game goes straight to stage 1 (the screenshot tests)
    std::string m_strSpritePath = "auto";
    int m_iFxGpuThreshold = -1;
    bool m_bDefaultBattleTuning = false;  // --battle-tuning=default
    bool m_bBattleLog = false;            // --battle-log
    std::string m_strTitleScene;            // --title-scene=<file|none|ocean>
    std::string m_strBattle3D;              // --battle-3d=on|off: the battle drawn, or only its UI (empty: on in normal play, off in scripted runs)
    std::string m_strBattle3DWait;          // --battle-3d-wait=on|off (empty: on in scripted runs)
    float m_fUiScale = 0.0f;              // --ui-scale=<x>: the phone UI scale on desktop (testing the web build's small-screen layout)
    bool m_bPhone = false;                // --phone: the phone's graphics defaults on desktop (docs/engine/27)
    int m_iWindowW = 1280, m_iWindowH = 720;   // --window=WxH; size-ok (the window, not the canvas)
    int m_iResizeFrame = -1, m_iResizeW = 0, m_iResizeH = 0;   // --resize=frame:WxH
    uint32_t m_uDesignW = 0, m_uDesignH = 0;   // --design=WxH, --design=default (0: follow the window)
    void f_Design(const toms::sCanvas& l_oC) { m_uDesignW = l_oC.m_uW; m_uDesignH = l_oC.m_uH; }
    int m_iFixedDtMs = 0;       // > 0: deterministic frame time (tests)
    struct sPress { eKey m_eKey; int m_iFrame; };
    std::vector<sPress> m_vPresses;
    struct sClick { float m_fX, m_fY; int m_iFrame; };
    std::vector<sClick> m_vClicks;
    struct sWheel { float m_fX, m_fY, m_fDelta; int m_iFrame; };
    struct sDrag { float m_fX0, m_fY0, m_fX1, m_fY1; int m_iFrames, m_iFrame; bool m_bCircle = false; };   // a circle: centre x0,y0, radius x1, turns y1
    std::vector<sDrag> m_vDrags;     // --drag=<x0:y0:x1:y1:frames@f,...>: press, move, let go (tests)
    std::vector<sWheel> m_vWheels;   // --wheel=<x:y:delta@f,...>: the mouse wheel at a design point (tests)
    struct sTiltAt { float m_fDegrees; int m_iFrame; };
    std::vector<sTiltAt> m_vTilts;   // --tilt=<degrees@f,...>: a phone tilted so far to its right from that frame on (tests)
    std::vector<std::string> m_vGive;     // --give=<id,...>
    std::string m_strStairLock;             // --stair-lock=<floor>:<event>
    std::vector<std::string> m_vEventsDone;   // --events-done=<id,...>
    std::string m_strGotoFloor;             // --goto=<floor>: after the title closes, go to that floor (tests)
    std::string m_strStreamTest;            // --stream-test=<folder>: the web's downloads on the desktop (docs/engine/26 §6.2)
    double m_dStreamMbPerSec = 2.0;         // --stream-speed=<MB/s>
    bool m_bStreamAstc = true;              // --stream-astc=off
    int m_iStreamLate = 0;                  // --stream-late=<frames>: the settings and the kept files read only then, as the web does
    std::string m_strScenario;              // --scenario=<folder|file>
    std::string m_strArena;                 // --arena=<enemy,...>[:<weapon>]
    bool m_bScenarioTest = false;         // --scenario-test
    bool m_bShowWindow = false;           // --show-window
    // Auto-play (docs/gameplay/34 §3, §8): --autoplay=<settings.json> plays a new game by itself; --autoplay-out=<folder>
    // gets its result.json and run.txt; --sim runs it hidden and silent, as fast as it goes, and ends when it stops
    // (the Auto-play panel's offscreen runs, auto_launch.h).
    std::string m_strAutoplay, m_strAutoplayOut;
    bool m_bSim = false;
    bool m_bSimDraw = false;     // --sim-draw: an offscreen run that still draws each frame (as before 2026-12-14; to compare)
    bool m_bAutoplayQuit = false;   // --autoplay-quit: a shown auto-play run (the battle editor's "Show the runs") closes at its end
    std::string m_strPerfRecord;    // --perf-record=<folder>: the whole run's performance and its video into that folder (docs/engine/35)
    long long m_llSimSeed = -1;  // --sim-seed=N: the run's seed (the profile's otherwise)
    std::string m_strReplay;     // --replay=<run folder>: the run's record played back, drawn, with its bar (docs/gameplay/34 §6.2);
                                 // --replay alone, or a folder of runs: the list of runs to pick from (§6.5)
    std::vector<int> m_vReplayAtMs;   // --replay-at=<m:ss or h:mm:ss>[,...]: the replay starts with a jump to that moment of the
                                      // run; more, comma-separated: each jump after the one before it ends (to try jumps, §6.7)
    bool m_bReplayCheck = false; // --replay-check: hidden, nothing drawn, the whole record at once; exit 4 when the game went another way
    bool m_bReplayCheckStates = false;   // --replay-check-states: the same from each of the record's saved states in turn (docs/gameplay/34 §6.7)
};

// (f_KeyFromName: session_keys.cpp, shared with data/keymap.json)

// A scripted run's input lists ("enter@60,esc@90"; also a scenario's "test" fields), added to l_oA.
void f_ParseKeys(const std::string& l_strList, sArgs& l_oA);
void f_ParseClicks(const std::string& l_strList, sArgs& l_oA);
void f_ParseDrags(const std::string& l_strList, sArgs& l_oA);
void f_ParseWheels(const std::string& l_strList, sArgs& l_oA);
void f_ParseTilts(const std::string& l_strList, sArgs& l_oA);
sArgs f_ParseArgs(const std::vector<std::string>& l_vArgv);

}  // namespace toms::next
