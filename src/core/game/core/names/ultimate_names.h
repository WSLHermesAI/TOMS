// ultimate_names.h -- the names of data/boss_ultimates.json (docs/gameplay/56). Small headers by area: docs/project/17.
#pragma once

namespace toms::field {
inline constexpr const char g_pszUltimates[] = "ultimates";
inline constexpr const char g_pszFlat[] = "flat";
inline constexpr const char g_pszOverMs[] = "overMs";
inline constexpr const char g_pszLookTo[] = "lookTo";
inline constexpr const char g_pszMoreClips[] = "moreClips";   // actors3d.json: a second file of clips
}  // namespace toms::field
namespace toms::ultimate_where {   // where an ultimate's effect starts ("where")
inline constexpr const char g_pszFoe[] = "foe";
inline constexpr const char g_pszHero[] = "hero";
inline constexpr const char g_pszWay[] = "way";     // from the one to the other, "count" times
inline constexpr const char g_pszSky[] = "sky";     // over the hero, coming down
}  // namespace toms::ultimate_where
