// game_input.cpp — input: map clicks (click-to-move), held-direction
// movement, world interaction, and bump-to-fight. Split out of game.cpp 2026-09-13.
#include "text_keys.h"     // toms::<GROUP>_TEXT: every line of text by its key
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "game_internal.h"
#include "actor_cast.h"
#include "cloud/cloud_save.h"
#include "file_gate.h"
#include "floor_rules.h"
#include "game_ui_system.h"
#include "hero_progress.h"
#include "overlays.h"
#include "run_away.h"
#include "story_system.h"
#include "town_view.h"
#include "walk_camera.h"
#include "walk_view3d.h"
#include "battle_system.h"
#include "cinema_system.h"

#include <chrono>

using namespace toms::game_detail;

void cGame::f_HandleTouch(float l_fPx, float l_fPy, int l_iPhase) {
    // Only clicks that no UI element took arrive here (the RmlUi documents handle every button),
    // so the one thing left is the map: click-to-move, or interact on the player's own tile.
    if (!(l_fPx == l_fPx) || !(l_fPy == l_fPy)) return;             // NaN (zero-size canvas)
    if (l_fPx < 0 || l_fPy < 0 || (m_pRen && (l_fPx > (float)m_pRen->f_Width() || l_fPy > (float)m_pRen->f_Height()))) return;   // on the canvas
    if (l_iPhase == 2) m_oFpPad.f_Release();   // let go: a held arrow stops (even if a fight or a box opened meanwhile)
    if (m_oCinemaState.f_Shows()) { if (l_iPhase == 0) m_oCinema.f_Press(); return; }   // a cinematic: a tap goes on (docs/gameplay/48)
    if (f_TownPlays()) { m_oTown.f_Pointer(l_iPhase, l_fPx, l_fPy); return; }   // the 3D town (docs/gameplay/39)
    if (l_iPhase != 0 || m_oOverlays.f_ModalActive()) return;
    if (m_oWalkView.f_FpPadShown() && m_oWalk.m_bWalk3DOn && m_oFpPad.f_Press(m_oWalkView.f_FpPadScreen(), l_fPx, l_fPy)) return;   // the arrows on the screen (docs/gameplay/29 §1)
    if (m_oWalk.m_bWalk3DOn && m_oMiniMap.f_Press(l_fPx, l_fPy)) return;   // the mini map and its - / + (docs/gameplay/29 §3b)
    if (m_oWalk.m_bWalk3DOn && m_oWalkView.f_Camera().f_Press(l_fPx, l_fPy)) return;   // the camera's level (docs/gameplay/45)
    int l_iTx, l_iTy;
    if (f_ScreenToTile(l_fPx, l_fPy, l_iTx, l_iTy)) f_TapTile(l_iTx, l_iTy);
}

// A tile tapped, on the floor or on the split map: he walks there; his own: what is on it
void cGame::f_TapTile(int l_iTx, int l_iTy) {
    if (int l_iFx = 0, l_iFy = 0; m_oWalkView.f_NookFront(l_iTx, l_iTy, l_iFx, l_iFy)) {   // a nook: to the tile before it, then into it
        if (l_iFx == m_oPl.m_iX && l_iFy == m_oPl.m_iY) { f_CancelWalk(); m_oFloorRules.f_MovePlayer(l_iTx - l_iFx, l_iTy - l_iFy); return; }
        l_iTx = l_iFx;
        l_iTy = l_iFy;
    }
    if (l_iTx == m_oPl.m_iX && l_iTy == m_oPl.m_iY) { f_CancelWalk(); m_oFloorRules.f_Interact(); }
    else f_WalkTo(l_iTx, l_iTy);
}

// ---- Walking by the player's input: toms::cHeroMover (hero_mover.h) holds the arrows and the click-to-move route; the
// game hands it the floor (f_MoveGrid) and moves the hero by its rules when it asks (its events) ----

// The floor's signals (floor_rules.h), answered by the game: made with the game (a member's initializer), so they are
// heard from the first step.
std::vector<toms::cSubscription> cGame::f_AnswerFloor() {
    std::vector<toms::cSubscription> l_vS;
    l_vS.push_back(m_oBus.f_Listen<toms::sFightAsked>([this](const toms::sFightAsked& l_oE) { m_oBattleSys.f_StartCombat(l_oE.m_oEnemy, l_oE.m_vParty); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sGauntletAsked>([this](const toms::sGauntletAsked& l_oE) { m_oBattleSys.f_StartGauntlet(l_oE.m_oBoss, l_oE.m_vGuards, l_oE.m_bRounds); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sPacksAsked>([this](const toms::sPacksAsked& l_oE) { m_oBattleSys.f_StartPacks(l_oE.m_vLeads, l_oE.m_vParties); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sGauntletEndAsked>([this](const toms::sGauntletEndAsked&) { m_oBattleSys.f_EndGauntlet(); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sLinkedEventsAsked>([this](const toms::sLinkedEventsAsked& l_oE) { if (l_oE.m_pEntity) m_oStory.f_FireLinkedEvents(*l_oE.m_pEntity); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sEventWakeAsked>([this](const toms::sEventWakeAsked& l_oE) { m_oStory.f_WakeEvent(l_oE.m_strEvent, l_oE.m_iDepth); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sDialogueAsked>([this](const toms::sDialogueAsked& l_oE) { m_oStory.f_StartDialogue(l_oE.m_strNpc); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sStairsAsked>([this](const toms::sStairsAsked& l_oE) { f_RequestStageTransition(l_oE.m_strTo, l_oE.m_bUp); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sHeroStepped>([this](const toms::sHeroStepped&) { m_oProgress.f_StepMp(); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sWallBumped>([this](const toms::sWallBumped& l_oE) {   // a nook's figure has a word (docs/gameplay/44)
        const std::string l_strLine = m_oWalkView.f_BumpNook(l_oE.m_iX, l_oE.m_iY);
        if (!l_strLine.empty()) m_oStory.f_PushNotification(m_oLocale.f_Tr(l_strLine));
    }));
    l_vS.push_back(m_oBus.f_Listen<toms::sQuickKillAsked>([this](const toms::sQuickKillAsked& l_oE) { if (l_oE.m_pAsked) *l_oE.m_pAsked = f_OfferQuickKill(l_oE.m_oEnemy, l_oE.m_vParty); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sFightPayAsked>([this](const toms::sFightPayAsked& l_oE) { if (l_oE.m_pPaid) *l_oE.m_pPaid = m_oStory.f_PayFight(); }));
    return l_vS;
}

// The battle's signals (battle_system.h), answered by the game.
std::vector<toms::cSubscription> cGame::f_AnswerBattle() {
    std::vector<toms::cSubscription> l_vS;
    l_vS.push_back(m_oBus.f_Listen<toms::sFilesNeeded>([this](const toms::sFilesNeeded& l_oE) { m_oFileGate.f_GateOn(l_oE.m_vParts, l_oE.m_bBattle); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sFightSoon>([this](const toms::sFightSoon& l_oE) {
        m_oFileGate.f_AskAhead({toms::download_part::g_pszFight, std::string(toms::download_part::g_pszFoe) + l_oE.m_strMonster});
        m_oCast.f_Ahead(m_oCast.f_Monster(l_oE.m_strMonster));
        m_oCast.f_Ahead(m_oCast.f_Hero(m_oGear.f_Equipped().m_strWeaponId, false));
    }));
    l_vS.push_back(m_oBus.f_Listen<toms::sArenaFightOver>([this](const toms::sArenaFightOver& l_oE) { const bool l_bT = f_ArenaEndFight(l_oE.m_bWon); if (l_oE.m_pTaken) *l_oE.m_pTaken = l_bT; }));
    l_vS.push_back(m_oBus.f_Listen<toms::sArenaNextAsked>([this](const toms::sArenaNextAsked&) { f_ArenaNextFight(); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sClimbFightOver>([this](const toms::sClimbFightOver& l_oE) { m_oStory.f_ClimbFightOver(l_oE.m_bWon); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sClimbDied>([this](const toms::sClimbDied&) { m_oStory.f_ClimbDied(); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sEndingAsked>([this](const toms::sEndingAsked& l_oE) { m_oStory.f_TriggerEnding(l_oE.m_strEnding); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sFloorAsked>([this](const toms::sFloorAsked& l_oE) { f_LoadStage(l_oE.m_strFloor, l_oE.m_bFromBelow ? eStageArrival::FromBelow : eStageArrival::Fresh); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sPlayerMenuCloseAsked>([this](const toms::sPlayerMenuCloseAsked&) { m_oUi.f_ClosePlayerMenu(); }));
    return l_vS;
}

// The signals every system may send (game_events.h), answered by the game.
std::vector<toms::cSubscription> cGame::f_AnswerGame() {
    std::vector<toms::cSubscription> l_vS;
    l_vS.push_back(m_oBus.f_Listen<toms::sSaveAsked>([this](const toms::sSaveAsked&) { m_oUi.f_SaveCurrentRun(); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sFlushSaveAsked>([this](const toms::sFlushSaveAsked&) { f_FlushSave(); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sCloudChosen>([this](const toms::sCloudChosen& l_oE) { f_ChooseCloud(l_oE.m_bCloud); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sSlotSaved>([this](const toms::sSlotSaved& l_oE) { m_oCloud.f_SlotSaved((int64_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(), l_oE.m_bByHand); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sTownCloseAsked>([this](const toms::sTownCloseAsked&) { m_oTown.f_SetOpen(false); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sTitleAsked>([this](const toms::sTitleAsked&) { m_oUi.f_ReturnToTitle(); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sStagePathAsked>([this](const toms::sStagePathAsked& l_oE) { if (l_oE.m_pPath) *l_oE.m_pPath = f_StagePathFor(l_oE.m_strId); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sNoticeConfirmed>([this](const toms::sNoticeConfirmed&) { f_ConfirmNotice(); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sStairsAnswered>([this](const toms::sStairsAnswered& l_oE) { if (l_oE.m_bYes) f_ConfirmStageTransition(); else f_CancelStageTransition(); }));
    return l_vS;
}

// The story's signals (story_system.h), answered by the game.
std::vector<toms::cSubscription> cGame::f_AnswerStory() {
    std::vector<toms::cSubscription> l_vS;
    l_vS.push_back(m_oBus.f_Listen<toms::sStoreAsked>([this](const toms::sStoreAsked&) { m_oUi.f_OpenStore(); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sSmithAsked>([this](const toms::sSmithAsked&) { m_oUi.f_OpenSmith(); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sWeaponBuildAsked>([this](const toms::sWeaponBuildAsked& l_oE) { m_oUi.f_UnlockStoreWeapon(l_oE.m_strWeapon); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sInGameMenuCloseAsked>([this](const toms::sInGameMenuCloseAsked&) { m_oUi.f_CloseInGameMenu(); }));
    l_vS.push_back(m_oBus.f_Listen<toms::sMainScreenAsked>([this](const toms::sMainScreenAsked& l_oE) { if (l_oE.m_bOpen) f_OpenMainScreen(); else f_CloseMainScreen(); if (l_oE.m_bOpen && l_oE.m_bTown) m_oTown.f_SetOpen(true); }));
    return l_vS;
}

void cGame::f_SetUpMover() {
    m_oMover.f_Connect(m_oBus);
    m_oOnHeroFaces = m_oBus.f_Listen<toms::sHeroFaces>([this](const toms::sHeroFaces& l_oE) { m_oWalk.m_v2HeroFace = {l_oE.m_iDx, l_oE.m_iDy}; });
    m_oOnHeroStep = m_oBus.f_Listen<toms::sHeroStepAsked>([this](const toms::sHeroStepAsked& l_oE) {
        if (l_oE.m_bArrow) m_oWalkView.f_MoveByArrow(l_oE.m_iDx, l_oE.m_iDy);   // an arrow: first person turns it
        else m_oFloorRules.f_MovePlayer(l_oE.m_iDx, l_oE.m_iDy);                  // a route's step: on the map
    });
}

toms::sMoveGrid cGame::f_MoveGrid() const {
    toms::sMoveGrid l_oG;
    l_oG.m_iWidth = (int)m_oSt.m_iWidth; l_oG.m_iHeight = (int)m_oSt.m_iHeight;
    l_oG.m_iHeroX = m_oPl.m_iX; l_oG.m_iHeroY = m_oPl.m_iY;
    l_oG.m_bEightWay = m_oSt.f_EightWay();
    l_oG.m_fnWall = [this](int l_iX, int l_iY) { return m_oSt.f_At(l_iX, l_iY) == '#'; };
    l_oG.m_fnPassable = [this](int l_iX, int l_iY) { return f_WalkPassable(l_iX, l_iY); };
    return l_oG;
}

bool cGame::f_ScreenToTile(float l_fPx, float l_fPy, int& l_iTx, int& l_iTy) const {
    // the 3D floor: the ground under the point (none while the floor is still loading)
    return m_pRen && m_oWalk.m_bWalk3DOn && m_oWalkView.f_Walk3DScreenToTile(l_fPx, l_fPy, l_iTx, l_iTy);
}

bool cGame::f_WalkPassable(int l_iX, int l_iY) const {
    const char l_cC = m_oSt.f_At(l_iX, l_iY);
    if (l_cC == '#' || l_cC == 'y' || l_cC == 'b' || l_cC == 'r' || l_cC == 'U' || l_cC == 'D') return false;
    for (const auto& l_oE : m_oSt.m_vEntities)
        if (!l_oE.m_bConsumed && f_EntityCovers(l_oE, l_iX, l_iY)) return false;   // monsters, items, NPCs, events
    return true;
}

bool cGame::f_WalkTo(int l_iTx, int l_iTy) {
    f_CancelWalk();
    if (m_oOverlays.f_ModalActive()) return false;
    toms::cHeroMover::tWhere l_fnWhere;   // a monster that wanders: he goes after it (one that runs away has to be caught, docs/gameplay/31)
    for (int l_iI = 0; l_iI < (int)m_oSt.m_vEntities.size(); l_iI++) {
        const sEntity& l_oE = m_oSt.m_vEntities[(size_t)l_iI];
        const toms::cRunAway* const l_pB = l_oE.m_bConsumed || l_oE.m_iX != l_iTx || l_oE.m_iY != l_iTy ? nullptr : m_oFloorRules.f_RunAwayOf(l_iI);
        if (l_pB && l_pB->f_Params().m_iFleeWithin == 0) l_fnWhere = [this, l_iI]() { return std::make_pair(m_oSt.m_vEntities[(size_t)l_iI].m_iX, m_oSt.m_vEntities[(size_t)l_iI].m_iY); };
    }
    return m_oMover.f_WalkTo([this]() { return f_MoveGrid(); }, l_iTx, l_iTy, std::move(l_fnWhere));   // its first step at once
}

void cGame::f_DebugLockStairs(const std::string& l_strFloor, const std::string& l_strEventId) {
    toms::sFloorInfo* l_pF = m_oFloors.f_Edit(l_strFloor);
    if (!l_pF || l_strEventId.empty()) return;
    if (!l_pF->m_bHasStairs) {
        l_pF->m_vStairs = toms::f_DefaultStairLinks(l_pF->m_strNextFloor, m_oFloors.f_Prev(l_pF->m_strId));
        l_pF->m_bHasStairs = true;
    }
    for (toms::sStairLink& l_oS : l_pF->m_vStairs)   // another call adds another event: the stair waits for all of them (W38)
        if (l_oS.m_bUp) { if (std::find(l_oS.m_vUnlockEvents.begin(), l_oS.m_vUnlockEvents.end(), l_strEventId) == l_oS.m_vUnlockEvents.end()) l_oS.m_vUnlockEvents.push_back(l_strEventId); break; }
    m_oFloorRules.f_LoadStairLocks();
    if (m_oSt.m_strId == l_strFloor)   // the floor the player is on: its stairs take the lock now
        for (toms::sStairLink& l_oS : m_oSt.m_vStairs)
            if (l_oS.m_bUp) { if (std::find(l_oS.m_vUnlockEvents.begin(), l_oS.m_vUnlockEvents.end(), l_strEventId) == l_oS.m_vUnlockEvents.end()) l_oS.m_vUnlockEvents.push_back(l_strEventId); break; }
}

void cGame::f_DebugFinishEvent(const std::string& l_strEventId) {
    if (!l_strEventId.empty()) m_oFloorRules.f_FinishEvent(l_strEventId);
}

// Verification hook (see game.h; no host calls it at the moment): start a fight with the nearest un-consumed monster so the battle scene and
// its input can be driven without walking the maze first. Returns true when a fight is running.
bool cGame::f_DebugStartNearestBattle() {
    if (m_oCs.m_bActive) return true;
    int l_iBestD = 1 << 30;
    const sEntity* l_pBest = nullptr;
    for (const auto& l_oE : m_oSt.m_vEntities) {
        if (l_oE.m_bConsumed || l_oE.m_strKind.rfind(toms::key_prefix::g_pszMonster, 0) != 0) continue;
        int l_iD = std::abs(l_oE.m_iX - m_oPl.m_iX) + std::abs(l_oE.m_iY - m_oPl.m_iY);
        if (l_iD < l_iBestD) { l_iBestD = l_iD; l_pBest = &l_oE; }
    }
    if (!l_pBest) return false;
    m_oFloorRules.f_EngageMonster(*l_pBest);
    return m_oCs.m_bActive;
}

bool cGame::f_DebugEquip(const std::string& l_strEquipmentId) {
    if (m_oData.m_mapEquipmentDefs.find(l_strEquipmentId) == m_oData.m_mapEquipmentDefs.end()) return false;
    m_oProgress.f_OwnGear(l_strEquipmentId, true);
    return true;
}

void cGame::f_DebugForceLose() {
    for (sCombatState::sFoe& l_oF : m_oCs.m_vFoes) l_oF.m_oEnemy.m_bBoss = false;   // a non-boss death is what deathsNonBoss (e_13) actually counts
    m_oBattleSys.f_FinishCombatLose();
}
