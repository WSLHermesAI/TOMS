// tower_state.h -- the tower in climbs (docs/gameplay/27 §3, §6; game_tower.cpp): the stamina, the climb under way,
// its tally, the drops (cGame::m_oTower). The rules and the chapters are content (sGameContent).
// One of cGame's state groups (docs/project/14_GAME_NODES.md §8).
#pragma once

#include "tower_run.h"   // toms::sStaminaClock, sClimbStats

#include <random>
#include <set>
#include <string>
#include <vector>

namespace toms {

struct sClimb {
    bool m_bOn = false;
    std::string m_strChapter;
    std::vector<std::string> m_vFloors;
    bool m_bChallenge = false;
    float m_fHpX = 1.0f, m_fAtkX = 1.0f, m_fGoldX = 1.0f, m_fDefX = 1.0f, m_fExpX = 1.0f;
    int m_iMonsterLv = 0;                                           // a chapter with a level: its monsters' for this climb (docs/gameplay/49 §6.2)
    int m_iGold0 = 0, m_iCrystals0 = 0;                             // what the hero had at its start
    int m_iMonsters = 0, m_iBestCombo = 0, m_iPerfects = 0, m_iDamage = 0;
    long long m_llStart = 0;
    bool m_bHigh = false;                                           // it started at the highest floor reached: again there after a death (climb_start.h)
    std::set<std::string> m_setFloors;
};

struct sTally {
    bool m_bOpen = false, m_bCleared = false, m_bGaveUp = false;   // gave up: from the menu (docs/gameplay/30 §5)
    sClimbStats m_oStats;
    int m_iScore = 0;
    std::string m_strRank;
    int m_iGold = 0, m_iCrystals = 0, m_iLostGold = 0, m_iLostCrystals = 0, m_iBonus = 0;
};

struct sTowerState {
    sStaminaClock m_oStamina;
    int m_iStaminaLookMs = 0;
    sClimb m_oClimb;
    sTally m_oTally;
    bool m_bNoStamina = false;
    bool m_bDeveloper = false;                    // a developer's run: a story marked "developerOpen" is open (docs/gameplay/49 Q313)
    std::mt19937 m_oDropRng{20261202u};           // monster drops (fixed seed: scripted runs repeat)
};

}  // namespace toms
