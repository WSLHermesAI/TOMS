// hero_names.h -- the names of the hero's attributes and what they do (docs/gameplay/03_PLAYER_MENU.md §3b;
// systems/hero/attribute_guide.h). An area's own small header (docs/project/17_BUILD_SPEED.md).
#pragma once

namespace toms {

namespace field {   // stats.json "guide" (with field_keys.h's)
inline constexpr const char g_pszGuide[] = "guide";
inline constexpr const char g_pszWeaponAtk[] = "weaponAtk";   // stats.json: which attributes a weapon's ATK comes from
inline constexpr const char g_pszHide[]  = "hide";     // effects not shown
}  // namespace field

namespace attr_use {
inline constexpr const char g_pszAll[] = "all";        // any weapon without a line of its own
}  // namespace attr_use

namespace stat_effect {   // (with game_names.h's)
inline constexpr const char g_pszCritChance[] = "critChance";   // DEX: % more critical hits (battle.json critPerDex)
inline constexpr const char g_pszGoldGain[]   = "goldGain";
inline constexpr const char g_pszSkillPower[] = "skillPower";
}  // namespace stat_effect

namespace ui {   // player.rml (with ui_names.h's)
inline constexpr const char g_pszAttrUse[]     = "attr_use";       // the marked attribute, for the weapon in his hand
inline constexpr const char g_pszAttrUseRank[] = "attr_use_rank";
inline constexpr const char g_pszAttrsTitle[]  = "attrs_title";    // a weapon's details
}  // namespace ui

}  // namespace toms
