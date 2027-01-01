// floor_boards.h -- a walked floor built of wooden boards (docs/engine/34_REALISTIC_ART.md R2): planks of different lengths across the
// ground, walls of thick uneven boards laid one on the other, planks over their tops; each board its own piece with worn edges, a
// little higher, turned or darker than the next, and a dark gap between. In place of floor_relief.h's flat tiles and blocks when the
// floor's relief has "boards". The same tiles, heights and steps: only the picture changes.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace toms::next {

struct sPart;
struct sFloorRelief;

struct sBoardParts { sPart& m_oGround; sPart& m_oWall; };   // (two parts of one material: the wall's casts as the rest does)

// The ground (a pool's tile: none, its water is floor_relief.h's), the steps and the pools' banks, the walls, the floor's edge.
// A board's picture: one of m_iPlanks planks that lie across it, one over the other.
void f_AddBoards(const std::vector<std::string>& l_vWalls, const sFloorRelief& l_oR, float l_fWallHeight, sBoardParts l_oOut);

}  // namespace toms::next
