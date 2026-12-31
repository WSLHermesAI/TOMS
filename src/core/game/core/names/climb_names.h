// climb_names.h -- the names of where a climb starts (docs/gameplay/27 §3.6) and of the hero's voice in a fight (docs/gameplay/42 §9.3).
// An area's own small header (docs/project/17_BUILD_SPEED.md).
#pragma once

namespace toms {

namespace field {   // (with field_keys.h's)
inline constexpr const char g_pszStartHigh[]  = "startHigh";     // tower_run.json: { "quest", "hint" }: a climb may start at the highest floor reached; a scenario's "climb", "expect"
inline constexpr const char g_pszHint[]       = "hint";
inline constexpr const char g_pszAttackCry[]  = "attack";        // ... { voice: [sound keys] }: his shouts with an attack
inline constexpr const char g_pszCryVolume[]  = "attackVolume";
}  // namespace field

namespace key_prefix {
inline constexpr const char g_pszBestFloor[] = "tower.best.";    // a run variable, + a chapter: the highest of its floors reached (1: the first)
}  // namespace key_prefix

namespace battle_event {
inline constexpr const char g_pszAttackCry[]   = "attackCry";    // the hero shouted with his attack
inline constexpr const char g_pszResultPiece[] = "resultMusic";  // the short piece at the end of a fight was played
}  // namespace battle_event

}  // namespace toms
