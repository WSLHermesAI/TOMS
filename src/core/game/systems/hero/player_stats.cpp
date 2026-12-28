// player_stats.cpp -- data/stats.json's attributes and level-ups, the Status tab's points (player_stats.h)
#include "player_stats.h"

#include "field_keys.h"

#include <json.hpp>

#include <algorithm>

namespace toms {

std::vector<std::string> cPlayerStats::f_AttrIds() const {
    std::vector<std::string> l_vOut;
    for (const sAttrDef& l_oA : m_vDefs) l_vOut.push_back(l_oA.m_strId);
    return l_vOut;
}

sLevelGains cPlayerStats::f_GainExp(int l_iGain, int& l_iExp, int& l_iLv, std::map<std::string, int>& l_mapAttrs) const {
    sLevelGains l_oG;
    l_iExp += l_iGain;
    const std::vector<sLevelRow>& l_vT = m_oLevelUp.m_vTable;
    if (l_vT.empty()) {
        l_oG.m_iLevels = f_LevelUps(l_iExp, l_iLv, m_oLevelUp.m_iExpPerLevel, m_oLevelUp.m_iMaxLevel);
    } else {
        std::vector<int> l_vNext;
        for (const sLevelRow& l_oR : l_vT) l_vNext.push_back(l_oR.m_iNext);
        l_oG.m_iLevels = f_LevelUpsTable(l_iExp, l_iLv, l_vNext, m_oLevelUp.m_iExpPerLevel, m_oLevelUp.m_iMaxLevel);
    }
    for (int l_iI = 0; l_iI < l_oG.m_iLevels; l_iI++) {
        const int l_iReached = l_iLv - l_oG.m_iLevels + 1 + l_iI;
        if (l_iReached - 1 < (int)l_vT.size()) {   // the table: what this level adds over the one before
            const sLevelRow& l_oNow = l_vT[(size_t)(l_iReached - 1)];
            const sLevelRow& l_oWas = l_vT[(size_t)(l_iReached - 2)];
            l_oG.m_iAtk += l_oNow.m_iAtk - l_oWas.m_iAtk;
            l_oG.m_iDef += l_oNow.m_iDef - l_oWas.m_iDef;
            l_oG.m_iMaxhp += l_oNow.m_iMaxhp - l_oWas.m_iMaxhp;
        } else {
            l_oG.m_iAtk += m_oLevelUp.m_iAtk;
            l_oG.m_iDef += m_oLevelUp.m_iDef;
            l_oG.m_iMaxhp += m_oLevelUp.m_iMaxhp;
        }
        for (const sAttrDef& l_oA : m_vDefs) l_mapAttrs[l_oA.m_strId] += l_oA.m_iPerLevel;
        l_oG.m_iPoints += f_PointsForLevel(m_oLevelUp.m_vPoints, l_iReached, m_oLevelUp.m_iFreePoints);   // placed on the Status tab
    }
    return l_oG;
}

sStartStats cPlayerStats::f_Start(const sStartStats& l_oDefaults) const {
    if (m_oLevelUp.m_vTable.empty()) return l_oDefaults;
    const sLevelRow& l_oR = m_oLevelUp.m_vTable.front();
    return sStartStats{l_oR.m_iAtk, l_oR.m_iDef, l_oR.m_iMaxhp};
}

void cPlayerStats::f_ResetAttrs(std::map<std::string, int>& l_mapAttrs, int l_iLv) const {
    l_mapAttrs.clear();
    for (const sAttrDef& l_oA : m_vDefs) l_mapAttrs[l_oA.m_strId] = l_oA.m_iBase + l_oA.m_iPerLevel * std::max(0, l_iLv - 1);
}

void cPlayerStats::f_LoadWeaponAtk(const nlohmann::json& l_j) {
    m_mapWeaponAtk.clear();
    if (!l_j.is_object()) return;
    for (const auto& [l_strWeapon, l_jFrom] : l_j.items())
        if (l_jFrom.is_object())
            for (const auto& [l_strAttr, l_jPer] : l_jFrom.items())
                if (l_jPer.is_number()) m_mapWeaponAtk[l_strWeapon][l_strAttr] = l_jPer.get<float>();
}

sAttrDef cPlayerStats::f_ForWeapon(const sAttrDef& l_oA, const std::string& l_strWeapon) const {
    const auto l_itWeapon = m_mapWeaponAtk.find(l_strWeapon);
    if (l_itWeapon == m_mapWeaponAtk.end()) return l_oA;
    sAttrDef l_oOut = l_oA;
    auto& l_vE = l_oOut.m_vEffects;
    l_vE.erase(std::remove_if(l_vE.begin(), l_vE.end(), [](const auto& l_oE) { return l_oE.first == field::g_pszAtk; }), l_vE.end());
    if (const auto l_it = l_itWeapon->second.find(l_oA.m_strId); l_it != l_itWeapon->second.end()) l_vE.insert(l_vE.begin(), {std::string(field::g_pszAtk), l_it->second});
    return l_oOut;
}

std::vector<std::pair<const sAttrDef*, float>> cPlayerStats::f_DamageFrom(const std::string& l_strWeapon) const {
    std::vector<std::pair<const sAttrDef*, float>> l_vOut;
    for (const sAttrDef& l_oA : m_vDefs)
        for (const auto& [l_strS, l_fPer] : f_ForWeapon(l_oA, l_strWeapon).m_vEffects)
            if (l_strS == field::g_pszAtk && l_fPer > 0.0f) l_vOut.push_back({&l_oA, l_fPer});
    return l_vOut;
}

float cPlayerStats::f_Effect(const std::string& l_strStat, const std::function<int(const std::string&)>& l_fnValue, const std::string& l_strWeapon) const {
    float l_fTotal = 0.0f;
    for (const sAttrDef& l_oA : m_vDefs)
        for (const auto& [l_strS, l_fPer] : f_ForWeapon(l_oA, l_strWeapon).m_vEffects)
            if (l_strS == l_strStat) l_fTotal += (float)(l_fnValue(l_oA.m_strId) - l_oA.m_iBase) * l_fPer;
    return l_fTotal;
}

int cPlayerStats::f_DraftTotal() const {
    int l_iN = 0;
    for (const auto& [l_strId, l_iK] : m_mapDraft) l_iN += l_iK;
    return l_iN;
}

bool cPlayerStats::f_Spend(int l_iIndex, int l_iPointsLeft) {
    if (l_iPointsLeft - f_DraftTotal() <= 0 || l_iIndex < 0 || l_iIndex >= (int)m_vDefs.size()) return false;
    m_mapDraft[m_vDefs[(size_t)l_iIndex].m_strId] += 1;
    return true;
}

bool cPlayerStats::f_Unspend(int l_iIndex) {
    if (l_iIndex < 0 || l_iIndex >= (int)m_vDefs.size()) return false;
    const auto l_itIt = m_mapDraft.find(m_vDefs[(size_t)l_iIndex].m_strId);
    if (l_itIt == m_mapDraft.end()) return false;
    if (--l_itIt->second <= 0) m_mapDraft.erase(l_itIt);
    return true;
}

int cPlayerStats::f_Confirm(std::map<std::string, int>& l_mapAttrs, int& l_iPoints) {
    const int l_iN = std::min(f_DraftTotal(), l_iPoints);
    if (l_iN <= 0) return 0;
    for (const auto& [l_strId, l_iK] : m_mapDraft) l_mapAttrs[l_strId] += l_iK;
    l_iPoints -= l_iN;
    m_mapDraft.clear();
    return l_iN;
}

bool cPlayerStats::f_ResetDraft() {
    if (m_mapDraft.empty()) return false;
    m_mapDraft.clear();
    return true;
}

}  // namespace toms
