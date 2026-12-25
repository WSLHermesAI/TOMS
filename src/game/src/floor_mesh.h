// floor_mesh.h -- a floor's walls and ground as a 3D model, made from its tile map when the floor is entered
// (docs/gameplay/24_STAGE_3D.md §3). One tile is one metre: x the column, z the row (south +z), y up. Each wall cell
// ('#') is a block `wallHeight` tall: its top, and a side wherever the cell beside it is not a wall (the map's edge
// too). The ground is a square a cell. Stairs ('U' up, 'D' down) are four steps walked onto from an open side:
// up to the walls' top, or down into a pit as deep. Three materials (ground, wall, top) use the look's painted
// textures, stage3d/looks/<look>/<part>_c.jpg and <part>_n.jpg (tools/stage3d/paint_looks.py).
//
// The model is a glTF binary (.glb) in memory, read by the same loader as any model (gltf::f_LoadModelFromMemory with
// the base folder <assets>/stage3d), so the floor is drawn, lit and shadowed like the battle stage's props.
//
// Two ways to draw the walls (stage3d.json "cull" "instancedWalls"; docs/gameplay/24 §8.2):
//   merged (false): every wall face and top baked into the model: 2 draws, every wall each frame, nothing per frame;
//   instanced (true): the model holds one wall face (node "walls") and one wall top (node "tops"), a metre each; the
//     faces and tops to draw are the nodes' instances (f_FloorWallPieces gives them all; the stage keeps only those the
//     camera can see, again when the hero moves). The same picture: the walls' UVs repeat every metre either way.
//
// Or smooth walls (a stage's "view" "wallStyle": "smooth"; docs/gameplay/38_DUNGEON_TOWER.md §2): one wall along the edge
// of the open ground in place of the blocks (wall_outline.h), merged.
#pragma once
#include "floor_relief.h"

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace toms::next {

// walls: the map's rows, '#' = a wall, 'U' / 'D' = stairs up / down (anything else is open ground). look: the folder under stage3d/looks/.
// relief: what makes it uneven (floor_relief.h); none: flat.
// stairShade: the stairs' treads are the ground's texture times this (darker, so they stand out from the floor).
std::string f_MakeFloorGlb(const std::vector<std::string>& l_vWalls, const std::string& l_strLook, float l_fWallHeight = 1.0f,
                           float l_fGroundRepeat = 2.0f, float l_fStairShade = 0.5f, bool l_bInstancedWalls = false, bool l_bSmoothWalls = false,
                           const sFloorRelief& l_oRelief = {});

// The instanced model's node names
inline constexpr const char g_pszWallNode[] = "walls";
inline constexpr const char g_pszTopNode[] = "tops";

// One wall face or top: where its node's piece goes (its instance matrix) and its box in the world.
struct sWallPiece {
    glm::mat4 m_mat4Place{1.0f};
    glm::vec3 m_v3Min{0.0f}, m_v3Max{0.0f};
    bool m_bTop = false;
};
// Every face (only where the cell beside is open) and every top of the floor's walls: the merged model's own.
std::vector<sWallPiece> f_FloorWallPieces(const std::vector<std::string>& l_vWalls, float l_fWallHeight);

}  // namespace toms::next
