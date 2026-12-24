// hero_approach.cpp -- see hero_approach.h.
#include "hero_approach.h"

#include "field_keys.h"

#include <json.hpp>

#include <algorithm>

namespace toms {

namespace {
constexpr float g_fBackCrouch = 0.2f;   // the share of the way back he spends crouching for it
}

sApproachRules f_ApproachRulesFromJson(const nlohmann::json& l_jJump) {
    sApproachRules l_oR;
    if (!l_jJump.is_object()) return l_oR;
    l_oR.m_iCrouchMs = std::max(0, l_jJump.value(field::g_pszCrouchMs, l_oR.m_iCrouchMs));
    l_oR.m_iJumpMs = std::max(1, l_jJump.value(field::g_pszJumpMs, l_oR.m_iJumpMs));
    l_oR.m_iLandMs = std::max(0, l_jJump.value(field::g_pszLandMs, l_oR.m_iLandMs));
    l_oR.m_iStayMs = std::max(0, l_jJump.value(field::g_pszStayMs, l_oR.m_iStayMs));
    l_oR.m_iBackMs = std::max(1, l_jJump.value(field::g_pszBackMs, l_oR.m_iBackMs));
    l_oR.m_fArc = std::max(0.0f, l_jJump.value(field::g_pszArc, l_oR.m_fArc));
    l_oR.m_fGap = std::max(0.0f, l_jJump.value(field::g_pszGap, l_oR.m_fGap));
    l_oR.m_fGapPerHeight = std::max(0.0f, l_jJump.value(field::g_pszGapPerHeight, l_oR.m_fGapPerHeight));
    l_oR.m_fFront = std::clamp(l_jJump.value(field::g_pszFront, l_oR.m_fFront), 0.0f, 1.0f);
    l_oR.m_fStepM = std::max(0.0f, l_jJump.value(field::g_pszStepM, l_oR.m_fStepM));
    return l_oR;
}

void cHeroApproach::f_Reset() {
    m_ePhase = eApproachPhase::Home;
    m_iFrom = m_iTo = g_iHome;
    m_iMs = 0;
    m_iLeaveMs = -1;
}

void cHeroApproach::f_Start(int l_iFoe) {
    if (l_iFoe < 0 || f_Moving() || (f_There() && m_iTo == l_iFoe)) return;
    m_iFrom = m_iTo;
    m_iTo = l_iFoe;
    m_iMs = 0;
    m_iLeaveMs = -1;
    m_ePhase = eApproachPhase::Crouch;
}

void cHeroApproach::f_Leave() {
    if (f_There() && m_iLeaveMs < 0) m_iLeaveMs = m_oRules.m_iStayMs;
}

int cHeroApproach::f_PhaseMs() const {
    switch (m_ePhase) {
        case eApproachPhase::Crouch: return m_oRules.m_iCrouchMs;
        case eApproachPhase::Jump: return m_oRules.m_iJumpMs;
        case eApproachPhase::Land: return m_oRules.m_iLandMs;
        case eApproachPhase::Back: return m_oRules.m_iBackMs;
        default: return 0;
    }
}

void cHeroApproach::f_Next() {
    switch (m_ePhase) {
        case eApproachPhase::Crouch: m_ePhase = eApproachPhase::Jump; break;
        case eApproachPhase::Jump: m_ePhase = eApproachPhase::Land; break;
        case eApproachPhase::Land: m_ePhase = eApproachPhase::There; break;
        default: f_Reset(); break;
    }
}

void cHeroApproach::f_Update(int l_iDtMs) {
    if (!f_On() || l_iDtMs <= 0) return;
    if (f_There()) {
        if (m_iLeaveMs < 0 || (m_iLeaveMs -= l_iDtMs) > 0) return;
        m_iLeaveMs = -1;
        m_iFrom = m_iTo;
        m_iTo = g_iHome;
        m_iMs = 0;
        m_ePhase = eApproachPhase::Back;
        return;
    }
    m_iMs += l_iDtMs;
    while (f_Moving() && m_iMs >= f_PhaseMs()) {
        m_iMs -= f_PhaseMs();
        f_Next();
    }
}

float cHeroApproach::f_Way() const {
    const float l_fT = (float)m_iMs / (float)std::max(1, f_PhaseMs());
    switch (m_ePhase) {
        case eApproachPhase::Crouch: return 0.0f;
        case eApproachPhase::Jump: return std::min(1.0f, l_fT);
        case eApproachPhase::Back: return std::clamp((l_fT - g_fBackCrouch) / (1.0f - g_fBackCrouch), 0.0f, 1.0f);
        default: return 1.0f;
    }
}

float cHeroApproach::f_Up() const {
    if (m_ePhase != eApproachPhase::Jump && m_ePhase != eApproachPhase::Back) return 0.0f;
    const float l_fW = f_Way();
    return 4.0f * l_fW * (1.0f - l_fW);
}

float cHeroApproach::f_CameraWay() const {
    if (m_ePhase == eApproachPhase::Home || m_ePhase == eApproachPhase::Crouch) return 0.0f;
    if (m_ePhase != eApproachPhase::Jump && m_ePhase != eApproachPhase::Land) return 1.0f;
    const int l_iMs = m_iMs + (m_ePhase == eApproachPhase::Land ? m_oRules.m_iJumpMs : 0);
    const float l_fT = std::min(1.0f, (float)l_iMs / (float)std::max(1, m_oRules.m_iJumpMs + m_oRules.m_iLandMs));
    return l_fT * l_fT * (3.0f - 2.0f * l_fT);
}

glm::vec3 cHeroApproach::f_Spot(const glm::vec3& l_v3Home, const glm::vec3& l_v3Foe, float l_fFoeHeight, const glm::vec3& l_v3Front) const {
    glm::vec3 l_v3Way(l_v3Home.x - l_v3Foe.x, 0.0f, l_v3Home.z - l_v3Foe.z);
    l_v3Way = glm::length(l_v3Way) > 1e-3f ? glm::normalize(l_v3Way) : l_v3Front;
    glm::vec3 l_v3Out = glm::mix(l_v3Way, l_v3Front, m_oRules.m_fFront);
    l_v3Out = glm::length(l_v3Out) > 1e-3f ? glm::normalize(l_v3Out) : l_v3Way;
    return l_v3Foe + l_v3Out * (m_oRules.m_fGap + m_oRules.m_fGapPerHeight * l_fFoeHeight);
}

}  // namespace toms
