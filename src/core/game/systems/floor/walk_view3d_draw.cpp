// walk_view3d_draw.cpp -- game_scene_draw.cpp's code, part of cWalkView3D (see walk_view3d.h).
#include "walk_view3d.h"
#include "perf.h"   // toms::perf: the performance checker (F4)
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_internal.h"
#include <stb_image.h>   // declarations only (game_assets.cpp has the implementation)
#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "map_objects.h"
#include "fog_seen.h"       // the floor's fog: its seen tiles (docs/gameplay/28_STAGE_FOG.md)
#include "perf.h"           // toms::perf: the counters (F4)
#include "view_cull.h"      // what a frame leaves out: outside the view, past the fog (docs/gameplay/24 §8)
#include <functional>
#include <glm/gtc/matrix_transform.hpp>

// ---- from game_scene_draw.cpp
using namespace toms::game_detail;

// The cache's error for a file, worded as the previews always reported it.
static std::string f_ResourceError(const std::string& l_strFile, const toms::res::cResource& l_oR) {
    return l_oR.f_Error() == "cannot read" ? "cannot read " + l_strFile : l_strFile + ": " + l_oR.f_Error();
}

// A preview's file comes from the command line: relative to the working folder, not to assets/media (the cache's root).
static std::string f_FromWorkingDir(const std::string& l_strFile) {
#if !defined(__ANDROID__)
    if (!l_strFile.empty() && l_strFile[0] != '/' && l_strFile[0] != '\\' && !(l_strFile.size() > 1 && l_strFile[1] == ':')) {
        std::error_code l_oEc;
        const std::filesystem::path l_oAbs = std::filesystem::absolute(toms::f_VfsPath(l_strFile), l_oEc);
        if (!l_oEc) return toms::f_VfsUtf8(l_oAbs);
    }
#endif
    return l_strFile;
}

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
    // Click-to-move destination: a soft gold plate on the target tile while walking there.
    m_oMover.f_DrawTarget(m_pRen, l_fOx, l_fOy, l_fTs);
}

// A stair's sign, drawn in the square (x, y, size) that stands over it on the 3D floor (f_DrawWalk3D): Q7, a locked
// stair's padlock until its event is finished; else its way, chevrons rising (up) or sinking (down).
bool toms::cWalkView3D::f_DrawStairSign(const toms::sStairLink& l_oS, float l_fX0, float l_fY0, float l_fTs) {
    auto l_fnSolid = [&](float l_fX, float l_fY, float l_fW, float l_fH, float l_fR, float l_fG, float l_fB, float l_fA) {
        sQuad l_oQ; l_oQ.m_arrRect[0] = l_fX; l_oQ.m_arrRect[1] = l_fY; l_oQ.m_arrRect[2] = l_fW; l_oQ.m_arrRect[3] = l_fH;
        l_oQ.m_arrUv[0] = 0; l_oQ.m_arrUv[1] = 0; l_oQ.m_arrUv[2] = 1; l_oQ.m_arrUv[3] = 1; l_oQ.m_bSolid = true;
        l_oQ.m_arrTint[0] = l_fR; l_oQ.m_arrTint[1] = l_fG; l_oQ.m_arrTint[2] = l_fB; l_oQ.m_arrTint[3] = l_fA;
        m_pRen->f_DrawSprite(l_oQ);
    };
    const float l_fU = l_fTs / 16.0f;
    if (m_oFloorRules.f_StairLocked(l_oS)) {
        l_fnSolid(l_fX0 + 5 * l_fU, l_fY0 + 3 * l_fU, 1.5f * l_fU, 5 * l_fU, 0.20f, 0.16f, 0.08f, 1.0f);       // shackle, left
        l_fnSolid(l_fX0 + 9.5f * l_fU, l_fY0 + 3 * l_fU, 1.5f * l_fU, 5 * l_fU, 0.20f, 0.16f, 0.08f, 1.0f);    // shackle, right
        l_fnSolid(l_fX0 + 5 * l_fU, l_fY0 + 2.5f * l_fU, 6 * l_fU, 1.5f * l_fU, 0.20f, 0.16f, 0.08f, 1.0f);    // shackle, top
        l_fnSolid(l_fX0 + 3.5f * l_fU, l_fY0 + 7 * l_fU, 9 * l_fU, 7 * l_fU, 0.20f, 0.16f, 0.08f, 1.0f);       // body outline
        l_fnSolid(l_fX0 + 4.5f * l_fU, l_fY0 + 8 * l_fU, 7 * l_fU, 5 * l_fU, 0.98f, 0.80f, 0.30f, 1.0f);       // body
        l_fnSolid(l_fX0 + 7.5f * l_fU, l_fY0 + 9 * l_fU, 1 * l_fU, 2.5f * l_fU, 0.20f, 0.16f, 0.08f, 1.0f);    // keyhole
        return true;
    }
    // Its way, so the steps cannot be misread (the owner, 2026-11-23): three chevrons that keep rising over a stair up
    // (gold, "^") or keep sinking over a stair down (sky blue, "v"), each fading in at one end and out at the other.
    // W38: a stair just opened shows them brighter, quicker and pulsing, until it is taken.
    const bool l_bOpened = m_oFloorRules.f_StairJustOpened(m_oSt.m_strId, l_oS);
    const float l_fSpeed = m_oS3.m_fStairSignSpeed * (l_bOpened ? 1.6f : 1.0f);
    const float l_fP = (float)std::fmod(m_oWalk.m_dIdleClockMs / 1000.0 * l_fSpeed, 1.0);   // the chevrons' march, 0..1 a step
    const float l_fPulse = l_bOpened ? 0.8f + 0.2f * std::sin((float)std::fmod(m_oWalk.m_dIdleClockMs, 600.0) / 600.0f * 6.2831853f) : 1.0f;
    const float l_arrUp[3] = {1.0f, 0.85f, 0.3f}, l_arrDown[3] = {0.45f, 0.78f, 1.0f};
    const float* l_pC = l_oS.m_bUp ? l_arrUp : l_arrDown;
    const float l_fCx = l_fX0 + l_fTs * 0.5f, l_fSq = 1.7f * l_fU, l_fRim = 0.45f * l_fU;
    const int l_iCount = 3;
    for (int l_iK = 0; l_iK < l_iCount; l_iK++) {
        const float l_fK = (float)l_iK + l_fP;                                       // 0 .. 3: along the way
        const float l_fFade = std::sin(3.14159265f * l_fK / (float)l_iCount) * l_fPulse;
        // up: from the bottom of the square to its top; down: the other way
        const float l_fApex = l_oS.m_bUp ? l_fY0 + 13.0f * l_fU - l_fK * 3.6f * l_fU : l_fY0 + 3.0f * l_fU + l_fK * 3.6f * l_fU;
        for (int l_iPass = 0; l_iPass < 2; l_iPass++)   // a dark rim first, then the colour
            for (int l_iI = 0; l_iI < 4; l_iI++) {
                const float l_fDy = (l_oS.m_bUp ? 1.0f : -1.0f) * (float)l_iI * l_fU;   // the arms go away from the apex
                for (int l_iSide = -1; l_iSide <= 1; l_iSide += 2) {
                    if (l_iI == 0 && l_iSide > 0) continue;   // (the apex once)
                    const float l_fX = l_fCx + (float)l_iSide * (float)l_iI * 1.15f * l_fU - l_fSq * 0.5f, l_fY = l_fApex + l_fDy - l_fSq * 0.5f;
                    if (l_iPass == 0) l_fnSolid(l_fX - l_fRim, l_fY - l_fRim, l_fSq + 2 * l_fRim, l_fSq + 2 * l_fRim, 0.12f, 0.09f, 0.05f, 0.85f * l_fFade);
                    else l_fnSolid(l_fX, l_fY, l_fSq, l_fSq, l_pC[0], l_pC[1], l_pC[2], l_fFade);
                }
            }
    }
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

