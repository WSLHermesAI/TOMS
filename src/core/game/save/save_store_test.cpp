// save_store_test.cpp -- the save folders (docs/gameplay/55): the categories, a power cut at every step of a save, damaged
// files, old and newer saves, the background writer, when the autosave writes. Exits 0 on success.
#include "save_clock.h"
#include "save_names.h"
#include "save_slots.h"
#include "save_writer.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

using namespace toms;
namespace fs = std::filesystem;

static int g_iFail = 0;
#define CHECK(cond, msg) do { if(!(cond)){ printf("FAIL: %s\n", msg); g_iFail++; } } while(0)

namespace {

const std::string g_strDir = "save_store_test_slots";

void f_Put(const std::string& l_strPath, const std::string& l_strText) { std::ofstream l_oF(l_strPath, std::ios::binary | std::ios::trunc); l_oF << l_strText; }
std::string f_File(int l_iSlot, const std::string& l_strName) { return f_SlotFolder(g_strDir, l_iSlot) + "/" + l_strName; }
std::string f_Tower(const std::string& l_strFloor) { return l_strFloor[0] == 'N' ? "later" : ""; }
std::string f_EventTower(const std::string& l_strEvent) { return l_strEvent.rfind("ev_n", 0) == 0 ? "later" : ""; }
std::string f_DataTower(const std::string& l_strName) { return l_strName.rfind("n1", 0) == 0 ? "later" : ""; }
const sTowerOf g_oTowerOf{f_Tower, f_EventTower, f_DataTower};

sRunSaveData f_Run(int l_iGold, bool l_bChestOpen) {   // the chest's gold and the chest: in two files that must agree
    sRunSaveData l_oR;
    l_oR.m_strCurrentStageId = "F03";
    l_oR.m_oPlayer.m_iGold = l_iGold;
    if (l_bChestOpen) l_oR.m_mapEntityStatus["F03#o7"] = "Opened";
    l_oR.m_mapEntityStatus["F01|2,3"] = "Defeated";
    l_oR.m_mapEntityStatus["N02#o1"] = "Collected";
    l_oR.m_mapFogSeen["N02"] = "2x2:f";
    l_oR.m_vClearedFloors = {"F01", "N01"};
    l_oR.m_mapFlags = {{"town.quest_done.rebuild_shop", true}, {"met_elder", true}};
    l_oR.m_mapVars = {{"town.work.chop", 2}, {"elder_trust", 5}};
    l_oR.m_jMissions["m_a"] = {{"state", "active"}};
    return l_oR;
}

void f_TestParts() {
    sMetaSaveData l_oM;
    l_oM.m_vEndingsSeen = {"e_home"};
    sRunSaveData l_oR = f_Run(100, true);
    l_oR.m_jDungeon = {{"best", 4}};
    l_oR.m_vEventsStarted = l_oR.m_vEventsFinished = {"ev_bell", "ev_n1_boss", "ev_library", "ev_n1_sign"};   // one tower, the other, back again
    l_oR.m_mapEventCounts = {{"ev_bell", 2}, {"ev_n1_boss", 1}};
    l_oR.m_mapFlags["event_ev_n1_boss"] = l_oR.m_mapFlags["n1.saved"] = l_oR.m_mapFlags["event_ev_bell"] = true;
    l_oR.m_mapVars["n1_tourists"] = 3;
    const nlohmann::json l_jMeta = f_ToJson(l_oM), l_jRun = f_ToJson(l_oR);
    const tSaveParts l_map = f_SplitSave(l_jMeta, l_jRun, g_oTowerOf);
    for (const char* l_pszN : {"SlotHero", "SlotStage_orphan", "SlotStage_later", "SlotStage_dungeon", "SlotEvent_orphan", "SlotEvent_later", "SlotShared", "SlotTown_orphan", "SlotMeta"}) CHECK(l_map.count(l_pszN) == 1, l_pszN);
    CHECK(l_map.size() == 9, "and no other file");
    CHECK(l_map.at("SlotStage_later")["entityStatus"].size() == 1 && l_map.at("SlotStage_orphan")["entityStatus"].size() == 2, "each tower's floors in its own file");
    CHECK(l_map.at("SlotTown_orphan")["flags"].size() == 1 && l_map.at("SlotTown_orphan")["vars"].size() == 1 && !l_map.at("SlotEvent_orphan")["flags"].contains("town.quest_done.rebuild_shop"), "the town's flags and variables in the town's file");
    const nlohmann::json &l_jFirst = l_map.at("SlotEvent_orphan"), &l_jLater = l_map.at("SlotEvent_later");
    CHECK(l_jFirst["eventsFinished"] == nlohmann::json({"ev_bell", "ev_library"}) && l_jLater["eventsFinished"] == nlohmann::json({"ev_n1_boss", "ev_n1_sign"}), "each tower's events in its own file");
    CHECK(l_jFirst["eventCounts"].size() == 1 && l_jFirst["flags"].size() == 2 && l_jLater["flags"].size() == 2 && l_jLater["vars"].size() == 1, "with its counts, flags and variables");
    CHECK(l_map.at("SlotShared").contains("missions") && !l_map.at("SlotShared").contains("flags"), "the missions are shared");
    sRunSaveData l_oMore = l_oR;
    l_oMore.m_vEventsFinished.push_back("ev_n1_last");
    CHECK(f_SplitSave(l_jMeta, f_ToJson(l_oMore), g_oTowerOf).at("SlotEvent_orphan") == l_jFirst, "an event of one tower leaves the other tower's file as it is");
    nlohmann::json l_jM2, l_jR2;
    f_JoinSave(l_map, l_jM2, l_jR2);
    CHECK(l_jM2 == l_jMeta && l_jR2["clearedFloors"].size() == 2, "the meta part comes back");
    l_jR2["clearedFloors"] = l_jRun["clearedFloors"];   // (the same floors, by tower)
    CHECK(l_jR2["eventsFinished"] == l_jRun["eventsFinished"] && l_jR2["eventsStarted"] == l_jRun["eventsStarted"] && !l_jR2.contains("listOrder"), "the events in the order they happened");
    CHECK(f_ToJson(f_RunFromJson(l_jR2)) == l_jRun, "the run comes back whole");
    nlohmann::json l_jNew = l_jRun;
    l_jNew["something_new"] = {{"a", 1}};
    CHECK(f_SplitSave(l_jMeta, l_jNew).at("SlotShared").contains("something_new"), "a field nobody listed is still saved");
}

bool f_Save(int l_iGold, bool l_bChest, cSaveStore* l_pStore = nullptr) { return f_WriteSlotSave(g_strDir, 1, sMetaSaveData{}, f_Run(l_iGold, l_bChest), 60, "2027-01-01 10:00:00", "F03", g_oTowerOf, l_pStore); }

// The save in the slot: 1 = gold 10 and the chest shut, 2 = gold 110 and the chest open, 3 = gold 210, 0 = none, -1 = a mix
int f_Which() {
    sMetaSaveData l_oM;
    sRunSaveData l_oR;
    if (!f_ReadSlotSave(g_strDir, 1, l_oM, l_oR)) return 0;
    const bool l_bOpen = l_oR.m_mapEntityStatus.count("F03#o7") > 0;
    if (l_oR.m_mapEntityStatus.count("N02#o1") == 0 || !l_oR.m_mapFlags.count("met_elder")) return -1;
    if (l_oR.m_oPlayer.m_iGold == 10) return l_bOpen ? -1 : 1;
    if (!l_bOpen) return -1;
    return l_oR.m_oPlayer.m_iGold == 110 ? 2 : l_oR.m_oPlayer.m_iGold == 210 ? 3 : -1;
}

// The power goes out before every single step of save 2 in turn: save 1 or save 2, never a mix; then a second cut in the
// next save, and a whole one
void f_TestCuts() {
    int l_nCuts = 0;
    for (int l_iCut = 0;; l_iCut++) {
        fs::remove_all(g_strDir);
        CHECK(f_Save(10, false), "save 1 written");
        int l_iStep = 0;
        cSaveStore l_oS;
        l_oS.m_fnCut = [&] { return l_iStep++ == l_iCut; };
        if (f_Save(110, true, &l_oS)) break;   // no step left to cut
        l_nCuts++;
        const int l_iGot = f_Which();
        CHECK(l_iGot == 1 || l_iGot == 2, "a cut leaves a whole save");
        CHECK(!f_SummarizeSlot(g_strDir, 1).m_bDamaged, "and the slot is listed");
        for (int l_iAgain = 0;; l_iAgain++) {   // the game starts again and its next save is cut too
            const fs::path l_oKeep = g_strDir + "_keep";
            fs::remove_all(l_oKeep);
            fs::copy(g_strDir, l_oKeep, fs::copy_options::recursive);
            int l_iStep2 = 0;
            cSaveStore l_oS2;
            l_oS2.m_fnCut = [&] { return l_iStep2++ == l_iAgain; };
            const bool l_bWhole = f_Save(210, true, &l_oS2);
            const int l_iThen = f_Which();
            CHECK(l_bWhole ? l_iThen == 3 : (l_iThen == l_iGot || l_iThen == 3), "a second cut: the save that was there, or the new one");
            fs::remove_all(g_strDir);
            fs::copy(l_oKeep, g_strDir, fs::copy_options::recursive);
            fs::remove_all(l_oKeep);
            if (l_bWhole) break;
        }
    }
    CHECK(l_nCuts >= 8, "every step was cut");
    CHECK(f_Which() == 2, "uncut: save 2");
}

void f_TestDamage() {
    fs::remove_all(g_strDir);
    cSaveStore l_oS;
    f_Save(10, false, &l_oS);
    f_Save(110, true, &l_oS);
    CHECK(l_oS.f_FilesWritten() == 2, "only the hero and that tower's floors were written");
    CHECK(f_Save(110, true, &l_oS) && l_oS.f_FilesWritten() == 0, "nothing changed: no category written");
    f_Save(210, true, &l_oS);
    f_Put(f_File(1, "SlotHero.json"), "{\"save\": 4, \"da");   // the disk broke it
    sSlotSummary l_oSum = f_SummarizeSlot(g_strDir, 1);
    CHECK(l_oSum.m_bExists && l_oSum.m_bFromBackup && l_oSum.m_iGold == 110 && f_Which() == 2, "a damaged file: the save before, whole, and said so");
    f_Put(f_File(1, "SlotIndex.json"), "not json");
    CHECK(f_Which() == 2 && f_SummarizeSlot(g_strDir, 1).m_bFromBackup, "a damaged index: the same");
    CHECK(f_Save(210, true) && f_Which() == 3 && !f_SummarizeSlot(g_strDir, 1).m_bFromBackup, "the next save heals the slot");
    f_Put(f_File(1, "SlotIndex.json"), "not json");
    f_Put(f_File(1, "SlotIndex.backup.json"), "{}");
    l_oSum = f_SummarizeSlot(g_strDir, 1);
    CHECK(!l_oSum.m_bExists && l_oSum.m_bDamaged && f_FirstEmptySlot(g_strDir, 3) == 2, "nothing readable is damaged, never empty");
    f_Put(f_File(1, "mine.txt"), "x");
    CHECK(f_DeleteSlot(g_strDir, 1) && !f_SlotExists(g_strDir, 1) && fs::exists(f_File(1, "mine.txt")), "a slot deleted: the game's files only");
}

void f_TestVersions() {
    fs::remove_all(g_strDir);
    f_Save(10, false);
    nlohmann::json l_jIndex = f_ReadJsonFileSafe(f_File(1, "SlotIndex.json"));
    l_jIndex["saveVersion"] = g_iSlotSaveVersion + 1;
    f_Put(f_File(1, "SlotIndex.json"), l_jIndex.dump());
    sMetaSaveData l_oM;
    sRunSaveData l_oR;
    sSlotLoadInfo l_oInfo;
    CHECK(f_ReadSlotSave(g_strDir, 1, l_oM, l_oR, nullptr, nullptr, &l_oInfo) && l_oInfo.m_bNewer && f_SummarizeSlot(g_strDir, 1).m_bNewer, "a newer save loads, marked");
    CHECK(f_SlotIsNewer(g_strDir, 1) && !f_Save(110, true) && f_Which() == 1, "and is never written over");
    CHECK(!f_HasOldSaves(g_strDir, 8), "nor told as old");
    f_Put(g_strDir + "/slot2.json", "{\"saveVersion\": 1}");   // from before the folders
    f_Put(g_strDir + "/slot2.json.bak", "{}");
    f_Put(g_strDir + "/settings.json", "{}");
    CHECK(f_HasOldSaves(g_strDir, 8) && !f_SummarizeSlot(g_strDir, 2).m_bExists, "a one-file save is old: told, not listed");
    f_DeleteOldSaves(g_strDir, 8);
    CHECK(!f_HasOldSaves(g_strDir, 8) && !fs::exists(g_strDir + "/slot2.json.bak") && fs::exists(g_strDir + "/settings.json") && f_Which() == 1, "deleted: only the old saves");
    l_jIndex["saveVersion"] = g_iSlotSaveVersion - 1;
    f_Put(f_File(1, "SlotIndex.json"), l_jIndex.dump());
    CHECK(f_HasOldSaves(g_strDir, 8) && f_Which() == 0, "a folder of an older format is old too");
    f_DeleteOldSaves(g_strDir, 8);
    CHECK(!fs::exists(f_SlotFolder(g_strDir, 1)), "and goes with its folder");
}

void f_TestWriter() {
    fs::remove_all(g_strDir);
    {
        cSaveWriter l_oW;
        for (int l_iI = 1; l_iI <= 20; l_iI++) l_oW.f_Ask({g_strDir, 1, {}, f_Run(l_iI == 20 ? 110 : l_iI, true), l_iI, "2027-01-01 10:00:00", "F03", g_oTowerOf});
        l_oW.f_Wait();
        CHECK(f_Which() == 2 && !l_oW.f_TakeFailed(), "many saves asked for: the last one is on the disk");
        l_oW.f_Ask({g_strDir, 1, {}, f_Run(210, true), 99, "2027-01-01 10:00:00", "F03", g_oTowerOf});
    }
    CHECK(f_Which() == 3, "the writer's end writes what still waited");
    cSaveWriter l_oW;
    f_Put(g_strDir + "/slot3", "a file where the folder should be");
    l_oW.f_Ask({g_strDir, 3, {}, f_Run(10, false), 1, "", "F03", g_oTowerOf});
    l_oW.f_Wait();
    CHECK(l_oW.f_TakeFailed() && !l_oW.f_TakeFailed(), "a save that cannot be written is told once");
}

void f_TestClock() {
    cSaveClock l_oC;
    l_oC.f_Set(30.0, 120.0);
    CHECK(!l_oC.f_Tick(200000), "nothing changed: nothing to write");
    l_oC.f_Changed();
    CHECK(!l_oC.f_Tick(29000), "29 quiet seconds: not yet");
    l_oC.f_Changed();
    CHECK(!l_oC.f_Tick(29000) && l_oC.f_Tick(1000), "30 quiet seconds after the last change");
    l_oC.f_Clean();
    CHECK(!l_oC.f_Tick(200000) && !l_oC.f_Dirty(), "written: quiet again");
    int l_iSeconds = 0;
    for (l_oC.f_Changed(); l_iSeconds < 500; l_iSeconds++, l_oC.f_Changed()) if (l_oC.f_Tick(1000)) break;
    CHECK(l_iSeconds == 119, "changes every second (walking): written after 120 s all the same");
}

}  // namespace

int main() {
    f_TestParts();
    f_TestCuts();
    f_TestDamage();
    f_TestVersions();
    f_TestWriter();
    f_TestClock();
    std::error_code l_oEc;
    fs::remove_all(g_strDir, l_oEc);
    if (g_iFail == 0) { printf("save_store_test: ALL PASS\n"); return 0; }
    printf("save_store_test: %d CHECK(s) FAILED\n", g_iFail);
    return 1;
}
