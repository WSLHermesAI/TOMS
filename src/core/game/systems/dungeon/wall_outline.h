// wall_outline.h -- a floor's walls as one smooth line along the edge of its open ground, instead of a cube a tile
// (docs/gameplay/38_DUNGEON_TOWER.md §2; a stage's "view" "wallStyle": "smooth"). From the tile rows alone: the faces that
// stand along that line and the triangles that close the walls' tops. src/game/src/floor_mesh.cpp makes the model of them.
//
// The line keeps away from every tile's middle (m_fKeep), and never comes between two open tiles the hero can step
// between, so what the grid lets him walk is what he sees. One tile is one metre: x the column, y the row.
#pragma once

#include <glm/glm.hpp>

#include <array>
#include <string>
#include <vector>

namespace toms {

// One upright piece of wall: from a to b along the ground, facing the open side; how far along its wall it starts and ends
// (metres, for the texture; a wall that closes on itself is a whole number long, so its texture has no seam)
struct sWallFace {
    glm::vec2 m_v2A{0.0f}, m_v2B{0.0f};
    glm::vec2 m_v2NormalA{0.0f}, m_v2NormalB{0.0f};
    float m_fFrom = 0.0f, m_fTo = 0.0f;
};

struct sWallOutline {
    static constexpr float m_fKeep = 0.25f;             // no wall comes nearer than this to an open tile's middle
    std::vector<sWallFace> m_vFaces;
    std::vector<std::array<glm::vec2, 3>> m_vTops;      // the walls seen from above
    std::vector<std::array<glm::vec2, 3>> m_vGrounds;   // the open ground: all that is not walls, up to the same line
};

// rows: '#' is wall, everything else open; outside the rows is wall
sWallOutline f_WallOutline(const std::vector<std::string>& l_vRows);

}  // namespace toms
