// title.cpp -- the title's answers, the run saved and loaded, part of cGameUi (game_ui_system.h).
#include "game_ui_system.h"

#include "battle_signals.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "controls_screen.h"
#include "dialogue_state.h"
#include "dungeon_run.h"
#include "equipment_system.h"
#include "event_bus.h"
#include "fog_seen.h"   // the floors' fog: their seen tiles in the save (docs/gameplay/28)
#include "game_content.h"
#include "game_events.h"
#include "game_settings.h"
#include "graphics_level.h"
#include "hero_progress.h"
#include "localization.h"
#include "menu_state.h"
#include "mission_system.h"
#include "owned_gear.h"
#include "player.h"
#include "player_stats.h"
#include "run_state.h"
#include "stage.h"
#include "save_slots.h"
#include "save_state.h"
#include "save_names.h"
#include "save_system.h"
#include "save_writer.h"
#include "shop_state.h"
#include "sprite_sheet.h"
#include "story_signals.h"
#include "story_system.h"
#include "text_keys.h"   // toms::<GROUP>_TEXT: every line of text by its key
#include "title_screen.h"
#include "title_song.h"
#include "cloud/cloud_save.h"
#include "tower_run.h"
#include "tower_state.h"
#include "travel_state.h"
#include "ui_signals.h"
#include "walk_state.h"
#include "walk_view3d.h"
#include "weapon_levels.h"

#include <json.hpp>

#include <algorithm>
#include <cstdint>
#include <ctime>
#include <map>
#include <string>
#include <utility>
#include <vector>

// =====================================================================================
// Title phase — New Game / Continue / Settings (see src/game/title_screen.h)
// =====================================================================================

std::string toms::cGameUi::f_StageDisplayName(const std::string& l_strId) const {
    // Match either identifier: the game loads stages by FILE STEM ("stage01"), while the id
    // inside the JSON is "stage_01" -- so a pure id comparison silently missed and the Continue
    // list showed the raw stem instead of the stage's real name.
    for (const auto& l_oS : m_oTravel.m_vStageList)
        if (l_oS.m_strId == l_strId || l_oS.m_strFileStem == l_strId) return l_oS.m_strName.empty() ? l_strId : l_oS.m_strName;
    return l_strId;
}

// Snapshots the live game state into the Run-save schema (save_system.h) for writing to a slot.
toms::sRunSaveData toms::cGameUi::f_RunSaveFromState() const {
    toms::sRunSaveData l_oR;
    l_oR.m_strCurrentStageId = m_strCurStage;
    l_oR.m_oPlayer.m_iHp = m_oPl.m_iHp; l_oR.m_oPlayer.m_iMaxhp = m_oPl.m_iMaxhp;
    l_oR.m_oPlayer.m_iAtk = m_oPl.m_iAtk; l_oR.m_oPlayer.m_iDef = m_oPl.m_iDef;
    l_oR.m_oPlayer.m_iGold = m_oPl.m_iGold; l_oR.m_oPlayer.m_iExp = m_oPl.m_iExp; l_oR.m_oPlayer.m_iLv = m_oPl.m_iLv; l_oR.m_oPlayer.m_iMp = m_oPl.m_iMp;
    l_oR.m_oPlayer.m_iKeyYellow = m_oPl.m_iKeyYellow; l_oR.m_oPlayer.m_iKeyBlue = m_oPl.m_iKeyBlue; l_oR.m_oPlayer.m_iKeyRed = m_oPl.m_iKeyRed;
    l_oR.m_oPlayer.m_vInv = m_oPl.m_vInv;
    l_oR.m_oPlayer.m_mapAttrs = m_oPl.m_mapAttrs;
    l_oR.m_oPlayer.m_iAttrPoints = m_oPl.m_iAttrPoints;
    l_oR.m_oPlayer.m_vGear = m_oGear.f_Owned();
    l_oR.m_oPlayer.m_mapWeaponExp = m_oWeaponLevels.f_Exp();
    l_oR.m_oPlayer.m_mapWeaponLevel = m_oWeaponLevels.f_Levels();
    l_oR.m_oPlayer.m_bHasWeaponLevel = true;
    l_oR.m_oPlayer.m_iCrystals = m_oPl.m_iCrystals;
    l_oR.m_oPlayer.m_strWeapon = m_oGear.f_Equipped().m_strWeaponId; l_oR.m_oPlayer.m_strArmor = m_oGear.f_Equipped().m_strArmorId; l_oR.m_oPlayer.m_strTalent = m_oGear.f_Equipped().m_strTalentId;
    l_oR.m_mapEntityStatus = m_mapEntityStatus;
    for (const auto& [l_strId, l_vSeen] : m_mapFogSeen) {   // the floors' fog (docs/gameplay/28)
        const int l_iW = m_oWalkView.f_FogSeenWidth(l_strId);
        if (l_iW > 0) l_oR.m_mapFogSeen[l_strId] = toms::f_FogSeenToText(l_vSeen, l_iW);
    }
    for (const auto& [l_strId, l_vW] : m_mapWalked) {   // the tiles walked (the mini map)
        const auto l_itW = m_mapWalkedWidth.find(l_strId);
        if (l_itW != m_mapWalkedWidth.end() && l_itW->second > 0) l_oR.m_mapWalked[l_strId] = toms::f_FogSeenToText(l_vW, l_itW->second);
    }
    for (const auto& [l_strId, l_oT] : m_mapMissionTrackers) l_oR.m_jMissions[l_strId] = toms::f_ToJson(l_oT);   // the quests (23 §7)
    // S3: the run's story state travels with the run save (schemaVersion 3) -- choices, counters,
    // side-story states, run flags, shards, floor progress and deaths.
    m_oRun.f_WriteInto(l_oR);
    // the dungeon tower: a climb under way there goes on from the save (docs/gameplay/38 §5)
    const bool l_bThere = m_oTower.m_oClimb.m_bOn && !m_oTower.m_oTally.m_bOpen && m_oDungeon.f_Has(m_strCurStage);
    l_oR.m_jDungeon = m_oDungeon.f_Save(l_bThere ? toms::f_ClimbToJson(m_oTower.m_oClimb, (long long)std::time(nullptr)) : nlohmann::json(), m_oPl.m_iX, m_oPl.m_iY);
    return l_oR;
}

void toms::cGameUi::f_SaveCurrentRun() {
    if (m_oSave.m_iActiveSlot <= 0) return;          // no slot chosen yet (title still up at boot)
    if (m_oSave.m_bSlotReadOnly) { m_oSave.m_oClock.f_Clean(); return; }   // a newer game's save: never written over
    if (m_oSt.m_bTest) { m_oSave.m_oClock.f_Clean(); return; }              // on the debug page's maze (docs/gameplay/38): the run stays as it was
    f_EnsureStageListLoaded();
    // each tower's floors and events have their own files (docs/gameplay/55 §2): which tower each is of, as copies for the writer
    const std::vector<toms::sTowerStory>& l_vStories = m_oData.m_oTowerRules.m_vStories;
    std::map<std::string, std::string> l_mapTower, l_mapEvent;
    for (const auto& [l_strId, l_oDef] : m_oData.m_mapEventDefs)
        if (const size_t l_nS = toms::f_StoryOfEventFolder(l_vStories, l_oDef.m_strFolder)) l_mapEvent[l_strId] = l_vStories[l_nS].m_strId;   // (the first story's: none needed)
    toms::sTowerOf l_oTowerOf;
    l_oTowerOf.m_fnEvent = [l_mapEvent](const std::string& l_strEvent) -> std::string {
        const auto l_it = l_mapEvent.find(l_strEvent);
        return l_it != l_mapEvent.end() ? l_it->second : std::string();
    };
    l_oTowerOf.m_fnData = [l_vCopy = l_vStories](const std::string& l_strName) -> std::string {
        return l_vCopy.empty() ? std::string() : l_vCopy[toms::f_StoryOfData(l_vCopy, l_strName)].m_strId;
    };
    for (const toms::sTowerStory& l_oS : l_vStories)
        for (const toms::sTowerChapter& l_oC : l_oS.m_vChapters)
            for (const std::string& l_strF : l_oC.m_vFloors) l_mapTower[l_strF] = l_oS.m_strId;
    l_oTowerOf.m_fnFloor = [l_mapTower](const std::string& l_strFloor) -> std::string {
        if (toms::cDungeonRun::f_FloorOf(l_strFloor) > 0) return toms::tower_id::g_pszDungeon;
        const auto l_it = l_mapTower.find(l_strFloor);
        return l_it != l_mapTower.end() ? l_it->second : std::string();
    };
    toms::sSaveJob l_oJob{toms::f_DefaultSaveDir(), m_oSave.m_iActiveSlot, m_oMeta, f_RunSaveFromState(), m_oSave.m_iPlayTimeSec, toms::f_NowStamp(),
                          m_oSt.m_iDungeon > 0 ? m_oSt.m_strName : f_StageDisplayName(m_strCurStage),
                          std::move(l_oTowerOf)};
    m_upWriter->f_Ask(std::move(l_oJob));
    m_oBus.f_Publish(toms::sSlotSaved{});
    m_oSave.m_oClock.f_Clean();
    if (m_oTitle.f_IsOpen()) f_RefreshSlots();
}

void toms::cGameUi::f_WaitSaved() const { m_upWriter->f_Wait(); }
bool toms::cGameUi::f_SaveFailed() { return m_upWriter->f_TakeFailed(); }

void toms::cGameUi::f_RefreshSlots() {
    f_WaitSaved();
    std::vector<toms::sSlotSummary> l_vV;
    const std::string l_strDir = toms::f_DefaultSaveDir();
    for (int l_iI = 1; l_iI <= m_oTitle.f_SlotCount(); l_iI++) l_vV.push_back(toms::f_SummarizeSlot(l_strDir, l_iI));
    m_oTitle.f_SetSummaries(std::move(l_vV));
    if (m_oTitle.f_IsOpen() && toms::f_HasOldSaves(l_strDir, toms::cTitleScreen::m_iMaxSlots)) m_oTitle.f_TellOldSaves();
}

void toms::cGameUi::f_ApplyLanguage() {
    // The Settings page owns the selection -- mirror it into the persisted preference. Reading
    // it back from title_ (rather than re-applying the old settings_.language) is what makes
    // the choice actually stick: without this the freshly-picked language was overwritten by
    // the stale preference on the very same call, so the UI snapped back.
    const int l_iIdx = m_oTitle.f_LanguageIndex();
    if (l_iIdx >= 0 && l_iIdx < m_oLocale.f_LanguageCount())
        m_oSettings.m_strLanguage = m_oLocale.f_Languages()[l_iIdx].m_strCode;
    m_oLocale.f_SetLanguage(m_oSettings.m_strLanguage);
    m_oSettings.m_strLanguage = m_oLocale.f_LanguageCode();   // normalize (e.g. an unknown code -> default)
    m_oTitle.f_SetLanguageIndex(m_oLocale.f_LanguageIndex());
    toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
    toms::f_SaveGameSettings(toms::f_SettingsPath(), m_oSettings);
}

void toms::cGameUi::f_ApplyLoadedRun(const toms::sMetaSaveData& l_oM, const toms::sRunSaveData& l_oR,
                          int l_iSlot, int l_iPlaySec, bool l_bGoToFloor) {
    m_oSave.m_bTestVisit = false;   // a test maze's run is not put back over this one
    m_oMeta = l_oM;
    m_mapEntityStatus = l_oR.m_mapEntityStatus;
    m_mapFogSeen.clear();
    for (const auto& [l_strId, l_strText] : l_oR.m_mapFogSeen) {
        int l_iW = 0;
        std::vector<uint8_t> l_vSeen = toms::f_FogSeenFromText(l_strText, l_iW);
        if (l_iW > 0) { m_mapFogSeen[l_strId] = std::move(l_vSeen); m_mapFogSeenWidth[l_strId] = l_iW; }
    }
    m_oWalk.m_iFogSeenVersion++;
    m_mapWalked.clear();
    m_mapWalkedWidth.clear();
    for (const auto& [l_strId, l_strText] : l_oR.m_mapWalked) {
        int l_iW = 0;
        std::vector<uint8_t> l_vW = toms::f_FogSeenFromText(l_strText, l_iW);
        if (l_iW > 0) { m_mapWalked[l_strId] = std::move(l_vW); m_mapWalkedWidth[l_strId] = l_iW; }
    }
    m_oRun.f_ReadFrom(l_oR);   // S3: restore the run's story state (defaults for a pre-v3 file)
    m_oStory.f_MarkEndedChapters();
    if (m_oMeta.m_iCycleIndex <= 1) m_oRun.f_SetSuperMax(m_oRun.f_BaseSuperMax());   // first life: battle.json "superPoints"
    // Anything that belongs to the *previous* run must not leak into the loaded one.
    m_mapMissionTrackers.clear();
    if (l_oR.m_jMissions.is_object())   // the run's quests come back (23 §7); an unknown one is kept, as it was saved
        for (auto& [l_strId, l_jT] : l_oR.m_jMissions.items()) {
            toms::sMissionTracker l_oT = toms::f_MissionTrackerFromJson(l_jT);
            if (l_oT.m_strMissionId.empty()) l_oT.m_strMissionId = l_strId;
            m_mapMissionTrackers[l_strId] = l_oT;
        }
    m_vNotifications.clear();
    m_oCs = sCombatState{};
    m_oDlg.m_bInDialogue = false; m_oDlg.m_vDlgChoices.clear(); m_oDlg.m_strDlgNode = "root";
    if (m_oMenuState.m_bInGameMenuOpen) f_ClosePlayerMenu();
    m_oShop.m_bStoreOpen = false; m_oShop.m_bStoreUnlockDlg = false; m_oShop.m_bStoreFromMenu = false;
    m_oTravel.m_bStageSelectOpen = false; m_oTravel.m_bStairsConfirmOpen = false;
    m_oPl.m_iHp = l_oR.m_oPlayer.m_iHp; m_oPl.m_iMaxhp = l_oR.m_oPlayer.m_iMaxhp;
    m_oPl.m_iAtk = l_oR.m_oPlayer.m_iAtk; m_oPl.m_iDef = l_oR.m_oPlayer.m_iDef;
    m_oPl.m_iGold = l_oR.m_oPlayer.m_iGold; m_oPl.m_iExp = l_oR.m_oPlayer.m_iExp; m_oPl.m_iLv = l_oR.m_oPlayer.m_iLv; m_oPl.m_iMp = l_oR.m_oPlayer.m_iMp;
    m_oPl.m_iCrystals = l_oR.m_oPlayer.m_iCrystals;
    m_oPl.m_iKeyYellow = l_oR.m_oPlayer.m_iKeyYellow; m_oPl.m_iKeyBlue = l_oR.m_oPlayer.m_iKeyBlue; m_oPl.m_iKeyRed = l_oR.m_oPlayer.m_iKeyRed;
    m_oPl.m_vInv = l_oR.m_oPlayer.m_vInv;
    m_oStory.f_ResetAttrs();                                  // a save from before the attributes: base + levels
    for (const auto& [l_strK, l_iV] : l_oR.m_oPlayer.m_mapAttrs) m_oPl.m_mapAttrs[l_strK] = l_iV;
    m_oPl.m_iAttrPoints = std::max(0, l_oR.m_oPlayer.m_iAttrPoints);
    m_oStats.f_Draft().clear();   // a draft belongs to the run it was made in
    m_oGear.f_Owned().clear();
    for (const std::string& l_strG : l_oR.m_oPlayer.m_vGear) if (m_oData.m_mapEquipmentDefs.count(l_strG)) m_oGear.f_Owned().push_back(l_strG);
    m_oGear.f_Equipped() = toms::sEquippedSet{};
    m_oWeaponLevels.f_Exp() = l_oR.m_oPlayer.m_mapWeaponExp;
    m_oWeaponLevels.f_Levels() = l_oR.m_oPlayer.m_mapWeaponLevel;
    if (!l_oR.m_oPlayer.m_bHasWeaponLevel)   // a save from before the smith: the levels its EXP had reached stay (docs/gameplay/30)
        for (const auto& [l_strK, l_iExp] : m_oWeaponLevels.f_Exp()) m_oWeaponLevels.f_Levels()[l_strK] = m_oWeaponLevels.f_ExpLevel(l_strK, m_oTuning.m_oWeaponPlay.f_Get(l_strK));
    for (const std::string& l_strG : {l_oR.m_oPlayer.m_strWeapon, l_oR.m_oPlayer.m_strArmor, l_oR.m_oPlayer.m_strTalent})
        if (!l_strG.empty()) m_oProgress.f_OwnGear(l_strG, true);          // worn gear is owned gear, even in a hand-edited save
    m_oMenuState.m_bNewsGear = m_oMenuState.m_bNewsEvents = false;
    m_oMenuState.m_nEventLogSeen = 0;
    m_oSave.m_iActiveSlot = l_iSlot;
    m_oSave.m_iPlayTimeSec = l_iPlaySec;
    m_oSave.m_iPlayTimeMs = 0;
    // the dungeon tower: its climb as it was saved, floor and tile; a floor of it without a climb is gone (docs/gameplay/38 §5)
    m_oDungeon.f_Restore(l_oR.m_jDungeon);
    std::string l_strGo = l_oR.m_strCurrentStageId.empty() ? std::string("stage01") : l_oR.m_strCurrentStageId;
    const bool l_bResume = l_bGoToFloor && m_oDungeon.f_SavedClimb().is_object() && m_oDungeon.f_Has(l_strGo);
    if (!l_bResume && toms::cDungeonRun::f_FloorOf(l_strGo) > 0) l_strGo = m_oRun.f_Floor();
    if (l_bGoToFloor) m_oBus.f_Publish(sFloorAsked{l_strGo});
    if (l_bResume) { m_oPl.m_iX = m_oDungeon.f_SavedX(); m_oPl.m_iY = m_oDungeon.f_SavedY(); }
    m_oTitle.f_Close();
    m_oTitle.f_SetRunInProgress(true);
    m_oTower.m_oClimb = sClimb{}; m_oTower.m_oTally = sTally{}; m_oTower.m_bNoStamina = false;
    if (l_bResume) m_oTower.m_oClimb = toms::f_ClimbFromJson(m_oDungeon.f_SavedClimb(), (long long)std::time(nullptr));
    else if (l_bGoToFloor && m_oData.m_oTowerRules.m_bOn) m_oBus.f_Publish(sMainScreenAsked{true});   // back from the title: the main screen (docs/gameplay/27 §6)
}

bool toms::cGameUi::f_ContinueFromSlot(int l_iSlot) {
    if (l_iSlot <= 0) return false;
    toms::sMetaSaveData l_oM;
    toms::sRunSaveData l_oR;
    int l_iPlaySec = 0;
    toms::sSlotLoadInfo l_oInfo;
    f_WaitSaved();
    if (!toms::f_ReadSlotSave(toms::f_DefaultSaveDir(), l_iSlot, l_oM, l_oR, &l_iPlaySec, nullptr, &l_oInfo)) {
        // Deliberately silent: the Continue row already reads "[空]/[Empty]" and the page shows
        // "no saves yet -- start a new game first", and the toast path draws with ImGui's
        // default font, which has no CJK glyphs (it would render as a "?" box). The title stays
        // open, so there is nothing to resume from.
        f_RefreshSlots();
        return false;
    }
    f_ApplyLoadedRun(l_oM, l_oR, l_iSlot, l_iPlaySec);
    m_oSave.m_bSlotReadOnly = l_oInfo.m_bNewer;
    if (l_oInfo.m_bFromBackup) m_vNotifications.push_back({m_oLocale.f_Tr(toms::SAVE_TEXT::g_pszRestored), 5000});
    if (l_oInfo.m_bNewer) m_vNotifications.push_back({m_oLocale.f_Tr(toms::SAVE_TEXT::g_pszNewer), 6000});
    return true;
}

void toms::cGameUi::f_HandleTitleAction(toms::eTitleAction l_eA) {
    switch (l_eA) {
        case toms::eTitleAction::NewGame:             // then the start story (docs/gameplay/07 phase 3)
            f_NewGame();   // the tower on: the main screen; the start story comes with chapter 1's first climb (game_tower.cpp)
            if (!m_bSkipStartStory && !m_oData.m_oTowerRules.m_bOn) m_oStory.f_StartWeaponTrial();
            break;
        case toms::eTitleAction::StartNewGameInSlot:
            f_NewGame(m_oTitle.f_PendingSlot());
            if (!m_bSkipStartStory && !m_oData.m_oTowerRules.m_bOn) m_oStory.f_StartWeaponTrial();
            break;
        case toms::eTitleAction::LoadSlot:            f_ContinueFromSlot(m_oTitle.f_PendingSlot()); break;
        case toms::eTitleAction::OpenContinue:        f_RefreshSlots(); break;   // always show current files
        case toms::eTitleAction::SetLanguage:         f_ApplyLanguage(); break;
        case toms::eTitleAction::SetQuality:          m_oGraphicsLevel.f_Apply(m_oTitle.f_QualityRow()); break;   // (other files to download: the game relaunches)
        case toms::eTitleAction::SetFirstQuality:     // the first download's question answered: then what the player had asked for
            m_oGraphicsLevel.f_Apply(m_oTitle.f_QualityRow());
            f_HandleTitleAction(m_oTitle.f_AfterQuality());
            break;
        case toms::eTitleAction::CycleGraphics:       m_oWalkView.f_CycleGfx(m_oTitle.f_GraphicsRow()); m_oGraphicsLevel.f_RefreshTitle(); break;   // docs/engine/27
        case toms::eTitleAction::PressSong:           if (m_oSong.f_Press()) m_oTitle.f_AskSong(); break;   // docs/gameplay/52
        case toms::eTitleAction::DownloadSong:        m_oSong.f_Download(); break;
        case toms::eTitleAction::PressCloud:          // docs/gameplay/59
            if (m_oCloud.f_State() == toms::eCloudState::SignedOut) m_oCloud.f_SignIn();
            else if (m_oCloud.f_State() == toms::eCloudState::SigningIn) m_oCloud.f_StopSignIn();
            else m_oTitle.f_AskCloud(false);   // sign out?
            break;
        case toms::eTitleAction::CloudYes:
        case toms::eTitleAction::CloudNo:
            if (m_oCloud.f_Choice()) m_oBus.f_Publish(toms::sCloudChosen{l_eA == toms::eTitleAction::CloudYes});
            else if (l_eA == toms::eTitleAction::CloudYes) m_oCloud.f_SignOut();
            break;
        case toms::eTitleAction::CloudLater:          m_oCloud.f_Later(); break;
        case toms::eTitleAction::OpenControls:        m_oControlsScreen.f_Open(); break;
        case toms::eTitleAction::ClearOldSaves:       // told, OK pressed (docs/gameplay/55 §5)
            toms::f_DeleteOldSaves(toms::f_DefaultSaveDir(), toms::cTitleScreen::m_iMaxSlots);
            f_RefreshSlots();
            break;
        // The confirm dialogs are drawn and answered by the title itself; these are informational.
        case toms::eTitleAction::AskNewGameInSlot:
        case toms::eTitleAction::DismissNewGameConfirm:
        case toms::eTitleAction::AskLanguageChange:
        case toms::eTitleAction::DismissLanguageConfirm:
        case toms::eTitleAction::AskFirstQuality:
        case toms::eTitleAction::DismissFirstQuality:
        case toms::eTitleAction::AskQualityChange:
        case toms::eTitleAction::DismissQualityConfirm:
        case toms::eTitleAction::DismissSong:
        case toms::eTitleAction::OpenSettings:
        case toms::eTitleAction::Back:
        case toms::eTitleAction::None:                break;
    }
}

void toms::cGameUi::f_TitleMove(int l_iDx, int l_iDy) {
    if (!m_oTitle.f_IsOpen()) return;
    toms::eTitleAction l_eA = toms::eTitleAction::None;
    if (l_iDy != 0) l_eA = m_oTitle.f_MoveVertical(l_iDy);
    if (l_iDx != 0) {
        toms::eTitleAction l_eH = m_oTitle.f_MoveHorizontal(l_iDx);   // Settings: left/right switches language
        if (l_eA == toms::eTitleAction::None) l_eA = l_eH;
    }
    f_HandleTitleAction(l_eA);
}

void toms::cGameUi::f_TitleConfirm() {
    if (m_oTitle.f_IsOpen()) f_HandleTitleAction(m_oTitle.f_Activate());
}

void toms::cGameUi::f_TitleCancel() {
    if (m_oTitle.f_IsOpen()) f_HandleTitleAction(m_oTitle.f_Cancel());
}
