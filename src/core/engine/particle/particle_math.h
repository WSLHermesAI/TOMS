// particle_math.h -- a point moved by a 2D transform, for the .cpp files in this folder.
#pragma once
#include <glm/glm.hpp>

namespace toms::fx {

inline glm::vec2 f_Apply(const glm::mat3& l_mat3M, const glm::vec2& l_v2P) { const glm::vec3 l_v3V = l_mat3M * glm::vec3(l_v2P, 1); return {l_v3V.x, l_v3V.y}; }

}  // namespace toms::fx
