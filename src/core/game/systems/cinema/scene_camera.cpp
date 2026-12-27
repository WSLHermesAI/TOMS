// scene_camera.cpp -- see scene_camera.h.
#include "scene_camera.h"

#include "cinema_names.h"
#include "field_keys.h"

#include <algorithm>
#include <cmath>

namespace toms {
namespace {

constexpr float g_fAbove = 0.84f, g_fBelow = 0.62f, g_fBeside = 0.86f;   // how far to the picture's edges people may reach (below: the words)
constexpr float g_fNarrow = 1.3f, g_fWidest = 1.8f;                      // a picture narrower than this (wide / high) is taken with a wider angle, at most so much
constexpr float g_fLowest = 0.15f;                                       // the eye stays over the ground

glm::vec3 f_Turned(const glm::vec3& l_v3D, float l_fDeg) {
    const float l_fA = glm::radians(l_fDeg);
    return {l_v3D.x * std::cos(l_fA) + l_v3D.z * std::sin(l_fA), l_v3D.y, -l_v3D.x * std::sin(l_fA) + l_v3D.z * std::cos(l_fA)};
}

glm::vec3 f_Flat(const glm::vec3& l_v3D, const glm::vec3& l_v3Else) {
    const glm::vec3 l_v3F(l_v3D.x, 0.0f, l_v3D.z);
    return glm::length(l_v3F) > 1e-3f ? glm::normalize(l_v3F) : l_v3Else;
}

glm::vec3 f_Ahead(const sSceneBody& l_oB) { return {std::sin(l_oB.m_fYaw), 0.0f, std::cos(l_oB.m_fYaw)}; }

glm::vec3 f_Three(const nlohmann::json& l_jA, const glm::vec3& l_v3Else) {
    return l_jA.is_array() && l_jA.size() >= 3 ? glm::vec3(l_jA[0].get<float>(), l_jA[1].get<float>(), l_jA[2].get<float>()) : l_v3Else;
}

float f_Smooth(float l_fT) { l_fT = std::clamp(l_fT, 0.0f, 1.0f); return l_fT * l_fT * (3.0f - 2.0f * l_fT); }

glm::vec3 f_Along(const std::vector<glm::vec3>& l_vP, float l_fT) {   // a smooth line through the points
    const float l_fAt = std::clamp(l_fT, 0.0f, 1.0f) * (float)(l_vP.size() - 1);
    const int l_iN = (int)l_vP.size(), l_iI = std::min((int)l_fAt, l_iN - 2);
    const float l_fU = l_fAt - (float)l_iI;
    auto l_fnP = [&](int l_iK) { return l_vP[(size_t)std::clamp(l_iK, 0, l_iN - 1)]; };
    const glm::vec3 l_v3A = l_fnP(l_iI - 1), l_v3B = l_fnP(l_iI), l_v3C = l_fnP(l_iI + 1), l_v3D = l_fnP(l_iI + 2);
    return 0.5f * (2.0f * l_v3B + (l_v3C - l_v3A) * l_fU + (2.0f * l_v3A - 5.0f * l_v3B + 4.0f * l_v3C - l_v3D) * l_fU * l_fU + (3.0f * l_v3B - l_v3A - 3.0f * l_v3C + l_v3D) * l_fU * l_fU * l_fU);
}

}  // namespace

void cSceneCamera::f_Reset() {
    m_jShot = nlohmann::json();
    m_bAny = m_bFixed = false;
    m_fShakeMs = 0.0f;
}

void cSceneCamera::f_Cue(const nlohmann::json& l_jCue, bool l_bCut) {
    if (l_jCue.contains(field::g_pszShake)) {
        m_fShake = l_jCue.value(field::g_pszShake, 0.05f);
        m_fShakeMs = m_fShakeLong = std::max(1.0f, l_jCue.value(field::g_pszMs, 400.0f));
        if (!l_jCue.contains(field::g_pszShot)) return;
    }
    m_jShot = l_jCue;
    m_fMs = 0.0f;
    m_bFixed = false;
    m_oFrom = m_oNow;
    m_fGlideMs = l_bCut || !m_bAny || l_jCue.value(field::g_pszCut, false) ? 0.0f : std::max(1.0f, l_jCue.value(field::g_pszMs, 1200.0f));
    f_Update(0.0f);
}

std::vector<sSceneBody> cSceneCamera::f_Who() const {
    std::vector<sSceneBody> l_vOut;
    std::vector<std::string> l_vNames;
    for (const auto& l_jN : m_jShot.value(field::g_pszOf, nlohmann::json::array())) if (l_jN.is_string()) l_vNames.push_back(l_jN.get<std::string>());
    if (l_vNames.empty() && m_fnAll) l_vNames = m_fnAll();
    for (const std::string& l_strN : l_vNames) {
        sSceneBody l_oB;
        if (m_fnWhere && m_fnWhere(l_strN, l_oB)) l_vOut.push_back(l_oB);
    }
    return l_vOut;
}

// The eye along this way from the people's middle, as near as they all fit. from: the part of a body that has to show (0 the feet, 0.5 the chest)
sSceneView cSceneCamera::f_Fit(const std::vector<sSceneBody>& l_vWho, const glm::vec3& l_v3Dir, float l_fFrom, float l_fFov) const {
    sSceneView l_oV;
    l_oV.m_fFovY = l_fFov;
    glm::vec3 l_v3Min(1e9f), l_v3Max(-1e9f);
    for (const sSceneBody& l_oB : l_vWho) {
        l_v3Min = glm::min(l_v3Min, l_oB.m_v3Feet + glm::vec3(0.0f, l_oB.m_fHeight * l_fFrom, 0.0f));
        l_v3Max = glm::max(l_v3Max, l_oB.m_v3Feet + glm::vec3(0.0f, l_oB.m_fHeight * 1.05f, 0.0f));
    }
    l_oV.m_v3Look = (l_v3Min + l_v3Max) * 0.5f;
    const glm::vec3 l_v3Fwd = -glm::normalize(l_v3Dir), l_v3Right = glm::normalize(glm::cross(l_v3Fwd, glm::vec3(0.0f, 1.0f, 0.0f))), l_v3Up = glm::cross(l_v3Right, l_v3Fwd);
    const float l_fTanY = std::tan(glm::radians(l_fFov) * 0.5f), l_fTanX = l_fTanY * m_fAspect;
    float l_fFar = 0.6f;
    for (const sSceneBody& l_oB : l_vWho)
        for (float l_fY : {l_fFrom, 1.05f})
            for (float l_fX : {-0.3f, 0.3f}) {
                const glm::vec3 l_v3Q = l_oB.m_v3Feet + glm::vec3(0.0f, l_oB.m_fHeight * l_fY, 0.0f) + l_v3Right * (l_fX * l_oB.m_fHeight) - l_oV.m_v3Look;
                const float l_fDeep = glm::dot(l_v3Q, l_v3Fwd), l_fUp = glm::dot(l_v3Q, l_v3Up);
                l_fFar = std::max(l_fFar, std::fabs(glm::dot(l_v3Q, l_v3Right)) / (l_fTanX * g_fBeside) - l_fDeep);
                l_fFar = std::max(l_fFar, std::fabs(l_fUp) / (l_fTanY * (l_fUp > 0.0f ? g_fAbove : g_fBelow)) - l_fDeep);
            }
    l_oV.m_v3Eye = l_oV.m_v3Look - l_v3Fwd * (l_fFar * std::clamp(m_jShot.value(field::g_pszDist, 1.0f), 0.2f, 5.0f) * (1.0f - 0.04f * std::min(1.0f, m_fMs / 6000.0f)));   // (a slow step nearer: it never stands still)
    return l_oV;
}

sSceneView cSceneCamera::f_Make() const {
    const std::string l_strShot = m_jShot.value(field::g_pszShot, std::string(cinema_shot::g_pszWide));
    const std::vector<sSceneBody> l_vWho = f_Who();
    const float l_fSide = m_jShot.value(field::g_pszSide, 1.0f) < 0.0f ? -1.0f : 1.0f;
    float l_fFov = std::clamp(m_jShot.value(field::g_pszFov, 35.0f), 8.0f, 90.0f);
    if (m_fAspect < g_fNarrow && l_strShot != cinema_shot::g_pszFree && l_strShot != cinema_shot::g_pszPath)   // an upright screen: wider, or it goes far back, behind the place's posts
        l_fFov = std::min(90.0f, glm::degrees(2.0f * std::atan(std::tan(glm::radians(l_fFov) * 0.5f) * std::min(g_fWidest, g_fNarrow / m_fAspect))));
    sSceneView l_oV = m_oNow;
    l_oV.m_fFovY = l_fFov;
    const glm::vec3 l_v3Middle = l_vWho.empty() ? glm::vec3(0.0f, 1.0f, 0.0f) : l_vWho[0].m_v3Feet + glm::vec3(0.0f, l_vWho[0].m_fHeight * 0.6f, 0.0f);
    if (l_strShot == cinema_shot::g_pszFree) {
        l_oV.m_v3Eye = f_Three(m_jShot.value(field::g_pszEye, nlohmann::json()), l_oV.m_v3Eye);
        l_oV.m_v3Look = f_Three(m_jShot.value(field::g_pszLook, nlohmann::json()), l_v3Middle);
        return l_oV;
    }
    if (l_strShot == cinema_shot::g_pszPath) {
        std::vector<glm::vec3> l_vP;
        for (const auto& l_jP : m_jShot.value(field::g_pszPoints, nlohmann::json::array())) l_vP.push_back(f_Three(l_jP, glm::vec3(0.0f)));
        if (l_vP.size() == 1) l_oV.m_v3Eye = l_vP[0];
        if (l_vP.size() >= 2) l_oV.m_v3Eye = f_Along(l_vP, f_Smooth(m_fMs / std::max(1.0f, m_jShot.value(field::g_pszMs, 3000.0f))));
        l_oV.m_v3Look = f_Three(m_jShot.value(field::g_pszLook, nlohmann::json()), l_v3Middle);
        return l_oV;
    }
    if (l_vWho.empty()) return l_oV;
    const sSceneBody& l_oA = l_vWho[0];
    const float l_fHeight = m_jShot.value(field::g_pszHeight, -1.0f);   // the eye over the ground
    if (l_strShot == cinema_shot::g_pszShoulder && l_vWho.size() >= 2) {   // of: [seen, over whose shoulder]
        const sSceneBody& l_oB = l_vWho[1];
        const glm::vec3 l_v3Back = f_Flat(l_oB.m_v3Feet - l_oA.m_v3Feet, glm::vec3(0.0f, 0.0f, 1.0f)), l_v3Right(l_v3Back.z, 0.0f, -l_v3Back.x);
        const float l_fNarrow = std::max(1.0f, 1.2f / m_fAspect), l_fDist = m_jShot.value(field::g_pszDist, 1.0f) * l_fNarrow;
        l_oV.m_v3Eye = l_oB.m_v3Feet + (l_v3Back * (1.05f * l_fDist) + l_v3Right * (0.42f * l_fSide)) * l_oB.m_fHeight + glm::vec3(0.0f, l_fHeight >= 0.0f ? l_fHeight : l_oB.m_fHeight * 1.12f, 0.0f);
        l_oV.m_v3Look = glm::mix(l_oA.m_v3Feet + glm::vec3(0.0f, l_oA.m_fHeight * 0.62f, 0.0f), l_oB.m_v3Feet + glm::vec3(0.0f, l_oB.m_fHeight * 0.75f, 0.0f), 0.18f);
        return l_oV;
    }
    const float l_fTurn = m_jShot.value(field::g_pszTurn, 0.0f);
    float l_fFrom = 0.0f, l_fRise = 0.12f;   // the part shown; the way up of the look
    glm::vec3 l_v3Way = m_v3Way;
    if (l_strShot == cinema_shot::g_pszOrbit) l_v3Way = f_Turned(l_v3Way, m_jShot.value(field::g_pszDeg, 60.0f) * std::min(1.0f, m_fMs / std::max(1.0f, m_jShot.value(field::g_pszMs, 6000.0f))));
    if (l_strShot == cinema_shot::g_pszFollow) l_v3Way = f_Turned(f_Ahead(l_oA), l_fTurn != 0.0f ? l_fTurn : 155.0f * l_fSide);
    if (l_strShot == cinema_shot::g_pszClose) { l_fFrom = 0.52f; l_fRise = 0.04f; }
    if (l_strShot == cinema_shot::g_pszLow) l_fRise = 0.0f;
    l_oV = f_Fit(l_vWho, glm::normalize(l_v3Way + glm::vec3(0.0f, l_fRise, 0.0f)), l_fFrom, l_fFov);
    if (l_strShot == cinema_shot::g_pszLow) { l_oV.m_v3Eye.y = l_oA.m_v3Feet.y + 0.3f; l_oV.m_v3Look.y += 0.05f * l_oA.m_fHeight; }
    if (l_fHeight >= 0.0f) l_oV.m_v3Eye.y = l_fHeight;
    return l_oV;
}

void cSceneCamera::f_Update(float l_fMs) {
    m_fMs += l_fMs;
    m_fClock += l_fMs;
    m_fShakeMs = std::max(0.0f, m_fShakeMs - l_fMs);
    if (m_jShot.is_null()) return;
    if (!m_bFixed) {   // from which side: settled as the shot begins, so people walking by do not throw it round
        const std::vector<sSceneBody> l_vWho = f_Who();
        const std::string l_strShot = m_jShot.value(field::g_pszShot, std::string());
        const float l_fSide = m_jShot.value(field::g_pszSide, 1.0f) < 0.0f ? -1.0f : 1.0f, l_fTurn = m_jShot.value(field::g_pszTurn, 0.0f);
        const glm::vec3 l_v3Front(0.0f, 0.0f, 1.0f);   // a place is made to be seen from +Z
        m_v3Way = f_Turned(l_v3Front, l_fTurn);
        if (l_strShot == cinema_shot::g_pszTwo && l_vWho.size() >= 2) {
            const glm::vec3 l_v3Line = f_Flat(l_vWho[1].m_v3Feet - l_vWho[0].m_v3Feet, glm::vec3(1.0f, 0.0f, 0.0f));
            glm::vec3 l_v3Across(-l_v3Line.z, 0.0f, l_v3Line.x);
            if (l_v3Across.z < 0.0f) l_v3Across = -l_v3Across;
            m_v3Way = f_Turned(l_v3Across * l_fSide, l_fTurn);
        } else if (l_strShot == cinema_shot::g_pszLow && l_vWho.size() >= 2)   // the first one large before the second
            m_v3Way = f_Turned(f_Flat(l_vWho[0].m_v3Feet - l_vWho[1].m_v3Feet, l_v3Front), l_fTurn != 0.0f ? l_fTurn : 38.0f * l_fSide);
        else if ((l_strShot == cinema_shot::g_pszLow || l_strShot == cinema_shot::g_pszClose) && !l_vWho.empty())
            m_v3Way = f_Turned(f_Ahead(l_vWho[0]), l_fTurn != 0.0f ? l_fTurn : 28.0f * l_fSide);
        m_bFixed = true;
    }
    const bool l_bNew = l_fMs <= 0.0f || m_fMs <= l_fMs;
    const sSceneView l_oAim = f_Make();
    const float l_fK = l_bNew ? 1.0f : 1.0f - std::exp(-l_fMs * 0.006f);   // (soft behind people who move)
    m_oShot.m_v3Eye = glm::mix(m_oShot.m_v3Eye, l_oAim.m_v3Eye, l_fK);
    m_oShot.m_v3Look = glm::mix(m_oShot.m_v3Look, l_oAim.m_v3Look, l_fK);
    m_oShot.m_fFovY = l_oAim.m_fFovY;
    m_oShot.m_v3Eye.y = std::max(g_fLowest, m_oShot.m_v3Eye.y);
    const float l_fT = m_fGlideMs > 0.0f ? f_Smooth(m_fMs / m_fGlideMs) : 1.0f;
    m_oNow.m_v3Eye = glm::mix(m_oFrom.m_v3Eye, m_oShot.m_v3Eye, l_fT);
    m_oNow.m_v3Look = glm::mix(m_oFrom.m_v3Look, m_oShot.m_v3Look, l_fT);
    m_oNow.m_fFovY = glm::mix(m_oFrom.m_fFovY, m_oShot.m_fFovY, l_fT);
    m_bAny = true;
    if (m_fShakeMs > 0.0f && !m_bCalm) {
        const float l_fS = m_fShake * m_fShakeMs / m_fShakeLong;
        const glm::vec3 l_v3D(std::sin(m_fClock * 0.091f) * l_fS, std::sin(m_fClock * 0.077f + 1.3f) * l_fS, 0.0f);
        m_oNow.m_v3Eye += l_v3D;
        m_oNow.m_v3Look += l_v3D * 0.6f;
    }
}

}  // namespace toms
