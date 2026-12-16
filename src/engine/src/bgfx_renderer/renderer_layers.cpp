// renderer_layers.cpp -- cBgfxRenderer's layers: sprites drawn into a picture, then the picture with an effect
// (docs/engine/18_NODE_EFFECTS.md).
#include "bgfx_renderer.h"
#include "sprite_vertex.h"

#include <bgfx/bgfx.h>
#include <bx/math.h>

#include <algorithm>
#include <cmath>

namespace toms::next {

uint64_t cBgfxRenderer::f_LayerBlendState(bool l_bAdditive) const {
    // Into a layer's premultiplied picture: the colour blends as on screen, the alpha accumulates coverage (an additive
    // sprite adds light, no coverage).
    return BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A |
           (l_bAdditive ? BGFX_STATE_BLEND_FUNC_SEPARATE(BGFX_STATE_BLEND_SRC_ALPHA, BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_ZERO,
                                                      BGFX_STATE_BLEND_ONE)
                     : BGFX_STATE_BLEND_FUNC_SEPARATE(BGFX_STATE_BLEND_SRC_ALPHA, BGFX_STATE_BLEND_INV_SRC_ALPHA,
                                                      BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_INV_SRC_ALPHA));
}

bool cBgfxRenderer::f_SupportsLayers() const {
    if (m_u16LayerProgram == m_u16Invalid || m_u16Program == m_u16Invalid || m_u16ChunkIb == m_u16Invalid) return false;
    const auto* l_pCaps = bgfx::getCaps();
    return (l_pCaps->formats[bgfx::TextureFormat::RGBA16F] & BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER) != 0 ||
           (l_pCaps->formats[bgfx::TextureFormat::RGBA8] & BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER) != 0;
}

void cBgfxRenderer::f_BeginLayer(const sLayerEffect& l_oFx) {
    if (m_oWorld.f_Open()) {   // in a world group: drawn straight through (its effect needs a screen picture)
        m_iLayersInWorld++;
        return;
    }
    // Drawn straight through: the top layer, no support, too many this frame, or inside a layer drawn straight through.
    if (m_iLayer == 1 || !f_SupportsLayers() || m_vLayers.size() >= m_uMaxLayers || (!m_vLayerStack.empty() && m_vLayerStack.back() < 0)) {
        m_vLayerStack.push_back(-1);
        return;
    }
    sLayerDraw l_oL;
    l_oL.m_oFx = l_oFx;
    m_vLayers.push_back(std::move(l_oL));
    m_vLayerStack.push_back(int(m_vLayers.size() - 1));
}

void cBgfxRenderer::f_EndLayer() {
    if (m_iLayersInWorld > 0) {
        m_iLayersInWorld--;
        return;
    }
    if (m_vLayerStack.empty()) return;
    const int l_iIdx = m_vLayerStack.back();
    m_vLayerStack.pop_back();
    if (l_iIdx < 0) return;
    m_vLayerClosed.push_back(l_iIdx);
    // Its picture goes where the layer began, among what is around it.
    sGpuDraw l_oD{f_CurrentQuads().size(), 0, g_u16SpriteAtlasTexture, false};
    l_oD.m_iLayer = l_iIdx;
    f_CurrentDraws().push_back(l_oD);
}

void cBgfxRenderer::f_PrepareLayers() {
    m_nLastLayerCount = 0;
    if (m_vLayerClosed.empty()) return;
    // One picture per layer this frame, the game view's size in device pixels (a texel per screen pixel).
    const sViewportRect l_oFit = f_ComputeAspectFitViewport(m_uDevW, m_uDevH, m_uDesignW, m_uDesignH);
    const uint16_t l_u16W = (uint16_t)std::max(1L, std::lround(l_oFit.m_fWidth)), l_u16H = (uint16_t)std::max(1L, std::lround(l_oFit.m_fHeight));
    if (l_u16W != m_u16LayerW || l_u16H != m_u16LayerH) {
        for (uint16_t l_u16Fb : m_vLayerFb) bgfx::destroy(bgfx::FrameBufferHandle{l_u16Fb});
        m_vLayerFb.clear();
        m_u16LayerW = l_u16W;
        m_u16LayerH = l_u16H;
    }
    const bool l_bHdr = (bgfx::getCaps()->formats[bgfx::TextureFormat::RGBA16F] & BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER) != 0;
    while (m_vLayerFb.size() < m_vLayerClosed.size()) {
        const bgfx::TextureHandle l_oT = bgfx::createTexture2D(l_u16W, l_u16H, false, 1, l_bHdr ? bgfx::TextureFormat::RGBA16F : bgfx::TextureFormat::RGBA8,
                                                            BGFX_TEXTURE_RT | BGFX_SAMPLER_UVW_CLAMP);
        const bgfx::FrameBufferHandle l_oFb = bgfx::createFrameBuffer(1, &l_oT, true);
        if (!bgfx::isValid(l_oFb)) break;
        m_vLayerFb.push_back(l_oFb.idx);
    }
    const float l_fW = (float)m_uDesignW, l_fH = (float)m_uDesignH, l_fSx = float(l_u16W) / l_fW, l_fSy = float(l_u16H) / l_fH;
    // Inner layers close first: in closing order, every picture is drawn before the layer that uses it (and its bounds
    // are known when the layer around it is measured).
    for (size_t l_nK = 0; l_nK < m_vLayerClosed.size() && l_nK < m_vLayerFb.size(); l_nK++) {
        sLayerDraw& l_oL = m_vLayers[(size_t)m_vLayerClosed[l_nK]];
        // What it draws: its quads, its meshes' vertices, its inner layers' pictures; particles: anywhere
        l_oL.m_bAny = false;
        auto l_fnGrow = [&](float l_fX0, float l_fY0, float l_fX1, float l_fY1) {
            if (!l_oL.m_bAny) { l_oL.m_fX0 = l_fX0; l_oL.m_fY0 = l_fY0; l_oL.m_fX1 = l_fX1; l_oL.m_fY1 = l_fY1; l_oL.m_bAny = true; return; }
            l_oL.m_fX0 = std::min(l_oL.m_fX0, l_fX0); l_oL.m_fY0 = std::min(l_oL.m_fY0, l_fY0); l_oL.m_fX1 = std::max(l_oL.m_fX1, l_fX1); l_oL.m_fY1 = std::max(l_oL.m_fY1, l_fY1);
        };
        for (const sQuad& l_oQ : l_oL.m_vQuads) l_fnGrow(l_oQ.m_arrRect[0], l_oQ.m_arrRect[1], l_oQ.m_arrRect[0] + l_oQ.m_arrRect[2], l_oQ.m_arrRect[1] + l_oQ.m_arrRect[3]);
        for (const sGpuDraw& l_oD : l_oL.m_vDraws) {
            if (l_oD.m_iLayer >= 0) {
                const sLayerDraw& l_oIn = m_vLayers[(size_t)l_oD.m_iLayer];
                if (l_oIn.m_bAny) l_fnGrow(l_oIn.m_fX0 - l_oIn.m_fReach, l_oIn.m_fY0 - l_oIn.m_fReach, l_oIn.m_fX1 + l_oIn.m_fReach, l_oIn.m_fY1 + l_oIn.m_fReach);
            } else if (l_oD.m_uEmitter == 0) {
                for (uint32_t l_uV = l_oD.m_uFirstVertex; l_uV < l_oD.m_uFirstVertex + l_oD.m_uVertexCount; l_uV++)
                    l_fnGrow(m_vMeshVerts[size_t(l_uV) * 9], m_vMeshVerts[size_t(l_uV) * 9 + 1], m_vMeshVerts[size_t(l_uV) * 9], m_vMeshVerts[size_t(l_uV) * 9 + 1]);
            } else {
                l_fnGrow(0, 0, l_fW, l_fH);
            }
        }
        const float* l_pP = l_oL.m_oFx.m_arrParams;
        l_oL.m_fReach = 2.0f + (l_oL.m_oFx.m_eKind == sLayerEffect::MotionBlur ? 0.5f * std::max(std::fabs(l_pP[0]), std::fabs(l_pP[1]))
                         : l_oL.m_oFx.m_eKind == sLayerEffect::Glow    ? std::fabs(l_pP[1])
                         : l_oL.m_oFx.m_eKind == sLayerEffect::Outline ? std::fabs(l_pP[0]) : 0.0f);
        if (!l_oL.m_bAny) continue;   // nothing drawn: no picture, no composite
        // the picture's part used: the content and twice the reach (a blur tap at the composite's edge reads cleared
        // pixels), whole device pixels, in the picture
        const float l_fCx0 = std::max(0.0f, l_oL.m_fX0 - 2 * l_oL.m_fReach), l_fCy0 = std::max(0.0f, l_oL.m_fY0 - 2 * l_oL.m_fReach);
        const float l_fCx1 = std::min(l_fW, l_oL.m_fX1 + 2 * l_oL.m_fReach), l_fCy1 = std::min(l_fH, l_oL.m_fY1 + 2 * l_oL.m_fReach);
        if (l_fCx1 <= l_fCx0 || l_fCy1 <= l_fCy0) { l_oL.m_bAny = false; continue; }
        const int l_iPx0 = std::max(0, (int)std::floor(l_fCx0 * l_fSx)), l_iPy0 = std::max(0, (int)std::floor(l_fCy0 * l_fSy));
        const int l_iPx1 = std::min((int)l_u16W, (int)std::ceil(l_fCx1 * l_fSx)), l_iPy1 = std::min((int)l_u16H, (int)std::ceil(l_fCy1 * l_fSy));
        l_oL.m_iSlot = (int)l_nK;
        const uint16_t l_u16View = uint16_t(m_u16ViewLayerFirst + l_nK);
        bgfx::setViewFrameBuffer(l_u16View, bgfx::FrameBufferHandle{m_vLayerFb[l_nK]});
        bgfx::setViewRect(l_u16View, uint16_t(l_iPx0), uint16_t(l_iPy0), uint16_t(l_iPx1 - l_iPx0), uint16_t(l_iPy1 - l_iPy0));
        bgfx::setViewClear(l_u16View, BGFX_CLEAR_COLOR, 0x00000000, 1.0f, 0);
        bgfx::setViewMode(l_u16View, bgfx::ViewMode::Sequential);
        float l_arrProj[16];   // that part of the design space onto that part of the picture
        bx::mtxOrtho(l_arrProj, float(l_iPx0) / l_fSx, float(l_iPx1) / l_fSx, float(l_iPy1) / l_fSy, float(l_iPy0) / l_fSy, 0.0f, 100.0f, 0.0f,
                     bgfx::getCaps()->homogeneousDepth);
        bgfx::setViewTransform(l_u16View, nullptr, l_arrProj);
        bgfx::touch(l_u16View);
        m_nLastLayerCount++;
    }
    for (size_t l_nK = 0; l_nK < m_vLayerClosed.size() && l_nK < m_vLayerFb.size(); l_nK++)
        if (m_vLayers[(size_t)m_vLayerClosed[l_nK]].m_iSlot >= 0) f_SubmitLayer(m_vLayers[(size_t)m_vLayerClosed[l_nK]], uint16_t(m_u16ViewLayerFirst + l_nK));
}

void cBgfxRenderer::f_SubmitLayer(const sLayerDraw& l_oL, uint16_t l_u16View) {
    // Its quads in transient buffers, one draw per run of texture and blending; its markers (meshes, particles, inner
    // layers' pictures) in their places.
    const size_t l_nTotal = l_oL.m_vQuads.size();
    size_t l_nFirst = 0, l_nNext = 0;
    while (l_nFirst < l_nTotal) {
        const size_t l_nLimit = f_DrawMarkers(l_u16View, l_oL.m_vDraws, true, l_nFirst, l_nNext, m_u16SpriteTex);
        const bool l_bAdditive = l_oL.m_vQuads[l_nFirst].m_bAdditive;
        const uint16_t l_u16Tex = l_oL.m_vQuads[l_nFirst].m_u16Texture;
        size_t l_nRunEnd = l_nFirst + 1;
        while (l_nRunEnd < l_nTotal && l_nRunEnd < l_nLimit && l_nRunEnd - l_nFirst < g_uChunk && l_oL.m_vQuads[l_nRunEnd].m_bAdditive == l_bAdditive &&
               l_oL.m_vQuads[l_nRunEnd].m_u16Texture == l_u16Tex)
            ++l_nRunEnd;
        const uint32_t l_uCount = (uint32_t)(l_nRunEnd - l_nFirst);
        if (bgfx::getAvailTransientVertexBuffer(l_uCount * 4, f_SpriteLayout()) < l_uCount * 4) break;
        bgfx::TransientVertexBuffer l_oTvb;
        bgfx::allocTransientVertexBuffer(&l_oTvb, l_uCount * 4, f_SpriteLayout());
        auto* l_pV = reinterpret_cast<sSpriteVertex*>(l_oTvb.data);
        for (uint32_t l_uI = 0; l_uI < l_uCount; ++l_uI) {
            const sQuad& l_oQ = l_oL.m_vQuads[l_nFirst + l_uI];
            f_QuadVertices(l_oQ, l_pV + l_uI * 4);
        }
        bgfx::setVertexBuffer(0, &l_oTvb);
        bgfx::setIndexBuffer(bgfx::IndexBufferHandle{m_u16ChunkIb}, 0, l_uCount * 6);
        f_BindTexture(l_u16Tex == g_u16SpriteAtlasTexture ? m_u16SpriteTex : l_u16Tex);
        bgfx::setState(f_LayerBlendState(l_bAdditive));
        bgfx::submit(l_u16View, bgfx::ProgramHandle{m_u16Program});
        ++m_uLastDrawCalls;
        m_nLastDrawnQuads += l_uCount;
        l_nFirst = l_nRunEnd;
    }
    f_DrawMarkers(l_u16View, l_oL.m_vDraws, true, SIZE_MAX, l_nNext, m_u16SpriteTex);   // what was drawn after its last quad
}

void cBgfxRenderer::f_SubmitComposite(int l_iLayer, uint16_t l_u16View) {
    if (l_iLayer < 0 || (size_t)l_iLayer >= m_vLayers.size()) return;
    const sLayerDraw& l_oL = m_vLayers[(size_t)l_iLayer];
    if (l_oL.m_iSlot < 0 || (size_t)l_oL.m_iSlot >= m_vLayerFb.size()) return;
    if (bgfx::getAvailTransientVertexBuffer(4, f_SpriteLayout()) < 4) return;
    if (!l_oL.m_bAny) return;
    // The picture's content and its effect's reach (the rest of the picture is not cleared this frame); a
    // bottom-left-origin backend (OpenGL) stored it upside down.
    const float l_fW = (float)m_uDesignW, l_fH = (float)m_uDesignH;
    const float l_fX0 = std::max(0.0f, l_oL.m_fX0 - l_oL.m_fReach), l_fY0 = std::max(0.0f, l_oL.m_fY0 - l_oL.m_fReach);
    const float l_fX1 = std::min(l_fW, l_oL.m_fX1 + l_oL.m_fReach), l_fY1 = std::min(l_fH, l_oL.m_fY1 + l_oL.m_fReach);
    if (l_fX1 <= l_fX0 || l_fY1 <= l_fY0) return;
    const bool l_bFlip = bgfx::getCaps()->originBottomLeft;
    auto l_fnVOf = [&](float l_fY) { return l_bFlip ? 1.0f - l_fY / l_fH : l_fY / l_fH; };
    bgfx::TransientVertexBuffer l_oTvb;
    bgfx::allocTransientVertexBuffer(&l_oTvb, 4, f_SpriteLayout());
    auto* l_pV = reinterpret_cast<sSpriteVertex*>(l_oTvb.data);
    l_pV[0] = {l_fX0, l_fY0, l_fX0 / l_fW, l_fnVOf(l_fY0), 1, 1, 1, 1, 0};
    l_pV[1] = {l_fX1, l_fY0, l_fX1 / l_fW, l_fnVOf(l_fY0), 1, 1, 1, 1, 0};
    l_pV[2] = {l_fX1, l_fY1, l_fX1 / l_fW, l_fnVOf(l_fY1), 1, 1, 1, 1, 0};
    l_pV[3] = {l_fX0, l_fY1, l_fX0 / l_fW, l_fnVOf(l_fY1), 1, 1, 1, 1, 0};
    bgfx::setVertexBuffer(0, &l_oTvb);
    bgfx::setIndexBuffer(bgfx::IndexBufferHandle{m_u16ChunkIb}, 0, 6);
    // Lengths are design pixels; the shader takes them in texture units (y turned for a flipped picture).
    const float l_arrMode[4] = {(float)l_oL.m_oFx.m_eKind, std::clamp(l_oL.m_oFx.m_fOpacity, 0.0f, 1.0f), 0, 0};
    const float l_arrTexel[4] = {1.0f / l_fW, (l_bFlip ? -1.0f : 1.0f) / l_fH, l_fW, l_fH};
    bgfx::setUniform(bgfx::UniformHandle{m_u16ULayerMode}, l_arrMode);
    bgfx::setUniform(bgfx::UniformHandle{m_u16ULayerParams}, l_oL.m_oFx.m_arrParams);
    bgfx::setUniform(bgfx::UniformHandle{m_u16ULayerColor}, l_oL.m_oFx.m_arrColor);
    bgfx::setUniform(bgfx::UniformHandle{m_u16ULayerTexel}, l_arrTexel);
    bgfx::setTexture(0, bgfx::UniformHandle{m_u16Sampler}, bgfx::getTexture(bgfx::FrameBufferHandle{m_vLayerFb[(size_t)l_oL.m_iSlot]}),
                     BGFX_SAMPLER_UVW_CLAMP);
    bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_INV_SRC_ALPHA));
    bgfx::submit(l_u16View, bgfx::ProgramHandle{m_u16LayerProgram});
    ++m_uLastDrawCalls;
}

}  // namespace toms::next
