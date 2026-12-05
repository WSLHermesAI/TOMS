// story_controller.h — main-story beat progression + story flags, operating directly on
// MetaSaveData (src/game/save_system.h) rather than a parallel struct. MetaSaveData is already
// the single source of truth for this data (see docs/architecture/IMPLEMENTATION_ROADMAP.md Milestone 3,
// which deliberately folds the "Story Controller" into it instead of duplicating state).
// See docs/architecture/GAME_LOGIC_AND_RENDERING_ARCHITECTURE.md §7.
#pragma once
#include "save_system.h"

namespace toms {

inline void f_SetStoryFlag(sMetaSaveData& l_oMeta, const std::string& l_strFlag) { l_oMeta.m_setStoryFlags.insert(l_strFlag); }
inline bool f_HasStoryFlag(const sMetaSaveData& l_oMeta, const std::string& l_strFlag) {
    return l_oMeta.m_setStoryFlags.count(l_strFlag) != 0;
}

// Monotonic: never regresses currentBeat, even if called with a smaller beat (e.g. replaying an
// earlier floor from a future Stage Select hub shouldn't roll story progress backwards).
inline void f_AdvanceStoryBeat(sMetaSaveData& l_oMeta, int l_iBeat) {
    if (l_iBeat > l_oMeta.m_iCurrentBeat) l_oMeta.m_iCurrentBeat = l_iBeat;
}

} // namespace toms
