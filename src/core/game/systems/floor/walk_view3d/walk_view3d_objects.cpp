// walk_view3d_objects.cpp -- the lights, and what stands on the floor: its things, doors, cages, the hero, part of cWalkView3D (walk_view3d.h).
#include "walk_view3d.h"

#include "actor_cast.h"

#include "anim_clip.h"
#include "battle_view_state.h"
#include "field_keys.h"
#include "fighter_view.h"
#include "floor_rules.h"
#include "fp_pad.h"
#include "game_art.h"
#include "game_content.h"
#include "game_helpers.h"
#include "game_names.h"
#include "gameplay_debug.h"
#include "hero_mover.h"
#include "map_objects.h"
#include "mini_map.h"
#include "owned_gear.h"
#include "perf.h"
#include "player.h"
#include "render_iface.h"
#include "scene_view.h"
#include "stage.h"
#include "stage_node.h"
#include "stair_links.h"
#include "view_cull.h"
#include "door_gate.h"
#include "walk_camera.h"
#include "walk_state.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

using namespace toms::game_detail;

std::vector<glm::vec4> toms::cWalkView3D::f_Walk3DShadows() const {
    std::vector<glm::vec4> l_vOut;
    const float l_fR = m_oData.m_jStage3D.is_object() ? m_oS3.m_fSpriteShadow : 0.0f;
    if (l_fR <= 0.0f) return l_vOut;
    auto l_fnDisc = [&](float l_fX, float l_fZ, float l_fSize) { l_vOut.push_back(glm::vec4(l_fX, f_SurfaceY(l_fX, l_fZ), l_fZ, l_fSize)); };   // (on a pool's water)
    if (!m_oWalk.m_bFirstPerson && m_oHero3D.f_On()) l_fnDisc(m_oHero3D.f_Feet().x, m_oHero3D.f_Feet().z, l_fR);
    else if (!m_oWalk.m_bFirstPerson) l_fnDisc(m_oPl.m_iX + 0.5f, m_oPl.m_iY + 0.55f, l_fR);
    else if (m_oGameplayDebug.f_ShowHero() && m_oWalk.m_fFpBackNow >= 0.8f) {   // (first person: where he is drawn)
        const float l_fYaw = glm::radians(m_oWalk.m_fFpYaw);
        l_fnDisc(m_oWalk.m_v2FpPos.x + std::sin(l_fYaw) * m_oGameplayDebug.f_Camera().m_fHeroAhead, m_oWalk.m_v2FpPos.y - std::cos(l_fYaw) * m_oGameplayDebug.f_Camera().m_fHeroAhead,
                 l_fR * std::max(0.3f, m_oGameplayDebug.f_Camera().m_fHeroHeight / 1.6f));
    }
    for (const sEntity& l_oE : m_oSt.m_vEntities) {
        if (l_oE.m_bConsumed) continue;
        const std::string l_strK = l_oE.m_strKind.substr(0, l_oE.m_strKind.find(':'));
        if (l_strK != "monster" && l_strK != "npc") continue;
        // in the fog: no disc for what cannot be seen (it would show where a monster stands)
        if (f_FogSight(l_oE.m_iX + l_oE.m_oFp.m_iW * 0.5f, l_oE.m_iY + l_oE.m_oFp.m_iH * 0.5f) <= 0.0f) continue;
        const glm::vec2 l_v2Off = m_oFloorRules.f_BehaviorDrawOffset((int)(&l_oE - m_oSt.m_vEntities.data()));   // a moving one: where it is drawn (docs/gameplay/31)
        l_fnDisc(l_oE.m_iX + l_v2Off.x + l_oE.m_oFp.m_iW * 0.5f, l_oE.m_iY + l_v2Off.y + l_oE.m_oFp.m_iH - 0.45f, l_fR * (float)l_oE.m_oFp.m_iW);
    }
    return l_vOut;
}

std::vector<toms::sBattle3DLight> toms::cWalkView3D::f_Walk3DLights() const {
    std::vector<sBattle3DLight> l_vOut;
    if (m_oS3.m_bStairLightsOff) return l_vOut;
    const float l_fWallH = f_Walk3DWallHeight();
    for (const toms::sStairLink& l_oS : m_oSt.m_vStairs) {
        if (l_oS.m_iX < 0) continue;
        sBattle3DLight l_oL;
        l_oL.m_v3Pos = glm::vec3(l_oS.m_iX + 0.5f, l_oS.m_bUp ? l_fWallH + 0.7f : -0.3f, l_oS.m_iY + 0.5f);
        l_oL.m_v3Color = l_oS.m_bUp ? m_oS3.m_v3StairUp : m_oS3.m_v3StairDown;
        l_oL.m_fIntensity = m_oS3.m_fStairLightIntensity * (m_oFloorRules.f_StairJustOpened(m_oSt.m_strId, l_oS) ? 1.6f : m_oFloorRules.f_StairLocked(l_oS) ? 0.5f : 1.0f);
        l_oL.m_fRange = m_oS3.m_fStairLightRange;
        l_vOut.push_back(l_oL);
    }
    const glm::vec3 l_v3Hero(m_oPl.m_iX + 0.5f, 0.0f, m_oPl.m_iY + 0.5f);
    std::sort(l_vOut.begin(), l_vOut.end(), [&](const sBattle3DLight& l_oA, const sBattle3DLight& l_oB) {
        return glm::length(glm::vec2(l_oA.m_v3Pos.x, l_oA.m_v3Pos.z) - glm::vec2(l_v3Hero.x, l_v3Hero.z)) <
               glm::length(glm::vec2(l_oB.m_v3Pos.x, l_oB.m_v3Pos.z) - glm::vec2(l_v3Hero.x, l_v3Hero.z));
    });
    return l_vOut;
}

float toms::cWalkView3D::f_Walk3DHeight(const std::string& l_strKind) const {
    if (m_oWalk.m_bFirstPerson) {   // the first-person view's own (its walls are taller)
        const auto l_itFp = m_oS3.m_mapFpHeights.find(l_strKind);
        if (l_itFp != m_oS3.m_mapFpHeights.end()) return l_itFp->second;
    }
    const auto l_itIt = m_oS3.m_mapHeights.find(l_strKind);
    return l_itIt != m_oS3.m_mapHeights.end() ? l_itIt->second : m_oS3.m_fHeightOther;
}

glm::mat4 toms::cWalkView3D::f_Walk3DSpriteMatrix(const glm::vec2& l_v2Anchor, const glm::vec3& l_v3At, float l_fMetresPerPx) const {
    // the camera's right on the ground, the way it looks along the ground (away), the sprite's up leaning back that much
    glm::vec3 l_v3Right(m_oWalk.m_mat4Walk3DViewProj[0][0], 0.0f, m_oWalk.m_mat4Walk3DViewProj[2][0]);
    l_v3Right = glm::length(l_v3Right) > 1e-6f ? glm::normalize(l_v3Right) : glm::vec3(1.0f, 0.0f, 0.0f);
    const glm::vec3 l_v3Away(l_v3Right.z, 0.0f, -l_v3Right.x);
    const float l_fLean = m_oWalk.m_bFirstPerson ? 0.0f   // (first person: upright, seen from their own height)
                                         : glm::radians(m_oS3.m_fSpriteLean);
    const glm::vec3 l_v3Up = glm::vec3(0.0f, std::cos(l_fLean), 0.0f) + l_v3Away * std::sin(l_fLean);
    const glm::vec3 l_v3Normal = -l_v3Away * std::cos(l_fLean) + glm::vec3(0.0f, std::sin(l_fLean), 0.0f);   // toward the camera
    glm::mat4 l_mat4M(1.0f);
    l_mat4M[0] = glm::vec4(l_v3Right * l_fMetresPerPx, 0.0f);
    l_mat4M[1] = glm::vec4(-l_v3Up * l_fMetresPerPx, 0.0f);
    l_mat4M[2] = glm::vec4(l_v3Normal, 0.0f);
    l_mat4M[3] = glm::vec4(l_v3At - l_v3Right * (l_v2Anchor.x * l_fMetresPerPx) + l_v3Up * (l_v2Anchor.y * l_fMetresPerPx), 1.0f);
    return l_mat4M;
}

// An object of the map (MapFloor::f_Render): drawn as in 2D into its rect on a map of m_fWalk3DTile pixels a tile, that
// rect standing on its bottom row's middle, its sprite the kind's height (a one-tile sprite; a bigger one in proportion).
bool toms::cWalkView3D::f_Walk3DBeginObject(const cMapObject& l_oO, const sMapView& l_oV) {
    const sMapRect l_oR = l_oO.f_Rect(l_oV);
    if (l_oR.m_fW <= 0.0f || l_oR.m_fH <= 0.0f || l_oV.m_fSSize <= 0.0f) return false;
    const sEntity* l_pE = l_oO.f_Entity();
    const std::string l_strKind = l_pE ? l_pE->m_strKind.substr(0, l_pE->m_strKind.find(':')) : std::string("player");
    const float l_fMpp = f_Walk3DHeight(l_strKind) / l_oV.m_fSSize;
    const glm::vec2 l_v2Feet(l_oR.m_fX + l_oR.m_fW * 0.5f, l_oR.m_fY + l_oR.m_fH);
    glm::vec3 l_v3At(l_v2Feet.x / l_oV.m_fTs, 0.0f, (l_v2Feet.y + l_oV.m_fInset) / l_oV.m_fTs - 0.45f);
    l_v3At.y = f_GroundY(l_v3At.x, l_v3At.z);   // in a pool, on a raised tile (docs/gameplay/44)
    // left out when the camera or the fog cannot show it (docs/gameplay/24 §8): its box round the feet, as wide as the
    // sprite and its lean back, as tall as it, with half a metre more for what it draws beyond its rect (a bubble, a hit)
    const float l_fW = l_oR.m_fW * l_fMpp, l_fH = l_oR.m_fH * l_fMpp;
    const float l_fLean = m_oWalk.m_bFirstPerson ? 0.0f : l_fH * std::sin(glm::radians(m_oS3.m_fSpriteLean));
    const float l_fHalf = l_fW * 0.5f + l_fLean + 0.5f;
    const bool l_bDoor = l_strKind == toms::field::g_pszDoor;
    if (!f_Walk3DWorthDrawing(glm::vec3(l_v3At.x - l_fHalf, l_v3At.y, l_v3At.z - l_fHalf), glm::vec3(l_v3At.x + l_fHalf, l_v3At.y + l_fH + 0.5f, l_v3At.z + l_fHalf),
                              !l_bDoor && l_pE != nullptr))
        return false;
    glm::mat4 l_mat4M = f_Walk3DSpriteMatrix(l_v2Feet, l_v3At, l_fMpp);
    const bool l_bGate = l_pE && m_oSt.f_EightWay() && l_pE->m_strKind.rfind(toms::key_prefix::g_pszGate, 0) == 0;
    if (l_bGate) {   // a turned floor: across its passage, as high as the walls (a picture facing the screen would lie askew in it)
        const bool l_bAlongX = m_oSt.f_At(l_pE->m_iX - 1, l_pE->m_iY) == '#' && m_oSt.f_At(l_pE->m_iX + 1, l_pE->m_iY) == '#';
        const glm::vec3 l_v3Axis = l_bAlongX ? glm::vec3(1.0f, 0.0f, 0.0f) : glm::vec3(0.0f, 0.0f, 1.0f);   // (both go to the screen's right: cameraYaw 0..90)
        const float l_fWide = 1.2f;   // (metres: its sides stand in the smooth walls)
        l_mat4M = glm::mat4(1.0f);
        l_mat4M[0] = glm::vec4(l_v3Axis * l_fWide / l_oR.m_fW, 0.0f);
        l_mat4M[1] = glm::vec4(0.0f, -f_Walk3DWallHeight() / l_oR.m_fH, 0.0f, 0.0f);
        l_mat4M[2] = glm::vec4(l_bAlongX ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(-1.0f, 0.0f, 0.0f), 0.0f);
        l_mat4M[3] = glm::vec4(glm::vec3(l_pE->m_iX + 0.5f, f_Walk3DWallHeight(), l_pE->m_iY + 0.5f) - l_v3Axis * l_fWide * (0.5f + l_oR.m_fX / l_oR.m_fW), 1.0f);
        l_mat4M[3].y += f_Walk3DWallHeight() * l_oR.m_fY / l_oR.m_fH;
    }
    m_pRen->f_BeginWorld(&l_mat4M[0][0], true);
    // in the fog (docs/gameplay/28): a door stays where it was seen; a monster, a person, a thing only while in sight
    m_pRen->f_SetWorldFog(l_bDoor || l_bGate ? 0 : 1);
    return true;
}

bool toms::cWalkView3D::f_Walk3DWorthDrawing(const glm::vec3& l_v3Min, const glm::vec3& l_v3Max, bool l_bOnlyInSight) {
    bool l_bDraw = true;
    if (m_oS3.m_bCullView && !toms::f_BoxInView(m_oWalk.m_mat4Walk3DViewProj, l_v3Min, l_v3Max)) l_bDraw = false;
    // past the fog: the shader's sight is 0 from the faded-out radius on (+0.75: the cheap fog takes a tile's middle)
    else if (m_oS3.m_bCullFog && l_bOnlyInSight && f_FogOn() &&
             toms::f_RectBeyondFog(m_oWalk.m_v2FogCenter, std::max(m_oGameplayDebug.f_Fog().m_fFade, m_oGameplayDebug.f_Fog().m_fClear) + 0.75f, l_v3Min.x, l_v3Min.z, l_v3Max.x, l_v3Max.z))
        l_bDraw = false;
    toms::perf::f_Count(l_bDraw ? toms::perf::counter::g_pszWalk3DDrawn : toms::perf::counter::g_pszWalk3DCulled, 1);
    return l_bDraw;
}

void toms::cWalkView3D::f_Walk3DEndObject() { m_pRen->f_EndWorld(); }

// A cage: its tiles' box with iron bars on its four sides and rails at the top and the bottom, a little taller than a
// villager; a padlock on its south side. Just opened: the bars rise and fade (1.2 s).
void toms::cWalkView3D::f_DrawWalk3DCages() {
    std::map<std::string, glm::ivec4> l_mapBox;   // npc -> x0, y0, x1, y1
    std::map<std::string, bool> l_mapShut;
    for (const sEntity& l_oE : m_oSt.m_vEntities) {
        if (l_oE.m_strKind.rfind(toms::key_prefix::g_pszCage, 0) != 0) continue;
        const std::string l_strNpc = l_oE.m_strKind.substr(std::string(toms::key_prefix::g_pszCage).size());
        auto l_itB = l_mapBox.find(l_strNpc);
        if (l_itB == l_mapBox.end()) l_mapBox[l_strNpc] = glm::ivec4(l_oE.m_iX, l_oE.m_iY, l_oE.m_iX, l_oE.m_iY);
        else l_itB->second = glm::ivec4(std::min(l_itB->second.x, l_oE.m_iX), std::min(l_itB->second.y, l_oE.m_iY),
                                         std::max(l_itB->second.z, l_oE.m_iX), std::max(l_itB->second.w, l_oE.m_iY));
        l_mapShut[l_strNpc] = l_mapShut[l_strNpc] || !l_oE.m_bConsumed;
    }
    const float l_fH = std::max(f_Walk3DHeight(toms::field::g_pszNpc) * 1.1f, 0.9f);
    for (const auto& [l_strNpc, l_v4B] : l_mapBox) {
        float l_fLift = 0.0f, l_fAlpha = 1.0f;
        if (!l_mapShut[l_strNpc]) {   // open: only while its bars are rising away
            const auto l_itL = m_oWalk.m_mapCageLift.find(l_strNpc);
            const float l_fT = l_itL == m_oWalk.m_mapCageLift.end() ? 1.0f : (float)((m_oWalk.m_dIdleClockMs - l_itL->second) / 1200.0);
            if (l_fT >= 1.0f) continue;
            l_fLift = l_fT * l_fT * l_fH * 1.5f;
            l_fAlpha = 1.0f - l_fT;
        }
        const float l_fIn = 0.06f;
        const glm::vec3 l_v3Min(l_v4B.x + l_fIn, 0.0f, l_v4B.y + l_fIn), l_v3Max(l_v4B.z + 1.0f - l_fIn, 0.0f, l_v4B.w + 1.0f - l_fIn);
        if (!f_Walk3DWorthDrawing(l_v3Min, glm::vec3(l_v3Max.x, l_fH + l_fLift + 0.1f, l_v3Max.z), false)) continue;   // (docs/gameplay/24 §8)
        // the four sides: a start corner and the way along it (south side first: the padlock)
        const glm::vec3 l_arrStart[4] = {glm::vec3(l_v3Min.x, 0, l_v3Max.z), glm::vec3(l_v3Max.x, 0, l_v3Min.z), glm::vec3(l_v3Min.x, 0, l_v3Min.z), glm::vec3(l_v3Max.x, 0, l_v3Max.z)};
        const glm::vec3 l_arrEnd[4]   = {glm::vec3(l_v3Max.x, 0, l_v3Max.z), glm::vec3(l_v3Min.x, 0, l_v3Min.z), glm::vec3(l_v3Min.x, 0, l_v3Max.z), glm::vec3(l_v3Max.x, 0, l_v3Min.z)};
        for (int l_iS = 0; l_iS < 4; l_iS++) {
            const glm::vec3 l_v3Run = l_arrEnd[l_iS] - l_arrStart[l_iS];
            const float l_fLen = glm::length(l_v3Run);
            const glm::vec3 l_v3Dir = l_v3Run / std::max(1e-4f, l_fLen);
            for (int l_iFace = 0; l_iFace < 2; l_iFace++) {   // both faces
                const float l_fF = l_iFace == 0 ? 1.0f : -1.0f;
                const glm::vec3 l_v3Origin = (l_iFace == 0 ? l_arrStart[l_iS] : l_arrEnd[l_iS]) + glm::vec3(0.0f, l_fH + l_fLift, 0.0f);
                glm::mat4 l_mat4M(1.0f);   // local x: metres along the side, y: metres down
                l_mat4M[0] = glm::vec4(l_v3Dir * l_fF, 0.0f);
                l_mat4M[1] = glm::vec4(0.0f, -1.0f, 0.0f, 0.0f);
                l_mat4M[2] = glm::vec4(glm::cross(l_v3Dir * l_fF, glm::vec3(0.0f, 1.0f, 0.0f)), 0.0f);
                l_mat4M[3] = glm::vec4(l_v3Origin, 1.0f);
                m_pRen->f_BeginWorld(&l_mat4M[0][0], false);
                auto l_fnBar = [&](float l_fX, float l_fY, float l_fW, float l_fBh, float l_fR, float l_fG, float l_fB) {
                    sQuad l_oQ; l_oQ.m_arrRect[0] = l_fX; l_oQ.m_arrRect[1] = l_fY; l_oQ.m_arrRect[2] = l_fW; l_oQ.m_arrRect[3] = l_fBh;
                    l_oQ.m_arrUv[0] = 0; l_oQ.m_arrUv[1] = 0; l_oQ.m_arrUv[2] = 1; l_oQ.m_arrUv[3] = 1; l_oQ.m_bSolid = true;
                    l_oQ.m_arrTint[0] = l_fR; l_oQ.m_arrTint[1] = l_fG; l_oQ.m_arrTint[2] = l_fB; l_oQ.m_arrTint[3] = l_fAlpha;
                    m_pRen->f_DrawSprite(l_oQ);
                };
                const int l_iBars = std::max(2, (int)std::round(l_fLen / 0.17f));
                for (int l_iK = 0; l_iK <= l_iBars; l_iK++)   // the bars (dark iron)
                    l_fnBar(l_fLen * l_iK / l_iBars - 0.025f, 0.0f, 0.05f, l_fH, 0.020f, 0.018f, 0.016f);
                l_fnBar(-0.03f, 0.0f, l_fLen + 0.06f, 0.07f, 0.035f, 0.030f, 0.025f);          // the top rail
                l_fnBar(-0.03f, l_fH - 0.10f, l_fLen + 0.06f, 0.07f, 0.035f, 0.030f, 0.025f);  // the bottom rail
                l_fnBar(-0.03f, l_fH * 0.45f, l_fLen + 0.06f, 0.05f, 0.035f, 0.030f, 0.025f);  // the middle rail
                if (l_iS == 0) {   // the padlock, in the middle of the south side
                    const float l_fMid = l_iFace == 0 ? l_fLen * 0.5f : l_fLen * 0.5f;
                    l_fnBar(l_fMid - 0.09f, l_fH * 0.40f, 0.18f, 0.16f, 0.60f, 0.42f, 0.08f);
                    l_fnBar(l_fMid - 0.02f, l_fH * 0.45f, 0.04f, 0.06f, 0.05f, 0.04f, 0.02f);
                }
                m_pRen->f_EndWorld();
            }
        }
    }
}

void toms::cWalkView3D::f_DrawWalk3DDoors(const sMapView& l_oV) {
    static const float l_arrWhite[4] = {1, 1, 1, 1};
    const float l_fH = f_Walk3DWallHeight();
    const float l_fTs = l_oV.m_fTs;
    auto l_fnBlocks = [&](int l_iX, int l_iY) {
        const char l_cN = m_oSt.f_At(l_iX, l_iY);
        return l_cN == '#' || cFloorRules::f_IsDoorCell(l_cN);
    };
    for (int l_iY = 0; l_iY < m_oSt.m_iHeight; l_iY++) for (int l_iX = 0; l_iX < m_oSt.m_iWidth; l_iX++) {
        const char l_cC = m_oSt.f_At(l_iX, l_iY);
        if (!cFloorRules::f_IsDoorCell(l_cC)) continue;
        const sDoorGate l_oGate = f_DoorGateAt(m_oSt, l_iX, l_iY);   // one door as wide as its gate (door_gate.h), drawn at its first tile
        if (l_oGate.m_iX != l_iX || l_oGate.m_iY != l_iY) continue;
        const float l_fWide = (float)l_oGate.m_iLength;
        if (!f_Walk3DWorthDrawing(glm::vec3((float)l_iX, 0.0f, (float)l_iY), glm::vec3(l_iX + (l_oGate.m_bAlongX ? l_fWide : 1.0f), l_fH, l_iY + (l_oGate.m_bAlongX ? 1.0f : l_fWide)), false)) continue;   // (§8)
        const bool l_bAlongX = l_oGate.m_iLength > 1 ? l_oGate.m_bAlongX : l_fnBlocks(l_iX - 1, l_iY) || l_fnBlocks(l_iX + 1, l_iY) || !(l_fnBlocks(l_iX, l_iY - 1) || l_fnBlocks(l_iX, l_iY + 1));
        const glm::vec3 l_v3Axis = l_bAlongX ? glm::vec3(1.0f, 0.0f, 0.0f) : glm::vec3(0.0f, 0.0f, 1.0f);
        const glm::vec3 l_v3Normal = l_bAlongX ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(1.0f, 0.0f, 0.0f);
        const glm::vec3 l_v3Mid = glm::vec3(l_iX + 0.5f, 0.0f, l_iY + 0.5f) + l_v3Axis * ((l_fWide - 1.0f) * 0.5f);
        const int l_iLayer = m_oArt.f_SpriteLayer(f_CellSprite(l_cC));
        for (int l_iSide = 0; l_iSide < 2; l_iSide++) {   // both faces: the picture reads the right way from each side
            const float l_fS = l_iSide == 0 ? 1.0f : -1.0f;
            glm::mat4 l_mat4M(1.0f);
            l_mat4M[0] = glm::vec4(l_v3Axis * (l_fS * l_fWide / l_fTs), 0.0f);
            l_mat4M[1] = glm::vec4(0.0f, -l_fH / l_fTs, 0.0f, 0.0f);
            l_mat4M[2] = glm::vec4(l_v3Normal * l_fS, 0.0f);
            l_mat4M[3] = glm::vec4(l_v3Mid - l_v3Axis * (0.5f * l_fWide * l_fS) + glm::vec3(0.0f, l_fH, 0.0f) + l_v3Normal * (0.01f * l_fS), 1.0f);
            m_pRen->f_BeginWorld(&l_mat4M[0][0], true);
            m_pRen->f_SetWorldFog(0);
            m_pRen->f_DrawSprite(m_oArt.f_SpriteQuad(0.0f, 0.0f, l_fTs, l_fTs, l_iLayer, l_arrWhite));
            m_pRen->f_EndWorld();
        }
    }
}

void toms::cWalkView3D::f_DrawWalk3D() {
    sMapView l_oV;
    l_oV.m_fTs = m_fWalk3DTile;
    l_oV.m_fInset = l_oV.m_fTs / 6.0f;
    l_oV.m_fSSize = l_oV.m_fTs - 2.0f * l_oV.m_fInset;
    // the marks lying on the ground, a little above it: a map pixel is 1 / tile metres, its x the world's x, its y the z
    glm::mat4 l_mat4Ground(1.0f);
    l_mat4Ground[0] = glm::vec4(1.0f / l_oV.m_fTs, 0.0f, 0.0f, 0.0f);
    l_mat4Ground[1] = glm::vec4(0.0f, 0.0f, 1.0f / l_oV.m_fTs, 0.0f);
    l_mat4Ground[2] = glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);   // facing up
    l_mat4Ground[3] = glm::vec4(0.0f, 0.015f, 0.0f, 1.0f);
    m_pRen->f_BeginWorld(&l_mat4Ground[0][0], true);
    f_DrawGroundMarks(l_oV);
    m_pRen->f_EndWorld();
    if (m_oMover.f_TargetX() >= 0) {   // where he is walking to: a plate on that tile, as high as it is
        l_mat4Ground[3].y += f_SurfaceY(m_oMover.f_TargetX() + 0.5f, m_oMover.f_TargetY() + 0.5f);
        m_pRen->f_BeginWorld(&l_mat4Ground[0][0], true);
        m_oMover.f_DrawTarget(m_pRen, l_oV.m_fOx, l_oV.m_fOy, l_oV.m_fTs);
        m_pRen->f_EndWorld();
    }
    f_DrawScenery();           // the boxes, the nooks' figures (docs/gameplay/44)
    f_DrawWalk3DDoors(l_oV);   // the key doors standing across their way (not lying on the ground; the owner, 2026-12-02)
    f_DrawWalk3DCages();       // a villager's cage: iron bars (docs/gameplay/30 §2)
    m_oFloor.f_Render(l_oV);   // each object in its own standing group (f_Walk3DBeginObject)
    // each stair's sign (a padlock, or chevrons rising / sinking: its way) standing over it: on the top step (up) or over the pit (down)
    const float l_fWallH = f_Walk3DWallHeight();
    for (const toms::sStairLink& l_oS : m_oSt.m_vStairs) {
        if (l_oS.m_iX < 0) continue;
        const float l_fBase = l_oS.m_bUp ? l_fWallH : 0.0f;
        const float l_fSign = std::max(0.5f, m_oS3.m_fStairSignSize);   // its box: the sign's size round the tile's middle (§8)
        if (!f_Walk3DWorthDrawing(glm::vec3(l_oS.m_iX + 0.5f - l_fSign, l_fBase, l_oS.m_iY + 0.5f - l_fSign),
                                  glm::vec3(l_oS.m_iX + 0.5f + l_fSign, l_fBase + 2.0f * l_fSign, l_oS.m_iY + 0.5f + l_fSign), false))
            continue;
        const glm::mat4 l_mat4M = f_Walk3DSpriteMatrix(glm::vec2(l_oV.m_fTs * 0.5f, l_oV.m_fTs), glm::vec3(l_oS.m_iX + 0.5f, l_fBase, l_oS.m_iY + 0.5f),
                                                      m_oS3.m_fStairSignSize / l_oV.m_fTs);
        m_pRen->f_BeginWorld(&l_mat4M[0][0], false);
        f_DrawStairBeam(l_oS, l_oV.m_fTs);
        f_DrawStairSign(l_oS, 0.0f, 0.0f, l_oV.m_fTs);
        m_pRen->f_EndWorld();
    }
    f_DrawWalk3DStairPointer();
}

// The player's tools over the floor: the arrows, the mini map, the camera's button
void toms::cWalkView3D::f_DrawWalk3DTools() {
    if (f_FpPadShown()) m_oFpPad.f_Draw(m_pRen, f_FpPadScreen());   // the arrows (docs/gameplay/29 §1)
    m_oMiniMap.f_Draw(m_pRen, f_MiniMapFrame());   // (docs/gameplay/29 §3b)
    m_upCamera->f_Draw(m_pRen);                     // its level's button (docs/gameplay/45)
}

// A point of the screen (design pixels) -> the tile under it on the ground (the 3D floor's f_ScreenToTile).
bool toms::cWalkView3D::f_Walk3DScreenToTile(float l_fPx, float l_fPy, int& l_iTx, int& l_iTy) const {
    if (!m_pRen || m_oWalk.m_v2Walk3DDevice.x <= 0.0f || m_oWalk.m_v2Walk3DDevice.y <= 0.0f) return false;
    const glm::vec2 l_v2Dev(m_oWalk.m_v4Walk3DDesign.x + l_fPx / (float)m_pRen->f_Width() * m_oWalk.m_v4Walk3DDesign.z,
                            m_oWalk.m_v4Walk3DDesign.y + l_fPy / (float)m_pRen->f_Height() * m_oWalk.m_v4Walk3DDesign.w);
    const glm::vec2 l_v2Ndc(l_v2Dev.x / m_oWalk.m_v2Walk3DDevice.x * 2.0f - 1.0f, 1.0f - l_v2Dev.y / m_oWalk.m_v2Walk3DDevice.y * 2.0f);
    const glm::mat4 l_mat4Inv = glm::inverse(m_oWalk.m_mat4Walk3DViewProj);
    auto l_fnAt = [&](float l_fZ) { const glm::vec4 l_v4P = l_mat4Inv * glm::vec4(l_v2Ndc, l_fZ, 1.0f); return glm::vec3(l_v4P) / l_v4P.w; };
    const glm::vec3 l_v3A = l_fnAt(0.2f), l_v3B = l_fnAt(0.8f);   // two points on the ray (inside either depth range)
    if (std::fabs(l_v3B.y - l_v3A.y) < 1e-6f) return false;
    const float l_fT = -l_v3A.y / (l_v3B.y - l_v3A.y);
    const glm::vec3 l_v3G = l_v3A + (l_v3B - l_v3A) * l_fT;
    l_iTx = (int)std::floor(l_v3G.x);
    l_iTy = (int)std::floor(l_v3G.z);
    return l_iTx >= 0 && l_iTy >= 0 && l_iTx < (int)m_oSt.m_iWidth && l_iTy < (int)m_oSt.m_iHeight;
}

void toms::cWalkView3D::f_LoadFightersAhead() {
    const std::string l_strFor = m_oSt.m_strId + "|" + m_oGear.f_Equipped().m_strWeaponId + (m_oCast.f_On() ? "|3d" : "|2d");
    if (l_strFor == m_strFightersFor) return;
    m_strFightersFor = l_strFor;
    m_oCast.f_Ahead(m_oCast.f_Hero(m_oGear.f_Equipped().m_strWeaponId, false));
    for (const sEntity& l_oE : m_oSt.m_vEntities) {
        const size_t l_nColon = l_oE.m_strKind.find(':');
        if (!l_oE.m_bConsumed && l_nColon != std::string::npos) m_oCast.f_Ahead(m_oCast.f_Monster(l_oE.m_strKind.substr(l_nColon + 1)));
    }
}

bool toms::cWalkView3D::f_DrawWalk3DHero() {
    // first person (the owner, 2026-11-30: "please show character in 3D view too"): he stands in front of the camera, at
    // the camera's eased place (no jump a tile at a time); a camera closer than 0.8 m fades him out (gone by 0.45 m: the
    // near camera, or a wall behind him). Off: he is the camera, not drawn.
    float l_fAlpha = 1.0f;
    if (m_oWalk.m_bFirstPerson) {
        if (!m_oGameplayDebug.f_ShowHero()) return true;
        l_fAlpha = std::clamp((m_oWalk.m_fFpBackNow - 0.45f) / (0.8f - 0.45f), 0.0f, 1.0f);
        if (l_fAlpha <= 0.01f) return true;
    }
    // where he stands. First person: smaller (heroHeight) and a little ahead (heroAhead) along the way the camera looks, so
    // he is seen whole in front of it; from above: on his tile
    const float l_fYaw = glm::radians(m_oWalk.m_fFpYaw);
    glm::vec3 l_v3At = m_oWalk.m_bFirstPerson ? glm::vec3(m_oWalk.m_v2FpPos.x + std::sin(l_fYaw) * m_oGameplayDebug.f_Camera().m_fHeroAhead, 0.0f, m_oWalk.m_v2FpPos.y - std::cos(l_fYaw) * m_oGameplayDebug.f_Camera().m_fHeroAhead)
                                            : glm::vec3(m_oPl.m_iX + 0.5f, 0.0f, m_oPl.m_iY + 0.55f);
    l_v3At.y = f_GroundY(l_v3At.x, l_v3At.z);
    const float l_fTall = m_oWalk.m_bFirstPerson ? std::max(0.1f, m_oGameplayDebug.f_Camera().m_fHeroHeight) : m_oS3.m_fPaintedHeroHeight;
    f_LoadFightersAhead();
    toms::sWalkHeroFrame l_oWf;   // as a 3D figure, when his weapon has one
    l_oWf.m_strWeapon = m_oGear.f_Equipped().m_strWeaponId;
    l_oWf.m_strFloor = m_oSt.m_strId;
    l_oWf.m_v3At = l_v3At;
    l_oWf.m_bEased = m_oWalk.m_bFirstPerson;
    l_oWf.m_fFaceYaw = std::atan2(std::sin(l_fYaw), -std::cos(l_fYaw));
    l_oWf.m_fHeight = l_fTall;
    l_oWf.m_fAlpha = l_fAlpha;
    l_oWf.m_dClockMs = m_oWalk.m_dIdleClockMs;
    if (m_pRen->f_SupportsWorld() && m_oHero3D.f_Draw(m_oCast, m_pRen, l_oWf)) return true;
    if (!m_oS3.m_bPaintedHero) return false;
    auto l_itDef = m_oData.m_mapEquipmentDefs.find(m_oGear.f_Equipped().m_strWeaponId);
    if (l_itDef == m_oData.m_mapEquipmentDefs.end()) return false;
    if (!m_oWalk.m_upWalkHeroView || m_oWalk.m_strWalkHeroWeapon != m_oGear.f_Equipped().m_strWeaponId) {   // the weapon's look, once per weapon
        m_oWalk.m_strWalkHeroWeapon = m_oGear.f_Equipped().m_strWeaponId;
        toms::sFighterLook l_oLook;
        l_oLook.m_strRender = l_itDef->second.m_strBattleRender;
        l_oLook.m_strCharacter = l_itDef->second.m_strBattleCharacterAnim;
        l_oLook.m_strHeld = l_itDef->second.m_strBattleHeldAnim;
        l_oLook.m_strHeldFar = l_itDef->second.m_strBattleHeldFarAnim;
        l_oLook.m_strSet = l_itDef->second.m_strBattleSetAnim;
        l_oLook.m_strModel = l_itDef->second.m_strBattleModel;
        m_oWalk.m_upWalkHeroView = m_oArt.f_MakeFighterView(l_oLook, [this](const toms::anim::sClip& l_oC) { return m_oArt.f_FitClipToCharacter(l_oC, m_oArt.f_PlayerSprite()); },
                                             32.0f, false);
        if (m_oWalk.m_upWalkHeroView && !m_oWalk.m_upWalkHeroView->f_Play(l_itDef->second.f_BattleClip(toms::state::g_pszIdle), true)) m_oWalk.m_upWalkHeroView.reset();
        m_oWalk.m_dWalkHeroClockMs = -1.0;
    }
    if (!m_oWalk.m_upWalkHeroView) return false;
    if (m_oWalk.m_dWalkHeroClockMs >= 0.0) m_oWalk.m_upWalkHeroView->f_Update((int)std::clamp(m_oWalk.m_dIdleClockMs - m_oWalk.m_dWalkHeroClockMs, 0.0, 100.0));
    m_oWalk.m_dWalkHeroClockMs = m_oWalk.m_dIdleClockMs;
    if (m_oWalk.m_iWalkHeroLastX >= 0) {   // how far he went to the screen's right (a turned floor: both ways count)
        const float l_fTurn = glm::radians(m_oSt.m_fCameraYaw);
        const float l_fRight = (float)(m_oPl.m_iX - m_oWalk.m_iWalkHeroLastX) * std::cos(l_fTurn) + (float)(m_oPl.m_iY - m_oWalk.m_iWalkHeroLastY) * std::sin(l_fTurn);
        if (std::fabs(l_fRight) > 0.1f) m_oWalk.m_iWalkHeroFacing = l_fRight < 0.0f ? -1 : 1;
    }
    m_oWalk.m_iWalkHeroLastX = m_oPl.m_iX;
    m_oWalk.m_iWalkHeroLastY = m_oPl.m_iY;
    // the battle's box shape: its height is the hero's height (as on the 3D battle stage)
    glm::vec4 l_v4Box(0.0f, 0.0f, std::max(1.0f, m_oBView.m_v4UiPlayerBox.z), std::max(1.0f, m_oBView.m_v4UiPlayerBox.w));
    const glm::vec2 l_v2Feet(l_v4Box.z * 0.5f, l_v4Box.w);
    glm::mat4 l_mat4M = f_Walk3DSpriteMatrix(l_v2Feet, l_v3At, l_fTall / l_v4Box.w);
    if (m_oWalk.m_iWalkHeroFacing < 0) {   // turned left: mirrored about his feet
        const glm::vec3 l_v3Feet = glm::vec3(l_mat4M * glm::vec4(l_v2Feet, 0.0f, 1.0f));
        l_mat4M[0] = -l_mat4M[0];
        l_mat4M[3] = glm::vec4(l_v3Feet - glm::vec3(l_mat4M * glm::vec4(l_v2Feet, 0.0f, 0.0f)), 1.0f);
    }
    m_pRen->f_BeginWorld(&l_mat4M[0][0], true);
    m_pRen->f_SetWorldFog(1);
    if (l_fAlpha < 1.0f) { const float l_arrTint[4] = {1.0f, 1.0f, 1.0f, l_fAlpha}; m_pRen->f_SetWorldTint(l_arrTint); }
    m_oWalk.m_upWalkHeroView->f_Draw(m_pRen, l_v4Box);
    m_pRen->f_EndWorld();
    return true;
}
