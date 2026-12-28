// player_stats.h -- data/stats.json's attributes and level-ups, and the Status tab's points, as an object of its own
// (the owner, 2026-12-07: "game_inventory.cpp ... should have its own class"; docs/project/12 §8).
//
// It keeps the attributes' definitions (str, dex, agi, ...: base, per level, what each point above the base does), the
// level-up rule (EXP per level, what a level adds, the points it gives) and the points placed on the Status tab but not
// confirmed yet (the owner 2026-10-24: + and - only move points in a draft; Confirm makes them the attributes).
//
// Made once with the game; stats.json fills it at load (f_Defs, f_LevelUp). The player's numbers are not its own: the
// game hands them in (the attributes map, the level, the EXP, the points left) and gets the result back.
#pragma once

#include "attribute_guide.h"
#include "player_menu_rules.h"   // toms::sLevelPoints

#include "json_fwd.h"

#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace toms {

// One attribute of stats.json
struct sAttrDef {
    std::string m_strId, m_strShortName, m_strNameKey, m_strDescKey;
    int m_iBase = 5, m_iPerLevel = 1;
    std::vector<std::pair<std::string, float>> m_vEffects;   // (stat, per point above base)
};

// stats.json "levelUp". maxLevel: the top level; points: the attribute points each level gives (by level reached),
// freePoints below them.
// One row of stats.json levelUp.table (docs/gameplay/34 §2): the hero at that level (row 0 = Lv 1, the new game's
// stats) and the EXP from it to the next level. Made by tools/balance/apply_dq3_curve.py.
struct sLevelRow {
    int m_iNext = 0, m_iAtk = 0, m_iDef = 0, m_iMaxhp = 0;
};

struct sLevelUpRule {
    int m_iExpPerLevel = 30, m_iAtk = 2, m_iDef = 1, m_iMaxhp = 10, m_iFreePoints = 0, m_iMaxLevel = 99;
    std::vector<sLevelPoints> m_vPoints;
    std::vector<sLevelRow> m_vTable;   // empty: expPerLevel and the flat gains above
};

// A new game's hero: the table's first row, else the defaults handed in
struct sStartStats {
    int m_iAtk = 0, m_iDef = 0, m_iMaxhp = 0;
};

// What levels gained add (the attributes' own per-level part goes into the map handed in)
struct sLevelGains {
    int m_iLevels = 0;
    int m_iAtk = 0, m_iDef = 0, m_iMaxhp = 0, m_iPoints = 0;
};

class cPlayerStats {
public:
    // ---- data (stats.json, at load)
    std::vector<sAttrDef>& f_Defs() { return m_vDefs; }
    const std::vector<sAttrDef>& f_Defs() const { return m_vDefs; }
    std::vector<std::string> f_AttrIds() const;
    sLevelUpRule& f_LevelUp() { return m_oLevelUp; }
    const sLevelUpRule& f_LevelUp() const { return m_oLevelUp; }
    cAttributeGuide& f_Guide() { return m_oGuide; }                // what each does, for which weapon (words)
    const cAttributeGuide& f_Guide() const { return m_oGuide; }

    // ---- levels: EXP gained; l_iExp and l_iLv go on, the attributes' per-level part is added to l_mapAttrs
    sLevelGains f_GainExp(int l_iGain, int& l_iExp, int& l_iLv, std::map<std::string, int>& l_mapAttrs) const;
    void f_ResetAttrs(std::map<std::string, int>& l_mapAttrs, int l_iLv) const;   // base + per level, for that level
    sStartStats f_Start(const sStartStats& l_oDefaults) const;   // the level table's Lv 1 row, else l_oDefaults
    // stats.json "weaponAtk" (the owner, 2026-12-28, Q310): the magic staffs hit by INT alone, daggers by STR and AGI, bows by STR and DEX
    void f_LoadWeaponAtk(const nlohmann::json& l_j);
    sAttrDef f_ForWeapon(const sAttrDef& l_oA, const std::string& l_strWeapon) const;   // its effects with that weapon in hand
    std::vector<std::pair<const sAttrDef*, float>> f_DamageFrom(const std::string& l_strWeapon) const;   // what its ATK comes from, and how much a point
    // A stat's change from the attributes above their base (l_fnValue: an attribute's value now, gear included), with that weapon in hand
    float f_Effect(const std::string& l_strStat, const std::function<int(const std::string&)>& l_fnValue, const std::string& l_strWeapon = {}) const;

    // ---- the Status tab's points: a draft (+ / -) until Confirm. False: not done (the game plays the deny sound).
    std::map<std::string, int>& f_Draft() { return m_mapDraft; }
    const std::map<std::string, int>& f_Draft() const { return m_mapDraft; }
    int f_DraftTotal() const;
    bool f_Spend(int l_iIndex, int l_iPointsLeft);   // one point on that attribute (l_iPointsLeft: the player's not placed)
    bool f_Unspend(int l_iIndex);                    // only a point placed in this draft comes back
    // The draft made the attributes, the points taken (as many as there are); the number placed (0: nothing to place)
    int f_Confirm(std::map<std::string, int>& l_mapAttrs, int& l_iPoints);
    bool f_ResetDraft();                             // false: there was nothing to drop

private:
    std::vector<sAttrDef> m_vDefs;
    sLevelUpRule m_oLevelUp;
    cAttributeGuide m_oGuide;
    std::map<std::string, std::map<std::string, float>> m_mapWeaponAtk;   // weapon -> attribute -> ATK a point
    std::map<std::string, int> m_mapDraft;
};

}  // namespace toms
