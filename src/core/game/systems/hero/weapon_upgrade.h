// weapon_upgrade.h -- the blacksmith's weapon upgrades and the monsters' item drops (docs/gameplay/30_WEAPON_UPGRADES.md).
// Pure rules over plain data (weapon_upgrade_test.cpp):
//   * a weapon's EXP only makes it READY for its next level; the blacksmith (rescued on F05) raises it, for gold
//     (goldPerLevel x the level reached) and, at some levels, its family's materials (data/weapon_upgrade.json);
//   * EXP past the next level's need is thrown away unless "keepExtraExp" (data/weapon_upgrade.json);
//   * a monster drops each item of its "drops" (enemies.json: [{"item", "chance"}]) with that chance.
#pragma once
#include "field_keys.h"
#include "tower_names.h"

#include <json.hpp>

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace toms {

struct sUpgradeCost {
    int m_iGold = 0;
    std::vector<std::pair<std::string, int>> m_vItems;   // item id, how many
};

struct sWeaponUpgradeRules {
    int m_iGoldPerLevel = 30;
    bool m_bKeepExtraExp = false;
    struct sFamily { std::vector<std::string> m_vWeapons; std::string m_strCommon, m_strRare; };
    std::map<std::string, sFamily> m_mapFamilies;                  // "bow" -> its weapons, its two materials
    std::map<int, std::pair<int, int>> m_mapNeeds;               // level reached -> (common count, rare count)
    // Ten Years Later (docs/gameplay/49 §6.3): the last levels need star shards, whatever the family; the top one awakens the weapon
    std::string m_strStar;                                       // the shards' item
    std::map<int, int> m_mapStars;                               // level reached -> how many
    int m_iAwakeLevel = 0;                                       // from this level on (0: never) its ultimate does m_fAwakeDamage times, with m_strAwakeFx
    float m_fAwakeDamage = 1.0f;
    std::string m_strAwakeFx;
    float f_UltimateX(int l_iWeaponLevel) const { return m_iAwakeLevel > 0 && l_iWeaponLevel >= m_iAwakeLevel ? m_fAwakeDamage : 1.0f; }
};

// data/weapon_upgrade.json: {"goldPerLevel", "keepExtraExp", "families": {name: {"weapons", "common", "rare"}},
// "needs": {"3": {"common": 1}, ...}}. Keys passed in: the json's field names (toms::field, the caller's).
inline sWeaponUpgradeRules f_UpgradeRulesFromJson(const nlohmann::json& l_jJ, const char* l_pszGoldPerLevel, const char* l_pszKeepExtraExp,
                                                 const char* l_pszFamilies, const char* l_pszWeapons, const char* l_pszCommon,
                                                 const char* l_pszRare, const char* l_pszNeeds) {
    sWeaponUpgradeRules l_oR;
    if (!l_jJ.is_object()) return l_oR;
    l_oR.m_iGoldPerLevel = std::max(0, l_jJ.value(l_pszGoldPerLevel, 30));
    l_oR.m_bKeepExtraExp = l_jJ.value(l_pszKeepExtraExp, false);
    const auto l_oItF = l_jJ.find(l_pszFamilies);
    if (l_oItF != l_jJ.end() && l_oItF->is_object())
        for (auto l_oIt = l_oItF->begin(); l_oIt != l_oItF->end(); ++l_oIt) {
            if (!l_oIt->is_object()) continue;
            sWeaponUpgradeRules::sFamily l_oF;
            const auto l_oItW = l_oIt->find(l_pszWeapons);
            if (l_oItW != l_oIt->end() && l_oItW->is_array())
                for (const auto& l_jW : *l_oItW) if (l_jW.is_string()) l_oF.m_vWeapons.push_back(l_jW.get<std::string>());
            l_oF.m_strCommon = l_oIt->value(l_pszCommon, std::string());
            l_oF.m_strRare = l_oIt->value(l_pszRare, std::string());
            l_oR.m_mapFamilies[l_oIt.key()] = l_oF;
        }
    const auto l_oItN = l_jJ.find(l_pszNeeds);
    if (l_oItN != l_jJ.end() && l_oItN->is_object())
        for (auto l_oIt = l_oItN->begin(); l_oIt != l_oItN->end(); ++l_oIt) {
            if (!l_oIt->is_object()) continue;
            const int l_iLv = std::atoi(l_oIt.key().c_str());
            if (l_iLv > 0) l_oR.m_mapNeeds[l_iLv] = {std::max(0, l_oIt->value(l_pszCommon, 0)), std::max(0, l_oIt->value(l_pszRare, 0))};
        }
    return l_oR;
}

// The same file's "star" (the shards' item), "needs": {"11": {"star": 1}} and "awakening": {"level", "damage", "fx"}
inline void f_StarRulesFromJson(const nlohmann::json& l_jJ, sWeaponUpgradeRules& l_oR) {
    if (!l_jJ.is_object()) return;
    l_oR.m_strStar = l_jJ.value(field::g_pszStar, std::string());
    const nlohmann::json l_jNeeds = l_jJ.value(field::g_pszNeeds, nlohmann::json::object());   // (kept: items() of a temporary reads freed memory; the web stopped on it)
    for (const auto& [l_strLv, l_jN] : l_jNeeds.items())
        if (l_jN.is_object() && l_jN.value(field::g_pszStar, 0) > 0) l_oR.m_mapStars[std::atoi(l_strLv.c_str())] = l_jN.value(field::g_pszStar, 0);
    const nlohmann::json l_jA = l_jJ.value(field::g_pszAwakening, nlohmann::json::object());
    l_oR.m_iAwakeLevel = l_jA.value(field::g_pszLevel, 0);
    l_oR.m_fAwakeDamage = std::max(1.0f, l_jA.value(field::g_pszDamage, 1.0f));
    l_oR.m_strAwakeFx = l_jA.value(field::g_pszFx, std::string());
}

// The family a weapon belongs to (null: none, it needs no materials).
inline const sWeaponUpgradeRules::sFamily* f_UpgradeFamily(const sWeaponUpgradeRules& l_oR, const std::string& l_strWeapon) {
    for (const auto& [l_strName, l_oF] : l_oR.m_mapFamilies)
        if (std::find(l_oF.m_vWeapons.begin(), l_oF.m_vWeapons.end(), l_strWeapon) != l_oF.m_vWeapons.end()) return &l_oF;
    return nullptr;
}

// What raising this weapon to that level costs: gold, and its family's materials where that level needs them.
inline sUpgradeCost f_UpgradeCost(const sWeaponUpgradeRules& l_oR, const std::string& l_strWeapon, int l_iToLevel) {
    sUpgradeCost l_oC;
    l_oC.m_iGold = l_oR.m_iGoldPerLevel * std::max(0, l_iToLevel);
    if (const auto l_itS = l_oR.m_mapStars.find(l_iToLevel); l_itS != l_oR.m_mapStars.end() && !l_oR.m_strStar.empty()) l_oC.m_vItems.push_back({l_oR.m_strStar, l_itS->second});
    const auto l_itN = l_oR.m_mapNeeds.find(l_iToLevel);
    const sWeaponUpgradeRules::sFamily* l_pF = f_UpgradeFamily(l_oR, l_strWeapon);
    if (l_itN == l_oR.m_mapNeeds.end() || !l_pF) return l_oC;
    if (l_itN->second.first > 0 && !l_pF->m_strCommon.empty()) l_oC.m_vItems.push_back({l_pF->m_strCommon, l_itN->second.first});
    if (l_itN->second.second > 0 && !l_pF->m_strRare.empty()) l_oC.m_vItems.push_back({l_pF->m_strRare, l_itN->second.second});
    return l_oC;
}

inline int f_CountItem(const std::vector<std::string>& l_vInv, const std::string& l_strId) {
    return (int)std::count(l_vInv.begin(), l_vInv.end(), l_strId);
}

// What is missing to pay it: gold short (0: enough) and the materials short (id, how many more).
struct sUpgradeShort { int m_iGold = 0; std::vector<std::pair<std::string, int>> m_vItems; bool f_None() const { return m_iGold == 0 && m_vItems.empty(); } };
inline sUpgradeShort f_UpgradeShort(const sUpgradeCost& l_oC, int l_iGold, const std::vector<std::string>& l_vInv) {
    sUpgradeShort l_oS;
    l_oS.m_iGold = std::max(0, l_oC.m_iGold - l_iGold);
    for (const auto& [l_strId, l_iN] : l_oC.m_vItems) {
        const int l_iHave = f_CountItem(l_vInv, l_strId);
        if (l_iHave < l_iN) l_oS.m_vItems.push_back({l_strId, l_iN - l_iHave});
    }
    return l_oS;
}

// Pays it (call only when f_UpgradeShort is none): the gold, and each material from the inventory.
inline void f_PayUpgrade(const sUpgradeCost& l_oC, int& l_iGold, std::vector<std::string>& l_vInv) {
    l_iGold -= l_oC.m_iGold;
    for (const auto& [l_strId, l_iN] : l_oC.m_vItems)
        for (int l_iK = 0; l_iK < l_iN; l_iK++) {
            auto l_itIt = std::find(l_vInv.begin(), l_vInv.end(), l_strId);
            if (l_itIt != l_vInv.end()) l_vInv.erase(l_itIt);
        }
}

// A weapon's EXP after a gain: past what the next level needs it is thrown away (cap: that need; < 0: no cap, the top
// level or keepExtraExp).
inline int f_GainWeaponExp(int l_iExp, int l_iGain, int l_iCap) {
    const int l_iNow = l_iExp + std::max(0, l_iGain);
    return l_iCap >= 0 ? std::min(l_iNow, std::max(l_iExp, l_iCap)) : l_iNow;
}

// ---- drops ----
struct sDropEntry { std::string m_strItem; float m_fChance = 0.0f; };

inline std::vector<sDropEntry> f_DropsFromJson(const nlohmann::json& l_jDrops, const char* l_pszItem, const char* l_pszChance) {
    std::vector<sDropEntry> l_vOut;
    if (!l_jDrops.is_array()) return l_vOut;
    for (const auto& l_jD : l_jDrops) {
        if (!l_jD.is_object()) continue;
        sDropEntry l_oD{l_jD.value(l_pszItem, std::string()), std::clamp(l_jD.value(l_pszChance, 0.0f), 0.0f, 1.0f)};
        if (!l_oD.m_strItem.empty() && l_oD.m_fChance > 0.0f) l_vOut.push_back(l_oD);
    }
    return l_vOut;
}

// Each entry rolled on its own (l_oFnRoll: 0..1, the caller's random numbers): the items that dropped.
template <class Roll>
std::vector<std::string> f_RollDrops(const std::vector<sDropEntry>& l_vDrops, Roll&& l_oFnRoll) {
    std::vector<std::string> l_vOut;
    for (const sDropEntry& l_oD : l_vDrops) if (l_oFnRoll() < l_oD.m_fChance) l_vOut.push_back(l_oD.m_strItem);
    return l_vOut;
}

}  // namespace toms
