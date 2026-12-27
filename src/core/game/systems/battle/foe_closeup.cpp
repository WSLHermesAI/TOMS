// foe_closeup.cpp -- see foe_closeup.h.
#include "foe_closeup.h"

#include "field_keys.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>

namespace toms {

namespace {
constexpr float g_fWide = 0.8f;          // a monster's width, times its height
constexpr float g_fLowestEye = 0.35f;    // metres over the ground

float f_Smooth(float l_fT) { return l_fT * l_fT * (3.0f - 2.0f * l_fT); }

glm::vec2 f_PairOf(const nlohmann::json& l_jCloseup, const char* l_pszField, const glm::vec2& l_v2Else) {
    const auto l_itPair = l_jCloseup.find(l_pszField);
    return l_itPair != l_jCloseup.end() && l_itPair->is_array() && l_itPair->size() == 2 ? glm::vec2((*l_itPair)[0].get<float>(), (*l_itPair)[1].get<float>()) : l_v2Else;
}
}  // namespace

sCloseupRules f_CloseupRulesFromJson(const nlohmann::json& l_jCloseup) {
    sCloseupRules l_oR;
    if (!l_jCloseup.is_object()) return l_oR;
    l_oR.m_iInMs = std::max(1, l_jCloseup.value(field::g_pszInMs, l_oR.m_iInMs));
    l_oR.m_iBackMs = std::max(1, l_jCloseup.value(field::g_pszBackMs, l_oR.m_iBackMs));
    l_oR.m_iTurnMs = std::max(1, l_jCloseup.value(field::g_pszTurnMs, l_oR.m_iTurnMs));
    l_oR.m_fFill = std::clamp(l_jCloseup.value(field::g_pszFill, l_oR.m_fFill), 0.1f, 1.0f);
    l_oR.m_fFillWide = std::clamp(l_jCloseup.value(field::g_pszFillWide, l_oR.m_fFillWide), 0.1f, 1.0f);
    l_oR.m_fPitch = l_jCloseup.value(field::g_pszPitch, l_oR.m_fPitch);
    l_oR.m_fNear = std::clamp(l_jCloseup.value(field::g_pszNear, l_oR.m_fNear), 0.1f, 1.0f);
    l_oR.m_fReduced = std::clamp(l_jCloseup.value(field::g_pszReduced, l_oR.m_fReduced), 0.0f, 1.0f);
    l_oR.m_v2Wide = f_PairOf(l_jCloseup, field::g_pszAtWide, l_oR.m_v2Wide);
    l_oR.m_v2Tall = f_PairOf(l_jCloseup, field::g_pszAtTall, l_oR.m_v2Tall);
    return l_oR;
}

void cFoeCloseup::f_Reset() {
    m_iFoe = m_iBefore = -1;
    m_bOn = false;
    m_fWay = 0.0f;
    m_fTurn = 1.0f;
    m_v2At = m_v2AtWanted = glm::vec2(0.0f);
}

void cFoeCloseup::f_Want(int l_iFoe, const glm::vec2& l_v2At) {
    m_bOn = l_iFoe >= 0;
    if (!m_bOn) return;
    m_v2AtWanted = l_v2At;
    if (m_fWay <= 0.0f || m_iFoe < 0) {   // from the stage's own view: straight to it
        m_iFoe = m_iBefore = l_iFoe;
        m_fTurn = 1.0f;
        m_v2At = l_v2At;
    } else if (l_iFoe != m_iFoe) {
        m_iBefore = m_iFoe;
        m_iFoe = l_iFoe;
        m_fTurn = 0.0f;
    }
}

void cFoeCloseup::f_Update(int l_iDtMs) {
    const float l_fDt = (float)std::max(0, l_iDtMs);
    m_fWay = std::clamp(m_fWay + (m_bOn ? l_fDt / (float)m_oR.m_iInMs : -l_fDt / (float)m_oR.m_iBackMs), 0.0f, 1.0f);
    m_fTurn = std::min(1.0f, m_fTurn + l_fDt / (float)m_oR.m_iTurnMs);
    m_v2At += (m_v2AtWanted - m_v2At) * std::min(1.0f, l_fDt / (float)m_oR.m_iTurnMs * 3.0f);
}

float cFoeCloseup::f_Weight(bool l_bReduced) const { return m_iFoe < 0 ? 0.0f : f_Smooth(m_fWay) * (l_bReduced ? m_oR.m_fReduced : 1.0f); }

sShotView cFoeCloseup::f_OnOne(const sShotSubject& l_oFoe, const glm::vec3& l_v3StageEye, const glm::vec2& l_v2Tan) const {
    const glm::vec3 l_v3Up(0.0f, 1.0f, 0.0f), l_v3Middle = l_oFoe.m_v3Feet + l_v3Up * (l_oFoe.m_fHeight * 0.5f);
    const float l_fHalf = l_oFoe.m_fHeight * 0.5f;
    // far enough that it fills its share of the picture, never farther than the stage's own view is
    const float l_fFit = std::max(l_fHalf / (m_oR.m_fFill * std::max(1e-3f, l_v2Tan.y)), l_fHalf * g_fWide / (std::min(m_oR.m_fFillWide, 1.0f - std::min(0.8f, std::fabs(m_v2At.x))) * std::max(1e-3f, l_v2Tan.x)));
    glm::vec3 l_v3Way = l_v3StageEye - l_v3Middle;
    const float l_fFar = std::max(0.5f, glm::length(l_v3Way));
    const float l_fFlat = std::max(1e-3f, std::hypot(l_v3Way.x, l_v3Way.z));
    l_v3Way = glm::normalize(glm::vec3(l_v3Way.x / l_fFlat, std::min(l_v3Way.y / l_fFlat, m_oR.m_fPitch), l_v3Way.z / l_fFlat));
    const float l_fDistance = std::min(l_fFit, l_fFar * m_oR.m_fNear);
    sShotView l_oV;
    l_oV.m_v3Look = l_v3Middle;
    l_oV.m_v3Eye = l_v3Middle + l_v3Way * l_fDistance;
    l_oV.m_v3Eye.y = std::max(l_oV.m_v3Eye.y, l_oFoe.m_v3Feet.y + g_fLowestEye);
    // where it stands on the picture: the camera moves the other way, looking the same way
    const glm::vec3 l_v3Ahead = glm::normalize(l_oV.m_v3Look - l_oV.m_v3Eye);
    const glm::vec3 l_v3Right = glm::normalize(glm::cross(l_v3Ahead, l_v3Up));
    const glm::vec3 l_v3Move = -l_v3Right * (m_v2At.x * l_v2Tan.x * l_fDistance) - glm::cross(l_v3Right, l_v3Ahead) * (m_v2At.y * l_v2Tan.y * l_fDistance);
    l_oV.m_v3Eye += l_v3Move;
    l_oV.m_v3Look += l_v3Move;
    return l_oV;
}

sShotView cFoeCloseup::f_View(const sShotSubject& l_oFoe, const sShotSubject& l_oBefore, const glm::vec3& l_v3StageEye, const glm::vec2& l_v2Tan) const {
    sShotView l_oV = f_OnOne(l_oFoe, l_v3StageEye, l_v2Tan);
    if (m_fTurn >= 1.0f) return l_oV;
    const sShotView l_oB = f_OnOne(l_oBefore, l_v3StageEye, l_v2Tan);
    const float l_fT = f_Smooth(m_fTurn);
    l_oV.m_v3Eye = glm::mix(l_oB.m_v3Eye, l_oV.m_v3Eye, l_fT);
    l_oV.m_v3Look = glm::mix(l_oB.m_v3Look, l_oV.m_v3Look, l_fT);
    return l_oV;
}

}  // namespace toms
