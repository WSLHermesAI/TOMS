#include "perf.h"   // toms::perf: the performance checker (F4)
#include "text_keys.h"     // toms::<GROUP>_TEXT: every line of text by its key
// game.cpp — implementation of Game.
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game.h"
#include "node.h"   // 2D scene-graph Node (parent/child + local/world transform)
#include "scene.h"  // render binding: GameObject / SpriteNode / TextNode / FullScreenSplash

// Shared file-local helpers (C4 / trParam / readJsonFile / cellSprite / entSprite) now live in
// game_helpers.h as inline definitions, since the 2026-09-13 refactor split
// the rest of this file into game_*.cpp units that need the same helpers.
#include "game_helpers.h"
#include "game_condition.h"   // GameConditionContext (condition.h adapter)

using namespace toms::game_detail;

// The scene graph's TextNode has no text renderer in this game (all text is RmlUi).
namespace toms { cTextNode::DrawFn cTextNode::m_fnDraw = nullptr; }
#include "renderer.h"   // Renderer = the bgfx renderer (src/game/compat/renderer.h), desktop and web
#include "event_bus.h"   // toms::EventBus — see Game::resolveCombatRound / Game::movePlayer
#include "condition.h"   // toms::evaluate / toms::ConditionContext — see GameConditionContext below
#include "story_controller.h" // toms::advanceStoryBeat / setStoryFlag / hasStoryFlag
#include "encounter.h"   // toms::resolveEncounterKind / toms::EncounterKind — see Game::movePlayer
#ifndef __EMSCRIPTEN__
#include "imgui.h"       // core ImGui API only -- the bgfx backend is src/engine/src/imgui_bgfx.*
#endif

#include <json.hpp>
#include <fstream>
#include <sstream>
#include <cstdio>
#include <ctime>


sQuad cGame::f_SpriteQuad(float l_fX, float l_fY, float l_fW, float l_fH, int l_iLayer, const float l_arrTint[4]) {
    sQuad l_oQ; l_oQ.m_arrRect[0]=l_fX; l_oQ.m_arrRect[1]=l_fY; l_oQ.m_arrRect[2]=l_fW; l_oQ.m_arrRect[3]=l_fH;
    f_SpriteUV(l_iLayer, l_oQ.m_arrUv);
    // A trimmed sprite in the prebuilt atlas covers only part of its tile: shrink the quad to match.
    if (l_iLayer >= 0 && l_iLayer < (int)m_oSprites.m_vSpriteTrim.size()) {
        const std::array<float, 4>& l_arrT = m_oSprites.m_vSpriteTrim[l_iLayer];
        l_oQ.m_arrRect[0] = l_fX + l_arrT[0] * l_fW; l_oQ.m_arrRect[1] = l_fY + l_arrT[1] * l_fH; l_oQ.m_arrRect[2] = l_arrT[2] * l_fW; l_oQ.m_arrRect[3] = l_arrT[3] * l_fH;
    }
    l_oQ.m_arrTint[0]=l_arrTint[0]; l_oQ.m_arrTint[1]=l_arrTint[1]; l_oQ.m_arrTint[2]=l_arrTint[2]; l_oQ.m_arrTint[3]=l_arrTint[3];
    return l_oQ;
}


// The design canvas changed (the screen turned): the floor's 3D camera fits the new shape by itself (the host's
// projection), nothing to move here.
void cGame::f_CanvasChanged() {}

std::vector<int> cGame::f_StoreTabIndices() const {
    // The tab is the item's type (data/items.json): 0 consumables, 1 weapons, 2 armor, 3 talents.
    std::vector<int> l_vOut;
    for (int l_iI = 0; l_iI < (int)m_oShop.m_vStoreItems.size(); l_iI++) {
        const std::string l_strType = m_oItems.f_Type(m_oShop.m_vStoreItems[l_iI].m_strId);
        const int l_iTab = l_strType == "weapon" ? 1 : l_strType == "armor" ? 2 : l_strType == "talent" ? 3 : 0;
        if (l_iTab == m_oShop.m_iStoreTab) l_vOut.push_back(l_iI);
    }
    return l_vOut;
}


// Milestone 9: opens the Yes/No confirm instead of transitioning immediately -- see
// stairsConfirmOpen_'s declaration in game.h for why.
void cGame::f_RequestStageTransition(const std::string& l_strTarget, bool l_bIsUp) {
    m_oTravel.m_strStairsConfirmGoEvent.clear();
    m_oTravel.m_bStairsConfirmOpen = true;
    m_oTravel.m_bStairsConfirmIsUp = l_bIsUp;
    m_oTravel.m_strStairsConfirmTarget = l_strTarget;
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
}

void cGame::f_ConfirmStageTransition() {
    if (!m_oTravel.m_bStairsConfirmOpen) return;
    std::string l_strTarget = m_oTravel.m_strStairsConfirmTarget;
    bool l_bIsUp = m_oTravel.m_bStairsConfirmIsUp;
    m_oTravel.m_bStairsConfirmOpen = false;
    m_oTravel.m_strStairsConfirmTarget.clear();
    if (f_ClimbStairs(l_strTarget, l_bIsUp)) return;   // a climb: its last floor's stairs up clear the chapter (docs/gameplay/27 §3.1)
    if (m_oTower.m_oClimb.m_bOn) m_oTower.m_oClimb.m_setFloors.insert(l_strTarget);
    // Q7: taking stairs a finished event opened finishes their "go to the stairs" event.
    const std::string l_strGo = m_oTravel.m_strStairsConfirmGoEvent;
    m_oTravel.m_strStairsConfirmGoEvent.clear();
    if (!l_strGo.empty() && m_oRun.f_EventStarted(l_strGo) && !m_oRun.f_EventFinished(l_strGo)) f_FinishEvent(l_strGo);
    // M9 (stair alignment): climbing up lands on the new floor's OWN stairs_down (the matching
    // physical stairwell coming from below); going down lands on its stairs_up (arriving from
    // above) -- see docs/story/STAIR_ALIGNMENT.md.
    f_LoadStage(l_strTarget, l_bIsUp ? eStageArrival::FromBelow : eStageArrival::FromAbove);
    // A floor change is the run's natural checkpoint: write/refresh the slot immediately
    // (rather than waiting for the throttled autosave) so the Continue list is always current.
    f_SaveCurrentRun();
}

void cGame::f_CancelStageTransition() {
    m_oTravel.m_bStairsConfirmOpen = false;
    m_oTravel.m_strStairsConfirmTarget.clear();
    m_oAudio.f_Play(toms::key::g_pszSfxCloseUi);
}




#ifndef __EMSCRIPTEN__


#endif


void cGame::f_NewGame(int l_iSlot) {
    // A new game is a genuinely fresh run: default stats and wiped story/entity/meta progress.
    m_oPl = sPlayer();
    m_oPl.m_iMaxhp = m_iStartingHp; m_oPl.m_iHp = m_iStartingHp; m_oPl.m_iAtk = m_iStartingAtk; m_oPl.m_iDef = m_iStartingDef; m_oPl.m_iGold = 0; m_oPl.m_iExp = 0; m_oPl.m_iLv = 1;
    m_oPl.m_vInv = {toms::field::g_pszPotionRed, toms::field::g_pszPotionBlue, toms::field::g_pszExpUp};
    f_ResetAttrs();
    m_oGear.f_Equipped() = toms::sEquippedSet{};
    m_oGear.f_Owned().clear();
    m_oWeaponLevels.f_Exp().clear();               // every weapon back to Lv 1
    m_oWeaponLevels.f_Levels().clear();
    f_OwnGear(m_pszStartingWeapon, true);   // the bow, worn from the start (not "new" in the gear menu)
    m_oMenuState.m_bNewsStore = m_oMenuState.m_bNewsGear = m_oMenuState.m_bNewsEvents = false;
    m_oMenuState.m_nEventLogSeen = 0;
    m_oPl.m_iX = 1; m_oPl.m_iY = 1;
    m_mapEntityStatus.clear();
    m_mapFogSeen.clear();   // a new run: every floor in the fog again
    m_mapWalked.clear();
    m_mapWalkedWidth.clear();
    m_mapFogSeenWidth.clear();
    m_oWalk.m_iFogSeenVersion++;
    m_oRun.f_Reset();   // S3: a new game is a fresh run -- choices/counters/side stories/floors/deaths
    m_mapMissionTrackers.clear();
    m_oMeta = toms::sMetaSaveData{};
    m_vNotifications.clear();
    m_oCs = sCombatState{};
    m_oDlg.m_bInDialogue = false; m_oDlg.m_vDlgChoices.clear(); m_oDlg.m_strDlgNode = "root";
    if (m_oMenuState.m_bInGameMenuOpen) f_ClosePlayerMenu();
    m_oShop.m_bStoreOpen = false; m_oShop.m_bStoreUnlockDlg = false; m_oShop.m_bStoreFromMenu = false;
    m_oTravel.m_bStageSelectOpen = false; m_oTravel.m_bStairsConfirmOpen = false;
    m_oSave.m_iPlayTimeSec = 0;
    m_oSave.m_bSlotReadOnly = false;
    if (l_iSlot < 0) {
        // A test scenario (docs/gameplay/08_TEST_SCENARIOS.md): no slot, and nothing is ever written.
        m_oSave.m_iActiveSlot = 0;
        m_oSave.m_bSlotReadOnly = true;
    } else if (l_iSlot > 0) {
        // Explicit slot (the Continue page's "start a new game in this empty slot?" answer).
        m_oSave.m_iActiveSlot = l_iSlot;
    } else {
        // Prefer a free slot; when every slot is taken, reuse slot 1 rather than refusing to
        // start (the Continue page still lists all of them, so nothing is silently destroyed).
        int l_iFree = toms::f_FirstEmptySlot(toms::f_DefaultSaveDir(), m_oTitle.f_SlotCount());
        m_oSave.m_iActiveSlot = (l_iFree > 0) ? l_iFree : 1;
    }
    // S3.5: with the tower data present the run starts on its first floor (F01), so progression,
    // the counter and the save all speak floor ids; otherwise the historical starting stage.
    f_LoadStage(f_FloorMode() ? m_oFloors.f_At(1).m_strId : std::string("stage01"));
    if (l_iSlot >= 0) f_SaveCurrentRun();
    m_oTitle.f_Close();
    m_oTitle.f_SetRunInProgress(true);
    m_oTower.m_oClimb = sClimb{}; m_oTower.m_oTally = sTally{}; m_oTower.m_bNoStamina = false;
    if (l_iSlot >= 0 && m_oData.m_oTowerRules.m_bOn) f_OpenMainScreen();   // the main screen first; chapter 1 is the tutorial (docs/gameplay/27 §6)
}


void cGame::f_Update(int l_iDtMs) {
    toms::perf::cScope l_oPerf(toms::perf::section::g_pszUpdateGame);
    if (f_UpdateFileGate(l_iDtMs)) return;   // the web: this floor's or battle's files still on their way (docs/engine/26 §4.2)
    f_SyncNodes();               // the node tree follows the title, the floor, a battle (docs/project/14)
    m_oNodes.f_Update(l_iDtMs);
    m_oWalk.m_dIdleClockMs += l_iDtMs;   // the looping clips on the map (each object at its own phase: map_objects.cpp)
    f_StepStamina(l_iDtMs);      // the stamina's real-time clock (docs/gameplay/27 §3.5)
    f_StepScenarioActs();        // a scenario's "acts": UI events by frame (docs/gameplay/30 §6)
    f_MarkWalked();              // the tiles walked, for the mini map (docs/gameplay/29 §3b)
    // Hot reload (setHotReload: the editors, debug builds): files changed on disk are read again, in place. The clips
    // and effects that were playing from a reloaded file start over from its new contents.
    if (m_bHotReload && m_upRes && (m_iHotReloadMs += l_iDtMs) >= 1000) {
        m_iHotReloadMs = 0;
        m_upRes->f_CheckFiles();
    }
    if (m_oPreviews.m_spPreviewAnim && m_oPreviews.m_spPreviewAnim->f_Version() != m_oPreviews.m_iPreviewAnimVer) {
        m_oPreviews.m_iPreviewAnimVer = m_oPreviews.m_spPreviewAnim->f_Version();
        f_StartPreviewClip();
    }
    if (m_oPreviews.m_spPreviewFxFile && m_oPreviews.m_spPreviewFxFile->f_Version() != m_oPreviews.m_iPreviewFxVer) {
        m_oPreviews.m_iPreviewFxVer = m_oPreviews.m_spPreviewFxFile->f_Version();
        if (const toms::fx::sEffect* l_pE = m_oPreviews.m_spPreviewFxFile->f_Find(m_oPreviews.m_strPreviewFxName)) m_oPreviews.m_oPreviewFx.f_Play(l_pE, l_pE->m_uSeed ? l_pE->m_uSeed : 1u);
        else m_oPreviews.m_oPreviewFx.f_Stop(true);
    }
    { toms::perf::cScope l_oP(toms::perf::section::g_pszUpdateMapObjects); m_oFloor.f_Update(l_iDtMs); }   // the floor's objects: a door's opening clip plays out, ...
    f_UpdateBehaviors(l_iDtMs);   // the monsters that move by a behaviour (docs/gameplay/31)
    if (!m_vResourceMessages.empty() && !m_oTitle.f_IsOpen()) {   // missing files, said once the map shows (resourceMissing)
        for (const std::string& l_strM : m_vResourceMessages) m_vNotifications.push_back({l_strM, 6000});
        m_vResourceMessages.clear();
    }
    if (!m_oPreviews.m_strPreviewMeshSprite.empty()) m_oPreviews.m_dPreviewMeshMs += l_iDtMs;   // --mesh-test: the wave's clock
    const int l_iBattleDt = f_BattleFrame(l_iDtMs);   // the battle's time: 0 in a hit stop, slower in slow motion (docs/gameplay/15)
    { toms::perf::cScope l_oP(toms::perf::section::g_pszUpdateBattleRig); f_UpdateBattleRig(l_iBattleDt); }   // the bow and the player's character on the battle screen (battleRigState)
    { toms::perf::cScope l_oP(toms::perf::section::g_pszUpdateMonsterRig); f_UpdateMonsterRig(f_CellIntroOn() ? l_iDtMs : l_iBattleDt); }  // the monster (alone in the first danger's moment): idle, attack, hurt, die (monster_battle.anim)
    { toms::perf::cScope l_oP(toms::perf::section::g_pszUpdateBattleFx); f_UpdateBattleFx(l_iDtMs); }    // the weapon's particles (battle.particle)
    { toms::perf::cScope l_oP(toms::perf::section::g_pszUpdateBackdrop); f_UpdateBattleBackdrop(l_iDtMs); }   // the battle's background keeps moving through a hit stop
    if (m_oPreviews.m_oPreviewRig.f_Character() || m_oPreviews.m_oPreviewRig.f_Held()) {   // --anim with --held: both clips, one clock
        m_oPreviews.m_oPreviewRig.f_Update(l_iDtMs);
        for (const std::string& l_strE : m_oPreviews.m_oPreviewRig.f_TakeEvents()) std::fprintf(stderr, "[anim] event %s\n", l_strE.c_str());
    }
    for (toms::anim::cAnimPlayer& l_oP : m_oPreviews.m_vPreviewCrowd) { l_oP.f_Update(l_iDtMs); l_oP.f_TakeEvents(); }   // --anim-crowd
    if (m_oPreviews.m_oPreviewPlayer.f_Clip()) {   // --anim preview: advances with the game clock, logs its events
        m_oPreviews.m_oPreviewPlayer.f_Update(l_iDtMs);
        for (const std::string& l_strE : m_oPreviews.m_oPreviewPlayer.f_TakeEvents()) std::fprintf(stderr, "[anim] event %s\n", l_strE.c_str());
    }
    if (m_oPreviews.m_oPreviewFx.f_Effect()) {     // --fx preview: a one-shot effect plays again after a short pause
        m_oPreviews.m_oPreviewFx.f_Update(l_iDtMs / 1000.0f);
        if (m_oPreviews.m_oPreviewFx.f_Finished() && (m_oPreviews.m_fPreviewFxIdle += l_iDtMs / 1000.0f) >= 0.5f) {
            m_oPreviews.m_oPreviewFx.f_Play(m_oPreviews.m_oPreviewFx.f_Effect(), m_oPreviews.m_oPreviewFx.f_Seed());
            m_oPreviews.m_fPreviewFxIdle = 0;
        }
    }
    // S3.5 (c): the act card fades out on its own; everything it shows is also on screen elsewhere
    // (the HUD carries the floor), so a player who ignores it loses nothing.
    if (m_oTravel.m_fChapterCardMs > 0.0f) m_oTravel.m_fChapterCardMs = std::max(0.0f, m_oTravel.m_fChapterCardMs - (float)l_iDtMs);
    // The player menu's Events tab: an entry that appears or finishes lights a dot on ≡ (and on the
    // tab) and says so once. A load or a new game only takes the count (eventLogSeen_ = 0 there).
    // Looked at twice a second, not every frame: the log is made in full (every chapter and event with its texts), 5.6 ms a
    // frame in the debug build with a save well into the story (docs/engine/25 §4b); a dot half a second later is the same.
    m_oMenuState.m_iEventLogCheckMs += l_iDtMs;
    if (!m_oTitle.f_IsOpen() && (m_oMenuState.m_nEventLogSeen == 0 || m_oMenuState.m_iEventLogCheckMs >= m_iEventLogCheckEveryMs)) {
        m_oMenuState.m_iEventLogCheckMs = 0;
        toms::perf::cScope l_oP(toms::perf::section::g_pszUpdateEventLog);
        const size_t l_nSig = f_EventLogSignature();   // (counted, not made: f_EventLog made every text, 20 ms on a phone)
#ifndef NDEBUG   // the Debug build checks the count against the log made in full
        { size_t l_nFull = 0; for (const sLogEntry& l_oE : f_EventLog(true)) l_nFull += l_oE.m_bDone ? 1000 : 1;
          if (l_nFull != l_nSig) std::fprintf(stderr, "[events] the log's count %zu is not the full log's %zu (f_EventLogSignature)\n", l_nSig, l_nFull); }
#endif
        if (m_oMenuState.m_nEventLogSeen == 0) m_oMenuState.m_nEventLogSeen = l_nSig + 1;
        else if (l_nSig + 1 != m_oMenuState.m_nEventLogSeen) {
            m_oMenuState.m_nEventLogSeen = l_nSig + 1;
            if (!(m_oMenuState.m_bInGameMenuOpen && m_oMenuState.m_eMenuTab == eMenuTab::Events)) m_oMenuState.m_bNewsEvents = true;
            const std::string l_strMsg = m_oLocale.f_Tr(toms::EVENTS_TEXT::g_pszUpdated);   // once, however many entries changed together
            if (std::none_of(m_vNotifications.begin(), m_vNotifications.end(), [&](const auto& l_oN) { return l_oN.first == l_strMsg; }))
                f_PushNotification(l_strMsg);
        }
    }
    // Title phase: the run's clock only advances while actually playing, and a changed run is
    // flushed to its slot on a throttle (see kAutosaveIntervalMs) rather than on every event --
    // one atomic write per few seconds instead of one per pickup.
    if (m_oTitle.f_IsOpen()) {
        if (m_oSave.m_bSaveDirty && !m_oTitle.f_RunInProgress()) m_oSave.m_bSaveDirty = false;   // nothing to save yet
    } else {
        m_oSave.m_iPlayTimeSec += l_iDtMs / 1000;
        if (m_oSave.m_bSaveDirty) {
            m_oSave.m_iSaveFlushMs += l_iDtMs;
            if (m_oSave.m_iSaveFlushMs >= m_iAutosaveIntervalMs) { m_oSave.m_iSaveFlushMs = 0; f_SaveCurrentRun(); }
        } else {
            m_oSave.m_iSaveFlushMs = 0;
        }
    }
    // Battle System v2: both bars auto-move continuously and independently, and the enemy fires
    // on its own fixed real-time clock -- none of this waits on player input, so it all just ticks
    // every frame combat is active. See CombatState's comment in game.h for the full model.
    m_oTimers.f_Update(l_iDtMs);   // delayed calls (the battle's damage numbers); a gone owner's never run
    for (auto& l_oP : m_oCs.m_vPopups) { l_oP.m_iAgeMs += l_iDtMs; l_oP.m_oRise.f_Update(l_iDtMs); }
    m_oCs.m_vPopups.erase(std::remove_if(m_oCs.m_vPopups.begin(), m_oCs.m_vPopups.end(),
                                   [](const sCombatState::sPopup& l_oP) { return l_oP.m_oRise.f_Done(); }), m_oCs.m_vPopups.end());
    if (m_oMiniGame.m_bOpen && m_oMiniGame.m_iPhase == 1) {   // a reward event's play (docs/gameplay/07 phase 6)
        m_oMiniGame.m_oPlay.f_Update(l_iDtMs);
        if (m_oMiniGame.m_oPlay.f_Done()) f_FinishMiniGame();
    }
  {   // the battle runs on its own time this frame (Game::battleFrame: hit stop, slow motion)
    toms::perf::cScope l_oPerfBattle(toms::perf::section::g_pszUpdateBattleLogic);
    const int l_iDtMs = m_oCs.m_iFrameDt;
    f_FollowBowPlay();   // (the fight may be waiting: the camera still moves)
    if (m_oCs.m_iHeroDownMs > 0) m_oCs.m_iHeroDownMs = std::max(0, m_oCs.m_iHeroDownMs - l_iDtMs);   // knocked down (f_KnockDownHero)
    // An attack is playing (docs/gameplay/07_GAMEPLAY_PLAN.md §4): both sides' clocks wait for it.
    const bool l_bAttackPlaying = m_oCs.m_bActive && m_oCombat.f_StepPause(m_oCs, l_iDtMs);   // (combat_system.h)
    // a running combo's marker; the owner 2026-10-30: it runs through a monster's attack pause too
    // (data/battle.json "combo_runs_through_attacks": false brings back the stop)
    auto l_fnStepCombo = [&] {
        if (m_oCs.m_oTouch.f_Running() && m_oCs.m_oTouch.f_Started()) { f_StepTouchPlay(l_iDtMs); return; }   // the weapon's own play
        m_oCs.m_oCombo.f_Update(l_iDtMs);
        for (int l_iP : m_oCs.m_oCombo.f_TakeEntered()) f_ComboHint(l_iP, /*hit=*/false);   // "tap now"
        if (m_oCs.m_oCombo.f_Done()) f_ResolveCombo();
    };
    if (m_oCs.m_bWinPending) {
        // the fight is decided: its end plays (battleFrame, updateBattleRig); nothing else moves on
    } else if (m_oCs.m_bActive && m_oCs.m_oSkill.m_bOn) {   // a move or a special guard (docs/gameplay/16 §6): the fight waits for its show
        m_oCs.m_iClockMs += l_iDtMs;
        f_UpdateSkill(l_iDtMs);
    } else {
    if (l_bAttackPlaying && m_oTuning.m_bComboRunsThroughAttacks && !m_oCs.m_oAtkBar.m_bCooling && f_AttackRunning()) l_fnStepCombo();
    if (m_oCs.m_bActive && l_bAttackPlaying) {   // a run of hits keeps its rhythm through the attack pause (docs/gameplay/16 §4.1)
        bool l_bVolley = false;
        for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) l_bVolley = l_bVolley || (l_oF.m_iVolleyHit > 0 && !l_oF.f_Down() && l_oF.m_iStaggerMs <= 0);
        if (l_bVolley) m_oCs.m_iClockMs += l_iDtMs;   // (its "!" and the guard's timing run on the battle's time)
        for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size() && m_oCs.m_bActive && l_bVolley; l_nI++) {
            sCombatState::sFoe& l_oF = m_oCs.m_vFoes[l_nI];
            if (l_oF.m_iVolleyHit <= 0 || l_oF.f_Down() || l_oF.m_iStaggerMs > 0) continue;
            l_oF.m_iVolleyMs -= l_iDtMs;
            if (l_oF.m_iVolleyMs <= 0) f_ResolveEnemyClockFire((int)l_nI);
        }
    }
    // the hero's own hit's pause is part of his attack (the owner, 2026-12-03: "while player is during attack, monster still
    // can update his power bar, not stop"): the monsters' clocks fill on; a full one waits for the attack (f_HeroAttackBusy)
    if (m_oCs.m_bActive && l_bAttackPlaying && m_oCombat.f_FoesFillInPause(m_oCs)) f_StepFoes(l_iDtMs);
    if (m_oCs.m_bActive && !l_bAttackPlaying) {
        auto l_fnStepBar = [&](sCombatState::sAutoBar& l_oBar, const toms::sPowerBarParams& l_oZ) {
            if (l_oBar.m_bCooling) {
                l_oBar.m_iCooldownMs -= l_iDtMs;
                if (l_oBar.m_iCooldownMs <= 0) { l_oBar.m_bCooling = false; l_oBar.m_fPos = 0.0f; l_oBar.m_iDir = 1; l_oBar.m_fLegMs = 0.0f; }
                return;
            }
            l_oBar.m_fLegMs += (float)l_iDtMs;
            float l_fT = l_oZ.m_fRampTime > 0.0f ? std::min(1.0f, l_oBar.m_fLegMs / 1000.0f / l_oZ.m_fRampTime) : 1.0f;
            // cubic ease-in, same curve as a manual charge; data/battle.json scales its slow start and its top speed apart
            const float l_fV0 = l_oZ.m_fV0 * m_oTuning.m_fBarSlowScale, l_fVmax = std::max(l_fV0, l_oZ.m_fVmax * m_oTuning.m_fBarFastScale);
            float l_fSpeed = l_fV0 + (l_fVmax - l_fV0) * (l_fT * l_fT * l_fT);
            float l_fSpan = 2.0f * l_oZ.m_fRedOuter;
            l_oBar.m_fPos += (float)l_oBar.m_iDir * l_fSpeed * (l_iDtMs / 1000.0f);
            if (l_oBar.m_fPos > l_fSpan) { l_oBar.m_fPos = l_fSpan; l_oBar.m_iDir = -1; l_oBar.m_fLegMs = 0.0f; }
            if (l_oBar.m_fPos < 0.0f)  { l_oBar.m_fPos = 0.0f;  l_oBar.m_iDir = 1;  l_oBar.m_fLegMs = 0.0f; }
        };
        if (m_oCs.m_bActive) m_oCs.m_iClockMs += l_iDtMs;   // the battle's own time (its event log)
        // Battle v3 (docs/gameplay/07 phase 1): the attack side is the point play. Cooling after an attack; then charge builds up
        // while it waits; a running combo moves its marker, and the enemy waits for it (the owner's rule, §4).
        if (m_oCs.m_oAtkBar.m_bCooling) {
            m_oCs.m_oAtkBar.m_iCooldownMs -= l_iDtMs;
            if (m_oCs.m_oAtkBar.m_iCooldownMs <= 0) { m_oCs.m_oAtkBar.m_bCooling = false; m_oCs.m_iChargeMs = 0; }
            if (!m_oCs.m_oTouch.f_Running()) m_oCs.m_oTouch.f_Update(l_iDtMs);   // the last play's marks fade
        } else if (f_AttackRunning()) {
            l_fnStepCombo();
        } else {
            const std::string l_strKey = m_oGear.f_WeaponKey();
            m_oCs.m_iChargeMs = std::min(m_oCs.m_iChargeMs + l_iDtMs, std::max(1, m_oTuning.m_oWeaponPlay.f_Get(l_strKey).m_iChargeMs));
            // the weapon's own play: armed when the attack is ready (the bow waits over the target for its pull and
            // follows the target until then; the sword and the staff start at once, 16 §3)
            const bool l_bCanPay = m_oCs.m_ePace != toms::ePace::Stamina || m_oCs.m_fStamina >= (float)m_oTuning.m_oPaceSettings.m_iAttackCost;
            const glm::vec4 l_v4Area = f_TouchArea();
            const bool l_bMoved = std::fabs(l_v4Area.x - m_oBView.m_v4TouchArmedArea.x) + std::fabs(l_v4Area.y - m_oBView.m_v4TouchArmedArea.y) > 4.0f;
            // not before a boss's introduction is over (its arrival from the dark, its banner; the owner, 2026-11-25: the staff's
            // circles showed before it), nor while a sequence travels or a monster's special attack is introduced
            if (m_oCs.m_bActive && !m_oCs.m_bWinPending && l_bCanPay && m_oBView.m_bBattleBoxesKnown && !f_HeroDown() && !f_CellIntroOn() && f_BattlePlayType() != toms::ePlayType::eTRACK &&
                !f_FoeReadyToFire() &&   // a monster held for the last attack strikes first (attack_holds_foe_fire)
                (!m_oCs.m_oTouch.f_Running() || (!m_oCs.m_oTouch.f_Started() && l_bMoved)))
                f_ArmTouchPlay(false, toms::f_ComboSettings(m_oTuning.m_oWeaponPlay.f_Get(l_strKey), m_oWeaponLevels.f_Level(l_strKey)).m_iPoints);
        }
        l_fnStepBar(m_oCs.m_oDefBar, toms::f_EffectiveDefenseBar(m_oGear.f_Equipped(), m_oData.m_mapEquipmentDefs));

        // stamina refills while no attack runs (the stamina pace, docs/gameplay/13 §6.3)
        if (m_oCs.m_ePace == toms::ePace::Stamina && !f_AttackRunning())
            m_oCs.m_fStamina = std::min((float)m_oTuning.m_oPaceSettings.m_iStaminaMax, m_oCs.m_fStamina + m_oTuning.m_oPaceSettings.m_fStaminaRegenPerS * l_iDtMs / 1000.0f);
        // each monster standing keeps its own clock to its next move (docs/gameplay/13 §4.6, §6.1)
        if (m_oCs.m_bActive) f_StepFoes(l_iDtMs);
    }
    }   // (no skill running)
  }
    // The weapon test arena: when a fight is over (a win dismissed, a loss shown), the next one starts.
    // A boss's sequence (game_gauntlet.cpp): a guard beaten goes straight on to the next fight, no result screen.
    if (m_oGauntlet.m_bOn && m_oGauntlet.m_bAdvance && m_oCs.m_bWon) { m_oGauntlet.m_bAdvance = false; f_DismissVictory(); }
    if (m_oArena.m_bOn && !m_oCs.m_bActive && !m_oCs.m_bWon && m_oCs.m_iResultPauseMs <= 0 && !m_oTitle.f_IsOpen()) {
        if (m_oArena.m_bTrial) f_EndWeaponTrialFight();   // the start story: back to the weapon master
        else if (m_oArena.m_bTraining && m_oArena.m_iFights >= m_oArena.m_iFightsMax) f_EndTraining();   // the training ground's run is over
        else f_ArenaNextFight();
    }
    // The result-pause countdown must run regardless of cs.active: finishCombatLose() sets
    // active=false in the same call that starts this pause, so gating on cs.active would freeze
    // it forever and leave a stale "you fell" message stuck in cs.log (which -- see showBattle's
    // condition -- would keep the battle overlay stuck open permanently after a loss).
    if (m_oCs.m_iResultPauseMs > 0) {
        m_oCs.m_iResultPauseMs -= l_iDtMs;
        if (m_oCs.m_iResultPauseMs <= 0) {
            m_oCs.m_iResultPauseMs = 0;
            // A win keeps its victory text showing until the player dismisses it (cs.won,
            // cleared elsewhere on tap/interact); a loss clears its message now, once the brief
            // pause has had a chance to show it, so showBattle's condition stops holding the
            // battle overlay open.
            if (!m_oCs.m_bActive && !m_oCs.m_bWon) m_oCs.m_strLog = "";
        }
    }
    // store UI timers (toast / shake) tick down regardless of combat
    if (m_oShop.m_iToastTimer > 0) { m_oShop.m_iToastTimer -= l_iDtMs; if (m_oShop.m_iToastTimer < 0) m_oShop.m_iToastTimer = 0; }
    if (m_oShop.m_iShakeTimer > 0) { m_oShop.m_iShakeTimer -= l_iDtMs; if (m_oShop.m_iShakeTimer < 0) m_oShop.m_iShakeTimer = 0; }
    // Milestone 5: notification toasts tick down and expire.
    for (auto& l_pairN : m_vNotifications) l_pairN.second -= l_iDtMs;
    m_vNotifications.erase(
        std::remove_if(m_vNotifications.begin(), m_vNotifications.end(),
                        [](const std::pair<std::string,int>& l_pairN) { return l_pairN.second <= 0; }),
        m_vNotifications.end());
    // Walking by the player's input (toms::cHeroMover): the held arrows repeat, a click-to-move route takes its next
    // step; anything modal ends a route. Its steps come back through its events (f_SetUpMover).
    m_oMover.f_Update(l_iDtMs, f_ModalActive(), [this]() { return f_MoveGrid(); });

}

void cGame::f_SaveFrame(const std::string& l_strPath) {
    m_pRen->f_SavePNG(l_strPath);
}
