// quick_names.h -- the names of a far weaker monster cut down on the map (battle.json "quickKill"; docs/gameplay/58_QUICK_KILL.md).
// An area's own small header (docs/project/17).
#pragma once

namespace toms::field {   // (with field_keys.h's)
inline constexpr const char g_pszQuickKill[] = "quickKill";   // battle.json: when it is asked, and the cut's times
inline constexpr const char g_pszQuickHits[] = "hits";        // this many normal hits at most beat them all
inline constexpr const char g_pszQuickHurt[] = "hurt";        // ...and a monster's hit takes at most this share of his HP
inline constexpr const char g_pszQuickCutMs[]  = "cutMs";     // the blade meets the monster this long after the yes
inline constexpr const char g_pszQuickGoneMs[] = "goneMs";    // ...and it is gone this long after that
}  // namespace toms::field
