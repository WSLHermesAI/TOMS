// weapon_info_test.cpp -- weapon_info.h: the next level's needs against what the hero has, the ultimates open or not, an
// ability, the magic that hits everybody. Made-up data, no game. Exits 0 on success.
#include "weapon_info.h"

#include "equipment_actives.h"
#include "equipment_system.h"
#include "item_book.h"
#include "localization.h"
#include "magic_book.h"
#include "special_moves.h"
#include "ui_state.h"
#include "weapon_play.h"
#include "weapon_upgrade.h"

#include <json.hpp>

#include <cstdio>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

using namespace toms;

int main() {
    cLocale l_oLocale;
    cItemBook l_oItems;
    sWeaponUpgradeRules l_oRules;   // 30 gold a level; Lv 3 asks for one iron
    l_oRules.m_mapFamilies["blade"] = {{"sword"}, "iron", "steel"};
    l_oRules.m_mapNeeds[3] = {1, 0};
    cMagicBook l_oMagic;
    l_oMagic.f_Load(nlohmann::json::parse(R"({"elements": [{"id": "thunder", "name": "Thunder"}], "spells": {
        "thunder_1": {"element": "thunder", "level": 1, "name": "One", "learnLv": 2, "mp": 4, "power": [1, 2]},
        "thunder_3": {"element": "thunder", "level": 3, "name": "All", "learnLv": 14, "mp": 14, "power": [1, 2], "all": true}}})"));

    sWeaponPlay l_oPlay;            // levels 1 to 3, 5 EXP for Lv 2, 15 in all for Lv 3
    for (int l_iLv = 1; l_iLv <= 3; l_iLv++) { sWeaponLevel l_oLevel; l_oLevel.m_iLv = l_iLv; l_oLevel.m_iPoints = 2 + l_iLv; l_oPlay.m_vLevels.push_back(l_oLevel); }
    sEquipmentDefinition l_oDef;
    sSpecialMove l_oFirst, l_oLater;
    l_oFirst.m_strName = "First";
    l_oLater.m_strName = "Later";
    l_oLater.m_iWeaponLevel = 3;
    l_oLater.m_oPlay.m_vTurnDamage = {{1, 2.0f}, {5, 33.0f}};
    std::vector<std::string> l_vInventory;

    const cWeaponInfo l_oInfo(l_oLocale, l_oItems, l_oRules, l_oMagic);
    cWeaponInfo::sFrame l_oF;
    l_oF.m_strId = "sword";
    l_oF.m_pDef = &l_oDef;
    l_oF.m_pPlay = &l_oPlay;
    l_oF.m_iLevel = 2;
    l_oF.m_iExp = 7;
    l_oF.m_iGold = 100;
    l_oF.m_iHeroLevel = 14;
    l_oF.m_pInventory = &l_vInventory;
    l_oF.m_vMoves = {&l_oFirst, &l_oLater};

    sUiWeaponInfo l_oUi;
    l_oInfo.f_Build(l_oF, l_oUi);
    CHECK(l_oUi.m_bVisible && l_oUi.m_strLevel == "Lv 2 / 3" && !l_oUi.m_vStats.empty(), "the weapon and its level");
    CHECK(l_oUi.m_vNeeds.size() == 4, "EXP, gold, one material, the smith");
    if (l_oUi.m_vNeeds.size() == 4) {
        CHECK(l_oUi.m_vNeeds[0].m_strValue == "7 / 15" && l_oUi.m_vNeeds[0].m_iTone == -1, "EXP: not enough");
        CHECK(l_oUi.m_vNeeds[1].m_strValue == "100 / 90" && l_oUi.m_vNeeds[1].m_iTone == 1, "gold: enough");
        CHECK(l_oUi.m_vNeeds[2].m_strValue == "0 / 1" && l_oUi.m_vNeeds[2].m_iTone == -1, "no iron");
        CHECK(l_oUi.m_vNeeds[3].m_iTone == -1, "the smith not rescued");
    }
    CHECK(l_oUi.m_vSkills.size() == 2 && l_oUi.m_vSkills[0].m_bOpen && !l_oUi.m_vSkills[1].m_bOpen, "the second ultimate opens at Lv 3");
    CHECK(l_oUi.m_vMagic.size() == 1 && l_oUi.m_vMagic[0].m_iTone == 1, "only the spell for everybody, learned at Lv 14");
    const std::string l_strShort = l_oUi.m_strNextNote;

    l_vInventory = {"iron"};
    l_oF.m_iExp = 15;
    l_oF.m_bSmith = true;
    l_oF.m_iHeroLevel = 13;
    l_oUi = {};
    l_oInfo.f_Build(l_oF, l_oUi);
    bool l_bEnough = true;
    for (const sUiLine& l_oNeed : l_oUi.m_vNeeds) l_bEnough = l_bEnough && l_oNeed.m_iTone == 1;
    CHECK(l_bEnough && l_oUi.m_strNextNote != l_strShort, "all there: ready for the smith");
    CHECK(l_oUi.m_vMagic.size() == 1 && l_oUi.m_vMagic[0].m_iTone == 0, "not learned at Lv 13");

    sActiveDefinition l_oActive;
    l_oActive.m_strId = "edge";
    l_oActive.m_mapName = {{"en", "Edge"}, {"zh_TW", "Edge"}};
    l_oF.m_iLevel = 3;
    l_oF.m_vMoves.clear();
    l_oF.m_vActives = {&l_oActive};
    l_oUi = {};
    l_oInfo.f_Build(l_oF, l_oUi);
    CHECK(l_oUi.m_vNeeds.empty() && l_oUi.m_strNextNote.empty(), "the top level needs nothing");
    CHECK(l_oUi.m_vSkills.size() == 2 && l_oUi.m_vSkills[1].m_strName == "Edge", "no move of its own: the harder attack, then its ability by name");

    if (g_iFail == 0) std::printf("weapon_info_test: ok\n");
    return g_iFail == 0 ? 0 : 1;
}
