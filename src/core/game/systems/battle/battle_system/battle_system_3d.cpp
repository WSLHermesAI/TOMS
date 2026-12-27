// battle_system_3d.cpp -- game_combat_3d.cpp's code, part of cBattleSystem (see battle_system.h).
#include "battle_system.h"

#include "anim_player.h"
#include "attack_moment.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "field_keys.h"   // toms::field: every data field by its constant
#include "file_gate_state.h"
#include "game_content.h"
#include "game_settings.h"
#include "particle_fx.h"
#include "render_iface.h"
#include "resource_types.h"
#include "scene_view.h"
#include "stage.h"
#include "travel_state.h"

#include <json.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace {
glm::vec3 f_Vec3Of(const nlohmann::json& l_jA, const glm::vec3& l_v3Default) {
    if (!l_jA.is_array() || l_jA.size() < 3) return l_v3Default;
    return {l_jA[0].get<float>(), l_jA[1].get<float>(), l_jA[2].get<float>()};
}
}  // namespace

int toms::cBattleSystem::f_BattleFloorNumber() const {
    const std::string& l_strHere = m_oTravel.m_strCurFloorId.empty() ? m_strCurStage : m_oTravel.m_strCurFloorId;
    std::string l_strDigits;
    for (char l_cC : l_strHere) if (l_cC >= '0' && l_cC <= '9') l_strDigits += l_cC;
    return l_strDigits.empty() || l_strDigits.size() > 6 ? 1 : std::stoi(l_strDigits);
}

const nlohmann::json* toms::cBattleSystem::f_Battle3DStage() const {
    if (m_oGate.m_bOn) return nullptr;   // its files still on their way: the host must not try it (a failure is not tried again)
    const bool l_bShown = m_oCs.m_bActive || m_oCs.m_bWon || m_oCs.m_iResultPauseMs > 0;
    return m_oBView.m_bBattle3DAllowed && m_oSettings.m_iBattle3D != 2 && l_bShown && m_oBView.m_jBattle3DStage.is_object() ? &m_oBView.m_jBattle3DStage : nullptr;
}

nlohmann::json toms::cBattleSystem::f_Battle3DStageForFloor() const {
    if (m_oGate.m_bOn) return nullptr;
    if (!m_oBView.m_bBattle3DAllowed || m_oSettings.m_iBattle3D == 2) return nullptr;   // (Settings > 3D battle: off)
    const nlohmann::json* l_pPlace = m_oPlaces.f_Pick(m_oSt.m_strTheme, f_BattleFloorNumber(), std::string());
    return l_pPlace ? *l_pPlace : nlohmann::json();
}

toms::sBattle3DCamera toms::cBattleSystem::f_Battle3DCamera(const glm::vec2& l_v2Device, const glm::vec4& l_v4Canvas) const {
    sBattle3DCamera l_oC;
    const nlohmann::json l_jCam = m_oBView.m_jBattle3DStage.is_object() ? m_oBView.m_jBattle3DStage.value(toms::field::g_pszCamera, nlohmann::json::object()) : nlohmann::json::object();
    l_oC.m_v3Eye = f_Vec3Of(l_jCam.value(toms::field::g_pszEye, nlohmann::json()), l_oC.m_v3Eye);
    l_oC.m_v3Look = f_Vec3Of(l_jCam.value(toms::field::g_pszLook, nlohmann::json()), l_oC.m_v3Look);
    l_oC.m_v3Eye += m_oBView.m_v3BattleTravel;    // a boss sequence: the shot moved on with everyone (game_gauntlet.cpp)
    l_oC.m_v3Look += m_oBView.m_v3BattleTravel;
    l_oC.m_fFovYDeg = l_jCam.value(toms::field::g_pszFov, 45.0f);
    // The shot (made for a 4:3 screen) must fit the design canvas, where the fighters are drawn, across and up and
    // down: the canvas may be narrower than the screen (a tall window) or only part of it (letterboxed).
    const float l_fMade = l_jCam.value(toms::field::g_pszAspect, 4.0f / 3.0f);
    if (l_v2Device.y > 0.0f && l_v4Canvas.z > 0.0f && l_v4Canvas.w > 0.0f) {
        const float l_fTanMade = std::tan(glm::radians(l_oC.m_fFovYDeg) * 0.5f);
        const float l_fTan = std::max({l_fTanMade, l_fTanMade * l_fMade * l_v2Device.y / l_v4Canvas.z, l_fTanMade * l_v2Device.y / l_v4Canvas.w});
        l_oC.m_fFovYDeg = std::min(110.0f, glm::degrees(2.0f * std::atan(l_fTan)));
    }
    // breathing: a slow sway of a few centimetres, so the picture lives (21 §4.2)
    const float l_fT = (float)m_oBView.m_iBattle3DTimeMs / 1000.0f, l_fAmp = l_jCam.value(toms::field::g_pszBreathe, 0.04f);
    const glm::vec3 l_v3Sway(std::sin(l_fT * 0.37f) * l_fAmp, std::sin(l_fT * 0.53f + 1.0f) * l_fAmp * 0.6f, std::sin(l_fT * 0.29f + 2.0f) * l_fAmp * 0.5f);
    l_oC.m_v3Eye += l_v3Sway;
    const glm::vec3 l_v3WideEye = l_oC.m_v3Eye;
    // the hero shoots: from behind him (docs/gameplay/41 §5; battle_shots.h). Everything below goes on top of it
    const float l_fTanUp = std::tan(glm::radians(l_oC.m_fFovYDeg) * 0.5f) / std::max(1.0f, l_v2Device.y);
    f_ApplyCloseup(l_oC, glm::vec2(l_v4Canvas.z, l_v4Canvas.w) * l_fTanUp);   // close on the monster picked or attacking
    f_ApplyShot(l_oC, glm::vec2(l_v4Canvas.z, l_v4Canvas.w) * l_fTanUp, l_v3Sway);
    auto l_fnMiddle = [&](int l_iWho) { return f_FighterGround(l_iWho) + glm::vec3(0.0f, f_Battle3DHeight(l_iWho) * 0.55f, 0.0f); };
    // a close-up (a special move's "camera" block, the first danger's intro): a push in on its fighter, eased in and out;
    // "orbit": also part of a circle round it and back
    // (a plain push in on the hero, from behind him, would only hide the monster: the shot stays)
    const bool l_bHeroFromBehind = m_oCs.m_iCamOn < 0 && m_oCs.m_strCamMove.empty() && m_oShots.f_Weight(false) > 0.0f;
    if (m_oCs.m_iCamMs > 0 && m_oCs.m_fCamZoom > 1.0f && !l_bHeroFromBehind) {
        const float l_fIn = std::min(1.0f, (float)(m_oCs.m_iCamMsMax - m_oCs.m_iCamMs) / 250.0f), l_fOut = std::min(1.0f, (float)m_oCs.m_iCamMs / 350.0f);
        const float l_fK0 = std::min(l_fIn, l_fOut), l_fK = l_fK0 * l_fK0 * (3.0f - 2.0f * l_fK0);
        const glm::vec3 l_v3Target = l_fnMiddle(m_oCs.m_iCamOn);
        glm::vec3 l_v3Arm = l_oC.m_v3Eye - l_v3Target;
        if (m_oCs.m_strCamMove == "low") {   // a monster's special attack coming (21 §4.2): low and close, looking up at it
            const nlohmann::json l_jD = l_jCam.value(toms::field::g_pszDanger, nlohmann::json::object());
            const glm::vec3 l_v3Feet = f_FighterGround(m_oCs.m_iCamOn);
            const float l_fH = f_Battle3DHeight(m_oCs.m_iCamOn);
            const float l_fP = 1.0f - (float)m_oCs.m_iCamMs / (float)std::max(1, m_oCs.m_iCamMsMax);
            glm::vec3 l_v3Dir(l_v3WideEye.x - l_v3Feet.x, 0.0f, l_v3WideEye.z - l_v3Feet.z);
            const float l_fFar = std::max(0.5f, glm::length(l_v3Dir));
            l_v3Dir /= l_fFar;
            const float l_fA = glm::radians(m_oCs.m_fCamDeg) * l_fP;   // a slow swing to the side while it holds: the depth shows
            l_v3Dir = glm::vec3(l_v3Dir.x * std::cos(l_fA) + l_v3Dir.z * std::sin(l_fA), 0.0f, -l_v3Dir.x * std::sin(l_fA) + l_v3Dir.z * std::cos(l_fA));
            const glm::vec3 l_v3LowEye = l_v3Feet + l_v3Dir * (l_fFar / std::max(1.0f, m_oCs.m_fCamZoom)) + glm::vec3(0.0f, l_jD.value(toms::field::g_pszHeight, 0.35f), 0.0f);
            const glm::vec3 l_v3LowLook = l_v3Feet + glm::vec3(0.0f, l_fH * l_jD.value(toms::field::g_pszLookAt, 0.75f), 0.0f);
            l_oC.m_v3Eye = glm::mix(l_oC.m_v3Eye, l_v3LowEye, l_fK);
            l_oC.m_v3Look = glm::mix(l_oC.m_v3Look, l_v3LowLook, l_fK);
            l_oC.m_fFovYDeg += l_fK * l_jD.value(toms::field::g_pszFovAdd, 6.0f);   // a little wider: what is near grows more
            l_v3Arm = glm::vec3(0.0f);
        }
        if (m_oCs.m_strCamMove == "orbit") {
            const float l_fP = 1.0f - (float)m_oCs.m_iCamMs / (float)std::max(1, m_oCs.m_iCamMsMax);
            const float l_fA = glm::radians(m_oCs.m_fCamDeg) * std::sin(l_fP * 3.14159265f);
            l_v3Arm = glm::vec3(l_v3Arm.x * std::cos(l_fA) + l_v3Arm.z * std::sin(l_fA), l_v3Arm.y, -l_v3Arm.x * std::sin(l_fA) + l_v3Arm.z * std::cos(l_fA));
        }
        // "behind" (an ultimate fired: the owner, 2026-11-22): from behind the hero, over his shoulder, looking past him at
        // the monster -- the shot goes where he looks. "rain": from there the camera cranes up and looks down on the monster
        // (a meteor shower falling on it), eased back down as it ends. "deg": the shoulder's side offset in degrees.
        if ((m_oCs.m_strCamMove == "behind" || m_oCs.m_strCamMove == "rain") && !m_oCs.m_vFoes.empty()) {
            const nlohmann::json l_jB = l_jCam.value(toms::field::g_pszBehind, nlohmann::json::object());
            const int l_iFoe = std::clamp(m_oCs.m_iTarget, 0, (int)m_oCs.m_vFoes.size() - 1);
            const glm::vec3 l_v3Hero = f_Battle3DHeroFeet(), l_v3Foe = f_Battle3DMark(l_iFoe);
            glm::vec3 l_v3Back(l_v3Hero.x - l_v3Foe.x, 0.0f, l_v3Hero.z - l_v3Foe.z);   // from the monster through the hero
            l_v3Back = glm::length(l_v3Back) > 1e-3f ? glm::normalize(l_v3Back) : glm::vec3(0.0f, 0.0f, 1.0f);
            const float l_fSide = glm::radians(m_oCs.m_fCamDeg != 0.0f ? m_oCs.m_fCamDeg : l_jB.value(toms::field::g_pszDeg, 26.0f));
            l_v3Back = glm::vec3(l_v3Back.x * std::cos(l_fSide) + l_v3Back.z * std::sin(l_fSide), 0.0f, -l_v3Back.x * std::sin(l_fSide) + l_v3Back.z * std::cos(l_fSide));
            const float l_fHeroH = f_Battle3DHeight(-1), l_fFoeH = f_Battle3DHeight(l_iFoe);
            glm::vec3 l_v3NewEye = l_v3Hero + l_v3Back * l_jB.value(toms::field::g_pszDistance, 3.8f) + glm::vec3(0.0f, l_fHeroH * l_jB.value(toms::field::g_pszHeight, 1.2f), 0.0f);
            glm::vec3 l_v3NewLook = l_v3Foe + glm::vec3(0.0f, l_fFoeH * 0.55f, 0.0f);
            if (m_oCs.m_strCamMove == "rain") {   // up high behind the hero, looking down on the monster as it is struck
                const nlohmann::json l_jR = l_jCam.value(toms::field::g_pszRain, nlohmann::json::object());
                const float l_fP = 1.0f - (float)m_oCs.m_iCamMs / (float)std::max(1, m_oCs.m_iCamMsMax);
                // behind him while the arrows go up (the first quarter), then up as they fall, holding there
                const float l_fQ = std::clamp((l_fP - l_jR.value(toms::field::g_pszHoldShare, 0.25f)) / std::max(0.05f, l_jR.value(toms::field::g_pszRiseShare, 0.35f)), 0.0f, 1.0f);
                const float l_fUp = l_fQ * l_fQ * (3.0f - 2.0f * l_fQ);
                l_v3NewEye += glm::vec3(0.0f, l_jR.value(toms::field::g_pszRise, 4.5f) * l_fUp, 0.0f) + l_v3Back * (l_jR.value(toms::field::g_pszBack, 1.2f) * l_fUp);
                l_v3NewLook = glm::mix(l_v3NewLook, l_v3Foe + glm::vec3(0.0f, l_fFoeH * 0.25f, 0.0f), l_fUp);
            }
            l_oC.m_v3Eye = glm::mix(l_oC.m_v3Eye, l_v3NewEye, l_fK);
            l_oC.m_v3Look = glm::mix(l_oC.m_v3Look, l_v3NewLook, l_fK);
        } else if (m_oCs.m_strCamMove != "low") {
            const float l_fNear = 1.0f / (1.0f + (m_oCs.m_fCamZoom - 1.0f) * l_fK);
            l_oC.m_v3Eye = glm::mix(l_oC.m_v3Eye, l_v3Target + l_v3Arm * l_fNear, l_fK);
            l_oC.m_v3Look = glm::mix(l_oC.m_v3Look, l_v3Target, l_fK);
        }
    }
    // slow motion (the last blow): a slow drift in toward the target
    if (m_oCs.m_iSlowMs > 0 && !m_oCs.m_vFoes.empty()) {
        const glm::vec3 l_v3Target = l_fnMiddle(std::clamp(m_oCs.m_iTarget, 0, (int)m_oCs.m_vFoes.size() - 1));
        const float l_fK = std::min(1.0f, (float)m_oCs.m_iSlowMs / 400.0f) * l_jCam.value(toms::field::g_pszSlowPush, 0.18f);
        l_oC.m_v3Eye = glm::mix(l_oC.m_v3Eye, l_v3Target, l_fK);
        l_oC.m_v3Look = glm::mix(l_oC.m_v3Look, l_v3Target, l_fK);
    }
    l_oC.m_fDim = std::min(1.0f, 0.45f * (float)m_oCs.m_iDimMs / 700.0f);   // as the 2D veil, but as the stage's light
    // clouds passing the moon: its light drifts between "min" and full (two slow waves, so it never repeats plainly)
    const nlohmann::json l_jClouds = m_oBView.m_jBattle3DStage.is_object() ? m_oBView.m_jBattle3DStage.value(toms::field::g_pszClouds, nlohmann::json::object()) : nlohmann::json::object();
    if (!l_jClouds.empty()) {
        const float l_fSpeed = l_jClouds.value(toms::field::g_pszSpeed, 0.08f), l_fMin = l_jClouds.value(toms::field::g_pszMin, 0.65f);
        const float l_fW = 0.5f + 0.32f * std::sin(l_fT * l_fSpeed * 6.2832f) + 0.18f * std::sin(l_fT * l_fSpeed * 15.1f + 1.3f);
        l_oC.m_fMoon = l_fMin + (1.0f - l_fMin) * glm::clamp(l_fW, 0.0f, 1.0f);
    }
    l_oC.m_fMoon *= m_oBossShow.f_Look().m_fMoon;   // a boss's second phase: the place darkens
    // a shake: the camera itself, fading out (the 2D one's pixels as centimetres: 8 px ~ 5 cm)
    if (m_oCs.m_iShakeMs > 0 && m_oCs.m_fShakePx > 0.0f) {
        const float l_fS = m_oCs.m_fShakePx * l_jCam.value(toms::field::g_pszShakeScale, 0.006f) * (float)m_oCs.m_iShakeMs / (float)std::max(1, m_oCs.m_iShakeMsMax);
        const float l_fMs = (float)m_oBView.m_iBattle3DTimeMs;
        const glm::vec3 l_v3D(std::sin(l_fMs * 0.091f) * l_fS, std::sin(l_fMs * 0.077f + 1.3f) * l_fS, std::sin(l_fMs * 0.063f + 2.1f) * l_fS * 0.5f);
        l_oC.m_v3Eye += l_v3D;
        l_oC.m_v3Look += l_v3D * 0.6f;
    }
    return l_oC;
}

glm::vec3 toms::cBattleSystem::f_Battle3DMark(int l_iWho) const {
    const nlohmann::json l_jMarks = m_oBView.m_jBattle3DStage.is_object() ? m_oBView.m_jBattle3DStage.value(toms::field::g_pszMarks, nlohmann::json::object()) : nlohmann::json::object();
    // (a boss sequence: everyone moved on to the next monster's place, m_oBView.m_v3BattleTravel)
    if (l_iWho < 0) return f_Vec3Of(l_jMarks.value(toms::field::g_pszHero, nlohmann::json()), glm::vec3(-1.2f, 0.0f, 2.0f)) + m_oBView.m_v3BattleTravel;
    // the monsters: their own marks for this many (monsters2, monsters3), else spread across from the one mark
    const int l_iCount = std::max(1, (int)m_oCs.m_vFoes.size());
    const nlohmann::json l_jMany = l_jMarks.value(toms::field::g_pszMonsters + std::to_string(l_iCount), nlohmann::json::array());
    if (l_iCount > 1 && l_jMany.is_array() && l_iWho < (int)l_jMany.size()) return f_Vec3Of(l_jMany[(size_t)l_iWho], glm::vec3(0.0f)) + m_oBView.m_v3TravelTo;
    const glm::vec3 l_v3One = f_Vec3Of(l_jMarks.value(toms::field::g_pszMonster, nlohmann::json()), glm::vec3(0.6f, 0.0f, -1.0f));
    // four (a boss's third round): closer together and moved off the hero ("spacingMany", "shiftMany")
    const float l_fGap = l_iCount >= 4 ? l_jMarks.value(toms::field::g_pszSpacingMany, 1.4f) : l_jMarks.value(toms::field::g_pszSpacing, 1.8f);
    const float l_fShift = l_iCount >= 4 ? l_jMarks.value(toms::field::g_pszShiftMany, 0.8f) : 0.0f;
    return l_v3One + glm::vec3(((float)l_iWho - (float)(l_iCount - 1) * 0.5f) * l_fGap + l_fShift, 0.0f, 0.0f) + m_oBView.m_v3TravelTo;   // (its own place: the hero travels to it)
}

float toms::cBattleSystem::f_Battle3DHeight(int l_iWho) const {
    const nlohmann::json l_jH = m_oBView.m_jBattle3DStage.is_object() ? m_oBView.m_jBattle3DStage.value(toms::field::g_pszHeights, nlohmann::json::object()) : nlohmann::json::object();
    if (l_iWho < 0) return l_jH.value(toms::field::g_pszHero, 1.8f);
    // Its body type (the owner, 2026-11-13: "5 body type values (1-5) ... the stronger monster should look bigger but some
    // special monster not"): enemies.json "body" picks battle.json "bodyScale" times the stage's monster height (the
    // thicketoad, body 3: 2 x 1.6 m). Without a body: the stage's monster or big height. "scale3d": a monster's own
    // factor on top. Its picture's size there, its shadow, its head's name and HP all follow.
    float l_fHeight = f_FoeIsBig(l_iWho) ? l_jH.value(toms::field::g_pszBig, 3.0f) : l_jH.value(toms::field::g_pszMonster, 1.6f);
    float l_fScale = 1.0f;
    if (l_iWho < (int)m_oCs.m_vFoes.size()) {
        const auto l_itT = m_oData.m_mapEnemyTpl.find(m_oCs.m_vFoes[(size_t)l_iWho].m_oEnemy.m_strId);
        if (l_itT != m_oData.m_mapEnemyTpl.end()) {
            const int l_iBody = l_itT->second.value(toms::field::g_pszBody, 0);
            if (l_iBody >= 1 && l_iBody <= 5) l_fHeight = l_jH.value(toms::field::g_pszMonster, 1.6f) * std::clamp(m_oTuning.m_jBodyScale.value(std::to_string(l_iBody), 1.0f), 0.1f, 10.0f);
            l_fScale = std::clamp(l_itT->second.value(toms::field::g_pszScale3d, 1.0f), 0.1f, 10.0f);
        }
    }
    return l_fHeight * l_fScale;
}

void toms::cBattleSystem::f_SetBattle3DView(bool l_bOn, const glm::mat4& l_mat4ViewProj, const glm::vec2& l_v2Device, const glm::vec4& l_v4DesignInDevice) {
    const bool l_bWas = m_oBView.m_bBattle3DOn;
    m_oBView.m_bBattle3DOn = l_bOn;
    if (!l_bOn) {
        if (l_bWas) {   // back to the layout's boxes
            m_oBView.m_v4PlayerBox = m_oBView.m_v4UiPlayerBox;
            for (int l_iI = 0; l_iI < toms::g_iMaxFoes; l_iI++) m_oBView.m_arrFoeBox[l_iI] = m_oBView.m_arrUiFoeBox[l_iI];
        }
        return;
    }
    m_oBView.m_mat4Battle3DViewProj = l_mat4ViewProj;
    m_oBView.m_v4Battle3DDesign = l_v4DesignInDevice;
    m_oBView.m_v2Battle3DDevice = l_v2Device;
    // His step between the cells is in the stage's own view's pixels: made metres as that view sees them, so he does not
    // slide over the ground when the camera moves (behind him, a close-up)
    if (m_oBView.m_fHeroStepPx <= 0.0f || (m_oCs.m_iCamMs <= 0 && m_oCs.m_iSlowMs <= 0 && m_oShots.f_Weight(false) <= 0.0f && m_oCloseup.f_Weight(false) <= 0.0f)) {
        bool l_bOk = false;
        float l_fPx = 0.0f;
        f_Battle3DToDesign(f_Battle3DMark(-1), l_bOk, &l_fPx);
        m_oBView.m_fHeroStepPx = l_bOk && l_fPx > 1.0f ? l_fPx : 0.0f;
        m_oBView.m_v3HeroStepRight = glm::normalize(glm::vec3(l_mat4ViewProj[0][0], 0.0f, l_mat4ViewProj[2][0]) + glm::vec3(1e-6f, 0.0f, 0.0f));
    }
    f_PlaceBattle3DBoxes();
}

// Each fighter's box from its mark: the feet and the head projected (device -> design pixels); the layout's box gives
// only the shape (width / height). FighterView draws the feet at the box's bottom centre.
void toms::cBattleSystem::f_PlaceBattle3DBoxes() {
    if (!m_pRen || m_oBView.m_v4Battle3DDesign.z <= 0.0f || m_oBView.m_v4Battle3DDesign.w <= 0.0f || m_oBView.m_v2Battle3DDevice.x <= 0.0f) return;
    const float l_fDw = (float)m_pRen->f_Width(), l_fDh = (float)m_pRen->f_Height();
    (void)l_fDw; (void)l_fDh;
    auto l_fnToDesign = [&](const glm::vec3& l_v3P, bool& l_bOk) { return f_Battle3DToDesign(l_v3P, l_bOk); };
    auto l_fnBox = [&](int l_iWho, const glm::vec4& l_v4Shape) {
        const glm::vec3 l_v3Feet = l_iWho < 0 ? f_Battle3DHeroFeet() : f_Battle3DMark(l_iWho);   // (where he stands now)
        // behind the camera or right at it (a low shot near the monster passes the hero): off the screen, not at the
        // layout's place
        if ((m_oBView.m_mat4Battle3DViewProj * glm::vec4(l_v3Feet + glm::vec3(0.0f, f_Battle3DHeight(l_iWho) * 0.5f, 0.0f), 1.0f)).w < 0.6f)
            return glm::vec4(-100000.0f, -100000.0f, 1.0f, 1.0f);
        bool l_bA = false, l_bB = false;
        const glm::vec2 l_v2Feet = l_fnToDesign(l_v3Feet, l_bA), l_v2Head = l_fnToDesign(l_v3Feet + glm::vec3(0.0f, f_Battle3DHeight(l_iWho), 0.0f), l_bB);
        if (!l_bA || !l_bB) return l_v4Shape;
        const float l_fH = std::max(4.0f, l_v2Feet.y - l_v2Head.y);
        const float l_fW = l_fH * (l_v4Shape.w > 0.0f ? l_v4Shape.z / l_v4Shape.w : 1.0f);
        return glm::vec4(l_v2Feet.x - l_fW * 0.5f, l_v2Feet.y - l_fH, l_fW, l_fH);
    };
    m_oBView.m_v4PlayerBox = l_fnBox(-1, m_oBView.m_v4UiPlayerBox);
    for (int l_iI = 0; l_iI < toms::g_iMaxFoes; l_iI++) m_oBView.m_arrFoeBox[l_iI] = l_fnBox(l_iI, m_oBView.m_arrUiFoeBox[l_iI]);
}

std::vector<glm::vec4> toms::cBattleSystem::f_Battle3DShadows() const {
    std::vector<glm::vec4> l_vOut;
    if (!m_oBView.m_jBattle3DStage.is_object()) return l_vOut;
    const bool l_bFocus = f_CellIntroOn() && m_oCs.m_iTravelMs <= 0 && !m_oCs.m_bCellsShown;   // the first danger's moment: only the monster (as drawn)
    if (!l_bFocus && f_BattleRigReady() && !m_oBView.m_strBattleRigState.empty())
        l_vOut.push_back(glm::vec4(f_HeroGround(), f_Battle3DHeight(-1) * 0.32f * (1.0f - 0.35f * m_oApproach.f_Up())));
    for (size_t l_nI = 0; l_nI < m_oBView.m_vFoeRigs.size() && l_nI < m_oCs.m_vFoes.size(); l_nI++)
        if (m_oBView.m_vFoeRigs[l_nI].m_upView && !m_oBView.m_vFoeRigs[l_nI].m_strState.empty())
            l_vOut.push_back(glm::vec4(f_Battle3DMark((int)l_nI), f_Battle3DHeight((int)l_nI) * 0.42f));
    return l_vOut;
}

glm::vec2 toms::cBattleSystem::f_Battle3DToDesign(const glm::vec3& l_v3P, bool& l_bOk, float* l_pPxPerMetre) const {
    l_bOk = false;
    if (!m_pRen || m_oBView.m_v4Battle3DDesign.z <= 0.0f || m_oBView.m_v4Battle3DDesign.w <= 0.0f || m_oBView.m_v2Battle3DDevice.x <= 0.0f) return glm::vec2(0.0f);
    const float l_fDw = (float)m_pRen->f_Width(), l_fDh = (float)m_pRen->f_Height();
    auto l_fnOne = [&](const glm::vec3& l_v3Q, bool& l_bIn) {
        const glm::vec4 l_v4C = m_oBView.m_mat4Battle3DViewProj * glm::vec4(l_v3Q, 1.0f);
        l_bIn = l_v4C.w > 1e-4f;
        const glm::vec2 l_v2Ndc = l_bIn ? glm::vec2(l_v4C.x, l_v4C.y) / l_v4C.w : glm::vec2(0.0f);
        // NDC -> device pixels (y down; the projection covers the whole backbuffer) -> the canvas's design pixels
        const glm::vec2 l_v2Dev((l_v2Ndc.x * 0.5f + 0.5f) * m_oBView.m_v2Battle3DDevice.x, (0.5f - l_v2Ndc.y * 0.5f) * m_oBView.m_v2Battle3DDevice.y);
        return glm::vec2((l_v2Dev.x - m_oBView.m_v4Battle3DDesign.x) / m_oBView.m_v4Battle3DDesign.z * l_fDw, (l_v2Dev.y - m_oBView.m_v4Battle3DDesign.y) / m_oBView.m_v4Battle3DDesign.w * l_fDh);
    };
    const glm::vec2 l_v2P = l_fnOne(l_v3P, l_bOk);
    if (l_pPxPerMetre) {
        bool l_bUp = false;
        const glm::vec2 l_v2Up = l_fnOne(l_v3P + glm::vec3(0.0f, 1.0f, 0.0f), l_bUp);
        *l_pPxPerMetre = l_bUp ? std::fabs(l_v2P.y - l_v2Up.y) : 0.0f;
    }
    return l_v2P;
}

// A hit, a spell, a monster's blow: the stage lit a moment where it lands (battle.json stage "flash": the colours for the
// player's blows on a monster and a monster's on the player, the intensity, range and time).
void toms::cBattleSystem::f_AddBattle3DFlash(int l_iWho, int l_iDelayMs) {
    if (!m_oBView.m_jBattle3DStage.is_object() || m_oSettings.m_bReduceEffects) return;
    const nlohmann::json l_jF = m_oBView.m_jBattle3DStage.value(toms::field::g_pszFlash, nlohmann::json::object());
    if (l_jF.value(toms::field::g_pszOff, false)) return;
    sBattle3DFlash l_oF;
    const int l_iAt = l_iWho < 0 ? -1 : std::min(l_iWho, std::max(0, (int)m_oCs.m_vFoes.size() - 1));
    // a little in front of the fighter, at its middle: the light falls on the ground around it and on the stage near it
    l_oF.m_v3Pos = f_FighterGround(l_iAt) + glm::vec3(0.0f, f_Battle3DHeight(l_iAt) * 0.55f, 0.5f);
    const nlohmann::json l_jC = l_jF.value(l_iAt < 0 ? "onHero" : "onMonster", nlohmann::json());
    l_oF.m_v3Color = l_jC.is_array() && l_jC.size() >= 3 ? glm::vec3(l_jC[0].get<float>(), l_jC[1].get<float>(), l_jC[2].get<float>())
                                                       : (l_iAt < 0 ? glm::vec3(1.0f, 0.45f, 0.35f) : glm::vec3(1.0f, 0.85f, 0.6f));
    l_oF.m_fIntensity = l_jF.value(toms::field::g_pszIntensity, 9.0f);
    l_oF.m_fRange = l_jF.value(toms::field::g_pszRange, 6.0f);
    l_oF.m_iDelayMs = std::max(0, l_iDelayMs);
    l_oF.m_iMs = l_oF.m_iMsMax = std::max(60, l_jF.value(toms::field::g_pszMs, 260));
    if (m_oBView.m_vBattle3DFlashes.size() >= 6) m_oBView.m_vBattle3DFlashes.erase(m_oBView.m_vBattle3DFlashes.begin());
    m_oBView.m_vBattle3DFlashes.push_back(l_oF);
}

std::vector<toms::sBattle3DLight> toms::cBattleSystem::f_Battle3DLights() const {
    std::vector<sBattle3DLight> l_vOut;
    if (!m_oBView.m_jBattle3DStage.is_object()) return l_vOut;
    const float l_fT = (float)m_oBView.m_iBattle3DTimeMs / 1000.0f;
    int l_iN = 0;
    for (const auto& l_jF : m_oBView.m_jBattle3DStage.value(toms::field::g_pszFires, nlohmann::json::array())) {
        sBattle3DLight l_oL;
        const nlohmann::json l_jAt = l_jF.value(toms::field::g_pszAt, nlohmann::json::array());
        if (l_jAt.is_array() && l_jAt.size() >= 3) l_oL.m_v3Pos = glm::vec3(l_jAt[0].get<float>(), l_jAt[1].get<float>(), l_jAt[2].get<float>());
        l_oL.m_v3Pos.y += l_jF.value(toms::field::g_pszLightHeight, 0.6f);
        const nlohmann::json l_jC = l_jF.value(toms::field::g_pszColor, nlohmann::json::array({1.0f, 0.55f, 0.22f}));
        l_oL.m_v3Color = glm::vec3(l_jC[0].get<float>(), l_jC[1].get<float>(), l_jC[2].get<float>());
        // a flame's flicker: a few unrelated waves (each fire its own) and a quick shiver on top
        const float l_fK = l_jF.value(toms::field::g_pszFlicker, 0.35f), l_fP = 1.7f * (float)l_iN++;
        const float l_fWave = 0.5f * std::sin(l_fT * 7.3f + l_fP) + 0.3f * std::sin(l_fT * 13.1f + 2.0f * l_fP) + 0.2f * std::sin(l_fT * 23.7f + 3.0f * l_fP);
        l_oL.m_fIntensity = l_jF.value(toms::field::g_pszIntensity, 7.0f) * (1.0f + l_fK * l_fWave);
        l_oL.m_fRange = l_jF.value(toms::field::g_pszRange, 7.0f);
        l_oL.m_v3Pos += glm::vec3(0.04f * std::sin(l_fT * 9.0f + l_fP), 0.05f * std::sin(l_fT * 11.0f + l_fP), 0.0f);   // the flame sways: so do its shadows
        l_vOut.push_back(l_oL);
    }
    if (const toms::sPhaseLook& l_oPh = m_oBossShow.f_Look(); l_oPh.m_bOn && glm::length(l_oPh.m_v3Glow) > 0.01f && !m_oCs.m_vFoes.empty() && !m_oCs.m_vFoes[0].f_Down()) {
        sBattle3DLight l_oL;   // ...and it glows, breathing
        l_oL.m_v3Pos = f_Battle3DMark(0) + glm::vec3(0.0f, f_Battle3DHeight(0) * 0.5f, 0.9f);
        l_oL.m_v3Color = l_oPh.m_v3Glow;
        l_oL.m_fIntensity = 16.0f + 5.0f * std::sin(l_fT * 4.2f);
        l_oL.m_fRange = 8.0f;
        l_vOut.push_back(l_oL);
    }
    for (const sBattle3DFlash& l_oF : m_oBView.m_vBattle3DFlashes) {
        if (l_oF.m_iDelayMs > 0 || l_oF.m_iMs <= 0) continue;
        const float l_fK = (float)l_oF.m_iMs / (float)l_oF.m_iMsMax;   // bright at once, fading
        sBattle3DLight l_oL;
        l_oL.m_v3Pos = l_oF.m_v3Pos;
        l_oL.m_v3Color = l_oF.m_v3Color;
        l_oL.m_fIntensity = l_oF.m_fIntensity * l_fK * l_fK;
        l_oL.m_fRange = l_oF.m_fRange;
        l_vOut.push_back(l_oL);
    }
    std::sort(l_vOut.begin(), l_vOut.end(), [](const sBattle3DLight& l_oA, const sBattle3DLight& l_oB) { return l_oA.m_fIntensity > l_oB.m_fIntensity; });
    return l_vOut;
}

// The fires' particles at their places (scaled by the distance: the effect is made at 100 px a metre), and the floor's
// ambient motes and fireflies (battle.json backdrops "fx") over the whole stage, as they were over the painted one.
void toms::cBattleSystem::f_DrawBattle3DStageFx() {
    if (!m_pRen || !m_spBattleFxFile) return;
    const nlohmann::json l_jFires = m_oBView.m_jBattle3DStage.is_object() ? m_oBView.m_jBattle3DStage.value(toms::field::g_pszFires, nlohmann::json::array()) : nlohmann::json::array();
    for (size_t l_nI = 0; l_nI < m_oBView.m_vStageFireFx.size() && l_nI < l_jFires.size(); l_nI++) {
        const nlohmann::json l_jAt = l_jFires[l_nI].value(toms::field::g_pszAt, nlohmann::json::array());
        if (!l_jAt.is_array() || l_jAt.size() < 3) continue;
        bool l_bOk = false;
        float l_fPx = 0.0f;
        if (f_Battle3DSpritesOn()) {   // in the scene at the fire (the effect is made at 100 px a metre), as it is (not lit)
            const glm::vec3 l_v3At(l_jAt[0].get<float>(), l_jAt[1].get<float>(), l_jAt[2].get<float>());
            const glm::mat4 l_mat4M = f_Battle3DSpriteMatrix(glm::vec2(0.0f), l_v3At, 0.01f);
            m_pRen->f_BeginWorld(&l_mat4M[0][0], false);
            m_oBView.m_vStageFireFx[l_nI].f_Draw(m_pRen, m_spBattleFxFile->f_Atlases(), toms::anim::f_Placement(0.0f, 0.0f, l_jFires[l_nI].value(toms::field::g_pszSize, 1.0f)), nullptr);
            m_pRen->f_EndWorld();
            continue;
        }
        const glm::vec2 l_v2At = f_Battle3DToDesign(glm::vec3(l_jAt[0].get<float>(), l_jAt[1].get<float>(), l_jAt[2].get<float>()), l_bOk, &l_fPx);
        if (!l_bOk || l_fPx <= 0.0f) continue;
        m_oBView.m_vStageFireFx[l_nI].f_Draw(m_pRen, m_spBattleFxFile->f_Atlases(), toms::anim::f_Placement(l_v2At.x, l_v2At.y, l_fPx / 100.0f * l_jFires[l_nI].value(toms::field::g_pszSize, 1.0f)), nullptr);
    }
    if (!m_oBView.m_vBackdropFx.empty()) {
        const float l_fW = (float)m_pRen->f_Width(), l_fH = (float)m_pRen->f_Height();
        const glm::mat3 l_mat3At = toms::anim::f_Placement(l_fW * 0.5f, l_fH * 0.5f, std::max(l_fW / m_oBView.m_fBackdropW, l_fH / m_oBView.m_fBackdropH));
        for (toms::fx::cEffectInstance& l_oFx : m_oBView.m_vBackdropFx) l_oFx.f_Draw(m_pRen, m_spBattleFxFile->f_Atlases(), l_mat3At, nullptr);
    }
}

// A monster's special attack coming (its danger cells light, docs/gameplay/19 §2.1): on a 3D stage the camera goes low
// and close, looking up at it, swinging a little to the side (the depth shows), with a rumble; it is back before the
// hit, so the cells can be read. The fight's first danger (the cells' intro) holds it for the intro; the later ones for
// battle.json stage camera "danger" "ms". Never with Reduce effects.
void toms::cBattleSystem::f_Battle3DDangerShot(int l_iFoe, bool l_bIntro) {
    if (!m_oBView.m_bBattle3DOn || m_oSettings.m_bReduceEffects || !m_oBView.m_jBattle3DStage.is_object()) return;
    const nlohmann::json l_jD = m_oBView.m_jBattle3DStage.value(toms::field::g_pszCamera, nlohmann::json::object()).value(toms::field::g_pszDanger, nlohmann::json::object());
    if (l_jD.value(toms::field::g_pszOff, false)) return;
    (void)l_iFoe; (void)l_bIntro;   // the danger: a rumble only; the close-up waits for the attack itself (f_StartFoeIntro, the owner 2026-11-27)
    const float l_fRumble = l_jD.value(toms::field::g_pszRumble, 6.0f);
    if (l_fRumble > 0.0f) {
        m_oCs.m_fShakePx = std::max(m_oCs.m_fShakePx, l_fRumble);
        m_oCs.m_iShakeMs = m_oCs.m_iShakeMsMax = std::max(m_oCs.m_iShakeMs, 380);
    }
}

bool toms::cBattleSystem::f_Battle3DSpritesOn() const {
    if (!m_oBView.m_bBattle3DOn || !m_pRen || !m_pRen->f_SupportsWorld() || !m_oBView.m_jBattle3DStage.is_object()) return false;
    return !m_oBView.m_jBattle3DStage.value(toms::field::g_pszSprites, nlohmann::json::object()).value(toms::field::g_pszOff, false);
}

glm::mat4 toms::cBattleSystem::f_Battle3DSpriteMatrix(const glm::vec2& l_v2Anchor, const glm::vec3& l_v3At, float l_fMetresPerPx) const {
    // the camera's right on the ground (the view-projection's first row: where the screen's x grows), the plane's normal
    // toward the camera, up is up: a pixel down the screen is a metre down the world
    glm::vec3 l_v3Right(m_oBView.m_mat4Battle3DViewProj[0][0], 0.0f, m_oBView.m_mat4Battle3DViewProj[2][0]);
    l_v3Right = glm::length(l_v3Right) > 1e-6f ? glm::normalize(l_v3Right) : glm::vec3(1.0f, 0.0f, 0.0f);
    const glm::vec3 l_v3Up(0.0f, 1.0f, 0.0f), l_v3Normal(-l_v3Right.z, 0.0f, l_v3Right.x);
    glm::mat4 l_mat4M(1.0f);
    l_mat4M[0] = glm::vec4(l_v3Right * l_fMetresPerPx, 0.0f);
    l_mat4M[1] = glm::vec4(-l_v3Up * l_fMetresPerPx, 0.0f);
    l_mat4M[2] = glm::vec4(l_v3Normal, 0.0f);
    l_mat4M[3] = glm::vec4(l_v3At - l_v3Right * (l_v2Anchor.x * l_fMetresPerPx) + l_v3Up * (l_v2Anchor.y * l_fMetresPerPx), 1.0f);
    return l_mat4M;
}

// The fighter's view draws into its layout box as on the 2D screen (the same pixels, clips and weapons); the world group
// stands that box on the fighter's feet, its height the fighter's height in metres. Whatever the clip draws outside the
// box (a raised arm, the bow, a lunge) is placed the same way: nothing is cut.
void toms::cBattleSystem::f_DrawBattle3DFighter(int l_iWho) {
    if (f_ActorOf(l_iWho)) { f_DrawActor(l_iWho); return; }   // a 3D one (battle_system_actors.cpp)
    // (the slot by plain values: MSVC 14.52's optimizer read std::min(std::max(l_iWho, 0), ...)'s reference from a stack
    // slot it never wrote, and a Release build crashed at the first 3D fight's monster, 2026-12-14)
    const int l_iSlot = l_iWho < 0 ? 0 : (l_iWho >= toms::g_iMaxFoes ? toms::g_iMaxFoes - 1 : l_iWho);
    glm::vec4 l_v4Box = l_iWho < 0 ? m_oBView.m_v4UiPlayerBox : m_oBView.m_arrUiFoeBox[l_iSlot];
    if (l_v4Box.z <= 1.0f || l_v4Box.w <= 1.0f) l_v4Box = glm::vec4(0.0f, 0.0f, 240.0f, 320.0f);   // (no layout yet: any shape)
    const glm::vec2 l_v2Feet(l_v4Box.x + l_v4Box.z * 0.5f, l_v4Box.y + l_v4Box.w);
    glm::vec3 l_v3Feet = l_iWho < 0 ? f_Battle3DHeroFeet() : f_Battle3DMark(l_iWho);
    float l_fTall = f_Battle3DHeight(l_iWho);
    if (l_iWho >= 0) {   // its attack beat's pose (docs/gameplay/27 §2.6): moved across the screen and up, stretched
        const glm::vec4 l_v4Pose = m_oAttackMoment.f_Pose(l_iWho);
        if (l_v4Pose.x != 0.0f || l_v4Pose.y != 0.0f) {
            bool l_bOk = false;
            float l_fPx = 0.0f;
            f_Battle3DToDesign(l_v3Feet, l_bOk, &l_fPx);
            if (l_bOk && l_fPx > 1.0f) {
                const glm::vec3 l_v3Right = glm::normalize(glm::vec3(m_oBView.m_mat4Battle3DViewProj[0][0], 0.0f, m_oBView.m_mat4Battle3DViewProj[2][0]) + glm::vec3(1e-6f, 0.0f, 0.0f));
                l_v3Feet += l_v3Right * (l_v4Pose.x / l_fPx) + glm::vec3(0.0f, -l_v4Pose.y / l_fPx, 0.0f);
            }
        }
        l_fTall *= l_v4Pose.w;
    }
    const glm::mat4 l_mat4M = f_Battle3DSpriteMatrix(l_v2Feet, l_v3Feet, l_fTall / l_v4Box.w);
    glm::mat4 l_mat4Draw = l_mat4M;
    if (l_iWho < 0 && m_oCs.m_iTravelMs > 0) {   // a boss's sequence: the hero runs on to the next monster (the owner, 2026-11-23)
        const nlohmann::json l_jRun = m_oTuning.m_jBattleJson.value(toms::field::g_pszGauntlet, nlohmann::json::object()).value(toms::field::g_pszRun, nlohmann::json::object());
        const float l_fT = (float)(m_oCs.m_iTravelMsMax - m_oCs.m_iTravelMs) / 1000.0f;
        const float l_fStride = l_jRun.value(toms::field::g_pszStridesPerS, 2.6f);
        const float l_fBob = std::fabs(std::sin(l_fT * l_fStride * 3.14159265f)) * l_jRun.value(toms::field::g_pszBounce, 0.09f);   // a bounce each step
        // leaning into the run: the picture's up tilted a little toward the way he goes (the monster's side of the screen)
        const float l_fLean = glm::radians(l_jRun.value(toms::field::g_pszLeanDeg, 9.0f));
        const glm::vec3 l_v3Feet = f_Battle3DHeroFeet();
        const glm::vec3 l_v3Normal = glm::normalize(glm::vec3(l_mat4M[2]));
        const glm::mat4 l_mat4Tilt = glm::rotate(glm::mat4(1.0f), -l_fLean, l_v3Normal);
        l_mat4Draw = glm::translate(glm::mat4(1.0f), l_v3Feet + glm::vec3(0.0f, l_fBob, 0.0f)) * l_mat4Tilt * glm::translate(glm::mat4(1.0f), -l_v3Feet) * l_mat4M;
        // a puff of dust at his feet each step
        const int l_iStepMs = (int)(1000.0f / std::max(0.5f, l_fStride));
        const int l_iNow = m_oCs.m_iTravelMsMax - m_oCs.m_iTravelMs;
        if (l_iNow / l_iStepMs != m_oBView.m_iRunPuffStep) {
            m_oBView.m_iRunPuffStep = l_iNow / l_iStepMs;
            bool l_bOk = false;
            const glm::vec2 l_v2At = f_Battle3DToDesign(l_v3Feet, l_bOk);
            if (l_bOk) f_PlayBattleFxAt(l_jRun.value(toms::field::g_pszDust, std::string("miss_puff")), l_v2At.x, l_v2At.y, false, 0, l_jRun.value(toms::field::g_pszDustScale, 0.6f));
        }
    }
    m_pRen->f_BeginWorld(&l_mat4Draw[0][0], true);
    if (l_iWho < 0) m_oBView.m_upPlayerView->f_Draw(m_pRen, l_v4Box);
    else m_oBView.m_vFoeRigs[(size_t)l_iWho].m_upView->f_Draw(m_pRen, l_v4Box);
    m_pRen->f_EndWorld();
    const float l_fDark = l_iWho >= 0 ? f_FoeDarkness(l_iWho) : 0.0f;
    if (l_fDark > 0.0f) {   // a boss before its banner: drawn again in black over itself, 10 cm nearer the camera (it sorts after the lit one), fading
        glm::mat4 l_mat4Over = l_mat4M;
        l_mat4Over[3] += glm::vec4(glm::normalize(glm::vec3(l_mat4M[2])) * 0.1f, 0.0f);
        const float l_arrBlack[4] = {0.0f, 0.0f, 0.0f, l_fDark};
        m_pRen->f_BeginWorld(&l_mat4Over[0][0], false);
        m_pRen->f_SetWorldTint(l_arrBlack);
        m_oBView.m_vFoeRigs[(size_t)l_iWho].m_upView->f_Draw(m_pRen, l_v4Box);
        m_pRen->f_EndWorld();
    }
}

// The hero's own spot: the mark, moved by its step between the cells (m_oBView.m_v2HeroShift, design pixels: made metres by the stage's own view, f_SetBattle3DView).
glm::vec3 toms::cBattleSystem::f_Battle3DHeroHome() const {
    glm::vec3 l_v3Feet = f_Battle3DMark(-1);
    if (m_oBView.m_fHeroStepPx <= 0.0f) return l_v3Feet;
    // across the screen: the camera's right on the ground; up the screen (y < 0): away from the camera
    const glm::vec3& l_v3Right = m_oBView.m_v3HeroStepRight;
    const glm::vec3 l_v3Away(l_v3Right.z, 0.0f, -l_v3Right.x);   // (the camera looks along it: right x up, turned)
    return l_v3Feet + l_v3Right * (m_oBView.m_v2HeroShift.x / m_oBView.m_fHeroStepPx) + l_v3Away * (-m_oBView.m_v2HeroShift.y / m_oBView.m_fHeroStepPx * 2.0f);
}
