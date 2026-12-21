// maze_visit.h -- the run as it was when the hero went into the debug page's test maze (docs/gameplay/38 §8b;
// cGame::m_spMazeVisit): put back when he leaves, so nothing won, lost or spent in there stays.
#pragma once

#include "save_system.h"
#include "tower_state.h"

#include <string>

namespace toms {

struct sMazeVisit {
    std::string m_strFloor;         // the floor he came from, and his tile there
    int m_iX = 0, m_iY = 0;
    sRunSaveData m_oRun;
    sMetaSaveData m_oMeta;
    sTowerState m_oTower;           // the climb, the stamina
};

}  // namespace toms
