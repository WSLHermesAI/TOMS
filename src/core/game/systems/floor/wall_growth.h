// wall_growth.h -- what grows on a walked floor's walls in the realistic look (docs/engine/34_REALISTIC_ART.md): bushes, moss and stones
// at their feet, ivy climbing them, ivy hanging over their edges. Only the picture. Pure: the same floor, the same plants
// (wall_growth_test.cpp).
#pragma once

#include "json_fwd.h"

#include <glm/glm.hpp>

#include <vector>

namespace toms {

// l_jGrowth: a look's "growth" ("feet", "climb", "hang": { "<piece of the kit>": how often }; "feetShare", "climbShare", "hangShare": the
// share of the places that have one; "feetEach": places along a tile's wall). l_jFloor: the floor's prop with its relief (cFloorScenery::
// f_AddToRow). l_vBare: open tiles that keep their walls bare (doors, cages). Returns { "<piece>": [[x, y, z, turn, scale], ...] }, as a
// "scatter" wants it: each piece's back at the wall, its front (+z) away from it; a hanging one from its top.
nlohmann::json f_GrowOnWalls(const nlohmann::json& l_jGrowth, const nlohmann::json& l_jFloor, const std::vector<glm::ivec2>& l_vBare);

}  // namespace toms
