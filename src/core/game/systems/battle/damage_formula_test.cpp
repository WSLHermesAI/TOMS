// damage_formula_test.cpp -- damage_formula.h: the Dragon Quest style hit pipeline (docs/gameplay/32 §9.4). Plain numbers,
// no game. Exits 0 on success.
#include "damage_formula.h"
#include "power_bar.h"

#include <cstdio>
#include <fstream>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

using toms::cDamageFormula; using toms::sHitInput; using toms::sHitRoll;

int main() {
    // ---- the rules from battle.json ----
    {
        const toms::sDamageRules l_oR = toms::f_DamageRulesFromJson(nlohmann::json::parse(R"({"atkDiv": 3, "spread": 0})"));
        CHECK(l_oR.m_bOn && l_oR.m_fAtkDiv == 3.0f && l_oR.m_fDefDiv == 4.0f && l_oR.m_fSpread == 0.0f, "rules read, missing ones default");
        CHECK(toms::f_DamageRulesFromJson(nlohmann::json::parse(R"({"atkDiv": 0})")).m_fAtkDiv > 0.0f, "no division by 0");
    }
    cDamageFormula l_oF;
    l_oF.m_oRules.m_fSpread = 0.0f;
    std::mt19937 l_oRng(7u);
    // ---- the base: ATK / 2 - DEF / 4 ----
    {
        sHitInput l_oIn; l_oIn.m_iAtk = 40; l_oIn.m_iDef = 20;
        const sHitRoll l_oR = l_oF.f_Roll(l_oIn, l_oRng);
        CHECK(!l_oR.m_bMiss && !l_oR.m_bCrit && l_oR.m_iBase == 15, "40 / 2 - 20 / 4 = 15");
        l_oIn.m_iAtk = 42;
        CHECK(l_oF.f_Roll(l_oIn, l_oRng).m_iBase == 16, "2 more ATK: +1");
        l_oIn.m_iAtk = 40; l_oIn.m_iDef = 24;
        CHECK(l_oF.f_Roll(l_oIn, l_oRng).m_iBase == 14, "4 more DEF: -1");
    }
    CHECK(l_oF.f_ExpectedBase(40, 20) == 15 && l_oF.f_ExpectedBase(2, 40) == 1, "the expected base: no rolls, at least 1");
    // ---- too weak: 0 or 1 ----
    {
        sHitInput l_oIn; l_oIn.m_iAtk = 2; l_oIn.m_iDef = 40;
        int l_iZeros = 0, l_iOnes = 0;
        for (int l_iK = 0; l_iK < 200; l_iK++) { const int l_iB = l_oF.f_Roll(l_oIn, l_oRng).m_iBase; l_iZeros += l_iB == 0; l_iOnes += l_iB == 1; }
        CHECK(l_iZeros + l_iOnes == 200 && l_iZeros > 50 && l_iOnes > 50, "a hopeless hit is 0 or 1, about half each");
    }
    // ---- the crit: ATK, DEF skipped ----
    {
        sHitInput l_oIn; l_oIn.m_iAtk = 40; l_oIn.m_iDef = 100; l_oIn.m_bForceCrit = true;
        const sHitRoll l_oR = l_oF.f_Roll(l_oIn, l_oRng);
        CHECK(l_oR.m_bCrit && l_oR.m_iBase == 40, "a crit: the whole ATK, DEF skipped");
        CHECK(l_oF.f_HeroCritChance(5) > 0.08f && l_oF.f_HeroCritChance(5) < 0.09f, "1/32 + 5 DEX / 100");
        CHECK(l_oF.f_HeroCritChance(500) == l_oF.m_oRules.m_fCritMax, "at most critMax");
        l_oIn.m_bForceCrit = false; l_oIn.m_fCritChance = 0.25f; l_oIn.m_iDef = 0;
        int l_iCrits = 0;
        for (int l_iK = 0; l_iK < 2000; l_iK++) l_iCrits += l_oF.f_Roll(l_oIn, l_oRng).m_bCrit;
        CHECK(l_iCrits > 400 && l_iCrits < 600, "a 25 % crit chance: about a quarter");
    }
    // ---- the dodge ----
    {
        sHitInput l_oIn; l_oIn.m_iAtk = 40; l_oIn.m_fEva = 0.5f;
        int l_iMiss = 0;
        for (int l_iK = 0; l_iK < 2000; l_iK++) { const sHitRoll l_oR = l_oF.f_Roll(l_oIn, l_oRng); l_iMiss += l_oR.m_bMiss; CHECK(!l_oR.m_bMiss || l_oR.m_iBase == 0, "a dodge is 0"); }
        CHECK(l_iMiss > 850 && l_iMiss < 1150, "50 % evasion: about half dodged");
        l_oIn.m_bNoDodge = true;
        bool l_bAnyMiss = false;
        for (int l_iK = 0; l_iK < 200; l_iK++) l_bAnyMiss = l_bAnyMiss || l_oF.f_Roll(l_oIn, l_oRng).m_bMiss;
        CHECK(!l_bAnyMiss, "a hit that cannot miss never does");
    }
    // ---- the spread ----
    {
        cDamageFormula l_oS;   // spread 1/16
        sHitInput l_oIn; l_oIn.m_iAtk = 320; l_oIn.m_iDef = 0;
        bool l_bInRange = true, l_bVaries = false;
        int l_iFirst = -1;
        for (int l_iK = 0; l_iK < 300; l_iK++) {
            const sHitRoll l_oR = l_oS.f_Roll(l_oIn, l_oRng);
            if (l_oR.m_bCrit) continue;
            l_bInRange = l_bInRange && l_oR.m_iBase >= 150 && l_oR.m_iBase <= 170;
            if (l_iFirst < 0) l_iFirst = l_oR.m_iBase; else l_bVaries = l_bVaries || l_oR.m_iBase != l_iFirst;
        }
        CHECK(l_bInRange && l_bVaries, "160 +- 1/16: between 150 and 170, not always the same");
    }
    // ---- the formula off: the old one ----
    {
        cDamageFormula l_oOld; l_oOld.m_oRules.m_bOn = false;
        sHitInput l_oIn; l_oIn.m_iAtk = 40; l_oIn.m_iDef = 20; l_oIn.m_fEva = 1.0f;
        const sHitRoll l_oR = l_oOld.f_Roll(l_oIn, l_oRng);
        CHECK(!l_oR.m_bMiss && !l_oR.m_bCrit && l_oR.m_iBase == 20, "off: max(1, ATK - DEF), no rolls");
        CHECK(l_oOld.f_HeroCritChance(50) == 0.0f, "off: no crits");
    }
    // ---- metal, the group's shares ----
    {
        for (int l_iK = 0; l_iK < 50; l_iK++) { const int l_iD = cDamageFormula::f_MetalHit(300, false, l_oRng); CHECK(l_iD == 0 || l_iD == 1, "metal: 0 or 1"); }
        CHECK(cDamageFormula::f_MetalHit(300, true, l_oRng) == 300, "metal: a crit goes through");
        CHECK(cDamageFormula::f_GroupShare(0, false) == 1.0f && cDamageFormula::f_GroupShare(2, false) == 0.65f && cDamageFormula::f_GroupShare(9, false) == 0.5f, "a row: 100/80/65/50");
        CHECK(cDamageFormula::f_GroupShare(1, true) == 0.75f && cDamageFormula::f_GroupShare(7, true) == 0.4f, "all: 100/75/60/50/40");
    }

    // ---- the GDD wiki's worked examples (docs/gdd/damage.html; tools/gdd/make_gdd.py writes them): the game's own steps
    //      give the same numbers, with battle.json's rules ----
    {
        std::ifstream l_oRules("data/battle.json"), l_oEx("../docs/gdd/data/damage_examples.json");
        CHECK(l_oRules && l_oEx, "data/battle.json and docs/gdd/data/damage_examples.json open (run from assets/)");
        if (l_oRules && l_oEx) {
            cDamageFormula l_oGame;
            l_oGame.m_oRules = toms::f_DamageRulesFromJson(nlohmann::json::parse(l_oRules).value("damageFormula", nlohmann::json::object()));
            const nlohmann::json l_jEx = nlohmann::json::parse(l_oEx);
            int l_iCount = 0;
            for (const nlohmann::json& l_jE : l_jEx.value("examples", nlohmann::json::array())) {
                const int l_iBase = l_oGame.f_ExpectedBase(l_jE.value("atk", 0), l_jE.value("def", 0));
                const int l_iAttack = toms::f_ComputeAttackDamage(l_iBase, l_jE.value("power", 0.0f), l_jE.value("maxMult", 2.0f));
                const int l_iWeapon = l_oGame.f_WeaponHit(l_iAttack);
                CHECK(l_iBase == l_jE.value("base", -1) && l_iAttack == l_jE.value("attack", -1) && l_iWeapon == l_jE.value("weapon", -1),
                      "the wiki's example \"" + l_jE.value("what", std::string()) + "\": base " + std::to_string(l_iBase) + ", after the bar " +
                      std::to_string(l_iAttack) + ", x weaponScale " + std::to_string(l_iWeapon) + " (rerun tools/gdd/make_gdd.py, or fix its formulas)");
                l_iCount++;
            }
            CHECK(l_iCount >= 3, "the wiki has its worked examples");
        }
    }

    if (g_iFail == 0) std::printf("damage_formula_test: all passed\n");
    return g_iFail == 0 ? 0 : 1;
}
