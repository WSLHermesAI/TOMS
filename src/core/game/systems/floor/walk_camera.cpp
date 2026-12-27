// walk_camera.cpp -- see walk_camera.h.
#include "walk_camera.h"

#include "field_keys.h"   // toms::field

#include <json.hpp>

#include <algorithm>
#include <cmath>

namespace toms {
namespace {

constexpr float g_fStreakMs = 700.0f;      // a pause longer than this ends "steps on end"

float f_Smooth(float l_fT) { l_fT = std::clamp(l_fT, 0.0f, 1.0f); return l_fT * l_fT * (3.0f - 2.0f * l_fT); }

float f_Number(const nlohmann::json& l_jJ, const char* l_pszKey, float l_fElse, float l_fLeast, float l_fMost) {
    const auto l_oIt = l_jJ.find(l_pszKey);
    float l_fV = l_oIt != l_jJ.end() && l_oIt->is_number() ? l_oIt->get<float>() : l_fElse;
    if (l_fV < l_fLeast) l_fV = l_fLeast;
    if (l_fV > l_fMost) l_fV = l_fMost;
    return l_fV;
}

void f_Solid(std::vector<sQuad>& l_vOut, float l_fX, float l_fY, float l_fW, float l_fH, const glm::vec4& l_v4C) {
    sQuad l_oQ;
    l_oQ.m_arrRect[0] = l_fX; l_oQ.m_arrRect[1] = l_fY; l_oQ.m_arrRect[2] = l_fW; l_oQ.m_arrRect[3] = l_fH;
    l_oQ.m_arrUv[0] = 0; l_oQ.m_arrUv[1] = 0; l_oQ.m_arrUv[2] = 1; l_oQ.m_arrUv[3] = 1;
    l_oQ.m_bSolid = true;
    for (int l_iC = 0; l_iC < 4; l_iC++) l_oQ.m_arrTint[l_iC] = l_v4C[l_iC];
    l_vOut.push_back(l_oQ);
}

}  // namespace

void cWalkCamera::f_LoadLook(const nlohmann::json& l_jL) {
    m_oLook = sWalkCameraLook{};
    if (!l_jL.is_object()) return;
    m_oLook.m_fClose = f_Number(l_jL, field::g_pszClose, m_oLook.m_fClose, 0.4f, 1.0f);
    m_oLook.m_fFar = f_Number(l_jL, field::g_pszFar, m_oLook.m_fFar, 1.0f, 4.0f);
    m_oLook.m_fEase = f_Number(l_jL, field::g_pszEase, m_oLook.m_fEase, 0.2f, 20.0f);
    m_oLook.m_fHoldMs = f_Number(l_jL, field::g_pszHoldMs, m_oLook.m_fHoldMs, 0.0f, 5000.0f);
    m_oLook.m_iFarSteps = (int)f_Number(l_jL, field::g_pszFarSteps, (float)m_oLook.m_iFarSteps, 1.0f, 100.0f);
    m_oLook.m_fOpenShare = f_Number(l_jL, field::g_pszOpenShare, m_oLook.m_fOpenShare, 0.0f, 2.0f);
    m_oLook.m_fFloorPitch = f_Number(l_jL, field::g_pszFloorPitch, m_oLook.m_fFloorPitch, 30.0f, 88.0f);
    m_oLook.m_fFloorMost = f_Number(l_jL, field::g_pszFloorMost, m_oLook.m_fFloorMost, 10.0f, 200.0f);
    m_oLook.m_bIntro = l_jL.value(field::g_pszIntro, m_oLook.m_bIntro);
    m_oLook.m_fIntroHoldMs = f_Number(l_jL, field::g_pszIntroHoldMs, m_oLook.m_fIntroHoldMs, 0.0f, 10000.0f);
    m_oLook.m_bGlimpse = l_jL.value(field::g_pszGlimpse, m_oLook.m_bGlimpse);
    m_oLook.m_fUnseen = f_Number(l_jL, field::g_pszUnseen, m_oLook.m_fUnseen, 0.0f, 1.0f);
    const auto l_oItB = l_jL.find(field::g_pszButton);
    if (l_oItB != l_jL.end() && l_oItB->is_array() && l_oItB->size() == 4)
        for (int l_iK = 0; l_iK < 4; l_iK++) if ((*l_oItB)[(size_t)l_iK].is_number()) m_oLook.m_v4Button[l_iK] = (*l_oItB)[(size_t)l_iK].get<float>();
}

void cWalkCamera::f_Choose(eCameraLevel l_eLevel) {
    f_SetLevel(l_eLevel);
    m_bIntro = false;
    if (m_fnChosen) m_fnChosen(l_eLevel);
}

void cWalkCamera::f_Cycle() {
    const eCameraLevel l_eLast = m_bFloorAllowed ? eCameraLevel::Floor : eCameraLevel::Far;
    const bool l_bPassed = m_eChosen == eCameraLevel::Far && !m_bFloorAllowed;
    f_Choose((int)m_eChosen >= (int)l_eLast ? eCameraLevel::Auto : (eCameraLevel)((int)m_eChosen + 1));
    if (l_bPassed && m_fnLocked) m_fnLocked();      // (why the whole floor did not come)
}

void cWalkCamera::f_Wheel(float l_fSteps) {
    if (l_fSteps == 0.0f) return;
    const int l_iTo = std::clamp((int)m_eNow + (l_fSteps > 0.0f ? -1 : 1), (int)eCameraLevel::Close, (int)eCameraLevel::Floor);
    if ((eCameraLevel)l_iTo == m_eChosen) return;   // (at the end already)
    if ((eCameraLevel)l_iTo == eCameraLevel::Floor && !m_bFloorAllowed) { if (m_fnLocked) m_fnLocked(); return; }
    f_Choose((eCameraLevel)l_iTo);
    m_eNow = m_eChosen;                             // (a quick second turn goes on from here)
}

eCameraLevel cWalkCamera::f_Wanted(const sWalkCameraFrame& l_oF) const {
    if (m_eChosen == eCameraLevel::Floor && !l_oF.m_bFloorAllowed) return eCameraLevel::Far;   // (kept for the floors where it may)
    if (m_eChosen != eCameraLevel::Auto) return m_eChosen;
    if (l_oF.m_bNear) return eCameraLevel::Close;
    if (m_iStreak >= m_oLook.m_iFarSteps || l_oF.m_fOpen >= m_oLook.m_fOpenShare) return eCameraLevel::Far;
    return eCameraLevel::Normal;
}

void cWalkCamera::f_Update(const sWalkCameraFrame& l_oF, float l_fDtSeconds) {
    const float l_fDt = std::clamp(l_fDtSeconds, 0.0f, 0.25f), l_fMs = l_fDt * 1000.0f;
    const bool l_bNew = m_strFloor != l_oF.m_strFloor;
    m_bFloorAllowed = l_oF.m_bFloorAllowed;
    if (l_bNew) {
        m_strFloor = l_oF.m_strFloor;
        m_iStreak = 0;
        m_fWantedMs = m_fSinceStepMs = 0.0f;
        m_bIntro = m_bIntroOn && m_oLook.m_bIntro && l_oF.m_bNewFloor && l_oF.m_bFloorAllowed && m_eChosen != eCameraLevel::Floor;
        m_fIntroMs = m_bIntro ? m_oLook.m_fIntroHoldMs : 0.0f;
        m_eNow = m_eChosen == eCameraLevel::Auto ? eCameraLevel::Normal : f_Wanted(l_oF);
    } else if (l_oF.m_v2Hero != m_v2HeroWas) {
        m_iStreak = m_fSinceStepMs <= g_fStreakMs ? m_iStreak + 1 : 1;
        m_fSinceStepMs = 0.0f;
        m_fIntroMs = 0.0f;   // he goes: the camera comes down
    } else {
        m_fSinceStepMs += l_fMs;
        if (m_fSinceStepMs > g_fStreakMs) m_iStreak = 0;
        m_fIntroMs = std::max(0.0f, m_fIntroMs - l_fMs);
    }
    m_v2HeroWas = l_oF.m_v2Hero;

    const eCameraLevel l_eWanted = f_Wanted(l_oF);   // automatic: only after it is wanted for a while, so it never flutters
    m_fWantedMs = l_eWanted == m_eNow ? 0.0f : m_fWantedMs + l_fMs;
    if (l_eWanted != m_eNow && (m_eChosen != eCameraLevel::Auto || m_fWantedMs >= m_oLook.m_fHoldMs)) { m_eNow = l_eWanted; m_fWantedMs = 0.0f; }

    const float l_fTo = m_eNow == eCameraLevel::Close ? m_oLook.m_fClose : m_eNow == eCameraLevel::Normal ? 1.0f : m_oLook.m_fFar;
    const float l_fFloorTo = m_eNow == eCameraLevel::Floor || (m_bIntro && m_fIntroMs > 0.0f) ? 1.0f : 0.0f;
    if (l_bNew) { m_fScale = l_fTo; m_fFloor = l_fFloorTo; return; }
    m_fScale += (l_fTo - m_fScale) * (1.0f - std::exp(-m_oLook.m_fEase * l_fDt));
    if (std::fabs(l_fTo - m_fScale) < 0.002f) m_fScale = l_fTo;
    // the whole floor: an even move there and back, eased at both ends (f_FloorShare)
    const float l_fStep = l_fDt * m_oLook.m_fEase * 0.4f;
    m_fFloor = m_fFloor < l_fFloorTo ? std::min(l_fFloorTo, m_fFloor + l_fStep) : std::max(l_fFloorTo, m_fFloor - l_fStep);
    if (m_bIntro && m_fFloor <= 0.0f) m_bIntro = false;
}

float cWalkCamera::f_FloorShare() const { return f_Smooth(m_fFloor); }

float cWalkCamera::f_Glimpse() const { return m_bIntro && m_oLook.m_bGlimpse ? f_Smooth(m_fFloor * 1.5f - 0.5f) : 0.0f; }

float cWalkCamera::f_Peek() const { return m_bIntro ? 0.0f : m_oLook.m_fUnseen * f_FloorShare(); }

void cWalkCamera::f_Overview(sWalk3DCamera& l_oC, const sWalkCameraFrame& l_oF) const {
    const float l_fShare = f_FloorShare();
    if (l_fShare <= 0.0f || l_oF.m_v2Size.x <= 0 || l_oF.m_v2Size.y <= 0) return;
    const float l_fYaw = glm::radians(l_oF.m_fYaw), l_fPitch = glm::radians(m_oLook.m_fFloorPitch);
    const glm::vec3 l_v3Dir(std::sin(l_fYaw), 0.0f, -std::cos(l_fYaw));
    // half the floor across the screen, and along the way the camera looks
    const float l_fW = (float)l_oF.m_v2Size.x * 0.5f, l_fD = (float)l_oF.m_v2Size.y * 0.5f;
    const float l_fAcross = l_fW * std::fabs(std::cos(l_fYaw)) + l_fD * std::fabs(std::sin(l_fYaw));
    const float l_fAlong = l_fW * std::fabs(std::sin(l_fYaw)) + l_fD * std::fabs(std::cos(l_fYaw));
    const float l_fTan = std::tan(glm::radians(std::clamp(l_oC.m_fFovYDeg, 10.0f, 120.0f)) * 0.5f);
    const float l_fTanY = l_fTan * l_oF.m_v2Part.y, l_fTanX = l_fTan * std::max(0.2f, l_oF.m_fAspect) * l_oF.m_v2Part.x;
    const float l_fNearer = l_fAlong * std::cos(l_fPitch);   // its near edge is this much closer than its middle
    float l_fDist = std::max(l_fAcross / l_fTanX, l_fAlong * std::sin(l_fPitch) / l_fTanY) * 1.06f + l_fNearer;
    const glm::vec3 l_v3Hero((float)l_oF.m_v2Hero.x + 0.5f, 0.0f, (float)l_oF.m_v2Hero.y + 0.5f);
    glm::vec3 l_v3Mid(l_fW, 0.0f, l_fD);
    if (l_fDist > m_oLook.m_fFloorMost) {   // too big to see whole: as much of it as that, more about him
        l_v3Mid = l_v3Hero + (l_v3Mid - l_v3Hero) * (m_oLook.m_fFloorMost / l_fDist);
        l_fDist = m_oLook.m_fFloorMost;
    }
    const glm::vec3 l_v3Eye = l_v3Mid - l_v3Dir * (std::cos(l_fPitch) * l_fDist) + glm::vec3(0.0f, std::sin(l_fPitch) * l_fDist, 0.0f);
    // the view's own look point put as far out as its ground, so the turn between the two is even
    const glm::vec3 l_v3Way = glm::normalize(l_oC.m_v3Look - l_oC.m_v3Eye);
    const float l_fToGround = l_v3Way.y < -0.05f ? std::min(40.0f, l_oC.m_v3Eye.y / -l_v3Way.y) : 10.0f;
    const glm::vec3 l_v3From = l_oC.m_v3Eye + l_v3Way * l_fToGround;
    l_oC.m_v3Eye += (l_v3Eye - l_oC.m_v3Eye) * l_fShare;
    l_oC.m_v3Look = l_v3From + (l_v3Mid - l_v3From) * l_fShare;
    l_oC.m_v3EyeTarget = l_oC.m_v3Eye;
    l_oC.m_v3LookTarget = l_oC.m_v3Look;
    l_oC.m_u64PoseKey = (l_oC.m_u64PoseKey ^ (uint64_t)std::lround(l_fShare * 200.0f) * 1099511628211ull) | 1u;
    if (l_fShare > 0.3f) l_oC.m_v4SeeThrough.w = 0.0f;   // high over the walls: none of them hides him
}

bool cWalkCamera::f_Press(float l_fPx, float l_fPy) {
    const glm::vec4 l_v4B = f_Button();
    if (l_fPx < l_v4B.x || l_fPy < l_v4B.y || l_fPx > l_v4B.x + l_v4B.z || l_fPy > l_v4B.y + l_v4B.w) return false;
    f_Cycle();
    return true;
}

void cWalkCamera::f_Build(std::vector<sQuad>& l_vOut) const {
    l_vOut.clear();
    const glm::vec4 l_v4B = f_Button();
    if (l_v4B.z <= 0.0f || l_v4B.w <= 0.0f) return;
    const glm::vec4 l_v4Gold(0.62f, 0.50f, 0.28f, 0.85f), l_v4Dark(0.01f, 0.01f, 0.015f, 0.85f), l_v4Light(0.85f, 0.85f, 0.82f, 1.0f), l_v4Dim(0.12f, 0.12f, 0.13f, 1.0f);
    f_Solid(l_vOut, l_v4B.x, l_v4B.y, l_v4B.z, l_v4B.w, l_v4Gold);
    f_Solid(l_vOut, l_v4B.x + 2.0f, l_v4B.y + 2.0f, l_v4B.z - 4.0f, l_v4B.w - 4.0f, l_v4Dark);
    // a camera: its body, its lens, its finder; the lens green on automatic
    const float l_fU = l_v4B.w / 16.0f, l_fX = l_v4B.x + 4.0f * l_fU, l_fY = l_v4B.y + 5.0f * l_fU;
    f_Solid(l_vOut, l_fX, l_fY, 11.0f * l_fU, 7.0f * l_fU, l_v4Light);
    f_Solid(l_vOut, l_fX + 3.0f * l_fU, l_fY - 1.5f * l_fU, 4.0f * l_fU, 1.5f * l_fU, l_v4Light);
    f_Solid(l_vOut, l_fX + 3.0f * l_fU, l_fY + 1.0f * l_fU, 5.0f * l_fU, 5.0f * l_fU, l_v4Dark);
    f_Solid(l_vOut, l_fX + 4.0f * l_fU, l_fY + 2.0f * l_fU, 3.0f * l_fU, 3.0f * l_fU,
            m_eChosen == eCameraLevel::Auto ? glm::vec4(0.2f, 1.0f, 0.35f, 1.0f) : glm::vec4(1.0f, 0.72f, 0.2f, 1.0f));
    // the level: a bar each, taller the further away
    const float l_fBars = l_fX + 14.0f * l_fU, l_fFoot = l_v4B.y + 12.5f * l_fU;
    for (int l_iK = 0; l_iK < 4; l_iK++) {
        const float l_fH = (3.0f + 2.0f * (float)l_iK) * l_fU;
        f_Solid(l_vOut, l_fBars + (float)l_iK * 4.5f * l_fU, l_fFoot - l_fH, 3.0f * l_fU, l_fH, l_iK <= (int)m_eNow ? glm::vec4(1.0f, 0.82f, 0.35f, 1.0f) : l_v4Dim);
    }
}

void cWalkCamera::f_Draw(cIRenderer* l_pRen) {
    f_Build(m_vQuads);
    if (!l_pRen) return;
    for (const sQuad& l_oQ : m_vQuads) l_pRen->f_DrawSprite(l_oQ);
}

}  // namespace toms
