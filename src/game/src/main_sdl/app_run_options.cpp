// app_run_options.cpp -- see app.h: the options that act once the game is up (--scenario, --arena, --autoplay, --replay,
// --give, ...).
#include "app.h"

#include "auto_pilot.h"
#include "developer_run.h"
#include "field_keys.h"
#include "game.h"
#include "run_replay.h"

#include <json.hpp>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>

namespace toms::next {

bool f_AppRunOptions(sApp& l_oApp) {
    const sArgs& l_oArgs = l_oApp.m_oArgs;
    bool l_bQuit = false;
    if (l_oArgs.m_bSkipStartStory)
        if (::cGame* l_pG = l_oApp.m_oSession.f_Game()) l_pG->f_SetSkipStartStory(true);
    // The cloud saves: the game a person plays, or a run told to (never a test, an auto-play, a replay)
    const bool l_bPlayed = l_oArgs.m_strScenario.empty() && l_oArgs.m_strArena.empty() && l_oArgs.m_strAutoplay.empty() && l_oArgs.m_strReplay.empty() && !l_oArgs.m_bSim && !l_oArgs.m_bBench &&
                           l_oArgs.m_strScreenshot.empty() && l_oArgs.m_strRecord.empty() && l_oArgs.m_iFrames <= 0 && l_oArgs.m_iFixedDtMs <= 0;
    if (!l_oApp.m_bCloudStarted && (l_bPlayed || !l_oArgs.m_strCloud.empty()))
        if (::cGame* l_pG = l_oApp.m_oSession.f_Game()) { l_oApp.m_bCloudStarted = true; l_pG->f_StartCloud(l_oArgs.m_strCloud); }
    // Q313; a scenario says for itself ("developer"), so a test is the same wherever it runs
    if (l_oArgs.m_strScenario.empty())
        if (::cGame* l_pG = l_oApp.m_oSession.f_Game()) l_pG->f_SetDeveloperRun(f_IsDeveloperRun());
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
    // --autoplay: once the game is up, a new game played by itself (docs/gameplay/34 §3); with --scenario, that scene played on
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
            l_oApp.m_oSession.f_Game()->f_AutoBegin(toms::f_AutoProfileFromJson(l_jP), l_oArgs.m_strAutoplayOut, l_oArgs.m_strScenario.empty());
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
    return l_bQuit;
}

}  // namespace toms::next
