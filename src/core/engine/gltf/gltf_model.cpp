// gltf_model.cpp -- a read model: what it holds, a transform, a primitive with its morph targets. See gltf_model.h.
#include "gltf_model.h"

namespace toms::gltf {

size_t sModel::f_VertexCount() const {
    size_t l_nN = 0;
    for (const sMesh& l_oM : m_vMeshes)
        for (const sPrimitive& l_oP : l_oM.m_vPrimitives) l_nN += l_oP.m_vPosition.size();
    return l_nN;
}

size_t sModel::f_Bytes() const {
    const auto l_fnOf = [](const auto& l_vV) { return l_vV.size() * sizeof(l_vV[0]); };
    size_t l_nN = 0;
    for (const sImage& l_oI : m_vImages) l_nN += l_oI.m_vRgba.size() + l_oI.m_vGpuFile.size();
    for (const sMesh& l_oM : m_vMeshes)
        for (const sPrimitive& l_oP : l_oM.m_vPrimitives) {
            l_nN += l_fnOf(l_oP.m_vPosition) + l_fnOf(l_oP.m_vNormal) + l_fnOf(l_oP.m_vTangent) + l_fnOf(l_oP.m_vUv0) + l_fnOf(l_oP.m_vUv1) + l_fnOf(l_oP.m_vColor) +
                    l_fnOf(l_oP.m_vJoints) + l_fnOf(l_oP.m_vWeights) + l_fnOf(l_oP.m_vIndices);
            for (const std::vector<sMeshLod>* l_pLods : {&l_oP.m_vLods, &l_oP.m_vShadowLods})
                for (const sMeshLod& l_oL : *l_pLods) l_nN += l_fnOf(l_oL.m_vIndices);
        }
    for (const sAnimation& l_oA : m_vAnimations)
        for (const sSampler& l_oS : l_oA.m_vSamplers) l_nN += l_fnOf(l_oS.m_vInput) + l_fnOf(l_oS.m_vOutput);
    return l_nN;
}

size_t sModel::f_TriangleCount() const {
    size_t l_nN = 0;
    for (const sMesh& l_oM : m_vMeshes)
        for (const sPrimitive& l_oP : l_oM.m_vPrimitives)
            if (l_oP.m_eTopology == eTopology::Triangles) l_nN += l_oP.m_vIndices.size() / 3;
    return l_nN;
}

size_t sModel::f_MorphTargetCount() const {
    size_t l_nN = 0;
    for (const sMesh& l_oM : m_vMeshes) l_nN += l_oM.m_vWeights.size();
    return l_nN;
}

size_t sModel::f_InstanceCount() const {
    size_t l_nN = 0;
    for (const sNode& l_oNode : m_vNodes) l_nN += l_oNode.m_vInstances.size();
    return l_nN;
}

glm::mat4 f_ComposeTRS(const glm::vec3& l_v3T, const glm::quat& l_qR, const glm::vec3& l_v3S) {
    glm::mat4 l_mat4M = glm::mat4_cast(l_qR);
    l_mat4M[0] *= l_v3S.x;
    l_mat4M[1] *= l_v3S.y;
    l_mat4M[2] *= l_v3S.z;
    l_mat4M[3] = glm::vec4(l_v3T, 1.0f);
    return l_mat4M;
}

void f_Morph(const sPrimitive& l_oP, const std::vector<float>& l_vWeights, std::vector<glm::vec3>& l_vPosition,
           std::vector<glm::vec3>& l_vNormal, std::vector<glm::vec4>& l_vTangent) {
    l_vPosition = l_oP.m_vPosition;
    l_vNormal = l_oP.m_vNormal;
    l_vTangent = l_oP.m_vTangent;
    for (size_t l_nT = 0; l_nT < l_oP.m_vTargets.size() && l_nT < l_vWeights.size(); l_nT++) {
        const float l_fW = l_vWeights[l_nT];
        if (l_fW == 0.0f) continue;
        const sMorphTarget& l_oMt = l_oP.m_vTargets[l_nT];
        for (size_t l_nI = 0; l_nI < l_oMt.m_vPosition.size() && l_nI < l_vPosition.size(); l_nI++) l_vPosition[l_nI] += l_fW * l_oMt.m_vPosition[l_nI];
        for (size_t l_nI = 0; l_nI < l_oMt.m_vNormal.size() && l_nI < l_vNormal.size(); l_nI++) l_vNormal[l_nI] += l_fW * l_oMt.m_vNormal[l_nI];
        for (size_t l_nI = 0; l_nI < l_oMt.m_vTangent.size() && l_nI < l_vTangent.size(); l_nI++) l_vTangent[l_nI] += glm::vec4(l_fW * l_oMt.m_vTangent[l_nI], 0.0f);
    }
    for (glm::vec3& l_v3N : l_vNormal) {
        const float l_fL = glm::length(l_v3N);
        if (l_fL > 0) l_v3N /= l_fL;
    }
}

}  // namespace toms::gltf
