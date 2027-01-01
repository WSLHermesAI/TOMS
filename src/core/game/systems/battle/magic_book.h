// magic_book.h -- the magic (docs/gameplay/33_MAGIC.md): four elements, thunder, light, dark and poison, five levels each,
// read from data/magic.json (written by tools/make_magic.py) as an object of its own.
//
// It knows the spells (each one's element, level, the hero level that teaches it, its MP, its power for the hero and
// for a monster, all monsters or one, its poison), the hero's MP (its top by level, its refill), and the rules of a
// spell's damage, as in Dragon Quest: a spell's power is its own (a range, not ATK against DEF); the target's
// resistance to its element multiplies it (enemies.json "magic" "resist": 0 nothing, 0.5 half, 1.5 a weakness), and a
// clever monster ("int") shrugs off part of any spell.
//
// It also hands the game the spells' shows (special_moves.json's format: the hero draws the element's sign) and the
// monsters' spell moves (moves.json's format), which the game adds to its tables.
//
// Made once with the game; magic.json fills it at load. Pure: data and functions only; no Game dependency.
#pragma once

#include <json.hpp>

#include "battle_rules.h"   // toms::sMoveChoice

#include <map>
#include <string>
#include <vector>

namespace toms {

struct sElementDef {
    std::string m_strId;                 // thunder, light, dark, poison
    std::string m_strNameKey;            // a text key ("magic.el.thunder")
    std::string m_strSign;               // the shape the hero draws (gesture.h: bolt, diamond, moon, snake)
    std::string m_strPromptKey;          // "Draw the sign of thunder!"
};

// How a spell looks when a monster casts it on the hero (the hero's own is its show)
struct sSpellFx {
    std::string m_strCast, m_strProjectile, m_strImpact;   // battle.particle effects: on the caster, flying, where it lands
    std::string m_strCastSound, m_strHitSound;             // resources.json sound keys
    bool m_bSky = false;                                  // it falls from above the target (thunder, light) instead of flying from the caster
};

struct sSpellDef {
    std::string m_strId;                 // "thunder_1"
    std::string m_strElement;            // its element's id
    int m_iLevel = 1;                    // 1..5
    std::string m_strNameKey;            // a text key ("magic.thunder_1")
    int m_iLearnLv = 1;                  // the hero level that teaches it
    int m_iMp = 0;                       // what it costs the hero
    int m_iPowerMin = 0, m_iPowerMax = 0;         // the hero's: the damage before the target's resistance
    int m_iFoePowerMin = 0, m_iFoePowerMax = 0;   // a monster's on the hero (before the guard)
    bool m_bAll = false;                 // it hits every monster (the hero's)
    float m_fPoisonPct = 0.0f;           // poison left on the target: this share of its top HP a tick ...
    int m_iPoisonTicks = 0;              // ... this many ticks (0: no poison)
    std::string m_strShow;               // the hero's: its show in f_Shows() (a special move)
    std::string m_strFoeMove;            // a monster's: its move in f_FoeMoves()
    sSpellFx m_oFx;
};

// A monster's magic (enemies.json "magic"): its resistance to each element (a multiplier, 1 when not given) and its INT (not
// given: a plain one, which changes nothing).
inline constexpr int g_iPlainInt = 10;
struct sMagicResist {
    std::map<std::string, float> m_mapMul;
    int m_iInt = g_iPlainInt;
};

struct sMagicRules {
    int m_iStartMaxMp = 10, m_iMpPerLevel = 3;     // the hero's top MP: start + per level above 1 (+ INT's "maxmp")
    int m_iWalkSteps = 10, m_iWalkMp = 1;          // walking gives back walkMp every walkSteps steps ...
    std::vector<std::string> m_vWalkWeapons;       // ... only with one of these weapons equipped (empty: any; Q181a: staff, wand)
    bool m_bLevelUpRefill = true;                  // a level up fills the MP
    int m_iIntFrom = g_iPlainInt;                  // INT above this ...
    float m_fIntPer = 0.01f, m_fIntMax = 0.6f;     // ... takes this much off any spell for each point, at most this
    float m_fIntLowPer = 0.05f;                    // INT below it: this much more from any spell for each point (it fears magic)
    int m_iPoisonTickMs = 1000;                    // a poison tick
    float m_fBossPoisonMul = 0.4f, m_fHeroPoisonMul = 0.5f;   // poison on a boss / on the hero: this much of the rate
    float m_fWeakAt = 1.2f, m_fResistAt = 0.6f;    // the words over the target: "Weak!" from this multiplier, "Resisted" up to this
};

class cMagicBook {
public:
    void f_Load(const nlohmann::json& l_jJ);       // data/magic.json

    const sMagicRules& f_Rules() const { return m_oRules; }
    const std::vector<sElementDef>& f_Elements() const { return m_vElements; }
    const sElementDef* f_Element(const std::string& l_strId) const;
    const sSpellDef* f_Find(const std::string& l_strId) const;
    const sSpellDef* f_ForFoeMove(const std::string& l_strMoveId) const;   // a monster move's spell (null: not a spell)
    std::vector<const sSpellDef*> f_SpellsOf(const std::string& l_strElement) const;   // level 1 to 5
    bool f_Learned(const sSpellDef& l_oS, int l_iHeroLv) const { return l_iHeroLv >= l_oS.m_iLearnLv; }
    bool f_AnyLearned(int l_iHeroLv) const;
    // The spells a hero of this level knows that were not known one level below (for the level-up notice)
    std::vector<const sSpellDef*> f_NewAt(int l_iHeroLv) const;

    // ---- MP
    int f_MaxMp(int l_iHeroLv, float l_fBonus) const;   // l_fBonus: the attributes' "maxmp" (INT)

    // ---- damage
    // The hero's spell before the target: its power range at roll (0..1), more by powerPct (INT's "magicPower", %)
    int f_HeroRaw(const sSpellDef& l_oS, float l_fRoll, float l_fPowerPct) const;
    // A target's multiplier for an element: its resistance, times what its INT takes off
    float f_IntMul(int l_iInt) const;   // what its INT does to any spell: above 1 it fears magic, below 1 it resists
    float f_ResistMul(const sMagicResist& l_oR, const std::string& l_strElement) const;
    int f_VsTarget(int l_iRaw, const sMagicResist& l_oR, const std::string& l_strElement) const;   // 0 when immune
    int f_FoeRaw(const sSpellDef& l_oS, float l_fRoll) const;   // a monster's on the hero
    // One poison tick on a target of this top HP (l_fMul: bossPoisonMul / heroPoisonMul, else 1); at least 1
    int f_PoisonTick(const sSpellDef& l_oS, int l_iMaxHp, float l_fMul) const;

    // ---- what the game adds to its tables
    const nlohmann::json& f_Shows() const { return m_jShows; }         // special_moves.json format
    const nlohmann::json& f_FoeMoves() const { return m_jFoeMoves; }   // moves.json format

private:
    sMagicRules m_oRules;
    std::vector<sElementDef> m_vElements;
    std::map<std::string, sSpellDef> m_mapSpells;
    std::map<std::string, std::string> m_mapFoeMoveSpell;   // monster move id -> spell id
    nlohmann::json m_jShows = nlohmann::json::object(), m_jFoeMoves = nlohmann::json::object();
};

// enemies.json "magic": { "resist": { "light": 1.5, "poison": 0 }, "int": 40, "spells": [...] }
sMagicResist f_MagicResistFromJson(const nlohmann::json& l_jMagic);
// Its "spells" ([{ "id": "magic_dark_1", "chance": 20 }]: a monster move of magic.json "foeMoves", its share of all its picks
// in %) added to its moves: the moves it has keep what is left between them as they had it (none: a plain strike).
void f_AddSpellChoices(std::vector<sMoveChoice>& l_vMoves, const nlohmann::json& l_jMagic);

}  // namespace toms
