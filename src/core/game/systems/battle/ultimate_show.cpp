// ultimate_show.cpp -- see ultimate_show.h.
#include "ultimate_show.h"

#include "field_keys.h"
#include "ultimate_names.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace toms {
namespace {

constexpr int g_iCamInMs = 320, g_iCamBackMs = 450;   // from the battle's own view into the first shot, and back
constexpr float g_fStageSideDeg = 28.0f;              // the stage is seen from here: a mirrored camera stays on the open side

float f_Soft(float l_fT) { l_fT = std::clamp(l_fT, 0.0f, 1.0f); return l_fT * l_fT * (3.0f - 2.0f * l_fT); }

glm::vec3 f_Vec3(const nlohmann::json& l_jA, const glm::vec3& l_v3Default) {
    return l_jA.is_array() && l_jA.size() >= 3 ? glm::vec3(l_jA[0].get<float>(), l_jA[1].get<float>(), l_jA[2].get<float>()) : l_v3Default;
}

glm::vec2 f_Vec2(const nlohmann::json& l_jA, const glm::vec2& l_v2Default) {
    if (l_jA.is_number()) return glm::vec2(l_jA.get<float>());
    return l_jA.is_array() && l_jA.size() >= 2 ? glm::vec2(l_jA[0].get<float>(), l_jA[1].get<float>()) : l_v2Default;
}

eUltimateWhere f_Where(const std::string& l_strW) {
    if (l_strW == ultimate_where::g_pszHero) return eUltimateWhere::Hero;
    if (l_strW == ultimate_where::g_pszWay) return eUltimateWhere::Way;
    return l_strW == ultimate_where::g_pszSky ? eUltimateWhere::Sky : eUltimateWhere::Foe;
}

sUltimateShot f_Shot(const nlohmann::json& l_jS) {
    sUltimateShot l_oS;
    l_oS.m_iAtMs = l_jS.value(field::g_pszAt, 0);
    l_oS.m_fOn = l_jS.value(field::g_pszOn, 0.0f);
    l_oS.m_v3From = f_Vec3(l_jS.value(field::g_pszFrom, nlohmann::json()), glm::vec3(g_fStageSideDeg, 4.0f, 1.5f));
    l_oS.m_v3To = f_Vec3(l_jS.value(field::g_pszTo, nlohmann::json()), l_oS.m_v3From);
    l_oS.m_v2Look = f_Vec2(l_jS.value(field::g_pszLook, nlohmann::json()), l_oS.m_v2Look);
    l_oS.m_v2LookTo = f_Vec2(l_jS.value(field::g_pszLookTo, nlohmann::json()), l_oS.m_v2Look);
    l_oS.m_v2Fov = f_Vec2(l_jS.value(field::g_pszFov, nlohmann::json()), l_oS.m_v2Fov);
    return l_oS;
}

// An effect, each of its copies a cue of its own
void f_AddFx(const nlohmann::json& l_jF, std::vector<sUltimateCue>& l_vOut) {
    sUltimateCue l_oC;
    l_oC.m_strName = l_jF.value(field::g_pszFx, std::string());
    l_oC.m_eWhere = f_Where(l_jF.value(field::g_pszWhere, std::string()));
    l_oC.m_bFlat = l_jF.value(field::g_pszFlat, false);
    l_oC.m_fUp = l_jF.value(field::g_pszUp, 0.0f);
    l_oC.m_fScale = l_jF.value(field::g_pszScale, 1.0f);
    const int l_iAt = l_jF.value(field::g_pszAt, 0), l_iCount = std::clamp(l_jF.value(field::g_pszCount, 1), 1, 16), l_iOver = l_jF.value(field::g_pszOverMs, 0);
    for (int l_iI = 0; l_iI < l_iCount; l_iI++) {
        l_oC.m_iAtMs = l_iAt + l_iOver * l_iI / l_iCount;
        l_oC.m_fShare = ((float)l_iI + 0.5f) / (float)l_iCount;
        l_vOut.push_back(l_oC);
    }
}

sUltimateDef f_Def(const nlohmann::json& l_jU) {
    sUltimateDef l_oD;
    l_oD.m_strClip = l_jU.value(field::g_pszClip, std::string());
    l_oD.m_strCamera = l_jU.value(field::g_pszCamera, std::string());
    l_oD.m_bMirror = l_jU.value(field::g_pszMirror, false);
    l_oD.m_v3Light = f_Vec3(l_jU.value(field::g_pszLight, nlohmann::json()), l_oD.m_v3Light);
    const nlohmann::json l_jFx = l_jU.value(field::g_pszFx, nlohmann::json::array()), l_jSounds = l_jU.value(field::g_pszSounds, nlohmann::json::array());
    for (const nlohmann::json& l_jF : l_jFx) f_AddFx(l_jF, l_oD.m_vCues);
    for (const nlohmann::json& l_jS : l_jSounds) {
        sUltimateCue l_oC;
        l_oC.m_bSound = true;
        l_oC.m_strName = l_jS.value(field::g_pszSound, std::string());
        l_oC.m_iAtMs = l_jS.value(field::g_pszAt, 0);
        l_oD.m_vCues.push_back(l_oC);
    }
    std::stable_sort(l_oD.m_vCues.begin(), l_oD.m_vCues.end(), [](const sUltimateCue& l_oA, const sUltimateCue& l_oB) { return l_oA.m_iAtMs < l_oB.m_iAtMs; });
    return l_oD;
}

// Out of a fighter's body, sideways
void f_KeepOut(glm::vec3& l_v3Eye, const glm::vec3& l_v3Feet, float l_fTall, float l_fWide) {
    if (l_v3Eye.y > l_v3Feet.y + l_fTall * 1.15f) return;
    glm::vec2 l_v2Off(l_v3Eye.x - l_v3Feet.x, l_v3Eye.z - l_v3Feet.z);
    const float l_fFar = glm::length(l_v2Off);
    if (l_fFar >= l_fWide) return;
    l_v2Off = l_fFar > 1e-3f ? l_v2Off / l_fFar : glm::vec2(1.0f, 0.0f);
    l_v3Eye.x = l_v3Feet.x + l_v2Off.x * l_fWide;
    l_v3Eye.z = l_v3Feet.z + l_v2Off.y * l_fWide;
}

}  // namespace

bool cUltimateShow::f_Load(const nlohmann::json& l_jFile) {
    f_Stop();
    m_mapDefs.clear();
    m_mapCameras.clear();
    if (!l_jFile.is_object()) return false;
    try {
        m_iHitMs = std::max(1, l_jFile.value(field::g_pszHitMs, 2600));
        m_iMs = std::max(m_iHitMs, l_jFile.value(field::g_pszMs, 3400));
        const nlohmann::json l_jCameras = l_jFile.value(field::g_pszCameras, nlohmann::json::object()), l_jAll = l_jFile.value(field::g_pszUltimates, nlohmann::json::object());
        for (const auto& [l_strName, l_jShots] : l_jCameras.items())
            for (const nlohmann::json& l_jS : l_jShots) m_mapCameras[l_strName].push_back(f_Shot(l_jS));
        for (const auto& [l_strMove, l_jU] : l_jAll.items()) m_mapDefs[l_strMove] = f_Def(l_jU);
    } catch (const std::exception& l_oE) {
        std::fprintf(stderr, "[battle] boss_ultimates.json: %s\n", l_oE.what());
        m_mapDefs.clear();
        return false;
    }
    bool l_bOk = true;
    for (const auto& [l_strMove, l_oD] : m_mapDefs)
        if (!m_mapCameras.count(l_oD.m_strCamera)) { std::fprintf(stderr, "[battle] %s: no camera '%s'\n", l_strMove.c_str(), l_oD.m_strCamera.c_str()); l_bOk = false; }
    return l_bOk;
}

const sUltimateDef* cUltimateShow::f_Find(const std::string& l_strMove) const {
    const auto l_itD = m_mapDefs.find(l_strMove);
    return l_itD == m_mapDefs.end() ? nullptr : &l_itD->second;
}

const sUltimateDef& cUltimateShow::f_Now() const {
    static const sUltimateDef l_oNone;
    return m_pNow ? *m_pNow : l_oNone;
}

bool cUltimateShow::f_Start(int l_iFoe, const std::string& l_strMove, int l_iBlowMs) {
    f_Stop();
    m_pNow = f_Find(l_strMove);
    m_iFoe = l_iFoe;
    m_iClipAtMs = l_iBlowMs > 0 ? std::max(0, m_iHitMs - l_iBlowMs) : 0;
    return m_pNow != nullptr;
}

void cUltimateShow::f_Stop() {
    m_pNow = nullptr;
    m_iFoe = -1;
    m_iNowMs = 0;
    m_nCue = 0;
    m_bClipGiven = false;
}

void cUltimateShow::f_Step(int l_iDtMs) {
    if (!m_pNow) return;
    m_iNowMs += std::max(0, l_iDtMs);
    while (m_pNow && m_nCue < m_pNow->m_vCues.size() && m_pNow->m_vCues[m_nCue].m_iAtMs <= m_iNowMs) {
        const sUltimateCue& l_oC = m_pNow->m_vCues[m_nCue++];
        if (m_fnOnCue) m_fnOnCue(l_oC);
    }
    if (m_pNow && m_iNowMs >= m_iMs + g_iCamBackMs) f_Stop();
}

bool cUltimateShow::f_ClipDue() {
    if (!m_pNow || m_bClipGiven || m_iNowMs < m_iClipAtMs) return false;
    return m_bClipGiven = true;
}

float cUltimateShow::f_Light() const {
    if (!m_pNow) return 0.0f;
    if (m_iNowMs < m_iHitMs) return 0.55f * f_Soft((float)m_iNowMs / (float)m_iHitMs);
    return 1.0f - f_Soft((float)(m_iNowMs - m_iHitMs) / (float)std::max(1, m_iMs - m_iHitMs));
}

sUltimateView cUltimateShow::f_View(const sUltimateScene& l_oS) const {
    sUltimateView l_oV;
    const auto l_itC = m_pNow ? m_mapCameras.find(m_pNow->m_strCamera) : m_mapCameras.end();
    if (l_itC == m_mapCameras.end() || l_itC->second.empty()) return l_oV;
    const std::vector<sUltimateShot>& l_vShots = l_itC->second;
    size_t l_nI = 0;
    while (l_nI + 1 < l_vShots.size() && l_vShots[l_nI + 1].m_iAtMs <= m_iNowMs) l_nI++;
    const sUltimateShot& l_oShot = l_vShots[l_nI];
    const int l_iEnd = l_nI + 1 < l_vShots.size() ? l_vShots[l_nI + 1].m_iAtMs : m_iMs;
    const float l_fT = std::clamp((float)(m_iNowMs - l_oShot.m_iAtMs) / (float)std::max(1, l_iEnd - l_oShot.m_iAtMs), 0.0f, 1.0f);
    const float l_fK = glm::mix(l_fT, f_Soft(l_fT), 0.6f);   // never quite still: it starts moving with the cut
    const glm::vec3 l_v3At = glm::mix(l_oShot.m_v3From, l_oShot.m_v3To, l_fK);
    const glm::vec2 l_v2Look = glm::mix(l_oShot.m_v2Look, l_oShot.m_v2LookTo, l_fK);
    const float l_fFoeSize = l_oS.m_fFoeTall / 3.0f, l_fSize = glm::mix(l_fFoeSize, std::max(1.0f, l_fFoeSize), std::min(1.0f, 2.0f * l_oShot.m_fOn));   // near the hero never closer for a small boss
    const glm::vec3 l_v3Way = l_oS.m_v3Hero - l_oS.m_v3Foe;
    const float l_fDeg = m_pNow->m_bMirror ? 2.0f * g_fStageSideDeg - l_v3At.x : l_v3At.x;
    const float l_fYaw = std::atan2(l_v3Way.x, l_v3Way.z) + glm::radians(l_fDeg);
    l_oV.m_v3Eye = glm::mix(l_oS.m_v3Foe, l_oS.m_v3Hero, l_oShot.m_fOn) + glm::vec3(std::sin(l_fYaw), 0.0f, std::cos(l_fYaw)) * (l_v3At.y * l_fSize);
    l_oV.m_v3Eye.y += std::max(0.12f, l_v3At.z * l_fSize);
    f_KeepOut(l_oV.m_v3Eye, l_oS.m_v3Foe, l_oS.m_fFoeTall, 1.35f * l_fFoeSize);
    f_KeepOut(l_oV.m_v3Eye, l_oS.m_v3Hero, l_oS.m_fHeroTall, 0.7f);
    l_oV.m_v3Look = glm::mix(l_oS.m_v3Foe, l_oS.m_v3Hero, l_v2Look.x);
    l_oV.m_v3Look.y += l_v2Look.y * glm::mix(l_oS.m_fFoeTall, l_oS.m_fHeroTall, std::clamp(l_v2Look.x, 0.0f, 1.0f));
    l_oV.m_fFovYDeg = glm::mix(l_oShot.m_v2Fov.x, l_oShot.m_v2Fov.y, l_fK);
    l_oV.m_fWeight = std::min(f_Soft((float)m_iNowMs / (float)g_iCamInMs), 1.0f - f_Soft((float)(m_iNowMs - m_iMs) / (float)g_iCamBackMs));
    return l_oV;
}

}  // namespace toms
