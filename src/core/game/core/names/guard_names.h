// guard_names.h -- the names of the Defend command's lasting guard (docs/gameplay/41 §3) and of the marks on a monster's card.
// An area's own small header (docs/project/17_BUILD_SPEED.md).
#pragma once

namespace toms {

namespace field {   // (with field_keys.h's)
inline constexpr const char g_pszMaxSeconds[]    = "maxSeconds";     // battle.json "commands" "defend": a guard never lasts longer
inline constexpr const char g_pszDefendSeconds[] = "defendSeconds";  // items.json, a weapon, an armor or a talent: seconds more
inline constexpr const char g_pszSlowFromMs[]    = "slowFromMs";     // battle.json "commands": an attack interval from this is "slow but heavy"
inline constexpr const char g_pszLowPer[]        = "lowPer";         // magic.json "intGuard": INT below "from": this much more, a point
inline constexpr const char g_pszDefendAt[]      = "defendAt";       // an auto-play profile: Defend when a hit would take this share of his HP
}  // namespace field

namespace ui {
inline constexpr const char g_pszDefendText[] = "defend_text";
inline constexpr const char g_pszDefendPct[]  = "defend_pct";
inline constexpr const char g_pszTraits[]     = "traits";            // a monster's card: "slow, heavy blows", "fears magic"
}  // namespace ui

}  // namespace toms
