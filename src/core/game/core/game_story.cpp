// game_story.cpp — narrative systems glue: dialogue nodes/choices/actions, missions,
// notifications and the game-state query. Split out of game.cpp 2026-09-13.
#include "text_keys.h"     // toms::<GROUP>_TEXT: every line of text by its key
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "game_internal.h"
#include "stair_links.h"   // toms::fillText
#include "story_actions.h"
#include "talk_system.h"

#include <functional>

using namespace toms::game_detail;




// The game's answers to talk_system's questions.
namespace {
class cGameTalkQuery : public toms::talk::cTalkQuery {
public:
    cGameTalkQuery(std::function<bool(const nlohmann::json&)> l_fnHolds, const toms::cRunStoryState& l_oRun, std::mt19937& l_oRng)
        : m_fnHolds(std::move(l_fnHolds)), m_oRun(l_oRun), m_oRng(l_oRng) {}
    bool f_Holds(const nlohmann::json& l_jC) const override { return m_fnHolds(l_jC); }
    bool f_EventStarted(const std::string& l_strId) const override { return m_oRun.f_EventStarted(l_strId); }
    bool f_EventFinished(const std::string& l_strId) const override { return m_oRun.f_EventFinished(l_strId); }
    int f_EventCount(const std::string& l_strId) const override { return m_oRun.f_EventCount(l_strId); }
    int f_Random(int l_iN) override { return l_iN <= 1 ? 0 : std::uniform_int_distribution<int>(0, l_iN - 1)(m_oRng); }
private:
    std::function<bool(const nlohmann::json&)> m_fnHolds;
    const toms::cRunStoryState& m_oRun;
    std::mt19937& m_oRng;
};
}  // namespace





// ---------- NPCs and their events (docs/gameplay/event_editor/08_NPC_DIALOGUE.md) ----------
















// Milestone 4: executes a dialogue choice's optional `action` verb. Kept as a small, explicit
// enum-style switch rather than a scripting hook, matching this project's existing preference
// (see docs/design/MAIN_BATTLE_SCENE_DESIGN.md §4.4's `talent` enum / dialogue's own `action.give`
// precedent in the design docs).
// ---- reward events (docs/gameplay/07 phase 6) ----





// ---- the start story: the weapon trial (docs/gameplay/07 phase 3) ----
























void cGame::f_WireMissionEvents() {
    // listen(), not subscribe(): the global bus outlives this Game (the editor restarts the game for every scenario),
    // so the handlers must go with it -- busSubs_ removes them when the Game is destroyed.
    m_vBusSubs.clear();   // loadAssets again on the same Game: never twice
    m_oWalkView.f_SetQuestTargetAsk([this](const std::string& l_strEnemy) { return m_oStory.f_QuestTarget(l_strEnemy); });   // the mini map's "!"
    m_vBusSubs.push_back(toms::f_GlobalEventBus().f_Listen<toms::sEnemyDefeated>([this](const toms::sEnemyDefeated& l_oE) {
        m_oStory.f_MissionProgress(toms::mission::g_pszDefeat, l_oE.m_strEnemyId);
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
