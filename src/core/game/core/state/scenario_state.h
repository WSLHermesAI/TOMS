// scenario_state.h -- a test scenario (docs/gameplay/08_TEST_SCENARIOS.md, game_scenario.cpp): what was asked for,
// checked by scenarioCheck, and the overrides it sets on the battle and the view (cGame::m_oScenario).
// One of cGame's state groups (docs/project/14_GAME_NODES.md §8).
#pragma once

#include <string>
#include <vector>
#include <json.hpp>

namespace toms {

// "acts": "main_smith@5,main_pick:0@10": a UI event (its name, its number) on that frame (docs/gameplay/30 §6)
struct sScenarioAct { std::string m_strName; int m_iArg = 0, m_iFrame = 0; };

struct sScenarioState {
    std::string m_strScenarioName, m_strScenarioScene;
    nlohmann::json m_jScenarioExpect;
    int m_iScenarioTestFrames = 0;
    std::string m_strScenarioTestKeys;
    std::string m_strScenarioTestClicks;
    std::string m_strScenarioTestDrags;
    std::vector<sScenarioAct> m_vScenarioActs;
    int m_iScenarioFrame = 0;
    // what a scenario sets over the player's choices and the data
    std::string m_strUltimateOverride;       // a scenario's battle "ultimate": a move id instead of the weapon's
    float m_fScenarioViewScale = 0.0f;       // a scenario's "viewScale" (1 unless it says); 0: the setting
    float m_fScenarioBattleSpeed = 0.0f;     // a scenario's battle "speed" (a test keeps 1 whatever the player chose); 0: the setting
    std::string m_strPlayOverride;           // a scenario's battle "play" ("" = the weapon's; scenarios: "track" unless set)
    std::string m_strCommand;                // a scenario's battle "command": what it picks in the command menu each turn ("": the test's input does)
    std::string m_strPlace;                  // a scenario's "battle" "place": the fight's 3D place, whatever the floor and the boss
    std::string m_strPaceOverride;           // setBattlePace / a scenario's "pace" ("" = the weapon's or the file's)
};

}  // namespace toms
