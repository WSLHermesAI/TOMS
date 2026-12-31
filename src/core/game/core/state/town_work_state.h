// town_work_state.h -- the town's board or one of its jobs on the screen (docs/gameplay/50_TOWN_WORK.md; systems/town/town_work.h):
// what the other systems ask. One of cGame's state groups (docs/project/14_GAME_NODES.md §8).
#pragma once

namespace toms {

enum class eWorkPage { None = 0, Board = 1, Play = 2, Result = 3 };   // sUiWork::m_iPage

struct sTownWorkState {
    eWorkPage m_ePage = eWorkPage::None;
    int m_iNewsMs = 0;   // to the next look for news (cGame::f_StepTownNews)
    bool f_On() const { return m_ePage != eWorkPage::None; }
};

struct sBondRun {   // a villager's step (town_bonds.h) whose scene plays now, its reward to come; game_bonds.cpp
    int m_iWho = -1, m_iStep = -1;
    int m_iLookMs = 0;   // to the next look for one
};

}  // namespace toms
