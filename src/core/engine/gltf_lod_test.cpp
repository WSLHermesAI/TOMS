// gltf_lod_test.cpp -- cMeshLods and f_PickLod (gltf/gltf_lod.h), f_PixelsPerUnit (view_box.h): a detailed ball gets lighter
// copies that stay a ball; what must not be touched is not; far things get light copies, near ones the full mesh. 0 on success.
#include "gltf/gltf_lod.h"
#include "view_box.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <cstdio>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

using namespace toms::gltf;

// A ball of radius 1: l_iN x 2 l_iN squares, a texture seam down one side
static sPrimitive f_Ball(int l_iN) {
    sPrimitive l_oP;
    for (int l_iY = 0; l_iY <= l_iN; l_iY++)
        for (int l_iX = 0; l_iX <= 2 * l_iN; l_iX++) {
            const float l_fA = 3.14159265f * (float)l_iY / (float)l_iN, l_fB = 3.14159265f * (float)(l_iX % (2 * l_iN)) / (float)l_iN;
            const glm::vec3 l_v3P(std::sin(l_fA) * std::cos(l_fB), std::cos(l_fA), std::sin(l_fA) * std::sin(l_fB));
            l_oP.m_vPosition.push_back(l_v3P);
            l_oP.m_vNormal.push_back(l_v3P);
            l_oP.m_vUv0.push_back({(float)l_iX / (float)(2 * l_iN), (float)l_iY / (float)l_iN});
        }
    const uint32_t l_uRow = (uint32_t)(2 * l_iN + 1);
    for (uint32_t l_uY = 0; l_uY < (uint32_t)l_iN; l_uY++)
        for (uint32_t l_uX = 0; l_uX + 1 < l_uRow; l_uX++) {
            const uint32_t l_uA = l_uY * l_uRow + l_uX;
            for (uint32_t l_uI : {l_uA, l_uA + 1, l_uA + l_uRow, l_uA + 1, l_uA + l_uRow + 1, l_uA + l_uRow}) l_oP.m_vIndices.push_back(l_uI);
        }
    return l_oP;
}

int main() {
    const cMeshLods l_oMake;
    sPrimitive l_oBall = f_Ball(80);   // 25,600 triangles
    const size_t l_nFull = l_oBall.m_vIndices.size();
    l_oMake.f_Make(l_oBall);
    CHECK(l_oBall.m_vLods.size() >= 2, "a detailed ball: at least two lighter copies");
    CHECK(l_oBall.m_vIndices.size() == l_nFull, "the full mesh stays");
    CHECK(!l_oBall.m_vShadowLods.empty() && l_oBall.m_vShadowLods.back().m_vIndices.size() < l_oBall.m_vLods.front().m_vIndices.size(), "its shadow's copies get lighter still");
    for (const sMeshLod& l_oL : l_oBall.m_vShadowLods)
        for (uint32_t l_uI : l_oL.m_vIndices) if (l_uI >= l_oBall.m_vPosition.size()) { CHECK(false, "a shadow copy uses the mesh's points"); break; }
    size_t l_nBefore = l_nFull;
    float l_fBefore = 0.0f;
    for (const sMeshLod& l_oL : l_oBall.m_vLods) {
        CHECK(l_oL.m_vIndices.size() % 3 == 0 && l_oL.m_vIndices.size() * 10 <= l_nBefore * 7, "each copy lighter than the one before");
        CHECK(l_oL.m_fError >= l_fBefore && l_oL.m_fError < 0.2f, "its error grows, and stays small");
        l_nBefore = l_oL.m_vIndices.size();
        l_fBefore = l_oL.m_fError;
        float l_fArea = 0.0f;
        bool l_bIn = true;
        for (size_t l_nI = 0; l_nI + 2 < l_oL.m_vIndices.size(); l_nI += 3) {
            glm::vec3 l_arrP[3];
            for (size_t l_nK = 0; l_nK < 3; l_nK++) {
                const uint32_t l_uI = l_oL.m_vIndices[l_nI + l_nK];
                l_bIn = l_bIn && l_uI < l_oBall.m_vPosition.size();
                if (l_bIn) l_arrP[l_nK] = l_oBall.m_vPosition[l_uI];
            }
            if (l_bIn) l_fArea += glm::length(glm::cross(l_arrP[1] - l_arrP[0], l_arrP[2] - l_arrP[0])) * 0.5f;
        }
        CHECK(l_bIn, "its triangles use the mesh's points");
        CHECK(std::fabs(l_fArea - 12.566f) < 0.6f, "still a whole ball");
    }

    sPrimitive l_oSmall = f_Ball(10), l_oMorph = f_Ball(80), l_oPainted = f_Ball(80), l_oBones = f_Ball(80);
    l_oMorph.m_vTargets.emplace_back();
    l_oPainted.m_vColor.resize(l_oPainted.m_vPosition.size());
    l_oBones.m_vJoints.resize(l_oBones.m_vPosition.size());
    l_oBones.m_vWeights.resize(l_oBones.m_vPosition.size());
    for (sPrimitive* l_pP : {&l_oSmall, &l_oMorph, &l_oPainted, &l_oBones}) {
        l_oMake.f_Make(*l_pP);
        CHECK(l_pP->m_vLods.empty() && l_pP->m_vShadowLods.empty(), "small, morphing, painted or with bones: as it is");
    }
    sModel l_oModel;
    l_oModel.m_vMaterials.resize(2);
    l_oModel.m_vMaterials[1].m_eAlphaMode = eAlphaMode::Mask;
    l_oModel.m_vMeshes.resize(1);
    for (int l_iK = 0; l_iK < 2; l_iK++) { l_oModel.m_vMeshes[0].m_vPrimitives.push_back(f_Ball(80)); l_oModel.m_vMeshes[0].m_vPrimitives.back().m_iMaterial = l_iK; }
    l_oMake.f_Run(l_oModel);
    CHECK(!l_oModel.m_vMeshes[0].m_vPrimitives[0].m_vLods.empty() && l_oModel.m_vMeshes[0].m_vPrimitives[1].m_vLods.empty(), "solid: lighter copies; leaves: none");

    const std::vector<sMeshLod> l_vLods = {{{}, 0.01f}, {{}, 0.05f}};
    CHECK(f_PickLod(l_vLods, 1000.0f, 1.0f) == -1, "near: the full mesh");
    CHECK(f_PickLod(l_vLods, 50.0f, 1.0f) == 0 && f_PickLod(l_vLods, 10.0f, 1.0f) == 1, "farther: lighter");
    CHECK(f_PickLod(l_vLods, 0.001f, 0.0f) == -1 && f_PickLod({}, 1.0f, 1.0f) == -1, "none allowed, or none made: the full mesh");

    // 90 degrees, 1000 pixels high: at 10 m a metre is 50 pixels
    const glm::mat4 l_mat4P = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 100.0f);
    CHECK(std::fabs(toms::f_PixelsPerUnit(l_mat4P, glm::vec3(-1, -1, -12), glm::vec3(1, 1, -10), 1000.0f) - 50.0f) < 0.1f, "pixels a metre at the box's near side");
    CHECK(toms::f_PixelsPerUnit(l_mat4P, glm::vec3(-1), glm::vec3(1), 1000.0f) > 1e6f, "the eye in the box: as near as can be");
    const glm::mat4 l_mat4O = glm::ortho(-5.0f, 5.0f, -5.0f, 5.0f, 0.0f, 100.0f);
    CHECK(std::fabs(toms::f_PixelsPerUnit(l_mat4O, glm::vec3(-1, -1, -90), glm::vec3(1, 1, -80), 1000.0f) - 100.0f) < 0.1f, "a sun's shadow picture: the same everywhere");

    if (g_iFail == 0) std::printf("gltf_lod_test: all passed\n");
    return g_iFail == 0 ? 0 : 1;
}
