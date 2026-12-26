// walk_view3d_fog.cpp -- the fog and the first-person view, part of cWalkView3D (walk_view3d.h).
#include "walk_view3d.h"

#include "field_keys.h"
#include "floor_rules.h"
#include "fog_seen.h"
#include "fp_pad.h"
#include "game_art.h"
#include "game_content.h"
#include "game_names.h"
#include "gameplay_debug.h"
#include "hero_mover.h"
#include "overlays.h"
#include "player.h"
#include "render_iface.h"
#include "save_state.h"
#include "scene_view.h"
#include "stage.h"
#include "stage_node.h"
#include "walk_camera.h"
#include "walk_state.h"

#include <json.hpp>
#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>


// ---- The floor's fog (docs/gameplay/28_STAGE_FOG.md) ---------------------------------------------------------------
// Clear around the hero, faded out further away, every floor; a tile once in the clear stays seen (greyed and darker,
// its monsters and things not shown) for the run. The renderer draws it (fs_mesh.sc); the game keeps the seen tiles,
// eases the clear point after the hero and says what hides (f_SetWorldFog, f_FogSight).

// ---- The first-person view (docs/gameplay/29_FIRST_PERSON_VIEW.md) -------------------------------------------------
// The camera at the hero's eyes, facing north, east, south or west. Up / down: a tile forward / back (his facing kept);
// left / right: a quarter turn (no step). Four arrows at the screen's bottom right do the same for a click or a touch.
// The floor's walls are taller in this view (firstPerson "wallHeight": the floor's model is made again on a switch).

bool toms::cWalkView3D::f_FogOn() const { return m_oGameplayDebug.f_Fog().m_bOn && m_oGameplayDebug.f_Fog().m_fFade > 0.0f && m_oSt.m_iWidth > 0 && m_oSt.m_iHeight > 0; }

std::vector<uint8_t>& toms::cWalkView3D::f_FogSeenOfFloor() {
    std::vector<uint8_t>& l_vSeen = m_mapFogSeen[m_oSt.m_strId];
    const size_t l_nTiles = (size_t)std::max(0, m_oSt.m_iWidth) * (size_t)std::max(0, m_oSt.m_iHeight);
    if (l_vSeen.size() != l_nTiles || f_FogSeenWidth(m_oSt.m_strId) != m_oSt.m_iWidth) {   // new, or the map changed size
        l_vSeen.assign(l_nTiles, 0);
        m_mapFogSeenWidth[m_oSt.m_strId] = m_oSt.m_iWidth;
        m_oWalk.m_iFogSeenVersion++;
    }
    return l_vSeen;
}

std::vector<uint8_t>& toms::cWalkView3D::f_WalkedOfFloor() {
    std::vector<uint8_t>& l_vW = m_mapWalked[m_oSt.m_strId];
    const size_t l_nTiles = (size_t)std::max(0, m_oSt.m_iWidth) * (size_t)std::max(0, m_oSt.m_iHeight);
    if (l_vW.size() != l_nTiles || m_mapWalkedWidth[m_oSt.m_strId] != m_oSt.m_iWidth) {   // new, or the map changed size
        l_vW.assign(l_nTiles, 0);
        m_mapWalkedWidth[m_oSt.m_strId] = m_oSt.m_iWidth;
    }
    return l_vW;
}

void toms::cWalkView3D::f_MarkWalked() {
    if (m_oSt.m_strId.empty() || m_oPl.m_iX < 0 || m_oPl.m_iY < 0 || m_oPl.m_iX >= m_oSt.m_iWidth || m_oPl.m_iY >= m_oSt.m_iHeight) return;
    std::vector<uint8_t>& l_vW = f_WalkedOfFloor();
    uint8_t& l_u8T = l_vW[(size_t)m_oPl.m_iY * (size_t)m_oSt.m_iWidth + (size_t)m_oPl.m_iX];
    if (l_u8T != 255) { l_u8T = 255; m_oSave.m_bSaveDirty = true; }
}

float toms::cWalkView3D::f_FogSight(float l_fX, float l_fZ) const {
    if (!f_FogOn()) return 1.0f;
    return toms::f_FogSightAt(glm::length(glm::vec2(l_fX, l_fZ) - m_oWalk.m_v2FogCenter), m_oGameplayDebug.f_Fog().m_fClear, m_oGameplayDebug.f_Fog().m_fFade);
}

void toms::cWalkView3D::f_FogRevealFloor(bool l_bSeen) {
    if (m_oSt.m_iWidth <= 0 || m_oSt.m_iHeight <= 0) return;
    std::vector<uint8_t>& l_vSeen = f_FogSeenOfFloor();
    std::fill(l_vSeen.begin(), l_vSeen.end(), (uint8_t)(l_bSeen ? 255 : 0));
    m_oWalk.m_iFogSeenVersion++;
    m_oSave.m_bSaveDirty = true;
}

toms::sWalk3DFog toms::cWalkView3D::f_Walk3DFog(float l_fDtSeconds) {
    sWalk3DFog l_oF;
    if (!f_FogOn()) return l_oF;
    // the clear point eases after the hero (he steps a tile at a time), as the camera does; straight on him on a new floor
    const glm::vec2 l_v2Hero(m_oPl.m_iX + 0.5f, m_oPl.m_iY + 0.5f);
    if (m_oWalk.m_strFogFloor != m_oSt.m_strId) {
        m_oWalk.m_strFogFloor = m_oSt.m_strId;
        m_oWalk.m_v2FogCenter = l_v2Hero;
    } else {
        const float l_fK = 1.0f - std::exp(-std::max(0.1f, m_oS3.m_fCamFollow) * 1.5f * std::clamp(l_fDtSeconds, 0.0f, 0.25f));
        m_oWalk.m_v2FogCenter += (l_v2Hero - m_oWalk.m_v2FogCenter) * l_fK;
    }
    std::vector<uint8_t>& l_vSeen = f_FogSeenOfFloor();
    if (toms::f_FogMarkSeen(l_vSeen, m_oSt.m_iWidth, m_oSt.m_iHeight, m_oPl.m_iX, m_oPl.m_iY, m_oGameplayDebug.f_Fog().m_fClear)) {
        m_oWalk.m_iFogSeenVersion++;
        m_oSave.m_bSaveDirty = true;
    }
    l_oF.m_bOn = true;
    l_oF.m_bCheap = m_oGameplayDebug.f_Fog().m_bCheap;
    l_oF.m_v2Center = m_oWalk.m_v2FogCenter;
    l_oF.m_fClear = m_oGameplayDebug.f_Fog().m_fClear;
    l_oF.m_fFade = std::max(m_oGameplayDebug.f_Fog().m_fFade, m_oGameplayDebug.f_Fog().m_fClear);
    l_oF.m_fSeenBright = m_oGameplayDebug.f_Fog().m_fSeenBright;
    if (const float l_fLift = m_upCamera->f_Glimpse(); l_fLift > 0.0f) {   // a new floor shown whole (docs/gameplay/45): the fog lifted, nothing counted as seen
        const float l_fMore = l_fLift * (float)(m_oSt.m_iWidth + m_oSt.m_iHeight);
        l_oF.m_fClear += l_fMore;
        l_oF.m_fFade += l_fMore * 1.2f;
    }
    // the look's own colour (its row's "fogColor"), else the fog's
    l_oF.m_v3Color = m_oGameplayDebug.f_Fog().m_v3Color;
    const auto l_itFogColor = m_oS3.m_mapFogColors.find(m_oArt.f_LookOf(m_oSt));
    if (l_itFogColor != m_oS3.m_mapFogColors.end()) l_oF.m_v3Color = l_itFogColor->second;
    l_oF.m_iW = m_oSt.m_iWidth;
    l_oF.m_iH = m_oSt.m_iHeight;
    // the player's whole floor (docs/gameplay/45): the ways he has not walked show dimly, in the drawing only (a maze keeps them)
    const int l_iPeek = m_oSt.m_bSmoothWalls ? 0 : (int)std::lround(m_upCamera->f_Peek() * 16.0f);   // (in steps: a new texture each)
    l_oF.m_iVersion = m_oWalk.m_iFogSeenVersion * 17 + l_iPeek;
    l_oF.m_pSeen = &l_vSeen;
    if (l_iPeek > 0) {
        m_vFogShown = l_vSeen;
        for (uint8_t& l_u8T : m_vFogShown) l_u8T = std::max(l_u8T, (uint8_t)std::min(255, l_iPeek * 16));
        l_oF.m_pSeen = &m_vFogShown;
    }
    return l_oF;
}

nlohmann::json toms::cWalkView3D::f_FirstPersonJson() const {
    const nlohmann::json l_jFp = m_oData.m_jStage3D.is_object() ? m_oData.m_jStage3D.value(toms::field::g_pszFirstPerson, nlohmann::json::object()) : nlohmann::json::object();
    return l_jFp.is_object() ? l_jFp : nlohmann::json::object();
}

float toms::cWalkView3D::f_Walk3DWallHeight() const {
    return m_oWalk.m_bFirstPerson ? m_oS3.m_fFpWallHeight : m_oS3.m_fWallHeight;
}

void toms::cWalkView3D::f_SetFirstPerson(bool l_bOn) {
    m_oGameplayDebug.f_NoteView(l_bOn);   // the player's choice; a floor seen turned is never in first person
    f_ApplyView();
}

void toms::cWalkView3D::f_ApplyView() {
    const bool l_bOn = m_oGameplayDebug.f_FirstPerson() && m_oSt.m_fCameraYaw == 0.0f;
    m_oMover.f_SetView(m_oSt.f_EightWay(), (int)std::lround(m_oSt.m_fCameraYaw / 45.0f));
    if (l_bOn == m_oWalk.m_bFirstPerson) return;
    m_oWalk.m_bFirstPerson = l_bOn;
    m_oWalk.m_strFpFloor.clear();          // the camera straight at its place, no easing across the floor
    m_oWalk.m_strWalk3DFloor.clear();
    m_oFpPad.f_Reset();
    m_oMover.f_Cancel();
}

// The only way the camera turns: the player's left / right (a key, the screen's arrows). A walk (a step, a click-to-move
// path, a step back or aside) never turns it (the owner, 2026-11-30).
void toms::cWalkView3D::f_FpTurn(int l_iQuarters) {
    m_oWalk.m_fFpYawTarget += 90.0f * (float)l_iQuarters;
    m_oWalk.m_iFpFacing = (((int)std::lround(m_oWalk.m_fFpYawTarget / 90.0f)) % 4 + 4) % 4;
}

void toms::cWalkView3D::f_MoveByArrow(int l_iDx, int l_iDy) {
    if (!m_oWalk.m_bFirstPerson) { m_oFloorRules.f_MovePlayer(l_iDx, l_iDy); return; }
    if (m_oOverlays.f_ModalActive()) return;
    // left / right: a step aside (the owner, 2026-11-30: "left and right button should be to move left and right not
    // rotation"); up / down: forward / back. The camera keeps facing the same way: only Q / E and the turn buttons turn it.
    int l_iMx = 0, l_iMy = 0;
    toms::cHeroMover::f_FirstPersonStep(m_oWalk.m_iFpFacing, l_iDx, l_iDy, l_iMx, l_iMy);
    m_oFloorRules.f_MovePlayer(l_iMx, l_iMy);
}

void toms::cWalkView3D::f_FpRotate(int l_iQuarters) {
    if (!m_oWalk.m_bFirstPerson || m_oOverlays.f_ModalActive() || l_iQuarters == 0) return;
    m_oMover.f_Cancel();
    f_FpTurn(l_iQuarters > 0 ? 1 : -1);
}

toms::sFpPadScreen toms::cWalkView3D::f_FpPadScreen() const {
    toms::sFpPadScreen l_oScr;
    if (m_pRen) { l_oScr.m_fWidth = (float)m_pRen->f_Width(); l_oScr.m_fHeight = (float)m_pRen->f_Height(); }
    l_oScr.m_bPhone = m_bPhone;
    return l_oScr;
}

void toms::cWalkView3D::f_FpPadAction(const std::string& l_strAction) {
    if (l_strAction == toms::walk_action::g_pszTurnLeft) f_FpRotate(-1);
    else if (l_strAction == toms::walk_action::g_pszTurnRight) f_FpRotate(1);
    else if (l_strAction == toms::walk_action::g_pszCamera) m_upCamera->f_Cycle();   // (docs/gameplay/45)
    if (m_oWalk.m_bFirstPerson) m_oFpPad.f_LightAction(f_FpPadScreen(), l_strAction);   // (from above: no buttons on the screen)
}

std::vector<std::string> toms::cWalkView3D::f_KeysOf(const char* l_pszSection, const char* l_pszAction) const {
    std::vector<std::string> l_vOut;
    const auto l_oItSec = m_oData.m_jKeyMap.is_object() ? m_oData.m_jKeyMap.find(l_pszSection) : m_oData.m_jKeyMap.end();
    if (!m_oData.m_jKeyMap.is_object() || l_oItSec == m_oData.m_jKeyMap.end() || !l_oItSec->is_object()) return l_vOut;
    const auto l_oItAct = l_oItSec->find(l_pszAction);
    if (l_oItAct == l_oItSec->end() || !l_oItAct->is_array()) return l_vOut;
    for (const auto& l_jK : *l_oItAct) if (l_jK.is_string()) l_vOut.push_back(l_jK.get<std::string>());
    return l_vOut;
}

void toms::cWalkView3D::f_FpPadHeldDir(int& l_iDx, int& l_iDy) const {
    l_iDx = l_iDy = 0;
    if (m_oWalk.m_bFirstPerson) m_oFpPad.f_HeldDir(l_iDx, l_iDy);
}

void toms::cWalkView3D::f_DrawGameplayDebug() {
    toms::sGameplayDebugFrame l_oF;
    l_oF.m_bFirstPerson = m_oGameplayDebug.f_FirstPerson();   // (the player's choice, also where the floor cannot show it)
    l_oF.m_fBackNow = m_oWalk.m_fFpBackNow;
    l_oF.m_pPerfShown = &m_bPerfShown;
    m_oGameplayDebug.f_DrawWindow(l_oF);
}
