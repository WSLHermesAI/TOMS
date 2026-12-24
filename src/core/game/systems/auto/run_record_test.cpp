// run_record_test.cpp -- auto-play's record and its replay without the game (run_record.h, run_replay.h; docs/gameplay/34
// §6): a record written (its run rows, commands, events, a snapshot, the summary) and read back the same; a record of
// another format refused; a replay of it: its commands by update, its pause and speed, a jump back asks for the run again,
// what happens checked against the record (the same: on; another way: it stops and says where); its saved states (§6.7)
// read back, and a jump from the last one before where it goes (the key events still to come counted from there).
// Exits 0 on success.
#include "field_keys.h"
#include "game_names.h"
#include "run_record.h"
#include "run_replay.h"

#include <cstdio>
#include <filesystem>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

namespace {
toms::sRecEvent f_Ev(int l_iU, const char* l_pszKind, const std::string& l_strFloor, const std::string& l_strText) {
    toms::sRecEvent l_oE;
    l_oE.m_iUpdate = l_iU; l_oE.m_iGameMs = l_iU * 33; l_oE.m_strKind = l_pszKind; l_oE.m_strFloor = l_strFloor; l_oE.m_strText = l_strText;
    return l_oE;
}
}  // namespace

int main() {
    namespace fs = std::filesystem;
    const fs::path l_oDir = fs::temp_directory_path() / "toms_run_record_test";
    std::error_code l_oEc;
    fs::remove_all(l_oDir, l_oEc);
    fs::create_directories(l_oDir, l_oEc);
    const std::string l_strPath = (l_oDir / "run.sqlite").u8string();
    {   // write one
        toms::cRunRecord l_oR;
        std::string l_strErr;
        nlohmann::json l_jRun = {{toms::field::g_pszGame, "v1"}, {toms::field::g_pszSeed, 5}, {toms::field::g_pszDtMs, 33},
                                 {toms::field::g_pszProfile, {{toms::field::g_pszName, "t"}, {toms::field::g_pszSeed, 5}}},
                                 {toms::field::g_pszDataHashes, {{"data.enemies", "aaa"}}}};
        CHECK(l_oR.f_Create(l_strPath, l_jRun, l_strErr), "a record is made: " + l_strErr);
        toms::sAutoCmd l_oStep; l_oStep.m_eKind = toms::eAutoCmd::Step; l_oStep.m_iDx = 1;
        toms::sAutoCmd l_oAtk; l_oAtk.m_eKind = toms::eAutoCmd::Attack; l_oAtk.m_bOk = false;
        toms::sAutoCmd l_oItem; l_oItem.m_eKind = toms::eAutoCmd::UseItem; l_oItem.m_strItem = "potion_red";
        l_oR.f_Input(3, 99, l_oStep);
        l_oR.f_Input(10, 330, l_oAtk);
        l_oR.f_Input(10, 330, l_oItem);
        toms::sAutoCmd l_oSpell; l_oSpell.m_eKind = toms::eAutoCmd::Command; l_oSpell.m_eDo = toms::eAutoBattleDo::Spell; l_oSpell.m_iArg = 2;
        l_oR.f_Input(11, 363, l_oSpell);
        l_oR.f_Event(f_Ev(0, toms::rec_event::g_pszFloor, "F01", ""));
        l_oR.f_Event(f_Ev(8, toms::rec_event::g_pszFight, "F01", "slime"));
        l_oR.f_Event(f_Ev(12, toms::rec_event::g_pszFightEnd, "F01", "won"));
        l_oR.f_Flush();
        l_oR.f_Snapshot(0, 0, "F01", {{"hp", 50}});
        l_oR.f_State({4, 132, "F01", {{"hp", 40}}});
        l_oR.f_State({9, 297, "F01", {{"hp", 30}}});
        l_oR.f_Summary(nlohmann::json::array({{{"floor", "F01"}}}));
        l_oR.f_SetRun(toms::field::g_pszStop, "reached F02");
        l_oR.f_Close();
    }
    {   // read it back
        toms::cRunRecord l_oR;
        std::string l_strErr;
        CHECK(l_oR.f_Open(l_strPath, l_strErr), "it opens: " + l_strErr);
        CHECK(l_oR.f_Run().value(toms::field::g_pszFormat, 0) == toms::cRunRecord::g_iFormat, "its format");
        CHECK(l_oR.f_Run().value(toms::field::g_pszGame, std::string()) == "v1" && l_oR.f_Run().value(toms::field::g_pszStop, std::string()) == "reached F02", "its run rows");
        const auto l_vI = l_oR.f_Inputs();
        CHECK(l_vI.size() == 4 && l_vI[0].m_iUpdate == 3 && l_vI[0].m_oCmd.m_eKind == toms::eAutoCmd::Step && l_vI[0].m_oCmd.m_iDx == 1, "a step");
        CHECK(l_vI[1].m_oCmd.m_eKind == toms::eAutoCmd::Attack && !l_vI[1].m_oCmd.m_bOk, "an attack done wrong");
        CHECK(l_vI[2].m_oCmd.m_strItem == "potion_red", "an item");
        CHECK(l_vI[3].m_oCmd.m_eKind == toms::eAutoCmd::Command && l_vI[3].m_oCmd.m_eDo == toms::eAutoBattleDo::Spell && l_vI[3].m_oCmd.m_iArg == 2, "a battle command: what it picked");
        const auto l_vE = l_oR.f_Events();
        CHECK(l_vE.size() == 3 && l_vE[1].m_strText == "slime" && l_vE[1].m_iUpdate == 8, "the events, in order");
        const auto l_vS = l_oR.f_Snapshots();
        CHECK(l_vS.size() == 1 && l_vS[0].m_jState.value("hp", 0) == 50, "a snapshot");
        CHECK(l_oR.f_SummaryJson().size() == 1, "the summary");
        const auto l_vSt = l_oR.f_States();
        CHECK(l_vSt.size() == 2 && l_vSt[1].m_iUpdate == 9 && l_vSt[1].m_iGameMs == 297 && l_vSt[1].m_jState.value("hp", 0) == 30, "the saved states");
    }
    {   // a file that is not a record
        const std::string l_strBad = (l_oDir / "none.sqlite").u8string();
        toms::cRunRecord l_oR;
        std::string l_strErr;
        CHECK(!l_oR.f_Open(l_strBad, l_strErr) && !l_strErr.empty(), "no file: refused");
    }
    {   // a replay of it
        toms::cRunReplay l_oP;
        std::string l_strErr;
        CHECK(l_oP.f_Load(l_oDir.u8string(), "v2", {{"data.enemies", "bbb"}}, l_strErr), "the replay loads: " + l_strErr);
        CHECK(l_oP.f_Warnings().size() == 2, "it says the game and enemies.json changed");
        CHECK(l_oP.f_Paused() && l_oP.f_UpdatesWanted(1000) == 0, "it waits for Play");
        l_oP.f_SetPaused(false);
        CHECK(l_oP.f_UpdatesWanted(66) == 2, "x1: 66 ms of real time is 2 updates of 33");
        int l_iRestarts = 0;
        l_oP.f_SetOnRestart([&]() { l_iRestarts++; l_oP.f_Restarted(); });
        for (int l_iU = 0; l_iU < 4; l_iU++) {
            if (l_iU == 0) l_oP.f_Happened(f_Ev(0, toms::rec_event::g_pszFloor, "F01", ""));
            const auto l_vC = l_oP.f_CommandsAt();
            if (l_iU == 3) CHECK(l_vC.size() == 1 && l_vC[0].m_eKind == toms::eAutoCmd::Step, "update 3: the step");
            else CHECK(l_vC.empty(), "no command at update " + std::to_string(l_iU));
        }
        CHECK(!l_oP.f_Diverged(), "the same so far");
        l_oP.f_SeekTo(1);
        CHECK(l_iRestarts == 1 && l_oP.f_Update() == 0 && l_oP.f_Seeking(), "a jump back: the run again, then fast to it");
        CHECK(l_oP.f_UpdatesWanted(16) == 1, "the jump: the updates up to it");
        l_oP.f_Happened(f_Ev(0, toms::rec_event::g_pszFloor, "F01", ""));
        l_oP.f_CommandsAt();
        CHECK(l_oP.f_UpdatesWanted(16) == 0 && !l_oP.f_Seeking(), "the jump ends there");
        for (int l_iU = 1; l_iU < 8; l_iU++) l_oP.f_CommandsAt();
        l_oP.f_Happened(f_Ev(8, toms::rec_event::g_pszFight, "F01", "bat"));
        CHECK(l_oP.f_Diverged() && l_oP.f_Paused(), "another monster: it stops and says so");
        CHECK(l_oP.f_DivergedWhy().find("slime") != std::string::npos, "it names what the run had");
    }
    {   // a jump from a saved state (§6.7)
        toms::cRunReplay l_oP;
        std::string l_strErr;
        CHECK(l_oP.f_Load(l_oDir.u8string(), "v1", {{"data.enemies", "aaa"}}, l_strErr), "the replay loads again: " + l_strErr);
        CHECK(l_oP.f_States().f_Count() == 2, "with its 2 states");
        CHECK(l_oP.f_RecordHasStates(), "a record with states: the game keeps none of its own (34 §6.7 C)");
        int l_iRestarts = 0, l_iRestoredAt = -1;
        l_oP.f_SetOnRestart([&]() { l_iRestarts++; l_oP.f_Restarted(); });
        l_oP.f_SetOnRestore([&](const toms::sRecState& l_oS) { l_iRestoredAt = l_oS.m_iUpdate; l_oP.f_RestoredTo(l_oS.m_iUpdate); return true; });
        l_oP.f_SetPaused(false);
        l_oP.f_SeekTo(11);
        CHECK(l_iRestoredAt == 9 && l_iRestarts == 0 && l_oP.f_Update() == 9, "forward past a state: from the state at 9");
        CHECK(l_oP.f_UpdatesWanted(16) == 2, "then the 2 updates up to 11");
        l_oP.f_CommandsAt(); l_oP.f_CommandsAt();
        l_oP.f_CommandsAt();
        l_oP.f_Happened(f_Ev(12, toms::rec_event::g_pszFightEnd, "F01", "won"));
        CHECK(!l_oP.f_Diverged(), "the fight's end at 12 is the next key event to come (the floor and the fight were before the state)");
        l_iRestoredAt = -1;
        l_oP.f_SeekTo(3);
        CHECK(l_iRestoredAt == -1 && l_iRestarts == 1 && l_oP.f_Update() == 0, "back before the first state: the run from its start");
        l_oP.f_SeekTo(6, false);
        CHECK(l_iRestoredAt == -1, "a jump asked the long way: no state");
        l_oP.f_SetOnRestore([&](const toms::sRecState&) { return false; });
        l_oP.f_RestoredTo(9);
        l_oP.f_SeekTo(5);
        CHECK(l_iRestarts == 2, "a state that cannot be restored: back the long way");
    }
    fs::remove_all(l_oDir, l_oEc);
    if (g_iFail == 0) std::printf("run_record_test: OK\n");
    return g_iFail == 0 ? 0 : 1;
}
