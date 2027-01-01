// dodge_names.h -- the names of the dodge games (docs/gameplay/57; data/boss_ultimates.json "dodge"). Small headers by area: docs/project/17.
#pragma once

namespace toms::field {
inline constexpr const char g_pszDodgeRules[] = "dodgeRules";
inline constexpr const char g_pszDodgeTaps[] = "taps";
inline constexpr const char g_pszRunSpeed[] = "runSpeed";       // metres a second, from rock to rock
inline constexpr const char g_pszCover[] = "cover";             // metres to each side of a rock's middle that it shelters
inline constexpr const char g_pszFailShare[] = "failShare";     // the damage left when the game was nearly done
}  // namespace toms::field
namespace toms::dodge_kind {
inline constexpr const char g_pszMash[] = "mash";   // tap fast: a shield fills
inline constexpr const char g_pszDraw[] = "draw";   // trace the signs
inline constexpr const char g_pszHide[] = "hide";   // run behind a rock before each wave
}  // namespace toms::dodge_kind
namespace toms::battle_event {
inline constexpr const char g_pszDodgeGame[] = "dodgeGame";         // it began: its kind
inline constexpr const char g_pszDodgeGameEnd[] = "dodgeGameEnd";   // the share of the damage that is left, in percent
inline constexpr const char g_pszDodgeWave[] = "dodgeWave";         // a wave came: 1 it hit him, 0 a rock took it
}  // namespace toms::battle_event
namespace toms::dodge_actor {   // actors3d.json
inline constexpr const char* const g_arrRocks[] = {"prop_cover_rock_a", "prop_cover_rock_b", "prop_cover_rock_c"};
}  // namespace toms::dodge_actor
namespace toms::ui {   // battle.rcss .tp.<...>
inline constexpr const char g_pszDodgeText[] = "dtext";
inline constexpr const char g_pszDodgeCount[] = "dcount";
inline constexpr const char g_pszDodgeNumber[] = "dnum";
inline constexpr const char g_pszDodgeNumberNext[] = "dnum next";
inline constexpr const char g_pszDodgeNumberDone[] = "dnum done";
inline constexpr const char g_pszDodgeLineDone[] = "dline";
inline constexpr const char g_pszDodgeHand[] = "ghost";
}  // namespace toms::ui
