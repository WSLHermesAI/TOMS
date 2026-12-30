// view_box.h -- is a box in a view? For whoever leaves out what is not seen: the game's floor (view_cull.h), the renderer's
// draws, each in the camera's view and in every shadow picture's (gltf_renderer/gltf_draw.cpp; docs/gameplay/24 §8.3). Pure
// functions (view_cull_test.cpp).
//   f_BoxInView: a world box against a view-projection: false only when the whole box is outside one side of the view (left,
//                right, top, bottom, behind the eye, past the far plane). Conservative: a box near a corner may be kept
//                though not seen; never one that is seen left out.
//   f_MoveBox:   the box round a box that a matrix has moved, turned or scaled.
//   f_PixelsPerUnit: how many pixels (or a shadow picture's texels) a metre is at the box's nearest side, in a view so high;
//                huge when the eye is in the box. For choosing a lighter mesh (gltf/gltf_lod.h).
#pragma once
#include <glm/glm.hpp>

#include <algorithm>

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

inline void f_MoveBox(const glm::mat4& l_mat4M, const glm::vec3& l_v3Min, const glm::vec3& l_v3Max, glm::vec3& l_v3OutMin, glm::vec3& l_v3OutMax) {
    const glm::vec3 l_v3Mid = glm::vec3(l_mat4M * glm::vec4((l_v3Min + l_v3Max) * 0.5f, 1.0f)), l_v3Half = (l_v3Max - l_v3Min) * 0.5f;
    const glm::vec3 l_v3Reach = glm::abs(glm::vec3(l_mat4M[0])) * l_v3Half.x + glm::abs(glm::vec3(l_mat4M[1])) * l_v3Half.y + glm::abs(glm::vec3(l_mat4M[2])) * l_v3Half.z;
    l_v3OutMin = l_v3Mid - l_v3Reach;
    l_v3OutMax = l_v3Mid + l_v3Reach;
}

inline float f_PixelsPerUnit(const glm::mat4& l_mat4ViewProj, const glm::vec3& l_v3Min, const glm::vec3& l_v3Max, float l_fHeight) {
    const glm::vec3 l_v3W(l_mat4ViewProj[0][3], l_mat4ViewProj[1][3], l_mat4ViewProj[2][3]), l_v3Mid = (l_v3Min + l_v3Max) * 0.5f;
    const float l_fNear = glm::dot(l_v3W, l_v3Mid) + l_mat4ViewProj[3][3] - glm::dot(glm::abs(l_v3W), (l_v3Max - l_v3Min) * 0.5f);   // the smallest w in the box
    return glm::length(glm::vec3(l_mat4ViewProj[0][1], l_mat4ViewProj[1][1], l_mat4ViewProj[2][1])) * l_fHeight * 0.5f / std::max(l_fNear, 1e-4f);
}

}  // namespace toms
