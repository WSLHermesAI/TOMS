// launch_args.cpp -- see launch_args.h.
#include "launch_args.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace toms::next {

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

void f_ParseTilts(const std::string& l_strList, sArgs& l_oA) {
    for (size_t l_nPos = 0; l_nPos < l_strList.size();) {
        const size_t l_nEnd = std::min(l_strList.find(',', l_nPos), l_strList.size());
        float l_fD = 0; int l_iF = 0;
        if (std::sscanf(l_strList.substr(l_nPos, l_nEnd - l_nPos).c_str(), "%f@%d", &l_fD, &l_iF) == 2) l_oA.m_vTilts.push_back({l_fD, l_iF});
        l_nPos = l_nEnd + 1;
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
        else if (const char* l_pszV = l_fnValue(l_strS, "--tilt=")) f_ParseTilts(l_pszV, l_oA);
        else if (const char* l_pszV = l_fnValue(l_strS, "--drag=")) f_ParseDrags(l_pszV, l_oA);
        else if (const char* l_pszV = l_fnValue(l_strS, "--fixed-dt=")) l_oA.m_iFixedDtMs = std::atoi(l_pszV);
        else if (const char* l_pszV = l_fnValue(l_strS, "--anim=")) l_oA.m_strAnim = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--anim-crowd=")) l_oA.m_iAnimCrowd = std::atoi(l_pszV);
        else if (l_strS == "--bench") l_oA.m_bBench = true;
        else if (const char* l_pszV = l_fnValue(l_strS, "--vram-limit=")) l_oA.m_iVramLimitMb = std::max(0, std::atoi(l_pszV));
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
        else if (l_strS.rfind("--cloud=", 0) == 0) l_oA.m_strCloud = l_strS.substr(8);
        else if (l_strS == "--skip-start-story") l_oA.m_bSkipStartStory = true;
        else if (const char* l_pszV = l_fnValue(l_strS, "--fx-gpu-threshold=")) l_oA.m_iFxGpuThreshold = std::max(0, std::atoi(l_pszV));
        else if (const char* l_pszV = l_fnValue(l_strS, "--title-scene=")) l_oA.m_strTitleScene = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--battle-3d=")) l_oA.m_strBattle3D = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--battle-3d-wait=")) l_oA.m_strBattle3DWait = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--ui-scale=")) l_oA.m_fUiScale = (float)std::atof(l_pszV);
        else if (l_strS == "--phone") l_oA.m_bPhone = true;
        else if (const char* l_pszV = l_fnValue(l_strS, "--resize=")) { int l_iF = 0, l_iW = 0, l_iH = 0; if (std::sscanf(l_pszV, "%d:%dx%d", &l_iF, &l_iW, &l_iH) == 3 && l_iW >= 200 && l_iH >= 200) { l_oA.m_iResizeFrame = l_iF; l_oA.m_iResizeW = l_iW; l_oA.m_iResizeH = l_iH; } }
        else if (const char* l_pszV = l_fnValue(l_strS, "--window=")) { int l_iW = 0, l_iH = 0; if (std::sscanf(l_pszV, "%dx%d", &l_iW, &l_iH) == 2 && l_iW >= 200 && l_iH >= 200) { l_oA.m_iWindowW = l_iW; l_oA.m_iWindowH = l_iH; } }
        else if (const char* l_pszV = l_fnValue(l_strS, "--design=")) { if (std::string(l_pszV) == "default") l_oA.f_Design(toms::sCanvas{}); unsigned l_uW = 0, l_uH = 0; if (std::sscanf(l_pszV, "%ux%u", &l_uW, &l_uH) == 2 && l_uW >= 320 && l_uH >= 320) { l_oA.m_uDesignW = l_uW; l_oA.m_uDesignH = l_uH; } }
        else if (const char* l_pszV = l_fnValue(l_strS, "--battle-tuning=")) l_oA.m_bDefaultBattleTuning = std::string(l_pszV) == "default";
        else if (l_strS == "--battle-log") l_oA.m_bBattleLog = true;
        else if (const char* l_pszV = l_fnValue(l_strS, "--stair-lock=")) l_oA.m_strStairLock = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--goto=")) l_oA.m_strGotoFloor = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--stream-test=")) l_oA.m_strStreamTest = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--stream-speed=")) l_oA.m_dStreamMbPerSec = std::atof(l_pszV);
        else if (const char* l_pszV = l_fnValue(l_strS, "--stream-late=")) l_oA.m_iStreamLate = std::atoi(l_pszV);
        else if (const char* l_pszV = l_fnValue(l_strS, "--stream-astc=")) l_oA.m_bStreamAstc = std::string(l_pszV) != "off";
        else if (const char* l_pszV = l_fnValue(l_strS, "--scenario=")) l_oA.m_strScenario = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--arena=")) l_oA.m_strArena = l_pszV;
        else if (l_strS == "--scenario-test") l_oA.m_bScenarioTest = true;
        else if (l_strS == "--show-window") l_oA.m_bShowWindow = true;
        else if (const char* l_pszV = l_fnValue(l_strS, "--autoplay=")) l_oA.m_strAutoplay = l_pszV;
        else if (const char* l_pszV = l_fnValue(l_strS, "--autoplay-out=")) l_oA.m_strAutoplayOut = l_pszV;
        else if (l_strS == "--sim") l_oA.m_bSim = true;
        else if (l_strS == "--sim-draw") { l_oA.m_bSim = true; l_oA.m_bSimDraw = true; }
        else if (l_strS == "--autoplay-quit") l_oA.m_bAutoplayQuit = true;
        else if (const char* l_pszV = l_fnValue(l_strS, "--perf-record=")) l_oA.m_strPerfRecord = l_pszV;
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
    if (!l_oA.m_strReplay.empty()) {   // a replay is set up as its run was (below): no opening story, its canvas
        if (l_oA.m_strBattle3D.empty()) l_oA.m_strBattle3D = l_oA.m_bReplayCheck ? "off" : "on";   // (watched, or only checked)
        l_oA.m_bSkipStartStory = true;
        if (l_oA.m_uDesignW == 0) l_oA.f_Design(toms::g_oReplayCanvas);
        if (l_oA.m_bReplayCheck) l_oA.m_bVsync = false;
    }
    // Its performance recorded: as fast as it can, so the numbers say how much is left. Waiting for the screen would hide that,
    // and make each of the video's pictures cost four of its frames (docs/engine/35 §3).
    if (!l_oA.m_strPerfRecord.empty()) l_oA.m_bVsync = false;
    if (l_oA.m_bSim) {   // an offscreen run: a fixed step (no frame cap), no opening story
        if (l_oA.m_iFixedDtMs <= 0) l_oA.m_iFixedDtMs = 33;
        if (l_oA.m_strBattle3D.empty()) l_oA.m_strBattle3D = l_oA.m_bSimDraw ? "on" : "off";
        l_oA.m_bSkipStartStory = true;
        l_oA.m_bVsync = false;
        // one design canvas for every run and its replay: the battle reads the UI's layout (docs/gameplay/34 §4)
        if (l_oA.m_uDesignW == 0) l_oA.f_Design(toms::g_oReplayCanvas);
    }
    // a scripted scenario: its clicks are design points, so its canvas is never the window's (the same by hand and as a test)
    if (l_oA.m_bScenarioTest && l_oA.m_uDesignW == 0) l_oA.f_Design(toms::sCanvas{});
    return l_oA;
}

}  // namespace toms::next
