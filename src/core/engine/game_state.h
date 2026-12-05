// game_state.h — the master Game State Machine.
// See docs/architecture/GAME_LOGIC_AND_RENDERING_ARCHITECTURE.md §4 and
// docs/architecture/IMPLEMENTATION_ROADMAP.md Milestone 1. Names every screen/mode the game can be in and
// the legal transitions between them. Pure data + validation; owns no gameplay state itself —
// Game::currentState() (src/game/game.cpp) derives the *current* GameState from the game's real
// flags for observability, but does not yet route control flow through tryTransition() for the
// states that have no real screen behind them yet (StageSelect, Paused, etc. — later milestones).
#pragma once
#include <utility>
#include <vector>

namespace toms {

enum class eGameState {
    Boot = 0,
    MainMenu,
    Settings,
    StageSelect,
    StageLoading,
    Explore,
    EncounterResolve,
    DirectBattle,
    Dialogue,
    Merchant,
    Paused,
    StageComplete,
    Ending,
    Credits,
    Count   // sentinel — not a real state; used to size iteration in tests
};

inline const char* f_ToString(eGameState l_eS) {
    switch (l_eS) {
        case eGameState::Boot:             return "Boot";
        case eGameState::MainMenu:         return "MainMenu";
        case eGameState::Settings:         return "Settings";
        case eGameState::StageSelect:      return "StageSelect";
        case eGameState::StageLoading:     return "StageLoading";
        case eGameState::Explore:          return "Explore";
        case eGameState::EncounterResolve: return "EncounterResolve";
        case eGameState::DirectBattle:     return "DirectBattle";
        case eGameState::Dialogue:         return "Dialogue";
        case eGameState::Merchant:         return "Merchant";
        case eGameState::Paused:           return "Paused";
        case eGameState::StageComplete:    return "StageComplete";
        case eGameState::Ending:           return "Ending";
        case eGameState::Credits:          return "Credits";
        default:                          return "?";
    }
}

// The legal transition table, matching the flow diagram in
// docs/architecture/GAME_LOGIC_AND_RENDERING_ARCHITECTURE.md §4.2. Every state appears at least once as a
// "from" (no dead ends) and every state is reachable from Boot (no unreachable states) —
// both invariants are asserted by state_machine_test rather than just assumed here.
inline const std::vector<std::pair<eGameState, eGameState>>& f_TransitionTable() {
    static const std::vector<std::pair<eGameState, eGameState>> l_vTable = {
        {eGameState::Boot,             eGameState::MainMenu},

        {eGameState::MainMenu,         eGameState::StageSelect},
        {eGameState::MainMenu,         eGameState::Settings},

        {eGameState::Settings,         eGameState::MainMenu},

        {eGameState::StageSelect,      eGameState::StageLoading},

        {eGameState::StageLoading,     eGameState::Explore},

        {eGameState::Explore,          eGameState::EncounterResolve},
        {eGameState::Explore,          eGameState::Merchant},
        {eGameState::Explore,          eGameState::Paused},
        {eGameState::Explore,          eGameState::StageComplete},

        {eGameState::EncounterResolve, eGameState::DirectBattle},
        {eGameState::EncounterResolve, eGameState::Dialogue},
        {eGameState::EncounterResolve, eGameState::Merchant},

        {eGameState::DirectBattle,     eGameState::Explore},

        {eGameState::Dialogue,         eGameState::DirectBattle},
        {eGameState::Dialogue,         eGameState::Explore},

        {eGameState::Merchant,         eGameState::Explore},

        {eGameState::Paused,           eGameState::Explore},
        {eGameState::Paused,           eGameState::MainMenu},

        {eGameState::StageComplete,    eGameState::StageSelect},
        {eGameState::StageComplete,    eGameState::Ending},

        {eGameState::Ending,           eGameState::Credits},

        {eGameState::Credits,          eGameState::MainMenu},
    };
    return l_vTable;
}

inline bool f_IsLegalTransition(eGameState l_eFrom, eGameState l_eTo) {
    for (auto& l_pairE : f_TransitionTable())
        if (l_pairE.first == l_eFrom && l_pairE.second == l_eTo) return true;
    return false;
}

// Owns the current state plus a bounded history (useful for a future debug overlay, Milestone 2).
class cGameStateMachine {
public:
    explicit cGameStateMachine(eGameState l_eInitial = eGameState::Boot) : m_eCurrent(l_eInitial) {
        m_vHistory.push_back(l_eInitial);
    }
    eGameState f_Current() const { return m_eCurrent; }
    const std::vector<eGameState>& f_History() const { return m_vHistory; }

    // Applies the transition if (and only if) it's legal; returns whether it happened.
    // On rejection, current()/history() are left completely unchanged.
    bool f_TryTransition(eGameState l_eTo) {
        if (!f_IsLegalTransition(m_eCurrent, l_eTo)) return false;
        m_eCurrent = l_eTo;
        m_vHistory.push_back(l_eTo);
        if (m_vHistory.size() > 256) m_vHistory.erase(m_vHistory.begin());
        return true;
    }

private:
    eGameState m_eCurrent;
    std::vector<eGameState> m_vHistory;
};

} // namespace toms
