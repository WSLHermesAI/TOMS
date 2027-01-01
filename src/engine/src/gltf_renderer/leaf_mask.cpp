// leaf_mask.cpp -- see leaf_mask.h.
#include "leaf_mask.h"

#include <algorithm>
#include <cmath>

namespace toms::next {

std::vector<uint8_t> f_LeafMask(int l_iSide) {
    const size_t l_nSide = (size_t)std::max(l_iSide, 1);
    std::vector<float> l_vLight(l_nSide * l_nSide, 1.0f);
    uint32_t l_uSeed = 20270101u;   // the same leaves every time
    const auto l_fnChance = [&] {
        l_uSeed = l_uSeed * 1664525u + 1013904223u;
        return (float)(l_uSeed >> 8) / 16777216.0f;
    };
    // twigs, each with its leaves round it: narrow shapes pointing outwards
    const float l_fSide = (float)l_iSide;
    for (int l_iTwig = 0; l_iTwig < 34; l_iTwig++) {
        const float l_fTx = l_fnChance() * l_fSide, l_fTy = l_fnChance() * l_fSide;
        for (int l_iLeaf = 0; l_iLeaf < 9; l_iLeaf++) {
            const float l_fTurn = l_fnChance() * 6.2831853f, l_fOut = (0.02f + 0.07f * l_fnChance()) * l_fSide;
            const float l_fX = l_fTx + std::cos(l_fTurn) * l_fOut, l_fY = l_fTy + std::sin(l_fTurn) * l_fOut;
            const float l_fLong = (0.030f + 0.030f * l_fnChance()) * l_fSide, l_fWide = l_fLong * (0.42f + 0.2f * l_fnChance());
            const float l_fC = std::cos(l_fTurn + 0.6f), l_fS = std::sin(l_fTurn + 0.6f);
            const int l_iReach = (int)std::ceil(l_fLong * 1.3f);
            for (int l_iDy = -l_iReach; l_iDy <= l_iReach; l_iDy++)
                for (int l_iDx = -l_iReach; l_iDx <= l_iReach; l_iDx++) {
                    const float l_fA = ((float)l_iDx * l_fC + (float)l_iDy * l_fS) / l_fLong, l_fB = (-(float)l_iDx * l_fS + (float)l_iDy * l_fC) / l_fWide;
                    const float l_fIn = std::clamp((1.0f - std::sqrt(l_fA * l_fA + l_fB * l_fB)) * 3.0f, 0.0f, 1.0f);   // (soft: the sun is wide)
                    if (l_fIn <= 0.0f) continue;
                    const int l_iPx = ((int)l_fX + l_iDx + 4 * l_iSide) % l_iSide, l_iPy = ((int)l_fY + l_iDy + 4 * l_iSide) % l_iSide;
                    l_vLight[(size_t)l_iPy * l_nSide + (size_t)l_iPx] *= 1.0f - 0.85f * l_fIn;
                }
        }
    }
    std::vector<uint8_t> l_vOut;
    for (size_t l_nS = l_nSide;; l_nS /= 2) {
        for (size_t l_nI = 0; l_nI < l_nS * l_nS; l_nI++) l_vOut.push_back((uint8_t)std::lround(std::clamp(l_vLight[l_nI], 0.0f, 1.0f) * 255.0f));
        if (l_nS <= 1) break;
        const size_t l_nHalf = l_nS / 2;
        for (size_t l_nY = 0; l_nY < l_nHalf; l_nY++)
            for (size_t l_nX = 0; l_nX < l_nHalf; l_nX++)
                l_vLight[l_nY * l_nHalf + l_nX] = (l_vLight[2 * l_nY * l_nS + 2 * l_nX] + l_vLight[2 * l_nY * l_nS + 2 * l_nX + 1] + l_vLight[(2 * l_nY + 1) * l_nS + 2 * l_nX] +
                                                   l_vLight[(2 * l_nY + 1) * l_nS + 2 * l_nX + 1]) * 0.25f;
    }
    return l_vOut;
}

}  // namespace toms::next
