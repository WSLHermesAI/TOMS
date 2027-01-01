// auto_profile.cpp -- auto-play's settings, read and written (auto_pilot.h; docs/gameplay/34 §3).
#include "auto_pilot.h"

#include "field_keys.h"
#include "guard_names.h"   // toms::field

#include <json.hpp>

#include <algorithm>
#include <string>
#include <vector>

namespace toms {

sAutoProfile f_AutoProfileFromJson(const nlohmann::json& l_jJ, const sAutoProfile& l_oBase) {
    sAutoProfile l_oP = l_oBase;
    if (!l_jJ.is_object()) return l_oP;
    l_oP.m_strName = l_jJ.value(field::g_pszName, l_oP.m_strName);
    l_oP.m_iThinkMs = std::max(0, l_jJ.value(field::g_pszThinkMs, l_oP.m_iThinkMs));
    l_oP.m_iPlayMs = std::max(0, l_jJ.value(field::g_pszPlayMs, l_oP.m_iPlayMs));
    l_oP.m_fSpeed = std::clamp(l_jJ.value(field::g_pszSpeed, l_oP.m_fSpeed), 0.1f, 1000.0f);
    l_oP.m_fSuccess = std::clamp(l_jJ.value(field::g_pszSuccess, l_oP.m_fSuccess), 0.0f, 1.0f);
    if (l_jJ.contains(field::g_pszSuccessRamp) && l_jJ[field::g_pszSuccessRamp].is_array()) {
        l_oP.m_vSuccessRamp.clear();
        for (const auto& l_jR : l_jJ[field::g_pszSuccessRamp])
            if (l_jR.is_object()) l_oP.m_vSuccessRamp.push_back({l_jR.value(field::g_pszFloor, 1), std::clamp(l_jR.value(field::g_pszSuccess, l_oP.m_fSuccess), 0.0f, 1.0f)});
        std::sort(l_oP.m_vSuccessRamp.begin(), l_oP.m_vSuccessRamp.end());
    }
    l_oP.m_fDetour = std::clamp(l_jJ.value(field::g_pszDetour, l_oP.m_fDetour), 0.0f, 1.0f);
    l_oP.m_fLoot = std::clamp(l_jJ.value(field::g_pszLoot, l_oP.m_fLoot), 0.0f, 1.0f);
    if (l_jJ.contains(field::g_pszDetourSteps)) {
        const auto& l_jD = l_jJ[field::g_pszDetourSteps];
        if (l_jD.is_number()) l_oP.m_vDetourSteps = {std::max(1, l_jD.get<int>())};
        else if (l_jD.is_array() && !l_jD.empty()) {
            l_oP.m_vDetourSteps.clear();
            for (const auto& l_jS : l_jD) if (l_jS.is_number()) l_oP.m_vDetourSteps.push_back(std::max(1, l_jS.get<int>()));
            if (l_oP.m_vDetourSteps.empty()) l_oP.m_vDetourSteps = {12};
        }
    }
    l_oP.m_iRetries = std::max(1, l_jJ.value(field::g_pszRetries, l_oP.m_iRetries));
    l_oP.m_strItemUse = l_jJ.value(field::g_pszItemUse, l_oP.m_strItemUse);
    l_oP.m_fHpBelow = std::clamp(l_jJ.value(field::g_pszHpBelow, l_oP.m_fHpBelow), 0.0f, 1.0f);
    l_oP.m_fDefendAt = std::clamp(l_jJ.value(field::g_pszDefendAt, l_oP.m_fDefendAt), 0.0f, 1.0f);
    l_oP.m_bUltimate = l_jJ.value(field::g_pszUseUltimate, l_oP.m_bUltimate);
    l_oP.m_bSpells = l_jJ.value(field::g_pszUseSpells, l_oP.m_bSpells);
    l_oP.m_bOpenGates = l_jJ.value(field::g_pszOpenGates, l_oP.m_bOpenGates);
    l_oP.m_bStopOnDeath = l_jJ.value(field::g_pszStopOnDeath, l_oP.m_bStopOnDeath);
    l_oP.m_iMaxMinutes = std::max(1, l_jJ.value(field::g_pszMaxMinutes, l_oP.m_iMaxMinutes));
    if (l_jJ.contains(field::g_pszGrant) && l_jJ[field::g_pszGrant].is_object()) l_oP.m_jGrant = l_jJ[field::g_pszGrant];
    l_oP.m_strStopAt = l_jJ.value(field::g_pszStopAt, l_oP.m_strStopAt);
    l_oP.m_strUntil = l_jJ.value(field::g_pszUntil, l_oP.m_strUntil);
    l_oP.m_bChestKeys = l_jJ.value(field::g_pszChestKeys, l_oP.m_bChestKeys);
    l_oP.m_uSeed = l_jJ.value(field::g_pszSeed, l_oP.m_uSeed);
    l_oP.m_iStepMs = std::max(10, l_jJ.value(field::g_pszStepMs, l_oP.m_iStepMs));
    return l_oP;
}

nlohmann::json f_AutoProfileToJson(const sAutoProfile& l_oP) {
    nlohmann::json l_jRamp = nlohmann::json::array();
    for (const auto& l_oR : l_oP.m_vSuccessRamp) l_jRamp.push_back({{field::g_pszFloor, l_oR.first}, {field::g_pszSuccess, l_oR.second}});
    return {{field::g_pszName, l_oP.m_strName}, {field::g_pszThinkMs, l_oP.m_iThinkMs}, {field::g_pszPlayMs, l_oP.m_iPlayMs}, {field::g_pszSpeed, l_oP.m_fSpeed},
            {field::g_pszSuccess, l_oP.m_fSuccess}, {field::g_pszSuccessRamp, l_jRamp}, {field::g_pszDetour, l_oP.m_fDetour},
            {field::g_pszLoot, l_oP.m_fLoot}, {field::g_pszDetourSteps, l_oP.m_vDetourSteps}, {field::g_pszRetries, l_oP.m_iRetries},
            {field::g_pszItemUse, l_oP.m_strItemUse}, {field::g_pszHpBelow, l_oP.m_fHpBelow}, {field::g_pszDefendAt, l_oP.m_fDefendAt}, {field::g_pszUseUltimate, l_oP.m_bUltimate}, {field::g_pszUseSpells, l_oP.m_bSpells},
            {field::g_pszOpenGates, l_oP.m_bOpenGates},
            {field::g_pszStopOnDeath, l_oP.m_bStopOnDeath}, {field::g_pszMaxMinutes, l_oP.m_iMaxMinutes}, {field::g_pszStopAt, l_oP.m_strStopAt},
            {field::g_pszUntil, l_oP.m_strUntil}, {field::g_pszChestKeys, l_oP.m_bChestKeys},
            {field::g_pszSeed, l_oP.m_uSeed}, {field::g_pszStepMs, l_oP.m_iStepMs},
            {field::g_pszGrant, l_oP.m_jGrant.is_object() ? l_oP.m_jGrant : nlohmann::json::object()}};
}

float f_AutoSuccessAt(const sAutoProfile& l_oP, int l_iFloorN) {
    float l_fS = l_oP.m_fSuccess;
    for (const auto& l_oR : l_oP.m_vSuccessRamp) if (l_oR.first <= l_iFloorN) l_fS = l_oR.second;
    return l_fS;
}

const char* f_AutoScreenName(eAutoScreen l_eS) {
    switch (l_eS) {
        case eAutoScreen::None: return "walking";
        case eAutoScreen::Battle: return "battle";   // name-ok (log text)
        case eAutoScreen::Victory: return "victory";
        case eAutoScreen::Dialogue: return "dialogue";
        case eAutoScreen::Notice: return "notice";
        case eAutoScreen::StairsConfirm: return "stairs confirm";
        case eAutoScreen::Store: return "store";   // name-ok
        case eAutoScreen::Ending: return "ending";
        case eAutoScreen::MiniGame: return "mini game";
        case eAutoScreen::Menu: return "menu";
        case eAutoScreen::Title: return "title";   // name-ok (log text)
        case eAutoScreen::Other: return "other screen";
    }
    return "?";
}

}  // namespace toms
