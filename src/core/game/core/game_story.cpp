// game_story.cpp — narrative systems glue: dialogue nodes/choices/actions, missions,
// notifications and the game-state query. Split out of game.cpp 2026-09-13.
#include "text_keys.h"     // toms::<GROUP>_TEXT: every line of text by its key
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "floor_rules.h"
#include "game_internal.h"
#include "story_system.h"
#include "walk_camera.h"
#include "walk_view3d.h"
#include "stair_links.h"   // toms::fillText
#include "story_actions.h"
#include "talk_system.h"
#include "town_work.h"

#include <functional>

using namespace toms::game_detail;

// The game's answers to talk_system's questions.

// ---------- NPCs and their events (docs/gameplay/event_editor/08_NPC_DIALOGUE.md) ----------

// Milestone 4: executes a dialogue choice's optional `action` verb. Kept as a small, explicit
// enum-style switch rather than a scripting hook, matching this project's existing preference
// (see docs/design/MAIN_BATTLE_SCENE_DESIGN.md §4.4's `talent` enum / dialogue's own `action.give`
// precedent in the design docs).
// ---- the start story: the weapon trial (docs/gameplay/07 phase 3) ----

void cGame::f_WireMissionEvents() {
    // listen(), not subscribe(): the global bus outlives this Game (the editor restarts the game for every scenario),
    // so the handlers must go with it -- busSubs_ removes them when the Game is destroyed.
    m_vBusSubs.clear();   // loadAssets again on the same Game: never twice
    m_oWalkView.f_SetQuestTargetAsk([this](const std::string& l_strEnemy) { return m_oStory.f_QuestTarget(l_strEnemy); });   // the mini map's "!"
    m_oWalkView.f_Camera().f_SetOnChosen([this](toms::eCameraLevel l_eLevel) {   // the player chose the camera's level (docs/gameplay/45): kept, said
        static const char* const l_arrSaid[] = {toms::CAMERA_TEXT::g_pszAuto, toms::CAMERA_TEXT::g_pszClose, toms::CAMERA_TEXT::g_pszNormal, toms::CAMERA_TEXT::g_pszFar, toms::CAMERA_TEXT::g_pszFloor};
        m_oWalkView.f_SaveCameraLevel();
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        m_oStory.f_PushNotification(m_oLocale.f_Tr(l_arrSaid[(int)l_eLevel + 1]));
    });
    m_oMiniMap.f_SetOnTile([this](int l_iX, int l_iY) { if (l_iX >= 0 && l_iY >= 0 && l_iX < m_oSt.m_iWidth && l_iY < m_oSt.m_iHeight) f_TapTile(l_iX, l_iY); });   // the split map
    m_oWalkView.f_Camera().f_SetOnLocked([this] {   // the whole floor asked for, not cleared yet
        const std::string l_strLine = m_oLocale.f_Tr(m_oFloorRules.f_FloorBoss() == toms::cFloorRules::eFloorBoss::None ? toms::CAMERA_TEXT::g_pszFloorLockedStairs : toms::CAMERA_TEXT::g_pszFloorLocked);
        if (m_vNotifications.empty() || m_vNotifications.back().first != l_strLine) m_oStory.f_PushNotification(l_strLine);
    });
    m_vBusSubs.push_back(toms::f_GlobalEventBus().f_Listen<toms::sEnemyDefeated>([this](const toms::sEnemyDefeated& l_oE) {
        m_oStory.f_MissionProgress(toms::mission::g_pszDefeat, l_oE.m_strEnemyId);
        m_oWork.f_NoteDefeat();
    }));
    m_vBusSubs.push_back(toms::f_GlobalEventBus().f_Listen<toms::sItemCollected>([this](const toms::sItemCollected& l_oE) {
        m_oStory.f_MissionProgress(toms::mission::g_pszCollect, l_oE.m_strItemId);
    }));
}

toms::eGameState cGame::f_CurrentState() const {
    using toms::eGameState;
    // Title phase (Boot): reported as MainMenu, with its Settings page mapping to
    // GameState::Settings — game_state.h's table already allows MainMenu <-> Settings.
    if (m_oTitle.f_IsOpen())
        return (m_oTitle.f_Page() == toms::eTitlePage::Settings) ? eGameState::Settings : eGameState::MainMenu;
    if (m_oCs.m_bActive) return eGameState::DirectBattle;
    if (m_oDlg.m_bInDialogue) return eGameState::Dialogue;
    if (m_oShop.m_bStoreOpen || m_oShop.m_bStoreUnlockDlg) return eGameState::Merchant;
    return eGameState::Explore;   // includes inventory-open, an overlay atop Explore
}
