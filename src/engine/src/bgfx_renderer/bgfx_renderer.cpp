// bgfx_renderer.cpp -- cBgfxRenderer's start and end, its frame, its views and captures. Its parts: renderer_*.cpp beside
// this file; the 3D scene's sprites: world_groups.*. See bgfx_renderer.h.
#include "bgfx_renderer.h"
#include "color_space.h"   // TOMS_GAMMA_SPACE: web and Android blend in gamma space
#include "embedded_shaders.h"
#include "shared_textures.h"
#include "sprite_vertex.h"

#include <bgfx/bgfx.h>
#include <bx/math.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace toms::next {

namespace {

uint32_t f_PackClearColor(const float l_arrC[4]) {
    auto l_fnB = [](float l_fF) { return (uint32_t)std::lround(std::clamp(l_fF, 0.0f, 1.0f) * 255.0f); };
    return (l_fnB(l_arrC[0]) << 24) | (l_fnB(l_arrC[1]) << 16) | (l_fnB(l_arrC[2]) << 8) | l_fnB(l_arrC[3]);
}

}  // namespace

cBgfxRenderer::~cBgfxRenderer() { f_Destroy(); }

cBgfxRenderer::sViewportRect cBgfxRenderer::f_ComputeAspectFitViewport(uint32_t l_uDeviceW, uint32_t l_uDeviceH,
                                                                  uint32_t l_uTargetW, uint32_t l_uTargetH) {
    if (l_uDeviceW == 0 || l_uDeviceH == 0 || l_uTargetW == 0 || l_uTargetH == 0) return {0, 0, 0, 0};
    float l_fScale = std::min((float)l_uDeviceW / (float)l_uTargetW, (float)l_uDeviceH / (float)l_uTargetH);
    float l_fVw = (float)l_uTargetW * l_fScale, l_fVh = (float)l_uTargetH * l_fScale;
    return {((float)l_uDeviceW - l_fVw) / 2.0f, ((float)l_uDeviceH - l_fVh) / 2.0f, l_fVw, l_fVh};
}

bool cBgfxRenderer::f_DeviceToDesign(double l_dDeviceX, double l_dDeviceY, float& l_fOutX, float& l_fOutY) const {
    sViewportRect l_oFit = f_ComputeAspectFitViewport(m_uDevW, m_uDevH, m_uDesignW, m_uDesignH);
    if (l_oFit.m_fWidth <= 0.0f || l_oFit.m_fHeight <= 0.0f) return false;
    double l_dLx = l_dDeviceX - l_oFit.m_fX, l_dLy = l_dDeviceY - l_oFit.m_fY;
    if (l_dLx < 0 || l_dLy < 0 || l_dLx > l_oFit.m_fWidth || l_dLy > l_oFit.m_fHeight) return false;
    l_fOutX = (float)(l_dLx / l_oFit.m_fWidth * m_uDesignW);
    l_fOutY = (float)(l_dLy / l_oFit.m_fHeight * m_uDesignH);
    return true;
}

void cBgfxRenderer::f_Init(uint32_t, uint32_t) {
    bgfx::ProgramHandle l_oProg = f_CreateEmbeddedProgram(eShaderProgram::Sprite);
    m_u16Program = l_oProg.idx;
    m_u16Sampler = bgfx::createUniform("s_tex", bgfx::UniformType::Sampler).idx;
    if (m_u16Program == m_u16Invalid)
        std::fprintf(stderr, "[toms] BgfxRenderer: sprite program failed to load\n");
    // The CPU and compute paths' index buffer: kChunk quads, 0 1 2 0 2 3 per quad.
    {
        static std::vector<uint16_t> l_vIndices;
        if (l_vIndices.empty())
            for (uint32_t l_uQ = 0; l_uQ < g_uChunk; l_uQ++)
                for (uint16_t l_u16K : {0, 1, 2, 0, 2, 3}) l_vIndices.push_back((uint16_t)(l_uQ * 4 + l_u16K));
        m_u16ChunkIb = bgfx::createIndexBuffer(bgfx::makeRef(l_vIndices.data(), (uint32_t)(l_vIndices.size() * sizeof(uint16_t)))).idx;
    }
    // The GPU path (instancing): every backend this bgfx supports can instance, so it is on whenever
    // the instanced program exists for the active backend.
    m_u16InstProgram = f_CreateEmbeddedProgram(eShaderProgram::SpriteInstanced).idx;
    if (m_u16InstProgram != m_u16Invalid) {
        static const float l_arrCorners[8] = {0, 0, 1, 0, 1, 1, 0, 1};
        static const uint16_t l_arrIndices[6] = {0, 1, 2, 0, 2, 3};
        m_u16QuadVb = bgfx::createVertexBuffer(bgfx::makeRef(l_arrCorners, sizeof(l_arrCorners)), f_UnitQuadLayout()).idx;
        m_u16QuadIb = bgfx::createIndexBuffer(bgfx::makeRef(l_arrIndices, sizeof(l_arrIndices))).idx;
    }
    // The compute path: only where the backend runs compute shaders and has the programs.
    if (bgfx::getCaps()->supported & BGFX_CAPS_COMPUTE) {
        m_u16CsProgram = f_CreateEmbeddedProgram(eShaderProgram::SpriteCompute).idx;
        m_u16CsDrawProgram = f_CreateEmbeddedProgram(eShaderProgram::SpriteFromCompute).idx;
        if (m_u16CsProgram != m_u16Invalid && m_u16CsDrawProgram != m_u16Invalid) {
            m_u16CsParams = bgfx::createUniform("u_spriteParams", bgfx::UniformType::Vec4).idx;
            // GPU-simulated particles: the same compute support, two more programs.
            m_u16FxSpawn = f_CreateEmbeddedProgram(eShaderProgram::FxSpawn).idx;
            m_u16FxUpdate = f_CreateEmbeddedProgram(eShaderProgram::FxUpdate).idx;
            if (m_u16FxSpawn != m_u16Invalid && m_u16FxUpdate != m_u16Invalid) {
                m_u16UFxSim = bgfx::createUniform("u_fxSim", bgfx::UniformType::Vec4).idx;
                m_u16UFxForce = bgfx::createUniform("u_fxForce", bgfx::UniformType::Vec4).idx;
                m_u16UFxOrigin = bgfx::createUniform("u_fxOrigin", bgfx::UniformType::Vec4).idx;
                m_u16UFxXform = bgfx::createUniform("u_fxXform", bgfx::UniformType::Vec4, 2).idx;
                m_u16UFxTint = bgfx::createUniform("u_fxTint", bgfx::UniformType::Vec4).idx;
                m_u16UFxColorLut = bgfx::createUniform("u_fxColorLut", bgfx::UniformType::Vec4, sGpuParticleFrame::m_uLut).idx;
                m_u16UFxScalarLut = bgfx::createUniform("u_fxScalarLut", bgfx::UniformType::Vec4, sGpuParticleFrame::m_uLut).idx;
                m_u16UFxFrameUv = bgfx::createUniform("u_fxFrameUv", bgfx::UniformType::Vec4, sGpuParticleFrame::m_uMaxFrames).idx;
                m_u16UFxFrameRect = bgfx::createUniform("u_fxFrameRect", bgfx::UniformType::Vec4, sGpuParticleFrame::m_uMaxFrames).idx;
            }
        }
    }
    // Layers (beginLayer): the composite program and its uniforms.
    m_u16LayerProgram = f_CreateEmbeddedProgram(eShaderProgram::Layer).idx;
    if (m_u16LayerProgram != m_u16Invalid) {
        m_u16ULayerMode = bgfx::createUniform("u_layerMode", bgfx::UniformType::Vec4).idx;
        m_u16ULayerParams = bgfx::createUniform("u_layerParams", bgfx::UniformType::Vec4).idx;
        m_u16ULayerColor = bgfx::createUniform("u_layerColor", bgfx::UniformType::Vec4).idx;
        m_u16ULayerTexel = bgfx::createUniform("u_layerTexel", bgfx::UniformType::Vec4).idx;
    }
    std::fprintf(stderr, "[toms] sprite batch: %s (compute %s, instancing %s, GPU particles %s, layers %s)\n", f_SpritePathName(f_SpritePath()),
                 f_HasComputePath() ? "yes" : "no", f_HasInstancingPath() ? "yes" : "no", f_SupportsGpuParticles() ? "yes" : "no",
                 f_SupportsLayers() ? "yes" : "no");
}

cBgfxRenderer::eSpritePath cBgfxRenderer::f_SpritePath() const {
    // Auto: instancing (measured fastest: 30000 particles, D3D11 -- instancing 1.37 ms per frame,
    // CPU vertices 1.70 ms, compute 1.76 ms: compute expansion adds a pass and removes no CPU work).
    if (m_eWantPath == eSpritePath::Auto) {
        if (f_HasInstancingPath()) return eSpritePath::Instancing;
        if (f_HasComputePath()) return eSpritePath::Compute;
        return eSpritePath::Cpu;
    }
    // A wanted path, else the next one down: compute -> instancing -> CPU.
    switch (m_eWantPath) {
    case eSpritePath::Auto:
    case eSpritePath::Compute:
        if (f_HasComputePath()) return eSpritePath::Compute;
        [[fallthrough]];
    case eSpritePath::Instancing:
        if (f_HasInstancingPath()) return eSpritePath::Instancing;
        [[fallthrough]];
    case eSpritePath::Cpu: break;
    }
    return eSpritePath::Cpu;
}

const char* cBgfxRenderer::f_SpritePathName(eSpritePath l_eP) {
    switch (l_eP) {
    case eSpritePath::Compute: return "GPU compute";
    case eSpritePath::Instancing: return "GPU instancing";
    case eSpritePath::Cpu: return "CPU vertices";
    case eSpritePath::Auto: break;
    }
    return "auto";
}

void cBgfxRenderer::f_Destroy() {
    f_WithdrawAllTextures();
    f_DestroyTexture(m_u16SpriteTex);
    for (uint16_t& l_u16T : m_vExtraTex) f_DestroyTexture(l_u16T);
    m_vExtraTex.clear();
    if (m_u16Program != m_u16Invalid) { bgfx::destroy(bgfx::ProgramHandle{m_u16Program}); m_u16Program = m_u16Invalid; }
    if (m_u16InstProgram != m_u16Invalid) { bgfx::destroy(bgfx::ProgramHandle{m_u16InstProgram}); m_u16InstProgram = m_u16Invalid; }
    if (m_u16QuadVb != m_u16Invalid) { bgfx::destroy(bgfx::VertexBufferHandle{m_u16QuadVb}); m_u16QuadVb = m_u16Invalid; }
    if (m_u16QuadIb != m_u16Invalid) { bgfx::destroy(bgfx::IndexBufferHandle{m_u16QuadIb}); m_u16QuadIb = m_u16Invalid; }
    if (m_u16CsProgram != m_u16Invalid) { bgfx::destroy(bgfx::ProgramHandle{m_u16CsProgram}); m_u16CsProgram = m_u16Invalid; }
    if (m_u16CsDrawProgram != m_u16Invalid) { bgfx::destroy(bgfx::ProgramHandle{m_u16CsDrawProgram}); m_u16CsDrawProgram = m_u16Invalid; }
    if (m_u16CsParams != m_u16Invalid) { bgfx::destroy(bgfx::UniformHandle{m_u16CsParams}); m_u16CsParams = m_u16Invalid; }
    for (uint32_t l_uId = 1; l_uId <= m_vGpuEmitters.size(); l_uId++) f_ReleaseGpuParticles(l_uId);
    m_vGpuEmitters.clear();
    for (uint16_t* l_pP : {&m_u16FxSpawn, &m_u16FxUpdate})
        if (*l_pP != m_u16Invalid) { bgfx::destroy(bgfx::ProgramHandle{*l_pP}); *l_pP = m_u16Invalid; }
    for (uint16_t* l_pU : {&m_u16UFxSim, &m_u16UFxForce, &m_u16UFxOrigin, &m_u16UFxXform, &m_u16UFxTint, &m_u16UFxColorLut, &m_u16UFxScalarLut, &m_u16UFxFrameUv, &m_u16UFxFrameRect})
        if (*l_pU != m_u16Invalid) { bgfx::destroy(bgfx::UniformHandle{*l_pU}); *l_pU = m_u16Invalid; }
    if (m_u16CsIn != m_u16Invalid) { bgfx::destroy(bgfx::DynamicVertexBufferHandle{m_u16CsIn}); m_u16CsIn = m_u16Invalid; }
    if (m_u16CsOut != m_u16Invalid) { bgfx::destroy(bgfx::DynamicVertexBufferHandle{m_u16CsOut}); m_u16CsOut = m_u16Invalid; }
    if (m_u16ChunkIb != m_u16Invalid) { bgfx::destroy(bgfx::IndexBufferHandle{m_u16ChunkIb}); m_u16ChunkIb = m_u16Invalid; }
    for (uint16_t* l_pVb : {&m_u16CpuVb, &m_u16InstVb, &m_u16MeshVb})
        if (*l_pVb != m_u16Invalid) { bgfx::destroy(bgfx::DynamicVertexBufferHandle{*l_pVb}); *l_pVb = m_u16Invalid; }
    if (m_u16MeshIb != m_u16Invalid) { bgfx::destroy(bgfx::DynamicIndexBufferHandle{m_u16MeshIb}); m_u16MeshIb = m_u16Invalid; }
    m_uCsCapacity = m_uCsOutCap = m_uCpuCap = m_uInstCap = m_uMeshVbCap = m_uMeshIbCap = 0;
    if (m_u16Sampler != m_u16Invalid) { bgfx::destroy(bgfx::UniformHandle{m_u16Sampler}); m_u16Sampler = m_u16Invalid; }
    for (uint16_t l_u16Fb : m_vLayerFb) bgfx::destroy(bgfx::FrameBufferHandle{l_u16Fb});
    m_vLayerFb.clear();
    m_u16LayerW = m_u16LayerH = 0;
    if (m_u16LayerProgram != m_u16Invalid) { bgfx::destroy(bgfx::ProgramHandle{m_u16LayerProgram}); m_u16LayerProgram = m_u16Invalid; }
    for (uint16_t* l_pU : {&m_u16ULayerMode, &m_u16ULayerParams, &m_u16ULayerColor, &m_u16ULayerTexel})
        if (*l_pU != m_u16Invalid) { bgfx::destroy(bgfx::UniformHandle{*l_pU}); *l_pU = m_u16Invalid; }
    m_vLinearTex.clear();
    for (uint16_t* l_pT : {&m_u16CaptureRead})
        if (*l_pT != m_u16Invalid) { bgfx::destroy(bgfx::TextureHandle{*l_pT}); *l_pT = m_u16Invalid; }
    if (m_u16CaptureFb != m_u16Invalid) { bgfx::destroy(bgfx::FrameBufferHandle{m_u16CaptureFb}); m_u16CaptureFb = m_u16Invalid; }
    m_u16CaptureFbW = m_u16CaptureFbH = 0;
}

void cBgfxRenderer::f_SetCapture(uint16_t l_u16W, uint16_t l_u16H) {
    m_u16CaptureW = l_u16W && l_u16H ? l_u16W : 0;
    m_u16CaptureH = l_u16W && l_u16H ? l_u16H : 0;
}

void cBgfxRenderer::f_PrepareCapture() {
    m_uCaptureFrame = 0;
    if (!m_u16CaptureW) {
        bgfx::setViewFrameBuffer(m_u16ViewGame, BGFX_INVALID_HANDLE);   // the window again (kViewClear clears it)
        bgfx::setViewClear(m_u16ViewGame, BGFX_CLEAR_NONE);
        return;
    }
    if (m_u16CaptureFbW != m_u16CaptureW || m_u16CaptureFbH != m_u16CaptureH || m_u16CaptureFb == m_u16Invalid) {
        if (m_u16CaptureFb != m_u16Invalid) bgfx::destroy(bgfx::FrameBufferHandle{m_u16CaptureFb});
        if (m_u16CaptureRead != m_u16Invalid) bgfx::destroy(bgfx::TextureHandle{m_u16CaptureRead});
#if TOMS_GAMMA_SPACE
        const uint64_t l_u64Srgb = 0;
#else
        const uint64_t l_u64Srgb = BGFX_TEXTURE_SRGB;   // written as the sRGB backbuffer would show it
#endif
        const bgfx::TextureHandle l_oT = bgfx::createTexture2D(m_u16CaptureW, m_u16CaptureH, false, 1, bgfx::TextureFormat::RGBA8,
                                                            BGFX_TEXTURE_RT | l_u64Srgb | BGFX_SAMPLER_UVW_CLAMP);
        m_u16CaptureFb = bgfx::createFrameBuffer(1, &l_oT, true).idx;
        m_u16CaptureRead = bgfx::createTexture2D(m_u16CaptureW, m_u16CaptureH, false, 1, bgfx::TextureFormat::RGBA8,
                                             BGFX_TEXTURE_BLIT_DST | BGFX_TEXTURE_READ_BACK | l_u64Srgb).idx;
        m_u16CaptureFbW = m_u16CaptureW;
        m_u16CaptureFbH = m_u16CaptureH;
    }
    if (m_u16CaptureFb == m_u16Invalid || m_u16CaptureRead == m_u16Invalid) return;
    bgfx::setViewFrameBuffer(m_u16ViewGame, bgfx::FrameBufferHandle{m_u16CaptureFb});
    bgfx::setViewRect(m_u16ViewGame, 0, 0, m_u16CaptureW, m_u16CaptureH);
    bgfx::setViewClear(m_u16ViewGame, BGFX_CLEAR_COLOR, 0x00000000, 1.0f, 0);
    bgfx::touch(m_u16ViewGame);
    m_vCapturePx.resize((size_t)m_u16CaptureW * m_u16CaptureH * 4);
    bgfx::touch(m_u16ViewCapture);
    bgfx::TextureRegion l_oDst, l_oSrc;
    l_oDst.init(bgfx::TextureHandle{m_u16CaptureRead});
    l_oSrc.init(bgfx::getTexture(bgfx::FrameBufferHandle{m_u16CaptureFb}));
    bgfx::blit(m_u16ViewCapture, l_oDst, l_oSrc);
    bgfx::TextureRegion l_oAll;
    l_oAll.init(bgfx::TextureHandle{m_u16CaptureRead});
    m_uCaptureFrame = bgfx::read(l_oAll, m_vCapturePx.data());
}

void cBgfxRenderer::begin() {
    m_vSprites.clear();
    m_vTopSprites.clear();
    m_iLayer = 0;
    m_vGpuDraws.clear();
    m_vMeshVerts.clear();
    m_vMeshIdx.clear();
    m_vLayers.clear();
    m_vLayerStack.clear();
    m_vLayerClosed.clear();
    m_oWorld.f_Clear();
    m_vWorldModels.clear();
    m_iLayersInWorld = 0;
}
void cBgfxRenderer::f_SetNode(uint8_t l_u8N) { m_u8Node = l_u8N; }
void cBgfxRenderer::f_SetNodeFilter(uint8_t l_u8N) { m_u8NodeFilter = l_u8N; }

void cBgfxRenderer::end() {
    m_uLastDrawCalls = 0;
    m_nLastDrawnQuads = 0;
    m_uLastGpuEmitters = 0;
    m_nLastMeshCount = 0;
    m_nLastQuadCount = m_vSprites.size();
    while (!m_vLayerStack.empty()) f_EndLayer();   // a layer left open ends with the frame
    for (const sLayerDraw& l_oL : m_vLayers) m_nLastQuadCount += l_oL.m_vQuads.size();

    // View 0: clear the whole backbuffer (letterbox bars included) to the background colour.
    bgfx::setViewRect(m_u16ViewClear, 0, 0, (uint16_t)m_uDevW, (uint16_t)m_uDevH);
    bgfx::setViewClear(m_u16ViewClear, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, f_PackClearColor(g_arrBackgroundClearColor), 1.0f, 0);
    bgfx::touch(m_u16ViewClear);

    // View 1: the fixed design resolution, scaled and centred into the backbuffer.
    sViewportRect l_oFit = f_ComputeAspectFitViewport(m_uDevW, m_uDevH, m_uDesignW, m_uDesignH);
    bgfx::setViewRect(m_u16ViewGame, (uint16_t)std::lround(l_oFit.m_fX), (uint16_t)std::lround(l_oFit.m_fY),
                      (uint16_t)std::lround(l_oFit.m_fWidth), (uint16_t)std::lround(l_oFit.m_fHeight));
    bgfx::setViewMode(m_u16ViewGame, bgfx::ViewMode::Sequential);   // keep submission order
    float l_arrProj[16];
    bx::mtxOrtho(l_arrProj, 0.0f, (float)m_uDesignW, (float)m_uDesignH, 0.0f, 0.0f, 100.0f, 0.0f,
                 bgfx::getCaps()->homogeneousDepth);
    bgfx::setViewTransform(m_u16ViewGame, nullptr, l_arrProj);
    f_PrepareCapture();
    // The top layer: the same space, a view after kViewUi, so its sprites are drawn over the UI.
    bgfx::setViewRect(m_u16ViewTop, (uint16_t)std::lround(l_oFit.m_fX), (uint16_t)std::lround(l_oFit.m_fY),
                      (uint16_t)std::lround(l_oFit.m_fWidth), (uint16_t)std::lround(l_oFit.m_fHeight));
    bgfx::setViewMode(m_u16ViewTop, bgfx::ViewMode::Sequential);
    bgfx::setViewTransform(m_u16ViewTop, nullptr, l_arrProj);

    if (m_u16Program == m_u16Invalid) return;
    f_SubmitTop();
    f_UploadMeshes();
    f_PrepareLayers();
    f_ApplyViewOrder();
    // text and UI are RmlUi's, in view kViewUi
    if (m_vSprites.empty()) {   // only GPU particles and meshes (if any)
        size_t l_nNext = 0;
        f_DrawGpuAt(SIZE_MAX, l_nNext, m_u16SpriteTex);
        return;
    }
    const eSpritePath l_ePath = f_SpritePath();
    if (l_ePath == eSpritePath::Compute && f_SubmitQuadsCompute(m_vSprites, m_u16SpriteTex)) return;
    if (l_ePath != eSpritePath::Cpu && f_SubmitQuadsInstanced(m_vSprites, m_u16SpriteTex)) return;
    f_SubmitQuads(m_vSprites, m_u16SpriteTex);
}

void cBgfxRenderer::f_ApplyViewOrder() {
    // Plain id order, unless a 3D scene (setSceneViews) or layer pictures must run right after the clear: then the clear,
    // the scene's views, the layers' views (inner first), and every other view in id order.
    const bool l_bScene = m_u16SceneCount > 0 && m_u16SceneFirst > m_u16ViewOverlay;
    if (!l_bScene && m_nLastLayerCount == 0) {
        if (m_bOrderApplied) bgfx::setViewOrder(0, UINT16_MAX, nullptr);   // back to the plain id order
        m_bOrderApplied = false;
        return;
    }
    const uint16_t l_u16MaxViews = (uint16_t)bgfx::getCaps()->limits.maxViews;
    std::vector<bgfx::ViewId> l_vOrder;
    std::vector<unsigned char> l_vPlaced(l_u16MaxViews, 0);
    auto l_fnPut = [&](uint16_t l_u16V) {
        if (l_u16V < l_u16MaxViews && !l_vPlaced[l_u16V]) { l_vPlaced[l_u16V] = 1; l_vOrder.push_back(l_u16V); }
    };
    // the layers' pictures, then the 3D scene
    l_fnPut(m_u16ViewClear);
    for (size_t l_nK = 0; l_nK < std::min(m_vLayerClosed.size(), m_vLayerFb.size()); l_nK++) l_fnPut(uint16_t(m_u16ViewLayerFirst + l_nK));   // an empty one: untouched, a no-op
    if (l_bScene)
        for (uint16_t l_u16V = m_u16SceneFirst; l_u16V < uint16_t(m_u16SceneFirst + m_u16SceneCount); l_u16V++) l_fnPut(l_u16V);
    for (uint16_t l_u16V = 0; l_u16V < l_u16MaxViews; l_u16V++) l_fnPut(l_u16V);
    bgfx::setViewOrder(0, (uint16_t)l_vOrder.size(), l_vOrder.data());
    m_bOrderApplied = true;
}

// The world groups (world_groups.h): sprites for the 3D scene.
void cBgfxRenderer::f_BeginWorld(const float* l_pMat4, bool l_bLit) { m_oWorld.f_Begin(f_SupportsWorld() ? l_pMat4 : nullptr, l_bLit); }
void cBgfxRenderer::f_DrawWorldModel(const sWorldModel& l_oM) { if (f_SupportsWorld() && l_oM.m_spModel && l_oM.m_pPose) m_vWorldModels.push_back(l_oM); }
void cBgfxRenderer::f_SetWorldTint(const float* l_pRgba) { m_oWorld.f_SetTint(l_pRgba); }
void cBgfxRenderer::f_SetWorldFog(int l_iKind) { m_oWorld.f_SetFog(l_iKind); }
void cBgfxRenderer::f_EndWorld() { if (m_oWorld.f_End()) m_iLayersInWorld = 0; }

void cBgfxRenderer::f_WorldTriangles(const float* l_pXy, const float* l_pUv, const float* l_pRgba, uint32_t l_uVerts, const uint16_t* l_pIdx,
                                    uint32_t l_uIdx, uint16_t l_u16Texture, bool l_bAdditive, bool l_bSolid) {
    const uint16_t l_u16Tex = l_bSolid ? m_u16Invalid : l_u16Texture == g_u16SpriteAtlasTexture ? m_u16SpriteTex : l_u16Texture;
    const bool l_bLinear = l_u16Tex != m_u16Invalid && std::find(m_vLinearTex.begin(), m_vLinearTex.end(), l_u16Tex) != m_vLinearTex.end();
    m_oWorld.f_AddTriangles(l_pXy, l_pUv, l_pRgba, l_uVerts, l_pIdx, l_uIdx, l_u16Tex, l_bLinear, l_bAdditive);
}

void cBgfxRenderer::f_SavePNG(const std::string& l_strPath) {
    // The host's bgfx callback (bgfx_host.cpp) writes the PNG a frame or two later.
    bgfx::requestScreenShot(BGFX_INVALID_HANDLE, l_strPath.c_str());
}

}  // namespace toms::next
