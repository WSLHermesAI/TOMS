// floor_shore.h -- a maze with no walls (docs/gameplay/38_DUNGEON_TOWER.md §8d): its open ground ends in a smooth edge (the same
// line its walls would stand on: wall_outline.h) that drops into the sea, the lava or the clouds round it. floor_relief.h uses it
// when a floor's relief has a "shoreDrop".
#pragma once
#include <string>
#include <vector>

namespace toms::next {

struct sPart;
struct sFloorRelief;
struct sLiquid;

// A tile whose ground f_AddShore makes, or that has none: the sea, and the open ones beside it. The stairs are whole tiles, not these.
bool f_OnShore(const std::vector<std::string>& l_vRows, int l_iX, int l_iZ);

// The ground of those tiles up to the edge, and the cliff under it, down into the sea.
void f_AddShore(const std::vector<std::string>& l_vRows, const sFloorRelief& l_oR, float l_fGroundRepeat, sPart& l_oGround, sPart& l_oSide);

// The sea between the ground, l_fDrop below it: lighter along the edge.
void f_AddInnerSea(const std::vector<std::string>& l_vRows, float l_fDrop, const sLiquid& l_oL, sPart& l_oSea);

}  // namespace toms::next
