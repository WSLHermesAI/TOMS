// gltf_lod.cpp -- cMeshLods (gltf_lod.h).
#include "gltf_lod.h"

#include <meshoptimizer.h>

#include <algorithm>

namespace toms::gltf {

bool cMeshLods::f_Wants(const sPrimitive& l_oP) const {
    return l_oP.m_eTopology == eTopology::Triangles && l_oP.m_vIndices.size() >= m_nMinTriangles * 3 && l_oP.m_vNormal.size() == l_oP.m_vPosition.size() &&
           l_oP.m_vColor.empty() && l_oP.m_vTargets.empty() && !l_oP.f_Skinned();
}

std::vector<sMeshLod> cMeshLods::f_Copies(const sPrimitive& l_oP, bool l_bShadow) const {
    const size_t l_nPoints = l_oP.m_vPosition.size();
    // What a merge of two points may change besides the shape: the light (normal) and the picture (its place in the texture).
    // A shadow has neither, so its copies may also merge across a texture's seams, and get far lighter.
    constexpr size_t l_nAttributes = 5;
    const float l_arrWeights[l_nAttributes] = {0.1f, 0.1f, 0.1f, 0.1f, 0.1f};
    std::vector<float> l_vAttributes;
    if (!l_bShadow) {
        l_vAttributes.assign(l_nPoints * l_nAttributes, 0.0f);
        const bool l_bUv = l_oP.m_vUv0.size() == l_nPoints;
        for (size_t l_nI = 0; l_nI < l_nPoints; l_nI++) {
            float* l_pA = &l_vAttributes[l_nI * l_nAttributes];
            for (int l_iK = 0; l_iK < 3; l_iK++) l_pA[l_iK] = l_oP.m_vNormal[l_nI][l_iK];
            if (l_bUv) { l_pA[3] = l_oP.m_vUv0[l_nI].x; l_pA[4] = l_oP.m_vUv0[l_nI].y; }
        }
    }
    const float* l_pPos = &l_oP.m_vPosition[0].x;
    const float l_fSize = meshopt_simplifyScale(l_pPos, l_nPoints, sizeof(glm::vec3));
    const size_t l_nPart = l_bShadow ? 4 : 2;                  // each copy a quarter, or half, of the one before
    std::vector<sMeshLod> l_vLods;
    l_vLods.reserve(m_nMostCopies);                            // (l_pFrom points into it)
    const std::vector<uint32_t>* l_pFrom = &l_oP.m_vIndices;   // (each copy from the one before: quicker)
    float l_fError = 0.0f;
    while (l_vLods.size() < m_nMostCopies) {
        const size_t l_nTarget = l_pFrom->size() / (3 * l_nPart) * 3;
        if (l_nTarget < m_nLastTriangles * 3) break;
        sMeshLod l_oLod;
        l_oLod.m_vIndices.resize(l_pFrom->size());
        float l_fStep = 0.0f;
        l_oLod.m_vIndices.resize(meshopt_simplifyWithAttributes(l_oLod.m_vIndices.data(), l_pFrom->data(), l_pFrom->size(), l_pPos, l_nPoints, sizeof(glm::vec3),
                                                                l_bShadow ? nullptr : l_vAttributes.data(), l_bShadow ? 0 : l_nAttributes * sizeof(float), l_arrWeights,
                                                                l_bShadow ? 0 : l_nAttributes, nullptr, l_nTarget, m_fMaxError, l_bShadow ? meshopt_SimplifyPermissive : 0,
                                                                &l_fStep));
        if (l_oLod.m_vIndices.empty() || l_oLod.m_vIndices.size() * 10 > l_pFrom->size() * 7) break;   // (seams, sharp edges: it will not get much lighter)
        l_fError += l_fStep * l_fSize;
        l_oLod.m_fError = l_fError;
        l_vLods.push_back(std::move(l_oLod));
        l_pFrom = &l_vLods.back().m_vIndices;
    }
    return l_vLods;
}

void cMeshLods::f_Make(sPrimitive& l_oP) const {
    const bool l_bWants = f_Wants(l_oP);
    l_oP.m_vLods = l_bWants ? f_Copies(l_oP, false) : std::vector<sMeshLod>();
    l_oP.m_vShadowLods = l_bWants ? f_Copies(l_oP, true) : std::vector<sMeshLod>();
}

void cMeshLods::f_Run(sModel& l_oModel) const {
    for (sMesh& l_oMesh : l_oModel.m_vMeshes)
        for (sPrimitive& l_oP : l_oMesh.m_vPrimitives) {
            const sMaterial* l_pMat = l_oP.m_iMaterial >= 0 && l_oP.m_iMaterial < (int)l_oModel.m_vMaterials.size() ? &l_oModel.m_vMaterials[(size_t)l_oP.m_iMaterial] : nullptr;
            if (l_pMat && (l_pMat->m_bGround || l_pMat->m_eAlphaMode != eAlphaMode::Opaque || l_pMat->m_fTransmission > 0.0f)) continue;
            f_Make(l_oP);
        }
}

int f_PickLod(const std::vector<sMeshLod>& l_vLods, float l_fPixelsPerUnit, float l_fMaxPixels) {
    int l_iPick = -1;
    for (size_t l_nI = 0; l_nI < l_vLods.size() && l_vLods[l_nI].m_fError * l_fPixelsPerUnit < l_fMaxPixels; l_nI++) l_iPick = (int)l_nI;
    return l_iPick;
}

}  // namespace toms::gltf
