// arena_state.h -- the weapon test arena, the weapon trial, the training ground: fights in a row (cGame::m_oArena).
#pragma once

#include <string>
#include <vector>
#include <json.hpp>

namespace toms {

// The weapon test arena (scene "arena", toms_game --arena; docs/gameplay/07_GAMEPLAY_PLAN.md phase 0): fight after fight
// against the listed enemies in turn, full HP each time, no rewards and no story effects (no deaths counted).
struct sArena {
    bool m_bOn = false;
    std::vector<std::string> m_vEnemies;
    nlohmann::json m_jOverrides;     // "battle"'s hp / atk / def / atk_interval_ms, for every fight
    size_t m_nNext = 0;
    int m_iFights = 0, m_iWins = 0, m_iLosses = 0;
    bool m_bTrial = false;           // the start story's weapon trial (docs/gameplay/07 phase 3): one fight, then back to the master
    bool m_bTraining = false;        // the training ground (docs/gameplay/16 §5): fightsMax fights, EXP and weapon wins x2
    int m_iFightsMax = 0, m_iHpBefore = 0, m_iExpGained = 0, m_iWeaponExpGained = 0;
    int m_iTutorialStep = -1, m_iTutorialCount = 0;   // the new game's tutorial: this fight's step (-1: none)
    int m_iTutorialPopMs = 0;        // how long since its box popped up
};

}  // namespace toms
