// renderer_gpu_particles.cpp -- cBgfxRenderer's particles simulated on the GPU, and what is drawn between the sprites: they,
// the meshes and the layers' pictures.
#include "bgfx_renderer.h"
#include "sprite_vertex.h"

#include <bgfx/bgfx.h>

#include <algorithm>
#include <cstdio>

namespace toms::next {

bool cBgfxRenderer::f_SupportsGpuParticles() const {
    return m_u16FxSpawn != m_u16Invalid && m_u16FxUpdate != m_u16Invalid && m_u16CsDrawProgram != m_u16Invalid && m_u16ChunkIb != m_u16Invalid;
}

uint32_t cBgfxRenderer::f_CreateGpuParticles(uint32_t l_uCapacity) {
    if (!f_SupportsGpuParticles() || l_uCapacity == 0) return 0;
    sGpuEmitterBuffers l_oB;
    l_oB.m_uCapacity = l_uCapacity;
    // Every slot starts empty (life 0): zeroed memory.
    const bgfx::Memory* l_pZeros = bgfx::alloc(l_uCapacity * 4 * 16);
    std::memset(l_pZeros->data, 0, l_pZeros->size);
    l_oB.m_u16State = bgfx::createDynamicVertexBuffer(l_pZeros, f_CsInLayout(), BGFX_BUFFER_COMPUTE_READ_WRITE).idx;
    l_oB.m_u16Out = bgfx::createDynamicVertexBuffer(l_uCapacity * 4, f_CsOutLayout(), BGFX_BUFFER_COMPUTE_WRITE).idx;
    if (l_oB.m_u16State == m_u16Invalid || l_oB.m_u16Out == m_u16Invalid) {
        if (l_oB.m_u16State != m_u16Invalid) bgfx::destroy(bgfx::DynamicVertexBufferHandle{l_oB.m_u16State});
        if (l_oB.m_u16Out != m_u16Invalid) bgfx::destroy(bgfx::DynamicVertexBufferHandle{l_oB.m_u16Out});
        return 0;
    }
    for (size_t l_nI = 0; l_nI < m_vGpuEmitters.size(); l_nI++)   // reuse a released id
        if (m_vGpuEmitters[l_nI].m_u16State == m_u16Invalid) {
            m_vGpuEmitters[l_nI] = l_oB;
            return uint32_t(l_nI + 1);
        }
    m_vGpuEmitters.push_back(l_oB);
    return uint32_t(m_vGpuEmitters.size());
}

void cBgfxRenderer::f_ReleaseGpuParticles(uint32_t l_uId) {
    if (l_uId == 0 || l_uId > m_vGpuEmitters.size()) return;
    sGpuEmitterBuffers& l_oB = m_vGpuEmitters[l_uId - 1];
    for (uint16_t* l_pH : {&l_oB.m_u16State, &l_oB.m_u16Out, &l_oB.m_u16Spawn})
        if (*l_pH != m_u16Invalid) { bgfx::destroy(bgfx::DynamicVertexBufferHandle{*l_pH}); *l_pH = m_u16Invalid; }
    l_oB.m_uCapacity = l_oB.m_uSpawnCap = 0;
}

void cBgfxRenderer::f_DrawGpuParticles(const sGpuParticleFrame& l_oF) {
    if (m_oWorld.f_Open()) return;   // (a world group has no place for them: their quads are made on the GPU, on the screen)
    if (!f_SupportsGpuParticles() || l_oF.m_uEmitter == 0 || l_oF.m_uEmitter > m_vGpuEmitters.size()) return;
    sGpuEmitterBuffers& l_oB = m_vGpuEmitters[l_oF.m_uEmitter - 1];
    if (l_oB.m_u16State == m_u16Invalid) return;
    // The simulation runs in the clear view, in order (newborns before the update), so before kViewGame draws.
    bgfx::setViewMode(m_u16ViewClear, bgfx::ViewMode::Sequential);
    float l_arrSim[4] = {(float)l_oF.m_uSteps, l_oF.m_fDt, (float)l_oB.m_uCapacity, (float)l_oF.m_uSpawnCount};
    if (l_oF.m_uSpawnCount > 0) {
        if (!f_EnsureBuffer(l_oB.m_u16Spawn, l_oB.m_uSpawnCap, l_oF.m_uSpawnCount * 5, f_CsInLayout(), BGFX_BUFFER_COMPUTE_READ)) return;
        bgfx::update(bgfx::DynamicVertexBufferHandle{l_oB.m_u16Spawn}, 0, bgfx::copy(l_oF.m_pSpawn, l_oF.m_uSpawnCount * 20 * (uint32_t)sizeof(float)));
        bgfx::setUniform(bgfx::UniformHandle{m_u16UFxSim}, l_arrSim);
        bgfx::setBuffer(0, bgfx::DynamicVertexBufferHandle{l_oB.m_u16State}, bgfx::Access::ReadWrite);
        bgfx::setBuffer(1, bgfx::DynamicVertexBufferHandle{l_oB.m_u16Spawn}, bgfx::Access::Read);
        bgfx::dispatch(m_u16ViewClear, bgfx::ProgramHandle{m_u16FxSpawn}, (l_oF.m_uSpawnCount + 63) / 64, 1, 1);
    }
    const float l_arrForce[4] = {l_oF.m_arrGravity[0], l_oF.m_arrGravity[1], l_oF.m_fDragPerStep, l_oF.m_bAlignToVelocity ? 1.0f : 0.0f};
    const float l_arrOrigin[4] = {l_oF.m_arrOrigin[0], l_oF.m_arrOrigin[1], (float)l_oF.m_uFrameCount, l_oF.m_fFps};
    const float l_arrXform[8] = {l_oF.m_arrXform[0], l_oF.m_arrXform[1], l_oF.m_arrXform[2], 0, l_oF.m_arrXform[3], l_oF.m_arrXform[4], l_oF.m_arrXform[5], 0};
    bgfx::setUniform(bgfx::UniformHandle{m_u16UFxSim}, l_arrSim);
    bgfx::setUniform(bgfx::UniformHandle{m_u16UFxForce}, l_arrForce);
    bgfx::setUniform(bgfx::UniformHandle{m_u16UFxOrigin}, l_arrOrigin);
    bgfx::setUniform(bgfx::UniformHandle{m_u16UFxXform}, l_arrXform, 2);
    bgfx::setUniform(bgfx::UniformHandle{m_u16UFxTint}, l_oF.m_arrTint);
    bgfx::setUniform(bgfx::UniformHandle{m_u16UFxColorLut}, l_oF.m_pColorLut, sGpuParticleFrame::m_uLut);
    bgfx::setUniform(bgfx::UniformHandle{m_u16UFxScalarLut}, l_oF.m_pScalarLut, sGpuParticleFrame::m_uLut);
    bgfx::setUniform(bgfx::UniformHandle{m_u16UFxFrameUv}, l_oF.m_pFrameUv, std::max(1u, l_oF.m_uFrameCount));
    bgfx::setUniform(bgfx::UniformHandle{m_u16UFxFrameRect}, l_oF.m_pFrameRect, std::max(1u, l_oF.m_uFrameCount));
    bgfx::setBuffer(0, bgfx::DynamicVertexBufferHandle{l_oB.m_u16State}, bgfx::Access::ReadWrite);
    bgfx::setBuffer(1, bgfx::DynamicVertexBufferHandle{l_oB.m_u16Out}, bgfx::Access::Write);
    bgfx::dispatch(m_u16ViewClear, bgfx::ProgramHandle{m_u16FxUpdate}, (l_oB.m_uCapacity + 63) / 64, 1, 1);
    f_CurrentDraws().push_back({f_CurrentQuads().size(), l_oF.m_uEmitter, l_oF.m_u16Texture, l_oF.m_bAdditive});
}

size_t cBgfxRenderer::f_DrawMarkers(uint16_t l_u16View, const std::vector<sGpuDraw>& l_vDraws, bool l_bInLayer, size_t l_nAt, size_t& l_nNext,
                                 uint16_t l_u16Texture) {
    for (; l_nNext < l_vDraws.size() && l_vDraws[l_nNext].m_nAt <= l_nAt; l_nNext++) {
        const sGpuDraw& l_oD = l_vDraws[l_nNext];
        if (l_oD.m_iLayer >= 0) { f_SubmitComposite(l_oD.m_iLayer, l_u16View); continue; }
        const uint16_t l_u16Use = l_oD.m_u16Texture == g_u16SpriteAtlasTexture ? l_u16Texture : l_oD.m_u16Texture;
        const uint64_t l_u64State = l_bInLayer ? f_LayerBlendState(l_oD.m_bAdditive) : f_BlendState(l_oD.m_bAdditive);
        if (l_oD.m_uEmitter == 0) {   // a mesh (drawMesh): the CPU path's program, its own part of the frame's buffers
            if (m_u16MeshVb == m_u16Invalid || m_u16MeshIb == m_u16Invalid) continue;
            bgfx::setVertexBuffer(0, bgfx::DynamicVertexBufferHandle{m_u16MeshVb}, l_oD.m_uFirstVertex, l_oD.m_uVertexCount);
            bgfx::setIndexBuffer(bgfx::DynamicIndexBufferHandle{m_u16MeshIb}, l_oD.m_uFirstIndex, l_oD.m_uIndexCount);
            f_BindTexture(l_u16Use);
            bgfx::setState(l_u64State);
            bgfx::submit(l_u16View, bgfx::ProgramHandle{m_u16Program});
            ++m_uLastDrawCalls;
            ++m_nLastMeshCount;
            continue;
        }
        const sGpuEmitterBuffers& l_oB = m_vGpuEmitters[l_oD.m_uEmitter - 1];
        if (l_oB.m_u16Out == m_u16Invalid) continue;
        // Every slot's quad (empty slots are degenerate: nothing to rasterize), in chunks.
        for (uint32_t l_uFirst = 0; l_uFirst < l_oB.m_uCapacity; l_uFirst += g_uChunk) {
            const uint32_t l_uCount = std::min(g_uChunk, l_oB.m_uCapacity - l_uFirst);
            bgfx::setVertexBuffer(0, bgfx::DynamicVertexBufferHandle{l_oB.m_u16Out}, l_uFirst * 4, l_uCount * 4);
            bgfx::setIndexBuffer(bgfx::IndexBufferHandle{m_u16ChunkIb}, 0, l_uCount * 6);
            f_BindTexture(l_u16Use);
            bgfx::setState(l_u64State);
            bgfx::submit(l_u16View, bgfx::ProgramHandle{m_u16CsDrawProgram});
            ++m_uLastDrawCalls;
        }
        ++m_uLastGpuEmitters;
    }
    return l_nNext < l_vDraws.size() ? l_vDraws[l_nNext].m_nAt : SIZE_MAX;
}

}  // namespace toms::next
