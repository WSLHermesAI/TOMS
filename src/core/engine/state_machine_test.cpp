// state_machine_test.cpp — headless verification of the Game State Machine (Milestone 1).
// Exits 0 on success, 1 on any CHECK failure. Run: ./state_machine_test
#include "game_state.h"
#include <cstdio>
#include <queue>
#include <set>

using namespace toms;

static int g_iFail = 0;
#define CHECK(cond, msg) do { if(!(cond)){ printf("FAIL: %s\n", msg); g_iFail++; } } while(0)

int main() {
    // 1. No dead ends: every real state has at least one outgoing transition.
    bool l_bNoDeadEnds = true;
    for (int l_iI = 0; l_iI < (int)eGameState::Count; l_iI++) {
        eGameState l_eS = (eGameState)l_iI;
        bool l_bHasOut = false;
        for (auto& l_pairE : f_TransitionTable()) if (l_pairE.first == l_eS) { l_bHasOut = true; break; }
        if (!l_bHasOut) { printf("  (dead end: %s has no outgoing transition)\n", f_ToString(l_eS)); l_bNoDeadEnds = false; }
    }
    CHECK(l_bNoDeadEnds, "every state has >=1 outgoing transition (no dead ends)");

    // 2. No unreachable states: BFS from Boot must visit every state.
    std::set<eGameState> l_setVisited;
    std::queue<eGameState> l_oQ;
    l_oQ.push(eGameState::Boot);
    l_setVisited.insert(eGameState::Boot);
    while (!l_oQ.empty()) {
        eGameState l_eCur = l_oQ.front(); l_oQ.pop();
        for (auto& l_pairE : f_TransitionTable())
            if (l_pairE.first == l_eCur && !l_setVisited.count(l_pairE.second)) { l_setVisited.insert(l_pairE.second); l_oQ.push(l_pairE.second); }
    }
    bool l_bAllReachable = true;
    for (int l_iI = 0; l_iI < (int)eGameState::Count; l_iI++) {
        eGameState l_eS = (eGameState)l_iI;
        if (!l_setVisited.count(l_eS)) { printf("  (unreachable from Boot: %s)\n", f_ToString(l_eS)); l_bAllReachable = false; }
    }
    CHECK(l_bAllReachable, "every state is reachable from Boot");

    // 3. GameStateMachine follows the legal path and rejects illegal jumps.
    cGameStateMachine l_oGsm;
    CHECK(l_oGsm.f_Current() == eGameState::Boot, "initial state is Boot");
    CHECK(l_oGsm.f_TryTransition(eGameState::MainMenu), "Boot -> MainMenu is legal");

    CHECK(!l_oGsm.f_TryTransition(eGameState::DirectBattle), "MainMenu -> DirectBattle is illegal, rejected");
    CHECK(l_oGsm.f_Current() == eGameState::MainMenu, "state unchanged after a rejected transition");

    CHECK(l_oGsm.f_TryTransition(eGameState::StageSelect), "MainMenu -> StageSelect is legal");
    CHECK(l_oGsm.f_TryTransition(eGameState::StageLoading), "StageSelect -> StageLoading is legal");
    CHECK(l_oGsm.f_TryTransition(eGameState::Explore), "StageLoading -> Explore is legal");
    CHECK(l_oGsm.f_Current() == eGameState::Explore, "current state is now Explore");

    // 4. History grows only on accepted transitions.
    size_t l_nHistBefore = l_oGsm.f_History().size();
    CHECK(!l_oGsm.f_TryTransition(eGameState::Ending), "Explore -> Ending is illegal, rejected");
    CHECK(l_oGsm.f_History().size() == l_nHistBefore, "history unchanged after a rejected transition");
    CHECK(l_oGsm.f_TryTransition(eGameState::EncounterResolve), "Explore -> EncounterResolve is legal");
    CHECK(l_oGsm.f_History().size() == l_nHistBefore + 1, "history grows by 1 after an accepted transition");

    // 5. A full lap: MainMenu -> ... -> StageComplete -> Ending -> Credits -> MainMenu.
    cGameStateMachine l_oLap;
    bool l_bLapOk = l_oLap.f_TryTransition(eGameState::MainMenu)
              && l_oLap.f_TryTransition(eGameState::StageSelect)
              && l_oLap.f_TryTransition(eGameState::StageLoading)
              && l_oLap.f_TryTransition(eGameState::Explore)
              && l_oLap.f_TryTransition(eGameState::StageComplete)
              && l_oLap.f_TryTransition(eGameState::Ending)
              && l_oLap.f_TryTransition(eGameState::Credits)
              && l_oLap.f_TryTransition(eGameState::MainMenu);
    CHECK(l_bLapOk, "full Boot->...->Ending->Credits->MainMenu lap completes");
    CHECK(l_oLap.f_Current() == eGameState::MainMenu, "lap ends back at MainMenu");

    if (g_iFail == 0) { printf("state_machine_test: ALL PASS (7 checks)\n"); return 0; }
    printf("state_machine_test: %d CHECK(s) FAILED\n", g_iFail);
    return 1;
}
