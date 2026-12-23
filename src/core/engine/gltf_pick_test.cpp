// gltf_pick_test.cpp -- what a click hits (gltf_pick.h), on models made here: the real surface before a box, the nearest
// first, either side of a triangle, instances, and a skinned mesh by its box.
//
// Run: ./toms_tests gltf_pick_test
#include "gltf_pick.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <cstdio>

using namespace toms::gltf;

namespace {

int g_iChecks = 0, g_iFails = 0;

void f_Check(bool l_bOk, const char* l_pszWhat) {
    ++g_iChecks;
    if (l_bOk) return;
    ++g_iFails;
    std::fprintf(stderr, "  FAIL: %s\n", l_pszWhat);
}

// A right triangle at (0,0,0) (1,0,0) (0,1,0): the upper right half of its box is empty. One node a z.
sModel f_Triangles(const std::vector<float>& l_vZ) {
    sModel l_oM;
    sPrimitive l_oP;
    l_oP.m_vPosition = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
    l_oP.m_vIndices = {0, 1, 2};
    l_oP.m_v3BoundsMin = {0, 0, 0};
    l_oP.m_v3BoundsMax = {1, 1, 0};
    sMesh l_oMesh;
    l_oMesh.m_vPrimitives.push_back(l_oP);
    l_oM.m_vMeshes.push_back(l_oMesh);
    sScene l_oScene;
    for (float l_fZ : l_vZ) {
        sNode l_oN;
        l_oN.m_iMesh = 0;
        l_oN.m_v3Translation = {0, 0, l_fZ};
        l_oScene.m_vRoots.push_back((int)l_oM.m_vNodes.size());
        l_oM.m_vNodes.push_back(l_oN);
    }
    l_oM.m_vScenes.push_back(l_oScene);
    l_oM.m_iScene = 0;
    return l_oM;
}

std::vector<sNodeHit> f_Shoot(const sModel& l_oM, glm::vec3 l_v3From, glm::vec3 l_v3Dir) {
    cPose l_oPose;
    l_oPose.f_Bind(&l_oM);
    l_oPose.f_Reset();
    l_oPose.f_UpdateWorld();
    return f_HitNodes(l_oM, l_oPose, l_v3From, l_v3Dir);
}

}  // namespace

int main() {
    const glm::vec3 l_v3In(0, 0, -1);
    {
        const sModel l_oM = f_Triangles({0.0f, 2.0f});
        const auto l_vHits = f_Shoot(l_oM, {0.2f, 0.2f, 5.0f}, l_v3In);
        f_Check(l_vHits.size() == 2 && l_vHits[0].m_iNode == 1 && l_vHits[1].m_iNode == 0, "the nearest node comes first");
        f_Check(l_vHits.size() == 2 && l_vHits[0].m_bSurface && std::fabs(l_vHits[0].m_fDistance - 3.0f) < 1e-4f, "at its surface, 3 away");
        f_Check(f_Shoot(l_oM, {0.2f, 0.2f, -5.0f}, {0, 0, 1}).size() == 2, "from behind too");
        f_Check(f_Shoot(l_oM, {5.0f, 5.0f, 5.0f}, l_v3In).empty(), "nothing beside it");
        f_Check(f_Shoot(l_oM, {0.2f, 0.2f, -5.0f}, l_v3In).empty(), "nothing behind the eye");
        const auto l_vBox = f_Shoot(l_oM, {0.9f, 0.9f, 5.0f}, l_v3In);
        f_Check(l_vBox.size() == 2 && !l_vBox[0].m_bSurface, "the box's empty corner is only a box hit");
    }
    {
        sModel l_oM = f_Triangles({0.0f});
        l_oM.m_vNodes[0].m_vInstances = {glm::translate(glm::mat4(1.0f), glm::vec3(10, 0, 0)), glm::translate(glm::mat4(1.0f), glm::vec3(20, 0, 1))};
        const auto l_vHits = f_Shoot(l_oM, {20.2f, 0.2f, 5.0f}, l_v3In);
        f_Check(l_vHits.size() == 1 && l_vHits[0].m_bSurface && std::fabs(l_vHits[0].m_fDistance - 4.0f) < 1e-4f, "an instance where it stands");
        f_Check(f_Shoot(l_oM, {0.2f, 0.2f, 5.0f}, l_v3In).empty(), "not where no instance is");
    }
    {
        sModel l_oM = f_Triangles({0.0f});
        l_oM.m_vMeshes[0].m_vPrimitives[0].m_vTargets.resize(1);
        const auto l_vHits = f_Shoot(l_oM, {0.9f, 0.9f, 5.0f}, l_v3In);
        f_Check(l_vHits.size() == 1 && l_vHits[0].m_bSurface, "a mesh that bends: its box counts as its surface");
    }
    std::printf("gltf_pick_test: %d checks, %d failed\n", g_iChecks, g_iFails);
    return g_iFails ? 1 : 0;
}
