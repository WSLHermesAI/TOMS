// session_render.cpp -- see game_session.h: the frame's drawing, back to front: a 3D scene, the sprites, the UI, the windows.
#include "game_session.h"

#include "battle_stage.h"
#include "bgfx_host.h"
#include "bgfx_renderer.h"
#include "game.h"
#include "game_ui.h"
#include "perf.h"
#include "rml_ui.h"
#include "title_scene.h"

#include <algorithm>
#include <cmath>
#include <imgui.h>
#include <vector>

namespace toms::next {

namespace {

// Settings > Graphics (docs/engine/27) on a 3D camera: the picture's size, the light, the moon's shadows.
void f_ApplyGfx(const ::cGame& l_oG, uint32_t l_uW, uint32_t l_uH, cBattleStage::sCamera& l_oCam) {
    const toms::gfx::sResolved l_oGfx = l_oG.f_Gfx();
    l_oG.f_Gfx3DSize(l_uW, l_uH, l_oCam.m_uTargetW, l_oCam.m_uTargetH);
    l_oCam.m_bSimpleLight = l_oGfx.m_bSimpleLight;
    l_oCam.m_bLiteShader = l_oG.f_IsPhone() || l_oGfx.m_bSimpleLight;
    l_oCam.m_fLodPixels = l_oCam.m_bLiteShader ? 4.0f : 1.0f;   // (a phone's pixels are small)
    l_oCam.m_bShadows = l_oGfx.m_bShadows;
    l_oCam.m_iEdgeSamples = l_oGfx.m_iEdgeSamples;
    l_oCam.m_bHdr = l_oGfx.m_bHdr;
    l_oCam.m_iGlow = l_oGfx.m_iGlow;
    l_oCam.m_bHaze = l_oGfx.m_bHaze;
    l_oCam.m_bContactShade = l_oGfx.m_bShade;
    l_oCam.m_bSunAreas = l_oGfx.m_bSunAreas;
    l_oCam.m_fGrass = l_oGfx.m_fGrass;
    l_oCam.m_bReflections = l_oGfx.m_bReflections;
    l_oCam.m_bShafts = l_oGfx.m_bShafts;
}

// The design canvas inside the window (letterboxed): the device size and the canvas's rectangle in it
struct sViewFit { glm::vec2 m_v2Device{0.0f}; glm::vec4 m_v4Canvas{0.0f}; };

// The floor's camera for the 3D stage: the game's, its lights (the stairs', the nearest first) and its fog
// (docs/gameplay/28_STAGE_FOG.md), with Settings > Graphics (docs/engine/27)
cBattleStage::sCamera f_WalkCamera(cGame& l_oG, const cGame::sWalk3DCamera& l_oWc, int l_iDtMs, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    cBattleStage::sCamera l_oCam;
    l_oCam.m_v3Eye = l_oWc.m_v3Eye;
    l_oCam.m_v3Look = l_oWc.m_v3Look;
    l_oCam.m_fFovYDeg = l_oWc.m_fFovYDeg;
    l_oCam.m_v4SeeThrough = l_oWc.m_v4SeeThrough;   // the walls hiding the first-person hero (docs/gameplay/29)
    l_oCam.m_fSeeThroughAlpha = l_oWc.m_fSeeThroughAlpha;
    l_oCam.m_v2LensShift = l_oWc.m_v2LensShift;
    l_oCam.m_bLight = l_oG.f_Battle3DLight();   // Settings > 3D battle: light: no point lights here either
    f_ApplyGfx(l_oG, l_uDeviceW, l_uDeviceH, l_oCam);
    const toms::gfx::sResolved l_oGfx = l_oG.f_Gfx();
    for (const cGame::sBattle3DLight& l_oL : l_oG.f_Walk3DLights()) {
        if ((int)l_oCam.m_vPoints.size() >= l_oGfx.m_iStairLights) break;   // Settings > Graphics > Stair lights
        l_oCam.m_vPoints.push_back({l_oL.m_v3Pos, l_oL.m_v3Color, l_oL.m_fIntensity, l_oL.m_fRange});
    }
    const cGame::sWalk3DFog l_oWf = l_oG.f_Walk3DFog(l_iDtMs / 1000.0f);
    cBattleStage::sCamera::sFog& l_oFog = l_oCam.m_oFog;
    l_oFog.m_bOn = l_oWf.m_bOn;
    l_oFog.m_bCheap = l_oWf.m_bCheap || l_oGfx.m_bSimpleFog;   // Settings > Graphics > Fog: simple
    l_oFog.m_v2Center = l_oWf.m_v2Center;
    l_oFog.m_fClear = l_oWf.m_fClear;
    l_oFog.m_fFade = l_oWf.m_fFade;
    l_oFog.m_fSeenBright = l_oWf.m_fSeenBright;
    l_oFog.m_v3Color = l_oWf.m_v3Color;
    l_oFog.m_iW = l_oWf.m_iW;
    l_oFog.m_iH = l_oWf.m_iH;
    l_oFog.m_iVersion = l_oWf.m_iVersion;
    l_oFog.m_pSeen = l_oWf.m_pSeen;
    return l_oCam;
}

// The instanced walls (docs/gameplay/24 §8.2): chosen again only when the hero moves, turns, or the view or the window
// changes, for where the camera is and where it is easing to (a little wider: the path between)
void f_CullWalkWalls(cBattleStage& l_oStage, cGame& l_oG, const cGame::sWalk3DCamera& l_oWc, const cBattleStage::sCamera& l_oCam,
                     uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    const uint64_t l_u64Key = (l_oWc.m_u64PoseKey ^ ((uint64_t)l_uDeviceW << 40) ^ ((uint64_t)l_uDeviceH << 20) ^ (l_oCam.m_bShadows ? 2u : 0u)) | 1u;
    if (l_oStage.f_WallsNeedCull(l_u64Key)) {
        cBattleStage::sCamera l_oGo = l_oCam;
        l_oGo.m_v3Eye = l_oWc.m_v3EyeTarget;
        l_oGo.m_v3Look = l_oWc.m_v3LookTarget;
        std::vector<glm::mat4> l_vViews;   // (stage3d.json "cull" "view" off: every wall)
        if (l_oG.f_Walk3DCullView())
            l_vViews = {cBattleStage::f_ViewProj(l_oCam, l_uDeviceW, l_uDeviceH, 8.0f), cBattleStage::f_ViewProj(l_oGo, l_uDeviceW, l_uDeviceH, 8.0f)};
        l_oStage.f_CullWalls(l_u64Key, l_vViews, l_oCam.m_bShadows && !l_oCam.m_bLight);
        toms::perf::f_Count(toms::perf::counter::g_pszWalk3DWallCulls, 1);
    }
    if (l_oStage.f_WallPiecesShown() >= 0)
        toms::perf::f_Count(toms::perf::counter::g_pszWalk3DWallPieces, l_oStage.f_WallPiecesShown());
}

sViewFit f_Fit(uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    const auto l_oVp = cBgfxRenderer::f_ComputeAspectFitViewport(l_uDeviceW, l_uDeviceH, cBgfxRenderer::m_uDesignW, cBgfxRenderer::m_uDesignH);
    sViewFit l_oFit;
    l_oFit.m_v2Device = glm::vec2((float)l_uDeviceW, (float)l_uDeviceH);
    l_oFit.m_v4Canvas = glm::vec4(l_oVp.m_fX, l_oVp.m_fY, l_oVp.m_fWidth, l_oVp.m_fHeight);
    return l_oFit;
}

}  // namespace

void cGameSession::f_SeaForSong() {
    const float l_fNight = m_upGame->f_SongNight();
    if (l_fNight > 0.0f && !m_upTitleScene->f_IsOcean() && !m_bSeaTried) {
        m_bSeaTried = true;
        std::string l_strWhy;
        if (!m_upTitleScene->f_LoadOcean(l_strWhy, m_iSeaQuality)) std::fprintf(stderr, "[title] no ocean for the song: %s\n", l_strWhy.c_str());
    }
    m_upTitleScene->f_SetNight(l_fNight);
}

// ---- render -----------------------------------------------------------------------------------------------------------
// In bgfx's views, back to front: the 3D scene of the screen (the title's, the battle's stage or the floor; one at most),
// the game's sprites, the UI, ImGui, the HUD.
void cGameSession::f_Render(int l_iDtMs, const sInputState& l_oIn, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    cGame& l_oG = *m_upGame;
    if (m_bDebugUi) f_BuildDebugWindows(l_iDtMs, l_oIn, l_uDeviceW, l_uDeviceH);   // built now, drawn over everything
    toms::perf::cProfiler::f_Get().f_SetShown(l_oG.f_PerfShown());
    // The title's 3D scene: its own views, run between the screen clear and the sprites.
    const bool l_bScene = m_upTitleScene && l_oG.f_TitleOpen();
    if (l_bScene) f_SeaForSong();
    if (l_bScene) { toms::perf::cScope l_oP(toms::perf::section::g_pszRenderTitleScene); m_upTitleScene->f_Draw(l_iDtMs / 1000.0, l_uDeviceW, l_uDeviceH); }
    const sSceneShown l_oBattle = f_RenderBattleStage(l_bScene, l_iDtMs, l_uDeviceW, l_uDeviceH);
    const sSceneShown l_oWalk = f_RenderWalkStage(l_bScene || l_oBattle.m_bShown, l_iDtMs, l_uDeviceW, l_uDeviceH);
    // the next scene still on its way (the floor's model, the battle's stage): after a moment, the loading circle
    m_bSceneComing = l_oWalk.m_bComing || l_oBattle.m_bComing;
    l_oG.f_SetSceneLoading(m_bSceneComing, l_iDtMs);
    m_pRenderer->f_SetSceneViews(cTitleScene::m_u16FirstView, l_bScene ? m_upTitleScene->f_ViewCount()
                                 : l_oBattle.m_bShown ? m_upBattleStage->f_ViewCount() : l_oWalk.m_bShown ? l_oWalk.m_pStage->f_ViewCount() : 0);
    if (m_upUi) m_upUi->f_SetTitleScene(l_bScene);
    l_oG.f_Draw();   // the world -> BgfxRenderer::end(): views kViewClear + kViewGame
    {
        toms::perf::cScope l_oP(toms::perf::section::g_pszRenderStageSprites);
        if (l_oBattle.m_bShown) m_upBattleStage->f_DrawFigures(m_pRenderer->f_WorldModels());   // the 3D fighters
        if (l_oWalk.m_bShown) l_oWalk.m_pStage->f_DrawFigures(m_pRenderer->f_WorldModels());
        if (l_oBattle.m_bShown) m_upBattleStage->f_DrawSprites(m_pRenderer->f_WorldGroups());   // the fighters' sprites, in the 3D scene
        if (l_oWalk.m_bShown) l_oWalk.m_pStage->f_DrawSprites(m_pRenderer->f_WorldGroups());       // the map's sprites, standing on the floor
    }
    f_RenderUi(l_iDtMs, l_uDeviceW, l_uDeviceH);   // the UI over it, under ImGui
    if (m_bDebugUi) { toms::perf::cScope l_oP(toms::perf::section::g_pszRenderImgui); m_oImgui.f_Render(cBgfxRenderer::m_u16ViewOverlay); }
    f_DrawHud();
}

void cGameSession::f_RenderJumping(int l_iDtMs, const sInputState& l_oIn, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    m_pRenderer->begin();   // nothing in it: the screen cleared
    m_pRenderer->end();
    if (!m_bDebugUi) return;
    cImGuiBgfx::sInput l_oMi;
    l_oMi.m_fMouseX = l_oIn.m_fMouseX; l_oMi.m_fMouseY = l_oIn.m_fMouseY; l_oMi.m_bHasMouse = l_oIn.m_bHasMouse;
    l_oMi.m_arrMouseDown[0] = l_oIn.m_bMouseLeft; l_oMi.m_arrMouseDown[1] = l_oIn.m_bMouseRight; l_oMi.m_arrMouseDown[2] = l_oIn.m_bMouseMiddle;
    m_oImgui.f_NewFrame(l_uDeviceW, l_uDeviceH, l_iDtMs / 1000.0f, l_oMi);
    m_upGame->f_ApplyUiSettings();   // (ImGui's size and style, as every frame)
    m_upGame->f_DrawReplayBar((float)l_uDeviceW, (float)l_uDeviceH);   // (the game's own bar; the battle editor has its own)
    m_upGame->f_DrawReplayJumping((float)l_uDeviceW, (float)l_uDeviceH);
    m_oImgui.f_Render(cBgfxRenderer::m_u16ViewOverlay);
}

// ImGui's windows this frame: F1, F2, System > Debug: gameplay, F4 (same order as the old main)
void cGameSession::f_BuildDebugWindows(int l_iDtMs, const sInputState& l_oIn, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    cGame& l_oG = *m_upGame;
    cImGuiBgfx::sInput l_oMi;
    l_oMi.m_fMouseX = l_oIn.m_fMouseX; l_oMi.m_fMouseY = l_oIn.m_fMouseY; l_oMi.m_bHasMouse = l_oIn.m_bHasMouse;
    l_oMi.m_arrMouseDown[0] = l_oIn.m_bMouseLeft; l_oMi.m_arrMouseDown[1] = l_oIn.m_bMouseRight; l_oMi.m_arrMouseDown[2] = l_oIn.m_bMouseMiddle;
    l_oMi.m_fWheel = l_oIn.m_fWheel;
    m_oImgui.f_NewFrame(l_uDeviceW, l_uDeviceH, l_iDtMs / 1000.0f, l_oMi);
    l_oG.f_ApplyUiSettings();
    if (m_bShowDebugOverlay) l_oG.f_DrawDebugOverlay();
    l_oG.f_DrawGameplayDebug();   // System > Debug: gameplay (docs/gameplay/29 §2)
    l_oG.f_DrawAutoPanel();       // the Auto-play panel (F7; docs/gameplay/34 §3.5)
    l_oG.f_DrawReplayBar((float)l_uDeviceW, (float)l_uDeviceH);   // a run played back: its bar (34 §6.2)
    l_oG.f_DrawTuner();           // paused in a fight: its monsters tuned (34 §6.3)
    l_oG.f_SetStylingSpikeVisible(false);
    if (m_bShowStylingSpike) l_oG.f_DrawStylingSpike();
    if (l_oG.f_PerfShown()) m_oPerfWindow.f_Draw(toms::perf::cProfiler::f_Get());   // F4 (perf_window.h)
    f_DrawPadPointer();
}

// The battle's 3D stage (battle_stage.h, docs/gameplay/21), in the scene's views; the game stands its 2D fighters on it.
// It is loaded in the background as soon as the floor is entered (cBattleStage::f_Request), so a battle opens at once;
// a battle before it is ready keeps no backdrop until it is (m_bComing). A slow device keeps the 3D stage, slow (the
// owner, 2026-11-14, Q94; Settings > 3D battle: light / off).
cGameSession::sSceneShown cGameSession::f_RenderBattleStage(bool l_bTitleScene, int l_iDtMs, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    cGame& l_oG = *m_upGame;
    sSceneShown l_oOut;
    const nlohmann::json* l_pStage = l_bTitleScene ? nullptr : l_oG.f_Battle3DStage();
    const nlohmann::json l_jFloorStage = l_oG.f_Battle3DStageForFloor();
    if (l_pStage || !l_jFloorStage.is_null()) {
        toms::perf::cScope l_oP(toms::perf::section::g_pszUpdateStage3D);
        if (!m_upBattleStage) m_upBattleStage = f_MakeStage();
        m_upBattleStage->f_Request(l_pStage ? *l_pStage : l_jFloorStage, m_strAssetDir, m_bBattle3DWait);
    }
    if (m_upBattleStage) {
        toms::perf::cScope l_oP(toms::perf::section::g_pszUpdateStage3D);
        std::string l_strWhy;
        if (!m_upBattleStage->f_Poll(l_strWhy)) std::fprintf(stderr, "[battle3d] no 3D stage (only darkness behind the fight): %s\n", l_strWhy.c_str());
    }
    if (l_pStage && l_uDeviceW > 0 && l_uDeviceH > 0 && m_upBattleStage->f_ReadyFor(l_pStage->dump())) {
        toms::perf::cScope l_oP(toms::perf::section::g_pszRenderStageBattle);
        const sViewFit l_oFit = f_Fit(l_uDeviceW, l_uDeviceH);
        const cGame::sBattle3DCamera l_oGc = l_oG.f_Battle3DCamera(l_oFit.m_v2Device, l_oFit.m_v4Canvas);
        cBattleStage::sCamera l_oCam;
        l_oCam.m_v3Eye = l_oGc.m_v3Eye;
        l_oCam.m_v3Look = l_oGc.m_v3Look;
        l_oCam.m_fFovYDeg = l_oGc.m_fFovYDeg;
        l_oCam.m_fDim = l_oGc.m_fDim;
        l_oCam.m_fMoon = l_oGc.m_fMoon;
        l_oCam.m_bLight = l_oG.f_Battle3DLight();
        f_ApplyGfx(l_oG, l_uDeviceW, l_uDeviceH, l_oCam);   // Settings > Graphics (docs/engine/27)
        for (const cGame::sBattle3DLight& l_oL : l_oG.f_Battle3DLights())
            l_oCam.m_vPoints.push_back({l_oL.m_v3Pos, l_oL.m_v3Color, l_oL.m_fIntensity, l_oL.m_fRange});
        const glm::mat4 l_mat4Vp = m_upBattleStage->f_Draw(l_iDtMs / 1000.0f, l_uDeviceW, l_uDeviceH, l_oCam, l_oG.f_Battle3DShadows());
        l_oG.f_SetBattle3DView(true, l_mat4Vp, l_oFit.m_v2Device, l_oFit.m_v4Canvas);
        l_oOut.m_bShown = true;
    } else {
        l_oG.f_SetBattle3DView(false, glm::mat4(1.0f), glm::vec2(0.0f), glm::vec4(0.0f));
        if (m_upBattleStage) m_upBattleStage->f_HiddenFrame();
    }
    // A stage still on its way (loading): darkness meanwhile.
    l_oOut.m_bComing = l_pStage && !l_oOut.m_bShown && !(m_upBattleStage && m_upBattleStage->f_Failed(l_pStage->dump()));
    l_oG.f_SetBattle3DComing(l_oOut.m_bComing);
    return l_oOut;
}

// The 3D town made ready while the main screen shows, so it is there when it is opened (docs/gameplay/39 §4.0); a climb
// started, the title: freed. Not in a scripted run, which waits for its files anyway.
void cGameSession::f_TownAhead() {
    cGame& l_oG = *m_upGame;
    const nlohmann::json& l_jTown = l_oG.f_TownStageAhead();
    if (l_jTown.is_null()) {
        if (m_upTownStage) m_upTownStage->f_Shutdown();
        m_upTownStage.reset();
        return;
    }
    if (l_oG.f_TownShown() || m_bBattle3DWait) return;   // (shown: f_RenderWalkStage loads it)
    if (!m_upTownStage) m_upTownStage = f_MakeStage();
    m_upTownStage->f_Request(l_jTown, l_oG.f_TownStageKey(), m_strAssetDir, false);
    std::string l_strWhy;
    if (!m_upTownStage->f_Poll(l_strWhy)) std::fprintf(stderr, "[walk3d] the town cannot load: %s\n", l_strWhy.c_str());
}

// Walking a floor in 3D (docs/gameplay/24; there is no 2D map): its model made and loaded as soon as the floor is
// entered, drawn while the walking scene is on the screen (the same views: never with the battle's stage or the
// title's scene). Scripted runs wait for it (their pictures never depend on the disk's speed).
cGameSession::sSceneShown cGameSession::f_RenderWalkStage(bool l_bOtherScene, int l_iDtMs, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    cGame& l_oG = *m_upGame;
    f_TownAhead();
    sSceneShown l_oOut;
    // (the game keeps the row and its key, made again only when the floor changes: no json made or turned to text a frame)
    static const nlohmann::json l_jNoWalk;
    const bool l_bTitle = m_upTitleScene && l_oG.f_TitleOpen();
    const nlohmann::json& l_jWalk = l_bTitle ? l_jNoWalk : l_oG.f_Walk3DStage();
    std::unique_ptr<cBattleStage>& l_upStage = l_oG.f_TownShown() ? m_upTownStage : m_upWalkStage;   // (the floor stays loaded behind the town)
    const std::string& l_strWalkKey = l_oG.f_Walk3DStageKey();
    if (!l_jWalk.is_null()) {
        if (!l_upStage) l_upStage = f_MakeStage();
        {
            toms::perf::cScope l_oP(toms::perf::section::g_pszUpdateStage3D);
            l_upStage->f_Request(l_jWalk, l_strWalkKey, m_strAssetDir, m_bBattle3DWait);
        }
        std::string l_strWhy;
        if (!l_upStage->f_Poll(l_strWhy)) std::fprintf(stderr, "[walk3d] the floor cannot load: %s\n", l_strWhy.c_str());
        if (!l_bOtherScene && l_uDeviceW > 0 && l_uDeviceH > 0 && l_oG.f_WalkSceneShown() && l_upStage->f_ReadyFor(l_strWalkKey)) {
            toms::perf::cScope l_oP(toms::perf::section::g_pszRenderStageWalk);
            const cGame::sWalk3DCamera l_oWc = l_oG.f_Walk3DCamera(l_iDtMs / 1000.0f);
            const cBattleStage::sCamera l_oCam = f_WalkCamera(l_oG, l_oWc, l_iDtMs, l_uDeviceW, l_uDeviceH);
            f_CullWalkWalls(*l_upStage, l_oG, l_oWc, l_oCam, l_uDeviceW, l_uDeviceH);
            const glm::mat4 l_mat4Vp = l_upStage->f_Draw(l_iDtMs / 1000.0f, l_uDeviceW, l_uDeviceH, l_oCam, l_oG.f_Walk3DShadows());
            const sViewFit l_oFit = f_Fit(l_uDeviceW, l_uDeviceH);
            l_oG.f_SetWalk3DView(true, l_mat4Vp, l_oFit.m_v2Device, l_oFit.m_v4Canvas);
            l_oOut.m_bShown = true;
            l_oOut.m_pStage = l_upStage.get();
        }
    }
    if (!l_oOut.m_bShown) l_oG.f_SetWalk3DView(false, glm::mat4(1.0f), glm::vec2(0.0f), glm::vec4(0.0f));
    l_oOut.m_bComing = !l_bOtherScene && !l_oOut.m_bShown && !l_jWalk.is_null() && l_oG.f_WalkSceneShown() &&
                       !(l_upStage && l_upStage->f_Failed(l_strWalkKey));
    return l_oOut;
}

void cGameSession::f_LayoutUi(int l_iDtMs, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    const sViewFit l_oFit = f_Fit(l_uDeviceW, l_uDeviceH);
    m_upRml->f_SetViewport(l_oFit.m_v4Canvas.x, l_oFit.m_v4Canvas.y, l_oFit.m_v4Canvas.z, l_oFit.m_v4Canvas.w);
    toms::perf::cScope l_oP(toms::perf::section::g_pszUpdateUi);
    f_ApplyLanguageFont();
    m_upUi->f_Sync();
    m_dUiTime += l_iDtMs / 1000.0;
    toms::perf::cScope l_oPr(toms::perf::section::g_pszUpdateUiRml);
    m_upRml->f_Update(m_dUiTime);
}

void cGameSession::f_RenderUi(int l_iDtMs, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    f_LayoutUi(l_iDtMs, l_uDeviceW, l_uDeviceH);
    toms::perf::cScope l_oP(toms::perf::section::g_pszRenderUi);
    m_upRml->f_Render(cBgfxRenderer::m_u16ViewUi);
}

}  // namespace toms::next
