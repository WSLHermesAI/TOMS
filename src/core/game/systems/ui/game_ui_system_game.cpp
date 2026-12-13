// game_ui_system_game.cpp -- game_game.cpp's code, part of cGameUi (see game_ui_system.h).
#include "game_ui_system.h"
#include "perf.h"   // toms::perf: the performance checker (F4)
#include "text_keys.h"     // toms::<GROUP>_TEXT: every line of text by its key
#include "field_keys.h"    // toms::field: every data field by its constant
#include "node.h"   // 2D scene-graph Node (parent/child + local/world transform)
#include "scene.h"  // render binding: GameObject / SpriteNode / TextNode / FullScreenSplash
#include "game_helpers.h"
#include "game_condition.h"   // GameConditionContext (condition.h adapter)
#include "renderer.h"   // Renderer = the bgfx renderer (src/game/compat/renderer.h), desktop and web
#include "event_bus.h"   // toms::EventBus — see Game::resolveCombatRound / Game::movePlayer
#include "condition.h"   // toms::evaluate / toms::ConditionContext — see GameConditionContext below
#include "story_controller.h" // toms::advanceStoryBeat / setStoryFlag / hasStoryFlag
#include "encounter.h"   // toms::resolveEncounterKind / toms::EncounterKind — see Game::movePlayer
#include "imgui.h"       // core ImGui API only -- the bgfx backend is src/engine/src/imgui_bgfx.*
#include <json.hpp>
#include <fstream>
#include <sstream>
#include <cstdio>
#include <ctime>
#include "ui_names.h"     // toms::ui: the names the .rml / .rcss files use
#include "res_keys.h"
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "game_internal.h"
#include "player_menu_rules.h"   // stacking, the grid cursor, dropping (unit-tested)
#include <algorithm>
#include "stair_links.h"   // toms::fillText
#include "story_actions.h"
#include "talk_system.h"
#include <functional>
#include "fog_seen.h"       // the floors' fog: their seen tiles in the save (docs/gameplay/28)
#include "game_names.h"    // toms::tower_state, toms::key_prefix, ... (no hard-coded name)
#include "ui_names.h"      // toms::ui: the main screen's events
#include "res_keys.h"      // toms::key, toms::pattern
#include <chrono>
#include <cmath>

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
    const toms::sStartStats l_oStart = m_oStats.f_Start({m_iStartingAtk, m_iStartingDef, m_iStartingHp});   // the level table's Lv 1
    m_oPl.m_iMaxhp = l_oStart.m_iMaxhp; m_oPl.m_iHp = l_oStart.m_iMaxhp; m_oPl.m_iAtk = l_oStart.m_iAtk; m_oPl.m_iDef = l_oStart.m_iDef; m_oPl.m_iGold = 0; m_oPl.m_iExp = 0; m_oPl.m_iLv = 1; m_oPl.m_iMp = -1;
    m_oPl.m_vInv = {toms::field::g_pszPotionRed, toms::field::g_pszPotionBlue, toms::field::g_pszExpUp};
    m_oStory.f_ResetAttrs();
    m_oGear.f_Equipped() = toms::sEquippedSet{};
    m_oGear.f_Owned().clear();
    m_oWeaponLevels.f_Exp().clear();               // every weapon back to Lv 1
    m_oWeaponLevels.f_Levels().clear();
    m_oProgress.f_OwnGear(m_pszStartingWeapon, true);   // the bow, worn from the start (not "new" in the gear menu)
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
    m_oBus.f_Publish(sFloorAsked{f_FloorMode() ? m_oFloors.f_At(1).m_strId : std::string("stage01")});
    if (l_iSlot >= 0) f_SaveCurrentRun();
    m_oTitle.f_Close();
    m_oTitle.f_SetRunInProgress(true);
    m_oTower.m_oClimb = sClimb{}; m_oTower.m_oTally = sTally{}; m_oTower.m_bNoStamina = false;
    if (l_iSlot >= 0 && m_oData.m_oTowerRules.m_bOn) m_oBus.f_Publish(sMainScreenAsked{true});   // the main screen first; chapter 1 is the tutorial (docs/gameplay/27 §6)
}

void toms::cGameUi::f_NewGame() { f_NewGame(0); }

