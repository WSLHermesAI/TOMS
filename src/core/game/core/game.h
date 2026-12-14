// game.h — game logic: player, movement, auto combat, talking, stage flow, world drawing.
// The UI (title, HUD, battle, menus, ...) is RmlUi: buildUiState()/uiEvent() below, ui/ui_state.h.
#pragma once
#include "game_types.h"   // the game's types (everything before cGame)
// the systems the game is made of (docs/project/14 §9): each its own object, handed its data, talking on m_oBus
#include "game_art.h"   // toms::cGameArt
#include "hero_progress.h"   // toms::cHeroProgress
#include "overlays.h"   // toms::cOverlays
#include "floor_rules.h"   // toms::cFloorRules
#include "battle_system.h"   // toms::cBattleSystem
#include "walk_view3d.h"   // toms::cWalkView3D
#include "story_system.h"   // toms::cStorySystem
#include "file_gate.h"   // toms::cFileGate
#include "game_ui_system.h"   // toms::cGameUi
#include "previews.h"   // toms::cPreviews
#include "auto_pilot.h"   // toms::cAutoPilot (auto-play)
#include "auto_panel.h"   // toms::cAutoPanel (F7)
#include "run_record.h"   // toms::cRunRecord (auto-play's record, run.sqlite)
#include "run_replay.h"   // toms::cRunReplay (a run played back)
#include "replay_browser.h"   // toms::cReplayBrowser (the runs to play back)
#include "monster_tuner.h"   // toms::cMonsterTuner (a paused fight's monsters tuned)
// (systems end)

class cGame : public cTrackable {
    // The floor's objects run the rules of their kind (touching a monster starts the battle, ...) and draw themselves:
    // they reach into the game's state the way the code they came from (movePlayer, draw) did.
    friend class cMapObject;
    friend class cMonsterObject;
    friend class cItemObject;
    friend class cEventObject;
    friend class cNpcObject;
    friend class cGateObject;
    friend class cDoorObject;
    friend class cCageObject;
    friend class cPlayerObject;
    friend class cMapFloor;
    friend class map_detail::cRenderLook;
    friend class map_detail::cSwirlLook;
    friend struct map_detail::sBuilder;

    // ---- the game's own bus (game_events.h): systems wait for its signals and send theirs (sHeroStepAsked), instead of
    // the game calling them or handing them callbacks. Before the nodes, so it outlives every system's cSubscription.
    toms::cEventBus m_oBus;
    // the game's answers to the signals every system may send
    toms::cSubscription m_oOnProgress = m_oBus.f_Listen<toms::sProgressChanged>([this](const toms::sProgressChanged&) { f_MarkProgressDirty(); });
    toms::cSubscription m_oOnNotify = m_oBus.f_Listen<toms::sNotify>([this](const toms::sNotify& l_oE) { m_oStory.f_PushNotification(l_oE.m_strText); });
    // the shared ones (game_events.h: save, title, a stage's file)
    std::vector<toms::cSubscription> m_vGameAnswers = f_AnswerGame();
    std::vector<toms::cSubscription> f_AnswerGame();
    // the floor's (floor_rules.h)
    std::vector<toms::cSubscription> m_vFloorAnswers = f_AnswerFloor();
    std::vector<toms::cSubscription> f_AnswerFloor();
    // the battle's (battle_system.h)
    std::vector<toms::cSubscription> m_vBattleAnswers = f_AnswerBattle();
    std::vector<toms::cSubscription> f_AnswerBattle();
    // the story's (story_system.h)
    std::vector<toms::cSubscription> m_vStoryAnswers = f_AnswerStory();
    std::vector<toms::cSubscription> f_AnswerStory();

    // ---- the game as a tree of nodes (docs/project/14_GAME_NODES.md) ----
    // Made once with the game, entered and left as play moves on; first in the class, so the references below are made
    // after them. The main screen and the battle are nodes of their own; title and stage are named in the tree and follow
    // the game's state until their code moves into them (f_SyncNodes).
    toms::cNodeTree m_oNodes{std::make_unique<toms::cGameNode>(toms::node::g_pszGame, toms::eNodeKeep::Keep)};
    toms::cGameNode& m_oTitleNode = m_oNodes.f_Root().f_Add(std::make_unique<toms::cGameNode>(toms::node::g_pszTitle));
    toms::cMainScreenNode& m_oMain = m_oNodes.f_Root().f_Add(std::make_unique<toms::cMainScreenNode>());
    toms::cStageNode& m_oStage = m_oNodes.f_Root().f_Add(std::make_unique<toms::cStageNode>());
    toms::cBattleNode& m_oBattle = m_oStage.f_Add(std::make_unique<toms::cBattleNode>());
    // The stage node's floor, systems and views: what walking's code (game_walk3d.cpp, game_scene_draw.cpp, ...) still works
    // on from cGame until it moves into the node (step 2, docs/project/14 §5).
    sStage& m_oSt = m_oStage.f_Floor();                    // the floor's data: shared by the 2D and the 3D view
    cMapFloor& m_oFloor = m_oStage.f_Things();             // its things, a class per kind (map_objects.h)
    std::vector<std::pair<int, toms::cRoamer>>& m_vRoamers = m_oStage.f_Roamers();      // entity index -> brain (S1)
    std::vector<std::pair<int, toms::cRunAway>>& m_vRunAways = m_oStage.f_RunAways();   // docs/gameplay/31
    toms::cStageNode::tSeen& m_mapFogSeen = m_oStage.f_FogSeen();            // floor id -> its seen tiles (saved: "fogSeen")
    toms::cStageNode::tWidths& m_mapFogSeenWidth = m_oStage.f_FogSeenWidths();
    toms::cStageNode::tSeen& m_mapWalked = m_oStage.f_Walked();              // the tiles walked (the mini map; saved: "walked")
    toms::cStageNode::tWidths& m_mapWalkedWidth = m_oStage.f_WalkedWidths();
    toms::sStage3DView& m_oS3 = m_oStage.f_View3D();       // stage3d.json, read once (f_LoadStage3DView)
    toms::cMiniMap& m_oMiniMap = m_oStage.f_MiniMap();     // docs/gameplay/29 §3b
    toms::cFpPad& m_oFpPad = m_oStage.f_FpPad();           // docs/gameplay/29 §1
    toms::cHeroMover& m_oMover = m_oStage.f_Mover();       // the hero walked by the player: held arrows, click-to-move (hero_mover.h)
    // The battle node's state, systems and art: what the fight's code (game_combat*.cpp) still works on from cGame until it
    // moves into the node (step 2, docs/project/14 §5).
    sCombatState& m_oCs = m_oBattle.f_State();
    toms::cCombatSystem& m_oCombat = m_oBattle.f_Combat();         // a fight's timing rules (battle.json attack_pause_ms, ...)
    toms::cAttackMoment& m_oAttackMoment = m_oBattle.f_Moment();   // a monster attack's beat (docs/gameplay/27 §2)
    toms::sSpecialMoveTable& m_oSpecialMoves = m_oBattle.f_SpecialMoves();   // data/special_moves.json
    toms::sCellRules& m_oCellRules = m_oBattle.f_CellRules();      // battle.json "cells"
    toms::sTouchPlaySettings& m_oTouchSettings = m_oBattle.f_TouchSettings();   // battle.json "plays"
    const std::shared_ptr<toms::res::cParticleRes>& m_spBattleFxFile = m_oBattle.f_Fx();   // its particles
    const std::shared_ptr<toms::res::cAnimRes>& m_spBackdrop = m_oBattle.f_Backdrop();     // the floor's backdrop

    // ---- the game's state, grouped (docs/project/14 §8): each group in its own header under state/ ----
    toms::sGameContent m_oData;          // the content tables, read once (enemies, gear, skills, events, NPCs, ...)
    toms::sBattleTuning m_oTuning;       // data/battle.json's tuning and rules, looks, moves, weapon plays, symbols
    toms::sBattleViewState m_oBView;     // the battle screen: 3D view, the fighters' boxes and rigs, backdrop, particles
    toms::sWalkState m_oWalk;            // walking a floor: held arrows, click-to-move, the 3D view, fog, first person
    toms::sTravelState m_oTravel;        // between floors: story lines, Stage Select, the stairs' confirm, notices
    toms::sTowerState m_oTower;          // the tower in climbs: stamina, the climb, its tally, drops
    toms::sDialogueState m_oDlg;         // the open dialogue
    toms::sShopState m_oShop;            // the store
    toms::sMenuState m_oMenuState;       // the player menu, Save / Load, the System tab
    toms::sSaveState m_oSave;            // the slot in use, the play time, the autosave
    toms::sScenarioState m_oScenario;    // a test scenario: what it expects, its overrides
    toms::sPreviewState m_oPreviews;     // the developer previews (--anim, --fx, --mesh-test)
    toms::sSpriteSheet m_oSprites;       // the sprite layers, the prebuilt atlas, the art styles
    // their types, by the names cGame's code has always used
    using eDlgMode = toms::eDlgMode;
    using eInGameMenuPage = toms::eInGameMenuPage;
    using sEventDef = toms::sEventDef;
    using sStairUnlock = toms::sStairUnlock;
    using sTrialWeapon = toms::sTrialWeapon;
    using sStageInfo = toms::sStageInfo;
    using sNotice = toms::sNotice;
    using sClimb = toms::sClimb;
    using sTally = toms::sTally;
    using sFoeRig = toms::sFoeRig;
    using sBattleFx = toms::sBattleFx;
    using sBattle3DFlash = toms::sBattle3DFlash;
    using sWandSeen = toms::sWandSeen;
    using sScenarioAct = toms::sScenarioAct;
public:
    // the game's own types, now in namespace toms (game_types.h), by the names the hosts use
    using sBattle3DCamera = toms::sBattle3DCamera;
    using sBattle3DLight = toms::sBattle3DLight;
    using sWalk3DCamera = toms::sWalk3DCamera;
    using sWalk3DFog = toms::sWalk3DFog;
    using sGauntlet = toms::sGauntlet;
    using sItemCell = toms::sItemCell;
    using eItemAction = toms::eItemAction;
    using sItemButton = toms::sItemButton;
    using sLogEntry = toms::sLogEntry;
    using sFileGate = toms::sFileGate;
    using eMainMenuRow = toms::eMainMenuRow;
    using sArena = toms::sArena;
    using sMiniGameState = toms::sMiniGameState;
    using eMenuTab = toms::eMenuTab;   // player.rml shows them by number
    bool f_LoadAssets(const std::string& l_strAssetDir);
    void f_LoadStage(const std::string& l_strId, eStageArrival l_eArrival = eStageArrival::Fresh);
    // The stage file of a stage or floor id (the floor table, data/stages, data/story/floors).
    std::string f_StagePathFor(const std::string& l_strId) const;
    // ---- the web's downloads (docs/engine/26_WEB_DOWNLOAD_ON_DEMAND.md): the host sets them (null on the desktop) ----
    // Every floor change and a battle whose files are missing wait behind "讀取資料中…請稍候" / the download box: the
    // game is frozen (no update, no input) and draws nothing of the world while m_oFileGate.f_FileGateOn().
    void f_SetDownloads(toms::dl::cDownloads* l_pDl);   // also gives the title's Settings its Download format rows
    // The Windows stream test: Settings > Download format also offers a format the GPU only has emulated (docs/engine/26 §6.2)
    void f_SetEmulatedFormatsAllowed(bool l_bOn) { m_bEmulatedFormats = l_bOn; }
    bool f_EmulatedFormatsAllowed() const { return m_bEmulatedFormats; }
    // ---- cGameArt (game_art.h): kept here for the callers outside the game
    std::string f_PathOf(const char* l_pszKey) const { return m_oArt.f_PathOf(l_pszKey); }
    std::string f_PathFor(const char* l_pszPattern, const std::string& l_strId) const { return m_oArt.f_PathFor(l_pszPattern, l_strId); }
    // ---- cOverlays (overlays.h): kept here for the callers outside the game
    bool f_ModalActive() const { return m_oOverlays.f_ModalActive(); }
    bool f_StoreModal() const { return m_oOverlays.f_StoreModal(); }
    bool f_EndingActive() const { return m_oOverlays.f_EndingActive(); }
    // ---- cFloorRules (floor_rules.h): kept here for the callers outside the game
    void f_Interact() { m_oFloorRules.f_Interact(); }
    void f_DismissNotice() { m_oFloorRules.f_DismissNotice(); }
    // ---- cBattleSystem (battle_system.h): kept here for the callers outside the game
    void f_BattleTapAttack() { m_oBattleSys.f_BattleTapAttack(); }
    void f_BattleTapDefense() { m_oBattleSys.f_BattleTapDefense(); }
    void f_BattleTapSuper() { m_oBattleSys.f_BattleTapSuper(); }
    void f_BattlePointer(int l_iPhase, float l_fX, float l_fY) { m_oBattleSys.f_BattlePointer(l_iPhase, l_fX, l_fY); }
    void f_BattleTapActive() { m_oBattleSys.f_BattleTapActive(); }
    void f_BattleCycleTarget(int l_iDir) { m_oBattleSys.f_BattleCycleTarget(l_iDir); }
    const std::vector<toms::sBattleEvent>& f_BattleEvents() const { return m_oBattleSys.f_BattleEvents(); }
    void f_SetBattlePace(const std::string& l_strPace) { m_oBattleSys.f_SetBattlePace(l_strPace); }
    void f_DebugForceWin() { m_oBattleSys.f_DebugForceWin(); }
    bool f_BattleCellsOn() const { return m_oBattleSys.f_BattleCellsOn(); }
    void f_BattleStepCell(int l_iDx, int l_iDy) { m_oBattleSys.f_BattleStepCell(l_iDx, l_iDy); }
    bool f_FreePlayRunning() const { return m_oBattleSys.f_FreePlayRunning(); }
    bool f_Battle3DLight() const { return m_oBattleSys.f_Battle3DLight(); }
    void f_DebugFireFoeEvent(int l_iFoe, int l_iEvent) { m_oBattleSys.f_DebugFireFoeEvent(l_iFoe, l_iEvent); }
    void f_DebugSetCircleSymbols(const nlohmann::json& l_jFile) { m_oBattleSys.f_DebugSetCircleSymbols(l_jFile); }
    void f_DebugForceCircleSymbol(const std::vector<glm::vec2>& l_vPoints, const std::vector<int>& l_vTimesMs) { m_oBattleSys.f_DebugForceCircleSymbol(l_vPoints, l_vTimesMs); }
    bool f_DebugFillUltimate() { return m_oBattleSys.f_DebugFillUltimate(); }
    int f_BattleFoeCount() const { return m_oBattleSys.f_BattleFoeCount(); }
    void f_DebugUpdateMonster(const std::string& l_strId, const nlohmann::json& l_jRecord) { m_oBattleSys.f_DebugUpdateMonster(l_strId, l_jRecord); }
    int f_BattleFoeMoveMs(int l_iFoe) const { return m_oBattleSys.f_BattleFoeMoveMs(l_iFoe); }
    std::vector<std::string> f_BattleFoeIds() const { return m_oBattleSys.f_BattleFoeIds(); }
    void f_SetBattleLogToStderr(bool l_bOn) { m_oBattleSys.f_SetBattleLogToStderr(l_bOn); }
    bool f_CombatWon() const { return m_oBattleSys.f_CombatWon(); }
    bool f_CombatActive() const { return m_oBattleSys.f_CombatActive(); }
    void f_DismissVictory() { m_oBattleSys.f_DismissVictory(); }
    int f_ParticleGpuThreshold() const { return m_oBattleSys.f_ParticleGpuThreshold(); }
    void f_OverrideParticleGpuThreshold(int l_iN) { m_oBattleSys.f_OverrideParticleGpuThreshold(l_iN); }
    void f_UseDefaultBattleTuning() { m_oBattleSys.f_UseDefaultBattleTuning(); }
    void f_SetComboPointsOnScreen(std::vector<glm::vec2> l_vPts) { m_oBattleSys.f_SetComboPointsOnScreen(l_vPts); }
    void f_SetBattleBoxes(const glm::vec4& l_v4Player, const std::vector<glm::vec4>& l_vFoes) { m_oBattleSys.f_SetBattleBoxes(l_v4Player, l_vFoes); }
    void f_SetBattle3DAllowed(bool l_bAllowed) { m_oBattleSys.f_SetBattle3DAllowed(l_bAllowed); }
    const nlohmann::json* f_Battle3DStage() const { return m_oBattleSys.f_Battle3DStage(); }
    nlohmann::json f_Battle3DStageForFloor() const { return m_oBattleSys.f_Battle3DStageForFloor(); }
    std::vector<sBattle3DLight> f_Battle3DLights() const { return m_oBattleSys.f_Battle3DLights(); }
    sBattle3DCamera f_Battle3DCamera(const glm::vec2& l_v2Device, const glm::vec4& l_v4Canvas) const { return m_oBattleSys.f_Battle3DCamera(l_v2Device, l_v4Canvas); }
    void f_SetBattle3DView(bool l_bOn, const glm::mat4& l_mat4ViewProj, const glm::vec2& l_v2Device, const glm::vec4& l_v4DesignInDevice) { m_oBattleSys.f_SetBattle3DView(l_bOn, l_mat4ViewProj, l_v2Device, l_v4DesignInDevice); }
    void f_SetBattle3DComing(bool l_bComing) { m_oBattleSys.f_SetBattle3DComing(l_bComing); }
    std::vector<glm::vec4> f_Battle3DShadows() const { return m_oBattleSys.f_Battle3DShadows(); }
    // ---- cWalkView3D (walk_view3d.h): kept here for the callers outside the game
    const nlohmann::json& f_Walk3DStage() const { return m_oWalkView.f_Walk3DStage(); }
    const std::string& f_Walk3DStageKey() const { return m_oWalkView.f_Walk3DStageKey(); }
    void f_SetSceneLoading(bool l_bLoading, int l_iDtMs) { m_oWalkView.f_SetSceneLoading(l_bLoading, l_iDtMs); }
    bool f_WalkSceneShown() const { return m_oWalkView.f_WalkSceneShown(); }
    sWalk3DCamera f_Walk3DCamera(float l_fDtSeconds) { return m_oWalkView.f_Walk3DCamera(l_fDtSeconds); }
    void f_SetWalk3DView(bool l_bOn, const glm::mat4& l_mat4ViewProj, const glm::vec2& l_v2Device, const glm::vec4& l_v4DesignInDevice) { m_oWalkView.f_SetWalk3DView(l_bOn, l_mat4ViewProj, l_v2Device, l_v4DesignInDevice); }
    std::vector<glm::vec4> f_Walk3DShadows() const { return m_oWalkView.f_Walk3DShadows(); }
    std::vector<sBattle3DLight> f_Walk3DLights() const { return m_oWalkView.f_Walk3DLights(); }
    sWalk3DFog f_Walk3DFog(float l_fDtSeconds) { return m_oWalkView.f_Walk3DFog(l_fDtSeconds); }
    void f_FpPadAction(const std::string& l_strAction) { m_oWalkView.f_FpPadAction(l_strAction); }
    void f_FpPadHeldDir(int& l_iDx, int& l_iDy) const { m_oWalkView.f_FpPadHeldDir(l_iDx, l_iDy); }
    std::vector<std::string> f_KeysOf(const char* l_pszSection, const char* l_pszAction) const { return m_oWalkView.f_KeysOf(l_pszSection, l_pszAction); }
    void f_DrawGameplayDebug() { m_oWalkView.f_DrawGameplayDebug(); }
    // ---- auto-play (docs/gameplay/34 §3, §8; game_auto.cpp): cAutoPilot plays, fed what a player would see each update;
    // its panel (F7) starts it here or offscreen and compares the runs. f_AutoBegin: a new game first when l_bNewGame (or
    // from the title); l_strOutDir: where its result.json and run.txt go when it stops ("" none).
    bool f_AutoBegin(const toms::sAutoProfile& l_oP, const std::string& l_strOutDir, bool l_bNewGame);
    void f_AutoStop(const std::string& l_strReason) { m_oAutoPilot.f_Stop(l_strReason); }
    bool f_AutoRunning() const { return m_oAutoPilot.f_Running(); }
    bool f_AutoFinished() const { return m_oAutoPilot.f_Done() && m_bAutoWritten; }   // stopped and its result written
    float f_AutoSpeed() const { return m_oAutoPilot.f_Running() ? m_oAutoPilot.f_Profile().m_fSpeed : 1.0f; }
    // The battle screen has not laid this fight out yet (its plays wait): in an auto-play run the host lays the UI out
    // at once after the update, so the run does not depend on how many updates a frame has (docs/gameplay/34 §4).
    bool f_WantsUiLayout() const { return m_oBattleSys.f_WantsLayout(); }
    // the game is driven by a run: the pilot plays, or a record is played back
    bool f_AutoDriving() const { return m_oAutoPilot.f_Running() || m_oReplay.f_Active(); }
    // ---- a run played back (docs/gameplay/34 §6.2; run_replay.h): --replay=<run folder>, or the F7 panel's Replay.
    // The host runs f_ReplayUpdatesWanted updates a frame, each f_ReplayDtMs long, and draws the bar (f_DrawReplayBar).
    bool f_ReplayBegin(const std::string& l_strFolder, std::string& l_strErr);
    // a replay, or the list of runs (the game is not the player's then)
    bool f_Replaying() const { return m_oReplay.f_Active() || m_oReplayBrowser.f_Shown(); }
    // The runs to play back (docs/gameplay/34 §6.5): --replay with no run, or a folder of runs. A double-click plays one
    // at the speed chosen; the bar's "Runs..." comes back to the list.
    void f_ReplayBrowserOpen(const std::string& l_strRoot);
    bool f_ReplayBrowsing() const { return m_oReplayBrowser.f_Shown(); }
    int f_ReplayUpdatesWanted(int l_iFrameMs) { return m_oReplay.f_UpdatesWanted(l_iFrameMs); }
    int f_ReplayDtMs() const { return m_oReplay.f_DtMs(); }
    void f_DrawReplayBar(float l_fW, float l_fH);
    // --replay-check: the whole record played at once, nothing drawn; done when it reaches the end or goes another way
    // (the record's saved states compared as they come, game_states.cpp). l_bFromEachState (--replay-check-states): each
    // saved state restored in turn and the record played from there to its end
    void f_ReplayCheckStart(bool l_bFromEachState = false);
    bool f_ReplayCheckStep();                   // each frame: true when the check is done
    std::string f_ReplayCheckResult() const;    // "": the game went the same way; else where it did not
    std::string f_ReplayDivergedWhy() const { return m_oReplay.f_DivergedWhy(); }
    // ---- the fight paused and its monsters tuned (docs/gameplay/34 §6.3; monster_tuner.h): F9 (debug.json
    // "f9TunePause") in a battle, auto-play or a replay; the replay's own pause shows the panel too
    void f_ToggleTunePause();
    bool f_TunePaused() const { return m_bTunePaused; }
    void f_DrawTuner();
    bool& f_AutoPanelShown() { return m_oAutoPanel.f_Shown(); }
    void f_DrawAutoPanel();
    // ---- the same tools driven from outside (the battle editor's Replay, Tuning and Auto-play tabs; docs/gameplay/34 §6.6)
    // The host draws none of its own then: no F7 panel, no tuning panel, no replay list or bar (f_SetHostTools(false)).
    void f_SetHostTools(bool l_bOn) { m_bHostTools = l_bOn; }
    bool f_HostTools() const { return m_bHostTools; }
    toms::sTuneFrame f_TuneFrame();                         // the fight's monsters: their numbers now and in enemies.json
    void f_TuneApply(int l_iFoe, const toms::tTuneValues& l_mapV);   // to this fight
    void f_TuneSave(const std::string& l_strId, const toms::tTuneValues& l_mapV, const std::string& l_strWhy);   // enemies.json + the log
    const std::string& f_TuneLastSave() const { return m_strTuneLastSave; }
    void f_SetTunePaused(bool l_bOn) { m_bTunePaused = l_bOn; }
    toms::sAutoPanelFrame f_AutoPanelFrame() const;         // what auto-play is doing here
    void f_AutoSetSpeed(float l_fSpeed) { m_oAutoPilot.f_MutableProfile().m_fSpeed = l_fSpeed; }
    toms::cRunReplay& f_ReplayCtl() { return m_oReplay; }   // the replay's own controls (play, speed, seek, its marks)
    // a replay's jump: made off screen, behind a waiting circle (the session draws nothing else then; any host)
    bool f_ReplayJumping() const { return m_oReplay.f_Active() && m_oReplay.f_Seeking(); }
    // nothing shown (a replay's jump, an offscreen run): what only draws is skipped (docs/gameplay/34 §6.7)
    void f_SetNoVisuals(bool l_bOn) { m_oBattleSys.f_SetNoVisuals(l_bOn); }
    void f_DrawReplayJumping(float l_fW, float l_fH) const { m_oReplay.f_DrawJumping(l_fW, l_fH, 2.0f); }
    // ---- cStorySystem (story_system.h): kept here for the callers outside the game
    void f_ChooseDialogue(int l_iIdx) { m_oStory.f_ChooseDialogue(l_iIdx); }
    void f_DebugGive(const std::string& l_strId) { m_oStory.f_DebugGive(l_strId); }
    void f_DismissEndingScreen() { m_oStory.f_DismissEndingScreen(); }
    bool f_Rebirth() { return m_oStory.f_Rebirth(); }
    void f_MiniGameTap() { m_oStory.f_MiniGameTap(); }
    void f_CloseMiniGame() { m_oStory.f_CloseMiniGame(); }
    // ---- cFileGate (file_gate.h): kept here for the callers outside the game
    bool f_FileGateOn() const { return m_oFileGate.f_FileGateOn(); }
    bool f_DebugOn(const char* l_pszSwitch) const { return m_oFileGate.f_DebugOn(l_pszSwitch); }
    // ---- cGameUi (game_ui_system.h): kept here for the callers outside the game
    void f_BuildUiState(toms::sUiState& l_oOut) const { m_oUi.f_BuildUiState(l_oOut); }
    void f_UiEvent(const std::string& l_strName, int l_iArg) { m_oUi.f_UiEvent(l_strName, l_iArg); }
    eMenuTab f_PlayerMenuTab() const { return m_oUi.f_PlayerMenuTab(); }
    void f_OpenPlayerMenu(int l_iTab = -1) { m_oUi.f_OpenPlayerMenu(l_iTab); }
    void f_ClosePlayerMenu() { m_oUi.f_ClosePlayerMenu(); }
    void f_PlayerMenuTab(int l_iDelta) { m_oUi.f_PlayerMenuTab(l_iDelta); }
    void f_PlayerMenuMove(int l_iDx, int l_iDy) { m_oUi.f_PlayerMenuMove(l_iDx, l_iDy); }
    void f_PlayerMenuActivate() { m_oUi.f_PlayerMenuActivate(); }
    void f_PlayerMenuBack() { m_oUi.f_PlayerMenuBack(); }
    void f_ToggleInventory() { m_oUi.f_ToggleInventory(); }
    void f_StoreKey(int l_iKey) { m_oUi.f_StoreKey(l_iKey); }
    void f_OpenStore() { m_oUi.f_OpenStore(); }
    void f_OpenStageSelect() { m_oUi.f_OpenStageSelect(); }
    void f_CloseStageSelect() { m_oUi.f_CloseStageSelect(); }
    void f_TitleMove(int l_iDx, int l_iDy) { m_oUi.f_TitleMove(l_iDx, l_iDy); }
    void f_TitleConfirm() { m_oUi.f_TitleConfirm(); }
    void f_TitleCancel() { m_oUi.f_TitleCancel(); }
    void f_RefreshSlots() { m_oUi.f_RefreshSlots(); }
    std::string f_UiSpritesheet() const { return m_oUi.f_UiSpritesheet(); }
    std::vector<std::string> f_MissingUiSprites() const { return m_oUi.f_MissingUiSprites(); }
    // ---- cPreviews (previews.h): kept here for the callers outside the game
    bool f_PlayPreviewAnim(const std::string& l_strFile, const std::string& l_strClip, std::string& l_strError) { return m_oPreviewSys.f_PlayPreviewAnim(l_strFile, l_strClip, l_strError); }
    void f_SetPreviewCharacter(const std::string& l_strSprite) { m_oPreviewSys.f_SetPreviewCharacter(l_strSprite); }
    void f_SetPreviewHeld(const std::string& l_strFile) { m_oPreviewSys.f_SetPreviewHeld(l_strFile); }
    void f_SetPreviewCrowd(int l_iN) { m_oPreviewSys.f_SetPreviewCrowd(l_iN); }
    double f_PreviewDrawMs() const { return m_oPreviewSys.f_PreviewDrawMs(); }
    bool f_PlayPreviewFx(const std::string& l_strFile, const std::string& l_strEffect, std::string& l_strError) { return m_oPreviewSys.f_PlayPreviewFx(l_strFile, l_strEffect, l_strError); }
    bool f_PlayPreviewMesh(const std::string& l_strSprite, std::string& l_strError) { return m_oPreviewSys.f_PlayPreviewMesh(l_strSprite, l_strError); }
    int f_PreviewFxLive() const { return m_oPreviewSys.f_PreviewFxLive(); }
    int f_PreviewFxGpuEmitters() const { return m_oPreviewSys.f_PreviewFxGpuEmitters(); }
    int f_PreviewFxEmitters() const { return m_oPreviewSys.f_PreviewFxEmitters(); }
    void f_DrawStylingSpike() { m_oPreviewSys.f_DrawStylingSpike(); }
    void f_Update(int l_iDtMs);                 // advances combat timer etc.
    void f_Draw();                          // render the world (map, entities, player) -- UI is RmlUi
    // A click/tap that no UI element took (design space 1024x768; phase 0 = down, 2 = up): on the
    // map it walks there (click-to-move) or, on the player's own tile, interacts.
    void f_HandleTouch(float l_fPx, float l_fPy, int l_iPhase);
    void f_SaveFrame(const std::string& l_strPath);
    // Walking by the player's input: toms::cHeroMover (hero_mover.h) does it; these hand it over.
    // The held arrows (every frame from the host; 0 = not held): a fresh press steps at once, a held one repeats.
    void f_SetMoveHeldX(int l_iDir) { m_oMover.f_SetHeldX(l_iDir); }
    void f_SetMoveHeldY(int l_iDir) { m_oMover.f_SetHeldY(l_iDir); }
    void f_StopMoveHeld() { m_oMover.f_StopHeld(); }
    // Click-to-move: a tap on a map tile walks there by the shortest route over plain floor; the tile itself may be
    // anything (a monster = fight, a door = open with a key). A key, a new click, a modal or a new floor cancels it.
    // False when the tile can't be reached.
    bool f_WalkTo(int l_iTx, int l_iTy);
    void f_CancelWalk() { m_oMover.f_Cancel(); }
    bool f_Walking() const { return m_oMover.f_Walking(); }
    // Design-space point -> the map tile drawn there (same camera maths as draw()).
    bool f_ScreenToTile(float l_fPx, float l_fPy, int& l_iTx, int& l_iTy) const;
          // pick a dialogue choice
    // Bugfix: the old desktop main never had any keyboard binding that moved dlgSel at all -- with
    // only ever one choice ever shown before this session's content, that went
    // unnoticed; now that real dialogue has 2-5 choices, the player had no way to
    // reach anything but choice 0. Wraps like invMoveSel's cursor.
    void f_DlgMoveSel(int l_iDelta) {
        int l_iN = (int)m_oDlg.m_vDlgChoices.size();
        if (l_iN <= 0) return;
        m_oDlg.m_iDlgSel = ((m_oDlg.m_iDlgSel + l_iDelta) % l_iN + l_iN) % l_iN;
    }
   // open a dialogue file by id (public for tests)
    std::string f_DialogueSpeaker() const { return m_oDlg.m_strDlgSpeaker; }
      // jump to a dialogue node (public for tests)
   // party: up to 2 more (kMaxFoes)
    // Verification hooks (debugStartNearestBattle .. debugWarpPlayer): the old web entry exposed
    // them to a page test harness. No host calls them now; a future test harness can re-expose them.
    // Start a fight with the nearest monster, to exercise the battle scene without walking the maze.
    bool f_DebugStartNearestBattle();
    // Verification hook: equip an item directly by id,
    // bypassing the Store/Forge entirely, so a page harness can reach equipment (and whatever
    // actives it grants) that isn't purchasable/craftable through any content authored yet.
    // Silently does nothing for an unknown id, matching every other debug hook's fail-soft rule.
    bool f_DebugEquip(const std::string& l_strEquipmentId);
    // Verification hook: runs the exact same
    // finishCombatLose() path a real battle loss would (noteDeath, the e_10/e_13 wipe-check,
    // ending trigger) without needing to actually lose `deathsNonBoss` real fights first.
    void f_DebugForceLose();
    // Verification hook: sets a run flag directly, skipping
    // whatever real trigger (a floor event tile, a dialogue action) would normally set it, so a
    // page harness can reach a flag-gated dialogue choice without re-driving an already-proven
    // upstream mechanic.
    void f_DebugSetFlag(const std::string& l_strFlag) { m_oRun.f_SetFlag(l_strFlag); }
    // Verification hook: sets the player's tile
    // directly, skipping a full maze walk, so a page harness can stand next to a specific stairs
    // tile and then take ONE real step onto it -- exercising the real transition trigger
    // (movePlayer's 'U'/'D' check) and the real arrival logic (loadStage's StageArrival) without
    // having to path through an entire generated maze (and its monsters) first.
    void f_DebugWarpPlayer(int l_iX, int l_iY) { m_oPl.m_iX = l_iX; m_oPl.m_iY = l_iY; }
    // Settings > "Reduce shaking and flashes" (docs/gameplay/15 §3.8): hit stops, shakes and flashes a quarter as
    // strong, no slow motion. Saved in the settings file.
    bool f_ReduceEffects() const { return m_oSettings.m_bReduceEffects; }
                // the hero steps there (docs/gameplay/19 §2.1)
         // by the arrow keys
   // --battle-log: every battle event as it happens
    // ---- the player menu (docs/gameplay/03_PLAYER_MENU.md): the walking scene's one button (≡, Esc) ----
    // Five tabs: Status, Equipment, Items, Events, System. Everything that was a button of its own
    // (the backpack, the store button, the old ≡ list, the web page's fullscreen button) is in here.
    static constexpr int m_iMenuTabs = 6;
    bool f_PlayerMenuOpen() const { return m_oMenuState.m_bInGameMenuOpen; }
     // -1: the last tab used
         // Q / E / Tab: the previous / next tab
   // arrows: move the selection on the current tab
             // Enter: the selected entry's first action
                 // Esc: confirm -> sub-page -> close
    bool f_InventoryOpen() const { return m_oMenuState.m_bInGameMenuOpen && m_oMenuState.m_eMenuTab == eMenuTab::Items; }
    // Save / Load: its own screen over the menu (System tab -> Save / Load). Every save and every load
    // asks first. While it is open the player menu's keys drive it (playerMenuMove/Activate/Back/Tab).
    bool f_SaveLoadOpen() const { return m_oMenuState.m_bSaveLoadOpen; }
    const std::vector<std::string>& f_Inventory() const { return m_oPl.m_vInv; }
    const std::vector<std::string>& f_GearOwned() const { return m_oGear.f_Owned(); }
    // Fullscreen lives on the host (an SDL window, the browser page): the host reports whether it
    // can and whether it is on, and takes the player's request from the System tab's row.
    void f_SetFullscreenState(bool l_bAvailable, bool l_bOn) { m_oMenuState.m_bFullscreenAvailable = l_bAvailable; m_oMenuState.m_bFullscreenOn = l_bOn; }
    bool f_TakeFullscreenRequest() { const bool l_bR = m_oMenuState.m_bFullscreenRequest; m_oMenuState.m_bFullscreenRequest = false; return l_bR; }
    // Settings > Download format was changed and saved: the host relaunches the game (the web: the page reloads).
    bool f_TakeRelaunchRequest() { const bool l_bR = m_oMenuState.m_bRelaunchRequest; m_oMenuState.m_bRelaunchRequest = false; return l_bR; }
    bool f_InDialogueFlag() const { return m_oDlg.m_bInDialogue; }
    int f_DialogueSel() const { return m_oDlg.m_iDlgSel; }
    int f_DialogueChoiceCount() const { return (int)m_oDlg.m_vDlgChoices.size(); }
    std::string f_DialogueNode() const { return m_oDlg.m_strDlgNode; }
  // store overlay (incl. unlock dialog) is the topmost modal
    // store system
    bool f_StoreUnlocked() const { return m_oShop.m_bStoreUnlocked; }
    bool f_StoreOpenFlag() const { return m_oShop.m_bStoreOpen; }
    const std::vector<sStoreItemDef>& f_StoreItems() const { return m_oShop.m_vStoreItems; }
    int f_StoreSel() const { return m_oShop.m_iStoreSel; }
    const std::string& f_ToastMsg() const { return m_oShop.m_strToastMsg; }
                // keyboard nav/confirm inside the store (and its unlock popup)
                      // open the store overlay
                     // close the store overlay
    // Milestone 5: Stage Select hub -- every floor the player has ever reached becomes a
    // replayable, individually-selectable entry (architecture-doc §10). Purely additive: does
    // not change the existing boot flow (still auto-loads stage01), only adds an in-game hub.
    bool f_StageSelectOpen() const { return m_oTravel.m_bStageSelectOpen; }
    bool f_StageSelectTest() const { return m_oTravel.m_bStageSelectTest; }
    // Milestone 9: a maze's dead ends force backtracking through the same corridor
    // (Wilson's algorithm produces a tree -- there's no alternate route around
    // anything), and a stairs tile sitting on that backtrack path could get walked
    // over by accident (owner report). Reaching 'U'/'D' now opens a Yes/No confirm
    // instead of transitioning immediately -- see movePlayer()'s call to
    // requestStageTransition() and confirmStageTransition()/cancelStageTransition().
    bool f_StairsConfirmOpen() const { return m_oTravel.m_bStairsConfirmOpen; }
    // Q7: an OK popup ("Stairs unlocked: the stairs on floor 3 ..."), queued; Enter / Esc / its button close it.
    bool f_NoticeOpen() const { return !m_oTravel.m_vNotices.empty(); }
    // Test hooks (toms_game --stair-lock=F01:ev_x, --events-done=ev_a,ev_b): lock a floor's first stair up behind
    // an event; finish events as if the player had (the unlock dialog included).
    void f_DebugLockStairs(const std::string& l_strFloor, const std::string& l_strEventId);
    void f_DebugFinishEvent(const std::string& l_strEventId);
    bool f_StairsConfirmIsUp() const { return m_oTravel.m_bStairsConfirmIsUp; }
    void f_ConfirmStageTransition();
    void f_CancelStageTransition();
    // The player menu's System tab (the old in-game menu): Store, Skills, Forge, Village, Save,
    // Settings, Fullscreen, Back to title. inGameMenuOpen() is true while the player menu is open.
    bool f_InGameMenuOpen() const { return m_oMenuState.m_bInGameMenuOpen; }
             // the player menu on its System tab
    // Up/Down or Left/Right
         // Enter/Space
             // Esc: dialog->list, Settings->Main, Main->closed
    sPlayer& f_Player() { return m_oPl; }
    cIRenderer* f_Renderer() { return m_pRen; }   // for batch-metric inspection (demo)
    // The resource cache (made in loadAssets). Hot reload: files that change on disk (art, clips, effects) are read
    // again about once a second -- the editors and debug builds turn it on; a shipped game never looks.
    toms::res::cResourceManager* f_Resources() { return m_upRes.get(); }
    void f_SetHotReload(bool l_bOn) { m_bHotReload = l_bOn; }
    void f_ShowNotice(const std::string& l_strMsg) { m_oStory.f_PushNotification(l_strMsg); }   // a few seconds at the top (live UI reload)
    // The UI editor's language switch: the text in another language, without touching settings.json.
    void f_PreviewLanguage(const std::string& l_strCode) { m_oLocale.f_SetLanguage(l_strCode); m_oTitle.f_SetLanguageIndex(m_oLocale.f_LanguageIndex()); }

    // ---- Title phase (Boot screen: New Game / Continue / Settings) ----
    // The title phase is the game's boot screen: Game::loadAssets() opens it, and nothing in
    // the world responds to input until the player picks something (modalActive() includes it).
    // New Game resets progress and loads stage01; Continue lists the save slots on disk and
    // resumes one; Settings currently offers the language. See src/game/title_screen.h for the
    // page/selection state machine and docs/design/TITLE_PHASE.md for the flow.
    bool f_TitleOpen() const { return m_oTitle.f_IsOpen(); }
    void f_SetShowVersion(bool l_bOn) { m_bShowVersion = l_bOn; }   // the title's corner; off in tests, or their reference pictures change with each publish
    const toms::cTitleScreen& f_Title() const { return m_oTitle; }
                // slot -1: a test scenario's run -- no slot, never written
    // ---- Test scenarios (docs/gameplay/08_TEST_SCENARIOS.md, game_scenario.cpp) ----
    // Starts the game straight in one scene from a scenario file (or a folder holding scenario.json): an optional save,
    // the floor, the player, finished events and flags, then the scene itself (a battle, a dialogue, the store ...).
    // False (with the reason) when the file cannot be read or names something that does not exist.
    bool f_StartScenario(const std::string& l_strPath, std::string& l_strError);
    // The same from a setting already read (toms_game --arena builds one); file names in it must be absolute.
    bool f_StartScenarioJson(const nlohmann::json& l_jScenario, const std::string& l_strName, std::string& l_strError);
    bool f_ArenaOn() const { return m_oArena.m_bOn; }
    // After the run: is the scene the scenario expects showing, and do its "expect" values hold? report says what failed.
    bool f_ScenarioCheck(std::string& l_strReport) const;
    // The scenario's "test" block: frames to run and scripted keys (toms_game --scenario-test), or 0 / "".
    int f_ScenarioTestFrames() const { return m_oScenario.m_iScenarioTestFrames; }
    const std::string& f_ScenarioTestKeys() const { return m_oScenario.m_strScenarioTestKeys; }
    const std::string& f_ScenarioTestClicks() const { return m_oScenario.m_strScenarioTestClicks; }
    const std::string& f_ScenarioTestDrags() const { return m_oScenario.m_strScenarioTestDrags; }
    // Loads the chosen style's sprites if they are not the ones in use -- only while the title
    // screen is up (returnToTitle and the title's Settings page call it).
    void f_RefreshArtStyle();
    const std::vector<toms::sArtStyle>& f_ArtStyles() const { return m_oSprites.m_vArtStyles; }
    int f_LoadedArtStyle() const { return m_oSprites.m_iLoadedArtStyle; }                  // in use since startup
    // The prebuilt sprite atlas in use (tools/atlas): look a sprite up by name for its child rect,
    // pivot, 9-slice or tags. Empty when the game fell back to the runtime grid.
    const toms::sAtlasFile& f_SpriteAtlas() const { return m_oSprites.m_oSpriteAtlas; }
   // the --fx effect's live particles (HUD)

   // (Walk3DCamera::m_u64PoseKey)
    bool f_Walk3DCullView() const { return m_oS3.m_bCullView; }   // stage3d.json "cull" "view" (the instanced walls too)
    bool f_Walk3DOn() const { return m_oWalk.m_bWalk3DOn; }
    // The floor's fog (docs/gameplay/28_STAGE_FOG.md): stage3d.json "fog", changed by F1 > Fog while the game runs.
    using sFogSettings = toms::sFogSettings;   // (kept by m_oGameplayDebug)
    sFogSettings& f_FogSettings() { return m_oGameplayDebug.f_Fog(); }
     // F1 > Fog: this floor all seen / all forgotten
    // The first-person view (docs/gameplay/29_FIRST_PERSON_VIEW.md): the camera at the hero's eyes, facing one of the four
    // ways; up / down a tile forward / back, left / right a quarter turn; four arrows on the screen do the same. F1 > View.
    bool f_FirstPerson() const { return m_oWalk.m_bFirstPerson; }
    // Its camera (stage3d.json firstPerson "cameras": near, far, high; Settings cycles them, F1 > View fine-tunes):
    // metres up, metres behind the hero, degrees looking down, degrees up and down.
    // (kept by m_oGameplayDebug, with its places: f_CameraPlace, f_LoadCamera)
    using sFpCamera = toms::sFpCamera;
    sFpCamera& f_FpCamera() { return m_oGameplayDebug.f_Camera(); }
    int f_FirstPersonFacing() const { return m_oWalk.m_iFpFacing; }   // 0 north, 1 east, 2 south, 3 west
        // the player turns the camera: Q / E, the screen's turn buttons (-1 left, +1 right)
    // The design canvas changed (the screen turned, canvas.h): the camera fits the new one at once, without easing.
    void f_CanvasChanged();
    int f_SpriteAtlasRevision() const { return m_oSprites.m_iSpriteAtlasRevision; }
    int f_ActiveSlot() const { return m_oSave.m_iActiveSlot; }
    int f_PlayTimeSec() const { return m_oSave.m_iPlayTimeSec; }
    const toms::cLocale& f_Locale() const { return m_oLocale; }
    const toms::sGameSettings& f_Settings() const { return m_oSettings; }
    toms::sGameSettings& f_MutableSettings() { return m_oSettings; }
    // Derived, read-only classification of "what screen/mode is the game in right now",
    // computed from the existing modal flags — see docs/architecture/GAME_LOGIC_AND_RENDERING_ARCHITECTURE.md
    // §4 and docs/architecture/IMPLEMENTATION_ROADMAP.md Milestone 1. Does not change control flow; the
    // states with no real screen behind them yet (StageSelect, Paused, ...) are simply never
    // returned today.
    toms::eGameState f_CurrentState() const;
    // ---- ImGui dev windows (M2: ImGui is wired into every backend, so these build on web too) ----
    // Milestone 2 dev-only debug overlay (Dear ImGui: stat sliders, node-filter toggle, last
    // combat log line). The caller decides when to show it (GameSession, F1); this just builds
    // the ImGui:: window content for the current frame.
    void f_DrawDebugOverlay();
    // System > Debug: gameplay (docs/gameplay/29 §2): an ImGui window over the game, so what a switch does shows at once:
    // jump to any floor, the performance checker, the view, the first-person camera (its places and sliders), the fog.
    bool f_GameplayDebugShown() const { return m_oGameplayDebug.f_Shown(); }
   // m_oGameplayDebug's window, handed the game as it is (sGameplayDebugFrame)
    void f_EndSprites();                                  // m_pRen->end(), timed (render.sprite_submit)
    const std::string& f_CurrentStageId() const { return m_strCurStage; }   // the performance checker's "where"
    // The performance checker's window (docs/engine/25): F4, or Settings > Performance checker (a phone has no F4)
    bool f_PerfShown() const { return m_bPerfShown; }
    void f_SetPerfShown(bool l_bOn) { m_bPerfShown = l_bOn; }
    // UI settings: applies uiFontScale_ to ImGui's global font scale. Call once per frame,
    // right after ImGui's NewFrame(), so it's in effect before anything else draws that frame.
    void f_ApplyUiSettings();
    void f_SetStylingSpikeVisible(bool l_bV) { m_bStylingSpikeVisible = l_bV; }
    // DEBUG: hide individual overlay subsystems to bisect stray-sprite bugs.
    // bit 1 = combat overlay, bit 2 = dialogue overlay, bit 4 = inventory UI.
    int m_iHideMask = 0;
    sStage& f_Stage() { return m_oSt; }
    const nlohmann::json& f_EnemyTemplate(const std::string& l_strId) const { return m_oData.m_mapEnemyTpl.at(l_strId); }
private:
   // how the weapon attacks, in a few words (its own hint, else its play's)   // a tutorial step's words, its {play} filled in
   // the bow's target and the long bow's line follow the camera, every frame   // the long bow's line stopped at the target's distance (its click played once)   // his voice when a move's play ends: "full", "partial", "fizzle" (battle.json heroVoice)
   // a move's shape or ring: on the hero's head (ringY), on the screen
                  // the running skill's name, in the language
    // the training ground (16 §5): a monster's card spent for fights in a row with more EXP and weapon wins
public:
private:
    sGauntlet m_oGauntlet;
      // the weapon's own play, drawn (GameUi: battle.rml .tp)
                           // the last one fell: slow motion, then finishCombatWin
    bool m_bBattleLogToStderr = false;
    // ---- S1: 佔格 / roamers --------------------------------------------------------------------
    // True when the entity's footprint covers tile (x,y) -- the anchor is its top-left tile, so a
    // 2x2 boss "is" on all four of its tiles for blocking (F4/F6), bump-to-fight (F6) and pickup
    // purposes. One predicate, used by movement, interaction and the roamer grid query alike.
    static bool f_EntityCovers(const sEntity& l_oE, int l_iX, int l_iY) { return toms::cFloorRules::f_EntityCovers(l_oE, l_iX, l_iY); }
    // F5 y-sort key (bottom-most occupied row) for an entity -- and the same thing for a loose
    // position/footprint pair, so the player (always 1x1) sorts in the same pass as the entities.
    int f_FootprintSortKeyT(const sEntity& l_oE) const { return toms::f_FootprintSortKey(l_oE.m_iY, l_oE.m_oFp); }
    int f_FootprintSortKeyT(int /*x*/, int l_iY, const toms::sFootprint& l_oFp) const {
        return toms::f_FootprintSortKey(l_iY, l_oFp);
    }
                       // the data file (loadAssets)
                      // this floor's brains (loadStage)
          // update(): each brain, its entity moved with it
   // its behaviour's name ("" none)
    // S3: the run's story state (choices, counters, side-story states, run flags, shards, floor
    // progress, deaths). GameConditionContext reads it, the run save persists it, and rebirth resets
    // it (docs/story/STORY_DATA_SCHEMA.md sections 8/9).
    toms::cRunStoryState m_oRun;
    // S3.5: the 70-floor tower as ordered data (data/story/floors/*.json). Empty when that data is
    // absent, and every use is guarded -- so a checkout without the floors still plays the eleven
    // hand-authored stages exactly as before.
    toms::cFloorTable m_oFloors;
public:
    // S3: read-only access for tests (run_state_test.cpp) and debug tools -- the run state itself
    // stays owned by Game.
    const toms::cRunStoryState& f_RunState() const { return m_oRun; }
    // S4: the skill tree. skillDefs() is read-only content (the UI enumerates it to draw the tree);
    // tryUnlockSkill() is the one path that can ever spend a point -- it re-checks
    // canUnlockSkill() itself rather than trusting the caller, so a UI bug (a stale/duplicate
    // click) can never double-spend or bypass a prerequisite.
    const std::map<std::string, toms::sSkillDefinition>& f_SkillDefs() const { return m_oData.m_mapSkillDefs; }
    // M8 verification hook: read-only, matching runState()'s own "expose the meta save's public
    // facts for tests/harness probes" rule.
    int f_MetaCycleIndex() const { return m_oMeta.m_iCycleIndex; }
                 // + on the Status tab: one point into the draft (attrDraft_)
               // -: one point back out of the draft
                       // Confirm: the draft becomes the attributes, and the run is saved
                          // Reset: the draft is dropped
    // S5: forging. forgeDefs() is read-only content; tryCraft() re-checks canCraft() itself (same
    // "never trust the caller" rule as tryUnlockSkill) -- it deducts gold/materials and equips the
    // result in one atomic step, so a UI bug can never spend materials without getting the item.
    const std::map<std::string, toms::sForgeRecipeDefinition>& f_ForgeDefs() const { return m_oData.m_mapForgeDefs; }
    // Meta-scope: which recipes the player has actually learned (survives rebirth). Read-only --
    // the only writer is Game::applyChapterGrants().
    const std::vector<std::string>& f_ForgeRecipesKnown() const { return m_oMeta.m_vForgeRecipesKnown; }
    // S6: the village hub. hubDefs() is read-only content; activateHubLocation() re-checks
    // hubLocationUnlocked() itself (same "never trust the caller" rule as tryUnlockSkill/tryCraft)
    // before dispatching the location's action (today, only "talk" -> startDialogue() exists).
    const std::map<std::string, toms::sHubLocationDefinition>& f_HubDefs() const { return m_oData.m_mapHubDefs; }
    // S7 (equipment actives, first slice): read-only content. battleTapActive() is the only path
    // that can spend one -- see its own declaration above.
    const std::map<std::string, toms::sActiveDefinition>& f_ActiveDefs() const { return m_oData.m_mapActiveDefs; }
    // Which active id(s) the currently equipped gear grants (equipment_system.h's
    // equippedActives(), applied to the live equipped_/equipmentDefs_) -- exposed read-only so a
    // page harness (jsActiveInfo) can ask "what's granted right now" without a private-member
    // accessor for equipped_/equipmentDefs_ themselves.
    std::vector<std::string> f_GrantedActiveIds() const { return toms::f_EquippedActives(m_oGear.f_Equipped(), m_oData.m_mapEquipmentDefs); }
    // M7 (first slice): the 15-ending table is read-only content; the only writer of
    // activeEndingId_ is Game::triggerEnding(), called from finishCombatLose() today (the only
    // trigger point this slice wires -- see its own comment for why F70/F69's rows aren't reachable
    // yet). An active ending takes over the whole screen (see modalActive()).
    const toms::sEndingsTable& f_EndingsTable() const { return m_oData.m_oEndingsTable; }
    const std::string& f_ActiveEndingId() const { return m_strActiveEndingId; }
    const toms::cFloorTable& f_FloorTable() const { return m_oFloors; }
    const std::string& f_CurrentFloorId() const { return m_oTravel.m_strCurFloorId; }
    bool f_ChapterCardVisible() const { return m_oTravel.m_fChapterCardMs > 0.0f; }
    // Mobile: enlarge the on-screen pad (1.0 on desktop) and the dialogue box.
    void f_SetUiScale(float l_fS) { if (l_fS > 0.0f) m_fUiScale = l_fS; }
    // Settings > Graphics (docs/engine/27): a phone's defaults or a desktop's (the host says which), and what is in use.
    void f_SetPhone(bool l_bPhone) { m_bPhone = l_bPhone; }
    bool f_IsPhone() const { return m_bPhone; }
    toms::gfx::sResolved f_Gfx() const { return toms::gfx::f_Resolve(m_oSettings.m_arrGfx.data(), m_bPhone); }
    // The 3D picture's size for a screen of w x h (Settings > Graphics > 3D resolution: its short side).
    void f_Gfx3DSize(uint32_t l_uW, uint32_t l_uH, uint32_t& l_uOutW, uint32_t& l_uOutH) const {
        toms::gfx::f_Target3D(l_uW, l_uH, f_Gfx().m_iRes3DShort, l_uOutW, l_uOutH);
    }
    // saveCurrentRun() itself stays where it was (private); this is the one public entry the web
    // harness probe jsSaveNow() needs, without widening the existing declaration's access.
    void f_SaveRunNow() { m_oUi.f_SaveCurrentRun(); }
private:
         // the item's icon (uiSprite name)
                     // localized, "Original" for 0
   // Settings pages
    bool f_LoadSpriteAtlas(int l_iStyle);   // builds + uploads the atlas for one art style
    // The prebuilt atlas (<dir>/atlas/game.atlas from tools/atlas) for the style, if there is one.
    bool f_LoadPrebuiltSpriteAtlas(int l_iStyle);
  // "HP +40 • DEF +1"
                   // the System tab part of buildUiState
                  // the player menu (game_player_menu.cpp)
                  // owned gear of the selected slot
   // the pm_* buttons of player.rml
                 // a slot was chosen: open its confirmation
               // the confirmation's answer: save / load, or nothing
   // parse data/store.json
                      // purchase + apply effect (or toast if poor)
    // The Sell tab (tab 4; docs/gameplay/30 §3): the materials and junk carried, one row an item with its count.
    static constexpr int m_iStoreSellTab = 4;
   // items.json "sell", else half its "price"

    cIRenderer* m_pRen = nullptr;        // the bgfx renderer, created in loadAssets
    // Every atlas, clip file and particle file the game draws, loaded once and shared (docs/engine/12_RESOURCE_MANAGER.md).
    // Declared before what holds its resources, so it goes last and frees their textures while the renderer is up.
    std::unique_ptr<toms::res::cResourceManager> m_upRes;
    // Makes render objects from JSON (render_object.h): everything the floor's objects draw (map_objects.cpp's looks).
    // A description used for many objects is made once and cloned (instance()).
    toms::cRenderObjectFactory m_oRenderFactory;
    bool m_bHotReload = false;         // setHotReload: reload changed files about once a second
    int m_iHotReloadMs = 0;
       // the loaded sprite atlas, as the cache's kSpriteAtlas
    sPlayer m_oPl;
                               // (re)loads the clips when the weapon changes
                     // picks the status; Game::update
                               // the backdrop, the player and the monster; Game::draw
    std::string m_strVersionLabel;                        // data/version.json as the title shows it (version_label.h)
    bool m_bShowVersion = true;
    // The monster on the battle screen (assets/media/anim/monster_battle.anim, tools/make_monster_battle_anims.py): the
    // clip for the battle's status -- idle; attack (its clock fired); hurt (the player's hit landed); die (the fight is
    // won) -- with the enemy's own sprite in its `body` (fitCharacter). "<status>_<enemy id>" in the file wins over the
    // shared clip. monsterRigState(): the status shown ("" = none: the file did not load, the UI's picture is drawn).
    static constexpr const char* m_pszMonsterBattleAnim = toms::key::g_pszAnimMonsterBattle;
           // the foe's sprite (the boss's own; else its type's)
       // its look's render / files (looks.json), else the shared clips
                    // Game::update
    // The battle's particles (media/fx/battle.particle; weapon_play.json "fx" picks them by weapon level): one-shot
    // effects at the player's weapon or the monster, drawn over both. Cleared when a battle starts or the screen closes.
    static constexpr const char* m_pszBattleFxFile = toms::key::g_pszFxBattle;
                          // false: none (the plain dark backdrop)
   // the worn weapon's at its level (top: its best)
   // who: -1 the player's weapon, 0.. a foe (its own)
            // a foe fell: each of its effects and sounds stopped, faded or kept ("onFoeDeath")
   // a sound of the foe's, bound to it
    // ---- the tower in climbs and the main screen (docs/gameplay/27 §3, §6; game_tower.cpp): m_oTower, m_oData ----
    // (the node tree: at the top of the class)
    void f_SetUpNodes();                          // their events answered, the tree's release (game_tower.cpp)
    void f_SyncNodes();                           // title / stage / battle by the game's state, each frame
         // what the main screen shows: handed to it with each call
   // the smith's panel: each weapon, its next level's cost
                         // the menu's "give up": the tally (all kept), then home (docs/gameplay/30 §5)
                     // the blacksmith rescued
   // the panel's rows: the weapons owned (and the bare hands)
                            // a map fight in a climb: its stamina (false: not enough)
    void f_OpenMainScreen();
    void f_CloseMainScreen();
    bool f_ClimbOn() const { return m_oTower.m_oClimb.m_bOn; }
                            // (re)starts the preview clip, fitted when a character is set
    // A resource file the game asked for is missing or broken: a message on screen (once per file) and in the log.
    void f_ResourceMissing(const std::string& l_strName, const std::string& l_strPath, const std::string& l_strError);
    // Its messages wait here until the map is on screen (startup loads happen behind the title, and a new game or a
    // load clears the notifications).
    std::vector<std::string> m_vResourceMessages;
    sFileGate m_oGate;
    toms::dl::cDownloads* m_pDownloads = nullptr;
    void f_LoadStageNow(const std::string& l_strId, eStageArrival l_eArrival);   // f_LoadStage without the file check
   // what a floor needs: walk, fight, its look, its monsters, the weapon
                            // on and over the floor or battle (not under the title)
                  // true: frozen this frame
  // dl_retry / dl_back; true when it was one
    static constexpr float m_fWalk3DTile = 100.0f;       // the map's pixels a tile, drawn in the scene
                                 // the floor's marks on the ground, its objects standing
         // a key door: a panel standing across its passage
                  // 'y' 'b' 'r'
                            // a cage ("cage:<npc>" tiles): iron bars round them (docs/gameplay/30 §2)
   // MapFloor: an object's world group (false: nothing to draw)
   // a padlock / gold arrow in a square                     // an opened stair off the screen: a badge at the edge pointing to it
            // stage3d.json "firstPerson"
                    // the walls' height: the first-person view's own, taller
            // an arrow (key or screen): a step on the map, or forward / back / aside
                      // +1 a quarter right, -1 left
    // System > Debug: gameplay (docs/gameplay/29 §2): its own object, made once with the game. It keeps the view's
    // settings (the first-person camera, the hero, the see-through walls, the fog) and saves them; the game reads them
    // from it (f_Camera, f_Fog, ...), tells it when it switches the view (f_NoteView), and answers its events (the view
    // chosen, jump to a floor, reveal / forget the floor), set in f_SetUpGameplayDebug.
    toms::cGameplayDebug m_oGameplayDebug;
    void f_SetUpGameplayDebug();
    // Auto-play (docs/gameplay/34; game_auto.cpp): the pilot, its panel, and what the game keeps of the run here
    toms::cAutoPilot m_oAutoPilot;
    toms::cAutoPanel m_oAutoPanel;
    std::string m_strAutoOut;           // its result's folder ("" none)
    bool m_bAutoWritten = false, m_bAutoWasFighting = false, m_bAutoWasWon = false, m_bAutoPanelSet = false;
    int m_iAutoFlushMs = 0;   // game time since its files were last written
    int m_iAutoDeaths = 0;              // the run's deaths when last seen (a new one: a fight lost)
    void f_SetUpAutoPanel();
    void f_AutoUpdate(int l_iDtMs);     // in f_Update: the pilot's view, its command carried out
    void f_AutoBuildView(toms::sAutoView& l_oV);
    void f_AutoApply(const toms::sAutoCmd& l_oC);
    void f_AutoWriteResult(bool l_bFinal = true);   // not final: the files so far (every game minute), so a run that hangs still shows where
    void f_AutoSeed(uint32_t l_uSeed);  // every random source of the game from the run's seed (the same run goes the same way)
    // The record (docs/gameplay/34 §6.1): run.sqlite in the run's folder; what happened each update, seen by f_AutoTrack
    toms::cRunRecord m_oAutoRecord;
    toms::sAutoProfile m_oAutoRunProfile;   // the run's settings (the pilot's, or the run played back)
    int m_iAutoUpdate = 0, m_iAutoGameMs = 0, m_iAutoSnapMs = 0;   // updates and game time since the run began; to the next snapshot
    std::string m_strAutoFloorSeen;
    bool m_bAutoFightSeen = false, m_bAutoTalkSeen = false;
    size_t m_nAutoBattleEvents = 0;
    int m_iAutoLvSeen = 0, m_iAutoFightHp0 = 0, m_iAutoFightExp0 = 0;
    void f_AutoTrackReset();
    void f_AutoTrack();                 // what happened in the last update, as record events
    void f_AutoEmit(const toms::sRecEvent& l_oE);   // into the record (a run) or checked against it (a replay)
    void f_AutoSnapshot();
    nlohmann::json f_AutoDataHashes() const;        // the data files a run depends on, by their MD5
    // the replay
    toms::cRunReplay m_oReplay;
    toms::cReplayBrowser m_oReplayBrowser;
    bool m_bReplayBrowserSet = false, m_bReplayFromBrowser = false;
    bool m_bReplaySet = false;
    void f_ReplayRestart();             // the run from its start again (a jump back)
    void f_ReplayStep();                // an update of a replay: the record's commands carried out
    // Saved states (docs/gameplay/34 §6.7; run_states.h, game_states.cpp): the whole game at a quiet moment, every 5 game
    // minutes into the record; a replay's jump starts from the last one before where it goes
    toms::cRunStates m_oAutoStates;     // a run's: when the next is due
    bool f_StateQuiet() const;          // nothing half done: a state can be made
    nlohmann::json f_StateCapture();
    bool f_StateRestore(const toms::sRecState& l_oState);   // false: it could not (nothing is promised of the game then)
    void f_StateMaybeMake();            // in f_AutoUpdate, before the update: one every 5 game minutes, at a quiet moment
    void f_StateMaybeKeep();            // a replay of a record with none: the same, kept in memory for its later jumps (C)
    void f_StateCheckAt();              // the check: the record's state at this update against the game's
    void f_StateCheckFrom(size_t l_nI); // --replay-check-states: the record played from its state l_nI
    bool m_bStateChecking = false, m_bStateCheckEach = false;
    size_t m_nStateCheckAt = 0;
    int m_iStateChecks = 0;
    std::vector<std::string> m_vStateCheckFails;
    // the tuning pause
    toms::cMonsterTuner m_oTuner;
    bool m_bTunePaused = false, m_bTunerSet = false;
    std::string m_strTuneLastSave;
    bool m_bHostTools = true;
    void f_AutoGrant(const nlohmann::json& l_jGrant);   // a profile's "grant": run flags and items given at the start
   // a one-tile sprite's height in metres (stage3d.json sprites heights)
    int m_iFxGpuThresholdOverride = -1;                 // --fx-gpu-threshold (-1: the setting)
    // Items, stats, weapon levels, gear: each its own object (docs/project/12 §8), made once with the game; their data from
    // the files at load and from the save. game_inventory.cpp hands them the player's numbers and answers.
    toms::cItemBook m_oItems;            // data/items.json, the all-item file
    using sAttrDef = toms::sAttrDef;
    using sLevelUpRule = toms::sLevelUpRule;
    toms::cPlayerStats m_oStats;         // data/stats.json: the attributes, the level-ups; the Status tab's draft
    toms::cWeaponLevels m_oWeaponLevels; // each weapon's level (the smith's, docs/gameplay/30) and EXP
    toms::cOwnedGear m_oGear;            // the weapons / armor / talents owned (in the order got) and worn
   // the monsters with a record, easiest first
   // a `requires` against the run, with the current stage
   // from its start node; false = nothing to show
                 // closes it (Topic + finishOnClose: finishes the event)
   // an event with no tile and no NPC ran: its title as a notice
   // its NPC file's "sprite", else npc_<id>, else the old table
    // (the battle's tuning, data/battle.json: m_oTuning)
    // Delayed calls of the scenes (the battle's damage numbers). battleTimers_ owns the battle's: reset when a battle
    // starts, so a number from the last fight never lands in the next one.
    toms::cTimerQueue m_oTimers;
    toms::cTimerOwner m_oBattleTimers;
   // how that weapon plays (weapon_trial.json howTo; "": none)
                          // each trial weapon's line, one after another
    std::vector<glm::vec2> m_vDebugSymbolPoints;   // the battle editor's "Try": every staff attack shows this symbol
    std::vector<int> m_vDebugSymbolTimesMs;
   // the MP that move costs that monster
    std::mt19937 m_oShakeRng{20261031u};
    std::mt19937 m_oMoveRng{20261025u};    // the monsters' next moves (reseeded each battle: the same fight goes the same way)
    // the plays' places and orders (the staff's circles, the sword's prompts, the bow's targets): new each battle and
    // each attack; a scenario test (its "test" frames) seeds it the same way every run, so its results repeat
    std::mt19937 m_oPlayRng{20261031u};
   // l_bHero: the hero's own hit (the monsters fill on); else a monster's (both wait)
   // a damage number over who (-1 the player, 0.. a foe), hitNumberDelayMs_ from now
    // current stage id
    std::string m_strCurStage;
    std::string m_strDataDir;
    // Milestone 3: story flags + main-story beat, evaluated by GameConditionContext (game.cpp)
    // for door/key gating and dialogue `requires` gating. In-memory only this milestone — reading
    // and writing this to an actual save file on disk is Milestone 5's job (Stage Select's
    // "Continue"), per docs/architecture/IMPLEMENTATION_ROADMAP.md.
    toms::sMetaSaveData m_oMeta;
    // Milestone 7: per-tile enemy/item status (Milestone 3's Entity Status System, wired in for
    // real here) -- a defeated monster or collected item stays cleared when the floor is
    // reloaded (stairs, or Milestone 5's Stage Select hub), matching the owner's decision that
    // cleared floors don't repopulate. Keyed by entityStatusKey(stageId, x, y); in-memory only
    // for now, same "persistence is later work" caveat as meta_ and missionTrackers_. An opened
    // door is recorded too (EntityStatus::Opened, see openDoor): it stays open, and costs its key once.
    std::map<std::string, std::string> m_mapEntityStatus;
    // (the content: equipment, skills, forge, hub, actives, endings, rebirth -- m_oData)
    // Empty = no ending showing. The one writer is Game::triggerEnding() (game_combat.cpp);
    // dismissEndingScreen()/rebirth() (public, see their declarations above) both clear it.
    std::string m_strActiveEndingId;
    // The starting stats newGame() AND Game::rebirth() both need -- named once here instead of the
    // literals 12/4/120 living independently in two places (rebirth() computes a HALVED bonus
    // *over* these, so it needs the exact same baseline newGame() used, not just "looks about
    // right").
    static constexpr int m_iStartingAtk = 12, m_iStartingDef = 4, m_iStartingHp = 120;
    // The weapon a new game (and a rebirth) starts with, owned and equipped: the bow (owner, 2026-10-22). In battle the
    // player is drawn as the archer with it (its "battleAnim" in data/items.json).
    static constexpr const char* m_pszStartingWeapon = "bow";
    // Milestone 4 (Encounter Resolution): when a monster tile resolves to EncounterKind::
    // DialogueGate, the enemy instance is stashed here so a later `action.enterBattle` dialogue
    // choice knows what to fight. hasPendingEncounter_ guards against acting on a stale/unset
    // EnemyInst (whose numeric fields are otherwise uninitialized garbage, matching CombatState's
    // own `enemy` member convention — see startCombat()).
    sEnemyInst m_oPendingEncounterEnemy;
    bool m_bHasPendingEncounter = false;
    // Milestone 4 (Mission System): the definitions are content (m_oData.m_mapMissionDefs); the tracker map is live state
    // (a mission "started" by id is meaningful even before content defines what that id means).
    std::map<std::string, toms::sMissionTracker> m_mapMissionTrackers;
   // its title in the player's language (the id if none)
   // (its notice: a text key with {name})
    void f_WireMissionEvents();   // subscribes mission-progress handlers to the global EventBus once
    // This Game's handlers on the global EventBus: destroyed with the Game, which removes them (event_bus.h).
    std::vector<toms::cSubscription> m_vBusSubs;
    toms::cSubscription m_oOnHeroStep;   // the mover's sHeroStepAsked on m_oBus (f_SetUpMover)
    // Milestone 5: transient toast queue -- {message, remaining_ms}, decremented in update().
    std::vector<std::pair<std::string, int>> m_vNotifications;
    bool m_bPerfShown = false;          // the performance checker's window (the host draws it: game_session.cpp)
   // Stage Select's list (m_oTravel)
    // Milestone 9: stairs confirm-before-transition (m_oTravel). requestStageTransition() is what movePlayer() calls
    // instead of loadStage() directly when the player steps onto 'U'/'D'.
    void f_RequestStageTransition(const std::string& l_strTarget, bool l_bIsUp);
    bool f_WalkPassable(int l_iX, int l_iY) const;   // a tile the route may cross (plain floor, nothing on it)
    toms::sMoveGrid f_MoveGrid() const;              // the floor as the mover needs it now (cHeroMover)
    void f_SetUpMover();                             // its events: an arrow's step, a route's step
    // M2 styling spike backdrop state. Declared unguarded so Game::draw() — shared between the
    // desktop and web builds — can call drawStylingSpikeBackdrop() unconditionally; it is a no-op
    // whenever stylingSpikeVisible_ is false. GameSession drives it (F2) on desktop and web.
    bool m_bStylingSpikeVisible = false;
    int m_iTotalStages = 10;   // highest stage index (derived from data/stages at loadStage)

    // (the store: m_oShop; the in-game menu, the player menu's System tab: m_oMenuState)
    bool m_bEmulatedFormats = false;        // f_SetEmulatedFormatsAllowed
                // closes the whole menu (any page/dialog)

    // miniaudio backs both desktop (native device backends) and the browser
    // build (Web Audio via Emscripten) behind this one interface -- no-op
    // when no audio device/context is available (e.g. headless CI).
    sAudio m_oAudio;

    // ---- Title phase state (see the public title block above) ----
    toms::cTitleScreen m_oTitle;
    toms::sGameSettings m_oSettings;
    toms::cLocale m_oLocale;
    // (the slot, the play time, the autosave: m_oSave)
    static constexpr int m_iEventLogCheckEveryMs = 500;
    static constexpr int m_iAutosaveIntervalMs = 3000;   // flush at most this often, when dirty
    void f_MarkProgressDirty() { m_oSave.m_bSaveDirty = true; }   // the answer to sProgressChanged
    // Old saves keyed this floor's objects by position (and some by the file name rather than the floor id): move
    // those statuses to the keys statusKeyAt uses now. Called when a floor loads.
    void f_MigrateStatusKeys();
public:
    // Writes the run now if it has unsaved changes -- the host calls it when the window closes or the app goes to
    // the background, so the autosave's last few seconds are not lost (docs/gameplay/05_SAVE_SYSTEM.md).
    void f_FlushSave() { if (m_oSave.m_bSaveDirty && !m_oTitle.f_IsOpen()) m_oUi.f_SaveCurrentRun(); }
private:
    float m_fUiScale = 1.0f;    // setUiScale(): dialogue box size on phones
    bool m_bPhone = false;      // f_SetPhone: Settings > Graphics' defaults are a phone's
    // Test scenarios (startScenario): what was asked for, checked by scenarioCheck (m_oScenario).
    void f_StepScenarioActs();
    sArena m_oArena;
    std::set<int> m_setTutorialSeen;       // its "once" steps done since this new game began
public:
    // --skip-start-story (the screenshot tests): New Game goes straight to stage 1, as before the start story.
    void f_SetSkipStartStory(bool l_bOn) { m_bSkipStartStory = l_bOn; }
    // Reward events (docs/gameplay/07 phase 6, data/minigames.json): opened by the dialogue action {"type": "miniGame", "id": ...}.
    // Enter / a tap: start, then tap the points, then close; Esc closes when not playing.
    bool f_MiniGameOpen() const { return m_oMiniGame.m_bOpen; }
private:
    bool m_bSkipStartStory = false;
    sMiniGameState m_oMiniGame;
    toms::sMiniGameTable m_oMiniGames;   // data/minigames.json
   // dialogue action "tryWeapon": wear it, fight the training slime
                           // dialogue action "chooseWeapon": keep the worn weapon, begin
                    // the trial fight is over: back to the master's "after" node
    void f_ArenaNextFight();
    bool f_ArenaEndFight(bool l_bWon);   // true: the arena took the fight's end (finishCombatWin / Lose return at once)
    // ---- cGameArt (game_art.h): made with the game, handed its data (docs/project/14 §9)
    toms::cGameArt m_oArt{toms::cGameArt::sData{m_oSprites, m_upRes, m_oS3, m_oData, m_oItems, m_oSettings}};
    // ---- cHeroProgress (hero_progress.h): made with the game, handed its data (docs/project/14 §9)
    toms::cHeroProgress m_oProgress{toms::cHeroProgress::sData{m_oStats, m_oPl, m_oBus, m_oLocale, m_oGear, m_oData, m_oTuning, m_oWeaponLevels, m_oCs, m_oMenuState, m_oMeta, m_oRun}};
    // ---- cOverlays (overlays.h): made with the game, handed its data (docs/project/14 §9)
    toms::cOverlays m_oOverlays{toms::cOverlays::sData{m_oCs, m_oMiniGame, m_oDlg, m_oShop, m_oTravel, m_oTitle, m_oMenuState, m_strActiveEndingId, m_oMain, m_oTower}};
    // ---- cFloorRules (floor_rules.h): made with the game, handed its data (docs/project/14 §9)
    toms::cFloorRules m_oFloorRules{toms::cFloorRules::sData{m_oSt, m_oData, m_oArt, m_vRunAways, m_oOverlays, m_oPl, m_pRen, m_oTuning, m_mapEntityStatus, m_oAudio, m_oFloor, m_oMeta, m_mapMissionTrackers, m_oRun, m_oGear, m_oLocale, m_vNotifications, m_oTravel, m_oFloors, m_oBus, m_oItems, m_vRoamers, m_oPendingEncounterEnemy, m_bHasPendingEncounter, m_oDlg, m_oTower}};
    // ---- cBattleSystem (battle_system.h): made with the game, handed its data (docs/project/14 §9)
    toms::cBattleSystem m_oBattleSys{toms::cBattleSystem::sData{m_oCs, m_oTuning, m_oCellRules, m_oBView, m_oAttackMoment, m_oMoveRng, m_oPlayRng, m_oScenario, m_oPl, m_oData, m_oBattleTimers, m_oLocale, m_oSettings, m_oArena, m_oProgress, m_oGear, m_setTutorialSeen, m_bBattleLogToStderr, m_oAudio, m_oCombat, m_oMenuState, m_oMeta, m_oSt, m_oFloorRules, m_vNotifications, m_mapEntityStatus, m_oWeaponLevels, m_oTower, m_oItems, m_strCurStage, m_oGauntlet, m_oBus, m_oRun, m_mapMissionTrackers, m_oTravel, m_oGate, m_pRen, m_spBattleFxFile, m_oSpecialMoves, m_upRes, m_oBattle, m_oTimers, m_oShakeRng, m_oArt, m_oTitle, m_spBackdrop, m_oSprites, m_oTouchSettings, m_vDebugSymbolPoints, m_vDebugSymbolTimesMs, m_iFxGpuThresholdOverride}};
    // ---- cWalkView3D (walk_view3d.h): made with the game, handed its data (docs/project/14 §9)
    toms::cWalkView3D m_oWalkView{toms::cWalkView3D::sData{m_oSt, m_oArt, m_pRen, m_oMover, m_oFloorRules, m_oS3, m_oWalk, m_oData, m_oMiniMap, m_oGameplayDebug, m_oAudio, m_oFpPad, m_oOverlays, m_oGate, m_oSettings, m_oLocale, m_bPhone, m_oTitle, m_iHideMask, m_oCs, m_oDlg, m_oPl, m_fWalk3DTile, m_oFloor, m_oGear, m_oBView, m_mapFogSeen, m_mapFogSeenWidth, m_mapWalked, m_mapWalkedWidth, m_oSave, m_bPerfShown, m_oScenario}};
    // ---- cStorySystem (story_system.h): made with the game, handed its data (docs/project/14 §9)
    toms::cStorySystem m_oStory{toms::cStorySystem::sData{m_oStats, m_oPl, m_oProgress, m_oItems, m_oArt, m_oAudio, m_oBus, m_oLocale, m_oDlg, m_oMeta, m_mapMissionTrackers, m_oRun, m_oGear, m_strCurStage, m_oTuning, m_oData, m_oOverlays, m_oFloorRules, m_vNotifications, m_oMiniGames, m_oMiniGame, m_setTutorialSeen, m_oArena, m_oBattleSys, m_oCs, m_oMenuState, m_oMain, m_bHasPendingEncounter, m_oPendingEncounterEnemy, m_oSt, m_oWalk, m_mapEntityStatus, m_strActiveEndingId, m_oWeaponLevels, m_mapFogSeen, m_mapWalked, m_mapWalkedWidth, m_mapFogSeenWidth, m_oTower, m_bSkipStartStory, m_oSave}};
    // ---- cFileGate (file_gate.h): made with the game, handed its data (docs/project/14 §9)
    toms::cFileGate m_oFileGate{toms::cFileGate::sData{m_oData, m_oTitle, m_pDownloads, m_oSettings, m_pRen, m_bEmulatedFormats, m_oMenuState, m_oGate, m_oOverlays, m_oArt, m_oGear, m_oSt, m_upRes, m_oBattle, m_oBView, m_oTravel, m_oLocale, m_oAudio, m_oBus}};
    // ---- cGameUi (game_ui_system.h): made with the game, handed its data (docs/project/14 §9)
    toms::cGameUi m_oUi{toms::cGameUi::sData{m_oShop, m_oItems, m_oPl, m_oStory, m_oGear, m_oWeaponLevels, m_oProgress, m_oMenuState, m_mapEntityStatus, m_mapFogSeen, m_mapWalked, m_mapWalkedWidth, m_mapFogSeenWidth, m_oWalk, m_oRun, m_mapMissionTrackers, m_oMeta, m_vNotifications, m_oCs, m_oDlg, m_oTravel, m_oSave, m_oTitle, m_oFloors, m_oTower, m_oData, m_oAudio, m_oStats, m_oOverlays, m_oMover, m_oFileGate, m_strCurStage, m_oBus, m_oLocale, m_oSt, m_oFloorRules, m_oArt, m_oBattleSys, m_oTuning, m_iTotalStages, m_oGameplayDebug, m_oSettings, m_oWalkView, m_oSprites, m_bSkipStartStory, m_oMain, m_bShowVersion, m_strVersionLabel, m_strActiveEndingId, m_iHideMask, m_pRen, m_oBView, m_oCellRules, m_oArena, m_oMiniGame, m_oMiniGames, m_fUiScale}};
    // ---- cPreviews (previews.h): made with the game, handed its data (docs/project/14 §9)
    toms::cPreviews m_oPreviewSys{toms::cPreviews::sData{m_upRes, m_oPreviews, m_oArt, m_pRen, m_oBattleSys, m_oSprites, m_bStylingSpikeVisible}};
    TOMS_OBJECT(Game)
};
