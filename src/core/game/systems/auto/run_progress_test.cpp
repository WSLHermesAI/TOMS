// run_progress_test.cpp -- an auto-play run's simple log (run_progress.h; docs/gameplay/34 §6.6): the pilot's steps (a floor, a
// fight won, not one lost, the stop), a line there and back, and a file followed while it is written. Exits 0 on success.
#include "auto_pilot.h"
#include "run_progress.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    namespace fs = std::filesystem;
    using toms::eAutoProgress;
    {   // the pilot's steps
        toms::cAutoPilot l_oPilot;
        toms::sAutoProfile l_oP;
        l_oP.m_bStopOnDeath = false;
        l_oPilot.f_Start(l_oP);
        toms::sAutoView l_oV;
        l_oV.m_oFloor.m_iW = l_oV.m_oFloor.m_iH = 5;
        l_oV.m_oFloor.m_vWall.assign(25, 0);
        l_oV.m_oHero.m_iX = l_oV.m_oHero.m_iY = 2;
        l_oV.m_oHero.m_iHp = 90; l_oV.m_oHero.m_iMaxHp = 100; l_oV.m_oHero.m_iLv = 3;
        auto l_fnWalk = [&](const char* l_pszFloor, int l_iN) {
            l_oV.m_oFloor.m_strId = l_pszFloor; l_oV.m_oFloor.m_iN = l_iN;
            l_oV.m_eScreen = toms::eAutoScreen::None; l_oV.m_bWon = l_oV.m_bLost = false;
            l_oPilot.f_Step(l_oV, 33);
        };
        auto l_fnFight = [&](bool l_bWon) {
            l_oV.m_eScreen = toms::eAutoScreen::Battle; l_oV.m_oBattle.m_vFoes = {"bat", "bat"}; l_oV.m_bWon = l_oV.m_bLost = false;
            l_oPilot.f_Step(l_oV, 33);
            (l_bWon ? l_oV.m_bWon : l_oV.m_bLost) = true;
            l_oPilot.f_Step(l_oV, 33);
        };
        l_fnWalk("F01", 1);
        l_fnFight(true);
        l_fnWalk("F01", 1);
        l_fnWalk("F02", 2);
        l_fnFight(false);
        l_oPilot.f_Stop("stopped by hand");
        const std::vector<toms::sAutoProgress>& l_vP = l_oPilot.f_Progress();
        CHECK(l_vP.size() == 4, "two floors, one fight won, the stop; nothing for the fight lost: " + std::to_string(l_vP.size()));
        if (l_vP.size() == 4) {
            CHECK(l_vP[0].m_eKind == eAutoProgress::Floor && l_vP[0].m_strFloor == "F01" && l_vP[0].m_iLv == 3 && l_vP[0].m_iHp == 90 && l_vP[0].m_iMaxHp == 100, "the first floor, and the hero");
            CHECK(l_vP[1].m_eKind == eAutoProgress::Clear && l_vP[1].m_strFloor == "F01" && l_vP[1].m_strText == "bat+bat", "the monsters cleared");
            CHECK(l_vP[2].m_eKind == eAutoProgress::Floor && l_vP[2].m_strFloor == "F02" && l_vP[2].m_iGameMs > l_vP[1].m_iGameMs, "the next floor, later");
            CHECK(l_vP[3].m_eKind == eAutoProgress::Stop && l_vP[3].m_strText == "stopped by hand", "how it stopped");
        }
    }
    {   // a line there and back
        toms::sAutoProgress l_oP, l_oQ;
        l_oP.m_eKind = eAutoProgress::Stop; l_oP.m_iGameMs = 65000; l_oP.m_strFloor = "F09"; l_oP.m_strText = "a\ttab\nand a line";
        CHECK(toms::f_ProgressFromLine(toms::f_ProgressToLine(l_oP), l_oQ) && l_oQ.m_eKind == l_oP.m_eKind && l_oQ.m_iGameMs == 65000 && l_oQ.m_strFloor == "F09" &&
                  l_oQ.m_strText == "a tab and a line", "a stop line, kept on one line");
        CHECK(!toms::f_ProgressFromLine("", l_oQ) && !toms::f_ProgressFromLine("12\tfloor\tF01\t3", l_oQ) && !toms::f_ProgressFromLine("1\tx\tF01\ty", l_oQ), "not a line of it");
    }
    {   // a file followed while it is written
        const fs::path l_oDir = fs::temp_directory_path() / "toms_run_progress_test";   // name-ok (the test's own folder)
        std::error_code l_oEc;
        fs::remove_all(l_oDir, l_oEc);
        fs::create_directories(l_oDir, l_oEc);
        toms::cRunProgressReader l_oR(l_oDir.u8string());
        CHECK(l_oR.f_ReadNew().empty(), "no file yet: nothing");
        toms::cRunProgressWriter l_oW;
        l_oW.f_Open(l_oDir.u8string());
        std::vector<toms::sAutoProgress> l_vAll(1);
        l_vAll[0].m_strFloor = "F01";
        l_oW.f_Follow(l_vAll);
        CHECK(l_oR.f_ReadNew().size() == 1 && l_oR.f_ReadNew().empty(), "one line, read once, while the run holds the file");
        l_vAll.resize(3);
        l_vAll[2].m_strFloor = "F03";
        l_oW.f_Follow(l_vAll);
        const auto l_vNew = l_oR.f_ReadNew();
        CHECK(l_vNew.size() == 2 && l_vNew[1].m_strFloor == "F03", "only the new ones");
        l_oW.f_Close();
        const std::string l_strLine = toms::f_ProgressToLine(l_vAll[2]);
        std::ofstream(l_oDir / "progress.txt", std::ios::binary | std::ios::app) << l_strLine.substr(0, 5);   // name-ok
        CHECK(l_oR.f_ReadNew().empty(), "half a line: not yet");
        std::ofstream(l_oDir / "progress.txt", std::ios::binary | std::ios::app) << l_strLine.substr(5) << "\n";   // name-ok
        const auto l_vLate = l_oR.f_ReadNew();
        CHECK(l_vLate.size() == 1 && l_vLate[0].m_strFloor == "F03", "and whole when its rest came");
        fs::remove_all(l_oDir, l_oEc);
    }
    if (g_iFail == 0) std::printf("run_progress_test: all passed\n");
    return g_iFail == 0 ? 0 : 1;
}
