// game_parts.cpp -- makes cGame's systems and hands each its data (game_parts.h). The order is the members' order there.
#include "game_parts.h"

#include "actor_cast.h"
#include "battle_system.h"
#include "cinema_system.h"
#include "file_gate.h"
#include "floor_rules.h"
#include "game_art.h"
#include "game_ui_system.h"
#include "graphics_level.h"
#include "hero_progress.h"
#include "overlays.h"
#include "quick_kill.h"
#include "previews.h"
#include "story_system.h"
#include "town_view.h"
#include "title_song.h"
#include "cloud/cloud_save.h"
#include "town_work.h"
#include "job_view.h"
#include "walk_view3d.h"

sGameParts::sGameParts() = default;
sGameParts::~sGameParts() = default;

std::unique_ptr<toms::cActorCast> sGameParts::f_MakeCast() { return std::make_unique<toms::cActorCast>(); }

std::unique_ptr<toms::cGameArt> sGameParts::f_MakeArt() {
    return std::make_unique<toms::cGameArt>(toms::cGameArt::sData{m_oSprites, m_upRes, m_oS3, m_oData, m_oItems, m_oSettings});
}

std::unique_ptr<toms::cHeroProgress> sGameParts::f_MakeProgress() {
    return std::make_unique<toms::cHeroProgress>(toms::cHeroProgress::sData{m_oStats, m_oPl, m_oBus, m_oLocale, m_oGear, m_oData, m_oTuning, m_oWeaponLevels, m_oCs, m_oMenuState, m_oMeta, m_oRun});
}

std::unique_ptr<toms::cOverlays> sGameParts::f_MakeOverlays() {
    return std::make_unique<toms::cOverlays>(toms::cOverlays::sData{m_oCs, m_oMiniGame, m_oDlg, m_oShop, m_oTravel, m_oTitle, m_oMenuState, m_strActiveEndingId, m_oMain, m_oTower, m_oCinemaState, m_oWorkState});
}

std::unique_ptr<toms::cQuickKill> sGameParts::f_MakeQuickKill() { return std::make_unique<toms::cQuickKill>(); }

std::unique_ptr<toms::cFloorRules> sGameParts::f_MakeFloorRules() {
    return std::make_unique<toms::cFloorRules>(toms::cFloorRules::sData{m_oSt, m_oData, m_oArt, m_vRunAways, m_oOverlays, m_oPl, m_pRen, m_oTuning, m_mapEntityStatus, m_oAudio, m_oFloor, m_oMeta, m_mapMissionTrackers, m_oRun, m_oGear, m_oLocale, m_vNotifications, m_oTravel, m_oFloors, m_oBus, m_oItems, m_vRoamers, m_oPendingEncounterEnemy, m_bHasPendingEncounter, m_oDlg, m_oTower});
}

std::unique_ptr<toms::cBattleSystem> sGameParts::f_MakeBattleSys() {
    return std::make_unique<toms::cBattleSystem>(toms::cBattleSystem::sData{m_oCs, m_oTuning, m_oCellRules, m_oBView, m_oAttackMoment, m_oMoveRng, m_oPlayRng, m_oScenario, m_oPl, m_oData, m_oBattleTimers, m_oLocale, m_oSettings, m_oArena, m_oProgress, m_oGear, m_setTutorialSeen, m_bBattleLogToStderr, m_oAudio, m_oCombat, m_oMenuState, m_oMeta, m_oSt, m_oFloorRules, m_vNotifications, m_mapEntityStatus, m_oWeaponLevels, m_oTower, m_oItems, m_strCurStage, m_oGauntlet, m_oBus, m_oRun, m_mapMissionTrackers, m_oTravel, m_oGate, m_pRen, m_spBattleFxFile, m_oSpecialMoves, m_upRes, m_oBattle, m_oTimers, m_oShakeRng, m_oArt, m_oCast, m_oTitle, m_oSprites, m_oTouchSettings, m_vDebugSymbolPoints, m_vDebugSymbolTimesMs, m_iFxGpuThresholdOverride});
}

std::unique_ptr<toms::cWalkView3D> sGameParts::f_MakeWalkView() {
    return std::make_unique<toms::cWalkView3D>(toms::cWalkView3D::sData{m_oSt, m_oArt, m_pRen, m_oMover, m_oFloorRules, m_oS3, m_oWalk, m_oData, m_oMiniMap, m_oGameplayDebug, m_oAudio, m_oFpPad, m_oOverlays, m_oGate, m_oSettings, m_oLocale, m_bPhone, m_iScreenShort, m_oTitle, m_iHideMask, m_oCs, m_oDlg, m_oPl, m_fWalk3DTile, m_oFloor, m_oGear, m_oBView, m_mapFogSeen, m_mapFogSeenWidth, m_mapWalked, m_mapWalkedWidth, m_oSave, m_bPerfShown, m_oScenario, m_oCast});
}

std::unique_ptr<toms::cTownView> sGameParts::f_MakeTown() {
    return std::make_unique<toms::cTownView>(toms::cTownView::sData{m_pRen, m_oCast, m_oGear, m_oLocale, m_oAudio, m_oArt, m_bPhone, m_oSettings});
}

std::unique_ptr<toms::cCinemaSystem> sGameParts::f_MakeCinema() {
    return std::make_unique<toms::cCinemaSystem>(toms::cCinemaSystem::sData{m_pRen, m_oCast, m_oGear, m_oLocale, m_oAudio, m_oSettings, m_spBattleFxFile, m_oPl, m_oCinemaState, m_oBView});
}

std::unique_ptr<toms::cTownWork> sGameParts::f_MakeWork() { return std::make_unique<toms::cTownWork>(toms::cTownWork::sData{m_oPl, m_oItems, m_oRun, m_oLocale, m_oAudio, m_oBus, m_oWorkState}); }

std::unique_ptr<toms::cJobView> sGameParts::f_MakeJobView() { return std::make_unique<toms::cJobView>(toms::cJobView::sData{m_pRen, m_upRes, m_oSettings}); }

std::unique_ptr<toms::cStorySystem> sGameParts::f_MakeStory() {
    return std::make_unique<toms::cStorySystem>(toms::cStorySystem::sData{m_oStats, m_oPl, m_oProgress, m_oItems, m_oArt, m_oAudio, m_oBus, m_oLocale, m_oDlg, m_oMeta, m_mapMissionTrackers, m_oRun, m_oGear, m_strCurStage, m_oTuning, m_oData, m_oOverlays, m_oFloorRules, m_vNotifications, m_oMiniGames, m_oMiniGame, m_setTutorialSeen, m_oArena, m_oBattleSys, m_oCs, m_oMenuState, m_oMain, m_bHasPendingEncounter, m_oPendingEncounterEnemy, m_oSt, m_oWalk, m_mapEntityStatus, m_strActiveEndingId, m_oWeaponLevels, m_mapFogSeen, m_mapWalked, m_mapWalkedWidth, m_mapFogSeenWidth, m_oTower, m_bSkipStartStory, m_oSave, m_oDungeon});
}

std::unique_ptr<toms::cFileGate> sGameParts::f_MakeFileGate() {
    return std::make_unique<toms::cFileGate>(toms::cFileGate::sData{m_oData, m_oTitle, m_pDownloads, m_oSettings, m_pRen, m_bPhone, m_oMenuState, m_oGate, m_oOverlays, m_oArt, m_oGear, m_oSt, m_upRes, m_oBattle, m_oCast, m_oBView, m_oTravel, m_oLocale, m_oAudio, m_oBus});
}

std::unique_ptr<toms::cGraphicsLevel> sGameParts::f_MakeGraphicsLevel() {
    return std::make_unique<toms::cGraphicsLevel>(toms::cGraphicsLevel::sData{m_oSettings, m_oTitle, m_oFileGate, m_oLocale, m_bPhone});
}

std::unique_ptr<toms::cTitleSong> sGameParts::f_MakeSong() { return std::make_unique<toms::cTitleSong>(); }
std::unique_ptr<toms::cCloudSave> sGameParts::f_MakeCloud() { return std::make_unique<toms::cCloudSave>(); }

std::unique_ptr<toms::cGameUi> sGameParts::f_MakeUi() {
    return std::make_unique<toms::cGameUi>(toms::cGameUi::sData{m_oShop, m_oItems, m_oPl, m_oStory, m_oGear, m_oWeaponLevels, m_oProgress, m_oMenuState, m_mapEntityStatus, m_mapFogSeen, m_mapWalked, m_mapWalkedWidth, m_mapFogSeenWidth, m_oWalk, m_oRun, m_mapMissionTrackers, m_oMeta, m_vNotifications, m_oCs, m_oDlg, m_oTravel, m_oSave, m_oTitle, m_oFloors, m_oTower, m_oData, m_oAudio, m_oStats, m_oOverlays, m_oMover, m_oFileGate, m_oGraphicsLevel, m_strCurStage, m_oBus, m_oLocale, m_oSt, m_oFloorRules, m_oArt, m_oBattleSys, m_oTuning, m_iTotalStages, m_oGameplayDebug, m_oSettings, m_oWalkView, m_oSprites, m_bSkipStartStory, m_oMain, m_bShowVersion, m_strVersionLabel, m_strActiveEndingId, m_iHideMask, m_pRen, m_oBView, m_oCellRules, m_oArena, m_oMiniGame, m_oMiniGames, m_fUiScale, m_oDungeon, m_oTown, m_oControlsScreen, m_oWork, m_oSong, m_oCloud});
}

std::unique_ptr<toms::cPreviews> sGameParts::f_MakePreviewSys() {
    return std::make_unique<toms::cPreviews>(toms::cPreviews::sData{m_upRes, m_oPreviews, m_oArt, m_pRen, m_oBattleSys, m_oSprites, m_bStylingSpikeVisible});
}
