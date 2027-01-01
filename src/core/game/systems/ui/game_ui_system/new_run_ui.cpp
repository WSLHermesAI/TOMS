// new_run_ui.cpp -- a new run started, part of cGameUi (game_ui_system.h).
#include "dungeon_run.h"
#include "game_ui_system.h"

#include "battle_signals.h"
#include "battle_state.h"
#include "dialogue_state.h"
#include "equipment_system.h"
#include "event_bus.h"
#include "field_keys.h"   // toms::field: every data field by its constant
#include "floor_table.h"
#include "game_content.h"
#include "hero_progress.h"
#include "item_book.h"
#include "menu_state.h"
#include "mission_system.h"
#include "new_run.h"
#include "owned_gear.h"
#include "player.h"
#include "player_stats.h"
#include "run_state.h"
#include "save_slots.h"
#include "save_state.h"
#include "save_system.h"
#include "shop_state.h"
#include "story_signals.h"
#include "story_system.h"
#include "title_screen.h"
#include "tower_state.h"
#include "travel_state.h"
#include "walk_state.h"
#include "weapon_levels.h"

#include <json.hpp>

#include <string>
#include <vector>

std::vector<int> toms::cGameUi::f_StoreTabIndices() const {
    // The tab is the item's type (data/items.json): 0 consumables, 1 weapons, 2 armor, 3 talents.
    std::vector<int> l_vOut;
    for (int l_iI = 0; l_iI < (int)m_oShop.m_vStoreItems.size(); l_iI++) {
        const std::string l_strType = m_oItems.f_Type(m_oShop.m_vStoreItems[l_iI].m_strId);
        const int l_iTab = l_strType == "weapon" ? 1 : l_strType == "armor" ? 2 : l_strType == "talent" ? 3 : 0;
        if (l_iTab == m_oShop.m_iStoreTab) l_vOut.push_back(l_iI);
    }
    return l_vOut;
}

void toms::cGameUi::f_NewGame(int l_iSlot) {
    // A new game is a genuinely fresh run: default stats and wiped story/entity/meta progress.
    m_oPl = sPlayer();
    const toms::sStartStats l_oStart = m_oStats.f_Start({toms::g_iStartAtk, toms::g_iStartDef, toms::g_iStartHp});   // the level table's Lv 1
    m_oPl.m_iMaxhp = l_oStart.m_iMaxhp; m_oPl.m_iHp = l_oStart.m_iMaxhp; m_oPl.m_iAtk = l_oStart.m_iAtk; m_oPl.m_iDef = l_oStart.m_iDef; m_oPl.m_iGold = 0; m_oPl.m_iExp = 0; m_oPl.m_iLv = 1; m_oPl.m_iMp = -1;
    m_oPl.m_vInv = {toms::field::g_pszPotionRed, toms::field::g_pszPotionBlue, toms::field::g_pszExpUp};
    m_oStory.f_ResetAttrs();
    m_oGear.f_Equipped() = toms::sEquippedSet{};
    m_oGear.f_Owned().clear();
    m_oWeaponLevels.f_Exp().clear();               // every weapon back to Lv 1
    m_oWeaponLevels.f_Levels().clear();
    m_oProgress.f_OwnGear(toms::g_pszStartWeapon, true);   // the bow, worn from the start (not "new" in the gear menu)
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
    m_oSave.m_iPlayTimeMs = 0;
    m_oSave.m_bSlotReadOnly = false;
    m_oDungeon.f_Restore(nlohmann::json());
    m_oSave.m_bTestVisit = false;   // (title.cpp f_ApplyLoadedRun)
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
        f_WaitSaved();
        int l_iFree = toms::f_FirstEmptySlot(toms::f_DefaultSaveDir(), m_oTitle.f_SlotCount());
        m_oSave.m_iActiveSlot = (l_iFree > 0) ? l_iFree : 1;
    }
    // S3.5: with the tower data present the run starts on its first floor (F01), so progression,
    // the counter and the save all speak floor ids; otherwise the historical starting stage.
    m_oBus.f_Publish(sFloorAsked{f_FloorMode() ? m_oFloors.f_At(1).m_strId : std::string("stage01")});
    if (l_iSlot >= 0) f_SaveCurrentRun();
    m_oTitle.f_Close();
    m_oTitle.f_SetRunInProgress(true);
    m_oTower.m_oClimb = sClimb{}; m_oTower.m_oTally = sTally{}; m_oTower.m_bNoStamina = false;
    if (l_iSlot >= 0 && m_oData.m_oTowerRules.m_bOn) m_oBus.f_Publish(sMainScreenAsked{true});   // the main screen first; chapter 1 is the tutorial (docs/gameplay/27 §6)
}

void toms::cGameUi::f_NewGame() { f_NewGame(0); }
