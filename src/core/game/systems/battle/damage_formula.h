// damage_formula.h -- a hit's damage before the play's multipliers, as pure logic (no game, no screen): the Dragon Quest
// style pipeline the owner chose on 2026-12-08 (docs/gameplay/32 §9.3, §9.4). The same for both sides, the hero hitting
// a monster and a monster hitting the hero:
//   1. hit:    a dodge roll against the target's evasion ("eva", 0-1); a dodge is 0 damage
//   2. crit:   chance critBase + DEX x critPerDex (at most critMax)
//   3. base:   ATK / atkDiv - DEF / defDiv (2 and 4: every 2 ATK is +1, every 4 DEF is -1); a crit is ATK x critAtkMul
//              and skips DEF; a base under 1 is 0 or 1 (half and half)
//   4. spread: x random(1 - spread, 1 + spread) (1/16)
//   5. then the game's own multipliers (the play's power, the charge, resistances, ...), and last the metal body: a
//      metal target takes 0 or 1 from a hit that is not critical (f_MetalHit)
//   6. a weapon's hit (a bar tap, a play, its small hits, an ultimate) x weaponScale (f_WeaponHit; the owner, 2026-12-19:
//      "monsters are too easy to be killed, please weapon's power not so strong"); spells do not take it
// Its numbers are battle.json "damageFormula"; "on": false brings back the old max(1, ATK - DEF) with no rolls.
#pragma once

#include <json.hpp>

#include <random>

namespace toms {

// battle.json "damageFormula"
struct sDamageRules {
    bool m_bOn = true;
    float m_fAtkDiv = 2.0f;        // "atkDiv"
    float m_fDefDiv = 4.0f;        // "defDiv"
    float m_fSpread = 0.0625f;     // "spread": 1/16 each way
    float m_fCritBase = 0.03125f;  // "critBase": 1/32
    float m_fCritPerDex = 0.01f;   // "critPerDex": DEX / 100
    float m_fCritMax = 0.5f;       // "critMax"
    float m_fCritAtkMul = 1.0f;    // "critAtkMul": a crit's base is ATK x this, DEF skipped
    float m_fFoeCritBase = 0.03125f;   // "foeCritBase": a monster's crit chance before its DEX
    float m_fWeaponScale = 1.0f;       // "weaponScale": times a weapon's damage (step 6)
};
// Reads them; a field missing keeps l_oDefaults'.
sDamageRules f_DamageRulesFromJson(const nlohmann::json& l_j, const sDamageRules& l_oDefaults = sDamageRules{});

// One hit's attacker and target.
struct sHitInput {
    int m_iAtk = 0;
    int m_iDef = 0;
    float m_fCritChance = 0.0f;   // f_HeroCritChance / f_FoeCritChance
    float m_fEva = 0.0f;          // the target's evasion, 0-1
    bool m_bForceCrit = false;    // (a scripted sure crit)
    bool m_bNoDodge = false;      // (the hit cannot miss: the hero's answer decides a monster's hit, not a roll)
};

struct sHitRoll {
    bool m_bMiss = false;
    bool m_bCrit = false;
    int m_iBase = 0;    // the base damage, the spread in it (0 on a miss)
};

class cDamageFormula {
public:
    sDamageRules m_oRules;

    float f_HeroCritChance(int l_iDex) const;
    float f_FoeCritChance(int l_iDex) const;
    // Steps 1-4 (see the top of this file). With the formula off: max(1, ATK - DEF), no rolls.
    sHitRoll f_Roll(const sHitInput& l_oIn, std::mt19937& l_oRng) const;
    // The base with no rolls (no dodge, crit or spread), at least 1: the unit of the plays' many small hits (a swipe,
    // an answer, a move's hit), each a share of a normal hit.
    int f_ExpectedBase(int l_iAtk, int l_iDef) const;
    // Step 6: a weapon's damage x weaponScale, rounded; a hit that did damage still does at least 1.
    int f_WeaponHit(int l_iDmg) const;
    // Step 5's last part: a metal target takes 0 or 1 from a hit that is not critical.
    static int f_MetalHit(int l_iDmg, bool l_bCrit, std::mt19937& l_oRng);
    // A group attack's share for the l_iIndex-th target (0 first): a row (whip) 100/80/65/50, all (boomerang)
    // 100/75/60/50/40, the last value for the rest (docs/gameplay/32 §9.3).
    static float f_GroupShare(int l_iIndex, bool l_bAll);
};

}  // namespace toms
