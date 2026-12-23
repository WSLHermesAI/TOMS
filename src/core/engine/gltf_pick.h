// gltf_pick.h -- which node of a posed glTF model a ray hits: the glTF viewer's click in the view
// (docs/engine/08_GLTF.md "The viewer"). No GPU and no window, so gltf_pick_test.cpp runs it alone.
#pragma once
#include "gltf_model.h"

#include <glm/glm.hpp>

#include <vector>

namespace toms::gltf {

struct sNodeHit {
    float m_fDistance = 0.0f;                 // along the ray, in lengths of its direction
    int m_iNode = -1;
    bool m_bSurface = false;                  // a triangle was hit; else only the box round the mesh
};

// Every node hit, nearest first: at its triangles when the ray meets one, else at its box. A skinned or morphed mesh is
// not posed on the CPU here, so its box counts as its surface.
std::vector<sNodeHit> f_HitNodes(const sModel& l_oModel, const cPose& l_oPose, const glm::vec3& l_v3Origin, const glm::vec3& l_v3Dir);

}  // namespace toms::gltf
