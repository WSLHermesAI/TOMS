// gauntlet_state.h -- a boss's fight as a sequence: its state (cGame::m_oGauntlet).
#pragma once

#include "battle_state.h"   // sEnemyInst
#include <vector>

namespace toms {

// ---- a boss's fight as a sequence (game_gauntlet.cpp, docs/gameplay/25): its guards one at a time, then the boss ----
struct sGauntlet {
    bool m_bOn = false;
    std::vector<sEnemyInst> m_vSteps;   // each fight's lead: the guards' rounds, then the boss (last)
    std::vector<std::vector<sEnemyInst>> m_vParties;   // ...and who fights beside it (a round of 2 or 4: docs/gameplay/27 §3.3)
    int m_iStep = 0;                   // the fight now
    bool m_bAdvance = false;           // a guard just beaten: on to the next fight (no result screen)
};

}  // namespace toms
