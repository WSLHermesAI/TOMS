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
    int m_iGold = 0;                   // the guards' gold and EXP so far: paid once, with the boss's, when the boss falls
    // packs of a maze that came to the fight (docs/gameplay/38 §4b): no boss among them, each stands on the map
    bool m_bPacks = false;
    std::vector<std::string> m_vBeaten;   // the ones beaten (their save keys): back again when the sequence is lost
    std::vector<std::string> m_vDrops;    // what they dropped: given with the pay
    int m_iExp = 0;                    // (a lost sequence pays nothing)

    bool f_MoreToCome() const { return m_bOn && m_iStep + 1 < (int)m_vSteps.size(); }   // this fight is not its last
};

}  // namespace toms
