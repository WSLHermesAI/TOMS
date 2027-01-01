// game_calls.cpp -- the calls cGame hands to its systems for the hosts (the window, the editors). Here and not in game.h, so
// a file that includes game.h does not compile these systems' headers too (docs/project/15 §3).
#include "game.h"
#include "actor_cast.h"

#include "announce.h"
#include "travel_state.h"
#include "battle_system.h"
#include "cinema_system.h"
#include "file_gate.h"
#include "floor_rules.h"
#include "game_art.h"
#include "game_helpers.h"
#include "game_ui_system.h"
#include "graphics_level.h"
#include "hero_progress.h"
#include "overlays.h"
#include "previews.h"
#include "res_keys.h"
#include "story_system.h"
#include "town_view.h"
#include "vfs.h"
#include "walk_camera.h"
#include "walk_view3d.h"

#include <cstdlib>

using namespace toms::game_detail;

toms::cSubscription cGame::f_AnswerNotify() {
    return m_oBus.f_Listen<toms::sNotify>([this](const toms::sNotify& l_oE) { m_oStory.f_PushNotification(l_oE.m_strText); });
}
toms::cSubscription cGame::f_AnswerToast() {
    return m_oBus.f_Listen<toms::sToast>([this](const toms::sToast& l_oE) { m_oShop.m_strToastMsg = l_oE.m_strText; m_oShop.m_strToastGood = l_oE.m_bGood ? l_oE.m_strText : std::string(); m_oShop.m_iToastTimer = l_oE.m_iMs; });
}
toms::cSubscription cGame::f_AnswerAnnounce() {
    return m_oBus.f_Listen<toms::sAnnounce>([this](const toms::sAnnounce& l_oE) { toms::f_Announce(m_oTravel.m_vNotices, l_oE.m_strTitle, l_oE.m_strLine); });
}
std::string cGame::f_PathOf(const char* l_pszKey) const { return m_oArt.f_PathOf(l_pszKey); }
std::string cGame::f_PathFor(const char* l_pszPattern, const std::string& l_strId) const { return m_oArt.f_PathFor(l_pszPattern, l_strId); }
bool cGame::f_ModalActive() const { return m_oOverlays.f_ModalActive(); }
bool cGame::f_StoreModal() const { return m_oOverlays.f_StoreModal(); }
bool cGame::f_EndingActive() const { return m_oOverlays.f_EndingActive(); }
void cGame::f_Interact() { m_oFloorRules.f_Interact(); }
void cGame::f_DismissNotice() { m_oFloorRules.f_DismissNotice(); }
void cGame::f_BattleTapAttack() { m_oBattleSys.f_BattleTapAttack(); }
void cGame::f_BattleTapDefense() { m_oBattleSys.f_BattleTapDefense(); }
void cGame::f_BattleTapSuper() { m_oBattleSys.f_BattleTapSuper(); }
void cGame::f_BattlePointer(int l_iPhase, float l_fX, float l_fY) {
    if (f_WorkPointer(l_iPhase, l_fX, l_fY)) return;   // a job in the town (docs/gameplay/50)
    if (f_TownPlays()) { if (l_iPhase == 1) m_oTown.f_Pointer(1, l_fX, l_fY); return; }   // a drag turns the town (its press and release: f_HandleTouch)
    m_oBattleSys.f_BattlePointer(l_iPhase, l_fX, l_fY); }
void cGame::f_BattleTapActive() { m_oBattleSys.f_BattleTapActive(); }
void cGame::f_BattleCycleTarget(int l_iDir) { m_oBattleSys.f_BattleCycleTarget(l_iDir); }
toms::cBattleCommands& cGame::f_BattleCommands() { return m_oBattleSys.f_Commands(); }
const std::vector<toms::sBattleEvent>& cGame::f_BattleEvents() const { return m_oBattleSys.f_BattleEvents(); }
void cGame::f_SetBattlePace(const std::string& l_strPace) { m_oBattleSys.f_SetBattlePace(l_strPace); }
void cGame::f_DebugForceWin() { m_oBattleSys.f_DebugForceWin(); }
bool cGame::f_BattleCellsOn() const { return m_oBattleSys.f_BattleCellsOn(); }
void cGame::f_BattleStepCell(int l_iDx, int l_iDy) { m_oBattleSys.f_BattleStepCell(l_iDx, l_iDy); }
bool cGame::f_FreePlayRunning() const { return m_oBattleSys.f_FreePlayRunning(); }
bool cGame::f_Battle3DLight() const { return m_oBattleSys.f_Battle3DLight(); }
void cGame::f_DebugFireFoeEvent(int l_iFoe, int l_iEvent) { m_oBattleSys.f_DebugFireFoeEvent(l_iFoe, l_iEvent); }
void cGame::f_DebugSetCircleSymbols(const nlohmann::json& l_jFile) { m_oBattleSys.f_DebugSetCircleSymbols(l_jFile); }
void cGame::f_DebugForceCircleSymbol(const std::vector<glm::vec2>& l_vPoints, const std::vector<int>& l_vTimesMs) { m_oBattleSys.f_DebugForceCircleSymbol(l_vPoints, l_vTimesMs); }
bool cGame::f_DebugFillUltimate() { return m_oBattleSys.f_DebugFillUltimate(); }
int cGame::f_BattleFoeCount() const { return m_oBattleSys.f_BattleFoeCount(); }
void cGame::f_DebugUpdateMonster(const std::string& l_strId, const nlohmann::json& l_jRecord) { m_oBattleSys.f_DebugUpdateMonster(l_strId, l_jRecord); }
int cGame::f_BattleFoeMoveMs(int l_iFoe) const { return m_oBattleSys.f_BattleFoeMoveMs(l_iFoe); }
std::vector<std::string> cGame::f_BattleFoeIds() const { return m_oBattleSys.f_BattleFoeIds(); }
void cGame::f_SetBattleLogToStderr(bool l_bOn) { m_oBattleSys.f_SetBattleLogToStderr(l_bOn); }
bool cGame::f_CombatWon() const { return m_oBattleSys.f_CombatWon(); }
bool cGame::f_CombatActive() const { return m_oBattleSys.f_CombatActive(); }
void cGame::f_DismissVictory() { m_oBattleSys.f_DismissVictory(); }
int cGame::f_ParticleGpuThreshold() const { return m_oBattleSys.f_ParticleGpuThreshold(); }
void cGame::f_OverrideParticleGpuThreshold(int l_iN) { m_oBattleSys.f_OverrideParticleGpuThreshold(l_iN); }
void cGame::f_UseDefaultBattleTuning() { m_oBattleSys.f_UseDefaultBattleTuning(); }
void cGame::f_SetComboPointsOnScreen(std::vector<glm::vec2> l_vPts) { m_oBattleSys.f_SetComboPointsOnScreen(l_vPts); }
void cGame::f_SetBattleBoxes(const glm::vec4& l_v4Player, const std::vector<glm::vec4>& l_vFoes) { m_oBattleSys.f_SetBattleBoxes(l_v4Player, l_vFoes); }
void cGame::f_SetActors3D(bool l_bAllowed, bool l_bWaitForFiles) { m_oCast.f_SetAllowed(l_bAllowed); m_oCast.f_SetWait(l_bWaitForFiles); m_oWalkView.f_SetWaitForModels(l_bWaitForFiles); }
void cGame::f_SetBattle3DAllowed(bool l_bAllowed) { m_oBattleSys.f_SetBattle3DAllowed(l_bAllowed); }
const nlohmann::json* cGame::f_Battle3DStage() const {   // (a cinematic: its own place, camera, light; none while the web's files are on their way, or it would fail for good)
    if (m_oCinema.f_ShowsPlace()) return m_oFileGate.f_FileGateOn() ? nullptr : m_oCinema.f_Stage();
    return m_oBattleSys.f_Battle3DStage();
}
nlohmann::json cGame::f_Battle3DStageForFloor() const {
    if (m_oCinema.f_On()) return m_oFileGate.f_FileGateOn() ? nlohmann::json() : m_oCinema.f_StageAhead();
    return m_oBattleSys.f_Battle3DStageForFloor();
}
std::vector<toms::sBattle3DLight> cGame::f_Battle3DLights() const { return m_oCinema.f_ShowsPlace() ? m_oCinema.f_Lights() : m_oBattleSys.f_Battle3DLights(); }
toms::sBattle3DCamera cGame::f_Battle3DCamera(const glm::vec2& l_v2Device, const glm::vec4& l_v4Canvas) const { return m_oCinema.f_ShowsPlace() ? m_oCinema.f_Camera(l_v2Device, l_v4Canvas) : m_oBattleSys.f_Battle3DCamera(l_v2Device, l_v4Canvas); }
void cGame::f_SetBattle3DView(bool l_bOn, const glm::mat4& l_mat4ViewProj, const glm::vec2& l_v2Device, const glm::vec4& l_v4DesignInDevice) {
    const bool l_bScene = m_oCinema.f_ShowsPlace();
    if (!m_oCinema.f_InTown()) m_oCinema.f_SetView(l_bOn && l_bScene, l_mat4ViewProj, l_v2Device, l_v4DesignInDevice);
    m_oBattleSys.f_SetBattle3DView(l_bOn && !l_bScene, l_mat4ViewProj, l_v2Device, l_v4DesignInDevice);
}
void cGame::f_SetBattle3DComing(bool l_bComing) { m_oBattleSys.f_SetBattle3DComing(l_bComing); }
std::vector<glm::vec4> cGame::f_Battle3DShadows() const { return m_oCinema.f_ShowsPlace() ? m_oCinema.f_Shadows() : m_oBattleSys.f_Battle3DShadows(); }
// the 3D town on the main screen (docs/gameplay/39): the host draws it as a floor. Not behind the board or a job (docs/gameplay/50)
// (a cinematic in the town: the town, from its camera, with only its people: docs/gameplay/51)
bool cGame::f_TownShown() const { return m_oCinema.f_InTown() ? !m_oTitle.f_IsOpen() : m_oTown.f_IsOpen() && !m_oWorkState.f_On() && m_oOverlays.f_MainOpen() && !m_oTitle.f_IsOpen() && !m_oOverlays.f_EndingActive(); }
bool cGame::f_TownPlays() const { return f_TownShown() && !m_oOverlays.f_OverMain(); }
const nlohmann::json& cGame::f_TownStageAhead() const {
    static const nlohmann::json l_jNone;
    return (m_oOverlays.f_MainOpen() || m_oCinema.f_InTown()) && !m_oTitle.f_IsOpen() ? m_oTown.f_StageAhead() : l_jNone;
}
const std::string& cGame::f_TownStageKey() const { return m_oTown.f_StageKey(); }
void cGame::f_TownHold(int l_iDx, int l_iDy, int l_iTurn) { m_oTown.f_Hold(l_iDx, l_iDy, l_iTurn); }
void cGame::f_SceneWheel(float l_fSteps) {
    if (f_TownPlays()) m_oTown.f_Wheel(l_fSteps);
    else if (m_oWalk.m_bWalk3DOn && m_oWalkView.f_WalkSceneShown() && !m_oOverlays.f_ModalActive()) m_oWalkView.f_Camera().f_Wheel(l_fSteps);   // (docs/gameplay/45)
}
void cGame::f_TownEnter() { m_oTown.f_EnterNear(); }
const nlohmann::json& cGame::f_Walk3DStage() const { return m_oCinema.f_InTown() ? m_oTown.f_StageAhead() : f_TownShown() ? m_oTown.f_Stage() : m_oWalkView.f_Walk3DStage(); }
const std::string& cGame::f_Walk3DStageKey() const { return f_TownShown() ? m_oTown.f_StageKey() : m_oWalkView.f_Walk3DStageKey(); }
void cGame::f_SetSceneLoading(bool l_bLoading, int l_iDtMs) { m_oWalkView.f_SetSceneLoading(l_bLoading, l_iDtMs); }
bool cGame::f_WalkSceneShown() const { return f_TownShown() || m_oWalkView.f_WalkSceneShown(); }
toms::sWalk3DCamera cGame::f_Walk3DCamera(float l_fDtSeconds) {
    if (m_oCinema.f_InTown()) return m_oCinema.f_TownCamera();
    if (f_TownShown()) return m_oTown.f_Camera(l_fDtSeconds);
    toms::sWalk3DCamera l_oCam = m_oWalkView.f_Walk3DCamera(l_fDtSeconds);
    m_oCinema.f_LeadFloorCamera(l_oCam, l_fDtSeconds);
    return l_oCam;
}
void cGame::f_SetWalk3DView(bool l_bOn, const glm::mat4& l_mat4ViewProj, const glm::vec2& l_v2Device, const glm::vec4& l_v4DesignInDevice) {
    const bool l_bTown = f_TownShown(), l_bScene = m_oCinema.f_InTown();
    if (l_bScene) m_oCinema.f_SetView(l_bOn, l_mat4ViewProj, l_v2Device, l_v4DesignInDevice);
    m_oTown.f_SetView(l_bOn && l_bTown && !l_bScene, l_mat4ViewProj, l_v2Device, l_v4DesignInDevice);
    m_oWalkView.f_SetWalk3DView(l_bOn && !l_bTown, l_mat4ViewProj, l_v2Device, l_v4DesignInDevice);
}
std::vector<glm::vec4> cGame::f_Walk3DShadows() const { return m_oCinema.f_InTown() ? m_oCinema.f_Shadows() : f_TownShown() ? m_oTown.f_Shadows() : m_oWalkView.f_Walk3DShadows(); }
std::vector<toms::sBattle3DLight> cGame::f_Walk3DLights() const { return f_TownShown() ? m_oTown.f_Lights(f_Gfx().m_iStairLights) : m_oWalkView.f_Walk3DLights(); }
toms::sWalk3DFog cGame::f_Walk3DFog(float l_fDtSeconds) { return f_TownShown() ? toms::sWalk3DFog() : m_oWalkView.f_Walk3DFog(l_fDtSeconds); }
void cGame::f_FpPadAction(const std::string& l_strAction) { m_oWalkView.f_FpPadAction(l_strAction); }
void cGame::f_FpPadHeldDir(int& l_iDx, int& l_iDy) const { m_oWalkView.f_FpPadHeldDir(l_iDx, l_iDy); }
bool cGame::f_BattleFinger(const toms::sKeyFingerFrame& l_oF) { return m_oBattleSys.f_BattleFinger(l_oF); }
void cGame::f_DrawGameplayDebug() { m_oWalkView.f_DrawGameplayDebug(); }
bool cGame::f_WantsUiLayout() const { return m_oBattleSys.f_WantsLayout(); }
void cGame::f_SetNoVisuals(bool l_bOn) { m_oBattleSys.f_SetNoVisuals(l_bOn); }
void cGame::f_ChooseDialogue(int l_iIdx) { m_oStory.f_ChooseDialogue(l_iIdx); }
void cGame::f_DebugGive(const std::string& l_strId) { m_oStory.f_DebugGive(l_strId); }
void cGame::f_DismissEndingScreen() { m_oStory.f_DismissEndingScreen(); }
bool cGame::f_Rebirth() { return m_oStory.f_Rebirth(); }
void cGame::f_MiniGameTap() { m_oStory.f_MiniGameTap(); }
void cGame::f_CloseMiniGame() { m_oStory.f_CloseMiniGame(); }
bool cGame::f_FileGateOn() const { return m_oFileGate.f_FileGateOn(); }
void cGame::f_SetDeveloperRun(bool l_bOn) { m_oTower.m_bDeveloper = l_bOn; }
bool cGame::f_DebugOn(const char* l_pszSwitch) const { return m_oFileGate.f_DebugOn(l_pszSwitch); }
void cGame::f_BuildUiState(toms::sUiState& l_oOut) const {
    if (f_SceneFightLeft() && !m_oTitle.f_IsOpen()) { l_oOut = toms::sUiState{}; m_oCinema.f_FillUi(l_oOut.m_oCinema, true); return; }   // (not the floor for a moment)
    if (m_oCinema.f_On() && m_oCinemaState.f_Shows() && !m_oTitle.f_IsOpen()) { l_oOut = toms::sUiState{}; m_oCinema.f_FillUi(l_oOut.m_oCinema); return; }   // only the cinematic's
    m_oUi.f_BuildUiState(l_oOut);
}
void cGame::f_UiEvent(const std::string& l_strName, int l_iArg) { if (!m_oCinema.f_UiEvent(l_strName, l_iArg)) m_oUi.f_UiEvent(l_strName, l_iArg); }
toms::eMenuTab cGame::f_PlayerMenuTab() const { return m_oUi.f_PlayerMenuTab(); }
void cGame::f_OpenPlayerMenu(int l_iTab) { m_oUi.f_OpenPlayerMenu(l_iTab); }
void cGame::f_ClosePlayerMenu() { m_oUi.f_ClosePlayerMenu(); }
void cGame::f_PlayerMenuTab(int l_iDelta) { m_oUi.f_PlayerMenuTab(l_iDelta); }
void cGame::f_PlayerMenuMove(int l_iDx, int l_iDy) { m_oUi.f_PlayerMenuMove(l_iDx, l_iDy); }
void cGame::f_PlayerMenuActivate() { m_oUi.f_PlayerMenuActivate(); }
void cGame::f_PlayerMenuBack() { m_oUi.f_PlayerMenuBack(); }
void cGame::f_ToggleInventory() { m_oUi.f_ToggleInventory(); }
void cGame::f_StoreKey(int l_iKey) { m_oUi.f_StoreKey(l_iKey); }
void cGame::f_OpenStore() { m_oUi.f_OpenStore(); }
void cGame::f_OpenStageSelect() { m_oUi.f_OpenStageSelect(); }
void cGame::f_CloseStageSelect() { m_oUi.f_CloseStageSelect(); }
void cGame::f_TitleMove(int l_iDx, int l_iDy) { m_oUi.f_TitleMove(l_iDx, l_iDy); }
void cGame::f_TitleConfirm() { m_oUi.f_TitleConfirm(); }
void cGame::f_TitleCancel() { m_oUi.f_TitleCancel(); }
void cGame::f_RefreshSlots() { m_oUi.f_RefreshSlots(); }
std::string cGame::f_UiSpritesheet() const { return m_oUi.f_UiSpritesheet(); }
std::vector<std::string> cGame::f_MissingUiSprites() const { return m_oUi.f_MissingUiSprites(); }
bool cGame::f_PlayPreviewAnim(const std::string& l_strFile, const std::string& l_strClip, std::string& l_strError) { return m_oPreviewSys.f_PlayPreviewAnim(l_strFile, l_strClip, l_strError); }
void cGame::f_SetPreviewCharacter(const std::string& l_strSprite) { m_oPreviewSys.f_SetPreviewCharacter(l_strSprite); }
void cGame::f_SetPreviewHeld(const std::string& l_strFile) { m_oPreviewSys.f_SetPreviewHeld(l_strFile); }
void cGame::f_SetPreviewCrowd(int l_iN) { m_oPreviewSys.f_SetPreviewCrowd(l_iN); }
double cGame::f_PreviewDrawMs() const { return m_oPreviewSys.f_PreviewDrawMs(); }
bool cGame::f_PlayPreviewFx(const std::string& l_strFile, const std::string& l_strEffect, std::string& l_strError) { return m_oPreviewSys.f_PlayPreviewFx(l_strFile, l_strEffect, l_strError); }
bool cGame::f_PlayPreviewMesh(const std::string& l_strSprite, std::string& l_strError) { return m_oPreviewSys.f_PlayPreviewMesh(l_strSprite, l_strError); }
int cGame::f_PreviewFxLive() const { return m_oPreviewSys.f_PreviewFxLive(); }
int cGame::f_PreviewFxGpuEmitters() const { return m_oPreviewSys.f_PreviewFxGpuEmitters(); }
int cGame::f_PreviewFxEmitters() const { return m_oPreviewSys.f_PreviewFxEmitters(); }
void cGame::f_DrawStylingSpike() { m_oPreviewSys.f_DrawStylingSpike(); }
void cGame::f_ShowNotice(const std::string& l_strMsg) { m_oStory.f_PushNotification(l_strMsg); }
void cGame::f_SaveRunNow() { m_oUi.f_SaveCurrentRun(); }
void cGame::f_FlushSave() {   // and not before it is on the disk: the game may end now
    if (m_oUi.f_SaveFailed()) m_oSave.m_oClock.f_Changed();
    if (m_oSave.m_oClock.f_Dirty() && !m_oTitle.f_IsOpen()) m_oUi.f_SaveCurrentRun();
    m_oUi.f_WaitSaved();
}
bool cGame::f_EntityCovers(const sEntity& l_oE, int l_iX, int l_iY) { return toms::cFloorRules::f_EntityCovers(l_oE, l_iX, l_iY); }

// settings.json read into the game: the language, the title's rows, the camera's level. False: no such file, the defaults.
bool cGame::f_ReadSettings() {
    toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
    bool l_bFound = false;
    m_oSettings = toms::f_LoadGameSettings(toms::f_SettingsPath(), &l_bFound);
    if (m_bPhone && m_oSettings.m_iSchemaVersion < 4) toms::gfx::f_PcLevelToPhone(m_oSettings.m_arrGfx.data(), m_oSettings.m_iBattle3D);   // (saved with the next change)
    m_oControls.f_LoadPlayer(m_oSettings.m_jControls);   // Settings > Controls (docs/gameplay/46)
    m_oGameplayDebug.f_LoadSaved();   // System > Debug: gameplay's, saved (docs/gameplay/29 §2)
    // TOMS_LANGUAGE (the test runners: "en") picks the language without saving it; a saved language that is not
    // offered (text.json "offered") plays in English
    const char* l_pszForced = std::getenv("TOMS_LANGUAGE");
    if (!m_oLocale.f_SetLanguage(l_pszForced && *l_pszForced ? std::string(l_pszForced) : m_oSettings.m_strLanguage)) m_oLocale.f_SetLanguage("en");
    if (!(l_pszForced && *l_pszForced)) m_oSettings.m_strLanguage = m_oLocale.f_LanguageCode();
    m_oTitle.f_SetSlotCount(m_oSettings.m_iSlotCount);
    m_oTitle.f_SetLanguageCount(m_oLocale.f_LanguageCount());
    m_oTitle.f_SetLanguageIndex(m_oLocale.f_LanguageIndex());
    return l_bFound;
}

void cGame::f_SetUpControls() {
    m_oControls.f_Load(f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataKeymap)));
    m_oControls.f_LoadPlayer(m_oSettings.m_jControls);
    m_oControlsScreen.f_SetOnEvent([this](toms::eControlsEvent l_eE) {
        if (l_eE == toms::eControlsEvent::Changed) {
            toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
            toms::f_SaveGameSettings(toms::f_SettingsPath(), m_oSettings);
        }
        m_oAudio.f_Play(l_eE == toms::eControlsEvent::Refused ? toms::key::g_pszSfxDeny : l_eE == toms::eControlsEvent::Closed ? toms::key::g_pszSfxCloseUi : toms::key::g_pszSfxConfirmClick);
    });
}

// The web: IndexedDB's files are here, a moment after the start (main_sdl.cpp jsDownloadsReady). What the player had set
// counts from now on: his language, his graphics, the download he chose (so it is asked once, not at every visit).
void cGame::f_SettingsArrived() {
    if (m_oTitle.f_IsOpen()) m_oUi.f_RefreshSlots();   // the saves come with them
    if (!m_oTitle.f_IsOpen() || !toms::f_VfsExists(toms::f_SettingsPath())) return;   // (a first visit; or he plays already)
    f_ReadSettings();
    m_oWalkView.f_Camera().f_SetLevel((toms::eCameraLevel)m_oSettings.m_iCameraLevel);
    m_oGraphicsLevel.f_RefreshTitle();
}
