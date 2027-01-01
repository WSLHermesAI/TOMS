// foe_traits_test.cpp -- foe_traits.h: what each special of a monster does, and when it does nothing. Plain numbers, no game.
// Exits 0 on success.
#include "foe_traits.h"

#include <json.hpp>

#include <cstdio>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

int main() {
    using namespace toms;
    cFoeTraits l_oT;
    l_oT.f_SetRules(f_TraitRulesFromJson(nlohmann::json::parse(
        R"({"thorns": {"share": 0.4}, "regen": {"share": 0.1}, "rage": {"below": 0.5, "atk": 1.5}, "shell": {"damage": 0.4}, "drain": {"share": 1.0}})")));
    const uint32_t l_uAll = f_TraitsFromJson(nlohmann::json::parse(R"(["thorns", "regen", "rage", "shell", "drain", "no_such"])"));
    CHECK(l_uAll == 31u, "all five read, an unknown one left out");
    CHECK(f_TraitsFromJson(nlohmann::json()) == 0u && f_TraitTexts(0u).empty() && f_TraitTexts(l_uAll).size() == 5, "none: no marks; five: five marks");

    CHECK(l_oT.f_Prick(eTRAIT_THORNS, 50, 100) == 20, "thorns: 40 % of its blow");
    CHECK(l_oT.f_Prick(eTRAIT_THORNS, 50, 12) == 11 && l_oT.f_Prick(eTRAIT_THORNS, 50, 1) == 0, "thorns never fell the hero");
    CHECK(l_oT.f_Prick(0u, 50, 100) == 0, "no thorns");

    CHECK(l_oT.f_Regen(eTRAIT_REGEN, 50, 200, false) == 20 && l_oT.f_Regen(eTRAIT_REGEN, 190, 200, false) == 10, "regen: a tenth, never over the whole");
    CHECK(l_oT.f_Regen(eTRAIT_REGEN, 50, 200, true) == 0, "poison stops it");
    CHECK(l_oT.f_Regen(eTRAIT_REGEN, 0, 200, false) == 0, "a fallen one does not get up");

    CHECK(!l_oT.f_Rages(eTRAIT_RAGE, 101, 200) && l_oT.f_Rages(eTRAIT_RAGE, 100, 200) && !l_oT.f_Rages(eTRAIT_RAGE, 0, 200), "rage: from half its HP");

    CHECK(l_oT.f_OnShell(eTRAIT_SHELL, false, 50) == 20 && l_oT.f_OnShell(eTRAIT_SHELL, true, 50) == 50, "shell: 40 %, all of it once cracked");
    CHECK(l_oT.f_OnShell(eTRAIT_SHELL, false, 1) == 1 && l_oT.f_OnShell(eTRAIT_SHELL, false, 0) == 0, "a hit does at least 1, a miss nothing");

    CHECK(l_oT.f_Drain(eTRAIT_DRAIN, 50, 200, 30) == 30 && l_oT.f_Drain(eTRAIT_DRAIN, 50, 200, 0) == 0, "drain: what it did; guarded, nothing");

    const sWeaponResist l_oW = f_WeaponResistFromJson(nlohmann::json::parse(R"({"melee": 0.5, "ranged": 1.3})"));
    CHECK(l_oW.f_Hit("melee", 50) == 25 && l_oW.f_Hit("ranged", 50) == 65 && l_oW.f_Hit("magic", 50) == 50 && l_oW.f_Hit("", 50) == 50, "a hit by the weapon's kind");
    CHECK(l_oW.f_Hit("melee", 1) == 1 && l_oW.f_Hit("melee", 0) == 0, "resisted: at least 1; a miss nothing");
    CHECK(l_oW.f_Any() && f_ResistMarks(l_oW).size() == 2, "its two marks");
    CHECK(!f_WeaponResistFromJson(nlohmann::json()).f_Any() && f_ResistMarks(sWeaponResist{}).empty(), "no data: every weapon the same");
    if (!g_iFail) std::printf("foe_traits_test: all passed\n");
    return g_iFail ? 1 : 0;
}
