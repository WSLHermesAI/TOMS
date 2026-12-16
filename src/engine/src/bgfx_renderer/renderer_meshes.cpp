// renderer_meshes.cpp -- cBgfxRenderer's 2D meshes: a frame's in one vertex and one index buffer.
#include "bgfx_renderer.h"
#include "sprite_vertex.h"

#include <bgfx/bgfx.h>

#include <algorithm>
#include <cstdio>
#include <vector>

namespace toms::next {

void cBgfxRenderer::f_DrawMesh(const sMesh& l_oM) {
    if (m_u8NodeFilter && m_u8Node != m_u8NodeFilter) return;
    if (!f_ValidMesh(l_oM)) return;
    if (m_oWorld.f_Open()) {   // a world group: its triangles in the 3D scene
        std::vector<float> l_vXy(size_t(l_oM.m_uVertexCount) * 2), l_vUv(size_t(l_oM.m_uVertexCount) * 2), l_vRgba(size_t(l_oM.m_uVertexCount) * 4);
        for (uint32_t l_uI = 0; l_uI < l_oM.m_uVertexCount; l_uI++) {
            const sMeshVertex& l_oV = l_oM.m_pVertices[l_uI];
            l_vXy[l_uI * 2] = l_oV.m_fX; l_vXy[l_uI * 2 + 1] = l_oV.m_fY;
            l_vUv[l_uI * 2] = l_oV.m_fU; l_vUv[l_uI * 2 + 1] = l_oV.m_fV;
            for (int l_iK = 0; l_iK < 4; l_iK++) l_vRgba[l_uI * 4 + l_iK] = l_oM.m_arrTint[l_iK] * (l_oM.m_pColors ? l_oM.m_pColors[4 * l_uI + l_iK] : 1.0f);
        }
        f_WorldTriangles(l_vXy.data(), l_vUv.data(), l_vRgba.data(), l_oM.m_uVertexCount, l_oM.m_pIndices, l_oM.m_uIndexCount, l_oM.m_u16Texture, l_oM.m_bAdditive, false);
        return;
    }
    const uint32_t l_uFirst = (uint32_t)(m_vMeshVerts.size() / 9);
    // The CPU path's vertex (SpriteVertex): position, uv, the mesh's tint (times the vertex's colour), not solid.
    for (uint32_t l_uI = 0; l_uI < l_oM.m_uVertexCount; l_uI++) {
        const sMeshVertex& l_oV = l_oM.m_pVertices[l_uI];
        const float* l_pC = l_oM.m_pColors ? l_oM.m_pColors + 4 * l_uI : nullptr;
        m_vMeshVerts.insert(m_vMeshVerts.end(), {l_oV.m_fX, l_oV.m_fY, l_oV.m_fU, l_oV.m_fV, l_oM.m_arrTint[0] * (l_pC ? l_pC[0] : 1.0f), l_oM.m_arrTint[1] * (l_pC ? l_pC[1] : 1.0f),
                                             l_oM.m_arrTint[2] * (l_pC ? l_pC[2] : 1.0f), l_oM.m_arrTint[3] * (l_pC ? l_pC[3] : 1.0f), 0.0f});
    }
    // Right after another mesh with the same texture and blending (no quad, particles or layer between): one draw for
    // both -- its indices then count from that mesh's first vertex. A crowd of skinned characters is a few draws.
    std::vector<sGpuDraw>& l_vDraws = f_CurrentDraws();
    if (!l_vDraws.empty()) {
        sGpuDraw& l_oPrev = l_vDraws.back();
        if (l_oPrev.m_uEmitter == 0 && l_oPrev.m_iLayer < 0 && l_oPrev.m_nAt == f_CurrentQuads().size() && l_oPrev.m_u16Texture == l_oM.m_u16Texture &&
            l_oPrev.m_bAdditive == l_oM.m_bAdditive && l_oPrev.m_uFirstIndex + l_oPrev.m_uIndexCount == m_vMeshIdx.size() &&
            (l_uFirst - l_oPrev.m_uFirstVertex) + l_oM.m_uVertexCount <= 65536u) {
            const uint16_t l_u16Base = uint16_t(l_uFirst - l_oPrev.m_uFirstVertex);
            for (uint32_t l_uI = 0; l_uI < l_oM.m_uIndexCount; l_uI++) m_vMeshIdx.push_back(uint16_t(l_oM.m_pIndices[l_uI] + l_u16Base));
            l_oPrev.m_uVertexCount += l_oM.m_uVertexCount;
            l_oPrev.m_uIndexCount += l_oM.m_uIndexCount;
            return;
        }
    }
    sGpuDraw l_oD{f_CurrentQuads().size(), 0, l_oM.m_u16Texture, l_oM.m_bAdditive};
    l_oD.m_uFirstVertex = l_uFirst;
    l_oD.m_uVertexCount = l_oM.m_uVertexCount;
    l_oD.m_uFirstIndex = (uint32_t)m_vMeshIdx.size();
    l_oD.m_uIndexCount = l_oM.m_uIndexCount;
    m_vMeshIdx.insert(m_vMeshIdx.end(), l_oM.m_pIndices, l_oM.m_pIndices + l_oM.m_uIndexCount);
    l_vDraws.push_back(l_oD);
}

// This frame's meshes into their buffers, once (end(), before any path draws).
void cBgfxRenderer::f_UploadMeshes() {
    if (m_vMeshIdx.empty()) return;
    const uint32_t l_uVerts = (uint32_t)(m_vMeshVerts.size() / 9), l_uIndices = (uint32_t)m_vMeshIdx.size();
    auto l_fnGrow = [](uint32_t l_uCap, uint32_t l_uNeed) { l_uCap = std::max(l_uCap, 1024u); while (l_uCap < l_uNeed) l_uCap *= 2; return l_uCap; };
    if (m_u16MeshVb == m_u16Invalid || l_uVerts > m_uMeshVbCap) {
        if (m_u16MeshVb != m_u16Invalid) bgfx::destroy(bgfx::DynamicVertexBufferHandle{m_u16MeshVb});
        m_uMeshVbCap = l_fnGrow(m_uMeshVbCap, l_uVerts);
        m_u16MeshVb = bgfx::createDynamicVertexBuffer(m_uMeshVbCap, f_SpriteLayout(), BGFX_BUFFER_NONE).idx;
    }
    if (m_u16MeshIb == m_u16Invalid || l_uIndices > m_uMeshIbCap) {
        if (m_u16MeshIb != m_u16Invalid) bgfx::destroy(bgfx::DynamicIndexBufferHandle{m_u16MeshIb});
        m_uMeshIbCap = l_fnGrow(m_uMeshIbCap, l_uIndices);
        m_u16MeshIb = bgfx::createDynamicIndexBuffer(m_uMeshIbCap, BGFX_BUFFER_NONE).idx;
    }
    if (m_u16MeshVb == m_u16Invalid || m_u16MeshIb == m_u16Invalid) {
        std::fprintf(stderr, "[toms] meshes: no buffers for %u vertices\n", l_uVerts);
        m_uMeshVbCap = m_uMeshIbCap = 0;
        return;
    }
    bgfx::update(bgfx::DynamicVertexBufferHandle{m_u16MeshVb}, 0, bgfx::copy(m_vMeshVerts.data(), (uint32_t)(m_vMeshVerts.size() * sizeof(float))));
    bgfx::update(bgfx::DynamicIndexBufferHandle{m_u16MeshIb}, 0, bgfx::copy(m_vMeshIdx.data(), l_uIndices * (uint32_t)sizeof(uint16_t)));
}

}  // namespace toms::next
