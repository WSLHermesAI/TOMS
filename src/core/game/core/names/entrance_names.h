// entrance_names.h -- the names of a boss's arrival (battle.json feelFx "bossIntro" "entrances"; docs/gameplay/42 section 7) and of a
// monster attack's prompt (battle.json "attackMoment"; docs/gameplay/27 section 2). An area's own small header (docs/project/17).
#pragma once

namespace toms {

namespace field {   // (with field_keys.h's)
inline constexpr const char g_pszStartFx[]      = "startFx";        // an entrance: on its mark, lying on the ground, as it starts to come
inline constexpr const char g_pszFlatFx[]       = "flatFx";         // ...lying on the ground as it lands
inline constexpr const char g_pszPromptSound[]  = "promptSound";    // attackMoment: heard whenever something has to be dodged or guarded
inline constexpr const char g_pszNextAnswerMs[] = "nextAnswerMs";   // attackMoment: an attack of several hits: the time for each after the first
inline constexpr const char g_pszNextResultMs[] = "nextResultMs";   // ...and how long a result shows while more hits are to come
}  // namespace field

}  // namespace toms
