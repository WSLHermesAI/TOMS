// mesh_refine_test.cpp -- cMeshRefine (gltf/mesh_refine.h, docs/engine/30): a low-poly ball gets rounder, a seam does not
// open, a box stays a box, the bones still add up. Exits 0 on success.
#include "gltf/mesh_refine.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

using toms::gltf::cMeshRefine;
using toms::gltf::sPrimitive;

namespace {

// An 8-sided ball of radius 1; split: each triangle has its own points (every edge is a seam)
sPrimitive f_Ball(bool l_bSplit, bool l_bFlat) {
    const std::array<glm::vec3, 6> l_arrP = {{{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}}};
    const std::array<std::array<uint32_t, 3>, 8> l_arrT = {{{0, 2, 4}, {4, 2, 1}, {1, 2, 5}, {5, 2, 0}, {4, 3, 0}, {1, 3, 4}, {5, 3, 1}, {0, 3, 5}}};
    sPrimitive l_oP;
    const auto l_fnAdd = [&](const glm::vec3& l_v3P, const glm::vec3& l_v3N, float l_fBone) {
        l_oP.m_vPosition.push_back(l_v3P);
        l_oP.m_vNormal.push_back(l_v3N);
        l_oP.m_vUv0.push_back({l_v3P.x, l_v3P.y});
        l_oP.m_vJoints.push_back({l_fBone, 0, 0, 0});
        l_oP.m_vWeights.push_back({1, 0, 0, 0});
    };
    if (!l_bSplit) for (size_t l_nI = 0; l_nI < 6; l_nI++) l_fnAdd(l_arrP[l_nI], l_arrP[l_nI], (float)l_nI);
    for (const auto& l_arrI : l_arrT) {
        const glm::vec3 l_v3Face = glm::normalize(glm::cross(l_arrP[l_arrI[1]] - l_arrP[l_arrI[0]], l_arrP[l_arrI[2]] - l_arrP[l_arrI[0]]));
        for (uint32_t l_uI : l_arrI) {
            if (l_bSplit) { l_fnAdd(l_arrP[l_uI], l_bFlat ? l_v3Face : l_arrP[l_uI], (float)l_uI); l_oP.m_vIndices.push_back((uint32_t)l_oP.m_vPosition.size() - 1); }
            else l_oP.m_vIndices.push_back(l_uI);
        }
    }
    l_oP.m_v3BoundsMin = glm::vec3(-1);
    l_oP.m_v3BoundsMax = glm::vec3(1);
    return l_oP;
}

// Every edge has two triangles, by place: nothing open
bool f_Closed(const sPrimitive& l_oP) {
    using tPos = std::array<float, 3>;
    std::map<std::pair<tPos, tPos>, int> l_mapEdges;
    const auto l_fnAt = [&](uint32_t l_uI) { const glm::vec3 l_v3P = l_oP.m_vPosition[l_uI] + glm::vec3(0.0f); return tPos{l_v3P.x, l_v3P.y, l_v3P.z}; };
    for (size_t l_nT = 0; l_nT < l_oP.m_vIndices.size(); l_nT += 3)
        for (size_t l_nK = 0; l_nK < 3; l_nK++) {
            tPos l_arrA = l_fnAt(l_oP.m_vIndices[l_nT + l_nK]), l_arrB = l_fnAt(l_oP.m_vIndices[l_nT + (l_nK + 1) % 3]);
            if (l_arrB < l_arrA) std::swap(l_arrA, l_arrB);
            l_mapEdges[{l_arrA, l_arrB}]++;
        }
    for (const auto& l_pairE : l_mapEdges) if (l_pairE.second != 2) return false;
    return true;
}

}  // namespace

int main() {
    const sPrimitive l_oBall = f_Ball(false, false);
    const sPrimitive l_oOne = cMeshRefine(1).f_Run(l_oBall);
    CHECK(l_oOne.m_vIndices.size() == 8 * 4 * 3 && l_oOne.m_vPosition.size() == 6 + 12, "four times the triangles, a point an edge");
    float l_fLeast = 1.0f;
    for (size_t l_nI = 6; l_nI < l_oOne.m_vPosition.size(); l_nI++) l_fLeast = std::min(l_fLeast, glm::length(l_oOne.m_vPosition[l_nI]));
    CHECK(l_fLeast > 0.87f && l_fLeast < 1.02f, "the edges' middles go out towards the ball (0.71 before): " + std::to_string(l_fLeast));
    CHECK(f_Closed(l_oOne), "it stays closed");
    for (size_t l_nI = 0; l_nI < l_oOne.m_vWeights.size(); l_nI++) {
        const glm::vec4 l_v4W = l_oOne.m_vWeights[l_nI];
        CHECK(std::fabs(l_v4W.x + l_v4W.y + l_v4W.z + l_v4W.w - 1.0f) < 1e-5f, "a point's bones add up to one");
        if (l_nI >= 6) CHECK(std::fabs(l_v4W.x - 0.5f) < 1e-5f && l_oOne.m_vJoints[l_nI].x != l_oOne.m_vJoints[l_nI].y, "a new point: half each end's bone");
        CHECK(std::fabs(glm::length(l_oOne.m_vNormal[l_nI]) - 1.0f) < 1e-4f, "normals of length one");
    }
    CHECK(f_Closed(cMeshRefine(2).f_Run(f_Ball(true, false))), "every edge a seam, two levels: no crack");
    const sPrimitive l_oFlat = cMeshRefine(1).f_Run(f_Ball(true, true));   // flat faces: every edge is sharp
    CHECK(f_Closed(l_oFlat), "sharp edges: no crack");
    for (const glm::vec3& l_v3P : l_oFlat.m_vPosition)
        CHECK(std::fabs(std::fabs(l_v3P.x) + std::fabs(l_v3P.y) + std::fabs(l_v3P.z) - 1.0f) < 1e-5f, "sharp edges stay straight");
    CHECK(cMeshRefine(0).f_Run(l_oBall).m_vIndices.size() == l_oBall.m_vIndices.size(), "level 0: as it is");
    sPrimitive l_oMorph = l_oBall;
    l_oMorph.m_vTargets.emplace_back();
    CHECK(cMeshRefine(1).f_Run(l_oMorph).m_vIndices.size() == l_oBall.m_vIndices.size(), "morph targets: as it is");

    if (g_iFail == 0) std::printf("mesh_refine_test: all passed\n");
    return g_iFail == 0 ? 0 : 1;
}
