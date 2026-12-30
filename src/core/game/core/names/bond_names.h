// bond_names.h -- the names of the villagers' affinity (docs/gameplay/51_TOWN_BONDS.md; systems/town/town_bonds.h). An area's own small
// header (docs/project/17_BUILD_SPEED.md).
#pragma once

namespace toms {

namespace field {   // data/town_bonds.json, and town_work.json's quests (with field_keys.h's; "friend" is in tower_names.h)
inline constexpr const char g_pszAffinity[]      = "affinity";       // ... by how much
inline constexpr const char g_pszBondSteps[]     = "bondSteps";      // the affinity at which a scene and a reward come
inline constexpr const char g_pszErrandPoints[]  = "errandPoints";
inline constexpr const char g_pszRequestPoints[] = "requestPoints";
inline constexpr const char g_pszErrands[]       = "errands";
inline constexpr const char g_pszRewards[]       = "rewards";        // one a step: a dialogue's actions
inline constexpr const char g_pszSpots[]         = "spots";          // a scene in the town: where; the first that stands ("people", "until")
}  // namespace field

namespace key_prefix {
inline constexpr const char g_pszErrandQuest[] = "errand.";          // + a villager + "." + which of theirs: that errand's quest id
inline constexpr const char g_pszErrandsDone[] = "town.errands.";    // a run variable, + a villager: errands done for them
inline constexpr const char g_pszBondSeen[]    = "town.bond.";       // a run flag, + a villager + "." + the step: its reward was given
inline constexpr const char g_pszBondScene[]   = "bonds/";           // a scene's file, + the villager + "_" + the step
}  // namespace key_prefix

namespace cinema_word { inline constexpr const char g_pszTown[] = "town"; }   // a scene's "place": the 3D town itself

namespace ui { inline constexpr const char g_pszBar[] = "bar"; }     // work.rows: how full the affinity bar is ("": no bar)

namespace work_card { inline constexpr const char g_pszWho[] = "who_"; }   // + a villager: their picture (work.rcss)

}  // namespace toms
