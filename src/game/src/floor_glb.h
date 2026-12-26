// floor_glb.h -- the parts a floor's model is made of, and the .glb they are written to in memory (floor_mesh.h, floor_relief.h).
#pragma once
#include <glm/glm.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace toms::next {

// Triangles of one material
struct sPart {
    std::vector<glm::vec3> m_vPos, m_vNor, m_vCol;   // m_vCol: each vertex's colour, written only when one is not white
    std::vector<glm::vec4> m_vTan;
    std::vector<glm::vec2> m_vUv;
    std::vector<uint32_t> m_vIdx;

    // Four corners round a quad facing `normal` (turned so its triangles face it: glTF fronts are counter-clockwise).
    void f_Quad(glm::vec3 l_arrP[4], const glm::vec3& l_v3N, const glm::vec3& l_v3T, glm::vec2 l_arrUv[4], const glm::vec3& l_v3Color = glm::vec3(1.0f));
    uint32_t f_Point(const glm::vec3& l_v3P, const glm::vec3& l_v3N, const glm::vec3& l_v3T, const glm::vec2& l_v2Uv, const glm::vec3& l_v3Color = glm::vec3(1.0f));
    void f_Triangle(uint32_t l_uA, uint32_t l_uB, uint32_t l_uC, const glm::vec3& l_v3Facing);
};

// A part as it is written: its material, and the mesh (a node each) it belongs to
struct sPartOut {
    const sPart* m_pPart = nullptr;
    std::string m_strMaterial, m_strColorFile, m_strNormalFile;   // (files beside the model's folder)
    glm::vec3 m_v3Color{1.0f}, m_v3Glow{0.0f};
    float m_fRoughness = 0.85f;
    int m_iMesh = 0;
    std::string m_strRoughFile = {}, m_strOcclusionFile = {};   // (none for a floor: ground_mesh.h)
};

// The .glb: a mesh and a root node for each of the names that has a part.
std::string f_WriteGlb(const std::vector<sPartOut>& l_vParts, const std::vector<std::string>& l_vMeshNames);

}  // namespace toms::next
