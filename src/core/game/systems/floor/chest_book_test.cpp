// chest_book_test.cpp -- chest_book.h: the locked chests' data and rules (Q32), and the shipped data/chests.json with its
// reveal events (data/events/chests/): every chest on a plain tile of its floor, its keys real items, one
// "monsterDied" event a chest, linked from one monster on that floor. Runs from assets/. Exits 0 on success.
#include "event_files.h"
#include "chest_book.h"

#include <json.hpp>

#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

static nlohmann::json f_ReadJson(const std::string& l_strPath) {
    std::ifstream l_oF(l_strPath);
    if (!l_oF) return nlohmann::json();
    try { return nlohmann::json::parse(l_oF); } catch (...) { return nlohmann::json(); }
}

int main() {
    // ---- the rules ----
    toms::cChestBook l_oB;
    l_oB.f_Load(nlohmann::json::parse(R"({
        "goldPerFloor": 100, "sound": "sfx.wand_hint",
        "levels": [
            { "level": 1, "name": "chest.level_bronze", "key": "key_b", "items": [{ "item": "potion_blue", "count": 3 }], "color": [0.5, 0.25, 0.1] },
            { "level": 2, "name": "chest.level_iron", "key": "key_i", "items": [{ "item": "gem_def" }, { "count": 2 }] },
            { "name": "no level number: left out" }
        ],
        "chests": {
            "_comment": "not a chest",
            "c5":  { "floor": "F05", "at": [8, 14], "level": 1 },
            "c10": { "floor": "F10", "at": [1, 2], "level": 2, "keys": ["key_tower", "key_i"], "gold": 77 },
            "bad": { "floor": "F15", "level": 1 },
            "nokey": { "floor": "F15", "at": [1, 1], "level": 9 }
        }
    })"));
    CHECK(l_oB.f_Count() == 2, "a chest needs a floor, a tile and a key (its own or its level's): " + std::to_string(l_oB.f_Count()));
    CHECK(l_oB.f_Levels().size() == 2, "the levels with a number");
    const toms::sChestDef* l_p5 = l_oB.f_Find("c5");
    CHECK(l_p5 && l_p5->m_iGold == 500, "no gold of its own: the floor number x goldPerFloor (F05: 500)");
    CHECK(l_p5 && l_p5->m_iX == 8 && l_p5->m_iY == 14, "its tile");
    CHECK(l_p5 && l_p5->m_vKeys.size() == 1 && l_p5->m_vKeys[0] == "key_b", "no keys of its own: its level's key");
    CHECK(l_p5 && l_p5->m_vItems.size() == 1 && l_p5->m_vItems[0].m_strItem == "potion_blue" && l_p5->m_vItems[0].m_iCount == 3, "its level's items");
    CHECK(l_p5 && l_p5->m_strNameKey == "chest.level_bronze" && l_p5->m_arrColor[0] == 0.5f, "its level's name and colour");
    const toms::sChestDef* l_p10 = l_oB.f_Find("c10");
    CHECK(l_p10 && l_p10->m_iGold == 77, "its own gold wins");
    CHECK(l_p10 && l_p10->m_vKeys.size() == 2 && l_p10->m_vItems.size() == 1 && l_p10->m_vItems[0].m_iCount == 1, "its own keys win; an item with no id is left out, no count is 1");
    CHECK(l_p10 && l_p10->m_arrColor[0] == 0.80f, "a level with no colour: gold");
    CHECK(l_oB.f_RevealSound() == "sfx.wand_hint", "the reveal sound");
    CHECK(l_oB.f_OnFloor("F05").size() == 1 && l_oB.f_OnFloor("F15").empty(), "chests by floor");
    CHECK(l_p10 && toms::cChestBook::f_KeyHeld(*l_p10, {"potion_red", "key_i"}) == "key_i", "any one of its keys opens it");
    CHECK(l_p10 && toms::cChestBook::f_KeyHeld(*l_p10, {"key_i", "key_tower"}) == "key_tower", "its keys in their order: the first listed is used first");
    CHECK(l_p5 && toms::cChestBook::f_KeyHeld(*l_p5, {"key_i", "key_yellow"}).empty(), "another level's key does not open it: locked");
    CHECK(toms::cChestBook::f_FloorNumber("F05") == 5 && toms::cChestBook::f_FloorNumber("F70") == 70 && toms::cChestBook::f_FloorNumber("stage_11") == 11 &&
          toms::cChestBook::f_FloorNumber("town") == 0, "a floor's number");
    CHECK(toms::cChestBook::f_Region(0, 0, 21, 18) == 0 && toms::cChestBook::f_Region(10, 8, 21, 18) == 4 && toms::cChestBook::f_Region(20, 17, 21, 18) == 8 &&
          toms::cChestBook::f_Region(8, 14, 21, 18) == 7 && toms::cChestBook::f_Region(3, 3, 0, 0) == 4, "the floor's thirds");
    CHECK(toms::cChestBook::f_Kind("c5") == "chest:c5" && toms::cChestBook::f_RevealFlag("c5") == "chest.revealed.c5", "its kind and its flag");
    toms::cChestBook l_oEmpty;
    l_oEmpty.f_Load(nlohmann::json());
    CHECK(l_oEmpty.f_Count() == 0, "no file: no chest");

    // ---- the shipped data ----
    const nlohmann::json l_jChests = f_ReadJson("data/chests.json");
    CHECK(l_jChests.is_object(), "data/chests.json reads");
    toms::cChestBook l_oReal;
    l_oReal.f_Load(l_jChests);
    const nlohmann::json l_jItems = f_ReadJson("data/items.json");
    // the five levels: each its own key (an item, sold in the store) and its own items
    const nlohmann::json l_jStore = f_ReadJson("data/store.json");
    std::set<std::string> l_setLevelKeys, l_setRewards;
    CHECK(l_oReal.f_Levels().size() == 5, "five chest levels: " + std::to_string(l_oReal.f_Levels().size()));
    for (const toms::sChestLevel& l_oL : l_oReal.f_Levels()) {
        const std::string l_strL = "level " + std::to_string(l_oL.m_iLevel);
        CHECK(l_jItems.contains(l_oL.m_strKey), l_strL + ": its key " + l_oL.m_strKey + " is in items.json");
        bool l_bSold = false;
        for (const auto& l_jS : l_jStore.value("items", nlohmann::json::array())) l_bSold = l_bSold || l_jS.value("item", std::string()) == l_oL.m_strKey;
        CHECK(l_bSold, l_strL + ": its key is sold in the store");
        CHECK(l_setLevelKeys.insert(l_oL.m_strKey).second, l_strL + ": its own key");
        std::string l_strRewards;
        for (const toms::sChestItem& l_oI : l_oL.m_vItems) {
            CHECK(l_jItems.contains(l_oI.m_strItem), l_strL + ": its item " + l_oI.m_strItem + " is in items.json");
            l_strRewards += l_oI.m_strItem + "x" + std::to_string(l_oI.m_iCount) + ";";
        }
        CHECK(!l_oL.m_vItems.empty() && l_setRewards.insert(l_strRewards).second, l_strL + ": its own items");
    }
    const nlohmann::json l_jIndex = f_ReadJson("data/events/floor_index.json").value("floors", nlohmann::json::object());
    int l_iChecked = 0;
    std::set<std::string> l_setIds;
    const nlohmann::json l_jList = l_jChests.value("chests", nlohmann::json::object());   // kept: .items() of a temporary dangles
    for (const auto& [l_strId, l_jC] : l_jList.items()) {
        if (!l_jC.is_object()) continue;
        l_setIds.insert(l_strId);
        const toms::sChestDef* l_pC = l_oReal.f_Find(l_strId);
        CHECK(l_pC, l_strId + ": loads");
        if (!l_pC) continue;
        CHECK(l_pC->m_iGold == toms::cChestBook::f_FloorNumber(l_pC->m_strFloor) * 100 || l_jC.contains("gold"), l_strId + ": floor x 100 gold");
        for (const std::string& l_strK : l_pC->m_vKeys) CHECK(l_jItems.contains(l_strK), l_strId + ": key " + l_strK + " is in items.json");
        CHECK(l_oReal.f_Level(l_pC->m_iLevel), l_strId + ": its level is one of the five");
        CHECK(l_jIndex.contains(l_pC->m_strFloor), l_strId + ": floor " + l_pC->m_strFloor + " is in floor_index.json");
        const nlohmann::json l_jStage = f_ReadJson("data/" + l_jIndex.value(l_pC->m_strFloor, nlohmann::json::object()).value("map", std::string()));
        const nlohmann::json l_jTiles = l_jStage.value("tiles", nlohmann::json::array());
        const bool l_bIn = l_pC->m_iY < (int)l_jTiles.size() && l_pC->m_iX < (int)l_jTiles[(size_t)l_pC->m_iY].get<std::string>().size();
        CHECK(l_bIn && l_jTiles[(size_t)l_pC->m_iY].get<std::string>()[(size_t)l_pC->m_iX] == '.', l_strId + ": stands on a plain floor tile");
        ++l_iChecked;
    }
    CHECK(l_iChecked >= 14, "a chest on every fifth floor, F05 to F70: " + std::to_string(l_iChecked));
    // the reveal events: one a chest, "LevelNMonsterBossDiedEvent", trigger "monsterDied", linked from a monster's object on
    // the chest's floor (its stage file's "objects" "x,y" "events"; the owner, 2026-12-18)
    toms::cEventFiles l_oEvFiles;
    CHECK(l_oEvFiles.f_Load("data/events", "data/events/categories.json"), "the event files read");
    std::set<std::string> l_setRevealed;
    for (const toms::sEventFile& l_oFile : l_oEvFiles.f_All()) {
        if (l_oFile.m_strFolder != "chests") continue;
        const nlohmann::json& l_jE = l_oFile.m_jRec;
        const std::string l_strEv = l_jE.value("eventId", std::string());
        const nlohmann::json l_jT = l_jE.value("trigger", nlohmann::json::object());
        CHECK(l_jT.value("on", std::string()) == "monsterDied", l_strEv + ": trigger monsterDied");
        CHECK(!l_jE.contains("requires"), l_strEv + ": no condition");
        for (const auto& l_jA : l_jE.value("actions", nlohmann::json::array())) {
            if (l_jA.value("type", std::string()) != "revealChest") continue;
            const std::string l_strChest = l_jA.value("chest", std::string());
            CHECK(l_setIds.count(l_strChest), l_strEv + ": reveals chest " + l_strChest + ", which chests.json has");
            const toms::sChestDef* l_pC = l_oReal.f_Find(l_strChest);
            if (!l_pC) continue;
            CHECK(l_strEv == "Level" + std::to_string(toms::cChestBook::f_FloorNumber(l_pC->m_strFloor)) + "MonsterBossDiedEvent", l_strEv + ": named for its floor");
            const nlohmann::json l_jStage = f_ReadJson("data/" + l_jIndex.value(l_pC->m_strFloor, nlohmann::json::object()).value("map", std::string()));
            const nlohmann::json l_jObjs = l_jStage.value("objects", nlohmann::json::object());
            const nlohmann::json l_jLegend = l_jStage.value("legend", nlohmann::json::object());
            const nlohmann::json l_jTiles = l_jStage.value("tiles", nlohmann::json::array());
            int l_iLinks = 0;
            for (const auto& [l_strAt, l_jO] : l_jObjs.items()) {
                const nlohmann::json l_jEvs = l_jO.value("events", nlohmann::json::array());
                bool l_bHas = false;
                for (const auto& l_jId : l_jEvs) l_bHas = l_bHas || l_jId == l_strEv;
                if (!l_bHas) continue;
                ++l_iLinks;
                const size_t l_nComma = l_strAt.find(',');
                const int l_iX = std::stoi(l_strAt.substr(0, l_nComma)), l_iY = std::stoi(l_strAt.substr(l_nComma + 1));
                const std::string l_strCh(1, l_iY < (int)l_jTiles.size() && l_iX < (int)l_jTiles[(size_t)l_iY].get<std::string>().size() ? l_jTiles[(size_t)l_iY].get<std::string>()[(size_t)l_iX] : ' ');
                CHECK(l_jLegend.value(l_strCh, std::string()).rfind("monster:", 0) == 0, l_strEv + ": linked from a monster (" + l_strAt + " on " + l_pC->m_strFloor + ")");
            }
            CHECK(l_iLinks == 1, l_strEv + ": linked from exactly one object on " + l_pC->m_strFloor + ": " + std::to_string(l_iLinks));
            CHECK(l_pC->m_strSpot == "corner" || l_pC->m_strSpot == "deadEnd" || l_pC->m_strSpot == "openFloor", l_strChest + ": its spot");
            l_setRevealed.insert(l_strChest);
        }
    }
    CHECK(l_setRevealed == l_setIds, "every chest has its reveal event");
    if (g_iFail) { std::printf("chest_book_test: %d failed\n", g_iFail); return 1; }
    std::printf("chest_book_test: OK (%d chests)\n", l_iChecked);
    return 0;
}
