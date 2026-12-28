// attribute_guide.cpp -- see attribute_guide.h.
#include "attribute_guide.h"

#include "field_keys.h"
#include "game_helpers.h"
#include "game_names.h"
#include "localization.h"
#include "hero_names.h"
#include "player_stats.h"
#include "text_keys.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace toms {

namespace {

std::string f_Number(float l_fV, bool l_bSign) {
    char l_szText[32];
    if (std::fabs(l_fV - std::round(l_fV)) < 0.001f) std::snprintf(l_szText, sizeof l_szText, l_bSign ? "%+d" : "%d", (int)std::lround(l_fV));
    else std::snprintf(l_szText, sizeof l_szText, l_bSign ? "%+.1f" : "%.1f", (double)l_fV);
    return l_szText;
}

// "+2% Spell damage"
std::string f_Effect(const std::string& l_strStat, float l_fV, const cLocale& l_oL) {
    const bool l_bPct = l_strStat == stat_effect::g_pszSkillPower || l_strStat == stat_effect::g_pszGoldGain || l_strStat == stat_effect::g_pszMagicPower ||
                        l_strStat == stat_effect::g_pszCritChance;
    return f_Number(l_fV, true) + (l_bPct ? "% " : " ") + l_oL.f_Tr(key_prefix::g_pszStatEffect + l_strStat);
}

void f_Join(std::string& l_strAll, const std::string& l_strOne) { l_strAll += (l_strAll.empty() ? "" : " · ") + l_strOne; }

}  // namespace

void cAttributeGuide::f_Load(const nlohmann::json& l_j) {
    m_mapUses.clear();
    m_vHide.clear();
    if (!l_j.is_object()) return;
    if (const auto l_it = l_j.find(field::g_pszHide); l_it != l_j.end() && l_it->is_array())
        for (const auto& l_jS : *l_it) if (l_jS.is_string()) m_vHide.push_back(l_jS.get<std::string>());
    const auto l_itUses = l_j.find(field::g_pszUses);
    if (l_itUses == l_j.end() || !l_itUses->is_object()) return;
    for (const auto& [l_strAttr, l_jFor] : l_itUses->items()) {
        if (!l_jFor.is_object()) continue;
        for (const auto& [l_strFor, l_jU] : l_jFor.items())
            if (l_jU.is_object()) m_mapUses[l_strAttr][l_strFor] = {std::clamp(l_jU.value(field::g_pszRank, 1), 1, 3), l_jU.value(field::g_pszText, std::string()), l_jU.value(field::g_pszN, std::string())};
    }
}

sAttrUse cAttributeGuide::f_Use(const std::string& l_strAttr, const std::string& l_strWeapon, const std::string& l_strPlay) const {
    const auto l_itAttr = m_mapUses.find(l_strAttr);
    if (l_itAttr == m_mapUses.end()) return {};
    for (const std::string& l_strFor : {l_strWeapon, l_strPlay, std::string(attr_use::g_pszAll)})
        if (const auto l_it = l_itAttr->second.find(l_strFor); l_it != l_itAttr->second.end()) return l_it->second;
    return {};
}

bool cAttributeGuide::f_Hidden(const std::string& l_strStat) const { return std::find(m_vHide.begin(), m_vHide.end(), l_strStat) != m_vHide.end(); }

std::string cAttributeGuide::f_PerPoint(const sAttrDef& l_oA, const std::vector<sAttrFact>& l_vFacts, const cLocale& l_oL) const {
    std::string l_strAll;
    for (const auto& [l_strStat, l_fPer] : l_oA.m_vEffects)
        if (l_fPer != 0.0f && !f_Hidden(l_strStat)) f_Join(l_strAll, f_Effect(l_strStat, l_fPer, l_oL));
    for (const sAttrFact& l_oF : l_vFacts)
        if (l_oF.m_strAttr == l_oA.m_strId && l_oF.m_fPer != 0.0f) f_Join(l_strAll, f_Effect(l_oF.m_strStat, l_oF.m_fPer, l_oL));
    return l_strAll;
}

std::string cAttributeGuide::f_Total(const sAttrDef& l_oA, int l_iAboveBase, const std::vector<sAttrFact>& l_vFacts, const cLocale& l_oL) const {
    std::string l_strAll;
    for (const auto& [l_strStat, l_fPer] : l_oA.m_vEffects) {
        if (l_fPer == 0.0f || f_Hidden(l_strStat)) continue;
        float l_fV = (float)l_iAboveBase * l_fPer;
        if (l_strStat == field::g_pszAtk || l_strStat == field::g_pszDef || l_strStat == field::g_pszMaxhp) l_fV = std::floor(l_fV);   // as the game rounds them
        f_Join(l_strAll, f_Effect(l_strStat, l_fV, l_oL));
    }
    for (const sAttrFact& l_oF : l_vFacts)
        if (l_oF.m_strAttr == l_oA.m_strId && l_oF.m_fPer != 0.0f) f_Join(l_strAll, f_Effect(l_oF.m_strStat, l_oF.m_fNow, l_oL));
    return l_strAll;
}

std::string cAttributeGuide::f_RankText(int l_iRank, const cLocale& l_oL) const {
    return l_oL.f_Tr(l_iRank >= 3 ? ATTR_GUIDE_TEXT::g_pszRankMain : l_iRank == 2 ? ATTR_GUIDE_TEXT::g_pszRankHelps : ATTR_GUIDE_TEXT::g_pszRankLittle);
}

std::string cAttributeGuide::f_Why(const sAttrUse& l_oU, const cLocale& l_oL) const {
    if (l_oU.m_strTextKey.empty()) return {};
    const auto l_it = m_mapNumbers.find(l_oU.m_strNumber);
    return game_detail::f_TrParam(l_oL.f_Tr(l_oU.m_strTextKey), field::g_pszN, l_it == m_mapNumbers.end() ? std::string() : f_Number(l_it->second, false));
}

}  // namespace toms
