// game.h — game logic: player, movement, auto combat, talking, stage flow, world drawing.
// The UI (title, HUD, battle, menus, ...) is RmlUi: buildUiState()/uiEvent() below, ui/ui_state.h.
#pragma once
#include "game_parts.h"      // what it is made of: the state, the nodes, the systems
#include "game_events.h"     // the signals every system may send (answered here)
#include "game_state.h"      // toms::eGameState (f_CurrentState)
#include "graphics_options.h"   // toms::gfx
#include "menu_rows.h"       // toms::sItemCell, sLogEntry, ...
#include "scene_view.h"      // toms::sBattle3DCamera, sWalk3DCamera, ...
#include "stage_arrival.h"   // eStageArrival

namespace map_detail {   // map_objects.cpp: the looks and the builder
class cRenderLook;
class cSwirlLook;
struct sBuilder;
}  // namespace map_detail

class cGame : public cTrackable, private sGameParts {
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
    friend class cChestObject;
    friend class cPlayerObject;
    friend class cMapFloor;
    friend class map_detail::cRenderLook;
    friend class map_detail::cSwirlLook;
    friend struct map_detail::sBuilder;

    // the game's answers to the signals every system may send
    toms::cSubscription m_oOnProgress = m_oBus.f_Listen<toms::sProgressChanged>([this](const toms::sProgressChanged&) { f_MarkProgressDirty(); });
    toms::cSubscription m_oOnNotify = f_AnswerNotify();
    toms::cSubscription f_AnswerNotify();
    toms::cSubscription m_oOnToast = f_AnswerToast();
    toms::cSubscription f_AnswerToast();
    toms::cSubscription m_oOnAnnounce = f_AnswerAnnounce();   // important news: a dialog with OK (announce.h)
    toms::cSubscription f_AnswerAnnounce();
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
    using sGameParts::m_iHideMask;   // TOMS_HIDE (the host sets it)
    // the game's own types, in namespace toms,, by the names the hosts use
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
    void f_SetDownloads(toms::dl::cDownloads* l_pDl);   // also gives the title's Settings its Download quality rows
    // The Windows stream test: Settings > Download quality also offers a format the GPU only has emulated (docs/engine/26 §6.2)
    void f_SetEmulatedFormatsAllowed(bool l_bOn) { m_bEmulatedFormats = l_bOn; }
    bool f_EmulatedFormatsAllowed() const { return m_bEmulatedFormats; }
    // ---- cGameArt (game_art.h): kept here for the callers outside the game
    std::string f_PathOf(const char* l_pszKey) const;
    std::string f_PathFor(const char* l_pszPattern, const std::string& l_strId) const;
    // ---- cOverlays (overlays.h): kept here for the callers outside the game
    bool f_ModalActive() const;
    bool f_StoreModal() const;
    bool f_EndingActive() const;
    // ---- cFloorRules (floor_rules.h): kept here for the callers outside the game
    void f_Interact();
    void f_DismissNotice();
    // A monster far too weak for him, cut down on the map (docs/gameplay/58; game_quick_kill.cpp)
    void f_LoadQuickKill();
    bool f_OfferQuickKill(const sEnemyInst& l_oFoe, const std::vector<sEnemyInst>& l_vParty);
    void f_GiveQuickKill();
    void f_StepQuickKill(int l_iDtMs);
    void f_ConfirmNotice();   // its yes, when it asks something; else OK
    // ---- cBattleSystem (battle_system.h): kept here for the callers outside the game
    void f_BattleTapAttack();
    void f_BattleTapDefense();
    void f_BattleTapSuper();
    void f_BattlePointer(int l_iPhase, float l_fX, float l_fY);
    bool f_BattleFinger(const toms::sKeyFingerFrame& l_oF);   // keys or a gamepad playing the fight's plays (key_finger.h)
    void f_BattleTapActive();
    void f_BattleCycleTarget(int l_iDir);
    toms::cBattleCommands& f_BattleCommands();   // the command menu (battle_commands.h)
    const std::vector<toms::sBattleEvent>& f_BattleEvents() const;
    void f_SetBattlePace(const std::string& l_strPace);
    void f_DebugForceWin();
    toms::cCinemaSystem& f_Cinema() { return m_oCinema; }   // the story's cinematics (game_cinema.cpp): the host's keys, the editor
    bool f_CinemaShows() const { return m_oCinemaState.f_Shows(); }
    bool f_BattleCellsOn() const;
    void f_BattleStepCell(int l_iDx, int l_iDy);
    bool f_FreePlayRunning() const;
    bool f_Battle3DLight() const;
    void f_DebugFireFoeEvent(int l_iFoe, int l_iEvent);
    void f_DebugSetCircleSymbols(const nlohmann::json& l_jFile);
    void f_DebugForceCircleSymbol(const std::vector<glm::vec2>& l_vPoints, const std::vector<int>& l_vTimesMs);
    bool f_DebugFillUltimate();
    int f_BattleFoeCount() const;
    void f_DebugUpdateMonster(const std::string& l_strId, const nlohmann::json& l_jRecord);
    int f_BattleFoeMoveMs(int l_iFoe) const;
    std::vector<std::string> f_BattleFoeIds() const;
    void f_SetBattleLogToStderr(bool l_bOn);
    bool f_CombatWon() const;
    bool f_CombatActive() const;
    void f_DismissVictory();
    int f_ParticleGpuThreshold() const;
    void f_OverrideParticleGpuThreshold(int l_iN);
    void f_UseDefaultBattleTuning();
    void f_SetComboPointsOnScreen(std::vector<glm::vec2> l_vPts);
    void f_SetBattleBoxes(const glm::vec4& l_v4Player, const std::vector<glm::vec4>& l_vFoes);
    void f_SetBattle3DAllowed(bool l_bAllowed);
    void f_SetActors3D(bool l_bAllowed, bool l_bWaitForFiles);   // the 3D hero and monsters (docs/engine/29 §4)
    const nlohmann::json* f_Battle3DStage() const;
    nlohmann::json f_Battle3DStageForFloor() const;
    std::vector<sBattle3DLight> f_Battle3DLights() const;
    sBattle3DCamera f_Battle3DCamera(const glm::vec2& l_v2Device, const glm::vec4& l_v4Canvas) const;
    void f_SetBattle3DView(bool l_bOn, const glm::mat4& l_mat4ViewProj, const glm::vec2& l_v2Device, const glm::vec4& l_v4DesignInDevice);
    void f_SetBattle3DComing(bool l_bComing);
    std::vector<glm::vec4> f_Battle3DShadows() const;
    // ---- cWalkView3D (walk_view3d.h): kept here for the callers outside the game
    const nlohmann::json& f_Walk3DStage() const;
    const std::string& f_Walk3DStageKey() const;
    void f_SetSceneLoading(bool l_bLoading, int l_iDtMs);
    bool f_WalkSceneShown() const;
    // the 3D town on the main screen (docs/gameplay/39_TOWN_3D.md): shown; ...and nothing over it, so its keys and pointer are the hero's
    bool f_TownShown() const;
    const nlohmann::json& f_TownStageAhead() const;   // the main screen shown: the town's stage, to load before it is opened; else null
    const std::string& f_TownStageKey() const;
    bool f_TownPlays() const;
    void f_TownHold(int l_iDx, int l_iDy, int l_iTurn);
    void f_SceneWheel(float l_fSteps);   // the 3D scene's: the town's zoom, or the walking camera's level
    void f_TownEnter();
    bool f_WorkOn() const;                              // the town's board or a job: the keys and the finger are its own (docs/gameplay/50)
    toms::cTownWork& f_Work();
    bool f_WorkPointer(int l_iPhase, float l_fX, float l_fY);
    void f_SetUpSong();
    // The cloud saves (docs/gameplay/59; game_cloud.cpp): begun by the real game's window only, never by a test or an editor
    void f_StartCloud(const std::string& l_strRules = std::string());   // another rules file than data/cloud.json (--cloud, by hand)
    void f_CloseCloud();         // the game ends: what waits is sent, for a few seconds at most
    void f_StepCloud();
    void f_ChooseCloud(bool l_bCloud);   // which of two saves that went on apart
    bool m_bCloudAsked = false;          // ...its dialog is up, or waits behind another
    float f_SongNight() const;   // the title's song: how far the sea behind it is from day to night, 0..1 (docs/gameplay/52)
    void f_SetUpWork();
    void f_StepWork(int l_iDtMs);
    void f_StepTownNews(int l_iDtMs);                   // the houses that can be built now: a dialog in the town (docs/gameplay/53)
    void f_StepBonds(int l_iDtMs);                      // the villagers' affinity: a step's scene, then its reward (docs/gameplay/51)
    void f_GiveBond();
    void f_SetSceneSpot(const nlohmann::json& l_jScene);
    sWalk3DCamera f_Walk3DCamera(float l_fDtSeconds);
    void f_SetWalk3DView(bool l_bOn, const glm::mat4& l_mat4ViewProj, const glm::vec2& l_v2Device, const glm::vec4& l_v4DesignInDevice);
    std::vector<glm::vec4> f_Walk3DShadows() const;
    std::vector<sBattle3DLight> f_Walk3DLights() const;
    sWalk3DFog f_Walk3DFog(float l_fDtSeconds);
    void f_FpPadAction(const std::string& l_strAction);
    void f_FpPadHeldDir(int& l_iDx, int& l_iDy) const;
    toms::cControls& f_Controls() { return m_oControls; }               // which key does what (docs/gameplay/46)
    toms::cControlsScreen& f_ControlsScreen() { return m_oControlsScreen; }
    void f_DrawGameplayDebug();
    // ---- auto-play (docs/gameplay/34 §3, §8; game_auto.cpp): cAutoPilot plays, fed what a player would see each update;
    // its panel (F7) starts it here or offscreen and compares the runs. f_AutoBegin: a new game first when l_bNewGame (or
    // from the title); l_strOutDir: where its result.json and run.txt go when it stops ("" none).
    bool f_AutoBegin(const toms::sAutoProfile& l_oP, const std::string& l_strOutDir, bool l_bNewGame);
    void f_AutoStop(const std::string& l_strReason) { m_oAutoPilot.f_Stop(l_strReason); }
    bool f_AutoRunning() const { return m_oAutoPilot.f_Running(); }
    bool f_AutoFinished() const { return m_oAutoPilot.f_Done() && m_bAutoWritten; }   // stopped and its result written
    float f_AutoSpeed() const { return m_oAutoPilot.f_Running() ? m_oAutoPilot.f_Profile().m_fSpeed : 1.0f; }
    // auto-play paused (the F7 panel's Pause / Continue, the Pause key): the game waits where it is, then the run goes on
    void f_AutoSetPaused(bool l_bOn) { m_bAutoPaused = l_bOn; }
    bool f_AutoPaused() const { return m_bAutoPaused && m_oAutoPilot.f_Running(); }
    // the targets offered for a quick check ("until"): each chest's run flags, revealed and opened (docs/gameplay/34 §3.7)
    std::vector<std::string> f_AutoTargets() const;
    // The battle screen has not laid this fight out yet (its plays wait): in an auto-play run the host lays the UI out
    // at once after the update, so the run does not depend on how many updates a frame has (docs/gameplay/34 §4).
    bool f_WantsUiLayout() const;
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
    void f_SetNoVisuals(bool l_bOn);
    void f_DrawReplayJumping(float l_fW, float l_fH) const { m_oReplay.f_DrawJumping(l_fW, l_fH, 2.0f); }
    // ---- cStorySystem (story_system.h): kept here for the callers outside the game
    void f_ChooseDialogue(int l_iIdx);
    void f_DebugGive(const std::string& l_strId);
    void f_DismissEndingScreen();
    bool f_Rebirth();
    void f_MiniGameTap();
    void f_CloseMiniGame();
    // ---- cFileGate (file_gate.h): kept here for the callers outside the game
    bool f_FileGateOn() const;
    bool f_DebugOn(const char* l_pszSwitch) const;
    // ---- cGameUi (game_ui_system.h): kept here for the callers outside the game
    void f_BuildUiState(toms::sUiState& l_oOut) const;
    void f_UiEvent(const std::string& l_strName, int l_iArg);
    eMenuTab f_PlayerMenuTab() const;
    void f_OpenPlayerMenu(int l_iTab = -1);
    void f_ClosePlayerMenu();
    void f_PlayerMenuTab(int l_iDelta);
    void f_PlayerMenuMove(int l_iDx, int l_iDy);
    void f_PlayerMenuActivate();
    void f_PlayerMenuBack();
    void f_ToggleInventory();
    void f_StoreKey(int l_iKey);
    void f_OpenStore();
    void f_OpenStageSelect();
    void f_CloseStageSelect();
    void f_TitleMove(int l_iDx, int l_iDy);
    void f_TitleConfirm();
    void f_TitleCancel();
    void f_RefreshSlots();
    bool f_ReadSettings();
    void f_SetUpCastStory();    // whose figure the hero is in this story, who climbs along (docs/gameplay/49)
    void f_SetUpControls();     // Settings > Controls: the keys' file, what its screen tells the game
    void f_UseDownloadQuality();   // the saved quality's files from now on (after f_SettingsArrived)
    void f_SettingsArrived();   // the web: the saved settings, read once IndexedDB has them
    std::string f_UiSpritesheet() const;
    std::vector<std::string> f_MissingUiSprites() const;
    // ---- cPreviews (previews.h): kept here for the callers outside the game
    bool f_PlayPreviewAnim(const std::string& l_strFile, const std::string& l_strClip, std::string& l_strError);
    void f_SetPreviewCharacter(const std::string& l_strSprite);
    void f_SetPreviewHeld(const std::string& l_strFile);
    void f_SetPreviewCrowd(int l_iN);
    double f_PreviewDrawMs() const;
    bool f_PlayPreviewFx(const std::string& l_strFile, const std::string& l_strEffect, std::string& l_strError);
    bool f_PlayPreviewMesh(const std::string& l_strSprite, std::string& l_strError);
    int f_PreviewFxLive() const;
    int f_PreviewFxGpuEmitters() const;
    int f_PreviewFxEmitters() const;
    void f_DrawStylingSpike();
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
    void f_TapTile(int l_iTx, int l_iTy);
    void f_CancelWalk() { m_oMover.f_Cancel(); }
    bool f_Walking() const { return m_oMover.f_Walking(); }
    // Design-space point -> the map tile drawn there (same camera maths as draw()).
    bool f_ScreenToTile(float l_fPx, float l_fPy, int& l_iTx, int& l_iTy) const;
    // Bugfix: the old desktop main never had any keyboard binding that moved dlgSel at all -- with
    // only ever one choice ever shown before this session's content, that went
    // unnoticed; now that real dialogue has 2-5 choices, the player had no way to
    // reach anything but choice 0. Wraps like invMoveSel's cursor.
    void f_DlgMoveSel(int l_iDelta) {
        int l_iN = (int)m_oDlg.m_vDlgChoices.size();
        if (l_iN <= 0) return;
        m_oDlg.m_iDlgSel = ((m_oDlg.m_iDlgSel + l_iDelta) % l_iN + l_iN) % l_iN;
    }
    std::string f_DialogueSpeaker() const { return m_oDlg.m_strDlgSpeaker; }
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
    bool f_PlayerMenuOpen() const { return m_oMenuState.m_bInGameMenuOpen; }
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
    // Settings > Download quality was changed and saved: the host relaunches the game (the web: the page reloads).
    bool f_TakeRelaunchRequest() { const bool l_bR = m_oMenuState.m_bRelaunchRequest; m_oMenuState.m_bRelaunchRequest = false; return l_bR; }
    bool f_InDialogueFlag() const { return m_oDlg.m_bInDialogue; }
    int f_DialogueSel() const { return m_oDlg.m_iDlgSel; }
    int f_DialogueChoiceCount() const { return (int)m_oDlg.m_vDlgChoices.size(); }
    std::string f_DialogueNode() const { return m_oDlg.m_strDlgNode; }
    // store system
    bool f_StoreUnlocked() const { return m_oShop.m_bStoreUnlocked; }
    bool f_StoreOpenFlag() const { return m_oShop.m_bStoreOpen; }
    const std::vector<sStoreItemDef>& f_StoreItems() const { return m_oShop.m_vStoreItems; }
    int f_StoreSel() const { return m_oShop.m_iStoreSel; }
    const std::string& f_ToastMsg() const { return m_oShop.m_strToastMsg; }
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
    bool f_NoticeOpen() const { return !m_oCinemaState.m_bOn && !m_oTravel.m_vNotices.empty(); }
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
    // Up/Down or Left/Right
    sPlayer& f_Player() { return m_oPl; }
    cIRenderer* f_Renderer() { return m_pRen; }   // for batch-metric inspection (demo)
    // The resource cache (made in loadAssets). Hot reload: files that change on disk (art, clips, effects) are read
    // again about once a second -- the editors and debug builds turn it on; a shipped game never looks.
    toms::res::cResourceManager* f_Resources() { return m_upRes.get(); }
    void f_SetHotReload(bool l_bOn) { m_bHotReload = l_bOn; }
    void f_ShowNotice(const std::string& l_strMsg);   // a few seconds at the top (live UI reload)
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
    // The prebuilt sprite atlas in use (tools/atlas): look a sprite up by name for its child rect,
    // pivot, 9-slice or tags. Empty when the game fell back to the runtime grid.
    const toms::sAtlasFile& f_SpriteAtlas() const { return m_oSprites.m_oSpriteAtlas; }

    bool f_Walk3DCullView() const { return m_oS3.m_bCullView; }   // stage3d.json "cull" "view" (the instanced walls too)
    bool f_Walk3DOn() const { return m_oWalk.m_bWalk3DOn; }
    // The floor's fog (docs/gameplay/28_STAGE_FOG.md): stage3d.json "fog", changed by F1 > Fog while the game runs.
    using sFogSettings = toms::sFogSettings;   // (kept by m_oGameplayDebug)
    sFogSettings& f_FogSettings() { return m_oGameplayDebug.f_Fog(); }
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
    void f_EndSprites();                                  // m_pRen->end(), timed (render.sprite_submit)
    const std::string& f_CurrentStageId() const { return m_strCurStage; }   // the performance checker's "where"
    // The performance checker's window (docs/engine/25): F4, or Settings > Performance checker (a phone has no F4)
    bool f_PerfShown() const { return m_bPerfShown; }
    void f_SetPerfShown(bool l_bOn) { m_bPerfShown = l_bOn; }
    // Memory (game_memory.cpp; docs/engine/33): data/memory.json; what was not used for so long let go (how many files), the
    // floor's fighters too when it was left; nearly full: the run saved, the player asked at the next quiet moment.
    toms::sKeepRules f_MemoryRules() const;
    int f_ReleaseIdle(double l_dNowS, double l_dIdleS, bool l_bFloorLeft);
    void f_MemoryFull(bool l_bVideo);
    // UI settings: applies uiFontScale_ to ImGui's global font scale. Call once per frame,
    // right after ImGui's NewFrame(), so it's in effect before anything else draws that frame.
    void f_ApplyUiSettings();
    void f_SetStylingSpikeVisible(bool l_bV) { m_bStylingSpikeVisible = l_bV; }
    sStage& f_Stage() { return m_oSt; }
    const nlohmann::json& f_EnemyTemplate(const std::string& l_strId) const { return m_oData.m_mapEnemyTpl.at(l_strId); }
private:
    // the training ground (16 §5): a monster's card spent for fights in a row with more EXP and weapon wins
private:
    // ---- S1: 佔格 / roamers --------------------------------------------------------------------
    // True when the entity's footprint covers tile (x,y) -- the anchor is its top-left tile, so a
    // 2x2 boss "is" on all four of its tiles for blocking (F4/F6), bump-to-fight (F6) and pickup
    // purposes. One predicate, used by movement, interaction and the roamer grid query alike.
    static bool f_EntityCovers(const sEntity& l_oE, int l_iX, int l_iY);
    // F5 y-sort key (bottom-most occupied row) for an entity -- and the same thing for a loose
    // position/footprint pair, so the player (always 1x1) sorts in the same pass as the entities.
    int f_FootprintSortKeyT(const sEntity& l_oE) const { return toms::f_FootprintSortKey(l_oE.m_iY, l_oE.m_oFp); }
    int f_FootprintSortKeyT(int /*x*/, int l_iY, const toms::sFootprint& l_oFp) const {
        return toms::f_FootprintSortKey(l_iY, l_oFp);
    }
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
    // Settings > Graphics > Text size (docs/gameplay/12 §4.3): what the UI's text is multiplied by. The host says every
    // frame how big the screen is (its short side, pixels).
    void f_SetScreenShort(int l_iPixels) { m_iScreenShort = l_iPixels; }
    float f_TextScale() const { return toms::gfx::f_TextScale(m_oSettings.m_arrGfx[toms::gfx::g_iTextSize], m_bPhone, m_iScreenShort); }
    toms::gfx::sResolved f_Gfx() const { return toms::gfx::f_Resolve(m_oSettings.m_arrGfx.data(), m_bPhone); }
    // The 3D picture's size for a screen of w x h (Settings > Graphics > 3D resolution: its short side).
    void f_Gfx3DSize(uint32_t l_uW, uint32_t l_uH, uint32_t& l_uOutW, uint32_t& l_uOutH) const {
        toms::gfx::f_Target3D(l_uW, l_uH, f_Gfx().m_iRes3DShort, l_uOutW, l_uOutH);
    }
    // saveCurrentRun() itself stays where it was (private); this is the one public entry the web
    // harness probe jsSaveNow() needs, without widening the existing declaration's access.
    void f_SaveRunNow();
    void f_StepMemoryAsk();
    int m_iMemoryAsk = 0;   // the dialog waiting to be shown: 1 the graphics card's memory, 2 the RAM
private:
    bool f_LoadSpriteAtlas();           // reads and uploads the sprite atlas, or says how to build it
    bool f_LoadPrebuiltSpriteAtlas();   // <media>/atlas/game.atlas from tools/atlas

    // ---- the tower in climbs and the main screen (docs/gameplay/27 §3, §6; game_tower.cpp): m_oTower, m_oData ----
    // (the node tree: at the top of the class)
    void f_SetUpNodes();                          // their events answered, the tree's release (game_tower.cpp)
    void f_SyncNodes();                           // title / stage / battle by the game's state, each frame
    void f_OpenMainScreen();
    void f_CloseMainScreen();
    bool f_ClimbOn() const { return m_oTower.m_oClimb.m_bOn; }
    // A resource file the game asked for is missing or broken: a message on screen (once per file) and in the log.
    void f_ResourceMissing(const std::string& l_strName, const std::string& l_strPath, const std::string& l_strError);
    void f_LoadStageNow(const std::string& l_strId, eStageArrival l_eArrival);   // f_LoadStage without the file check
    void f_SetUpGameplayDebug();
    void f_SetUpAutoPanel();
    void f_AutoUpdate(int l_iDtMs);     // in f_Update: the pilot's view, its command carried out
    void f_AutoBuildView(toms::sAutoView& l_oV);
    void f_AutoApply(const toms::sAutoCmd& l_oC);
    void f_AutoWriteResult(bool l_bFinal = true);   // not final: the files so far (every game minute), so a run that hangs still shows where
    void f_AutoSeed(uint32_t l_uSeed);  // every random source of the game from the run's seed (the same run goes the same way)
    void f_AutoTrackReset();
    void f_AutoTrack();                 // what happened in the last update, as record events
    void f_AutoEmit(const toms::sRecEvent& l_oE);   // into the record (a run) or checked against it (a replay)
    void f_AutoSnapshot();
    nlohmann::json f_AutoDataHashes() const;        // the data files a run depends on, by their MD5
    void f_ReplayRestart();             // the run from its start again (a jump back)
    void f_ReplayStep();                // an update of a replay: the record's commands carried out
    bool f_StateQuiet() const;          // nothing half done: a state can be made
    nlohmann::json f_StateCapture();
    bool f_StateRestore(const toms::sRecState& l_oState);   // false: it could not (nothing is promised of the game then)
    void f_StateMaybeMake();            // in f_AutoUpdate, before the update: one every 5 game minutes, at a quiet moment
    void f_StateMaybeKeep();            // a replay of a record with none: the same, kept in memory for its later jumps (C)
    void f_StateCheckAt();              // the check: the record's state at this update against the game's
    void f_StateCheckFrom(size_t l_nI); // --replay-check-states: the record played from its state l_nI
    void f_AutoGrant(const nlohmann::json& l_jGrant);   // a profile's "grant": run flags and items given at the start
    using sAttrDef = toms::sAttrDef;
    using sLevelUpRule = toms::sLevelUpRule;
    void f_WireMissionEvents();   // subscribes mission-progress handlers to the global EventBus once
    // This Game's handlers on the global EventBus: destroyed with the Game, which removes them (event_bus.h).
    std::vector<toms::cSubscription> m_vBusSubs;
    toms::cSubscription m_oOnHeroFaces;  // cFloorRules' sHeroFaces: the way he looks (walk_state.h)
    toms::cSubscription m_oOnHeroStep;   // the mover's sHeroStepAsked on m_oBus (f_SetUpMover)
    // Milestone 9: stairs confirm-before-transition (m_oTravel). requestStageTransition() is what movePlayer() calls
    // instead of loadStage() directly when the player steps onto 'U'/'D'.
    void f_RequestStageTransition(const std::string& l_strTarget, bool l_bIsUp);
    bool f_WalkPassable(int l_iX, int l_iY) const;   // a tile the route may cross (plain floor, nothing on it)
    void f_SetUpDungeon();                             // game_dungeon.cpp: the dungeon tower and the debug page's maze (docs/gameplay/38)
    std::string f_DungeonStageFile(const std::string& l_strId) const;
    void f_WalkMaze(const nlohmann::json& l_jStage);   // the debug page's maze: kept in the save folder's cache, then walked (docs/gameplay/38)
    std::vector<std::string> f_MazeMonsters(int l_iFloor);   // a tower floor's plain monsters (0: the floor he came from), for a maze's packs
    void f_ArriveOnFloor();                          // a floor just loaded: its view; a test maze starts unseen
    toms::sMoveGrid f_MoveGrid() const;              // the floor as the mover needs it now (cHeroMover)
    void f_SetUpMover();                             // its events: an arrow's step, a route's step

    // ---- the story's cinematics (game_cinema.cpp, docs/gameplay/48)
    void f_SetUpCinema();
    nlohmann::json f_ReadScene(const std::string& l_strScene) const;   // "ch01/c1_rescue_baker"
    bool f_StartScene(const std::string& l_strScene, const std::string& l_strEvent);
    bool f_PlayEventScene(const std::string& l_strEvent);   // the event's own, instead of its actions now; they come after it
    void f_CinemaAhead();
    void f_SceneFight(const nlohmann::json& l_jMonsters, const std::string& l_strPlace);
    void f_StepCinema(int l_iDtMs);
    void f_FinishSceneEvent();   // the scene of an event was seen: the event itself
    void f_StepEndingScene();
    bool f_FightShown() const;
    bool f_SceneFightLeft() const;            // a scene's fight is over, the scene not on again yet
    bool f_ScenarioCinematic(const nlohmann::json& l_jC, std::string& l_strError);
    void f_MarkProgressDirty() { m_oSave.m_oClock.f_Changed(); }   // the answer to sProgressChanged
    // Old saves keyed this floor's objects by position (and some by the file name rather than the floor id): move
    // those statuses to the keys statusKeyAt uses now. Called when a floor loads.
    void f_MigrateStatusKeys();
public:
    // Writes the run now if it has unsaved changes -- the host calls it when the window closes or the app goes to
    // the background, so the autosave's last few seconds are not lost (docs/gameplay/05_SAVE_SYSTEM.md).
    void f_FlushSave();
private:
    // Test scenarios (startScenario): what was asked for, checked by scenarioCheck (m_oScenario).
    void f_StepScenarioActs();
    // starting one, step by step (game_scenario.cpp, scenario_scenes.cpp); false: l_strError says what is wrong
    bool f_ScenarioBad(std::string& l_strError, const std::string& l_strWhat) const;
    void f_ScenarioSettings(const nlohmann::json& l_jSc, const std::string& l_strDefaultName);
    void f_ScenarioStory(const nlohmann::json& l_jSc);
    bool f_ScenarioPlayer(const nlohmann::json& l_jSc, std::string& l_strError);
    bool f_ScenarioScene(const nlohmann::json& l_jSc, std::string& l_strError);
    bool f_ScenarioBattle(const nlohmann::json& l_jSc, std::string& l_strError);
    bool f_ScenarioArena(const nlohmann::json& l_jSc, std::string& l_strError);
    bool f_ScenarioDialogue(const nlohmann::json& l_jSc, std::string& l_strError);
    bool f_ScenarioMenu(const nlohmann::json& l_jSc, std::string& l_strError);
    // checking one (scenario_check.cpp): each part says in the report what does not hold
    void f_CheckScene(toms::sScenarioReport& l_oRep, const std::string& l_strScene) const;
    void f_CheckProgress(toms::sScenarioReport& l_oRep) const;
    void f_CheckView(toms::sScenarioReport& l_oRep) const;
    void f_CheckBattle(toms::sScenarioReport& l_oRep) const;
public:
    // --skip-start-story (the screenshot tests): New Game goes straight to stage 1, as before the start story.
    void f_SetSkipStartStory(bool l_bOn) { m_bSkipStartStory = l_bOn; }
    // A run from Visual Studio or a web page on this computer: a story marked "developerOpen" can be played at once (docs/gameplay/49 Q313).
    void f_SetDeveloperRun(bool l_bOn);
    // Reward events (docs/gameplay/07 phase 6, data/minigames.json): opened by the dialogue action {"type": "miniGame", "id": ...}.
    // Enter / a tap: start, then tap the points, then close; Esc closes when not playing.
    bool f_MiniGameOpen() const { return m_oMiniGame.m_bOpen; }
private:
    void f_ArenaNextFight();
    bool f_ArenaEndFight(bool l_bWon);   // true: the arena took the fight's end (finishCombatWin / Lose return at once)
    TOMS_OBJECT(Game)
};
