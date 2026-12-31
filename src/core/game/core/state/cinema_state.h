// cinema_state.h -- a story cinematic on the screen or not (docs/gameplay/48; systems/cinema/cinema_system.h): what the other systems ask.
// One of cGame's state groups (docs/project/14_GAME_NODES.md §8).
#pragma once

#include <string>

namespace toms {

struct sCinemaState {
    bool m_bOn = false;       // a scene plays: nobody walks, no news dialog, no HUD
    bool m_bFight = false;    // ...its fight is being fought: the battle has the screen and the keys
    bool f_Shows() const { return m_bOn && !m_bFight; }
};

struct sCinemaRun {           // what the game keeps of the one playing (game_cinema.cpp)
    bool m_bFightBegan = false, m_bWon = false;   // its fight: seen, and won once
    std::string m_strEnded;                       // seen to its end: this event is finished in the same frame
    std::string m_strShownFor;                    // the event it was just shown for: its action plays nothing again
};

struct sEndingScene { std::string m_strEnding, m_strScene; };   // an ending waiting: its cut scene ("": shown already), then its page

}  // namespace toms
