// renderer_sprites.cpp -- cBgfxRenderer's sprite batch: its three paths (compute, instancing, CPU) and the top layer.
#include "bgfx_renderer.h"
#include "color_space.h"   // f_SolidForScreen: a solid quad's colour is linear
#include "sprite_vertex.h"

#include <bgfx/bgfx.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace toms::next {

void cBgfxRenderer::f_DrawSprite(const sQuad& l_oQ) {
    if (m_u8NodeFilter && m_u8Node != m_u8NodeFilter) return;
    if (m_oWorld.f_Open() && m_iLayer != 1) {   // a world group: two triangles in the 3D scene
        float l_arrRectCorners[8];
        const float* l_pC = f_Corners(l_oQ, l_arrRectCorners);
        const float* l_pUv = l_oQ.m_arrUv;
        const float l_arrUv[8] = {l_pUv[0], l_pUv[1], l_pUv[2], l_pUv[1], l_pUv[2], l_pUv[3], l_pUv[0], l_pUv[3]};
        float l_arrRgba[16];
        for (int l_iK = 0; l_iK < 4; l_iK++) std::memcpy(l_arrRgba + 4 * l_iK, l_oQ.m_arrTint, sizeof(float) * 4);
        static const uint16_t l_arrIdx[6] = {0, 1, 2, 0, 2, 3};
        f_WorldTriangles(l_pC, l_arrUv, l_arrRgba, 4, l_arrIdx, 6, l_oQ.m_u16Texture, l_oQ.m_bAdditive, l_oQ.m_bSolid);
        return;
    }
    std::vector<sQuad>& l_vList = m_iLayer == 1 ? m_vTopSprites : f_CurrentQuads();
    l_vList.push_back(l_oQ);
    if (l_oQ.m_bSolid)   // (its tint is its whole colour; no change on the desktop. In a world group the 3D shader encodes)
        for (int l_iK = 0; l_iK < 3; l_iK++) l_vList.back().m_arrTint[l_iK] = f_SolidForScreen(l_oQ.m_arrTint[l_iK]);
    l_vList.back().m_u8Node = m_u8Node;
}

bool cBgfxRenderer::f_SubmitQuadsCompute(const std::vector<sQuad>& l_vQuads, uint16_t l_u16Texture) {
    const uint32_t l_uN = (uint32_t)l_vQuads.size();
    if (l_uN == 0) return true;
    uint32_t l_uOutCap = m_uCsOutCap;
    if (!f_EnsureBuffer(m_u16CsIn, m_uCsCapacity, l_uN * 4, f_CsInLayout(), BGFX_BUFFER_COMPUTE_READ) ||
        !f_EnsureBuffer(m_u16CsOut, l_uOutCap, l_uN * 4, f_CsOutLayout(), BGFX_BUFFER_COMPUTE_WRITE))
        return false;
    m_uCsOutCap = l_uOutCap;
    // The quads in, as m_pParticleInSSO was filled: corners, uv rect (u0 = -1: solid), tint.
    m_vCsScratch.resize((size_t)l_uN * 16);
    float* l_pD = m_vCsScratch.data();
    for (const sQuad& l_oQ : l_vQuads) {
        float l_arrRectCorners[8];
        const float* l_pC = f_Corners(l_oQ, l_arrRectCorners);
        std::memcpy(l_pD, l_pC, 8 * sizeof(float));
        l_pD[8] = l_oQ.m_bSolid ? -1.0f : l_oQ.m_arrUv[0]; l_pD[9] = l_oQ.m_arrUv[1]; l_pD[10] = l_oQ.m_arrUv[2]; l_pD[11] = l_oQ.m_arrUv[3];
        std::memcpy(l_pD + 12, l_oQ.m_arrTint, 4 * sizeof(float));
        l_pD += 16;
    }
    bgfx::update(bgfx::DynamicVertexBufferHandle{m_u16CsIn}, 0, bgfx::copy(m_vCsScratch.data(), (uint32_t)(m_vCsScratch.size() * sizeof(float))));
    // Expand them on the GPU, in the clear view: views run in order, so before kViewGame draws.
    const float l_arrParams[4] = {(float)l_uN, 0, 0, 0};
    bgfx::setUniform(bgfx::UniformHandle{m_u16CsParams}, l_arrParams);
    bgfx::setBuffer(0, bgfx::DynamicVertexBufferHandle{m_u16CsIn}, bgfx::Access::Read);
    bgfx::setBuffer(1, bgfx::DynamicVertexBufferHandle{m_u16CsOut}, bgfx::Access::Write);
    bgfx::dispatch(m_u16ViewClear, bgfx::ProgramHandle{m_u16CsProgram}, (l_uN + 63) / 64, 1, 1);
    // Draw straight from the output buffer: one draw per run of texture / blending, in chunks.
    size_t l_nFirst = 0, l_nNextGpu = 0;
    while (l_nFirst < l_uN) {
        const size_t l_nLimit = f_DrawGpuAt(l_nFirst, l_nNextGpu, l_u16Texture);
        const bool l_bAdditive = l_vQuads[l_nFirst].m_bAdditive;
        const uint16_t l_u16Tex = l_vQuads[l_nFirst].m_u16Texture;
        size_t l_nRunEnd = l_nFirst + 1;
        while (l_nRunEnd < l_uN && l_nRunEnd < l_nLimit && l_vQuads[l_nRunEnd].m_bAdditive == l_bAdditive && l_vQuads[l_nRunEnd].m_u16Texture == l_u16Tex) ++l_nRunEnd;
        for (size_t l_nAt = l_nFirst; l_nAt < l_nRunEnd; l_nAt += g_uChunk) {
            const uint32_t l_uCount = (uint32_t)std::min<size_t>(g_uChunk, l_nRunEnd - l_nAt);
            bgfx::setVertexBuffer(0, bgfx::DynamicVertexBufferHandle{m_u16CsOut}, (uint32_t)l_nAt * 4, l_uCount * 4);
            bgfx::setIndexBuffer(bgfx::IndexBufferHandle{m_u16ChunkIb}, 0, l_uCount * 6);
            const uint16_t l_u16Use = l_u16Tex == g_u16SpriteAtlasTexture ? l_u16Texture : l_u16Tex;
            f_BindTexture(l_u16Use);
            bgfx::setState(f_BlendState(l_bAdditive));
            bgfx::submit(m_u16ViewGame, bgfx::ProgramHandle{m_u16CsDrawProgram});
            ++m_uLastDrawCalls;
            m_nLastDrawnQuads += l_uCount;
        }
        l_nFirst = l_nRunEnd;
    }
    f_DrawGpuAt(SIZE_MAX, l_nNextGpu, l_u16Texture);   // GPU particles after the last quad
    return true;
}

uint64_t cBgfxRenderer::f_BlendState(bool l_bAdditive) const {
    if (m_u16CaptureW) return f_LayerBlendState(l_bAdditive);   // a capture keeps its alpha: premultiplied, as a layer
    // Straight alpha: additive scales the colour by its alpha and adds it.
    return BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A |
           (l_bAdditive ? BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_SRC_ALPHA, BGFX_STATE_BLEND_ONE) : BGFX_STATE_BLEND_ALPHA);
}

bool cBgfxRenderer::f_SubmitQuadsInstanced(const std::vector<sQuad>& l_vQuads, uint16_t l_u16Texture) {
    const uint32_t l_uTotal = (uint32_t)l_vQuads.size();
    if (l_uTotal == 0) return true;
    if (!f_EnsureBuffer(m_u16InstVb, m_uInstCap, l_uTotal, f_InstanceLayout(), BGFX_BUFFER_NONE)) return false;
    m_vInstScratch.resize((size_t)l_uTotal * 16);
    auto* l_pInst = reinterpret_cast<sQuadInstance*>(m_vInstScratch.data());
    for (uint32_t l_uI = 0; l_uI < l_uTotal; ++l_uI) {
        const sQuad& l_oQ = l_vQuads[l_uI];
        float l_arrRectCorners[8];
        const float* l_pC = f_Corners(l_oQ, l_arrRectCorners);
        l_pInst[l_uI] = {l_pC[0], l_pC[1], l_pC[2], l_pC[3], l_pC[4], l_pC[5], l_pC[6], l_pC[7],
                           l_oQ.m_bSolid ? -1.0f : l_oQ.m_arrUv[0], l_oQ.m_arrUv[1], l_oQ.m_arrUv[2], l_oQ.m_arrUv[3],
                           l_oQ.m_arrTint[0], l_oQ.m_arrTint[1], l_oQ.m_arrTint[2], l_oQ.m_arrTint[3]};
    }
    bgfx::update(bgfx::DynamicVertexBufferHandle{m_u16InstVb}, 0, bgfx::copy(l_pInst, l_uTotal * (uint32_t)sizeof(sQuadInstance)));
    size_t l_nFirst = 0, l_nNextGpu = 0;
    while (l_nFirst < l_uTotal) {
        const size_t l_nLimit = f_DrawGpuAt(l_nFirst, l_nNextGpu, l_u16Texture);   // GPU particles placed before quad `first`
        // One draw call per run of quads with the same texture and blending, as the CPU path.
        const bool l_bAdditive = l_vQuads[l_nFirst].m_bAdditive;
        const uint16_t l_u16Tex = l_vQuads[l_nFirst].m_u16Texture;
        size_t l_nRunEnd = l_nFirst + 1;
        while (l_nRunEnd < l_uTotal && l_nRunEnd < l_nLimit && l_vQuads[l_nRunEnd].m_bAdditive == l_bAdditive && l_vQuads[l_nRunEnd].m_u16Texture == l_u16Tex) ++l_nRunEnd;
        bgfx::setVertexBuffer(0, bgfx::VertexBufferHandle{m_u16QuadVb});
        bgfx::setIndexBuffer(bgfx::IndexBufferHandle{m_u16QuadIb});
        bgfx::setInstanceDataBuffer(bgfx::DynamicVertexBufferHandle{m_u16InstVb}, (uint32_t)l_nFirst, (uint32_t)(l_nRunEnd - l_nFirst));
        const uint16_t l_u16Use = l_u16Tex == g_u16SpriteAtlasTexture ? l_u16Texture : l_u16Tex;
        f_BindTexture(l_u16Use);
        bgfx::setState(f_BlendState(l_bAdditive));
        bgfx::submit(m_u16ViewGame, bgfx::ProgramHandle{m_u16InstProgram});
        ++m_uLastDrawCalls;
        m_nLastDrawnQuads += l_nRunEnd - l_nFirst;
        l_nFirst = l_nRunEnd;
    }
    f_DrawGpuAt(SIZE_MAX, l_nNextGpu, l_u16Texture);   // GPU particles after the last quad
    return true;
}

void cBgfxRenderer::f_SubmitQuads(const std::vector<sQuad>& l_vQuads, uint16_t l_u16Texture) {
    const uint32_t l_uTotal = (uint32_t)l_vQuads.size();
    if (l_uTotal == 0) return;
    if (!f_EnsureBuffer(m_u16CpuVb, m_uCpuCap, l_uTotal * 4, f_SpriteLayout(), BGFX_BUFFER_NONE)) {
        std::fprintf(stderr, "[toms] sprite batch: no vertex buffer for %u quads\n", l_uTotal);
        return;
    }
    static_assert(sizeof(sSpriteVertex) == 9 * sizeof(float), "SpriteVertex is packed floats");
    m_vCpuScratch.resize((size_t)l_uTotal * 4 * 9);
    auto* l_pV = reinterpret_cast<sSpriteVertex*>(m_vCpuScratch.data());
    for (uint32_t l_uI = 0; l_uI < l_uTotal; ++l_uI) {
        const sQuad& l_oQ = l_vQuads[l_uI];
        f_QuadVertices(l_oQ, l_pV + l_uI * 4);
    }
    bgfx::update(bgfx::DynamicVertexBufferHandle{m_u16CpuVb}, 0, bgfx::copy(l_pV, l_uTotal * 4 * (uint32_t)sizeof(sSpriteVertex)));
    size_t l_nFirst = 0, l_nNextGpu = 0;
    while (l_nFirst < l_uTotal) {
        const size_t l_nLimit = f_DrawGpuAt(l_nFirst, l_nNextGpu, l_u16Texture);   // GPU particles placed before quad `first`
        // One draw call per run of quads with the same texture and blending (normally the whole
        // frame), in chunks of kChunk quads (16-bit indices into the shared index buffer).
        const bool l_bAdditive = l_vQuads[l_nFirst].m_bAdditive;
        const uint16_t l_u16Tex = l_vQuads[l_nFirst].m_u16Texture;
        size_t l_nRunEnd = l_nFirst + 1;
        while (l_nRunEnd < l_uTotal && l_nRunEnd < l_nLimit && l_vQuads[l_nRunEnd].m_bAdditive == l_bAdditive && l_vQuads[l_nRunEnd].m_u16Texture == l_u16Tex) ++l_nRunEnd;
        for (size_t l_nAt = l_nFirst; l_nAt < l_nRunEnd; l_nAt += g_uChunk) {
            const uint32_t l_uCount = (uint32_t)std::min<size_t>(g_uChunk, l_nRunEnd - l_nAt);
            bgfx::setVertexBuffer(0, bgfx::DynamicVertexBufferHandle{m_u16CpuVb}, (uint32_t)l_nAt * 4, l_uCount * 4);
            bgfx::setIndexBuffer(bgfx::IndexBufferHandle{m_u16ChunkIb}, 0, l_uCount * 6);
            const uint16_t l_u16Use = l_u16Tex == g_u16SpriteAtlasTexture ? l_u16Texture : l_u16Tex;   // the sprite atlas, or a loadTexture one
            f_BindTexture(l_u16Use);
            bgfx::setState(f_BlendState(l_bAdditive));
            bgfx::submit(m_u16ViewGame, bgfx::ProgramHandle{m_u16Program});
            ++m_uLastDrawCalls;
            m_nLastDrawnQuads += l_uCount;
        }
        l_nFirst = l_nRunEnd;
    }
    f_DrawGpuAt(SIZE_MAX, l_nNextGpu, l_u16Texture);   // GPU particles after the last quad
}

void cBgfxRenderer::f_SubmitTop() {
    const uint32_t l_uTotal = (uint32_t)m_vTopSprites.size();
    if (l_uTotal == 0) return;
    for (size_t l_nFirst = 0; l_nFirst < l_uTotal;) {
        // one draw per run of quads with the same texture and blending, at most kChunk quads (the shared index buffer)
        const bool l_bAdditive = m_vTopSprites[l_nFirst].m_bAdditive;
        const uint16_t l_u16Tex = m_vTopSprites[l_nFirst].m_u16Texture;
        size_t l_nRunEnd = l_nFirst + 1;
        while (l_nRunEnd < l_uTotal && l_nRunEnd - l_nFirst < g_uChunk && m_vTopSprites[l_nRunEnd].m_bAdditive == l_bAdditive &&
               m_vTopSprites[l_nRunEnd].m_u16Texture == l_u16Tex)
            ++l_nRunEnd;
        const uint32_t l_uCount = (uint32_t)(l_nRunEnd - l_nFirst);
        if (bgfx::getAvailTransientVertexBuffer(l_uCount * 4, f_SpriteLayout()) < l_uCount * 4) return;
        bgfx::TransientVertexBuffer l_oTvb;
        bgfx::allocTransientVertexBuffer(&l_oTvb, l_uCount * 4, f_SpriteLayout());
        auto* l_pV = reinterpret_cast<sSpriteVertex*>(l_oTvb.data);
        for (uint32_t l_uI = 0; l_uI < l_uCount; ++l_uI) {
            const sQuad& l_oQ = m_vTopSprites[l_nFirst + l_uI];
            f_QuadVertices(l_oQ, l_pV + l_uI * 4);
        }
        bgfx::setVertexBuffer(0, &l_oTvb);
        bgfx::setIndexBuffer(bgfx::IndexBufferHandle{m_u16ChunkIb}, 0, l_uCount * 6);
        const uint16_t l_u16Use = l_u16Tex == g_u16SpriteAtlasTexture ? m_u16SpriteTex : l_u16Tex;
        f_BindTexture(l_u16Use);
        bgfx::setState(f_BlendState(l_bAdditive));
        bgfx::submit(m_u16ViewTop, bgfx::ProgramHandle{m_u16Program});
        ++m_uLastDrawCalls;
        m_nLastDrawnQuads += l_uCount;
        l_nFirst = l_nRunEnd;
    }
}

}  // namespace toms::next
