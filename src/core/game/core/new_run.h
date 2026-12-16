// new_run.h -- the hero a new game starts with. A new game and a rebirth both need it: a rebirth gives a halved bonus over
// these numbers.
#pragma once

namespace toms {

inline constexpr int g_iStartAtk = 12, g_iStartDef = 4, g_iStartHp = 120;
// The weapon owned and worn at the start: the bow (the owner, 2026-10-22). In battle the hero is drawn as the archer with it
// (its "battleAnim" in data/items.json).
inline constexpr const char* g_pszStartWeapon = "bow";

}  // namespace toms
