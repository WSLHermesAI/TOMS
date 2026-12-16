// gltf_mesh_read.cpp -- a glTF file's meshes: triangles and lines as lists, flat normals, morph targets, bounds.
#include "gltf_read.h"

#include <algorithm>

namespace toms::gltf {

namespace {

// Strips and fans to lists.
std::vector<uint32_t> f_ToList(cgltf_primitive_type l_eType, const std::vector<uint32_t>& l_vIn, eTopology& l_eTopo) {
    std::vector<uint32_t> l_vOut;
    switch (l_eType) {
    case cgltf_primitive_type_triangle_strip:
        l_eTopo = eTopology::Triangles;
        for (size_t l_nI = 2; l_nI < l_vIn.size(); l_nI++) {
            if (l_nI % 2 == 0) l_vOut.insert(l_vOut.end(), {l_vIn[l_nI - 2], l_vIn[l_nI - 1], l_vIn[l_nI]});
            else l_vOut.insert(l_vOut.end(), {l_vIn[l_nI - 1], l_vIn[l_nI - 2], l_vIn[l_nI]});
        }
        return l_vOut;
    case cgltf_primitive_type_triangle_fan:
        l_eTopo = eTopology::Triangles;
        for (size_t l_nI = 2; l_nI < l_vIn.size(); l_nI++) l_vOut.insert(l_vOut.end(), {l_vIn[0], l_vIn[l_nI - 1], l_vIn[l_nI]});
        return l_vOut;
    case cgltf_primitive_type_line_strip:
    case cgltf_primitive_type_line_loop:
        l_eTopo = eTopology::Lines;
        for (size_t l_nI = 1; l_nI < l_vIn.size(); l_nI++) l_vOut.insert(l_vOut.end(), {l_vIn[l_nI - 1], l_vIn[l_nI]});
        if (l_eType == cgltf_primitive_type_line_loop && l_vIn.size() > 2) l_vOut.insert(l_vOut.end(), {l_vIn.back(), l_vIn.front()});
        return l_vOut;
    case cgltf_primitive_type_lines: l_eTopo = eTopology::Lines; return l_vIn;
    case cgltf_primitive_type_points: l_eTopo = eTopology::Points; return l_vIn;
    default: l_eTopo = eTopology::Triangles; return l_vIn;
    }
}

// No normals in the file: flat normals (the spec), so every triangle gets its own vertices.
template <class T> void f_Expand(std::vector<T>& l_vV, const std::vector<uint32_t>& l_vIdx) {
    if (l_vV.empty()) return;
    std::vector<T> l_vOut(l_vIdx.size());
    for (size_t l_nI = 0; l_nI < l_vIdx.size(); l_nI++) l_vOut[l_nI] = l_vV[l_vIdx[l_nI]];
    l_vV.swap(l_vOut);
}
void f_FlatNormals(sPrimitive& l_oP) {
    f_Expand(l_oP.m_vPosition, l_oP.m_vIndices);
    f_Expand(l_oP.m_vTangent, l_oP.m_vIndices);
    f_Expand(l_oP.m_vUv0, l_oP.m_vIndices);
    f_Expand(l_oP.m_vUv1, l_oP.m_vIndices);
    f_Expand(l_oP.m_vColor, l_oP.m_vIndices);
    f_Expand(l_oP.m_vJoints, l_oP.m_vIndices);
    f_Expand(l_oP.m_vWeights, l_oP.m_vIndices);
    for (sMorphTarget& l_oT : l_oP.m_vTargets) {
        f_Expand(l_oT.m_vPosition, l_oP.m_vIndices);
        f_Expand(l_oT.m_vNormal, l_oP.m_vIndices);
        f_Expand(l_oT.m_vTangent, l_oP.m_vIndices);
    }
    l_oP.m_vNormal.assign(l_oP.m_vPosition.size(), glm::vec3(0, 0, 1));
    for (size_t l_nI = 0; l_nI + 2 < l_oP.m_vPosition.size(); l_nI += 3) {
        const glm::vec3 l_v3N = glm::cross(l_oP.m_vPosition[l_nI + 1] - l_oP.m_vPosition[l_nI], l_oP.m_vPosition[l_nI + 2] - l_oP.m_vPosition[l_nI]);
        const float l_fL = glm::length(l_v3N);
        const glm::vec3 l_v3Nn = l_fL > 0 ? l_v3N / l_fL : glm::vec3(0, 0, 1);
        l_oP.m_vNormal[l_nI] = l_oP.m_vNormal[l_nI + 1] = l_oP.m_vNormal[l_nI + 2] = l_v3Nn;
    }
    for (uint32_t l_uI = 0; l_uI < (uint32_t)l_oP.m_vIndices.size(); l_uI++) l_oP.m_vIndices[l_uI] = l_uI;
}

void f_ReadAttribute(const cgltf_attribute& l_oA, sPrimitive& l_oP) {
    switch (l_oA.type) {
    case cgltf_attribute_type_position: l_oP.m_vPosition = f_Vectors<glm::vec3>(l_oA.data, 3); break;
    case cgltf_attribute_type_normal: l_oP.m_vNormal = f_Vectors<glm::vec3>(l_oA.data, 3); break;
    case cgltf_attribute_type_tangent: l_oP.m_vTangent = f_Vectors<glm::vec4>(l_oA.data, 4, 1.0f); break;
    case cgltf_attribute_type_texcoord:
        if (l_oA.index == 0) l_oP.m_vUv0 = f_Vectors<glm::vec2>(l_oA.data, 2);
        else if (l_oA.index == 1) l_oP.m_vUv1 = f_Vectors<glm::vec2>(l_oA.data, 2);
        break;
    case cgltf_attribute_type_color:
        if (l_oA.index == 0) l_oP.m_vColor = f_Vectors<glm::vec4>(l_oA.data, 4, 1.0f);   // rgb: alpha stays 1
        break;
    case cgltf_attribute_type_joints:
        if (l_oA.index == 0) l_oP.m_vJoints = f_Vectors<glm::vec4>(l_oA.data, 4);
        break;
    case cgltf_attribute_type_weights:
        if (l_oA.index == 0) l_oP.m_vWeights = f_Vectors<glm::vec4>(l_oA.data, 4);
        break;
    default: break;
    }
}

}  // namespace

void f_ReadMeshes(const cgltf_data* l_pD, sModel& l_oM) {
    l_oM.m_vMeshes.resize(l_pD->meshes_count);
    for (size_t l_nI = 0; l_nI < l_pD->meshes_count; l_nI++) {
        const cgltf_mesh& l_oS = l_pD->meshes[l_nI];
        sMesh& l_oO = l_oM.m_vMeshes[l_nI];
        l_oO.m_strName = l_oS.name ? l_oS.name : "";
        l_oO.m_vWeights.assign(l_oS.weights, l_oS.weights + l_oS.weights_count);
        for (size_t l_nT = 0; l_nT < l_oS.target_names_count; l_nT++) l_oO.m_vTargetNames.push_back(l_oS.target_names[l_nT]);
        for (size_t l_nPi = 0; l_nPi < l_oS.primitives_count; l_nPi++) {
            const cgltf_primitive& l_oSp = l_oS.primitives[l_nPi];
            if (l_oSp.has_draco_mesh_compression) {
                l_oM.m_vWarnings.push_back("mesh '" + l_oO.m_strName + "': a Draco-compressed primitive is skipped");
                continue;
            }
            sPrimitive l_oP;
            l_oP.m_iMaterial = f_IndexOf(l_oSp.material, l_pD->materials);
            for (size_t l_nA = 0; l_nA < l_oSp.attributes_count; l_nA++) f_ReadAttribute(l_oSp.attributes[l_nA], l_oP);
            if (l_oP.m_vPosition.empty()) continue;
            std::vector<uint32_t> l_vIdx;
            if (l_oSp.indices) {
                l_vIdx.resize(l_oSp.indices->count);
                for (size_t l_nK = 0; l_nK < l_vIdx.size(); l_nK++) l_vIdx[l_nK] = (uint32_t)cgltf_accessor_read_index(l_oSp.indices, l_nK);
            } else {
                l_vIdx.resize(l_oP.m_vPosition.size());
                for (uint32_t l_uK = 0; l_uK < (uint32_t)l_vIdx.size(); l_uK++) l_vIdx[l_uK] = l_uK;
            }
            l_oP.m_vIndices = f_ToList(l_oSp.type, l_vIdx, l_oP.m_eTopology);
            for (size_t l_nT = 0; l_nT < l_oSp.targets_count; l_nT++) {
                sMorphTarget l_oMt;
                for (size_t l_nA = 0; l_nA < l_oSp.targets[l_nT].attributes_count; l_nA++) {
                    const cgltf_attribute& l_oTa = l_oSp.targets[l_nT].attributes[l_nA];
                    if (l_oTa.type == cgltf_attribute_type_position) l_oMt.m_vPosition = f_Vectors<glm::vec3>(l_oTa.data, 3);
                    else if (l_oTa.type == cgltf_attribute_type_normal) l_oMt.m_vNormal = f_Vectors<glm::vec3>(l_oTa.data, 3);
                    else if (l_oTa.type == cgltf_attribute_type_tangent) l_oMt.m_vTangent = f_Vectors<glm::vec3>(l_oTa.data, 3);
                }
                l_oP.m_vTargets.push_back(std::move(l_oMt));
            }
            if (l_oP.m_vNormal.empty() && l_oP.m_eTopology == eTopology::Triangles) f_FlatNormals(l_oP);
            l_oP.m_v3BoundsMin = l_oP.m_v3BoundsMax = l_oP.m_vPosition[0];
            for (const glm::vec3& l_v3V : l_oP.m_vPosition) {
                l_oP.m_v3BoundsMin = glm::min(l_oP.m_v3BoundsMin, l_v3V);
                l_oP.m_v3BoundsMax = glm::max(l_oP.m_v3BoundsMax, l_v3V);
            }
            l_oO.m_vPrimitives.push_back(std::move(l_oP));
        }
        size_t l_nTargets = 0;
        for (const sPrimitive& l_oP : l_oO.m_vPrimitives) l_nTargets = std::max(l_nTargets, l_oP.m_vTargets.size());
        l_oO.m_vWeights.resize(l_nTargets, 0.0f);
    }
}

}  // namespace toms::gltf
