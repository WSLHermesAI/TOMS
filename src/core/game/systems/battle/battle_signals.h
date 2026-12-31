// battle_signals.h -- the battle's signals on the game's bus (battle_system.h, game_events.h).
// Apart from its class, so a file that only sends or answers a signal does not read the whole system.
#pragma once

#include <string>
#include <vector>

namespace toms {

// The battle's signals on the game's bus (game_events.h): what a fight asks of the other systems; the game answers each.
struct sFilesNeeded { std::vector<std::string> m_vParts; bool m_bBattle = false; };   // the web: wait for these files first
struct sFightSoon { std::string m_strMonster; };                                       // this one will be fought shortly (after a talk): get its files
struct sArenaFightOver { bool m_bWon = false; bool* m_pTaken = nullptr; };          // the test arena: true = it takes the fight's end
struct sArenaNextAsked {};                                                         // the test arena's next fight
struct sClimbFightOver { bool m_bWon = false; };                                   // a climb counts the fight (docs/gameplay/27 §3.1)
struct sClimbDied {};                                                              // a climb's hero fell: its tally
struct sEndingAsked { std::string m_strEnding; };                                  // an ending starts
struct sFloorAsked { std::string m_strFloor; bool m_bFromBelow = false; };                             // load this floor (fresh)
struct sPlayerMenuCloseAsked {};                                                   // the player menu closes

}  // namespace toms
