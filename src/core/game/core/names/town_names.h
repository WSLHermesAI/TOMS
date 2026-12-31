// town_names.h -- the names of the 3D town's own settings (assets/data/town.json; systems/town/town_view.h). An area's own small
// header (docs/project/17_BUILD_SPEED.md).
#pragma once

namespace toms {

namespace field {   // town.json "hero" (with field_keys.h's)
inline constexpr const char g_pszWalkSpeed[]  = "walkSpeed";    // metres a second as he sets out and comes near; "speed": when he runs
inline constexpr const char g_pszRunAfterMs[] = "runAfterMs";   // he runs after walking this long, if the way is still long
}  // namespace field

namespace town_model {   // town.json "models"
inline constexpr const char g_pszSite[] = "site";   // a house being built
inline constexpr float g_fSiteWide = 5.2f, g_fSiteHigh = 3.9f;   // metres, at scale 1: it is made as wide as the house's walls
}  // namespace town_model

namespace town_plot {   // town.json "plots"
inline constexpr const char g_pszCastle[] = "castle";   // whose house is a ruin sleeps here
}  // namespace town_plot

}  // namespace toms
