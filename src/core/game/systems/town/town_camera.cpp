// town_camera.cpp -- see town_camera.h.
#include "town_camera.h"

#include "field_keys.h"
#include "town_plan.h"

#include <json.hpp>
#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <cmath>

namespace toms {
namespace {
constexpr float g_fLeaveMs = 1500.0f;          // the player's turn is left alone this long
constexpr float g_fLowest = 0.05f, g_fSteepest = 1.13f;   // the hero's view: 3 to 65 degrees down
constexpr float g_fTallPitch = 1.18f;
constexpr float g_fZoomStep = 0.88f, g_fZoomSpeed = 9.0f;
// how much of the half picture the town may fill: less below, where the buttons and the hint lie
constexpr float g_fFillSide = 0.94f, g_fFillTop = 0.94f, g_fFillBottom = 0.84f;
constexpr float g_fManHeight = 1.8f;
float f_Turned(float l_fFrom, float l_fTo) { return std::remainder(l_fTo - l_fFrom, glm::two_pi<float>()); }   // the short way round
}  // namespace

void cTownCamera::f_Load(const nlohmann::json& l_jCamera) {
    const nlohmann::json l_jTown = l_jCamera.value(field::g_pszTown, nlohmann::json::object()), l_jHero = l_jCamera.value(field::g_pszHero, nlohmann::json::object());
    m_fTownPitch = glm::radians(std::clamp(l_jTown.value(field::g_pszPitch, 48.0f), 20.0f, 85.0f));
    m_fTownFov = std::clamp(l_jTown.value(field::g_pszFov, 40.0f), 15.0f, 90.0f);
    m_fTownNear = std::max(2.0f, l_jTown.value(field::g_pszNear, 14.0f));
    m_fHeroPitch = m_fPitch = glm::radians(std::clamp(l_jHero.value(field::g_pszPitch, 17.0f), 3.0f, 65.0f));
    m_fHeroFov = std::clamp(l_jHero.value(field::g_pszFov, 50.0f), 15.0f, 90.0f);
    m_fHeroFar = m_fFar = m_fFarTo = l_jHero.value(field::g_pszDistance, 5.5f);
    m_fHeroNear = l_jHero.value(field::g_pszNear, 2.5f);
    m_fHeroMost = std::max(m_fHeroNear, l_jHero.value(field::g_pszFar, 10.0f));
    m_fEyeLevel = l_jHero.value(field::g_pszEyeHeight, 1.3f);
    m_fFollow = l_jHero.value(field::g_pszFollow, 1.1f);
    m_fGlideS = std::max(0.05f, l_jCamera.value(field::g_pszGlideMs, 900) / 1000.0f);
}

void cTownCamera::f_Look(bool l_bHero, float l_fHeroYaw) {
    if (l_bHero && !m_bHero) { m_fYaw = l_fHeroYaw; m_fPitch = m_fHeroPitch; m_fFree = 1.0f; m_fLeaveMs = 0.0f; }
    if (!l_bHero) { m_fTownYaw = 0.0f; m_fTownZoomTo = 1.0f; }   // north up again, all of it
    m_bHero = l_bHero;
}

void cTownCamera::f_Start(bool l_bHero, float l_fHeroYaw) {
    m_bHero = false;
    f_Look(l_bHero, l_fHeroYaw);
    m_fOnHero = l_bHero ? 1.0f : 0.0f;
    m_fTownZoom = m_fTownZoomTo;
}

void cTownCamera::f_Turn(float l_fYaw, float l_fTilt) {
    if (!m_bHero) { m_fTownYaw += l_fYaw; return; }
    m_fYaw += l_fYaw;
    m_fPitch = std::clamp(m_fPitch + l_fTilt, g_fLowest, g_fSteepest);
    m_fLeaveMs = g_fLeaveMs;
}

void cTownCamera::f_Zoom(float l_fSteps) {
    if (m_bHero) m_fFarTo = std::clamp(m_fFarTo * std::pow(g_fZoomStep, l_fSteps), m_fHeroNear, m_fHeroMost);
    else m_fTownZoomTo = std::clamp(m_fTownZoomTo * std::pow(g_fZoomStep, -l_fSteps), 1.0f, m_fTownMost);
}

bool cTownCamera::f_CanZoom(bool l_bNearer) const {
    if (m_bHero) return l_bNearer ? m_fFarTo > m_fHeroNear * 1.001f : m_fFarTo < m_fHeroMost * 0.999f;
    return l_bNearer ? m_fTownZoomTo < m_fTownMost * 0.999f : m_fTownZoomTo > 1.001f;
}

glm::vec3 cTownCamera::f_Back(float l_fYaw, float l_fPitch) {
    return glm::vec3(-std::sin(l_fYaw) * std::cos(l_fPitch), std::sin(l_fPitch), std::cos(l_fYaw) * std::cos(l_fPitch));
}

// All of the town in the window: every building's top and foot, and the ground he can walk on with him at its edge
cTownCamera::sPose cTownCamera::f_TownPose(const cTownPlan& l_oPlan, float l_fAspect) const {
    sPose l_oP;
    l_oP.m_v3Look = glm::vec3(l_oPlan.f_Middle().x, 0.0f, l_oPlan.f_Middle().y);
    l_oP.m_fYaw = m_fTownYaw;
    l_oP.m_fPitch = glm::mix(m_fTownPitch, std::max(m_fTownPitch, g_fTallPitch), glm::clamp((1.05f - l_fAspect) * 3.0f, 0.0f, 1.0f));   // (a window taller than wide: more from above, so the town fills more of it)
    l_oP.m_fFov = m_fTownFov;
    const glm::vec3 l_v3Back = f_Back(l_oP.m_fYaw, l_oP.m_fPitch);
    const glm::vec3 l_v3Right(std::cos(l_oP.m_fYaw), 0.0f, std::sin(l_oP.m_fYaw)), l_v3Up = glm::cross(l_v3Back, l_v3Right);
    const float l_fTanY = std::tan(glm::radians(m_fTownFov) * 0.5f), l_fTanX = l_fTanY * std::max(0.2f, l_fAspect);
    // the middle of what is seen, twice: a corner nearer to the camera takes more of the picture
    for (int l_iPass = 0; l_iPass < 4; l_iPass++) {
        float l_fFar = 1.0f;
        float l_fTop = -1e9f, l_fBottom = 1e9f;
        auto l_fnEach = [&](auto l_fnDo) {
            for (const sTownPlot& l_oB : l_oPlan.f_Plots())
                for (int l_iC = 0; l_iC < 8; l_iC++)
                    l_fnDo(glm::vec3(l_oB.m_v2At.x + l_oB.m_v2Block.x * (l_iC & 1 ? 0.5f : -0.5f), l_iC & 4 ? l_oB.m_fHeight : 0.0f,
                                     l_oB.m_v2At.y + l_oB.m_v2Block.y * (l_iC & 2 ? 0.5f : -0.5f)) - l_oP.m_v3Look);
            for (int l_iC = 0; l_iC < 8; l_iC++)
                l_fnDo(glm::vec3(l_oPlan.f_From().x + (l_iC & 1 ? l_oPlan.f_Size().x : 0.0f), l_iC & 4 ? g_fManHeight : 0.0f, l_oPlan.f_From().y + (l_iC & 2 ? l_oPlan.f_Size().y : 0.0f)) - l_oP.m_v3Look);
        };
        l_fnEach([&](const glm::vec3& l_v3C) {
            const float l_fSide = std::fabs(glm::dot(l_v3C, l_v3Right)), l_fUp = glm::dot(l_v3C, l_v3Up), l_fHigh = l_fUp > 0.0f ? l_fUp / g_fFillTop : -l_fUp / g_fFillBottom;
            l_fFar = std::max(l_fFar, glm::dot(l_v3C, l_v3Back) + std::max(l_fSide / g_fFillSide / l_fTanX, l_fHigh / l_fTanY));
        });
        l_oP.m_fFar = l_fFar;
        if (l_iPass == 3) break;
        l_fnEach([&](const glm::vec3& l_v3C) {
            const float l_fAt = glm::dot(l_v3C, l_v3Up) / std::max(1.0f, l_fFar - glm::dot(l_v3C, l_v3Back));
            l_fTop = std::max(l_fTop, l_fAt);
            l_fBottom = std::min(l_fBottom, l_fAt);
        });
        if (l_fTop > l_fBottom) l_oP.m_v3Look += l_v3Up * ((l_fTop * g_fFillBottom + l_fBottom * g_fFillTop) / (g_fFillTop + g_fFillBottom) * l_fFar);
    }
    return l_oP;
}

void cTownCamera::f_Update(float l_fDt, const cTownPlan& l_oPlan, const glm::vec2& l_v2Hero, const glm::vec2& l_v2Way, float l_fAspect) {
    l_fDt = std::clamp(l_fDt, 0.0f, 0.1f);
    m_fOnHero = std::clamp(m_fOnHero + (m_bHero ? l_fDt : -l_fDt) / m_fGlideS, 0.0f, 1.0f);
    m_fLeaveMs = std::max(0.0f, m_fLeaveMs - l_fDt * 1000.0f);
    const float l_fEase = 1.0f - std::exp(-g_fZoomSpeed * l_fDt);
    m_fFar += (m_fFarTo - m_fFar) * l_fEase;
    if (m_bHero && m_fLeaveMs <= 0.0f && glm::dot(l_v2Way, l_v2Way) > 1e-6f) {   // walking aside: it swings behind him (toward it: not)
        const float l_fOff = f_Turned(m_fYaw, std::atan2(l_v2Way.x, -l_v2Way.y));
        m_fYaw += std::sin(l_fOff) * m_fFollow * l_fDt;
    }
    sPose l_oHero;
    l_oHero.m_v3Look = glm::vec3(l_v2Hero.x, m_fEyeLevel, l_v2Hero.y);
    l_oHero.m_fYaw = m_fYaw;
    l_oHero.m_fPitch = m_fPitch;
    l_oHero.m_fFov = std::max(m_fHeroFov, glm::degrees(2.0f * std::atan(std::tan(glm::radians(19.0f)) / std::max(0.2f, l_fAspect))));   // (a phone held tall: at least 38 degrees across)
    // a building between: in front of it at once, back slowly
    const float l_fClear = l_oPlan.f_Clear(l_oHero.m_v3Look, l_oHero.m_v3Look + f_Back(m_fYaw, m_fPitch) * (m_fFar + 0.3f));
    const float l_fFree = l_fClear >= 1.0f ? 1.0f : std::max(0.8f, l_fClear * (m_fFar + 0.3f) - 0.3f) / m_fFar;
    m_fFree = l_fFree < m_fFree ? l_fFree : m_fFree + (l_fFree - m_fFree) * (1.0f - std::exp(-3.0f * l_fDt));
    l_oHero.m_fFar = m_fFar * m_fFree;

    sPose l_oTown = f_TownPose(l_oPlan, l_fAspect);
    m_fTownMost = std::max(1.0f, l_oTown.m_fFar / m_fTownNear);
    m_fTownZoomTo = std::min(m_fTownZoomTo, m_fTownMost);
    m_fTownZoom += (m_fTownZoomTo - m_fTownZoom) * l_fEase;
    // nearer, and as much toward him as keeps him in the picture wherever he stands
    l_oTown.m_v3Look = glm::mix(glm::vec3(l_v2Hero.x, m_fEyeLevel * 0.5f, l_v2Hero.y), l_oTown.m_v3Look, 1.0f / (m_fTownZoom * m_fTownZoom));
    l_oTown.m_fFar /= m_fTownZoom;
    const float l_fK = m_fOnHero * m_fOnHero * (3.0f - 2.0f * m_fOnHero);
    m_fShownYaw = l_oTown.m_fYaw + f_Turned(l_oTown.m_fYaw, l_oHero.m_fYaw) * l_fK;
    const float l_fPitch = glm::mix(l_oTown.m_fPitch, l_oHero.m_fPitch, l_fK);
    const float l_fFar = std::exp(glm::mix(std::log(l_oTown.m_fFar), std::log(l_oHero.m_fFar), l_fK));
    m_oView.m_v3Look = glm::mix(l_oTown.m_v3Look, l_oHero.m_v3Look, l_fK);
    m_oView.m_v3Eye = m_oView.m_v3Look + f_Back(m_fShownYaw, l_fPitch) * l_fFar;
    m_oView.m_v3Eye.y = std::max(0.25f, m_oView.m_v3Eye.y);
    m_oView.m_fFovYDeg = glm::mix(l_oTown.m_fFov, l_oHero.m_fFov, l_fK);
    m_oView.m_v3EyeTarget = m_oView.m_v3Eye;
    m_oView.m_v3LookTarget = m_oView.m_v3Look;
}

glm::vec2 cTownCamera::f_OnMap(const glm::vec2& l_v2Screen) const {
    const glm::vec2 l_v2Right(std::cos(m_fShownYaw), std::sin(m_fShownYaw)), l_v2Away(std::sin(m_fShownYaw), -std::cos(m_fShownYaw));
    return l_v2Right * l_v2Screen.x + l_v2Away * l_v2Screen.y;
}

}  // namespace toms
