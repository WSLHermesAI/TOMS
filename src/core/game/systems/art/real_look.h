// real_look.h -- the realistic look in the data (docs/engine/34_REALISTIC_ART.md): a row of stage3d.json "looks" or battle.json
// "stages3d" may have a "real" object, its own fields for when Settings > Graphics > Realistic look is on. A row without one is the
// same either way. Pure functions (real_look_test.cpp).
#pragma once
#include <json.hpp>
#include <glm/glm.hpp>

#include <vector>

namespace toms {

// The row to use: with its "real" fields over its own (on), and without the "real" object itself.
nlohmann::json f_RealRow(nlohmann::json l_jRow, bool l_bOn);

// A walked floor's pieces made by the scenery (cFloorScenery::f_AddToRow), changed the way the look asks: "relief" over the floor's
// relief, "kit" for the small things' model, "seaLook" over the sea's liquid, "growth" on the walls
// (wall_growth.h; l_vBare: the tiles without). They leave the row: they are in its pieces now.
void f_RealScenery(nlohmann::json& l_jRow, nlohmann::json& l_jFloor, nlohmann::json& l_jProps, const std::vector<glm::ivec2>& l_vBare = {});

}  // namespace toms
