// player_stats.cpp -- data/stats.json's attributes and level-ups, the Status tab's points (player_stats.h)
#include "player_stats.h"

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
    l_oG.m_iLevels = f_LevelUps(l_iExp, l_iLv, m_oLevelUp.m_iExpPerLevel, m_oLevelUp.m_iMaxLevel);
    for (int l_iI = 0; l_iI < l_oG.m_iLevels; l_iI++) {
        const int l_iReached = l_iLv - l_oG.m_iLevels + 1 + l_iI;
        l_oG.m_iAtk += m_oLevelUp.m_iAtk;
        l_oG.m_iDef += m_oLevelUp.m_iDef;
        l_oG.m_iMaxhp += m_oLevelUp.m_iMaxhp;
        for (const sAttrDef& l_oA : m_vDefs) l_mapAttrs[l_oA.m_strId] += l_oA.m_iPerLevel;
        l_oG.m_iPoints += f_PointsForLevel(m_oLevelUp.m_vPoints, l_iReached, m_oLevelUp.m_iFreePoints);   // placed on the Status tab
    }
    return l_oG;
}

void cPlayerStats::f_ResetAttrs(std::map<std::string, int>& l_mapAttrs, int l_iLv) const {
    l_mapAttrs.clear();
    for (const sAttrDef& l_oA : m_vDefs) l_mapAttrs[l_oA.m_strId] = l_oA.m_iBase + l_oA.m_iPerLevel * std::max(0, l_iLv - 1);
}

float cPlayerStats::f_Effect(const std::string& l_strStat, const std::function<int(const std::string&)>& l_fnValue) const {
    float l_fTotal = 0.0f;
    for (const sAttrDef& l_oA : m_vDefs)
        for (const auto& [l_strS, l_fPer] : l_oA.m_vEffects)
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
