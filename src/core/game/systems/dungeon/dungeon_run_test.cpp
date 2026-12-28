// dungeon_run_test.cpp -- dungeon_run.h on data/dungeon.json's tower: its floors' ids; every floor of 40 climbs made, the
// same for the same seed, linked to the floors beside it, the first with no way down; a boss's floor: the boss just before
// the way up, its hall round it open and free of other monsters; a climb kept through a save. Runs in assets/. Exits 0 on success.
#include "dungeon_run.h"
#include "tower_state.h"

#include <json.hpp>

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); if (++g_iFail > 20) return 1; } } while (0)

namespace {
// Where a legend's kind stands; false: nowhere
bool f_At(const nlohmann::json& l_jStage, const std::string& l_strKind, int& l_iX, int& l_iY) {
    for (const auto& [l_strLetter, l_jKind] : l_jStage["legend"].items()) {   // name-ok
        if (l_jKind != l_strKind) continue;
        for (size_t l_nY = 0; l_nY < l_jStage["tiles"].size(); l_nY++) {      // name-ok
            const size_t l_nX = l_jStage["tiles"][l_nY].get<std::string>().find(l_strLetter);   // name-ok
            if (l_nX != std::string::npos) { l_iX = (int)l_nX; l_iY = (int)l_nY; return true; }
        }
    }
    return false;
}
}  // namespace

int main() {
    std::ifstream l_oIn("data/dungeon.json", std::ios::binary);
    const nlohmann::json l_jData = nlohmann::json::parse(l_oIn, nullptr, false);
    toms::cDungeonRun l_oRun, l_oAgain;
    CHECK(l_oRun.f_Load(l_jData) && l_oAgain.f_Load(l_jData), "data/dungeon.json");
    if (g_iFail) return 1;
    for (toms::cDungeonRun* l_pR : {&l_oRun, &l_oAgain}) l_pR->f_SetOnMonsters([](int) { return std::vector<std::string>{"slime", "bat"}; });   // name-ok
    const int l_iFloors = l_oRun.f_Floors();
    CHECK(l_iFloors == 10 && l_oRun.f_Stamina() == 1, "10 floors, a fight costs 1 stamina");
    CHECK(toms::cDungeonRun::f_Id(3) == "D03" && toms::cDungeonRun::f_FloorOf("D10") == 10, "the floors' ids");
    CHECK(!toms::cDungeonRun::f_FloorOf("F03") && !toms::cDungeonRun::f_FloorOf("Dx3") && !toms::cDungeonRun::f_FloorOf("D"), "another floor's id is not one");
    CHECK(l_oRun.f_Ids(6).size() == 5 && l_oRun.f_Ids(6).front() == "D06", "a climb from floor 6");
    CHECK(!l_oRun.f_Has("D01") && !l_oRun.f_Stage("D01"), "no floor before a climb");
    int l_iBosses = 0;
    for (unsigned l_uSeed = 1; l_uSeed <= 40; l_uSeed++) {
        const int l_iFrom = l_uSeed % 2 ? 1 : 6;
        l_oRun.f_Begin(l_iFrom, l_uSeed);
        l_oAgain.f_Begin(l_iFrom, l_uSeed);
        for (const std::string& l_strId : l_oRun.f_Ids(l_iFrom)) {
            const std::string l_strWho = l_strId + " seed " + std::to_string(l_uSeed);
            const nlohmann::json* const l_pS = l_oRun.f_Stage(l_strId);
            CHECK(l_pS != nullptr, l_strWho + ": no floor");
            if (!l_pS) continue;
            const nlohmann::json& l_jS = *l_pS;
            const int l_iN = toms::cDungeonRun::f_FloorOf(l_strId);
            if (l_uSeed <= 4) CHECK(*l_oAgain.f_Stage(l_strId) == l_jS, l_strWho + ": the same seed, another floor");
            CHECK(l_jS["id"] == l_strId && l_jS["dungeon"] == l_iN, l_strWho + ": its id");                                                       // name-ok
            CHECK(l_jS["connect"]["up"] == toms::cDungeonRun::f_Id(l_iN + 1), l_strWho + ": the way up");                                          // name-ok
            const std::string l_strLook = l_oRun.f_Floor(l_strId)->m_strLook;   // its own theme
            CHECK(!l_strLook.empty() && l_jS["theme"] == l_strLook, l_strWho + ": its theme");                // name-ok
            int l_iX = 0, l_iY = 0, l_iUpX = 0, l_iUpY = 0;
            CHECK(f_At(l_jS, "stairs_up", l_iUpX, l_iUpY), l_strWho + ": stairs up");                                                             // name-ok
            CHECK(f_At(l_jS, "stairs_down", l_iX, l_iY) == (l_iN > l_iFrom), l_strWho + ": stairs down on every floor but the climb's first");     // name-ok
            const std::string l_strBoss = l_oRun.f_Floor(l_strId)->m_strBoss;
            CHECK(!l_strBoss.empty() && l_jS["boss"] == l_strBoss && l_jS["bossNumbers"]["hp"].get<int>() > 0, l_strWho + ": a boss with its own numbers on every floor");   // name-ok
            if (l_strBoss.empty()) continue;
            CHECK(f_At(l_jS, "monster:" + l_strBoss, l_iX, l_iY), l_strWho + ": the boss");                                                       // name-ok
            CHECK(std::abs(l_iX - l_iUpX) <= 2 && std::abs(l_iY - l_iUpY) <= 2, l_strWho + ": the boss is not before the way up");
            int l_iOpen = 0;
            for (int l_iDy = -5; l_iDy <= 5; l_iDy++)
                for (int l_iDx = -5; l_iDx <= 5; l_iDx++) {
                    const int l_iTx = l_iUpX + l_iDx, l_iTy = l_iUpY + l_iDy;
                    if (l_iDx * l_iDx + l_iDy * l_iDy > 25 || l_iTx < 1 || l_iTy < 1 || l_iTx >= l_jS["width"].get<int>() - 1 || l_iTy >= l_jS["height"].get<int>() - 1) continue;   // name-ok
                    const char l_cT = l_jS["tiles"][(size_t)l_iTy].get<std::string>()[(size_t)l_iTx];                                             // name-ok
                    if (l_cT == '#') continue;
                    l_iOpen++;
                    const std::string l_strKind = l_jS["legend"].value(std::string(1, l_cT), std::string());                                      // name-ok
                    CHECK(l_strKind.rfind("monster:", 0) != 0 || l_strKind == "monster:" + l_strBoss, l_strWho + ": " + l_strKind + " in the boss's hall");   // name-ok
                }
            CHECK(l_iOpen >= 30, l_strWho + ": the hall is " + std::to_string(l_iOpen) + " tiles");
            l_iBosses++;
        }
    }
    CHECK(l_iBosses == 300, "a boss on every floor");   // (20 climbs of 10 floors, 20 of 5)

    // a climb kept through a save: the same floors, the tile, the climb's numbers
    l_oRun.f_Begin(1, 77);
    const nlohmann::json l_jFirst = *l_oRun.f_Stage("D01"), l_jSecond = *l_oRun.f_Stage("D02");
    l_oRun.f_Reached("D02");
    toms::sClimb l_oC;
    l_oC.m_bOn = true; l_oC.m_strChapter = "d_01"; l_oC.m_vFloors = l_oRun.f_Ids(1); l_oC.m_iMonsters = 7; l_oC.m_iGold0 = 50; l_oC.m_llStart = 1000; l_oC.m_setFloors = {"D01", "D02"};   // name-ok
    const nlohmann::json l_jSaved = nlohmann::json::parse(l_oRun.f_Save(toms::f_ClimbToJson(l_oC, 1600), 9, 12).dump());
    toms::cDungeonRun l_oLater;
    l_oLater.f_Load(l_jData);
    l_oLater.f_Restore(l_jSaved);
    CHECK(l_oLater.f_Best() == 2 && l_oLater.f_Has("D02") && l_oLater.f_SavedX() == 9 && l_oLater.f_SavedY() == 12, "the record, the climb and the tile come back");
    CHECK(*l_oLater.f_Stage("D01") == l_jFirst && *l_oLater.f_Stage("D02") == l_jSecond, "the floors come back as they were");
    const toms::sClimb l_oB = toms::f_ClimbFromJson(l_oLater.f_SavedClimb(), 90000);
    CHECK(l_oB.m_bOn && l_oB.m_strChapter == l_oC.m_strChapter && l_oB.m_vFloors == l_oC.m_vFloors && l_oB.m_iMonsters == 7 && l_oB.m_iGold0 == 50 && l_oB.m_setFloors == l_oC.m_setFloors, "the climb's numbers come back");
    CHECK(l_oB.m_llStart == 90000 - 600, "the hours the game was closed are not the climb's");
    l_oRun.f_Restore(l_oRun.f_Save(nlohmann::json(), 0, 0));   // saved after the climb
    CHECK(l_oRun.f_Best() == 2 && !l_oRun.f_Has("D01") && !l_oRun.f_SavedClimb().is_object(), "only the record without a climb");
    l_oRun.f_Restore(nlohmann::json());
    CHECK(l_oRun.f_Best() == 0, "a new run has no record");
    if (!g_iFail) std::printf("dungeon_run: ok\n");
    return g_iFail ? 1 : 0;
}
