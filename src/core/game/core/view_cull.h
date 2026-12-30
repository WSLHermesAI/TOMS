// view_cull.h -- what the walking floor in 3D leaves out of a frame (the owner, 2026-12-03: "the object is not inside of
// the camera should not call render"; docs/gameplay/24 §8). Pure functions (view_cull_test.cpp).
//   f_BoxInView:      view_box.h (the engine's)
//   f_RectBeyondFog:  a box's ground rectangle wholly past the fog's faded-out radius (nothing of a sprite "only in sight"
//                     would show there: the shader's sight is 0 from that radius on).
#pragma once
#include "view_box.h"

#include <algorithm>

#include <glm/glm.hpp>

namespace toms {

inline bool f_RectBeyondFog(const glm::vec2& l_v2Center, float l_fFade, float l_fX0, float l_fZ0, float l_fX1, float l_fZ1) {
    if (l_fFade <= 0.0f) return false;   // no fog
    const float l_fDx = std::max({l_fX0 - l_v2Center.x, 0.0f, l_v2Center.x - l_fX1});   // (by value: MSVC 14.52 miscompiled the nested form)
    const float l_fDz = std::max({l_fZ0 - l_v2Center.y, 0.0f, l_v2Center.y - l_fZ1});
    return l_fDx * l_fDx + l_fDz * l_fDz >= l_fFade * l_fFade;
}

}  // namespace toms
