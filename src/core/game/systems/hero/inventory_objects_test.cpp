// inventory_objects_test.cpp -- the objects game_inventory.cpp hands the player's numbers to (docs/project/12 §8):
// item_book.h (items.json), player_stats.h (stats.json, the Status tab's points), weapon_levels.h, owned_gear.h. Made-up
// data, no game. Exits 0 on success.
#include "item_book.h"
#include "owned_gear.h"
#include "player_stats.h"
#include "weapon_levels.h"

#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

namespace {

void f_TestItemBook() {
    toms::cItemBook l_oB;
    l_oB.f_Set("potion", {{"name", "a potion"}, {"price", 30}, {"stats", {{"hp", 50}, {"str", 1}}}});   // name-ok: the file's own words
    l_oB.f_Set("key_blue", {{"name", "blue key"}});                                                     // name-ok
    l_oB.f_Set("old", {{"effect", {{"atk", 2}}}, {"important", true}, {"autoUse", true}, {"warp_to", "stage05"}});   // name-ok
    toms::cLocale l_oLocale;
    CHECK(l_oB.f_Def("potion") && !l_oB.f_Def("none"), "a known item, an unknown one");
    CHECK(l_oB.f_Type("potion") == "consumable" && l_oB.f_Type("key_blue") == "key" && l_oB.f_Type("none").empty(), "types");
    CHECK(l_oB.f_Price("potion") == 30 && l_oB.f_Price("key_blue") == -1, "prices");
    CHECK(l_oB.f_Important("old") && !l_oB.f_Important("potion") && l_oB.f_AutoUse("old"), "important, auto use");
    CHECK(l_oB.f_WarpTo("old") == "stage05" && l_oB.f_WarpTo("potion").empty(), "warp");
    CHECK(l_oB.f_Stats("old").value("atk", 0) == 2, "the old \"effect\" read as its stats");   // name-ok
    CHECK(l_oB.f_Name("none", l_oLocale) == "none", "an unknown item: its id");
    const toms::sStatChange l_oC = toms::cItemBook::f_StatChange(l_oB.f_Stats("potion"), {"str", "dex"});   // name-ok
    CHECK(l_oC.m_bHasHp && l_oC.m_iHp == 50 && !l_oC.m_bHasMaxhp && !l_oC.m_bWarp, "the potion: 50 HP");
    CHECK(l_oC.m_mapAttrs.at("str") == 1 && l_oC.m_mapAttrs.at("dex") == 0, "its attributes");   // name-ok
    CHECK(!l_oC.m_bHasMp && l_oC.m_iMp == 0, "the potion: no MP");
    l_oB.f_Set("mana", {{"type", "spring"}, {"stats", {{"mp", 30}}}});   // name-ok: the file's own words
    const toms::sStatChange l_oM = toms::cItemBook::f_StatChange(l_oB.f_Stats("mana"), {});   // name-ok
    CHECK(l_oM.m_bHasMp && l_oM.m_iMp == 30 && !l_oM.m_bHasHp, "a magic potion / spring: 30 MP (docs/gameplay/33 Q181)");
    CHECK(l_oB.f_Type("mana") == "spring", "a spring's type");   // name-ok
}

void f_TestPlayerStats() {
    toms::cPlayerStats l_oS;
    l_oS.f_Defs().push_back({"str", "STR", "", "", 5, 1, {{"atk", 0.5f}}});   // name-ok
    l_oS.f_Defs().push_back({"dex", "DEX", "", "", 4, 0, {}});                  // name-ok
    l_oS.f_LevelUp().m_iExpPerLevel = 10;
    l_oS.f_LevelUp().m_iFreePoints = 2;
    std::map<std::string, int> l_mapAttrs;
    l_oS.f_ResetAttrs(l_mapAttrs, 3);
    CHECK(l_mapAttrs["str"] == 7 && l_mapAttrs["dex"] == 4, "base + per level at Lv 3");   // name-ok
    int l_iExp = 0, l_iLv = 1;
    const toms::sLevelGains l_oG = l_oS.f_GainExp(25, l_iExp, l_iLv, l_mapAttrs);
    CHECK(l_iLv == 2 && l_iExp == 15 && l_oG.m_iLevels == 1, "25 EXP: Lv 2 (10 spent), 15 left: Lv " + std::to_string(l_iLv));
    CHECK(l_oG.m_iAtk == 2 * l_oG.m_iLevels && l_oG.m_iPoints == 2 * l_oG.m_iLevels, "what each level adds");
    CHECK(l_mapAttrs["str"] == 7 + l_oG.m_iLevels, "the attributes' per-level part added");   // name-ok
    CHECK(l_oS.f_Effect("atk", [](const std::string&) { return 9; }) == 2.0f, "STR 9: (9 - 5) x 0.5 ATK");   // name-ok
    // the Status tab's draft
    int l_iPoints = 2;
    CHECK(l_oS.f_Spend(0, l_iPoints) && l_oS.f_Spend(1, l_iPoints) && !l_oS.f_Spend(0, l_iPoints), "two points, no third");
    CHECK(!l_oS.f_Spend(5, 9), "no such attribute");
    CHECK(l_oS.f_Unspend(1) && !l_oS.f_Unspend(1), "a point back, only one placed");
    const int l_iStr = l_mapAttrs["str"];   // name-ok
    CHECK(l_oS.f_Confirm(l_mapAttrs, l_iPoints) == 1 && l_iPoints == 1 && l_mapAttrs["str"] == l_iStr + 1, "confirmed");   // name-ok
    CHECK(l_oS.f_DraftTotal() == 0 && !l_oS.f_ResetDraft() && l_oS.f_Confirm(l_mapAttrs, l_iPoints) == 0, "nothing left to place");
}

void f_TestWeaponLevels() {
    toms::sWeaponPlay l_oPlay;
    l_oPlay.m_iLevelExpFirst = 5;
    l_oPlay.m_fLevelExpScale = 2.0f;
    for (int l_iLv = 1; l_iLv <= 3; l_iLv++) { toms::sWeaponLevel l_oL; l_oL.m_iLv = l_iLv; l_oPlay.m_vLevels.push_back(l_oL); }
    toms::cWeaponLevels l_oW;
    CHECK(l_oW.f_Level("bow") == 1 && !l_oW.f_Ready("bow", l_oPlay), "Lv 1, not ready");   // name-ok
    l_oW.f_AddExp("bow", l_oPlay, 100, false);   // name-ok
    CHECK(l_oW.f_Exp()["bow"] == 5 && l_oW.f_ExpLevel("bow", l_oPlay) == 2 && l_oW.f_Ready("bow", l_oPlay), "capped at the next level's need: ready");   // name-ok
    l_oW.f_Levels()["bow"] = 2;   // the smith   // name-ok
    l_oW.f_AddExp("bow", l_oPlay, 100, false);   // name-ok
    CHECK(l_oW.f_Exp()["bow"] == 15 && l_oW.f_Ready("bow", l_oPlay), "Lv 2: up to Lv 3's 15");   // name-ok
    l_oW.f_AddExp("sword", l_oPlay, 100, true);   // name-ok
    CHECK(l_oW.f_Exp()["sword"] == 100, "keepExtraExp: all kept");   // name-ok
}

void f_TestOwnedGear() {
    toms::cOwnedGear::tDefs l_mapDefs;
    toms::sEquipmentDefinition l_oBow; l_oBow.m_strId = "bow"; l_oBow.m_mapStats["dex"] = 2;   // name-ok
    toms::sEquipmentDefinition l_oMail; l_oMail.m_strId = "mail"; l_oMail.m_eSlot = toms::eEquipmentSlot::Armor; l_oMail.m_mapStats["dex"] = -1;   // name-ok
    l_mapDefs["bow"] = l_oBow; l_mapDefs["mail"] = l_oMail;   // name-ok
    toms::cOwnedGear l_oG;
    CHECK(l_oG.f_WeaponKey() == "unarmed", "nothing worn: unarmed");   // name-ok
    CHECK(l_oG.f_Own("bow", l_mapDefs) && !l_oG.f_Own("bow", l_mapDefs) && !l_oG.f_Own("none", l_mapDefs), "new once; unknown never");   // name-ok
    CHECK(l_oG.f_Owned().size() == 1, "one owned");
    CHECK(l_oG.f_Equip("bow", l_mapDefs) && l_oG.f_Equip("mail", l_mapDefs) && !l_oG.f_Equip("none", l_mapDefs), "worn in their slots");   // name-ok
    CHECK(l_oG.f_WeaponKey() == "bow" && l_oG.f_Equipped().m_strArmorId == "mail", "the bow and the mail");   // name-ok
    CHECK(l_oG.f_AttrBonus("dex", l_mapDefs) == 1 && l_oG.f_AttrBonus("str", l_mapDefs) == 0, "their DEX: 2 - 1");   // name-ok
}

}  // namespace

int main() {
    f_TestItemBook();
    f_TestPlayerStats();
    f_TestWeaponLevels();
    f_TestOwnedGear();
    std::printf(g_iFail ? "inventory_objects_test: %d failed\n" : "inventory_objects_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
