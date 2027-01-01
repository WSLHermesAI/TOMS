// floor_heat.h -- how near lava every place of a floor is (docs/engine/34_REALISTIC_ART.md section 9): a small grey picture of the
// floor from above, for the light its sea of lava throws on the ground, the things and the hero beside it (lava_common.sh).
#pragma once
#include <glm/glm.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace toms {

struct sHeatMap {
    int m_iW = 0, m_iH = 0;                 // texels; 0: none
    glm::vec2 m_v2From{0.0f};               // the first texel's corner (x, z)
    float m_fTexel = 0.25f;                 // metres each
    std::vector<uint8_t> m_vNear;           // 255: in the lava
};

// From a floor's rows ('#': the lava), fading out over about l_fReach metres.
sHeatMap f_HeatMap(const std::vector<std::string>& l_vRows, float l_fReach);

}  // namespace toms
