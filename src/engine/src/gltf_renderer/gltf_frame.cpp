// gltf_frame.cpp -- cGltfRenderer::begin: a frame's lights, its shadow tiles, its views, the picture behind everything; and
// the environment that picture and the lighting come from.
#include "gltf_renderer_parts.h"

#include <bx/math.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cmath>

namespace toms::next {

namespace {

glm::mat4 f_OrthoFor(float l_fR, float l_fN, float l_fF) {
    const bool l_bGl = bgfx::getCaps()->homogeneousDepth;
    return l_bGl ? glm::orthoRH_NO(-l_fR, l_fR, -l_fR, l_fR, l_fN, l_fF) : glm::orthoRH_ZO(-l_fR, l_fR, -l_fR, l_fR, l_fN, l_fF);
}

glm::mat4 f_LookAlong(const glm::vec3& l_v3Eye, const glm::vec3& l_v3Dir) {
    const glm::vec3 l_v3D = glm::normalize(l_v3Dir);
    const glm::vec3 l_v3Up = std::fabs(l_v3D.y) > 0.99f ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0);
    return glm::lookAt(l_v3Eye, l_v3Eye + l_v3D, l_v3Up);
}

}  // namespace

// The part of the bounds that is seen, cut across the view into three: each area is a ball round its slice, so it keeps its size as the
// camera turns; and it moves by whole texels, so the shadows' edges do not crawl as it walks.
float cGltfRenderer::sImpl::f_SunAreas(const glm::vec3& l_v3Dir, const glm::vec3& l_v3Centre, float l_fRadius, int l_iTilePx, std::vector<sTileJob>& l_vJobs) {
    const glm::mat4 l_mat4Eye = glm::inverse(m_oFrame.m_mat4View);
    const glm::vec3 l_v3Eye(l_mat4Eye[3]), l_v3Fwd = -glm::normalize(glm::vec3(l_mat4Eye[2]));
    const float l_fTx = 1.0f / m_oFrame.m_mat4Proj[0][0], l_fTy = 1.0f / m_oFrame.m_mat4Proj[1][1];
    float l_fNear = 1e9f, l_fFar = 0.0f;   // how deep the bounds lie in the view
    for (int l_iI = 0; l_iI < 8; l_iI++) {
        const glm::vec3 l_v3P(l_iI & 1 ? m_oFrame.m_v3BoundsMax.x : m_oFrame.m_v3BoundsMin.x, l_iI & 2 ? m_oFrame.m_v3BoundsMax.y : m_oFrame.m_v3BoundsMin.y,
                              l_iI & 4 ? m_oFrame.m_v3BoundsMax.z : m_oFrame.m_v3BoundsMin.z);
        const float l_fD = glm::dot(l_v3P - l_v3Eye, l_v3Fwd);
        l_fNear = std::min(l_fNear, l_fD);
        l_fFar = std::max(l_fFar, l_fD);
    }
    l_fNear = std::max(l_fNear, std::max(m_oFrame.m_fSunNear, 0.1f));
    l_fFar = std::max(l_fFar, l_fNear * 1.5f);
    const float l_fSpread = l_fTx * l_fTx + l_fTy * l_fTy;   // (a corner's distance from the middle line)^2 at one metre
    float l_fFrom = l_fNear, l_arrRadius[3] = {1.0f, 1.0f, 1.0f};
    for (int l_iK = 0; l_iK < 3; l_iK++) {
        const float l_fShare = float(l_iK + 1) / 3.0f;
        const float l_fTo = glm::mix(glm::mix(l_fNear, l_fFar, l_fShare), l_fNear * std::pow(l_fFar / l_fNear, l_fShare), 0.8f);
        const float l_fMid = std::min((l_fFrom + l_fTo) * 0.5f * (1.0f + l_fSpread), l_fTo);
        float l_fR = std::sqrt((l_fTo - l_fMid) * (l_fTo - l_fMid) + l_fTo * l_fTo * l_fSpread);
        glm::vec3 l_v3C = l_v3Eye + l_v3Fwd * l_fMid;
        if (l_iK == 2 || l_fR > l_fRadius) { l_fR = l_fRadius; l_v3C = l_v3Centre; }   // never more than everything
        l_fR = std::ceil(l_fR * 16.0f) / 16.0f;
        const float l_fTexel = 2.0f * l_fR / (float)l_iTilePx;
        const glm::mat4 l_mat4Turn = f_LookAlong(glm::vec3(0.0f), l_v3Dir);
        glm::vec3 l_v3In = glm::vec3(l_mat4Turn * glm::vec4(l_v3C, 1.0f));
        l_v3In.x = std::floor(l_v3In.x / l_fTexel) * l_fTexel;
        l_v3In.y = std::floor(l_v3In.y / l_fTexel) * l_fTexel;
        l_v3C = glm::vec3(glm::transpose(l_mat4Turn) * glm::vec4(l_v3In, 0.0f));
        // what throws a shadow into it may stand higher than the bounds (a tower): as far back as the one-area shadow looks
        const float l_fBack = l_fRadius * 2.0f + glm::length(l_v3C - l_v3Centre);
        l_vJobs.push_back({f_LookAlong(l_v3C - l_v3Dir * l_fBack, l_v3Dir), f_OrthoFor(l_fR, 0.0f, l_fBack * 2.0f)});
        l_arrRadius[l_iK] = l_fR;
        l_fFrom = l_fTo;
    }
    m_v4SunAreas = glm::vec4(3.0f, l_arrRadius[1] / l_arrRadius[0], l_arrRadius[2] / l_arrRadius[0], 0.0f);
    return l_arrRadius[0];
}

cGltfRenderer::sImpl::sShadowPlan cGltfRenderer::sImpl::f_SetLights() {
    const glm::vec3 l_v3C = (m_oFrame.m_v3BoundsMin + m_oFrame.m_v3BoundsMax) * 0.5f;
    const float l_fRadius = std::max(glm::length(m_oFrame.m_v3BoundsMax - m_oFrame.m_v3BoundsMin) * 0.5f, 1e-3f);
    std::vector<sTileJob> l_vJobs;
    const int l_iCount = std::min((int)m_oFrame.m_vLights.size(), m_iMaxLights);
    const bool l_bShadows = m_oFrame.m_bShadows && m_bShadowCaps;
    // Tile size first: how many tiles the casting lights need.
    const bool l_bAreas = l_bShadows && m_oFrame.m_iSunAreas >= 3 && l_iCount > 0 && m_oFrame.m_vLights[0].m_eType == sLight::eType::Directional &&
                          m_oFrame.m_vLights[0].m_bCastShadows;
    m_v4SunAreas = glm::vec4(1.0f);
    int l_iWanted = l_bAreas ? 2 : 0;
    for (int l_iI = 0; l_iI < l_iCount; l_iI++)
        if (l_bShadows && m_oFrame.m_vLights[(size_t)l_iI].m_bCastShadows) l_iWanted += m_oFrame.m_vLights[(size_t)l_iI].m_eType == sLight::eType::Point ? 6 : 1;
    l_iWanted = std::min(l_iWanted, m_iMaxShadowTiles);
    const int l_iGrid = l_iWanted > 0 ? (int)std::ceil(std::sqrt((double)l_iWanted)) : 1;
    const int l_iSize = std::clamp(m_oFrame.m_iShadowMapSize, 256, 8192);
    const int l_iTilePx = l_iSize / l_iGrid;
    const float l_fTexelUv = 1.0f / (float)l_iSize;

    for (int l_iI = 0; l_iI < l_iCount; l_iI++) {
        const sLight& l_oL = m_oFrame.m_vLights[(size_t)l_iI];
        const glm::vec3 l_v3Dir = glm::length(l_oL.m_v3Direction) > 0 ? glm::normalize(l_oL.m_v3Direction) : glm::vec3(0, -1, 0);
        const float l_fType = l_oL.m_eType == sLight::eType::Directional ? 0.0f : l_oL.m_eType == sLight::eType::Point ? 1.0f : 2.0f;
        m_arrLightPos[l_iI] = glm::vec4(l_oL.m_v3Position, l_fType);
        m_arrLightDirs[l_iI] = glm::vec4(l_v3Dir, std::max(l_oL.m_fRange, 0.0f));
        const float l_fCosOuter = std::cos(std::clamp(l_oL.m_fOuterCone, 0.001f, 1.57f));
        const float l_fCosInner = std::cos(std::clamp(std::min(l_oL.m_fInnerCone, l_oL.m_fOuterCone), 0.0f, 1.57f));
        float l_fBias = 0.0f, l_fNormalOffset = 0.0f;
        int l_iFirst = -1;
        const int l_iNeed = l_oL.m_eType == sLight::eType::Point ? 6 : 1;
        if (l_bShadows && l_oL.m_bCastShadows && (int)l_vJobs.size() + l_iNeed <= m_iMaxShadowTiles) {
            l_iFirst = (int)l_vJobs.size();
            // How far the light reaches: its range, else the far side of the bounds.
            const float l_fReach = l_oL.m_fRange > 0 ? l_oL.m_fRange : glm::length(l_oL.m_v3Position - l_v3C) + l_fRadius;
            if (l_iI == 0 && l_bAreas) {
                const float l_fR = f_SunAreas(l_v3Dir, l_v3C, l_fRadius, l_iTilePx, l_vJobs);
                l_fNormalOffset = 2.0f * l_fR / (float)l_iTilePx * 2.0f;
                l_fBias = 0.02f / (l_fRadius * 4.0f);   // 2 cm in the first area, more in the coarser ones (the shader)
            } else if (l_oL.m_eType == sLight::eType::Directional) {
                const glm::mat4 l_mat4V = f_LookAlong(l_v3C - l_v3Dir * l_fRadius * 2.0f, l_v3Dir);
                l_vJobs.push_back({l_mat4V, f_OrthoFor(l_fRadius, 0.0f, l_fRadius * 4.0f)});
                l_fNormalOffset = 2.0f * l_fRadius / (float)l_iTilePx * 2.5f;   // world size of a texel, x 2.5
                l_fBias = 0.001f;   // orthographic: depth is linear, 0.1% of the 4 r depth range
            } else {
                const float l_fFovY = l_oL.m_eType == sLight::eType::Spot ? std::min(2.0f * std::clamp(l_oL.m_fOuterCone, 0.01f, 1.5f) + 0.1f, 3.0f)
                                                               : glm::radians(91.0f);   // a cube face (a hair wider: no seams)
                const float l_fZf = std::max(l_fReach, 0.01f), l_fZn = std::max(l_fZf * 0.01f, 0.01f);   // near: depth precision
                const glm::mat4 l_mat4Proj = f_Projection(glm::degrees(l_fFovY), 1.0f, l_fZn, l_fZf);
                if (l_oL.m_eType == sLight::eType::Spot) {
                    l_vJobs.push_back({f_LookAlong(l_oL.m_v3Position, l_v3Dir), l_mat4Proj});
                } else {   // faces in the shader's order: +X -X +Y -Y +Z -Z
                    const glm::vec3 l_arrAxes[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
                    for (const glm::vec3& l_v3A : l_arrAxes) l_vJobs.push_back({f_LookAlong(l_oL.m_v3Position, l_v3A), l_mat4Proj});
                }
                l_fNormalOffset = 2.0f * std::tan(l_fFovY * 0.5f) / (float)l_iTilePx * 2.0f;   // x distance in the shader
                l_fBias = 0.0f;   // perspective: the shader steps towards the light instead (in world units)
            }
        }
        m_arrLightColors[l_iI] = glm::vec4(l_oL.m_v3Color * l_oL.m_fIntensity, (float)l_iFirst);
        m_arrLightSpot[l_iI] = glm::vec4(l_fCosOuter, 1.0f / std::max(l_fCosInner - l_fCosOuter, 1e-4f), l_fBias * m_oFrame.m_fShadowBias,
                                   l_fNormalOffset * m_oFrame.m_fShadowBias);
    }
    m_iTiles = (int)l_vJobs.size();
    m_v4LightCount = glm::vec4((float)l_iCount, m_oFrame.m_fAmbient, l_fTexelUv, m_iTiles > 0 ? 1.0f : 0.0f);
    return {std::move(l_vJobs), l_iGrid, l_iSize, l_iTilePx};
}

// One view per tile, into its square of the atlas.
void cGltfRenderer::sImpl::f_SetShadowViews(const sShadowPlan& l_oPlan) {
    const std::vector<sTileJob>& l_vJobs = l_oPlan.m_vJobs;
    const int l_iGrid = l_oPlan.m_iGrid, l_iSize = l_oPlan.m_iSize, l_iTilePx = l_oPlan.m_iTilePx;
    const bgfx::Caps* l_pCaps = bgfx::getCaps();
    if (m_iTiles > 0 && f_EnsureAtlas(l_iSize)) {
        const float l_fSy = l_pCaps->originBottomLeft ? 0.5f : -0.5f;
        const float l_fSz = l_pCaps->homogeneousDepth ? 0.5f : 1.0f, l_fTz = l_pCaps->homogeneousDepth ? 0.5f : 0.0f;
        glm::mat4 l_mat4Crop(1.0f);   // clip -> texture (uv 0..1, depth 0..1)
        l_mat4Crop[0][0] = 0.5f;
        l_mat4Crop[1][1] = l_fSy;
        l_mat4Crop[2][2] = l_fSz;
        l_mat4Crop[3] = glm::vec4(0.5f, 0.5f, l_fTz, 1.0f);
        const float l_fS = (float)l_iTilePx / (float)l_iSize;
        for (int l_iK = 0; l_iK < m_iTiles; l_iK++) {
            const int l_iTx = (l_iK % l_iGrid) * l_iTilePx, l_iTy = (l_iK / l_iGrid) * l_iTilePx;   // pixels from the top-left
            const uint16_t l_u16V = uint16_t(m_u16Base + l_iK);
            bgfx::setViewFrameBuffer(l_u16V, m_oAtlasFb);
            bgfx::setViewRect(l_u16V, (uint16_t)l_iTx, (uint16_t)l_iTy, (uint16_t)l_iTilePx, (uint16_t)l_iTilePx);
            bgfx::setViewClear(l_u16V, BGFX_CLEAR_DEPTH, 0, 1.0f, 0);
            bgfx::setViewTransform(l_u16V, glm::value_ptr(l_vJobs[(size_t)l_iK].m_mat4View), glm::value_ptr(l_vJobs[(size_t)l_iK].m_mat4Proj));
            bgfx::touch(l_u16V);
            const float l_fU0 = (float)l_iTx / (float)l_iSize;
            const float l_fV0 = l_pCaps->originBottomLeft ? 1.0f - (float)(l_iTy + l_iTilePx) / (float)l_iSize : (float)l_iTy / (float)l_iSize;
            glm::mat4 l_mat4Tile(1.0f);
            l_mat4Tile[0][0] = l_fS;
            l_mat4Tile[1][1] = l_fS;
            l_mat4Tile[3] = glm::vec4(l_fU0, l_fV0, 0.0f, 1.0f);
            m_fTilePixels = (float)l_iTilePx;
            m_arrTileViewProj[l_iK] = l_vJobs[(size_t)l_iK].m_mat4Proj * l_vJobs[(size_t)l_iK].m_mat4View;
            m_arrShadowMtx[l_iK] = l_mat4Tile * l_mat4Crop * l_vJobs[(size_t)l_iK].m_mat4Proj * l_vJobs[(size_t)l_iK].m_mat4View;
            m_arrShadowRect[l_iK] = glm::vec4(l_fU0, l_fV0, l_fU0 + l_fS, l_fV0 + l_fS);
        }
    } else {
        m_iTiles = 0;
        m_v4LightCount.w = 0.0f;
    }
}

// On the screen, or into a picture of its own (smaller: sFrame::m_uTargetW; smooth edges: m_iEdgeSamples), put onto it after.
int cGltfRenderer::sImpl::f_SetColourViews(uint32_t l_uWidth, uint32_t l_uHeight, uint32_t l_uClearRgba) {
    const bgfx::Caps* l_pCaps = bgfx::getCaps();
    int l_iDraws = 0;
    const bool l_bSmaller = m_oFrame.m_uTargetW > 0 && m_oFrame.m_uTargetH > 0 && (m_oFrame.m_uTargetW < l_uWidth || m_oFrame.m_uTargetH < l_uHeight);
    const uint32_t l_uW = l_bSmaller ? m_oFrame.m_uTargetW : l_uWidth, l_uH = l_bSmaller ? m_oFrame.m_uTargetH : l_uHeight;
    m_bHdr = m_oFrame.m_oFinish.m_bOn && m_oFrame.m_iDebug == 0 && m_oPost.f_Supported() &&
             f_EnsureTarget(l_uW, l_uH, false, m_oPost.f_Samples(m_oFrame.m_iEdgeSamples), true);
    if (!m_bHdr) { m_oPost.f_ReleaseGlow(); m_oPost.f_ReleaseShade(); }
    const bool l_bPicture = m_bHdr || ((l_bSmaller || m_oFrame.m_iEdgeSamples >= 2) && bgfx::isValid(m_oCopy) &&   // smooth edges need it too
                                       f_EnsureTarget(l_uW, l_uH, !m_oFrame.m_bSrgbOut, m_oFrame.m_iEdgeSamples, false));
    if (!l_bPicture && bgfx::isValid(m_oTargetFb)) f_ReleaseTarget();   // (straight to the screen again: its memory freed)
    m_uDrawW = l_bPicture ? l_uW : l_uWidth;
    m_uDrawH = l_bPicture ? l_uH : l_uHeight;
    bgfx::setViewClear(m_u16View, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, m_bHdr ? l_uClearRgba & 0xffffff00u : l_uClearRgba, 1.0f, 0);
    bgfx::setViewClear(uint16_t(m_u16View + 1), BGFX_CLEAR_NONE);
    for (uint16_t l_u16V : {m_u16View, uint16_t(m_u16View + 1)}) {
        bgfx::setViewFrameBuffer(l_u16V, l_bPicture ? m_oTargetFb : bgfx::FrameBufferHandle BGFX_INVALID_HANDLE);
        bgfx::setViewRect(l_u16V, 0, 0, (uint16_t)m_uDrawW, (uint16_t)m_uDrawH);
        bgfx::setViewTransform(l_u16V, glm::value_ptr(m_oFrame.m_mat4View), glm::value_ptr(m_oFrame.m_mat4Proj));
    }
    bgfx::setViewMode(m_u16View, bgfx::ViewMode::DepthAscending);                  // solid: near to far (f_SolidOrder)
    bgfx::setViewMode(uint16_t(m_u16View + 1), bgfx::ViewMode::DepthDescending);   // blended: far to near
    bgfx::touch(m_u16View);
    l_iDraws = m_oRich.f_Begin(m_oFrame, uint16_t(m_u16View + 2), m_bHdr ? m_oTargetColor : bgfx::TextureHandle BGFX_INVALID_HANDLE, l_uW, l_uH);   // (the stretch's view: not used then)
    if (m_bHdr) {
        const uint16_t l_u16Post = uint16_t(m_u16View + 3);
        const bgfx::TextureHandle l_oShafts = m_oRich.f_Shafts(uint16_t(l_u16Post + cPostPass::m_u16Views - 2), m_oTargetColor, l_uW, l_uH, m_oFrame, [&] { f_BindLights(); });
        return l_iDraws + (bgfx::isValid(l_oShafts) ? 1 : 0) +
               m_oPost.f_Submit(l_u16Post, m_oTargetColor, l_uW, l_uH, l_uWidth, l_uHeight, m_oFrame.m_oFinish, m_oFrame.m_mat4Proj, m_oFrame.m_bSrgbOut, l_oShafts, m_oFrame.m_fWindTime);
    }
    if (l_bPicture && bgfx::getAvailTransientVertexBuffer(6, m_oCopyLay) >= 6) {
        // The stretch: the last view (after the blended one), the whole screen, the picture drawn over it (no blending),
        // read smoothly. A bottom-left-origin backend (OpenGL) stored it upside down.
        const uint16_t l_u16Copy = uint16_t(m_u16View + 2);
        const float l_fW = (float)l_uWidth, l_fH = (float)l_uHeight;
        bgfx::setViewFrameBuffer(l_u16Copy, BGFX_INVALID_HANDLE);
        bgfx::setViewRect(l_u16Copy, 0, 0, (uint16_t)l_uWidth, (uint16_t)l_uHeight);
        bgfx::setViewClear(l_u16Copy, BGFX_CLEAR_NONE);
        const glm::mat4 l_mat4Ortho = l_pCaps->homogeneousDepth ? glm::orthoRH_NO(0.0f, l_fW, l_fH, 0.0f, -1.0f, 1.0f)
                                                                : glm::orthoRH_ZO(0.0f, l_fW, l_fH, 0.0f, -1.0f, 1.0f);
        bgfx::setViewTransform(l_u16Copy, nullptr, glm::value_ptr(l_mat4Ortho));
        struct sCopyVertex { float m_fX, m_fY, m_fU, m_fV, m_fR, m_fG, m_fB, m_fA, m_fSolid; };
        bgfx::TransientVertexBuffer l_oTvb;
        bgfx::allocTransientVertexBuffer(&l_oTvb, 6, m_oCopyLay);
        sCopyVertex* l_pV = reinterpret_cast<sCopyVertex*>(l_oTvb.data);
        const float l_fV0 = l_pCaps->originBottomLeft ? 1.0f : 0.0f, l_fV1 = 1.0f - l_fV0;
        const sCopyVertex l_oA{0, 0, 0, l_fV0, 1, 1, 1, 1, 0}, l_oB{l_fW, 0, 1, l_fV0, 1, 1, 1, 1, 0};
        const sCopyVertex l_oC{l_fW, l_fH, 1, l_fV1, 1, 1, 1, 1, 0}, l_oD{0, l_fH, 0, l_fV1, 1, 1, 1, 1, 0};
        l_pV[0] = l_oA; l_pV[1] = l_oB; l_pV[2] = l_oC; l_pV[3] = l_oA; l_pV[4] = l_oC; l_pV[5] = l_oD;
        const glm::vec4 l_v4Mode(0.0f, 1.0f, 0.0f, 0.0f);   // a plain copy, opacity 1
        bgfx::setUniform(m_oUCopyMode, &l_v4Mode);
        bgfx::setTexture(0, m_oSCopy, m_oTargetColor, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
        bgfx::setVertexBuffer(0, &l_oTvb);
        bgfx::setState(BGFX_STATE_WRITE_RGB);
        bgfx::submit(l_u16Copy, m_oCopy);
        l_iDraws++;
    }
    return l_iDraws;
}

void cGltfRenderer::sImpl::f_SetHaze(bool l_bNone) {
    const sHaze& l_oH = m_oFrame.m_oHaze;
    const bool l_bOn = !l_bNone && l_oH.m_fDensity > 0.0f && !m_oFrame.m_vLights.empty();
    const glm::vec4 l_v4Haze(l_bOn ? l_oH.m_fDensity : 0.0f, l_oH.m_fThin, l_oH.m_fStart, l_bOn ? l_oH.m_fMax : 0.0f);
    glm::vec4 l_v4Color(l_oH.m_v3Color, l_bOn ? l_oH.m_fDisc : 0.0f), l_v4Sun(0.0f, 1.0f, 0.0f, 0.0f), l_v4SunColor(0.0f);
    if (l_bOn) {
        const sLight& l_oSun = m_oFrame.m_vLights[0];
        l_v4Sun = glm::vec4(-glm::normalize(l_oSun.m_v3Direction), l_oH.m_fSun);
        l_v4SunColor = glm::vec4(l_oSun.m_v3Color * l_oSun.m_fIntensity, 0.0f);
    }
    bgfx::setUniform(m_oUHaze, &l_v4Haze);
    bgfx::setUniform(m_oUHazeColor, &l_v4Color);
    bgfx::setUniform(m_oUHazeSun, &l_v4Sun);
    bgfx::setUniform(m_oUHazeSunColor, &l_v4SunColor);
}

int cGltfRenderer::sImpl::f_DrawSky() {
    int l_iDraws = 0;
    const bool l_bEnv = m_oFrame.m_bEnvironment && bgfx::isValid(m_oEnvTex);
    m_v4EnvParams = glm::vec4(l_bEnv ? 1.0f : 0.0f, float(gltf::sEnvironment::m_iRoughLevels - 1), m_oFrame.m_fEnvironmentYaw,
                            m_oFrame.m_fEnvironmentIntensity);
    if (l_bEnv && m_oFrame.m_bBackground && bgfx::isValid(m_oSky)) {
        const glm::mat4 l_mat4Inv = glm::inverse(m_oFrame.m_mat4Proj * m_oFrame.m_mat4View);
        const glm::vec4 l_v4Cam(m_oFrame.m_v3Eye, m_oFrame.m_fExposure), l_v4SkyBlur(std::clamp(m_oFrame.m_fBackgroundBlur, 0.0f, 1.0f) * m_v4EnvParams.y, 0, 0, 0);
        const glm::vec4 l_v4Sky(m_oFrame.m_v3Sky, f_SrgbInShader() ? 1.0f : 0.0f), l_v4Ground(m_oFrame.m_v3Ground, f_ToneMode());
        bgfx::setUniform(m_oUSkyMtx, glm::value_ptr(l_mat4Inv));
        bgfx::setUniform(m_oUCamPos, &l_v4Cam);
        bgfx::setUniform(m_oUSky, &l_v4Sky);
        bgfx::setUniform(m_oUGround, &l_v4Ground);
        bgfx::setUniform(m_oUEnvParams, &m_v4EnvParams);
        bgfx::setUniform(m_oUEnvSky, &l_v4SkyBlur);
        f_SetHaze(false);
        bgfx::setTexture(9, m_oSEnv, m_oEnvTex);
        bgfx::setVertexBuffer(0, m_oSkyVb);
        bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_DEPTH_TEST_LEQUAL);   // at depth 1: only where nothing is drawn
        bgfx::submit(m_u16View, m_oSky, m_uSkyOrder);
        l_iDraws++;
    }
    return l_iDraws;
}

void cGltfRenderer::begin(uint16_t l_u16ViewId, const sFrame& l_oFrame, uint32_t l_uWidth, uint32_t l_uHeight, uint32_t l_uClearRgba) {
    sImpl& l_oR = *m_upImpl;
    l_oR.m_u16Base = l_u16ViewId;
    l_oR.m_u16View = uint16_t(l_u16ViewId + m_iMaxShadowTiles);
    l_oR.m_oFrame = l_oFrame;
    l_oR.m_mat4ViewProj = l_oFrame.m_mat4Proj * l_oFrame.m_mat4View;
    l_oR.m_fViewPixels = (float)l_uHeight;
    m_oStats = sStats();

    const sImpl::sShadowPlan l_oPlan = l_oR.f_SetLights();
    m_oStats.m_iShadowTiles = l_oR.m_iTiles;
    l_oR.f_SetShadowViews(l_oPlan);
    m_oStats.m_iDrawCalls += l_oR.f_SetColourViews(l_uWidth, l_uHeight, l_uClearRgba);
    m_oStats.m_iDrawCalls += l_oR.f_DrawSky();
}

bool cGltfRenderer::f_SetEnvironment(const gltf::sEnvironment& l_oEnv, std::string* l_pError) {
    sImpl& l_oR = *m_upImpl;
    auto l_fnFail = [&](const char* l_pszWhy) {
        if (l_pError) *l_pError = l_pszWhy;
        std::fprintf(stderr, "[gltf] environment: %s\n", l_pszWhy);
        return false;
    };
    if (!l_oR.m_bReady) return l_fnFail("the renderer is not started");
    if (!l_oEnv.f_Valid() || l_oEnv.m_iFaceSize > 4096) return l_fnFail("an empty environment");
    if ((bgfx::getCaps()->formats[bgfx::TextureFormat::RGBA16F] & BGFX_CAPS_FORMAT_TEXTURE_CUBE) == 0)
        return l_fnFail("this backend cannot sample RGBA16F cubemaps");
    f_ClearEnvironment();
    const uint16_t l_u16Size = (uint16_t)l_oEnv.m_iFaceSize;
    l_oR.m_oEnvTex = bgfx::createTextureCube(l_u16Size, l_oEnv.f_Mips() > 1, 1, bgfx::TextureFormat::RGBA16F, BGFX_SAMPLER_UVW_CLAMP);
    if (!bgfx::isValid(l_oR.m_oEnvTex)) return l_fnFail("the cubemap could not be made");
    l_oR.m_oEnvMark.f_Set("(the sky's light)", toms::res::eMemoryPlace::Video, (size_t)l_u16Size * l_u16Size * 6 * 8 * (l_oEnv.f_Mips() > 1 ? 4 : 3) / 3);
    const uint16_t l_u16One = bx::halfFromFloat(1.0f);
    for (int l_iMip = 0; l_iMip < l_oEnv.f_Mips(); l_iMip++)
        for (int l_iFace = 0; l_iFace < 6; l_iFace++) {
            const uint16_t l_u16S = uint16_t(std::max(l_u16Size >> l_iMip, 1));
            const size_t l_nFace = (size_t)(l_iMip * 6 + l_iFace);
            if (l_nFace < l_oEnv.m_vHalfFaces.size() && l_oEnv.m_vHalfFaces[l_nFace].size() == (size_t)l_u16S * l_u16S * 4) {   // packed already (f_PackHalf)
                bgfx::updateTextureCube(l_oR.m_oEnvTex, 0, (uint8_t)l_iFace, (uint8_t)l_iMip, 0, 0, l_u16S, l_u16S,
                                        bgfx::copy(l_oEnv.m_vHalfFaces[l_nFace].data(), uint32_t(l_u16S) * l_u16S * 8));
                continue;
            }
            const std::vector<float>& l_vPx = l_oEnv.m_vFaces[l_nFace];
            const bgfx::Memory* l_pMem = bgfx::alloc(uint32_t(l_u16S) * l_u16S * 8);
            uint16_t* l_pO = (uint16_t*)l_pMem->data;
            for (size_t l_nI = 0; l_nI < (size_t)l_u16S * l_u16S; l_nI++) {
                for (int l_iC = 0; l_iC < 3; l_iC++) {
                    const float l_fV = l_vPx[l_nI * 3 + (size_t)l_iC];
                    l_pO[l_nI * 4 + (size_t)l_iC] = bx::halfFromFloat(l_fV > 0.0f ? std::min(l_fV, 60000.0f) : 0.0f);   // (NaN -> 0)
                }
                l_pO[l_nI * 4 + 3] = l_u16One;
            }
            bgfx::updateTextureCube(l_oR.m_oEnvTex, 0, (uint8_t)l_iFace, (uint8_t)l_iMip, 0, 0, l_u16S, l_u16S, l_pMem);
        }
    for (int l_iI = 0; l_iI < 9; l_iI++) l_oR.m_arrEnvSH[l_iI] = glm::vec4(l_oEnv.m_arrSh[l_iI], 0.0f);
    return true;
}

void cGltfRenderer::f_ClearEnvironment() {
    sImpl& l_oR = *m_upImpl;
    if (bgfx::isValid(l_oR.m_oEnvTex)) bgfx::destroy(l_oR.m_oEnvTex);
    l_oR.m_oEnvTex = BGFX_INVALID_HANDLE;
    l_oR.m_oEnvMark.f_Clear();
}

}  // namespace toms::next
