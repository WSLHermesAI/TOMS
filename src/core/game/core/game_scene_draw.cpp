// game_scene_draw.cpp — the per-frame world: draw() (the map, its entities and the player; the UI
// on top is RmlUi -- see game_ui.cpp) and the two ImGui developer tools (F1 debug overlay, F2
// styling spike). Split out of game.cpp 2026-09-13; UI drawing moved to RmlUi 2026-09-27.
#include "perf.h"   // toms::perf: the performance checker (F4)
#include "field_keys.h"    // toms::field: every data field by its constant
#include "imgui_scale.h"   // toms::imgui_scale: the windows' text by the screen
#include "game_internal.h"
#include "job_view.h"
#include "file_gate.h"
#include "overlays.h"
#include "previews.h"
#include "town_view.h"
#include "walk_view3d.h"
#include "battle_system.h"
#include "cinema_system.h"

#include <stb_image.h>   // declarations only (game_assets.cpp has the implementation)
#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>

using namespace toms::game_detail;

void cGame::f_Draw() {
    toms::perf::cScope l_oPerf(toms::perf::section::g_pszRenderGame);
    m_pRen->begin();
    // Title phase (Boot screen): drawn INSTEAD of the world, then nothing else. There is
    // nothing meaningful to show behind it yet, and skipping the world draw keeps the title's
    // layout independent of whatever stage happens to be loaded underneath it.
    if (m_oTitle.f_IsOpen()) { m_oPreviewSys.f_DrawPreviewAnim(); f_EndSprites(); return; }
    // the web: a floor or battle waiting for its files (docs/engine/26 §4.2): nothing of it, only the box (overlay.rml)
    if (m_oFileGate.f_GateShown()) { f_EndSprites(); return; }
    // M7 (first slice): an active ending takes over the whole screen the same way the title does
    // -- nothing behind it is meaningful once a run has actually ended (see triggerEnding()).
    if (m_oOverlays.f_EndingActive()) { m_oPreviewSys.f_DrawPreviewAnim(); f_EndSprites(); return; }
    if (m_oCinema.f_InTown()) { m_pRen->f_SetNode(NODE_STAGE); m_oCinema.f_Draw(); m_oWalkView.f_DrawLoadingCircle(); f_EndSprites(); return; }   // a scene in the town (docs/gameplay/51)
    if (m_oOverlays.f_MainOpen()) {   // the main screen (docs/gameplay/27 §6): outside the tower, no floor behind it, or the 3D town
        if (m_oWorkState.f_On()) { m_pRen->f_SetNode(NODE_STAGE); m_oJobView.f_Draw(); }   // a job or the board: only that (docs/gameplay/50)
        else if (f_TownShown()) { m_pRen->f_SetNode(NODE_STAGE); m_oTown.f_Draw(); m_oWalkView.f_DrawLoadingCircle(); }
        f_EndSprites();
        return;
    }
    if (m_oCinema.f_ShowsPlace()) { m_pRen->f_SetNode(NODE_BATTLE); m_oCinema.f_Draw(); f_EndSprites(); return; }   // a story cinematic (docs/gameplay/48)
    const bool l_bShowStore = m_oOverlays.f_StoreModal();
    // Milestone 7 bugfix (still relevant under Battle System v2): this used to fall back to
    // scanning cs.log for the substring "倒下" to keep the overlay open during the brief post-lose
    // result-pause (cs.active and cs.won are both already false by then). That substring also
    // appears in the WIN message ("...敵人倒下了！" -- the enemy fell down), so after a win was
    // dismissed (cs.won reset to false) the overlay would never actually close, since the old log
    // text still matched. cs.resultPauseMs is the actual, non-fragile signal for "a loss was just
    // resolved and needs its readability beat" -- see finishCombatLose() and update()'s own
    // comment on this countdown.
    const bool l_bShowBattle = !l_bShowStore && (m_iHideMask & 1) == 0 && (m_oCs.m_bActive || m_oCs.m_bWon || m_oCs.m_iResultPauseMs > 0);
    const bool l_bShowTalk   = !l_bShowStore && !l_bShowBattle && (m_iHideMask & 2) == 0 && m_oOverlays.f_TalkShown();
    const bool l_bShowWalk   = !l_bShowStore && !l_bShowBattle && !l_bShowTalk;   // the player menu draws over the map

    // ---- walking scene: the floor in 3D (game_walk3d.cpp, docs/gameplay/24): the host drew its walls and ground; its
    // objects stand on it (each draws itself by status: map_objects.h). Still loading: nothing, the loading circle ----
    if (l_bShowWalk && m_oWalk.m_bWalk3DOn) {
        m_pRen->f_SetNode(NODE_STAGE);
        { toms::perf::cScope l_oP(toms::perf::section::g_pszRenderWalk3D); m_oWalkView.f_DrawWalk3D();
          m_oCinema.f_DrawOnFloor(m_oS3.m_fPaintedHeroHeight, [this](float l_fX, float l_fZ) { return m_oWalkView.f_GroundY(l_fX, l_fZ); });
          if (!f_CinemaShows() || m_oMiniMap.f_Split()) m_oWalkView.f_DrawWalk3DTools(); }   // (a cinematic's floor shot: only the floor)
        m_oPreviewSys.f_DrawStylingSpikeBackdrop();
    }
    // Battle / dialogue / inventory / store: the RmlUi documents fill the screen, no world behind. A weapon with battle
    // clips draws the player's character and the weapon where the battle screen's player picture would be.
    if (l_bShowBattle) { toms::perf::cScope l_oP(toms::perf::section::g_pszRenderBattle); m_oBattleSys.f_DrawBattleRig(); m_oCinema.f_DrawWatching(); }
    m_oWalkView.f_DrawLoadingCircle();
    m_oPreviewSys.f_DrawPreviewAnim(); f_EndSprites();
}

// The frame's sprites to bgfx (their batches), timed (docs/engine/25).
void cGame::f_EndSprites() {
    toms::perf::cScope l_oPerf(toms::perf::section::g_pszRenderSpriteSubmit);
    m_pRen->end();
}

// ---------------------------------------------------------------------------------------------
// ImGui developer tools -- compiled on BOTH desktop and web: the font-scale setter, the F1 debug
// overlay and the F2 styling spike. The ImGui backend is bgfx (src/engine/src/imgui_bgfx.*),
// driven by GameSession on both platforms. Nothing here touches gameplay
// state a player sees unless they press F1/F2, so the browser build behaves exactly as before.
void cGame::f_ApplyUiSettings() {
    // settings "uiFontScale" (Debug: gameplay > Font size) x the screen's size: as easy to read at 4K as at 720p
    toms::imgui_scale::f_Apply(std::clamp(m_oSettings.m_fUiFontScale, 0.75f, 4.0f));
}

void cGame::f_DrawDebugOverlay() {
    ImGui::SetNextWindowSize(toms::imgui_scale::f_WindowSize(340.0f, 0.0f), ImGuiCond_FirstUseEver);
    ImGui::Begin("TOMS Debug (F1 to toggle)");
    ImGui::Text("State: %s", toms::f_ToString(f_CurrentState()));
    ImGui::Text("Stage: %s", m_strCurStage.c_str());
    ImGui::Separator();
    ImGui::TextUnformatted("Player stats (hand-trace bestiary fights live)");
    ImGui::SliderInt("HP", &m_oPl.m_iHp, 0, m_oPl.m_iMaxhp > 0 ? m_oPl.m_iMaxhp : 999);
    ImGui::SliderInt("Max HP", &m_oPl.m_iMaxhp, 1, 999);
    ImGui::SliderInt("ATK", &m_oPl.m_iAtk, 0, 99);
    ImGui::SliderInt("DEF", &m_oPl.m_iDef, 0, 99);
    ImGui::SliderInt("Level", &m_oPl.m_iLv, 1, 20);
    ImGui::SliderInt("EXP", &m_oPl.m_iExp, 0, 999);
    ImGui::SliderInt("Gold", &m_oPl.m_iGold, 0, 999);
    ImGui::Separator();
    if (m_pRen) {
        static const char* l_arrNodeNames[] = { "All", "Stage", "Char", "Talk", "Battle", "Store" };
        static int l_iNodeSel = 0;
        if (ImGui::Combo("Node filter (diagnostic)", &l_iNodeSel, l_arrNodeNames, IM_ARRAYSIZE(l_arrNodeNames)))
            m_pRen->f_SetNodeFilter((uint8_t)l_iNodeSel);
    }
    ImGui::Separator();
    {
        toms::sGameplayDebugFrame l_oF;   // the view's settings (the same rows as System > Debug: gameplay)
        l_oF.m_bFirstPerson = m_oGameplayDebug.f_FirstPerson();
        l_oF.m_fBackNow = m_oWalk.m_fFpBackNow;
        m_oGameplayDebug.f_DrawControls(l_oF);
    }
    ImGui::Separator();
    ImGui::TextWrapped("Last combat log: %s", m_oCs.m_strLog.empty() ? "(none)" : m_oCs.m_strLog.c_str());
    ImGui::Text("Inventory: %d item(s)", (int)m_oPl.m_vInv.size());
    ImGui::End();
}
