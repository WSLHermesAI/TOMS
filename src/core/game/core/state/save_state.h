// save_state.h -- the run's save: the slot in use, the play time, the autosave (cGame::m_oSave; docs/gameplay/05).
// One of cGame's state groups (docs/project/14_GAME_NODES.md §8).
#pragma once

namespace toms {

struct sSaveState {
    int m_iActiveSlot = 0;          // 0 = none chosen yet; set by newGame()/continueFromSlot()
    bool m_bSlotReadOnly = false;   // the active slot holds a newer game's save: played, never written (docs/gameplay/05)
    int m_iPlayTimeSec = 0;         // this run's accumulated play time (shown in the Continue list)
    int m_iPlayTimeMs = 0;          // the part of a second not counted in it yet
    bool m_bSaveDirty = false;      // progress changed since the last slot write
    bool m_bTestVisit = false;      // on a test maze: leaving puts the run back (maze_visit.h); false once another run is loaded or begun
    int m_iSaveFlushMs = 0;         // countdown used to throttle autosave (see update())
};

}  // namespace toms
