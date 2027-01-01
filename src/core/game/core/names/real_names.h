// real_names.h -- the names of the realistic look (docs/engine/34_REALISTIC_ART.md): its fields in stage3d.json, battle.json and
// actors3d.json. Beside field_keys.h, so a change builds only what uses them.
#pragma once

namespace toms::field {
inline constexpr const char g_pszReal[] = "real";             // a row's: merged over it with Settings > Graphics > Realistic look on; an actor's: the one that plays it then
inline constexpr const char g_pszSurfaces[] = "surfaces";     // { "<material>": { "kind", "values", "color" } } (gltf::sMaterial::m_eSurface)
inline constexpr const char g_pszValues[] = "values";
inline constexpr const char g_pszBoards[] = "boards";         // a floor of wooden boards (floor_boards.h)
inline constexpr const char g_pszMossy[] = "mossy";           // "boards": how many of its planks, the last ones, are overgrown
inline constexpr const char g_pszKit[] = "kit";               // the model the small things come from, in place of the scenery's
inline constexpr const char g_pszSeaLook[] = "seaLook";       // the sea's liquid, merged over the scenery's
inline constexpr const char g_pszFeet[] = "feet";             // "growth" (wall_growth.h; with "climb"): a piece and how often, and the share of the places that have one
inline constexpr const char g_pszFeetShare[] = "feetShare";
inline constexpr const char g_pszFeetEach[] = "feetEach";     // places along a tile's wall
inline constexpr const char g_pszClimbShare[] = "climbShare";
inline constexpr const char g_pszHang[] = "hang";
inline constexpr const char g_pszHangShare[] = "hangShare";
inline constexpr const char g_pszReflect[] = "reflect";       // wet and watery places reflect the scene
inline constexpr const char g_pszLens[] = "lens";             // what is far out of focus: sharpTo, softFrom (metres), soft
inline constexpr const char g_pszSharpTo[] = "sharpTo";
inline constexpr const char g_pszSoftFrom[] = "softFrom";
inline constexpr const char g_pszAirLight[] = "airLight";     // the leaves' shade over the place and the light in the air (a battle's "air" is its effects)
inline constexpr const char g_pszLeaves[] = "leaves";         // "airLight": the leaves' shade, and the light in the air
inline constexpr const char g_pszLeafSize[] = "leafSize";
inline constexpr const char g_pszLeafSway[] = "leafSway";
inline constexpr const char g_pszShafts[] = "shafts";
inline constexpr const char g_pszShaftFar[] = "shaftFar";
inline constexpr const char g_pszShaftThin[] = "shaftThin";
inline constexpr const char g_pszFireGlow[] = "fireGlow";
inline constexpr const char g_pszSkin[] = "skin";             // an actor's: the light under its skin, its wet coat
inline constexpr const char g_pszWet[] = "wet";
inline constexpr const char g_pszRoughFile[] = "rough";       // "boards": its pictures
inline constexpr const char g_pszPlanks[] = "planks";         // how many planks its picture has, one over the other
inline constexpr const char g_pszPlankLong[] = "plankLong";   // metres its picture covers along them
inline constexpr const char g_pszAcross[] = "across";         // boards a tile
inline constexpr const char g_pszSideRock[] = "sideRock";   // "relief" "rock": a ground's pictures in place of the look's (color, normal, rough; "jagged": metres its shore is broken), "sideRock" its sides'
inline constexpr const char g_pszJagged[] = "jagged";
inline constexpr const char g_pszLiquidRough[] = "liquidRough";   // a liquid's third picture (flowing lava)
inline constexpr const char g_pszHeatLight[] = "heatLight";   // the light a floor's sea throws on what is beside it (lava): color, reach, high (metres)
inline constexpr const char g_pszShimmer[] = "shimmer";       // "finish": hot air over what glows, how far it bends the picture (of its height)
inline constexpr const char g_pszPieces[] = "pieces";         // a kit's: { "<piece>": ["<piece>", ...] }, each place takes one of them
inline constexpr const char g_pszFloorAir[] = "floorAir";     // a walked floor's air (floor_air.h): { "fx", "over": "sea" / "ground", "every": one tile of so many, "high", "size" }
inline constexpr const char g_pszOver[] = "over";
inline constexpr const char g_pszEvery[] = "every";
// Settings > Graphics' (settings.json "graphics")
inline constexpr const char g_pszRealArt[] = "realArt";
inline constexpr const char g_pszReflections[] = "reflections";
inline constexpr const char g_pszLightShafts[] = "lightShafts";
}  // namespace toms::field

namespace toms::surface_kind {
inline constexpr const char g_pszWet[] = "wet";
inline constexpr const char g_pszWater[] = "water";
inline constexpr const char g_pszEmbers[] = "embers";     // a cooled ground with fire in its cracks, a glowing crystal
inline constexpr const char g_pszMagma[] = "magma";       // flowing lava
}  // namespace toms::surface_kind
