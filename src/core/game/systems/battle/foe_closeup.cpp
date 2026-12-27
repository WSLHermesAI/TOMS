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
constexpr float g_fThere = 0.002f;         // this near the end of its way it is there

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
    l_oR.m_fClosest = std::clamp(l_jCloseup.value(field::g_pszClosest, l_oR.m_fClosest), 0.1f, 1.0f);
    l_oR.m_fReduced = std::clamp(l_jCloseup.value(field::g_pszReduced, l_oR.m_fReduced), 0.0f, 1.0f);
    l_oR.m_v2Wide = f_PairOf(l_jCloseup, field::g_pszAtWide, l_oR.m_v2Wide);
    l_oR.m_v2Tall = f_PairOf(l_jCloseup, field::g_pszAtTall, l_oR.m_v2Tall);
    return l_oR;
}

void cFoeCloseup::f_Reset() {
    m_iFoe = -1;
    m_bOn = false;
    m_oWay = m_oAtX = m_oAtY = sGlide{};
    m_vLooked.clear();
    m_v2AtWanted = glm::vec2(0.0f);
}

// A spring that never swings over (critically damped), exact at any frame rate: about 98 % of the way after ms
void cFoeCloseup::f_Glide(sGlide& l_oG, float l_fTo, float l_fDtMs, int l_iMs) {
    const float l_fRate = 6.0f / (float)std::max(1, l_iMs), l_fOff = l_oG.m_fAt - l_fTo, l_fPush = l_oG.m_fSpeed + l_fRate * l_fOff, l_fLeft = std::exp(-l_fRate * l_fDtMs);
    l_oG.m_fAt = l_fTo + (l_fOff + l_fPush * l_fDtMs) * l_fLeft;
    l_oG.m_fSpeed = (l_oG.m_fSpeed - l_fRate * l_fPush * l_fDtMs) * l_fLeft;
    if (std::fabs(l_oG.m_fAt - l_fTo) < g_fThere && std::fabs(l_oG.m_fSpeed) < g_fThere * l_fRate) l_oG = {l_fTo, 0.0f};
}

void cFoeCloseup::f_Want(int l_iFoe, const glm::vec2& l_v2At) {
    m_bOn = l_iFoe >= 0;
    if (!m_bOn) return;
    m_v2AtWanted = l_v2At;
    if (m_oWay.m_fAt <= 0.0f || m_iFoe < 0) {   // from the stage's own view: straight to it
        m_vLooked.assign(1, sLookedAt{l_iFoe, {1.0f, 0.0f}});
        m_oAtX = {l_v2At.x, 0.0f};
        m_oAtY = {l_v2At.y, 0.0f};
    } else if (std::none_of(m_vLooked.begin(), m_vLooked.end(), [&](const sLookedAt& l_oL) { return l_oL.m_iFoe == l_iFoe; })) {
        m_vLooked.push_back({l_iFoe, {}});
    }
    m_iFoe = l_iFoe;
}

void cFoeCloseup::f_Update(int l_iDtMs) {
    const float l_fDt = (float)std::max(0, l_iDtMs);
    f_Glide(m_oWay, m_bOn ? 1.0f : 0.0f, l_fDt, m_bOn ? m_oR.m_iInMs : m_oR.m_iBackMs);
    m_oWay.m_fAt = std::clamp(m_oWay.m_fAt, 0.0f, 1.0f);
    f_Glide(m_oAtX, m_v2AtWanted.x, l_fDt, m_oR.m_iTurnMs);
    f_Glide(m_oAtY, m_v2AtWanted.y, l_fDt, m_oR.m_iTurnMs);
    // the shares move alike, so together they stay 1; one that is left behind goes
    for (sLookedAt& l_oL : m_vLooked) f_Glide(l_oL.m_oShare, l_oL.m_iFoe == m_iFoe ? 1.0f : 0.0f, l_fDt, m_oR.m_iTurnMs);
    m_vLooked.erase(std::remove_if(m_vLooked.begin(), m_vLooked.end(), [&](const sLookedAt& l_oL) { return l_oL.m_iFoe != m_iFoe && l_oL.m_oShare.m_fAt == 0.0f && l_oL.m_oShare.m_fSpeed == 0.0f; }), m_vLooked.end());
}

float cFoeCloseup::f_Weight(bool l_bReduced) const { return m_iFoe < 0 ? 0.0f : m_oWay.m_fAt * (l_bReduced ? m_oR.m_fReduced : 1.0f); }

sShotView cFoeCloseup::f_OnOne(const sShotSubject& l_oFoe, const glm::vec3& l_v3StageEye, const glm::vec2& l_v2Tan) const {
    const glm::vec3 l_v3Up(0.0f, 1.0f, 0.0f), l_v3Middle = l_oFoe.m_v3Feet + l_v3Up * (l_oFoe.m_fHeight * 0.5f);
    const float l_fHalf = l_oFoe.m_fHeight * 0.5f;
    // far enough that it fills its share of the picture, never farther than the stage's own view is, nor much nearer
    const float l_fFit = std::max(l_fHalf / (m_oR.m_fFill * std::max(1e-3f, l_v2Tan.y)), l_fHalf * g_fWide / (std::min(m_oR.m_fFillWide, 1.0f - std::min(0.8f, std::fabs(m_oAtX.m_fAt))) * std::max(1e-3f, l_v2Tan.x)));
    glm::vec3 l_v3Way = l_v3StageEye - l_v3Middle;
    const float l_fFar = std::max(0.5f, glm::length(l_v3Way));
    const float l_fFlat = std::max(1e-3f, std::hypot(l_v3Way.x, l_v3Way.z));
    l_v3Way = glm::normalize(glm::vec3(l_v3Way.x / l_fFlat, std::min(l_v3Way.y / l_fFlat, m_oR.m_fPitch), l_v3Way.z / l_fFlat));
    const float l_fDistance = std::clamp(l_fFit, l_fFar * std::min(m_oR.m_fClosest, m_oR.m_fNear), l_fFar * m_oR.m_fNear);
    sShotView l_oV;
    l_oV.m_v3Look = l_v3Middle;
    l_oV.m_v3Eye = l_v3Middle + l_v3Way * l_fDistance;
    l_oV.m_v3Eye.y = std::max(l_oV.m_v3Eye.y, l_oFoe.m_v3Feet.y + g_fLowestEye);
    // where it stands on the picture: the camera moves sideways, and looks lower for it to stand higher (the eye keeps its height: moved
    // down it would lie on the ground, and a tall screen's lower half went black)
    const glm::vec3 l_v3Ahead = glm::normalize(l_oV.m_v3Look - l_oV.m_v3Eye);
    const glm::vec3 l_v3Right = glm::normalize(glm::cross(l_v3Ahead, l_v3Up));
    const glm::vec3 l_v3Aside = l_v3Right * (m_oAtX.m_fAt * l_v2Tan.x * l_fDistance);
    l_oV.m_v3Eye -= l_v3Aside;
    l_oV.m_v3Look -= l_v3Aside + glm::cross(l_v3Right, l_v3Ahead) * (m_oAtY.m_fAt * l_v2Tan.y * l_fDistance);
    return l_oV;
}

sShotView cFoeCloseup::f_View(const std::vector<sShotSubject>& l_vFoes, const glm::vec3& l_v3StageEye, const glm::vec2& l_v2Tan) const {
    sShotView l_oV;
    float l_fSum = 0.0f;
    for (const sLookedAt& l_oL : m_vLooked) {
        if (l_oL.m_iFoe < 0 || l_oL.m_iFoe >= (int)l_vFoes.size()) continue;
        const sShotView l_oOne = f_OnOne(l_vFoes[(size_t)l_oL.m_iFoe], l_v3StageEye, l_v2Tan);
        l_oV.m_v3Eye += l_oOne.m_v3Eye * l_oL.m_oShare.m_fAt;
        l_oV.m_v3Look += l_oOne.m_v3Look * l_oL.m_oShare.m_fAt;
        l_fSum += l_oL.m_oShare.m_fAt;
    }
    if (l_fSum > 1e-3f) { l_oV.m_v3Eye /= l_fSum; l_oV.m_v3Look /= l_fSum; }
    return l_oV;
}

}  // namespace toms
