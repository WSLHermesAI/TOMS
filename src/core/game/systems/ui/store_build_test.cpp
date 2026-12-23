// store_build_test.cpp -- store_build.h: a weapon the store builds from a material (the owner, 2026-12-19), and the
// shipped data (tools/make_weapon_unlocks.py): each store.json "build" names a kept item and a real monster, one
// "monsterDied" event gives it ("unlockWeapon"), and that event is linked from that monster on its floor. Runs from
// assets/. Exits 0 on success.
#include "event_files.h"
#include "store_build.h"

#include <json.hpp>

#include <cstdio>
#include <fstream>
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
    const toms::sStoreBuild l_oB = toms::f_StoreBuildFromJson(nlohmann::json::parse(R"({"item": "sword", "build": {"material": "mat_x", "monster": "m", "floor": "F12"}})"));
    CHECK(l_oB.f_On() && l_oB.m_strMaterial == "mat_x" && l_oB.m_strMonster == "m" && l_oB.m_strFloor == "F12", "build read");
    CHECK(!toms::f_StoreBuildFromJson(nlohmann::json::parse(R"({"item": "wand"})")).f_On(), "no build: bought as any");
    CHECK(!toms::f_StoreBuildFromJson(nlohmann::json::parse(R"({"build": {"monster": "m"}})")).f_On(), "a build with no material: none");
    std::vector<std::string> l_vInv = {"potion_red"};
    CHECK(toms::f_StoreBuildLocked(l_oB, false, l_vInv), "no material: locked");
    CHECK(!toms::f_StoreBuildLocked(l_oB, true, l_vInv), "owned: never locked");
    CHECK(!toms::f_StoreBuildUseMaterial(l_oB, l_vInv) && l_vInv.size() == 1, "no material to use");
    l_vInv.push_back("mat_x");
    CHECK(!toms::f_StoreBuildLocked(l_oB, false, l_vInv), "the material: open");
    CHECK(toms::f_StoreBuildUseMaterial(l_oB, l_vInv) && l_vInv.size() == 1 && l_vInv[0] == "potion_red", "buying uses it");
    const toms::sStoreBuild l_oG = toms::f_StoreBuildFromJson(nlohmann::json::parse(R"({"build": {"material": "mat_x", "ownedGives": [{"item": "mat_r", "count": 2}, {"count": 3}]}})"));
    CHECK(l_oG.m_vOwnedGives.size() == 1 && l_oG.m_vOwnedGives[0].first == "mat_r" && l_oG.m_vOwnedGives[0].second == 2, "ownedGives read (an entry with no item left out)");
    CHECK(toms::f_StoreBuildReward(l_oG, false, {"potion_red"}) == std::vector<std::string>{"mat_x"}, "beaten, not owned: the material");
    CHECK(toms::f_StoreBuildReward(l_oG, true, {}) == (std::vector<std::string>{"mat_r", "mat_r"}), "beaten, owned (Q220): its ownedGives");
    CHECK(toms::f_StoreBuildReward(l_oG, false, {"mat_x"}).empty(), "the material there already: nothing");
    {   // Q221 (the owner, 2026-12-20): gold, the material and other items from monsters
        const toms::sStoreBuild l_oN = toms::f_StoreBuildFromJson(nlohmann::json::parse(
            R"({"build": {"material": "mat_x", "monster": "m", "floor": "F09", "needs": [{"item": "ore", "count": 3, "monster": "wolf", "floor": "F08"}, {"item": "bone", "count": 2}, {"count": 4}]}})"));
        CHECK(l_oN.m_vNeeds.size() == 2 && l_oN.m_vNeeds[0].m_strItem == "ore" && l_oN.m_vNeeds[0].m_iCount == 3 && l_oN.m_vNeeds[0].m_strMonster == "wolf" &&
                  l_oN.m_vNeeds[0].m_strFloor == "F08" && l_oN.m_vNeeds[1].m_iCount == 2, "needs read (an entry with no item left out)");
        std::vector<std::string> l_vBag = {"mat_x", "ore", "potion"};
        std::vector<toms::sStoreBuildMissing> l_vMiss = toms::f_StoreBuildMissing(l_oN, l_vBag);
        CHECK(l_vMiss.size() == 2 && l_vMiss[0].m_oNeed.m_strItem == "ore" && l_vMiss[0].m_iHave == 1 && l_vMiss[1].m_oNeed.m_strItem == "bone" && l_vMiss[1].m_iHave == 0,
              "the material there, the ores and bones short: both listed with how many there are");
        CHECK(toms::f_StoreBuildLocked(l_oN, false, l_vBag), "the material alone does not open it");
        CHECK(!toms::f_StoreBuildUseMaterial(l_oN, l_vBag) && l_vBag.size() == 3, "something short: nothing taken");
        std::vector<std::string> l_vNoMat = {"ore", "ore", "ore", "bone", "bone"};
        l_vMiss = toms::f_StoreBuildMissing(l_oN, l_vNoMat);
        CHECK(l_vMiss.size() == 1 && l_vMiss[0].m_oNeed.m_strItem == "mat_x" && l_vMiss[0].m_oNeed.m_strMonster == "m" && l_vMiss[0].m_oNeed.m_strFloor == "F09",
              "the items there, the material short: the material, with its monster and floor");
        l_vBag = {"bone", "ore", "mat_x", "ore", "potion", "bone", "ore", "bone"};
        CHECK(!toms::f_StoreBuildLocked(l_oN, false, l_vBag), "everything there: open");
        CHECK(toms::f_StoreBuildUseMaterial(l_oN, l_vBag) && l_vBag == (std::vector<std::string>{"potion", "bone"}), "buying takes the material and each need's count, no more");
    }
    std::vector<std::string> l_vNone;
    CHECK(!toms::f_StoreBuildLocked(toms::sStoreBuild{}, false, l_vNone) && toms::f_StoreBuildUseMaterial(toms::sStoreBuild{}, l_vNone), "no build: never locked");

    // ---- the shipped data ----
    const nlohmann::json l_jStore = f_ReadJson("data/store.json"), l_jItems = f_ReadJson("data/items.json"), l_jEnemies = f_ReadJson("data/enemies.json");
    toms::cEventFiles l_oEvFiles;
    CHECK(l_oEvFiles.f_Load("data/events", "data/events/categories.json"), "the event files read");
    const nlohmann::json l_jIndex = f_ReadJson("data/events/floor_index.json");
    CHECK(l_jStore.is_object() && l_jItems.is_object() && l_jEnemies.is_object() && l_jIndex.is_object(), "the data files read");
    int l_iBuilds = 0;
    if (l_jStore.is_object())
        for (const nlohmann::json& l_jE : l_jStore["items"]) {
            const toms::sStoreBuild l_oS = toms::f_StoreBuildFromJson(l_jE);
            if (!l_oS.f_On()) continue;
            l_iBuilds++;
            const std::string l_strW = l_jE.value("item", std::string());
            CHECK(l_jItems.contains(l_strW) && l_jItems[l_strW].value("type", std::string()) == "weapon", l_strW + ": a weapon");
            CHECK(l_jItems.contains(l_oS.m_strMaterial) && l_jItems[l_oS.m_strMaterial].value("important", false), l_strW + ": its material is a kept item");
            CHECK(l_jEnemies.contains(l_oS.m_strMonster), l_strW + ": its monster is in enemies.json");
            CHECK(!l_oS.m_vOwnedGives.empty(), l_strW + ": something for the hero who owns it already (Q220)");
            CHECK(!l_oS.m_vNeeds.empty(), l_strW + ": other items from monsters too (Q221)");
            for (const toms::sStoreBuildNeed& l_oN : l_oS.m_vNeeds) {   // each a real item that the named monster drops
                bool l_bDrops = false;
                if (l_jEnemies.contains(l_oN.m_strMonster) && l_jEnemies[l_oN.m_strMonster].contains("drops"))
                    for (const nlohmann::json& l_jD : l_jEnemies[l_oN.m_strMonster]["drops"]) l_bDrops = l_bDrops || l_jD.value("item", std::string()) == l_oN.m_strItem;
                CHECK(l_jItems.contains(l_oN.m_strItem) && l_bDrops, l_strW + ": need " + l_oN.m_strItem + " is an item " + l_oN.m_strMonster + " drops");
                CHECK(l_jIndex["floors"].contains(l_oN.m_strFloor), l_strW + ": need " + l_oN.m_strItem + "'s floor " + l_oN.m_strFloor + " is real");
            }
            for (const auto& [l_strItem, l_iN] : l_oS.m_vOwnedGives) CHECK(l_jItems.contains(l_strItem), l_strW + ": ownedGives " + l_strItem + " is an item");
            std::string l_strEvent;
            for (const toms::sEventFile& l_oEv : l_oEvFiles.f_All())
                for (const nlohmann::json& l_jA : l_oEv.m_jRec.value("actions", nlohmann::json::array()))
                    if (l_jA.value("type", std::string()) == "unlockWeapon" && l_jA.value("weapon", std::string()) == l_strW) l_strEvent = l_oEv.m_strId;
            CHECK(!l_strEvent.empty(), l_strW + ": an unlockWeapon event");
            const nlohmann::json l_jFloor = l_jIndex["floors"].contains(l_oS.m_strFloor) ? f_ReadJson("data/" + l_jIndex["floors"][l_oS.m_strFloor].value("map", std::string())) : nlohmann::json();
            bool l_bLinked = false;
            if (l_jFloor.is_object())
                for (auto l_it = l_jFloor["objects"].begin(); l_it != l_jFloor["objects"].end(); ++l_it) {
                    if (!l_it.value().contains("events")) continue;
                    bool l_bHas = false;
                    for (const nlohmann::json& l_jId : l_it.value()["events"]) l_bHas = l_bHas || l_jId == l_strEvent;
                    if (!l_bHas) continue;
                    const size_t l_nComma = l_it.key().find(',');
                    const int l_iX = std::stoi(l_it.key().substr(0, l_nComma)), l_iY = std::stoi(l_it.key().substr(l_nComma + 1));
                    const std::string l_strRow = l_jFloor["tiles"][(size_t)l_iY].get<std::string>();
                    const std::string l_strKind = l_jFloor["legend"].value(std::string(1, l_strRow[(size_t)l_iX]), std::string());
                    l_bLinked = l_strKind == "monster:" + l_oS.m_strMonster;
                }
            CHECK(l_bLinked, l_strW + ": the event linked from " + l_oS.m_strMonster + " on " + l_oS.m_strFloor);
        }
    CHECK(l_iBuilds >= 6, "the store builds at least 6 weapons from a material (Q217 B)");
    if (g_iFail == 0) std::printf("store_build_test: OK (%d weapons built from a material)\n", l_iBuilds);
    return g_iFail == 0 ? 0 : 1;
}
