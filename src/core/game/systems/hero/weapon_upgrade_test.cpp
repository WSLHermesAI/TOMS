// weapon_upgrade_test.cpp -- weapon_upgrade.h: the blacksmith's costs (gold, a family's materials at its levels), paying,
// the EXP thrown away past the next level, the drops; and data/weapon_upgrade.json's own rules (docs/gameplay/30).
// Runs in assets/ (tests/CMakeLists.txt). Exits 0 on success.
#include "weapon_upgrade.h"
#include "field_keys.h"

#include <cstdio>
#include <fstream>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

namespace {
toms::sWeaponUpgradeRules f_Rules(const nlohmann::json& l_jJ) {
    namespace f = toms::field;
    return toms::f_UpgradeRulesFromJson(l_jJ, f::g_pszGoldPerLevel, f::g_pszKeepExtraExp, f::g_pszFamilies, f::g_pszWeapons, f::g_pszCommon,
                                        f::g_pszRare, f::g_pszNeeds);
}
}  // namespace

int main() {
    // 1. Costs from a made-up rule set
    const nlohmann::json l_jR = {
        {"goldPerLevel", 30}, {"keepExtraExp", false},   // name-ok: the file's own words
        {"families", {{"bow", {{"weapons", {"bow", "long_bow"}}, {"common", "mat_bowstring"}, {"rare", "mat_eagle_feather"}}}}},   // name-ok
        {"needs", {{"3", {{"common", 1}}}, {"7", {{"common", 2}, {"rare", 1}}}, {"10", {{"rare", 2}}}}}};   // name-ok
    const toms::sWeaponUpgradeRules l_oR = f_Rules(l_jR);
    CHECK(l_oR.m_iGoldPerLevel == 30 && !l_oR.m_bKeepExtraExp, "gold a level, extra EXP thrown away");
    toms::sUpgradeCost l_oC = toms::f_UpgradeCost(l_oR, "bow", 2);
    CHECK(l_oC.m_iGold == 60 && l_oC.m_vItems.empty(), "Lv 2: 60 gold, no material");
    l_oC = toms::f_UpgradeCost(l_oR, "long_bow", 3);
    CHECK(l_oC.m_iGold == 90 && l_oC.m_vItems.size() == 1 && l_oC.m_vItems[0].first == "mat_bowstring" && l_oC.m_vItems[0].second == 1,
          "Lv 3 of the long bow: the bow family's common material once");
    l_oC = toms::f_UpgradeCost(l_oR, "bow", 7);
    CHECK(l_oC.m_vItems.size() == 2 && l_oC.m_vItems[0].second == 2 && l_oC.m_vItems[1].first == "mat_eagle_feather", "Lv 7: common x2 and rare x1");
    l_oC = toms::f_UpgradeCost(l_oR, "staff", 7);
    CHECK(l_oC.m_iGold == 210 && l_oC.m_vItems.empty(), "a weapon of no family: gold only");

    // 2. Short and paying
    std::vector<std::string> l_vInv = {"mat_bowstring", "junk_bone", "mat_bowstring"};
    l_oC = toms::f_UpgradeCost(l_oR, "bow", 7);   // 210 gold, bowstring x2, feather x1
    toms::sUpgradeShort l_oS = toms::f_UpgradeShort(l_oC, 200, l_vInv);
    CHECK(l_oS.m_iGold == 10 && l_oS.m_vItems.size() == 1 && l_oS.m_vItems[0].first == "mat_eagle_feather", "short: 10 gold and the feather");
    l_vInv.push_back("mat_eagle_feather");
    l_oS = toms::f_UpgradeShort(l_oC, 300, l_vInv);
    CHECK(l_oS.f_None(), "enough now");
    int l_iGold = 300;
    toms::f_PayUpgrade(l_oC, l_iGold, l_vInv);
    CHECK(l_iGold == 90 && l_vInv.size() == 1 && l_vInv[0] == "junk_bone", "paid: the gold and the three materials, the junk kept");

    // 3. EXP past the next level's need thrown away
    CHECK(toms::f_GainWeaponExp(3, 4, 5) == 5, "3 + 4 stops at the need, 5");
    CHECK(toms::f_GainWeaponExp(3, 4, -1) == 7, "no cap: 7");
    CHECK(toms::f_GainWeaponExp(9, 2, 5) == 9, "already past the cap (kept from before): not lowered");

    // 4. Drops
    const std::vector<toms::sDropEntry> l_vD = toms::f_DropsFromJson(
        nlohmann::json::array({{{"item", "junk_bone"}, {"chance", 0.5}}, {{"item", "mat_iron_ore"}, {"chance", 0.1}}, {{"item", ""}, {"chance", 1.0}}}),   // name-ok
        toms::field::g_pszItem, toms::field::g_pszChance);
    CHECK(l_vD.size() == 2, "two drops (one with no item left out)");
    float l_arrRolls[2] = {0.3f, 0.2f};
    int l_iK = 0;
    const std::vector<std::string> l_vGot = toms::f_RollDrops(l_vD, [&] { return l_arrRolls[l_iK++]; });
    CHECK(l_vGot.size() == 1 && l_vGot[0] == "junk_bone", "0.3 < 0.5: the bone; 0.2 >= 0.1: no ore");

    // 5. The shipped rules: every family's materials are items, every level that needs any has a family use
    std::ifstream l_oF("data/weapon_upgrade.json");
    nlohmann::json l_jFile = nlohmann::json::parse(l_oF, nullptr, false);
    CHECK(l_jFile.is_object(), "data/weapon_upgrade.json reads");
    std::ifstream l_oFi("data/items.json");
    nlohmann::json l_jItems = nlohmann::json::parse(l_oFi, nullptr, false);
    if (l_jFile.is_object() && l_jItems.is_object()) {
        const toms::sWeaponUpgradeRules l_oShip = f_Rules(l_jFile);
        CHECK(!l_oShip.m_mapFamilies.empty(), "families");
        toms::sWeaponUpgradeRules l_oStars;   // levels 11 to 15 and the awakening (docs/gameplay/49 §6.3)
        toms::f_StarRulesFromJson(l_jFile, l_oStars);
        CHECK(l_jItems.contains(l_oStars.m_strStar), "the star shard is an item");   // name-ok
        for (int l_iLv = 11; l_iLv <= 15; ++l_iLv) CHECK(l_oStars.m_mapStars.count(l_iLv), "level " + std::to_string(l_iLv) + " costs star shards");
        CHECK(l_oStars.f_UltimateX(l_oStars.m_iAwakeLevel - 1) == 1.0f && l_oStars.f_UltimateX(l_oStars.m_iAwakeLevel) > 1.0f, "awake: a stronger ultimate, not a level before");
        for (int l_iLv : {3, 5, 7, 9, 10}) CHECK(l_oShip.m_mapNeeds.count(l_iLv), "level " + std::to_string(l_iLv) + " needs materials (the owner's 3, 5, 7, 9, 10)");
        for (const auto& [l_strName, l_oFam] : l_oShip.m_mapFamilies) {
            CHECK(l_jItems.contains(l_oFam.m_strCommon), l_strName + ": its common material " + l_oFam.m_strCommon + " is an item");
            CHECK(l_jItems.contains(l_oFam.m_strRare), l_strName + ": its rare material " + l_oFam.m_strRare + " is an item");
        }
        // every monster's drops are items
        std::ifstream l_oFe("data/enemies.json");
        nlohmann::json l_jEn = nlohmann::json::parse(l_oFe, nullptr, false);
        int l_iWithDrops = 0;
        for (auto l_oIt = l_jEn.begin(); l_jEn.is_object() && l_oIt != l_jEn.end(); ++l_oIt) {
            if (!l_oIt->is_object() || !l_oIt->contains("drops")) continue;   // name-ok
            l_iWithDrops++;
            for (const toms::sDropEntry& l_oD : toms::f_DropsFromJson((*l_oIt)["drops"], toms::field::g_pszItem, toms::field::g_pszChance))   // name-ok
                CHECK(l_jItems.contains(l_oD.m_strItem), l_oIt.key() + " drops " + l_oD.m_strItem + ": not an item");
        }
        CHECK(l_iWithDrops > 0, "monsters with drops");
    }

    if (g_iFail == 0) std::printf("weapon_upgrade_test: all passed\n");
    return g_iFail == 0 ? 0 : 1;
}
