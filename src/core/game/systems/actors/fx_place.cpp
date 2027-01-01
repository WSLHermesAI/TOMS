// fx_place.cpp -- see fx_place.h.
#include "fx_place.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

namespace toms {

namespace {
constexpr float g_fNearer = 0.58f;   // the share of its way from the camera where it is drawn
constexpr float g_fFlatNearer = 0.985f;
}

glm::mat4 f_FxPlaceMatrix(const glm::mat4& l_mat4ViewProj, const sFxPlace& l_oP) {
    const glm::vec4 l_v4Eye = glm::inverse(l_mat4ViewProj) * glm::vec4(0.0f, 0.0f, 1.0f, 0.0f);   // (the point with no x, y or w)
    const glm::vec3 l_v3Eye = std::fabs(l_v4Eye.w) > 1e-6f ? glm::vec3(l_v4Eye) / l_v4Eye.w : l_oP.m_v3At;
    if (l_oP.m_bFlat) {
        const float l_fFlat = l_oP.m_fMetresPerPx * l_oP.m_fScale * g_fFlatNearer;
        return glm::mat4(glm::vec4(l_fFlat, 0.0f, 0.0f, 0.0f), glm::vec4(0.0f, 0.0f, l_fFlat, 0.0f), glm::vec4(0.0f, 1.0f, 0.0f, 0.0f), glm::vec4(glm::mix(l_v3Eye, l_oP.m_v3At, g_fFlatNearer), 1.0f));
    }
    glm::vec3 l_v3Right(l_mat4ViewProj[0][0], 0.0f, l_mat4ViewProj[2][0]);   // the camera's right, on the ground
    l_v3Right = glm::length(l_v3Right) > 1e-6f ? glm::normalize(l_v3Right) : glm::vec3(1.0f, 0.0f, 0.0f);
    const float l_fSize = l_oP.m_fMetresPerPx * l_oP.m_fScale * g_fNearer;
    return glm::mat4(glm::vec4(l_v3Right * l_fSize, 0.0f), glm::vec4(0.0f, -l_fSize, 0.0f, 0.0f), glm::vec4(-l_v3Right.z, 0.0f, l_v3Right.x, 0.0f),
                     glm::vec4(glm::mix(l_v3Eye, l_oP.m_v3At, g_fNearer), 1.0f));
}

}  // namespace toms
