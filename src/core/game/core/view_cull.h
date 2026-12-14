// view_cull.h -- what the walking floor in 3D leaves out of a frame (the owner, 2026-12-03: "the object is not inside of
// the camera should not call render"; docs/gameplay/24 §8). Pure functions (view_cull_test.cpp).
//   f_BoxInView:      a world box against the camera's view-projection: false only when the whole box is outside one side
//                     of the view (left, right, top, bottom, behind the eye, past the far plane). Conservative: a box near a
//                     corner may be kept though not seen; never one that is seen left out.
//   f_RectBeyondFog:  a box's ground rectangle wholly past the fog's faded-out radius (nothing of a sprite "only in sight"
//                     would show there: the shader's sight is 0 from that radius on).
#pragma once
#include <algorithm>

#include <glm/glm.hpp>

namespace toms {

inline bool f_BoxInView(const glm::mat4& l_mat4ViewProj, const glm::vec3& l_v3Min, const glm::vec3& l_v3Max) {
    // the 8 corners in clip space; out when all of them are past the same plane
    int l_iLeft = 0, l_iRight = 0, l_iDown = 0, l_iUp = 0, l_iBehind = 0, l_iFar = 0;
    for (int l_iK = 0; l_iK < 8; l_iK++) {
        const glm::vec3 l_v3P((l_iK & 1) ? l_v3Max.x : l_v3Min.x, (l_iK & 2) ? l_v3Max.y : l_v3Min.y, (l_iK & 4) ? l_v3Max.z : l_v3Min.z);
        const glm::vec4 l_v4C = l_mat4ViewProj * glm::vec4(l_v3P, 1.0f);
        if (l_v4C.x < -l_v4C.w) l_iLeft++;
        if (l_v4C.x > l_v4C.w) l_iRight++;
        if (l_v4C.y < -l_v4C.w) l_iDown++;
        if (l_v4C.y > l_v4C.w) l_iUp++;
        if (l_v4C.w <= 0.0f) l_iBehind++;   // (the eye's plane: either depth convention, 0..1 or -1..1)
        if (l_v4C.z > l_v4C.w) l_iFar++;
    }
    return l_iLeft < 8 && l_iRight < 8 && l_iDown < 8 && l_iUp < 8 && l_iBehind < 8 && l_iFar < 8;
}

inline bool f_RectBeyondFog(const glm::vec2& l_v2Center, float l_fFade, float l_fX0, float l_fZ0, float l_fX1, float l_fZ1) {
    if (l_fFade <= 0.0f) return false;   // no fog
    const float l_fDx = std::max({l_fX0 - l_v2Center.x, 0.0f, l_v2Center.x - l_fX1});   // (by value: battle_system_3d.cpp f_DrawBattle3DFighter)
    const float l_fDz = std::max({l_fZ0 - l_v2Center.y, 0.0f, l_v2Center.y - l_fZ1});
    return l_fDx * l_fDx + l_fDz * l_fDz >= l_fFade * l_fFade;
}

}  // namespace toms
