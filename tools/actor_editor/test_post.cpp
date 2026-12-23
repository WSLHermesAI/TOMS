// test_post.cpp -- see test_post.h.
#include "test_post.h"

#include <cfloat>
#include <cmath>
#include <utility>

namespace toms::next {

namespace {

constexpr int g_iSides = 20;

// A round shape turned about +Y from rings (height, radius)
gltf::sPrimitive f_Turned(const std::vector<glm::vec2>& l_vRings, int l_iMaterial) {
    gltf::sPrimitive l_oP;
    l_oP.m_iMaterial = l_iMaterial;
    l_oP.m_v3BoundsMin = glm::vec3(FLT_MAX);
    l_oP.m_v3BoundsMax = glm::vec3(-FLT_MAX);
    for (size_t l_nR = 0; l_nR < l_vRings.size(); l_nR++) {
        const glm::vec2 l_v2A = l_vRings[l_nR ? l_nR - 1 : 0], l_v2B = l_vRings[l_nR + 1 < l_vRings.size() ? l_nR + 1 : l_nR];
        const glm::vec2 l_v2N = glm::normalize(glm::vec2(l_v2B.x - l_v2A.x, l_v2A.y - l_v2B.y) + glm::vec2(1e-6f, 0.0f));   // out, up
        for (int l_iK = 0; l_iK <= g_iSides; l_iK++) {
            const float l_fA = 6.2831853f * (float)l_iK / g_iSides, l_fC = std::cos(l_fA), l_fS = std::sin(l_fA);
            const glm::vec3 l_v3P(l_fC * l_vRings[l_nR].y, l_vRings[l_nR].x, l_fS * l_vRings[l_nR].y);
            l_oP.m_vPosition.push_back(l_v3P);
            l_oP.m_vNormal.push_back(glm::normalize(glm::vec3(l_fC * l_v2N.x, l_v2N.y, l_fS * l_v2N.x)));
            l_oP.m_v3BoundsMin = glm::min(l_oP.m_v3BoundsMin, l_v3P);
            l_oP.m_v3BoundsMax = glm::max(l_oP.m_v3BoundsMax, l_v3P);
        }
    }
    for (uint32_t l_uR = 0; l_uR + 1 < (uint32_t)l_vRings.size(); l_uR++)
        for (uint32_t l_uK = 0; l_uK < (uint32_t)g_iSides; l_uK++) {
            const uint32_t l_uA = l_uR * (g_iSides + 1) + l_uK, l_uB = l_uA + g_iSides + 1;
            l_oP.m_vIndices.insert(l_oP.m_vIndices.end(), {l_uA, l_uB, l_uA + 1, l_uA + 1, l_uB, l_uB + 1});
        }
    return l_oP;
}

gltf::sMaterial f_Paint(const char* l_pszName, const glm::vec4& l_v4Color) {
    gltf::sMaterial l_oM;
    l_oM.m_strName = l_pszName;
    l_oM.m_v4BaseColor = l_v4Color;
    l_oM.m_fMetallic = 0.0f;
    l_oM.m_fRoughness = 0.8f;
    l_oM.m_bDoubleSided = true;
    return l_oM;
}

}  // namespace

std::shared_ptr<const gltf::sModel> f_MakeTestPost() {
    auto l_spM = std::make_shared<gltf::sModel>();
    l_spM->m_vMaterials = {f_Paint("wood", {0.42f, 0.24f, 0.11f, 1.0f}), f_Paint("ball", {0.75f, 0.12f, 0.08f, 1.0f})};
    gltf::sMesh l_oMesh;
    l_oMesh.m_strName = "post";
    l_oMesh.m_vPrimitives.push_back(f_Turned({{0.0f, 0.0f}, {0.0f, 0.2f}, {0.04f, 0.2f}, {0.05f, 0.07f}, {0.4f, 0.07f}, {0.42f, 0.17f}, {0.74f, 0.17f}, {0.76f, 0.05f}, {0.8f, 0.05f}}, 0));
    std::vector<glm::vec2> l_vBall;
    for (int l_iR = 0; l_iR <= 12; l_iR++) {
        const float l_fT = 3.14159265f * (float)l_iR / 12.0f;
        l_vBall.push_back({0.88f - 0.12f * std::cos(l_fT), 0.12f * std::sin(l_fT)});
    }
    l_oMesh.m_vPrimitives.push_back(f_Turned(l_vBall, 1));
    l_spM->m_vMeshes.push_back(std::move(l_oMesh));
    gltf::sNode l_oNode;
    l_oNode.m_strName = "post";
    l_oNode.m_iMesh = 0;
    l_spM->m_vNodes.push_back(l_oNode);
    l_spM->m_vScenes.push_back({"post", {0}});
    return l_spM;
}

}  // namespace toms::next
