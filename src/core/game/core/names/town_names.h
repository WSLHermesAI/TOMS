// town_names.h -- the names of the 3D town's own settings (assets/data/town.json; systems/town/town_view.h). An area's own small
// header (docs/project/17_BUILD_SPEED.md).
#pragma once

namespace toms {

namespace field {   // town.json "hero" (with field_keys.h's)
inline constexpr const char g_pszWalkSpeed[]  = "walkSpeed";    // metres a second as he sets out and comes near; "speed": when he runs
inline constexpr const char g_pszRunAfterMs[] = "runAfterMs";   // he runs after walking this long, if the way is still long
}  // namespace field

}  // namespace toms
