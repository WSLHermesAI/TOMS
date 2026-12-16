// mini_game_state.h -- an open reward event (cGame::m_oMiniGame; mini_game.h).
#pragma once

#include "combo_play.h"   // toms::cComboPlay
#include <string>

namespace toms {

struct sMiniGameState {
    bool m_bOpen = false;
    std::string m_strId;
    int m_iPhase = 0;              // 0: the text, waiting to start; 1: playing; 2: the result
    toms::cComboPlay m_oPlay;
    int m_iReward = 0;
};

}  // namespace toms
