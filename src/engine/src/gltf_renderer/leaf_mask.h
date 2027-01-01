// leaf_mask.h -- the picture of leaves overhead, for their moving shade on a place (docs/engine/34_REALISTIC_ART.md R6): made here, no file.
#pragma once
#include <cstdint>
#include <vector>

namespace toms::next {

// l_iSide x l_iSide bytes (a power of two), then every smaller copy down to 1 x 1. 255: the sun comes through; 0: none of it. It repeats.
std::vector<uint8_t> f_LeafMask(int l_iSide);

}  // namespace toms::next
