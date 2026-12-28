// attribute_guide.h -- what an attribute's point does, and how much it does for the weapon in the hero's hand (the owner,
// 2026-12-28: "every attribute must say what adding it does; do different weapons need different ones"; docs/gameplay/03
// §3b). The Status tab and a weapon's details read it.
//
// Made once; data/stats.json "guide" fills it at load. It works out words only: the numbers an attribute's effects have
// are the attribute's own (sAttrDef), what lives in other files (the crit chance) is handed in as a fact.
#pragma once

#include "json_fwd.h"

#include <map>
#include <string>
#include <vector>

namespace toms {

class cLocale;
struct sAttrDef;

// Something a point gives that is not in the attribute's own effects
struct sAttrFact {
    std::string m_strAttr, m_strStat;   // "dex", "critChance" (its label: text.json stat.effect.<stat>)
    float m_fPer = 0.0f;                // each point
    float m_fNow = 0.0f;                // in total now
};

// How much an attribute does for a weapon
struct sAttrUse {
    int m_iRank = 0;                    // 3 matters most, 2 helps, 1 little; 0: nothing known
    std::string m_strTextKey;           // why
    std::string m_strNumber;            // the setting whose value the words show as {n} ("" = none)
};

class cAttributeGuide {
public:
    void f_Load(const nlohmann::json& l_j);                       // stats.json "guide"
    // The weapon's own line, else its play's (weapon_play.json "play"), else the attribute's "all"
    sAttrUse f_Use(const std::string& l_strAttr, const std::string& l_strWeapon, const std::string& l_strPlay) const;
    void f_SetNumber(const std::string& l_strName, float l_fValue) { m_mapNumbers[l_strName] = l_fValue; }

    std::string f_PerPoint(const sAttrDef& l_oA, const std::vector<sAttrFact>& l_vFacts, const cLocale& l_oL) const;           // "+3 Max HP"
    std::string f_Total(const sAttrDef& l_oA, int l_iAboveBase, const std::vector<sAttrFact>& l_vFacts, const cLocale& l_oL) const;
    std::string f_RankText(int l_iRank, const cLocale& l_oL) const;
    std::string f_Why(const sAttrUse& l_oU, const cLocale& l_oL) const;

private:
    bool f_Hidden(const std::string& l_strStat) const;
    std::map<std::string, std::map<std::string, sAttrUse>> m_mapUses;   // attribute -> weapon, play or "all"
    std::vector<std::string> m_vHide;                                   // effects no fight of today shows
    std::map<std::string, float> m_mapNumbers;
};

}  // namespace toms
