// floor_glb.cpp -- see floor_glb.h.
#include "floor_glb.h"

#include "field_keys.h"    // toms::field: every data field by its constant

#include <json.hpp>

#include <algorithm>
#include <utility>

namespace toms::next {

void sPart::f_Quad(glm::vec3 l_arrP[4], const glm::vec3& l_v3N, const glm::vec3& l_v3T, glm::vec2 l_arrUv[4], const glm::vec3& l_v3Color) {
    if (glm::dot(glm::cross(l_arrP[1] - l_arrP[0], l_arrP[2] - l_arrP[0]), l_v3N) < 0.0f) {
        std::swap(l_arrP[1], l_arrP[3]);
        std::swap(l_arrUv[1], l_arrUv[3]);
    }
    const uint32_t l_uBase = (uint32_t)m_vPos.size();
    for (int l_iI = 0; l_iI < 4; l_iI++) f_Point(l_arrP[l_iI], l_v3N, l_v3T, l_arrUv[l_iI], l_v3Color);
    for (uint32_t l_uI : {0u, 1u, 2u, 0u, 2u, 3u}) m_vIdx.push_back(l_uBase + l_uI);
}

uint32_t sPart::f_Point(const glm::vec3& l_v3P, const glm::vec3& l_v3N, const glm::vec3& l_v3T, const glm::vec2& l_v2Uv, const glm::vec3& l_v3Color) {
    m_vPos.push_back(l_v3P);
    m_vNor.push_back(l_v3N);
    m_vTan.push_back(glm::vec4(l_v3T, 1.0f));
    m_vUv.push_back(l_v2Uv);
    m_vCol.push_back(l_v3Color);
    return (uint32_t)m_vPos.size() - 1;
}

void sPart::f_Triangle(uint32_t l_uA, uint32_t l_uB, uint32_t l_uC, const glm::vec3& l_v3Facing) {
    if (glm::dot(glm::cross(m_vPos[l_uB] - m_vPos[l_uA], m_vPos[l_uC] - m_vPos[l_uA]), l_v3Facing) < 0.0f) std::swap(l_uB, l_uC);
    for (uint32_t l_uI : {l_uA, l_uB, l_uC}) m_vIdx.push_back(l_uI);
}

std::string f_WriteGlb(const std::vector<sPartOut>& l_vParts, const std::vector<std::string>& l_vMeshNames) {
    // one buffer, a primitive per part, the textures by file
    std::string l_strBin;
    std::vector<nlohmann::json> l_vPrims(l_vMeshNames.size(), nlohmann::json::array());
    nlohmann::json l_jViews = nlohmann::json::array(), l_jAcc = nlohmann::json::array(),
                   l_jMats = nlohmann::json::array(), l_jImages = nlohmann::json::array(), l_jTex = nlohmann::json::array();
    auto l_fnAdd = [&](const void* l_pData, size_t l_nBytes, int l_iTarget, size_t l_nCount, const char* l_pszType, int l_iComp) {
        while (l_strBin.size() % 4) l_strBin.push_back('\0');
        l_jViews.push_back({{toms::field::g_pszBuffer, 0}, {toms::field::g_pszByteOffset, l_strBin.size()}, {toms::field::g_pszByteLength, l_nBytes}, {toms::field::g_pszTarget, l_iTarget}});
        l_strBin.append((const char*)l_pData, l_nBytes);
        l_jAcc.push_back({{toms::field::g_pszBufferView, l_jViews.size() - 1}, {toms::field::g_pszComponentType, l_iComp}, {toms::field::g_pszCount, l_nCount}, {toms::field::g_pszType, l_pszType}});
        return (int)l_jAcc.size() - 1;
    };
    for (const sPartOut& l_oPart : l_vParts) {
        const sPart* const l_pPart = l_oPart.m_pPart;
        if (!l_pPart || l_pPart->m_vIdx.empty()) continue;
        glm::vec3 l_v3Min(1e30f), l_v3Max(-1e30f);
        for (const glm::vec3& l_v3P : l_pPart->m_vPos) { l_v3Min = glm::min(l_v3Min, l_v3P); l_v3Max = glm::max(l_v3Max, l_v3P); }
        const size_t l_nN = l_pPart->m_vPos.size();
        const int l_iPos = l_fnAdd(l_pPart->m_vPos.data(), l_nN * sizeof(glm::vec3), 34962, l_nN, "VEC3", 5126);
        l_jAcc[(size_t)l_iPos][toms::field::g_pszMin] = {l_v3Min.x, l_v3Min.y, l_v3Min.z};
        l_jAcc[(size_t)l_iPos][toms::field::g_pszMax] = {l_v3Max.x, l_v3Max.y, l_v3Max.z};
        const int l_iNor = l_fnAdd(l_pPart->m_vNor.data(), l_nN * sizeof(glm::vec3), 34962, l_nN, "VEC3", 5126);
        const int l_iTan = l_fnAdd(l_pPart->m_vTan.data(), l_nN * sizeof(glm::vec4), 34962, l_nN, "VEC4", 5126);
        const int l_iUv = l_fnAdd(l_pPart->m_vUv.data(), l_nN * sizeof(glm::vec2), 34962, l_nN, "VEC2", 5126);
        nlohmann::json l_jAttr = {{toms::field::g_pszPOSITION, l_iPos}, {toms::field::g_pszNORMAL, l_iNor}, {toms::field::g_pszTANGENT, l_iTan}, {toms::field::g_pszTEXCOORD0, l_iUv}};
        if (std::any_of(l_pPart->m_vCol.begin(), l_pPart->m_vCol.end(), [](const glm::vec3& l_v3C) { return l_v3C != glm::vec3(1.0f); }))
            l_jAttr[toms::field::g_pszCOLOR0] = l_fnAdd(l_pPart->m_vCol.data(), l_nN * sizeof(glm::vec3), 34962, l_nN, "VEC3", 5126);
        const int l_iIdx = l_fnAdd(l_pPart->m_vIdx.data(), l_pPart->m_vIdx.size() * 4, 34963, l_pPart->m_vIdx.size(), "SCALAR", 5125);
        const size_t l_nImg = l_jImages.size();
        for (const std::string& l_strFile : {l_oPart.m_strColorFile, l_oPart.m_strNormalFile, l_oPart.m_strRoughFile, l_oPart.m_strOcclusionFile}) {
            if (l_strFile.empty()) continue;
            l_jTex.push_back({{toms::field::g_pszSource, l_jImages.size()}, {toms::field::g_pszSampler, 0}});
            l_jImages.push_back({{toms::field::g_pszUri, l_strFile}});
        }
        const glm::vec3& l_v3C = l_oPart.m_v3Color;
        nlohmann::json l_jM = {{toms::field::g_pszName, l_oPart.m_strMaterial},
                               {toms::field::g_pszPbrMetallicRoughness, {{toms::field::g_pszBaseColorTexture, {{toms::field::g_pszIndex, l_nImg}}}, {toms::field::g_pszBaseColorFactor, {l_v3C.r, l_v3C.g, l_v3C.b, 1.0f}},
                                                                         {toms::field::g_pszMetallicFactor, 0.0}, {toms::field::g_pszRoughnessFactor, l_oPart.m_fRoughness}}},
                               {toms::field::g_pszNormalTexture, {{toms::field::g_pszIndex, l_nImg + 1}}}};
        if (glm::length(l_oPart.m_v3Glow) > 0.0f) {
            l_jM[toms::field::g_pszEmissiveFactor] = {l_oPart.m_v3Glow.r, l_oPart.m_v3Glow.g, l_oPart.m_v3Glow.b};
            l_jM[toms::field::g_pszEmissiveTexture] = {{toms::field::g_pszIndex, l_nImg}};
        }
        if (!l_oPart.m_strRoughFile.empty()) l_jM[toms::field::g_pszPbrMetallicRoughness][toms::field::g_pszMetallicRoughnessTexture] = {{toms::field::g_pszIndex, l_nImg + 2}};
        if (!l_oPart.m_strOcclusionFile.empty()) l_jM[toms::field::g_pszOcclusionTexture] = {{toms::field::g_pszIndex, l_nImg + 3}};
        l_jMats.push_back(l_jM);
        l_vPrims[(size_t)l_oPart.m_iMesh].push_back({{toms::field::g_pszAttributes, l_jAttr}, {toms::field::g_pszIndices, l_iIdx}, {toms::field::g_pszMaterial, l_jMats.size() - 1}});
    }
    while (l_strBin.size() % 4) l_strBin.push_back('\0');
    nlohmann::json l_jNodes = nlohmann::json::array(), l_jMeshes = nlohmann::json::array(), l_jRoots = nlohmann::json::array();
    for (size_t l_nM = 0; l_nM < l_vMeshNames.size(); l_nM++) {
        if (l_vPrims[l_nM].empty()) continue;
        l_jMeshes.push_back({{toms::field::g_pszName, l_vMeshNames[l_nM]}, {toms::field::g_pszPrimitives, l_vPrims[l_nM]}});
        l_jNodes.push_back({{toms::field::g_pszMesh, l_jMeshes.size() - 1}, {toms::field::g_pszName, l_vMeshNames[l_nM]}});
        l_jRoots.push_back(l_jNodes.size() - 1);
    }
    const nlohmann::json l_jG = {
        {toms::field::g_pszAsset, {{toms::field::g_pszVersion, "2.0"}, {toms::field::g_pszGenerator, "TOMS floor_glb.cpp"}}},
        {toms::field::g_pszScene, 0}, {toms::field::g_pszScenes, {{{toms::field::g_pszNodes, l_jRoots}}}}, {toms::field::g_pszNodes, l_jNodes},
        {toms::field::g_pszMeshes, l_jMeshes},
        {toms::field::g_pszBuffers, {{{toms::field::g_pszByteLength, l_strBin.size()}}}},
        {toms::field::g_pszBufferViews, l_jViews}, {toms::field::g_pszAccessors, l_jAcc}, {toms::field::g_pszMaterials, l_jMats},
        {toms::field::g_pszSamplers, {{{toms::field::g_pszMagFilter, 9729}, {toms::field::g_pszMinFilter, 9987}, {toms::field::g_pszWrapS, 10497}, {toms::field::g_pszWrapT, 10497}}}},
        {toms::field::g_pszImages, l_jImages}, {toms::field::g_pszTextures, l_jTex}};
    std::string l_strJson = l_jG.dump();
    while (l_strJson.size() % 4) l_strJson.push_back(' ');
    // the header, the JSON chunk, the BIN chunk (little-endian)
    std::string l_strOut;
    auto l_fnU32 = [&](uint32_t l_uV) { l_strOut.append((const char*)&l_uV, 4); };
    l_fnU32(0x46546C67u);   // "glTF"
    l_fnU32(2u);
    l_fnU32((uint32_t)(12 + 8 + l_strJson.size() + 8 + l_strBin.size()));
    l_fnU32((uint32_t)l_strJson.size());
    l_fnU32(0x4E4F534Au);   // "JSON"
    l_strOut += l_strJson;
    l_fnU32((uint32_t)l_strBin.size());
    l_fnU32(0x004E4942u);   // "BIN"
    l_strOut += l_strBin;
    return l_strOut;
}

}  // namespace toms::next
