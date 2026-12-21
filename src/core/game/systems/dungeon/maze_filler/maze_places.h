// maze_places.h -- where things may stand on a maze (maze_filler.cpp): the tiles with plain ground all round, each with
// its steps from the start and its detour (how many steps longer the way up gets by going past it); and the locked
// treasure room, cut into the rock.
#pragma once

#include "maze_maker.h"

#include <utility>
#include <vector>

namespace toms {

struct sMazeRandom;

class cMazePlaces {
public:
    explicit cMazePlaces(const sMaze& l_oMaze);

    // One free place at random, taken with the tiles nearer than l_iApart to it. l_iOffWay: its detour, at least (when the
    // maze has none so far off: among the furthest off); l_iWithin: its detour, at most (-1: any); false: none left
    bool f_Take(sMazeRandom& l_oRnd, int l_iOffWay, int l_iWithin, int l_iFromStart, int l_iApart, int& l_iX, int& l_iY);
    // The tile l_iBefore steps before the way up on the shortest way to it (a boss's), taken; false: no plain ground there
    bool f_TakeBeforeUp(int l_iBefore, int& l_iX, int& l_iY);
    // The tiles near what was taken may be taken again, the tiles taken not
    void f_Fresh();

private:
    void f_Mark(int l_iX, int l_iY, int l_iApart);
    struct sPlace { int m_iX, m_iY, m_iSteps, m_iDetour, m_iToUp; bool m_bNear, m_bTaken, m_bHall; };   // m_bHall: in the boss's hall: his alone
    std::vector<sPlace> m_vPlaces;
};

struct sMazeVault {
    int m_iDoorX = -1, m_iDoorY = -1;                   // its door's tile, the only way in
    std::vector<std::pair<int, int>> m_vChests;         // where chests stand in it: along its back wall
};

// A room of 5 x 3 tiles cut into solid rock beside open ground, behind a door one tile wide: it never touches another way,
// so nothing but itself is behind the door. false: no rock wide enough (the maze is left as it was)
bool f_CutVault(sMaze& l_oMaze, sMazeRandom& l_oRnd, sMazeVault& l_oOut);

}  // namespace toms
