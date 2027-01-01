// scenario_check.cpp -- after a test scenario's run: is its scene showing, and do its "expect" values hold?
#include "battle_party.h"
#include "battle_rules.h"
#include "battle_state.h"
#include "encounter.h"
#include "entity_status.h"
#include "equipment_system.h"
#include "download_names.h"
#include "tower_names.h"
#include "climb_names.h"
#include "field_keys.h"
#include "game.h"
#include "file_gate.h"
#include "floor_rules.h"
#include "game_ui_system.h"
#include "hero_progress.h"
#include "map_objects.h"
#include "overlays.h"
#include "story_system.h"
#include "town_view.h"
#include "town_work.h"
#include "mini_map.h"
#include "walk_camera.h"
#include "walk_view3d.h"
#include "battle_system.h"
#include "game_internal.h"
#include "game_names.h"
#include "work_names.h"
#include "game_settings.h"
#include "game_state.h"
#include "mission_system.h"
#include "run_away.h"
#include "save_slots.h"
#include "scenario_parts.h"
#include "cinema_names.h"
#include "cinema_system.h"
#include "stair_links.h"
#include "title_screen.h"
#include "title_song.h"
#include "song_names.h"
#include "ui_state.h"
#include "downloads.h"

#include <json.hpp>
#include <glm/glm.hpp>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace toms::game_detail;
using namespace toms::scenario;

bool cGame::f_ScenarioCheck(std::string& l_strReport) const {
    toms::sScenarioReport l_oRep;
    const std::string l_strScene = m_oScenario.m_jScenarioExpect.value(toms::field::g_pszScene, m_oScenario.m_strScenarioScene);
    f_CheckScene(l_oRep, l_strScene);
    f_CheckProgress(l_oRep);
    f_CheckView(l_oRep);
    f_CheckBattle(l_oRep);
    l_strReport = "[scenario] " + m_oScenario.m_strScenarioName + ": " + (l_oRep.m_bOk ? "ok (" + l_strScene + ")" : "FAILED" + l_oRep.m_strOut);
    return l_oRep.m_bOk;
}

// The scene asked for is the one on the screen, and the menu on its tab.
void cGame::f_CheckScene(toms::sScenarioReport& l_oRep, const std::string& l_strScene) const {
    bool l_bShowing = false;
    if (l_strScene == toms::scene::g_pszTitle) l_bShowing = m_oTitle.f_IsOpen();
    else if (l_strScene == toms::scene::g_pszStage) l_bShowing = !m_oTitle.f_IsOpen() && !m_oOverlays.f_ModalActive();
    else if (l_strScene == toms::scene::g_pszBattle) l_bShowing = m_oCs.m_bActive;
    else if (l_strScene == toms::scene::g_pszBattleWon) l_bShowing = m_oCs.m_bWon;
    else if (l_strScene == "arena") l_bShowing = m_oArena.m_bOn && (m_oCs.m_bActive || m_oCs.m_bWon || m_oCs.m_iResultPauseMs > 0);
    else if (l_strScene == "dialogue" || l_strScene == toms::scene::g_pszTalk || l_strScene == "weaponTrial") l_bShowing = m_oOverlays.f_TalkShown();
    else if (l_strScene == toms::scene::g_pszCinematic) l_bShowing = m_oCinemaState.f_Shows();
    else if (l_strScene == "miniGame") l_bShowing = m_oMiniGame.m_bOpen;
    else if (l_strScene == "store") l_bShowing = m_oShop.m_bStoreOpen;   // name-ok
    else if (l_strScene == "menu") l_bShowing = m_oMenuState.m_bInGameMenuOpen;
    else if (l_strScene == "saveLoad") l_bShowing = m_oMenuState.m_bSaveLoadOpen;
    else if (l_strScene == "stageSelect") l_bShowing = m_oTravel.m_bStageSelectOpen;
    else if (l_strScene == "stairsConfirm") l_bShowing = m_oTravel.m_bStairsConfirmOpen;
    else if (l_strScene == "notice") l_bShowing = !m_oTravel.m_vNotices.empty();
    else if (l_strScene == "ending") l_bShowing = m_oOverlays.f_EndingActive();
    else if (l_strScene == "hub") l_bShowing = m_oDlg.m_bInDialogue;
    else if (l_strScene == toms::field::g_pszMain) l_bShowing = m_oOverlays.f_MainOpen();
    else if (l_strScene == toms::field::g_pszClimb) l_bShowing = m_oTower.m_oClimb.m_bOn || m_oTower.m_oTally.m_bOpen;
    if (!l_bShowing) l_oRep.f_Fail("the scene \"" + l_strScene + "\" is not showing");
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszCinematic)) {   // the step it is at ("": none plays)
        const toms::sSceneStep* l_pS = m_oCinemaState.m_bOn ? m_oCinema.f_Player().f_Step() : nullptr;
        const std::string l_strHave = l_pS ? l_pS->m_strId : std::string(), l_strWant = m_oScenario.m_jScenarioExpect[toms::field::g_pszCinematic].get<std::string>();
        if (l_strHave != l_strWant) l_oRep.f_Fail("the cinematic is at step \"" + l_strHave + "\", expected \"" + l_strWant + "\"");
    }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszWeaponInfo)) {   // a weapon's details over the menu (docs/gameplay/30 §1c)
        toms::sUiState l_oUi;
        m_oUi.f_BuildUiState(l_oUi);
        const toms::sUiWeaponInfo& l_oInfo = l_oUi.m_oPlayer.m_oInfo;
        const bool l_bShown = l_oInfo.m_bVisible && !l_oInfo.m_vStats.empty() && !l_oInfo.m_strNextTitle.empty() && !l_oInfo.m_vSkills.empty() && !l_oInfo.m_vMagic.empty();
        if (l_bShown != m_oScenario.m_jScenarioExpect[toms::field::g_pszWeaponInfo].get<bool>()) l_oRep.f_Fail(l_bShown ? "a weapon's details are open" : "no weapon's details are open, or a part of them is empty");
    }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszMenuTab)) {
        const int l_iWant = f_MenuTabIndex(m_oScenario.m_jScenarioExpect[toms::field::g_pszMenuTab].get<std::string>());
        if ((int)m_oMenuState.m_eMenuTab != l_iWant) l_oRep.f_Fail("the menu is not on tab " + m_oScenario.m_jScenarioExpect[toms::field::g_pszMenuTab].get<std::string>());
    }
}

// The run: the hero's numbers, the floor, the story, the gear, the saves and the settings.
void cGame::f_CheckProgress(toms::sScenarioReport& l_oRep) const {
    auto l_fnNum = [&](const char* l_pszKey, int l_iHave) {
        if (m_oScenario.m_jScenarioExpect.contains(l_pszKey) && m_oScenario.m_jScenarioExpect[l_pszKey].get<int>() != l_iHave)
            l_oRep.f_Fail(std::string(l_pszKey) + " is " + std::to_string(l_iHave) + ", expected " + std::to_string(m_oScenario.m_jScenarioExpect[l_pszKey].get<int>()));
    };
    l_fnNum("gold", m_oPl.m_iGold); l_fnNum("hp", m_oPl.m_iHp); l_fnNum("lv", m_oPl.m_iLv); l_fnNum("crystals", m_oPl.m_iCrystals); l_fnNum(toms::field::g_pszMp, m_oProgress.f_Mp());   // the MP left (docs/gameplay/33)
    l_fnNum(toms::field::g_pszFoeHp, m_oCs.m_vFoes.empty() ? 0 : m_oCs.m_vFoes[0].m_oEnemy.m_iHp);
    l_fnNum("arenaFights", m_oArena.m_iFights); l_fnNum("arenaWins", m_oArena.m_iWins);
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszDownloadWaiting) &&
        m_oScenario.m_jScenarioExpect[toms::field::g_pszDownloadWaiting].get<bool>() != m_oFileGate.f_GateShown())
        l_oRep.f_Fail(m_oFileGate.f_GateShown() ? "the game still waits for files" : "the game waits for no files");
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszDownloadRows) &&   // how many Download quality rows Settings shows
        m_oScenario.m_jScenarioExpect[toms::field::g_pszDownloadRows].get<int>() != m_oFileGate.f_SettingsDownloadRowCount())
        l_oRep.f_Fail("Settings shows " + std::to_string(m_oFileGate.f_SettingsDownloadRowCount()) + " download quality rows, expected " +
                 std::to_string(m_oScenario.m_jScenarioExpect[toms::field::g_pszDownloadRows].get<int>()));
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszControls))   // an action's keyboard keys now, saved too (docs/gameplay/46)
        for (const auto& [l_strAction, l_jKeys] : m_oScenario.m_jScenarioExpect[toms::field::g_pszControls].items()) {
            const nlohmann::json l_jHave = m_oControls.f_KeysOf(m_oControls.f_Index(l_strAction), false);
            if (l_jHave != l_jKeys) l_oRep.f_Fail("the keys of \"" + l_strAction + "\" are " + l_jHave.dump() + ", expected " + l_jKeys.dump());
            if (toms::f_LoadGameSettings(toms::f_SettingsPath()).m_jControls != m_oControls.f_PlayerJson()) l_oRep.f_Fail("the changed keys are not saved");
        }
    if (m_pDownloads) l_fnNum(toms::field::g_pszDownloadOther, m_pDownloads->f_OtherQualityFiles());   // files of a quality not chosen
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszTitleSong) && m_oScenario.m_jScenarioExpect[toms::field::g_pszTitleSong].get<std::string>() != m_oSong.f_StateName())   // docs/gameplay/52
        l_oRep.f_Fail(std::string("the title's song: ") + m_oSong.f_StateName());
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszDownloadQuality)) {   // the saved Settings > Download quality
        const toms::sGameSettings l_oSaved = toms::f_LoadGameSettings(toms::f_SettingsPath());
        const std::string l_strWant = m_oScenario.m_jScenarioExpect[toms::field::g_pszDownloadQuality].get<std::string>();
        if (l_oSaved.m_strDownloadQuality != l_strWant) l_oRep.f_Fail("the saved download quality is " + l_oSaved.m_strDownloadQuality + ", expected " + l_strWant);
    }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszSlots) && m_oScenario.m_jScenarioExpect[toms::field::g_pszSlots].is_object())   // slot -> has a save
        for (const auto& [l_strSlot, l_jHas] : m_oScenario.m_jScenarioExpect[toms::field::g_pszSlots].items()) {
            m_oUi.f_WaitSaved();
            const bool l_bHas = toms::f_SlotExists(toms::f_DefaultSaveDir(), std::atoi(l_strSlot.c_str()));
            if (l_jHas.is_boolean() && l_bHas != l_jHas.get<bool>())
                l_oRep.f_Fail("slot " + l_strSlot + (l_bHas ? " has a save" : " has no save") + ", expected the other");
        }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszStage) && m_strCurStage != m_oScenario.m_jScenarioExpect[toms::field::g_pszStage].get<std::string>())
        l_oRep.f_Fail("the floor is " + m_strCurStage + ", expected " + m_oScenario.m_jScenarioExpect[toms::field::g_pszStage].get<std::string>());
    for (const std::string& l_strId : f_Strings(m_oScenario.m_jScenarioExpect, "inventoryHas"))
        if (std::find(m_oPl.m_vInv.begin(), m_oPl.m_vInv.end(), l_strId) == m_oPl.m_vInv.end()) l_oRep.f_Fail("the inventory has no " + l_strId);
    for (const std::string& l_strId : f_Strings(m_oScenario.m_jScenarioExpect, "inventoryLacks"))   // used up (a weapon built from items: Q221)
        if (std::find(m_oPl.m_vInv.begin(), m_oPl.m_vInv.end(), l_strId) != m_oPl.m_vInv.end()) l_oRep.f_Fail("the inventory still has " + l_strId);
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszMissions) && m_oScenario.m_jScenarioExpect[toms::field::g_pszMissions].is_object())   // quest id -> its state (docs/gameplay/23 §7)
        for (auto l_oIt = m_oScenario.m_jScenarioExpect[toms::field::g_pszMissions].begin(); l_oIt != m_oScenario.m_jScenarioExpect[toms::field::g_pszMissions].end(); ++l_oIt) {
            auto l_itT = m_mapMissionTrackers.find(l_oIt.key());
            const std::string l_strHave = l_itT == m_mapMissionTrackers.end() ? std::string("none") : std::string(toms::f_ToString(l_itT->second.m_eState));
            if (l_oIt.value().is_string() && l_strHave != l_oIt.value().get<std::string>())
                l_oRep.f_Fail("the quest " + l_oIt.key() + " is " + l_strHave + ", expected " + l_oIt.value().get<std::string>());
        }
    for (const std::string& l_strF : f_Strings(m_oScenario.m_jScenarioExpect, "flags"))
        if (!m_oRun.f_Flag(l_strF)) l_oRep.f_Fail("the flag " + l_strF + " is not set");
    for (const std::string& l_strE : f_Strings(m_oScenario.m_jScenarioExpect, toms::field::g_pszEventsFinished))
        if (!m_oRun.f_EventFinished(l_strE)) l_oRep.f_Fail("the event " + l_strE + " is not finished");
    for (const std::string& l_strF : f_Strings(m_oScenario.m_jScenarioExpect, "notFlags"))   // a flag that must stay unset (a locked story step)
        if (m_oRun.f_Flag(l_strF)) l_oRep.f_Fail("the flag " + l_strF + " is set");
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszCards) && m_oScenario.m_jScenarioExpect[toms::field::g_pszCards].is_object())   // monster id -> copies held
        for (auto l_oIt = m_oScenario.m_jScenarioExpect[toms::field::g_pszCards].begin(); l_oIt != m_oScenario.m_jScenarioExpect[toms::field::g_pszCards].end(); ++l_oIt) {
            auto l_itR = m_oMeta.m_mapCards.find(l_oIt.key());
            const int l_iHave = l_itR == m_oMeta.m_mapCards.end() ? 0 : l_itR->second.m_iCopies;
            if (l_iHave != l_oIt.value().get<int>())
                l_oRep.f_Fail("cards of " + l_oIt.key() + ": " + std::to_string(l_iHave) + ", expected " + std::to_string(l_oIt.value().get<int>()));
        }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszStairUpLocked)) {   // the current floor's first stair up (W38 tests)
        const toms::sStairLink* l_pUp = nullptr;
        for (const toms::sStairLink& l_oL : m_oSt.m_vStairs) if (l_oL.m_bUp) { l_pUp = &l_oL; break; }
        const bool l_bWant = m_oScenario.m_jScenarioExpect[toms::field::g_pszStairUpLocked].get<bool>();
        if (!l_pUp) l_oRep.f_Fail("the floor has no stair up");
        else if (m_oFloorRules.f_StairLocked(*l_pUp) != l_bWant) l_oRep.f_Fail(std::string("the stair up is ") + (l_bWant ? "open, expected locked" : "locked, expected open"));
        if (l_pUp && m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszStairUpMarked) &&
            m_oFloorRules.f_StairJustOpened(m_oSt.m_strId, *l_pUp) != m_oScenario.m_jScenarioExpect[toms::field::g_pszStairUpMarked].get<bool>())
            l_oRep.f_Fail(std::string("the stair up is ") + (m_oScenario.m_jScenarioExpect[toms::field::g_pszStairUpMarked].get<bool>() ? "not marked" : "marked") + " with the arrow");
    }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszEquipped) && m_oGear.f_Equipped().m_strWeaponId != m_oScenario.m_jScenarioExpect[toms::field::g_pszEquipped].get<std::string>())
        l_oRep.f_Fail("the worn weapon is \"" + m_oGear.f_Equipped().m_strWeaponId + "\", expected \"" + m_oScenario.m_jScenarioExpect[toms::field::g_pszEquipped].get<std::string>() + "\"");
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszGearOwned)) {   // exactly these, in any order
        std::vector<std::string> l_vWant = m_oScenario.m_jScenarioExpect[toms::field::g_pszGearOwned].get<std::vector<std::string>>(), l_vHave = m_oGear.f_Owned();
        std::sort(l_vWant.begin(), l_vWant.end());
        std::sort(l_vHave.begin(), l_vHave.end());
        if (l_vWant != l_vHave) l_oRep.f_Fail("the owned gear is not what was expected");
    }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszMusic)) {   // the key of the music playing; "": none
        const std::string l_strWant = m_oScenario.m_jScenarioExpect[toms::field::g_pszMusic].get<std::string>();
        if (m_oAudio.f_MusicKey() != l_strWant) l_oRep.f_Fail("the music is \"" + m_oAudio.f_MusicKey() + "\", expected \"" + l_strWant + "\"");
        else if (!l_strWant.empty() && m_oAudio.f_Available() && !m_oAudio.f_MusicPlaying()) l_oRep.f_Fail("the music \"" + l_strWant + "\" is not really playing");
    }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszCellGrid) && (m_oCs.m_iCellCols != m_oScenario.m_jScenarioExpect[toms::field::g_pszCellGrid][0].get<int>() || m_oCs.m_iCellRows != m_oScenario.m_jScenarioExpect[toms::field::g_pszCellGrid][1].get<int>()))
        l_oRep.f_Fail("the grid is " + std::to_string(m_oCs.m_iCellCols) + "x" + std::to_string(m_oCs.m_iCellRows));
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszHeroCell) && m_oCs.m_iHeroCell != m_oScenario.m_jScenarioExpect[toms::field::g_pszHeroCell].get<int>())
        l_oRep.f_Fail("the hero is on cell " + std::to_string(m_oCs.m_iHeroCell) + ", expected " + std::to_string(m_oScenario.m_jScenarioExpect[toms::field::g_pszHeroCell].get<int>()));
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszTutorialStep) && m_oArena.m_iTutorialStep != m_oScenario.m_jScenarioExpect[toms::field::g_pszTutorialStep].get<int>())
        l_oRep.f_Fail("the tutorial is at step " + std::to_string(m_oArena.m_iTutorialStep) + ", expected " + std::to_string(m_oScenario.m_jScenarioExpect[toms::field::g_pszTutorialStep].get<int>()));
    if (m_oScenario.m_jScenarioExpect.value(toms::field::g_pszTutorialHowTo, false)) {   // the tutorial box teaches the weapon (weapon_trial.json howTo)
        const toms::sTutorialStep* l_pStep = m_oBattleSys.f_TutorialStepNow();
        const std::string l_strHow = m_oStory.f_TrialHowTo(m_oGear.f_WeaponKey());
        if (l_strHow.empty() || !l_pStep || m_oUi.f_TutorialText(*l_pStep).find(l_strHow) == std::string::npos)
            l_oRep.f_Fail("the tutorial does not teach \"" + m_oGear.f_WeaponKey() + "\" (data/weapon_trial.json howTo)");
    }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszTutorialTextHas)) {   // the tutorial box's words hold this (a text key: its words now)
        const toms::sTutorialStep* l_pStep = m_oBattleSys.f_TutorialStepNow();
        const std::string l_strGiven = m_oScenario.m_jScenarioExpect[toms::field::g_pszTutorialTextHas].get<std::string>();
        const std::string l_strWant = m_oLocale.f_Has(l_strGiven) ? m_oLocale.f_Tr(l_strGiven) : l_strGiven;
        const std::string l_strText = l_pStep ? m_oUi.f_TutorialText(*l_pStep) : std::string();
        if (l_strText.find(l_strWant) == std::string::npos) l_oRep.f_Fail("the tutorial says \"" + l_strText + "\", not \"" + l_strWant + "\"");
    }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszEnding) && m_strActiveEndingId != m_oScenario.m_jScenarioExpect[toms::field::g_pszEnding].get<std::string>())   // the ending shown (23 §6)
        l_oRep.f_Fail("the ending shown is \"" + m_strActiveEndingId + "\", expected " + m_oScenario.m_jScenarioExpect[toms::field::g_pszEnding].get<std::string>());
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszDialogueNode) && (!m_oDlg.m_bInDialogue || m_oDlg.m_strDlgNode != m_oScenario.m_jScenarioExpect[toms::field::g_pszDialogueNode].get<std::string>()))
        l_oRep.f_Fail("the dialogue is not at node \"" + m_oScenario.m_jScenarioExpect[toms::field::g_pszDialogueNode].get<std::string>() + "\"");
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszWeaponLevel) && m_oScenario.m_jScenarioExpect[toms::field::g_pszWeaponLevel].is_object())   // weapon id -> its level
        for (auto l_oIt = m_oScenario.m_jScenarioExpect[toms::field::g_pszWeaponLevel].begin(); l_oIt != m_oScenario.m_jScenarioExpect[toms::field::g_pszWeaponLevel].end(); ++l_oIt)
            if (m_oWeaponLevels.f_Level(l_oIt.key()) != l_oIt.value().get<int>())
                l_oRep.f_Fail("the weapon \"" + l_oIt.key() + "\" is Lv " + std::to_string(m_oWeaponLevels.f_Level(l_oIt.key())) + ", expected " +
                     std::to_string(l_oIt.value().get<int>()));
    // the smith (docs/gameplay/30): weapons ready for their next level, each weapon's EXP, the gold
    for (const std::string& l_strW : f_Strings(m_oScenario.m_jScenarioExpect, toms::field::g_pszWeaponReady))
        if (!m_oWeaponLevels.f_Ready(l_strW, m_oTuning.m_oWeaponPlay.f_Get(l_strW))) l_oRep.f_Fail("the weapon \"" + l_strW + "\" is not ready for its next level");
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszWeaponExp) && m_oScenario.m_jScenarioExpect[toms::field::g_pszWeaponExp].is_object())
        for (auto l_oIt = m_oScenario.m_jScenarioExpect[toms::field::g_pszWeaponExp].begin(); l_oIt != m_oScenario.m_jScenarioExpect[toms::field::g_pszWeaponExp].end(); ++l_oIt) {
            const auto l_itE = m_oWeaponLevels.f_Exp().find(l_oIt.key());
            const int l_iHave = l_itE == m_oWeaponLevels.f_Exp().end() ? 0 : l_itE->second;
            if (l_iHave != l_oIt.value().get<int>())
                l_oRep.f_Fail("the weapon \"" + l_oIt.key() + "\" has " + std::to_string(l_iHave) + " EXP, expected " + std::to_string(l_oIt.value().get<int>()));
        }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszWalked)) {   // the tiles walked on this floor (the mini map's green)
        const auto l_itW = m_mapWalked.find(m_oSt.m_strId);
        const int l_iN = l_itW == m_mapWalked.end() ? 0 : (int)std::count(l_itW->second.begin(), l_itW->second.end(), (uint8_t)255);
        if (l_iN != m_oScenario.m_jScenarioExpect[toms::field::g_pszWalked].get<int>())
            l_oRep.f_Fail(std::to_string(l_iN) + " tiles walked, expected " + std::to_string(m_oScenario.m_jScenarioExpect[toms::field::g_pszWalked].get<int>()));
    }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszMonstersLeft)) {   // the floor's monsters not beaten
        const int l_iLeft = (int)std::count_if(m_oSt.m_vEntities.begin(), m_oSt.m_vEntities.end(), [](const sEntity& l_oE) { return !l_oE.m_bConsumed && l_oE.m_strKind.rfind(toms::key_prefix::g_pszMonster, 0) == 0; });
        if (l_iLeft != m_oScenario.m_jScenarioExpect[toms::field::g_pszMonstersLeft].get<int>())
            l_oRep.f_Fail(std::to_string(l_iLeft) + " monsters left on the floor, expected " + std::to_string(m_oScenario.m_jScenarioExpect[toms::field::g_pszMonstersLeft].get<int>()));
    }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszGold) && m_oPl.m_iGold != m_oScenario.m_jScenarioExpect[toms::field::g_pszGold].get<int>())
        l_oRep.f_Fail("the gold is " + std::to_string(m_oPl.m_iGold) + ", expected " + std::to_string(m_oScenario.m_jScenarioExpect[toms::field::g_pszGold].get<int>()));
}

// What is drawn: the 3D stage and floor, the cameras, the mini map, the fog.
void cGame::f_CheckView(toms::sScenarioReport& l_oRep) const {
    if (m_oScenario.m_jScenarioExpect.value(toms::field::g_pszStage3d, false)) {   // the 3D stage is drawn and the fighters stand on it (docs/gameplay/21 §4.3)
        const glm::vec4 l_v4H = m_oBattleSys.f_FighterBox(-1), l_v4M = m_oBattleSys.f_FighterBox(0);
        if (!m_oBView.m_bBattle3DOn) l_oRep.f_Fail("no 3D stage (battle.json stages3d for this floor, mesh shaders, the files)");
        else if (!(l_v4H.w > l_v4M.w && l_v4H.y + l_v4H.w > l_v4M.y + l_v4M.w))
            l_oRep.f_Fail("the hero should stand nearer than the monster: hero box " + std::to_string((int)l_v4H.w) + " px tall, feet at " +
                     std::to_string((int)(l_v4H.y + l_v4H.w)) + "; monster " + std::to_string((int)l_v4M.w) + " px, feet at " +
                     std::to_string((int)(l_v4M.y + l_v4M.w)));
    }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszShot)) {   // the camera behind the hero while he shoots (docs/gameplay/41 §5)
        const bool l_bWant = m_oScenario.m_jScenarioExpect[toms::field::g_pszShot].get<bool>();
        if (l_bWant ? !m_oBattleSys.f_ShotShown() : !m_oBattleSys.f_ShotOver()) l_oRep.f_Fail(l_bWant ? "the camera is not behind the hero with his targets in the middle" : "the camera is not back at the stage's own view");
    }
    if (const std::string l_strAt = m_oScenario.m_jScenarioExpect.value(toms::field::g_pszHeroAt, std::string()); !l_strAt.empty())   // a close weapon's jump (41 §4)
        if (l_strAt == toms::approach::g_pszAtMonster ? !m_oBattleSys.f_HeroAtFoe() : !m_oBattleSys.f_HeroAtHome()) l_oRep.f_Fail("the hero is not at \"" + l_strAt + "\"");
    if (m_oScenario.m_jScenarioExpect.value(toms::field::g_pszActors3d, false) && !m_oBattleSys.f_FightersIn3D())
        l_oRep.f_Fail("the hero and the monster are not 3D figures facing each other (data/actors3d.json, its files)");
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszGauntlet) && m_oScenario.m_jScenarioExpect[toms::field::g_pszGauntlet].is_object()) {   // a boss's sequence (docs/gameplay/25)
        const nlohmann::json& l_jG = m_oScenario.m_jScenarioExpect[toms::field::g_pszGauntlet];
        const int l_iSteps = m_oGauntlet.m_bOn ? (int)m_oGauntlet.m_vSteps.size() : 0;
        if (l_jG.contains(toms::field::g_pszSteps) && l_iSteps != l_jG[toms::field::g_pszSteps].get<int>())
            l_oRep.f_Fail("the boss sequence has " + std::to_string(l_iSteps) + " fights, expected " + std::to_string(l_jG[toms::field::g_pszSteps].get<int>()));
        if (l_jG.contains(toms::field::g_pszAt) && (!m_oGauntlet.m_bOn || m_oGauntlet.m_iStep != l_jG[toms::field::g_pszAt].get<int>()))
            l_oRep.f_Fail("the boss sequence is at fight " + std::to_string(m_oGauntlet.m_iStep) + ", expected " + std::to_string(l_jG[toms::field::g_pszAt].get<int>()));
        if (l_jG.contains(toms::field::g_pszFoe) && (m_oCs.m_vFoes.empty() || m_oCs.m_vFoes[0].m_oEnemy.m_strId != l_jG[toms::field::g_pszFoe].get<std::string>()))
            l_oRep.f_Fail("the monster fought is \"" + (m_oCs.m_vFoes.empty() ? std::string() : m_oCs.m_vFoes[0].m_oEnemy.m_strId) + "\", expected " + l_jG[toms::field::g_pszFoe].get<std::string>());
        if (l_jG.contains(toms::field::g_pszMoved) && (glm::length(m_oBView.m_v3BattleTravel) > 0.01f) != l_jG[toms::field::g_pszMoved].get<bool>())
            l_oRep.f_Fail(std::string("the stage ") + (glm::length(m_oBView.m_v3BattleTravel) > 0.01f ? "moved on" : "did not move on") + " to the next monster");
    }
    if (m_oScenario.m_jScenarioExpect.value(toms::field::g_pszWalk3d, false)) {   // the floor is drawn in 3D, and a click on the hero finds his tile (docs/gameplay/24)
        if (!m_oWalk.m_bWalk3DOn) l_oRep.f_Fail("the floor is not drawn in 3D (data/stage3d.json, the look's textures, mesh shaders)");
        else {
            // first person (docs/gameplay/29): his own tile is under the camera; a tile ahead of him on the screen instead
            int l_iWantX = m_oPl.m_iX, l_iWantY = m_oPl.m_iY;
            if (m_oWalk.m_bFirstPerson) {
                static const int l_arrFx[4] = {0, 1, 0, -1}, l_arrFy[4] = {-1, 0, 1, 0};
                for (int l_iD = 3; l_iD >= 1; l_iD--) {
                    const int l_iX = m_oPl.m_iX + l_arrFx[m_oWalk.m_iFpFacing] * l_iD, l_iY = m_oPl.m_iY + l_arrFy[m_oWalk.m_iFpFacing] * l_iD;
                    if (l_iX >= 0 && l_iY >= 0 && l_iX < m_oSt.m_iWidth && l_iY < m_oSt.m_iHeight) { l_iWantX = l_iX; l_iWantY = l_iY; break; }
                }
            }
            const glm::vec4 l_v4C = m_oWalk.m_mat4Walk3DViewProj * glm::vec4(l_iWantX + 0.5f, 0.0f, l_iWantY + 0.5f, 1.0f);
            const glm::vec2 l_v2Dev((l_v4C.x / l_v4C.w * 0.5f + 0.5f) * m_oWalk.m_v2Walk3DDevice.x, (0.5f - l_v4C.y / l_v4C.w * 0.5f) * m_oWalk.m_v2Walk3DDevice.y);
            const float l_fPx = (l_v2Dev.x - m_oWalk.m_v4Walk3DDesign.x) / m_oWalk.m_v4Walk3DDesign.z * (float)m_pRen->f_Width();
            const float l_fPy = (l_v2Dev.y - m_oWalk.m_v4Walk3DDesign.y) / m_oWalk.m_v4Walk3DDesign.w * (float)m_pRen->f_Height();
            int l_iTx = -1, l_iTy = -1;
            if (!f_ScreenToTile(l_fPx, l_fPy, l_iTx, l_iTy) || l_iTx != l_iWantX || l_iTy != l_iWantY)
                l_oRep.f_Fail("a click on tile " + std::to_string(l_iWantX) + ", " + std::to_string(l_iWantY) + " (" + std::to_string((int)l_fPx) + ", " +
                         std::to_string((int)l_fPy) + ") finds tile " + std::to_string(l_iTx) + ", " + std::to_string(l_iTy));
        }
    }
    // {"monster": 1, "item": 1}: at least so many things of a kind drew their picture in the last frame (docs/gameplay/24 §8)
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszDrawn) && m_oScenario.m_jScenarioExpect[toms::field::g_pszDrawn].is_object())
        for (const auto& [l_strKind, l_jMin] : m_oScenario.m_jScenarioExpect[toms::field::g_pszDrawn].items()) {
            const int l_iMin = l_jMin.get<int>(), l_iHave = m_oFloor.f_DrawnCount(l_strKind);
            if (l_iHave < l_iMin) l_oRep.f_Fail("the floor draws " + std::to_string(l_iHave) + " of kind \"" + l_strKind + "\", expected at least " + std::to_string(l_iMin));
            else std::fprintf(stderr, "[scenario] the floor draws %d of kind \"%s\"\n", l_iHave, l_strKind.c_str());
        }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszViewMode) &&
        (m_oScenario.m_jScenarioExpect.value(toms::field::g_pszViewMode, std::string()) == toms::view_mode::g_pszFirstPerson) != m_oWalk.m_bFirstPerson)   // (docs/gameplay/29)
        l_oRep.f_Fail(std::string("the view is ") + (m_oWalk.m_bFirstPerson ? toms::view_mode::g_pszFirstPerson : toms::view_mode::g_pszAbove) + ", expected " +
                 m_oScenario.m_jScenarioExpect.value(toms::field::g_pszViewMode, std::string()));
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszGraphics) && m_oScenario.m_jScenarioExpect[toms::field::g_pszGraphics].is_object())   // Settings > Graphics (docs/engine/27)
        for (int l_iO = 0; l_iO < toms::gfx::g_iCount; l_iO++) {   // each option named: its chosen index (-1: auto)
            const nlohmann::json& l_jG = m_oScenario.m_jScenarioExpect[toms::field::g_pszGraphics];
            if (!l_jG.contains(toms::f_GfxKey(l_iO))) continue;
            const int l_iWant = l_jG.value(toms::f_GfxKey(l_iO), -1), l_iHave = m_oSettings.m_arrGfx[(size_t)l_iO];
            if (l_iWant != l_iHave)
                l_oRep.f_Fail(std::string("graphics ") + toms::f_GfxKey(l_iO) + " is " + std::to_string(l_iHave) + ", expected " + std::to_string(l_iWant));
        }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszDebugWindow) &&
        m_oScenario.m_jScenarioExpect.value(toms::field::g_pszDebugWindow, false) != m_oGameplayDebug.f_Shown())   // System > Debug: gameplay's window
        l_oRep.f_Fail(std::string("the Debug: gameplay window is ") + (m_oGameplayDebug.f_Shown() ? "open" : "closed"));
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszMiniMapOn) && m_oScenario.m_jScenarioExpect[toms::field::g_pszMiniMapOn].is_boolean() &&
        m_oMiniMap.f_On() != m_oScenario.m_jScenarioExpect[toms::field::g_pszMiniMapOn].get<bool>())   // ... after its on / off button
        l_oRep.f_Fail(std::string("the mini map is ") + (m_oMiniMap.f_On() ? "on" : "off") + ", expected the other");   // name-ok
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszMiniMapSplit) &&
        m_oMiniMap.f_Split() != m_oScenario.m_jScenarioExpect[toms::field::g_pszMiniMapSplit].get<bool>())   // ... on half the screen
        l_oRep.f_Fail("the split map is not as expected");
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszMiniMapRadius) && m_oScenario.m_jScenarioExpect[toms::field::g_pszMiniMapRadius].is_number_integer() &&
        m_oMiniMap.f_Range() != m_oScenario.m_jScenarioExpect[toms::field::g_pszMiniMapRadius].get<int>())   // the mini map's range after its - / + (docs/gameplay/29 §3b)
        l_oRep.f_Fail("the mini map's range is " + std::to_string(m_oMiniMap.f_Range()) + ", expected " + std::to_string(m_oScenario.m_jScenarioExpect[toms::field::g_pszMiniMapRadius].get<int>()));
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszMiniMapMarks) && m_oScenario.m_jScenarioExpect[toms::field::g_pszMiniMapMarks].is_array() &&
        m_oScenario.m_jScenarioExpect[toms::field::g_pszMiniMapMarks].size() >= 2) {   // [min, max]: the mini map's question marks (docs/gameplay/29 §3b)
        const int l_iMin = m_oScenario.m_jScenarioExpect[toms::field::g_pszMiniMapMarks][0].get<int>(), l_iMax = m_oScenario.m_jScenarioExpect[toms::field::g_pszMiniMapMarks][1].get<int>();
        if (m_oMiniMap.f_Marks() < l_iMin || m_oMiniMap.f_Marks() > l_iMax)
            l_oRep.f_Fail("the mini map shows " + std::to_string(m_oMiniMap.f_Marks()) + " question marks, expected " + std::to_string(l_iMin) + " to " + std::to_string(l_iMax));
        else std::fprintf(stderr, "[scenario] the mini map: %d question marks\n", m_oMiniMap.f_Marks());
    }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszToast)) {   // the last toast has these words in it
        const std::string l_strWant = m_oScenario.m_jScenarioExpect.value(toms::field::g_pszToast, std::string());
        if (m_oShop.m_strToastMsg.find(l_strWant) == std::string::npos) l_oRep.f_Fail("the last toast is \"" + m_oShop.m_strToastMsg + "\", expected \"" + l_strWant + "\"");
    }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszMiniMapUnseen) && (m_oScenario.m_jScenarioExpect[toms::field::g_pszMiniMapUnseen].get<int>() == 0 ? m_oMiniMap.f_UnseenMarks() > 0 : m_oMiniMap.f_UnseenMarks() < m_oScenario.m_jScenarioExpect[toms::field::g_pszMiniMapUnseen].get<int>()))
        l_oRep.f_Fail("the mini map shows " + std::to_string(m_oMiniMap.f_UnseenMarks()) + " things still in the fog, expected at least " + std::to_string(m_oScenario.m_jScenarioExpect[toms::field::g_pszMiniMapUnseen].get<int>()));
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszMiniMapStairs) && m_oMiniMap.f_StairMarks() != m_oScenario.m_jScenarioExpect[toms::field::g_pszMiniMapStairs].get<int>())
        l_oRep.f_Fail("the mini map shows " + std::to_string(m_oMiniMap.f_StairMarks()) + " stairs, expected " + std::to_string(m_oScenario.m_jScenarioExpect[toms::field::g_pszMiniMapStairs].get<int>()));
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszCameraLevel)) {   // where the walking camera is now (docs/gameplay/45)
        const std::string l_strNow = toms::camera_level::g_arrAll[(int)m_oWalkView.f_Camera().f_LevelNow() + 1], l_strWant = m_oScenario.m_jScenarioExpect.value(toms::field::g_pszCameraLevel, std::string());
        if (l_strNow != l_strWant) l_oRep.f_Fail("the camera's level is " + l_strNow + ", expected " + l_strWant);
    }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszMiniMapQuestMarks) && m_oScenario.m_jScenarioExpect[toms::field::g_pszMiniMapQuestMarks].is_number_integer()) {
        // a taken "defeat" quest's monster on the mini map: its "!" (docs/gameplay/34 §8)
        const int l_iWant = m_oScenario.m_jScenarioExpect[toms::field::g_pszMiniMapQuestMarks].get<int>();
        if (m_oMiniMap.f_QuestMarks() != l_iWant)
            l_oRep.f_Fail("the mini map shows " + std::to_string(m_oMiniMap.f_QuestMarks()) + " quest marks (!), expected " + std::to_string(l_iWant));
        else std::fprintf(stderr, "[scenario] the mini map: %d quest marks\n", m_oMiniMap.f_QuestMarks());
    }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszRunAway) && m_oScenario.m_jScenarioExpect[toms::field::g_pszRunAway].is_object()) {
        // the floor's first monster that runs away (docs/gameplay/31): what it is doing, how far it went, how far he is
        const nlohmann::json& l_jR = m_oScenario.m_jScenarioExpect[toms::field::g_pszRunAway];
        const toms::cRunAway* l_pB = m_vRunAways.empty() ? nullptr : &m_vRunAways.front().second;
        if (!l_pB) l_oRep.f_Fail("no monster on this floor runs away");
        else {
            const std::string l_strMode = toms::cRunAway::f_ModeName(l_pB->f_Mode());
            std::fprintf(stderr, "[scenario] the run-away monster: %s at (%d,%d), %d step(s) taken, the player %d step(s) away\n",
                         l_strMode.c_str(), l_pB->f_X(), l_pB->f_Y(), l_pB->f_Steps(), l_pB->f_PlayerSteps());
            if (l_jR.contains(toms::field::g_pszMode) && l_jR[toms::field::g_pszMode].is_string() && l_jR[toms::field::g_pszMode].get<std::string>() != l_strMode)
                l_oRep.f_Fail("the run-away monster is in " + l_strMode + ", expected " + l_jR[toms::field::g_pszMode].get<std::string>());
            if (l_jR.contains(toms::field::g_pszMinSteps) && l_pB->f_Steps() < l_jR[toms::field::g_pszMinSteps].get<int>())
                l_oRep.f_Fail("the run-away monster took " + std::to_string(l_pB->f_Steps()) + " step(s), expected at least " + l_jR[toms::field::g_pszMinSteps].dump());
            if (l_jR.contains(toms::field::g_pszFartherThan) && l_pB->f_PlayerSteps() >= 0 && l_pB->f_PlayerSteps() <= l_jR[toms::field::g_pszFartherThan].get<int>())
                l_oRep.f_Fail("the player is " + std::to_string(l_pB->f_PlayerSteps()) + " step(s) from the run-away monster, expected more than " + l_jR[toms::field::g_pszFartherThan].dump());
        }
    }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszCameras) && m_oScenario.m_jScenarioExpect[toms::field::g_pszCameras].is_number_integer() &&
        m_oGameplayDebug.f_CameraPlace() != m_oScenario.m_jScenarioExpect[toms::field::g_pszCameras].get<int>())   // the first-person camera (0 near, 1 far, 2 high)
        l_oRep.f_Fail("the first-person camera is " + std::to_string(m_oGameplayDebug.f_CameraPlace()) + ", expected " + std::to_string(m_oScenario.m_jScenarioExpect[toms::field::g_pszCameras].get<int>()));
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszFacing) && m_oScenario.m_jScenarioExpect[toms::field::g_pszFacing].is_number_integer() &&
        m_oWalk.m_iFpFacing != m_oScenario.m_jScenarioExpect[toms::field::g_pszFacing].get<int>())   // first person: the way he faces (0 north .. 3 west)
        l_oRep.f_Fail("he faces " + std::to_string(m_oWalk.m_iFpFacing) + ", expected " + std::to_string(m_oScenario.m_jScenarioExpect[toms::field::g_pszFacing].get<int>()));
    if (const nlohmann::json l_jFace = m_oScenario.m_jScenarioExpect.value(toms::field::g_pszHeroFace, nlohmann::json()); l_jFace.is_array() && l_jFace != nlohmann::json::array({m_oWalk.m_v2HeroFace.x, m_oWalk.m_v2HeroFace.y}))
        l_oRep.f_Fail("he looks to " + std::to_string(m_oWalk.m_v2HeroFace.x) + ", " + std::to_string(m_oWalk.m_v2HeroFace.y) + ", expected " + l_jFace.dump());
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszAt) && m_oScenario.m_jScenarioExpect[toms::field::g_pszAt].is_array() && m_oScenario.m_jScenarioExpect[toms::field::g_pszAt].size() >= 2 &&
        (m_oPl.m_iX != m_oScenario.m_jScenarioExpect[toms::field::g_pszAt][0].get<int>() || m_oPl.m_iY != m_oScenario.m_jScenarioExpect[toms::field::g_pszAt][1].get<int>()))   // the hero's tile
        l_oRep.f_Fail("the hero is on " + std::to_string(m_oPl.m_iX) + ", " + std::to_string(m_oPl.m_iY) + ", expected " + m_oScenario.m_jScenarioExpect[toms::field::g_pszAt].dump());
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszFogSeen) && m_oScenario.m_jScenarioExpect[toms::field::g_pszFogSeen].is_array() &&
        m_oScenario.m_jScenarioExpect[toms::field::g_pszFogSeen].size() >= 2) {   // [min, max]: this floor's tiles seen in the fog (docs/gameplay/28)
        auto l_itSeen = m_mapFogSeen.find(m_oSt.m_strId);
        const int l_iSeen = l_itSeen == m_mapFogSeen.end() ? 0 : (int)std::count(l_itSeen->second.begin(), l_itSeen->second.end(), (uint8_t)255);
        const int l_iMin = m_oScenario.m_jScenarioExpect[toms::field::g_pszFogSeen][0].get<int>(), l_iMax = m_oScenario.m_jScenarioExpect[toms::field::g_pszFogSeen][1].get<int>();
        if (l_iSeen < l_iMin || l_iSeen > l_iMax)
            l_oRep.f_Fail("the fog: " + std::to_string(l_iSeen) + " tiles seen on " + m_oSt.m_strId + ", expected " + std::to_string(l_iMin) + " to " + std::to_string(l_iMax));
        else std::fprintf(stderr, "[scenario] the fog: %d tiles seen on %s\n", l_iSeen, m_oSt.m_strId.c_str());
    }
}

// The battle: its monsters' clips, its tower, its events, its result.
void cGame::f_CheckBattle(toms::sScenarioReport& l_oRep) const {
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszFoeClips) && m_oScenario.m_jScenarioExpect[toms::field::g_pszFoeClips].is_array())   // each monster's clip now
        for (size_t l_nI = 0; l_nI < m_oScenario.m_jScenarioExpect[toms::field::g_pszFoeClips].size(); l_nI++) {
            const std::string l_strHas = l_nI < m_oBView.m_vFoeRigs.size() ? m_oBView.m_vFoeRigs[l_nI].m_strClip : std::string();
            if (l_strHas != m_oScenario.m_jScenarioExpect[toms::field::g_pszFoeClips][l_nI].get<std::string>())
                l_oRep.f_Fail("monster " + std::to_string(l_nI) + " plays \"" + l_strHas + "\", expected " + m_oScenario.m_jScenarioExpect[toms::field::g_pszFoeClips][l_nI].get<std::string>());
        }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszBattleClip) && m_oBView.m_strBattleRigClip != m_oScenario.m_jScenarioExpect[toms::field::g_pszBattleClip].get<std::string>())
        l_oRep.f_Fail("the battle picture plays the clip \"" + m_oBView.m_strBattleRigClip + "\", expected \"" + m_oScenario.m_jScenarioExpect[toms::field::g_pszBattleClip].get<std::string>() + "\"");
    const std::string l_strLeadState = m_oBView.m_vFoeRigs.empty() ? std::string() : m_oBView.m_vFoeRigs[0].m_strState;
    const std::string l_strLeadClip = m_oBView.m_vFoeRigs.empty() ? std::string() : m_oBView.m_vFoeRigs[0].m_strClip;
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszEnemyAnim) && l_strLeadState != m_oScenario.m_jScenarioExpect[toms::field::g_pszEnemyAnim].get<std::string>())
        l_oRep.f_Fail("the monster shows \"" + l_strLeadState + "\", expected \"" + m_oScenario.m_jScenarioExpect[toms::field::g_pszEnemyAnim].get<std::string>() + "\"");
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszEnemyClip) && l_strLeadClip != m_oScenario.m_jScenarioExpect[toms::field::g_pszEnemyClip].get<std::string>())
        l_oRep.f_Fail("the monster plays the clip \"" + l_strLeadClip + "\", expected \"" + m_oScenario.m_jScenarioExpect[toms::field::g_pszEnemyClip].get<std::string>() + "\"");
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszFoesDown)) {   // how many of the battle's monsters have fallen
        int l_iDown = 0;
        for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) l_iDown += l_oF.f_Down() ? 1 : 0;
        if (l_iDown != m_oScenario.m_jScenarioExpect[toms::field::g_pszFoesDown].get<int>())
            l_oRep.f_Fail(std::to_string(l_iDown) + " monsters down, expected " + std::to_string(m_oScenario.m_jScenarioExpect[toms::field::g_pszFoesDown].get<int>()));
    }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszTower) && m_oScenario.m_jScenarioExpect[toms::field::g_pszTower].is_object()) {   // the tower in climbs (27 §3)
        const nlohmann::json& l_jT = m_oScenario.m_jScenarioExpect[toms::field::g_pszTower];
        if (l_jT.contains(toms::field::g_pszClimb) && l_jT[toms::field::g_pszClimb].get<bool>() != m_oTower.m_oClimb.m_bOn)
            l_oRep.f_Fail(std::string("a climb is ") + (m_oTower.m_oClimb.m_bOn ? "on" : "off"));
        if (l_jT.contains(toms::field::g_pszMonsterLevel) && l_jT[toms::field::g_pszMonsterLevel].get<int>() != m_oTower.m_oClimb.m_iMonsterLv)   // docs/gameplay/49 §6.2
            l_oRep.f_Fail("the climb's monsters are Lv " + std::to_string(m_oTower.m_oClimb.m_iMonsterLv) + ", expected " + l_jT[toms::field::g_pszMonsterLevel].dump());
        if (l_jT.contains(toms::field::g_pszTown)) {   // the 3D town: "" closed, "town" all of it, "hero" the camera behind him (docs/gameplay/39)
            const std::string l_strHas = !m_oTown.f_IsOpen() ? std::string() : std::string(m_oTown.f_OnHero() ? toms::field::g_pszHero : toms::field::g_pszTown);
            if (l_strHas != l_jT[toms::field::g_pszTown].get<std::string>()) l_oRep.f_Fail("the town shows \"" + l_strHas + "\", expected \"" + l_jT[toms::field::g_pszTown].get<std::string>() + "\"");
        }
        if (const int l_iPage = (int)m_oWorkState.m_ePage; l_iPage != l_jT.value(toms::field::g_pszWorkPage, l_iPage)) l_oRep.f_Fail("the town's board is on page " + std::to_string(l_iPage) + ", expected " + l_jT[toms::field::g_pszWorkPage].dump());   // docs/gameplay/50
        if (l_jT.contains(toms::field::g_pszWorkRows)) {
            toms::sUiWork l_oUi;
            m_oWork.f_Build(l_oUi);
            if ((int)l_oUi.m_vRows.size() < l_jT[toms::field::g_pszWorkRows].get<int>()) l_oRep.f_Fail("the board shows " + std::to_string(l_oUi.m_vRows.size()) + " rows, expected " + l_jT[toms::field::g_pszWorkRows].dump() + " or more");
        }
        const toms::cTownCrowd& l_oCrowd = m_oTown.f_Crowd();   // its people (docs/gameplay/40): how many live there; at least so many out; one talked to
        int l_iLive = 0;
        for (const toms::sTownWalker& l_oW : l_oCrowd.f_Folk().f_Walkers()) l_iLive += l_oW.m_eDoing != toms::eTownDoing::Away ? 1 : 0;
        if (l_iLive != l_jT.value(toms::field::g_pszTownPeople, l_iLive)) l_oRep.f_Fail(std::to_string(l_iLive) + " people live in the town, expected " + l_jT[toms::field::g_pszTownPeople].dump());
        const auto& l_vPlots = m_oTown.f_Plan().f_Plots();
        const int l_iBuilt = (int)std::count_if(l_vPlots.begin(), l_vPlots.end(), [](const toms::sTownPlot& l_oP) { return l_oP.m_bBuilt && !l_oP.m_strId.empty() && l_oP.m_v2Block.x > 0.0f; }) - 2;   // (the castle and the tower always stand)
        if (l_iBuilt != l_jT.value(toms::field::g_pszTownBuilt, l_iBuilt)) l_oRep.f_Fail(std::to_string(l_iBuilt) + " houses stand in the town, expected " + l_jT[toms::field::g_pszTownBuilt].dump());
        if (l_oCrowd.f_Folk().f_Out() < l_jT.value(toms::field::g_pszTownOut, 0)) l_oRep.f_Fail(std::to_string(l_oCrowd.f_Folk().f_Out()) + " people in the streets, expected " + l_jT[toms::field::g_pszTownOut].dump() + " or more");
        if (l_oCrowd.f_On3D() < l_jT.value(toms::field::g_pszTown3D, 0)) l_oRep.f_Fail(std::to_string(l_oCrowd.f_On3D()) + " people drawn in 3D, expected " + l_jT[toms::field::g_pszTown3D].dump() + " or more");
        if (l_jT.contains(toms::field::g_pszTownMet) && !m_oRun.f_Flag(toms::cRescueBook::f_MetFlag(l_jT[toms::field::g_pszTownMet].get<std::string>()))) l_oRep.f_Fail("not talked to in the town: " + l_jT[toms::field::g_pszTownMet].dump());
        if (l_jT.contains(toms::field::g_pszMain) && l_jT[toms::field::g_pszMain].get<bool>() != m_oOverlays.f_MainOpen())
            l_oRep.f_Fail(std::string("the main screen is ") + (m_oOverlays.f_MainOpen() ? "open" : "closed"));
        if (l_jT.contains(toms::field::g_pszEnd)) {
            const std::string l_strWant = l_jT[toms::field::g_pszEnd].get<std::string>();
            const std::string l_strHave = !m_oTower.m_oTally.m_bOpen ? std::string() : m_oTower.m_oTally.m_bCleared ? std::string(toms::field::g_pszCleared)
                                        : m_oTower.m_oTally.m_bGaveUp ? std::string(toms::field::g_pszGaveUp) : std::string(toms::field::g_pszDeath);
            if (l_strHave != l_strWant) l_oRep.f_Fail("the tally is \"" + l_strHave + "\", expected \"" + l_strWant + "\"");
        }
        for (const auto& l_jId : l_jT.value(toms::field::g_pszCleared, nlohmann::json::array()))
            if (l_jId.is_string() && !m_oStory.f_ChapterCleared(l_jId.get<std::string>())) l_oRep.f_Fail("chapter " + l_jId.get<std::string>() + " is not cleared");
        if (l_jT.contains(toms::field::g_pszMainConfirm) && l_jT[toms::field::g_pszMainConfirm].get<bool>() != !m_oMain.f_Confirm().empty())   // "challenge it?" (30 §4)
            l_oRep.f_Fail(std::string("the chapter's confirm is ") + (m_oMain.f_Confirm().empty() ? "closed" : "open"));
        if (l_jT.value(toms::field::g_pszStartHigh, m_oTower.m_oClimb.m_bHigh) != m_oTower.m_oClimb.m_bHigh) l_oRep.f_Fail("the climb did not start where it was expected to");
        if (l_jT.contains(toms::field::g_pszMainPanel) && l_jT[toms::field::g_pszMainPanel].get<int>() != (int)m_oMain.f_Panel())
            l_oRep.f_Fail("the main screen's panel is " + std::to_string((int)m_oMain.f_Panel()) + ", expected " + std::to_string(l_jT[toms::field::g_pszMainPanel].get<int>()));
        if (l_jT.contains(toms::field::g_pszStamina) && l_jT[toms::field::g_pszStamina].get<int>() != m_oTower.m_oStamina.m_iNow)
            l_oRep.f_Fail("stamina is " + std::to_string(m_oTower.m_oStamina.m_iNow) + ", expected " + std::to_string(l_jT[toms::field::g_pszStamina].get<int>()));
    }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszBattleEvents) && m_oScenario.m_jScenarioExpect[toms::field::g_pszBattleEvents].is_object())   // type -> how many
        for (auto l_oIt = m_oScenario.m_jScenarioExpect[toms::field::g_pszBattleEvents].begin(); l_oIt != m_oScenario.m_jScenarioExpect[toms::field::g_pszBattleEvents].end(); ++l_oIt) {
            int l_iN = 0;
            for (const toms::sBattleEvent& l_oE : m_oCs.m_vEvents) l_iN += l_oE.m_strType == l_oIt.key() ? 1 : 0;
            if (l_iN != l_oIt.value().get<int>())
                l_oRep.f_Fail(std::to_string(l_iN) + " battle events \"" + l_oIt.key() + "\", expected " + std::to_string(l_oIt.value().get<int>()));
        }
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszBlowsOnTime) && !m_oBattleSys.f_BlowsOnTime(m_oScenario.m_jScenarioExpect[toms::field::g_pszBlowsOnTime].get<int>()))   // docs/gameplay/42 §6.1
        l_oRep.f_Fail(std::to_string(m_oBView.m_iBlowsLanded) + " blows landed, " + std::to_string(m_oBView.m_iBlowsOffTime) + " of them not with their arrow, expected " + std::to_string(m_oScenario.m_jScenarioExpect[toms::field::g_pszBlowsOnTime].get<int>()) + " on time");
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszGrade) && (!m_oCs.m_oResult.m_bValid || m_oCs.m_oResult.m_strGrade != m_oScenario.m_jScenarioExpect[toms::field::g_pszGrade].get<std::string>()))
        l_oRep.f_Fail("the result's grade is " + (m_oCs.m_oResult.m_bValid ? m_oCs.m_oResult.m_strGrade : std::string("(no result)")) + ", expected " +
             m_oScenario.m_jScenarioExpect[toms::field::g_pszGrade].get<std::string>());   // docs/gameplay/15 §3.6
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszPace) && m_oBattleSys.f_BattlePace() != m_oScenario.m_jScenarioExpect[toms::field::g_pszPace].get<std::string>())
        l_oRep.f_Fail("the pace is " + m_oBattleSys.f_BattlePace() + ", expected " + m_oScenario.m_jScenarioExpect[toms::field::g_pszPace].get<std::string>());
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszTarget) && m_oCs.m_iTarget != m_oScenario.m_jScenarioExpect[toms::field::g_pszTarget].get<int>())
        l_oRep.f_Fail("the target is monster " + std::to_string(m_oCs.m_iTarget) + ", expected " + std::to_string(m_oScenario.m_jScenarioExpect[toms::field::g_pszTarget].get<int>()));
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszBattleAnim) && m_oBView.m_strBattleRigState != m_oScenario.m_jScenarioExpect[toms::field::g_pszBattleAnim].get<std::string>())
        l_oRep.f_Fail("the battle picture shows \"" + m_oBView.m_strBattleRigState + "\", expected \"" + m_oScenario.m_jScenarioExpect[toms::field::g_pszBattleAnim].get<std::string>() + "\"");
    if (m_oScenario.m_jScenarioExpect.contains(toms::field::g_pszCondition) && !m_oStory.f_Holds(m_oScenario.m_jScenarioExpect[toms::field::g_pszCondition]))
        l_oRep.f_Fail("the condition " + m_oScenario.m_jScenarioExpect[toms::field::g_pszCondition].dump() + " does not hold");
}
