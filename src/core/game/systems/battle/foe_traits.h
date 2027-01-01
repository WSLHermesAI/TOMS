// foe_traits.h -- the monsters' specials (docs/gameplay/34 §2.5; the owner, 2027-01-01: "make monsters have some special so
// user has to make different strategy to defeat the monster"). Each one makes plain attacking a poor answer and has answers of
// its own: thorns (a spell, a bow, an ultimate, Defend), regen (poison, a fast end), rage (Defend, a big last blow), shell
// (a spell, an ultimate, a perfect guard or a break cracks it), drain (guard: no damage done, nothing healed).
// Made once by the battle from battle.json "traits"; a monster's own are bits (sEnemyInst::m_uTraits). It only works out
// numbers: no game, no drawing.
#pragma once

#include "json_fwd.h"

#include <cstdint>
#include <string>
#include <vector>

namespace toms {

enum eFoeTrait : uint32_t { eTRAIT_THORNS = 1u, eTRAIT_REGEN = 2u, eTRAIT_RAGE = 4u, eTRAIT_SHELL = 8u, eTRAIT_DRAIN = 16u };

struct sTraitRules {
    float m_fThorns = 0.4f;      // of a plain blow of its own, to the hero, for each close attack
    float m_fRegen = 0.12f;      // of its whole HP, after each of its turns
    float m_fRageBelow = 0.5f;   // from this share of its HP ...
    float m_fRageAtk = 1.5f;     // ... its ATK, times this
    float m_fShell = 0.5f;       // a weapon's hit on the whole shell, times this
    float m_fDrain = 1.0f;       // of the damage it does
};

struct sTraitText { const char* m_pszName; const char* m_pszTip; };   // text.json keys: its mark, and how to beat it

// What each kind of weapon does to a monster (docs/gameplay/17 §10; the owner, 2027-01-01: "only high floors monster have
// weapon resistances"): a hit, times this; under 1 it resists, over 1 it is weak to it. The spells go by element instead.
struct sWeaponResist {
    float m_fMelee = 1.0f, m_fRanged = 1.0f, m_fMagic = 1.0f;
    float f_Of(const std::string& l_strKind) const;   // trait_names.h weapon_kind; any other: 1
    int f_Hit(const std::string& l_strKind, int l_iDmg) const;
    bool f_Any() const { return m_fMelee != 1.0f || m_fRanged != 1.0f || m_fMagic != 1.0f; }
};
sWeaponResist f_WeaponResistFromJson(const nlohmann::json& l_jResist);   // enemies.json "weaponResist"
std::vector<const char*> f_ResistMarks(const sWeaponResist& l_oR);       // its marks (text.json keys): what it resists, then fears

sTraitRules f_TraitRulesFromJson(const nlohmann::json& l_jTraits);   // battle.json "traits"
uint32_t f_TraitsFromJson(const nlohmann::json& l_jNames);           // enemies.json "traits"; an unknown name is said and left out
std::vector<sTraitText> f_TraitTexts(uint32_t l_uTraits);            // in a fixed order

class cFoeTraits {
public:
    void f_SetRules(const sTraitRules& l_oR) { m_oRules = l_oR; }

    int f_Prick(uint32_t l_uTraits, int l_iItsBlow, int l_iHeroHp) const;              // to the hero; it never fells him
    int f_Regen(uint32_t l_uTraits, int l_iHp, int l_iMaxHp, bool l_bPoisoned) const;  // the HP back now
    bool f_Rages(uint32_t l_uTraits, int l_iHp, int l_iMaxHp) const;                   // hurt enough to rage
    float f_RageAtk() const { return m_oRules.m_fRageAtk; }
    int f_OnShell(uint32_t l_uTraits, bool l_bCracked, int l_iDmg) const;              // what a weapon's hit does
    int f_Drain(uint32_t l_uTraits, int l_iHp, int l_iMaxHp, int l_iDone) const;       // the HP back for the damage done

private:
    sTraitRules m_oRules;
};

}  // namespace toms
