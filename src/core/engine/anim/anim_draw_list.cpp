// anim_draw_list.cpp -- a frame's quads and meshes in order, submitted so that one texture goes as one batch.
#include "anim_player.h"

namespace toms::anim {

void sDrawList::f_Submit(cIRenderer* l_pRen) const {
    if (!l_pRen) return;
    // the batched run's vertices, reused from call to call
    static thread_local std::vector<sMeshVertex> l_vRunVerts;
    static thread_local std::vector<float> l_vRunColors;
    static thread_local std::vector<uint16_t> l_vRunIdx;
    auto l_fnTexOf = [&](const sItem& l_oIt) { return l_oIt.m_eKind == QuadItem ? m_vQuads[l_oIt.m_uIndex].m_u16Texture : m_vMeshes[l_oIt.m_uIndex].m_u16Texture; };
    auto l_fnAddOf = [&](const sItem& l_oIt) { return l_oIt.m_eKind == QuadItem ? m_vQuads[l_oIt.m_uIndex].m_bAdditive : m_vMeshes[l_oIt.m_uIndex].m_bAdditive; };
    auto l_fnVertsOf = [&](const sItem& l_oIt) { return l_oIt.m_eKind == QuadItem ? 4u : m_vMeshes[l_oIt.m_uIndex].m_uVertexCount; };
    size_t l_nI = 0;
    while (l_nI < m_vOrder.size()) {
        const sItem& l_oIt = m_vOrder[l_nI];
        if (l_oIt.m_eKind == BeginLayer) { l_pRen->f_BeginLayer(m_vLayers[l_oIt.m_uIndex]); l_nI++; continue; }
        if (l_oIt.m_eKind == EndLayer) { l_pRen->f_EndLayer(); l_nI++; continue; }
        if (l_oIt.m_eKind == QuadItem && m_vQuads[l_oIt.m_uIndex].m_bSolid) { l_pRen->f_DrawSprite(m_vQuads[l_oIt.m_uIndex]); l_nI++; continue; }
        // the run: quads (not solid) and meshes with this texture and blending, at most 65536 vertices (16-bit indices)
        const uint16_t l_u16Tex = l_fnTexOf(l_oIt);
        const bool l_bAdd = l_fnAddOf(l_oIt);
        size_t l_nJ = l_nI;
        uint32_t l_uVerts = 0;
        bool l_bMesh = false;
        while (l_nJ < m_vOrder.size()) {
            const sItem& l_oO = m_vOrder[l_nJ];
            if (l_oO.m_eKind == BeginLayer || l_oO.m_eKind == EndLayer || (l_oO.m_eKind == QuadItem && m_vQuads[l_oO.m_uIndex].m_bSolid)) break;
            if (l_fnTexOf(l_oO) != l_u16Tex || l_fnAddOf(l_oO) != l_bAdd || l_uVerts + l_fnVertsOf(l_oO) > 65536u) break;
            l_uVerts += l_fnVertsOf(l_oO);
            l_bMesh = l_bMesh || l_oO.m_eKind == MeshItemKind;
            l_nJ++;
        }
        if (!l_bMesh) {   // quads only: the sprite batch
            for (; l_nI < l_nJ; l_nI++) l_pRen->f_DrawSprite(m_vQuads[m_vOrder[l_nI].m_uIndex]);
            continue;
        }
        l_vRunVerts.clear();
        l_vRunColors.clear();
        l_vRunIdx.clear();
        for (; l_nI < l_nJ; l_nI++) {
            const sItem& l_oO = m_vOrder[l_nI];
            const uint16_t l_u16Base = uint16_t(l_vRunVerts.size());
            if (l_oO.m_eKind == QuadItem) {
                const sQuad& l_oQ = m_vQuads[l_oO.m_uIndex];
                const float l_fX0 = l_oQ.m_arrRect[0], l_fY0 = l_oQ.m_arrRect[1], l_fX1 = l_oQ.m_arrRect[0] + l_oQ.m_arrRect[2], l_fY1 = l_oQ.m_arrRect[1] + l_oQ.m_arrRect[3];
                const float l_arrRc[8] = {l_fX0, l_fY0, l_fX1, l_fY0, l_fX1, l_fY1, l_fX0, l_fY1};
                const float* l_pC = l_oQ.m_bHasCorners ? l_oQ.m_arrCorners : l_arrRc;
                l_vRunVerts.push_back({l_pC[0], l_pC[1], l_oQ.m_arrUv[0], l_oQ.m_arrUv[1]});
                l_vRunVerts.push_back({l_pC[2], l_pC[3], l_oQ.m_arrUv[2], l_oQ.m_arrUv[1]});
                l_vRunVerts.push_back({l_pC[4], l_pC[5], l_oQ.m_arrUv[2], l_oQ.m_arrUv[3]});
                l_vRunVerts.push_back({l_pC[6], l_pC[7], l_oQ.m_arrUv[0], l_oQ.m_arrUv[3]});
                for (int l_iK = 0; l_iK < 4; l_iK++) l_vRunColors.insert(l_vRunColors.end(), l_oQ.m_arrTint, l_oQ.m_arrTint + 4);
                for (uint16_t l_u16K : {0, 1, 2, 0, 2, 3}) l_vRunIdx.push_back(uint16_t(l_u16Base + l_u16K));
            } else {
                const sMeshItem& l_oM = m_vMeshes[l_oO.m_uIndex];
                l_vRunVerts.insert(l_vRunVerts.end(), m_vVertices.begin() + l_oM.m_uFirstVertex, m_vVertices.begin() + l_oM.m_uFirstVertex + l_oM.m_uVertexCount);
                for (uint32_t l_uK = 0; l_uK < l_oM.m_uVertexCount; l_uK++) l_vRunColors.insert(l_vRunColors.end(), l_oM.m_arrTint, l_oM.m_arrTint + 4);
                for (uint32_t l_uK = 0; l_uK < l_oM.m_uIndexCount; l_uK++) l_vRunIdx.push_back(uint16_t(l_u16Base + m_vIndices[l_oM.m_uFirstIndex + l_uK]));
            }
        }
        sMesh l_oBatch;
        l_oBatch.m_pVertices = l_vRunVerts.data();
        l_oBatch.m_uVertexCount = uint32_t(l_vRunVerts.size());
        l_oBatch.m_pIndices = l_vRunIdx.data();
        l_oBatch.m_uIndexCount = uint32_t(l_vRunIdx.size());
        l_oBatch.m_pColors = l_vRunColors.data();
        l_oBatch.m_bAdditive = l_bAdd;
        l_oBatch.m_u16Texture = l_u16Tex;
        l_pRen->f_DrawMesh(l_oBatch);
    }
}

}  // namespace toms::anim
