// trait_names.h -- the names of the monsters' specials (docs/gameplay/34 §2.5): enemies.json "traits", battle.json "traits".
// An area's own small header (docs/project/17_BUILD_SPEED.md).
#pragma once

namespace toms {

namespace foe_trait {   // enemies.json "traits": ["thorns"]; battle.json "traits" has each one's numbers under the same name
inline constexpr const char g_pszThorns[] = "thorns";   // a close weapon's attack hurts the hero too
inline constexpr const char g_pszRegen[]  = "regen";    // it heals after each of its turns, unless poisoned
inline constexpr const char g_pszRage[]   = "rage";     // badly hurt, it hits harder
inline constexpr const char g_pszShell[]  = "shell";    // weapons do little until its shell cracks
inline constexpr const char g_pszDrain[]  = "drain";    // it heals by the damage it does
}  // namespace foe_trait

namespace weapon_kind {   // weapon_play.json "kind"; enemies.json "weaponResist": {"melee": 0.5}
inline constexpr const char g_pszMelee[]  = "melee";
inline constexpr const char g_pszRanged[] = "ranged";   // the bows
inline constexpr const char g_pszMagic[]  = "magic";    // the staff and the wand (not the spells: those go by element)
}  // namespace weapon_kind

namespace field {   // (with field_keys.h's)
inline constexpr const char g_pszTraits[] = "traits";
inline constexpr const char g_pszShare[]  = "share";    // thorns, regen, drain: of its blow, its HP, the damage done
inline constexpr const char g_pszWeaponResist[] = "weaponResist";
inline constexpr const char g_pszWeaponKind[]   = "kind";
}  // namespace field

namespace battle_event {
inline constexpr const char g_pszTrait[] = "trait";     // a monster's special did something: its name, the amount
inline constexpr const char g_pszWeaponMul[] = "weaponMul";   // an attack with a weapon it resists or fears: x, in percent
}  // namespace battle_event

namespace banner {
inline constexpr const char g_pszTip[] = "tip";         // how to beat a monster with a special (battle.rcss #banner.tip)
}  // namespace banner

}  // namespace toms
