// game_tower.cpp -- the tower in climbs (the owner, 2026-11-28; docs/gameplay/27_ATTACK_MOMENT_AND_TOWER_RUN.md §3, §6).
//
// After the title comes the main screen: the hero, the money, the stamina, the tower of the story's chapters. "Challenge
// the tower" picks a story, then a chapter; a climb starts on the chapter's first floor with full HP. Every fight costs
// stamina (perFight); a point comes back every everySec of real time, also while the game is closed (stamina.json in the
// save folder: the points now and the next point's time; no timer when full). A climb ends:
//   - cleared: the stairs up from the chapter's last floor (its boss beaten): the tally, the rank's crystals (and a
//     challenge's), the chapter marked cleared (the next one opens), back to the main screen;
//   - a death: half the gold and crystals found in this climb are lost; the tally, then continue (the chapter's first
//     floor again, full HP) or the main screen.
// The shop is outside: no store while climbing. A challenge chapter climbs a story chapter's floors with stronger monsters.
// A chapter picked asks "challenge it?" first; the menu's "give up" ends a climb at any time, all found kept (the tally
// says so); the smith's panel raises the weapons whose EXP is enough (docs/gameplay/30_WEAPON_UPGRADES.md).
#include "text_keys.h"     // toms::<GROUP>_TEXT: every line of text by its key
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_names.h"    // toms::tower_state, toms::key_prefix, ... (no hard-coded name)
#include "ui_names.h"      // toms::ui: the main screen's events
#include "res_keys.h"      // toms::key, toms::pattern
#include "actor_cast.h"
#include "game_internal.h"
#include "game_ui_system.h"
#include "overlays.h"

#include <chrono>
#include <ctime>
#include <fstream>

using namespace toms::game_detail;

// By the floor he is on; the town and the main screen are the first story's (docs/gameplay/49 Q318, §6.4)
void cGame::f_SetUpCastStory() {
    m_oCast.f_SetStory([this] {
        const toms::sTowerStory* l_pSt = nullptr;
        return !m_oOverlays.f_MainOpen() && toms::f_ChapterOfFloor(m_oData.m_oTowerRules, m_oSt.m_strId, &l_pSt) && l_pSt ? l_pSt->m_strId : std::string();
    });
    m_oCast.f_SetFriend([this] { return toms::f_FriendOnFloor(m_oData.m_oTowerRules, m_oSt.m_strId, [this](const std::string& l_strFlag) { return m_oRun.f_Flag(l_strFlag); }); });
}

// ---- the main screen ----

void cGame::f_OpenMainScreen() {
    if (m_oDlg.m_bInDialogue) m_oDlg.m_bInDialogue = false;
    if (m_oMenuState.m_bInGameMenuOpen) m_oUi.f_ClosePlayerMenu();
    m_oShop.m_bStoreOpen = false;
    m_oNodes.f_Switch(m_oMain);   // the floor's stage (and a battle) closed
    m_oMain.f_Reset();            // its panels start closed
}

void cGame::f_CloseMainScreen() { m_oNodes.f_Close(m_oMain); }

// ---- the main screen as a node (docs/project/14_GAME_NODES.md) ----

void cGame::f_SetUpNodes() {
    m_oNodes.f_SetOnRelease([this] { if (m_upRes) m_upRes->f_ReleaseUnused(); });   // what no node holds any more
    m_oMain.f_SetOnAction([this](const toms::sMainAction& l_oA) { m_oUi.f_OnMainAction(l_oA); });
    m_oNodes.f_Open(m_oNodes.f_Root());
}

// Title, stage and battle are named in the tree; until their code moves into their nodes they follow the game's state.
void cGame::f_SyncNodes() {
    const bool l_bTitle = m_oTitle.f_IsOpen();
    if (l_bTitle != m_oTitleNode.f_Active()) { if (l_bTitle) m_oNodes.f_Open(m_oTitleNode); else m_oNodes.f_Close(m_oTitleNode); }
    const bool l_bStage = !l_bTitle && !m_oOverlays.f_MainOpen() && !m_oSt.m_strId.empty();
    const bool l_bBattle = l_bStage && m_oCs.m_bActive;
    if (l_bBattle && !m_oBattle.f_Active()) m_oNodes.f_Open(m_oBattle);
    else if (!l_bBattle && m_oBattle.f_Active()) m_oNodes.f_Close(m_oBattle);
    if (l_bStage && !m_oStage.f_Active()) m_oNodes.f_Open(m_oStage);
    else if (!l_bStage && m_oStage.f_Active()) m_oNodes.f_Close(m_oStage);
}
