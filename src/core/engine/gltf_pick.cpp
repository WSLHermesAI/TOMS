#include "gltf_pick.h"

#include <algorithm>
#include <cfloat>
#include <cmath>

namespace toms::gltf {

namespace {

// Where the ray enters the box (0 from inside it), or -1.
float f_HitBox(const glm::vec3& l_v3Min, const glm::vec3& l_v3Max, const glm::vec3& l_v3O, const glm::vec3& l_v3D) {
    float l_fT0 = 0.0f, l_fT1 = FLT_MAX;
    for (int l_iK = 0; l_iK < 3; l_iK++) {
        if (std::fabs(l_v3D[l_iK]) < 1e-12f) {
            if (l_v3O[l_iK] < l_v3Min[l_iK] || l_v3O[l_iK] > l_v3Max[l_iK]) return -1.0f;
            continue;
        }
        const float l_fA = (l_v3Min[l_iK] - l_v3O[l_iK]) / l_v3D[l_iK], l_fB = (l_v3Max[l_iK] - l_v3O[l_iK]) / l_v3D[l_iK];
        const float l_fNear = l_fA < l_fB ? l_fA : l_fB, l_fFar = l_fA < l_fB ? l_fB : l_fA;
        if (l_fNear > l_fT0) l_fT0 = l_fNear;
        if (l_fFar < l_fT1) l_fT1 = l_fFar;
        if (l_fT0 > l_fT1) return -1.0f;
    }
    return l_fT0;
}

// The nearest triangle of the primitive, either side, or -1 (Moller-Trumbore).
float f_HitTriangles(const sPrimitive& l_oP, const glm::vec3& l_v3O, const glm::vec3& l_v3D) {
    float l_fBest = -1.0f;
    for (size_t l_nI = 0; l_nI + 2 < l_oP.m_vIndices.size(); l_nI += 3) {
        const glm::vec3& l_v3A = l_oP.m_vPosition[l_oP.m_vIndices[l_nI]];
        const glm::vec3 l_v3E1 = l_oP.m_vPosition[l_oP.m_vIndices[l_nI + 1]] - l_v3A, l_v3E2 = l_oP.m_vPosition[l_oP.m_vIndices[l_nI + 2]] - l_v3A;
        const glm::vec3 l_v3P = glm::cross(l_v3D, l_v3E2);
        const float l_fDet = glm::dot(l_v3E1, l_v3P);
        if (l_fDet == 0.0f) continue;
        const glm::vec3 l_v3T = l_v3O - l_v3A, l_v3Q = glm::cross(l_v3T, l_v3E1);
        const float l_fU = glm::dot(l_v3T, l_v3P) / l_fDet, l_fV = glm::dot(l_v3D, l_v3Q) / l_fDet, l_fAt = glm::dot(l_v3E2, l_v3Q) / l_fDet;
        if (l_fU < 0.0f || l_fV < 0.0f || l_fU + l_fV > 1.0f || l_fAt < 0.0f) continue;
        if (l_fBest < 0.0f || l_fAt < l_fBest) l_fBest = l_fAt;
    }
    return l_fBest;
}

void f_Nearer(float& l_fBest, float l_fAt) {
    if (l_fAt >= 0.0f && (l_fBest < 0.0f || l_fAt < l_fBest)) l_fBest = l_fAt;
}

}  // namespace

std::vector<sNodeHit> f_HitNodes(const sModel& l_oModel, const cPose& l_oPose, const glm::vec3& l_v3Origin, const glm::vec3& l_v3Dir) {
    std::vector<sNodeHit> l_vHits;
    for (size_t l_nN = 0; l_nN < l_oModel.m_vNodes.size(); l_nN++) {
        const sNode& l_oNode = l_oModel.m_vNodes[l_nN];
        if (l_oNode.m_iMesh < 0) continue;
        const glm::mat4 l_mat4World = l_oNode.m_iSkin >= 0 ? glm::mat4(1.0f) : l_oPose.f_World((int)l_nN);   // skinned: model space
        std::vector<glm::mat4> l_vPlacements;
        if (l_oNode.m_vInstances.empty()) l_vPlacements.push_back(l_mat4World);
        else for (const glm::mat4& l_mat4I : l_oNode.m_vInstances) l_vPlacements.push_back(l_mat4World * l_mat4I);
        float l_fBox = -1.0f, l_fSurface = -1.0f;
        for (const glm::mat4& l_mat4M : l_vPlacements) {
            const glm::mat4 l_mat4Inv = glm::inverse(l_mat4M);
            const glm::vec3 l_v3O = glm::vec3(l_mat4Inv * glm::vec4(l_v3Origin, 1.0f)), l_v3D = glm::vec3(l_mat4Inv * glm::vec4(l_v3Dir, 0.0f));
            for (const sPrimitive& l_oP : l_oModel.m_vMeshes[(size_t)l_oNode.m_iMesh].m_vPrimitives) {
                const float l_fAt = f_HitBox(l_oP.m_v3BoundsMin, l_oP.m_v3BoundsMax, l_v3O, l_v3D);
                if (l_fAt < 0.0f) continue;
                f_Nearer(l_fBox, l_fAt);
                const bool l_bBends = l_oNode.m_iSkin >= 0 || !l_oP.m_vTargets.empty();
                if (l_bBends) f_Nearer(l_fSurface, l_fAt);
                else if (l_oP.m_eTopology == eTopology::Triangles) f_Nearer(l_fSurface, f_HitTriangles(l_oP, l_v3O, l_v3D));
            }
        }
        if (l_fSurface >= 0.0f) l_vHits.push_back({l_fSurface, (int)l_nN, true});
        else if (l_fBox >= 0.0f) l_vHits.push_back({l_fBox, (int)l_nN, false});
    }
    std::stable_sort(l_vHits.begin(), l_vHits.end(), [](const sNodeHit& l_oA, const sNodeHit& l_oB) { return l_oA.m_fDistance < l_oB.m_fDistance; });
    return l_vHits;
}

}  // namespace toms::gltf
