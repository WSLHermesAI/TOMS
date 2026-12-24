// battle_shots.cpp -- see battle_shots.h.
#include "battle_shots.h"

#include "field_keys.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>

namespace toms {

namespace {
constexpr float g_fHalfWide = 0.4f;     // a monster's half width, times its height
constexpr float g_fTurnMs = 300.0f;     // turning to another monster
constexpr float g_fPullPerMs = 0.004f;  // how fast the camera follows the pull
constexpr float g_fStep = 0.1f;         // metres back at a time until all fit

float f_Smooth(float l_fT) { return l_fT * l_fT * (3.0f - 2.0f * l_fT); }

// The way from one to the other on the ground, turned round: 0 from straight behind the first, 90 from his side
glm::vec3 f_Round(const glm::vec3& l_v3Hero, const glm::vec3& l_v3Look, float l_fDeg) {
    glm::vec3 l_v3Back(l_v3Hero.x - l_v3Look.x, 0.0f, l_v3Hero.z - l_v3Look.z);
    l_v3Back = glm::length(l_v3Back) > 1e-3f ? glm::normalize(l_v3Back) : glm::vec3(0.0f, 0.0f, 1.0f);
    const float l_fA = glm::radians(l_fDeg);
    return {l_v3Back.x * std::cos(l_fA) + l_v3Back.z * std::sin(l_fA), 0.0f, -l_v3Back.x * std::sin(l_fA) + l_v3Back.z * std::cos(l_fA)};
}

// Every target inside the picture seen from here, the margin kept free
bool f_AllSeen(const sShotView& l_oV, const std::vector<sShotSubject>& l_vTargets, const glm::vec2& l_v2Tan) {
    const glm::vec3 l_v3Ahead = glm::normalize(l_oV.m_v3Look - l_oV.m_v3Eye);
    const glm::vec3 l_v3Right = glm::normalize(glm::cross(l_v3Ahead, glm::vec3(0.0f, 1.0f, 0.0f)));
    const glm::vec3 l_v3Up = glm::cross(l_v3Right, l_v3Ahead);
    for (const sShotSubject& l_oT : l_vTargets)
        for (int l_iK = 0; l_iK < 4; l_iK++) {
            const glm::vec3 l_v3P = l_oT.m_v3Feet + l_v3Right * (l_oT.m_fHeight * (l_iK % 2 ? g_fHalfWide : -g_fHalfWide)) + glm::vec3(0.0f, l_iK / 2 ? l_oT.m_fHeight : 0.0f, 0.0f) - l_oV.m_v3Eye;
            const float l_fDeep = glm::dot(l_v3P, l_v3Ahead);
            if (l_fDeep < 0.1f || std::fabs(glm::dot(l_v3P, l_v3Right)) > l_v2Tan.x * l_fDeep || std::fabs(glm::dot(l_v3P, l_v3Up)) > l_v2Tan.y * l_fDeep) return false;
        }
    return true;
}
}  // namespace

sShotRules f_ShotRulesFromJson(const nlohmann::json& l_jShoot) {
    sShotRules l_oR;
    if (!l_jShoot.is_object()) return l_oR;
    l_oR.m_iInMs = std::max(0, l_jShoot.value(field::g_pszInMs, l_oR.m_iInMs));
    l_oR.m_iHoldMs = std::max(0, l_jShoot.value(field::g_pszHoldMs, l_oR.m_iHoldMs));
    l_oR.m_iBackMs = std::max(0, l_jShoot.value(field::g_pszBackMs, l_oR.m_iBackMs));
    l_oR.m_fDistance = std::max(0.5f, l_jShoot.value(field::g_pszDistance, l_oR.m_fDistance));
    l_oR.m_fHeight = l_jShoot.value(field::g_pszHeight, l_oR.m_fHeight);
    l_oR.m_fDeg = l_jShoot.value(field::g_pszDeg, l_oR.m_fDeg);
    l_oR.m_fPushIn = std::max(0.0f, l_jShoot.value(field::g_pszPushIn, l_oR.m_fPushIn));
    l_oR.m_fMargin = std::clamp(l_jShoot.value(field::g_pszMargin, l_oR.m_fMargin), 0.0f, 0.8f);
    l_oR.m_fMaxBack = std::max(0.0f, l_jShoot.value(field::g_pszMaxBack, l_oR.m_fMaxBack));
    l_oR.m_fReduced = std::clamp(l_jShoot.value(field::g_pszReduced, l_oR.m_fReduced), 0.0f, 1.0f);
    l_oR.m_fLookUp = l_jShoot.value(field::g_pszLookUp, l_oR.m_fLookUp);
    return l_oR;
}

void cBattleShots::f_Reset() {
    m_eKind = eShotKind::Behind;
    m_vTargets.clear();
    m_vBefore.clear();
    m_bOn = m_bStill = false;
    m_iHoldMs = -1;
    m_fWay = m_fPull = 0.0f;
    m_fTurn = 1.0f;
}

void cBattleShots::f_Start(const std::vector<int>& l_vTargets, eShotKind l_eKind) {
    if (l_eKind != m_eKind) m_fWay = 0.0f;   // (another kind of shot: from the stage's own view)
    m_eKind = l_eKind;
    if (m_fWay > 0.0f) f_Turn(l_vTargets);   // (still on its way back from the last one)
    else {
        m_vTargets = m_vBefore = l_vTargets;
        m_fTurn = 1.0f;
        m_fPull = 0.0f;
    }
    m_bOn = true;
    m_bStill = false;
    m_iHoldMs = -1;
}

void cBattleShots::f_Turn(const std::vector<int>& l_vTargets) {
    if (l_vTargets == m_vTargets) return;
    m_vBefore = m_vTargets;
    m_vTargets = l_vTargets;
    m_fTurn = 0.0f;
}

void cBattleShots::f_Release(bool l_bNow) {
    if (l_bNow) m_bOn = false;
    else if (m_bOn && m_iHoldMs < 0) m_iHoldMs = f_Rules().m_iHoldMs;
}

void cBattleShots::f_Update(int l_iDtMs, float l_fPull) {
    if (m_bOn && m_iHoldMs >= 0 && (m_iHoldMs -= std::max(0, l_iDtMs)) < 0) m_bOn = false;
    const float l_fDt = (float)std::max(0, l_iDtMs);
    m_bStill = m_bOn && m_fWay >= 1.0f && m_fTurn >= 1.0f;   // (as the last frame was drawn)
    const float l_fMs = (float)std::max(1, m_bOn ? f_Rules().m_iInMs : f_Rules().m_iBackMs);
    m_fWay = std::clamp(m_fWay + (m_bOn ? l_fDt : -l_fDt) / l_fMs, 0.0f, 1.0f);
    m_fTurn = std::min(1.0f, m_fTurn + l_fDt / g_fTurnMs);
    m_fPull += (std::clamp(l_fPull, 0.0f, 1.0f) - m_fPull) * std::min(1.0f, l_fDt * g_fPullPerMs);
}

float cBattleShots::f_Weight(bool l_bReduced) const { return f_Smooth(m_fWay) * (l_bReduced ? f_Rules().m_fReduced : 1.0f); }

sShotView cBattleShots::f_Behind(const sShotSubject& l_oHero, const std::vector<sShotSubject>& l_vTargets, const glm::vec2& l_v2Tan) const {
    glm::vec3 l_v3Low(1e9f), l_v3High(-1e9f);   // the middle of all of them: their feet and their heads
    for (const sShotSubject& l_oT : l_vTargets) {
        l_v3Low = glm::min(l_v3Low, l_oT.m_v3Feet);
        l_v3High = glm::max(l_v3High, l_oT.m_v3Feet + glm::vec3(0.0f, l_oT.m_fHeight, 0.0f));
    }
    sShotView l_oV;
    l_oV.m_v3Look = (l_v3Low + l_v3High) * 0.5f;
    const glm::vec3 l_v3Back = f_Round(l_oHero.m_v3Feet, l_oV.m_v3Look, m_oBehind.m_fDeg);   // from them through the hero
    l_oV.m_v3Eye = l_oHero.m_v3Feet + l_v3Back * m_oBehind.m_fDistance + glm::vec3(0.0f, l_oHero.m_fHeight * m_oBehind.m_fHeight, 0.0f);
    const glm::vec2 l_v2Free = l_v2Tan * (1.0f - m_oBehind.m_fMargin);
    const glm::vec3 l_v3Away = glm::normalize(glm::vec3(l_oV.m_v3Eye.x - l_oV.m_v3Look.x, 0.0f, l_oV.m_v3Eye.z - l_oV.m_v3Look.z) + glm::vec3(0.0f, 0.0f, 1e-6f));
    for (float l_fBack = 0.0f; l_fBack < m_oBehind.m_fMaxBack && !f_AllSeen(l_oV, l_vTargets, l_v2Free); l_fBack += g_fStep) l_oV.m_v3Eye += l_v3Away * g_fStep;
    l_oV.m_v3Eye += glm::normalize(l_oV.m_v3Look - l_oV.m_v3Eye) * (m_oBehind.m_fPushIn * m_fPull);
    return l_oV;
}

sShotView cBattleShots::f_View(const sShotSubject& l_oHero, const std::vector<sShotSubject>& l_vTargets, const std::vector<sShotSubject>& l_vBefore, const glm::vec2& l_v2Tan) const {
    sShotView l_oV = f_Behind(l_oHero, l_vTargets, l_v2Tan);
    if (m_fTurn >= 1.0f || l_vBefore.empty()) return l_oV;
    const sShotView l_oB = f_Behind(l_oHero, l_vBefore, l_v2Tan);
    const float l_fT = f_Smooth(m_fTurn);
    l_oV.m_v3Eye = glm::mix(l_oB.m_v3Eye, l_oV.m_v3Eye, l_fT);
    l_oV.m_v3Look = glm::mix(l_oB.m_v3Look, l_oV.m_v3Look, l_fT);
    return l_oV;
}

sShotView cBattleShots::f_ViewBeside(const sShotSubject& l_oHome, const sShotSubject& l_oThere, const sShotSubject& l_oFoe, float l_fWay, const glm::vec2& l_v2Tan) const {
    const glm::vec3 l_v3Side = f_Round(l_oThere.m_v3Feet, l_oFoe.m_v3Feet, m_oBeside.m_fDeg), l_v3Up(0.0f, 1.0f, 0.0f);
    const glm::vec3 l_v3Eye = l_v3Side * m_oBeside.m_fDistance + l_v3Up * (l_oThere.m_fHeight * m_oBeside.m_fHeight);
    sShotView l_oV;
    l_oV.m_v3Look = (l_oThere.m_v3Feet + l_oFoe.m_v3Feet) * 0.5f;
    l_oV.m_v3Eye = l_oV.m_v3Look + l_v3Eye;
    l_oV.m_v3Look += l_v3Up * (std::max(l_oThere.m_fHeight, l_oFoe.m_fHeight) * 0.5f + m_oBeside.m_fLookUp);
    const std::vector<sShotSubject> l_vBoth = {l_oThere, l_oFoe};
    const glm::vec2 l_v2Free = l_v2Tan * (1.0f - m_oBeside.m_fMargin);
    for (float l_fBack = 0.0f; l_fBack < m_oBeside.m_fMaxBack && !f_AllSeen(l_oV, l_vBoth, l_v2Free); l_fBack += g_fStep) l_oV.m_v3Eye += l_v3Side * g_fStep;
    // on his spot: from the same side, only him
    const glm::vec3 l_v3HomeLook = l_oHome.m_v3Feet + l_v3Up * (l_oHome.m_fHeight * 0.55f), l_v3HomeEye = l_oHome.m_v3Feet + l_v3Eye;
    const float l_fT = std::clamp(l_fWay, 0.0f, 1.0f);
    l_oV.m_v3Eye = glm::mix(l_v3HomeEye, l_oV.m_v3Eye, l_fT);
    l_oV.m_v3Look = glm::mix(l_v3HomeLook, l_oV.m_v3Look, l_fT);
    return l_oV;
}

}  // namespace toms
