// floor_heat.cpp -- see floor_heat.h.
#include "floor_heat.h"

#include <algorithm>
#include <cmath>

namespace toms {
namespace {

constexpr int g_iPerTile = 4, g_iBorder = 2;   // texels a tile; tiles of lava round the floor

// Each row's moving mean over 2 * l_iR + 1 texels, its ends going on as they are
void f_Mean(std::vector<float>& l_vA, int l_iW, int l_iH, int l_iR, bool l_bDown) {
    const int l_iLong = l_bDown ? l_iH : l_iW, l_iRows = l_bDown ? l_iW : l_iH;
    std::vector<float> l_vLine((size_t)l_iLong);
    for (int l_iY = 0; l_iY < l_iRows; l_iY++) {
        const auto l_fnAt = [&](int l_iX) -> float& { return l_vA[(size_t)(l_bDown ? l_iX * l_iW + l_iY : l_iY * l_iW + l_iX)]; };
        float l_fSum = 0.0f;
        for (int l_iK = -l_iR; l_iK <= l_iR; l_iK++) l_fSum += l_fnAt(std::clamp(l_iK, 0, l_iLong - 1));
        for (int l_iX = 0; l_iX < l_iLong; l_iX++) {
            l_vLine[(size_t)l_iX] = l_fSum / (float)(2 * l_iR + 1);
            l_fSum += l_fnAt(std::min(l_iX + l_iR + 1, l_iLong - 1)) - l_fnAt(std::max(l_iX - l_iR, 0));
        }
        for (int l_iX = 0; l_iX < l_iLong; l_iX++) l_fnAt(l_iX) = l_vLine[(size_t)l_iX];
    }
}

}  // namespace

sHeatMap f_HeatMap(const std::vector<std::string>& l_vRows, float l_fReach) {
    sHeatMap l_oM;
    size_t l_nWide = 0;
    for (const std::string& l_strR : l_vRows) l_nWide = std::max(l_nWide, l_strR.size());
    if (l_nWide == 0 || l_fReach <= 0.0f) return l_oM;
    l_oM.m_iW = ((int)l_nWide + 2 * g_iBorder) * g_iPerTile;
    l_oM.m_iH = ((int)l_vRows.size() + 2 * g_iBorder) * g_iPerTile;
    l_oM.m_fTexel = 1.0f / (float)g_iPerTile;
    l_oM.m_v2From = glm::vec2((float)-g_iBorder);
    std::vector<float> l_vA((size_t)l_oM.m_iW * (size_t)l_oM.m_iH, 1.0f);
    for (int l_iY = 0; l_iY < l_oM.m_iH; l_iY++)
        for (int l_iX = 0; l_iX < l_oM.m_iW; l_iX++) {
            const int l_iTx = l_iX / g_iPerTile - g_iBorder, l_iTy = l_iY / g_iPerTile - g_iBorder;
            if (l_iTx >= 0 && l_iTy >= 0 && l_iTy < (int)l_vRows.size() && l_iTx < (int)l_vRows[(size_t)l_iTy].size() && l_vRows[(size_t)l_iTy][(size_t)l_iTx] != '#')
                l_vA[(size_t)(l_iY * l_oM.m_iW + l_iX)] = 0.0f;
        }
    const int l_iR = std::max(1, (int)std::lround(l_fReach * (float)g_iPerTile / 2.0f));
    for (int l_iK = 0; l_iK < 2; l_iK++) {   // (twice: a soft, round fading)
        f_Mean(l_vA, l_oM.m_iW, l_oM.m_iH, l_iR, false);
        f_Mean(l_vA, l_oM.m_iW, l_oM.m_iH, l_iR, true);
    }
    l_oM.m_vNear.reserve(l_vA.size());
    for (const float l_fV : l_vA) l_oM.m_vNear.push_back((uint8_t)std::lround(std::clamp(l_fV, 0.0f, 1.0f) * 255.0f));
    return l_oM;
}

}  // namespace toms
