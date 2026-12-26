// walk_view3d_draw.cpp -- game_scene_draw.cpp's code, part of cWalkView3D (see walk_view3d.h).
#include "walk_view3d.h"

#include "anim_clip.h"
#include "anim_player.h"
#include "floor_rules.h"
#include "game_art.h"
#include "game_helpers.h"
#include "hero_mover.h"
#include "map_icons.h"
#include "map_objects.h"
#include "render_iface.h"
#include "stage.h"
#include "stage_node.h"
#include "stair_links.h"
#include "walk_state.h"

#include <glm/glm.hpp>

#include <cmath>
#include <vector>

using namespace toms::game_detail;

// The ground's marks, drawn on the map's pixels (the 3D floor lays them on its ground, game_walk3d.cpp): the door tiles
// (the walls, the plain floor and the stairs are the 3D model) and the click-to-move target.
void toms::cWalkView3D::f_DrawGroundMarks(const sMapView& l_oV) {
    const float l_fOx = l_oV.m_fOx, l_fOy = l_oV.m_fOy, l_fTs = l_oV.m_fTs;
    static const float l_arrWhite[4] = {1, 1, 1, 1};
    for (int l_iY = 0; l_iY < m_oSt.m_iHeight; l_iY++) for (int l_iX = 0; l_iX < m_oSt.m_iWidth; l_iX++) {
        const char l_cC = m_oSt.f_At(l_iX, l_iY);
        if (l_cC == '#' || l_cC == 'U' || l_cC == 'D' || f_CellSprite(l_cC) == "floor") continue;   // the 3D floor has them
        if (cFloorRules::f_IsDoorCell(l_cC)) continue;   // a door stands across its way (f_DrawWalk3DDoors)
        const int l_iLayer = m_oArt.f_SpriteLayer(f_CellSprite(l_cC));
        m_pRen->f_DrawSprite(m_oArt.f_SpriteQuad(l_fOx + l_iX * l_fTs, l_fOy + l_iY * l_fTs, l_fTs, l_fTs, l_iLayer, l_arrWhite));
    }
}

// A light standing over a stair, so it is found from afar (docs/gameplay/45 §4): gold up, blue down, dimmer while locked.
void toms::cWalkView3D::f_DrawStairBeam(const toms::sStairLink& l_oS, float l_fTs) {
    const bool l_bLocked = m_oFloorRules.f_StairLocked(l_oS);
    const glm::vec3 l_v3C = l_bLocked ? glm::vec3(0.5f, 0.5f, 0.55f) : l_oS.m_bUp ? glm::vec3(1.0f, 0.72f, 0.2f) : glm::vec3(0.25f, 0.6f, 1.0f);
    const float l_fBeat = 0.85f + 0.15f * std::sin((float)std::fmod(m_oWalk.m_dIdleClockMs, 2200.0) / 2200.0f * 6.2831853f);
    const int l_iParts = 14;
    const float l_fTall = 3.4f * l_fTs, l_fStep = l_fTall / (float)l_iParts;
    for (int l_iLayer = 0; l_iLayer < 2; l_iLayer++)   // a wide soft one, a narrow bright one in it
        for (int l_iK = 0; l_iK < l_iParts; l_iK++) {
            const float l_fUp = ((float)l_iK + 0.5f) / (float)l_iParts, l_fW = (l_iLayer == 0 ? 0.80f : 0.42f) * l_fTs;
            sQuad l_oQ;
            l_oQ.m_arrRect[0] = (l_fTs - l_fW) * 0.5f; l_oQ.m_arrRect[1] = l_fTs - (float)(l_iK + 1) * l_fStep; l_oQ.m_arrRect[2] = l_fW; l_oQ.m_arrRect[3] = l_fStep;
            l_oQ.m_arrUv[0] = 0; l_oQ.m_arrUv[1] = 0; l_oQ.m_arrUv[2] = 1; l_oQ.m_arrUv[3] = 1;
            l_oQ.m_bSolid = true;
            for (int l_iC = 0; l_iC < 3; l_iC++) l_oQ.m_arrTint[l_iC] = l_v3C[l_iC];
            l_oQ.m_arrTint[3] = 0.20f * (1.0f - l_fUp) * (1.0f - l_fUp) * l_fBeat * (l_bLocked ? 0.4f : 1.0f);
            m_pRen->f_DrawSprite(l_oQ);
        }
}

// A stair's sign, drawn in the square (x, y, size) that stands over it on the 3D floor (f_DrawWalk3D): a board with a
// staircase and its arrow, up (gold) or down (blue), the arrow going its way; Q7, a locked stair dimmer, a padlock on it until its
// event is finished (docs/gameplay/45 §4; the owner, 2026-12-26: "the stair should be easy to understand"). The mini map shows
// the same picture. W38: a stair just opened beats quicker and bigger, until it is taken.
bool toms::cWalkView3D::f_DrawStairSign(const toms::sStairLink& l_oS, float l_fX0, float l_fY0, float l_fTs) {
    const bool l_bLocked = m_oFloorRules.f_StairLocked(l_oS), l_bOpened = !l_bLocked && m_oFloorRules.f_StairJustOpened(m_oSt.m_strId, l_oS);
    const float l_fSpeed = m_oS3.m_fStairSignSpeed * (l_bOpened ? 1.6f : 1.0f);
    const float l_fP = (float)std::fmod(m_oWalk.m_dIdleClockMs / 1000.0 * l_fSpeed, 1.0);   // the arrow's way, 0..1 a beat
    const float l_fGrow = l_bOpened ? 1.08f + 0.08f * std::sin(l_fP * 6.2831853f) : 1.0f;
    const float l_fS = l_fTs * l_fGrow, l_fX = l_fX0 + (l_fTs - l_fS) * 0.5f, l_fY = l_fY0 + l_fTs - l_fS;
    const glm::vec3 l_v3Rim = (l_oS.m_bUp ? glm::vec3(1.0f, 0.62f, 0.10f) : glm::vec3(0.16f, 0.48f, 1.0f)) * (l_bLocked ? 0.45f : 1.0f);
    auto l_fnSolid = [&](float l_fIn, const glm::vec3& l_v3C, float l_fA) {
        sQuad l_oQ;
        l_oQ.m_arrRect[0] = l_fX + l_fIn; l_oQ.m_arrRect[1] = l_fY + l_fIn; l_oQ.m_arrRect[2] = l_fS - 2.0f * l_fIn; l_oQ.m_arrRect[3] = l_fS - 2.0f * l_fIn;
        l_oQ.m_arrUv[0] = 0; l_oQ.m_arrUv[1] = 0; l_oQ.m_arrUv[2] = 1; l_oQ.m_arrUv[3] = 1;
        l_oQ.m_bSolid = true;
        l_oQ.m_arrTint[0] = l_v3C.r; l_oQ.m_arrTint[1] = l_v3C.g; l_oQ.m_arrTint[2] = l_v3C.b; l_oQ.m_arrTint[3] = l_fA;
        m_pRen->f_DrawSprite(l_oQ);
    };
    l_fnSolid(0.0f, l_v3Rim, 1.0f);
    l_fnSolid(l_fS * 0.05f, glm::vec3(0.02f, 0.018f, 0.03f), 1.0f);
    const float l_fArrow = (l_oS.m_bUp ? -1.0f : 1.0f) * 0.9f * std::sin(l_fP * 3.14159265f);
    std::vector<sQuad> l_vDots;
    toms::f_AddMapIcon(l_vDots, l_oS.m_bUp ? toms::eMapIcon::StairsUp : toms::eMapIcon::StairsDown,
                       l_fX + l_fS * 0.13f, l_fY + l_fS * 0.15f, l_fS * 0.74f, l_bLocked ? 0.45f : 1.0f, 1.0f, false, l_bLocked ? 0.0f : l_fArrow);
    if (l_bLocked) toms::f_AddMapIcon(l_vDots, toms::eMapIcon::Lock, l_fX + l_fS * 0.40f, l_fY + l_fS * 0.40f, l_fS * 0.54f, 1.0f, 1.0f);
    for (const sQuad& l_oQ : l_vDots) m_pRen->f_DrawSprite(l_oQ);
    return true;
}

bool toms::cWalkView3D::f_DrawClipInRect(const toms::anim::sClip& l_oClip, float l_fT, const toms::anim::sAtlasSet& l_oSet, float l_fX, float l_fY, float l_fW, float l_fH,
                          float l_fSpriteW, float l_fSpriteH) {
    static const float l_arrWhite[4] = {1, 1, 1, 1};
    return f_DrawClipInRect(l_oClip, l_fT, l_oSet, l_fX, l_fY, l_fW, l_fH, l_fSpriteW, l_fSpriteH, l_arrWhite);
}

bool toms::cWalkView3D::f_DrawClipInRect(const toms::anim::sClip& l_oClip, float l_fT, const toms::anim::sAtlasSet& l_oSet, float l_fX, float l_fY, float l_fW, float l_fH,
                          float l_fSpriteW, float l_fSpriteH, const float l_arrTint[4]) {
    toms::anim::f_Evaluate(l_oClip, l_fT, m_oWalk.m_vIdlePoses);
    const glm::mat3 l_mat3Place =
        toms::anim::f_Flatten(toms::anim::f_Compose({l_fX + l_fW * 0.5f, l_fY + l_fH, 0}, glm::vec3(0), {l_fW / l_fSpriteW, l_fH / l_fSpriteH, 1}));
    m_oWalk.m_oIdleDraws.f_Clear();
    const bool l_bTinted = l_arrTint && (l_arrTint[0] != 1 || l_arrTint[1] != 1 || l_arrTint[2] != 1 || l_arrTint[3] != 1);
    toms::anim::f_AppendDraws(l_oClip, m_oWalk.m_vIdlePoses, l_oSet, l_mat3Place, l_bTinted ? l_arrTint : nullptr, m_oWalk.m_oIdleDraws);
    if (m_oWalk.m_oIdleDraws.f_Empty()) return false;
    m_oWalk.m_oIdleDraws.f_Submit(m_pRen);
    return true;
}
