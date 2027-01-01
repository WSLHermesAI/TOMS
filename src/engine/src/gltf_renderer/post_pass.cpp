// post_pass.cpp -- see post_pass.h.
#include "post_pass.h"

#include "embedded_shaders.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>

namespace toms::next {

void cPostPass::f_Init() {
    if (bgfx::isValid(m_oSTex)) return;
    const uint32_t l_uCaps = bgfx::getCaps()->formats[bgfx::TextureFormat::RGBA16F];
    m_oDown = f_CreateEmbeddedProgram(eShaderProgram::BloomDown);
    m_oUp = f_CreateEmbeddedProgram(eShaderProgram::BloomUp);
    m_oFinish = f_CreateEmbeddedProgram(eShaderProgram::Finish);
    m_oShade = f_CreateEmbeddedProgram(eShaderProgram::Shade);
    m_oShadeBlur = f_CreateEmbeddedProgram(eShaderProgram::ShadeBlur);
    m_bSupported = (l_uCaps & BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER) != 0 && (l_uCaps & BGFX_CAPS_FORMAT_TEXTURE_2D) != 0 &&
                   bgfx::isValid(m_oDown) && bgfx::isValid(m_oUp) && bgfx::isValid(m_oFinish);
    m_bSamples = (l_uCaps & BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA) != 0;
    m_oSTex = bgfx::createUniform("s_tex", bgfx::UniformType::Sampler);
    m_oSGlow = bgfx::createUniform("s_glow", bgfx::UniformType::Sampler);
    m_oSShade = bgfx::createUniform("s_shade", bgfx::UniformType::Sampler);
    m_oUShadeView = bgfx::createUniform("u_shadeView", bgfx::UniformType::Vec4);
    m_oUShadeMore = bgfx::createUniform("u_shadeMore", bgfx::UniformType::Vec4);
    m_oUParams = bgfx::createUniform("u_postParams", bgfx::UniformType::Vec4);
    m_oUGrade = bgfx::createUniform("u_postGrade", bgfx::UniformType::Vec4);
    m_oUTint = bgfx::createUniform("u_postTint", bgfx::UniformType::Vec4);
    m_oSShafts = bgfx::createUniform("s_shafts", bgfx::UniformType::Sampler);
    m_oULens = bgfx::createUniform("u_postLens", bgfx::UniformType::Vec4);
    m_oUTexel = bgfx::createUniform("u_postTexel", bgfx::UniformType::Vec4);
    static const uint32_t l_uBlack = 0xff000000u;
    m_oBlack = bgfx::createTexture2D(1, 1, false, 1, bgfx::TextureFormat::RGBA8, BGFX_SAMPLER_UVW_CLAMP, bgfx::copy(&l_uBlack, 4));
    m_oLayout.begin()   // (what vs_sprite reads)
        .add(bgfx::Attrib::Position, 2, bgfx::AttribType::Float)
        .add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
        .add(bgfx::Attrib::Color0, 4, bgfx::AttribType::Float)
        .add(bgfx::Attrib::TexCoord1, 1, bgfx::AttribType::Float)
        .end();
}

void cPostPass::f_ReleaseGlow() {
    for (sStep& l_oS : m_arrSteps) {
        if (bgfx::isValid(l_oS.m_oFb)) bgfx::destroy(l_oS.m_oFb);   // (its texture too: it owns it)
        l_oS = sStep();
    }
    m_iSteps = 0;
    m_uForW = m_uForH = 0;
}

void cPostPass::f_ReleaseShade() {
    for (sStep& l_oS : m_arrShade) {
        if (bgfx::isValid(l_oS.m_oFb)) bgfx::destroy(l_oS.m_oFb);
        l_oS = sStep();
    }
}

void cPostPass::f_Shutdown() {
    f_ReleaseGlow();
    f_ReleaseShade();
    for (bgfx::ProgramHandle* l_pP : {&m_oDown, &m_oUp, &m_oFinish, &m_oShade, &m_oShadeBlur}) {
        if (bgfx::isValid(*l_pP)) bgfx::destroy(*l_pP);
        *l_pP = BGFX_INVALID_HANDLE;
    }
    for (bgfx::UniformHandle* l_pU : {&m_oSTex, &m_oSGlow, &m_oUParams, &m_oUGrade, &m_oUTint, &m_oSShade, &m_oUShadeView, &m_oUShadeMore, &m_oSShafts, &m_oULens, &m_oUTexel}) {
        if (bgfx::isValid(*l_pU)) bgfx::destroy(*l_pU);
        *l_pU = BGFX_INVALID_HANDLE;
    }
    if (bgfx::isValid(m_oBlack)) bgfx::destroy(m_oBlack);
    m_oBlack = BGFX_INVALID_HANDLE;
    m_bSupported = false;
}

// Full: from half the scene's size down; half: from a quarter, so about a quarter of the work and the same width of glow.
bool cPostPass::f_EnsureGlow(uint32_t l_uW, uint32_t l_uH, bool l_bHalf) {
    if (m_iSteps > 0 && m_uForW == l_uW && m_uForH == l_uH && m_bForHalf == l_bHalf) return true;
    f_ReleaseGlow();
    uint32_t l_uSw = l_uW >> (l_bHalf ? 2 : 1), l_uSh = l_uH >> (l_bHalf ? 2 : 1);
    const int l_iWanted = l_bHalf ? m_iMaxSteps - 1 : m_iMaxSteps;
    for (int l_iI = 0; l_iI < l_iWanted && l_uSw >= 4 && l_uSh >= 4; l_iI++, l_uSw >>= 1, l_uSh >>= 1) {
        sStep& l_oS = m_arrSteps[l_iI];
        l_oS.m_u16W = (uint16_t)l_uSw;
        l_oS.m_u16H = (uint16_t)l_uSh;
        l_oS.m_oTex = bgfx::createTexture2D(l_oS.m_u16W, l_oS.m_u16H, false, 1, bgfx::TextureFormat::RGBA16F,
                                            BGFX_TEXTURE_RT | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
        if (!bgfx::isValid(l_oS.m_oTex)) break;
        l_oS.m_oFb = bgfx::createFrameBuffer(1, &l_oS.m_oTex, true);
        if (!bgfx::isValid(l_oS.m_oFb)) break;
        m_iSteps = l_iI + 1;
    }
    m_uForW = l_uW;
    m_uForH = l_uH;
    m_bForHalf = l_bHalf;
    return m_iSteps > 0;
}

bool cPostPass::f_Quad(uint16_t l_u16View, bgfx::FrameBufferHandle l_oTo, uint32_t l_uW, uint32_t l_uH, bgfx::ProgramHandle l_oProgram, uint64_t l_u64State) {
    if (bgfx::getAvailTransientVertexBuffer(6, m_oLayout) < 6) return false;
    const bgfx::Caps* l_pCaps = bgfx::getCaps();
    const float l_fW = (float)l_uW, l_fH = (float)l_uH;
    bgfx::setViewFrameBuffer(l_u16View, l_oTo);
    bgfx::setViewRect(l_u16View, 0, 0, (uint16_t)l_uW, (uint16_t)l_uH);
    bgfx::setViewClear(l_u16View, BGFX_CLEAR_NONE);
    const glm::mat4 l_mat4Ortho = l_pCaps->homogeneousDepth ? glm::orthoRH_NO(0.0f, l_fW, l_fH, 0.0f, -1.0f, 1.0f)
                                                            : glm::orthoRH_ZO(0.0f, l_fW, l_fH, 0.0f, -1.0f, 1.0f);
    bgfx::setViewTransform(l_u16View, nullptr, glm::value_ptr(l_mat4Ortho));
    struct sPoint { float m_fX, m_fY, m_fU, m_fV, m_fR, m_fG, m_fB, m_fA, m_fSolid; };
    bgfx::TransientVertexBuffer l_oTvb;
    bgfx::allocTransientVertexBuffer(&l_oTvb, 6, m_oLayout);
    sPoint* l_pV = reinterpret_cast<sPoint*>(l_oTvb.data);
    const float l_fV0 = l_pCaps->originBottomLeft ? 1.0f : 0.0f, l_fV1 = 1.0f - l_fV0;   // (OpenGL stores a picture upside down)
    const sPoint l_oA{0, 0, 0, l_fV0, 1, 1, 1, 1, 0}, l_oB{l_fW, 0, 1, l_fV0, 1, 1, 1, 1, 0};
    const sPoint l_oC{l_fW, l_fH, 1, l_fV1, 1, 1, 1, 1, 0}, l_oD{0, l_fH, 0, l_fV1, 1, 1, 1, 1, 0};
    l_pV[0] = l_oA; l_pV[1] = l_oB; l_pV[2] = l_oC; l_pV[3] = l_oA; l_pV[4] = l_oC; l_pV[5] = l_oD;
    bgfx::setVertexBuffer(0, &l_oTvb);
    bgfx::setState(l_u64State);
    bgfx::submit(l_u16View, l_oProgram);
    return true;
}

int cPostPass::f_Shade(uint16_t l_u16First, bgfx::TextureHandle l_oScene, uint32_t l_uW, uint32_t l_uH, const cGltfRenderer::sFinish& l_oF,
                       const glm::mat4& l_mat4Proj) {
    const uint16_t l_u16W = (uint16_t)std::max(l_uW / 2, 1u), l_u16H = (uint16_t)std::max(l_uH / 2, 1u);
    if (l_oF.m_fShade <= 0.0f || !bgfx::isValid(m_oShade) || !bgfx::isValid(m_oShadeBlur)) { f_ReleaseShade(); return 0; }
    if (m_arrShade[0].m_u16W != l_u16W || m_arrShade[0].m_u16H != l_u16H || !bgfx::isValid(m_arrShade[1].m_oFb)) {
        f_ReleaseShade();
        for (sStep& l_oS : m_arrShade) {
            l_oS.m_oTex = bgfx::createTexture2D(l_u16W, l_u16H, false, 1, bgfx::TextureFormat::RGBA8, BGFX_TEXTURE_RT | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
            if (!bgfx::isValid(l_oS.m_oTex)) return 0;
            l_oS.m_oFb = bgfx::createFrameBuffer(1, &l_oS.m_oTex, true);
            l_oS.m_u16W = l_u16W;
            l_oS.m_u16H = l_u16H;
            if (!bgfx::isValid(l_oS.m_oFb)) return 0;
        }
    }
    const uint32_t l_uPoint = BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP | BGFX_SAMPLER_POINT, l_uClamp = BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP;
    const glm::vec4 l_v4P(1.0f / (float)l_uW, 1.0f / (float)l_uH, l_oF.m_fShadeReach, l_oF.m_fShade);
    const glm::vec4 l_v4View(1.0f / l_mat4Proj[0][0], 1.0f / l_mat4Proj[1][1], l_mat4Proj[2][0] / l_mat4Proj[0][0], l_mat4Proj[2][1] / l_mat4Proj[1][1]);
    const glm::vec4 l_v4More(0.5f * (float)l_uH * l_mat4Proj[1][1], l_oF.m_fShadeFar, bgfx::getCaps()->originBottomLeft ? 1.0f : 0.0f, 0.0f);
    bgfx::setUniform(m_oUParams, &l_v4P);
    bgfx::setUniform(m_oUShadeView, &l_v4View);
    bgfx::setUniform(m_oUShadeMore, &l_v4More);
    bgfx::setTexture(0, m_oSTex, l_oScene, l_uPoint);
    int l_iDraws = f_Quad(l_u16First, m_arrShade[0].m_oFb, l_u16W, l_u16H, m_oShade, BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A);
    for (int l_iI = 0; l_iI < 2; l_iI++) {   // across, then down (back into the first)
        const glm::vec4 l_v4Step(l_iI ? 0.0f : 1.0f / (float)l_u16W, l_iI ? 1.0f / (float)l_u16H : 0.0f, 0.0f, 0.0f);
        bgfx::setUniform(m_oUParams, &l_v4Step);
        bgfx::setTexture(0, m_oSTex, m_arrShade[l_iI].m_oTex, l_uClamp);
        bgfx::setTexture(1, m_oSGlow, l_oScene, l_uPoint);
        l_iDraws += f_Quad(uint16_t(l_u16First + 1 + l_iI), m_arrShade[1 - l_iI].m_oFb, l_u16W, l_u16H, m_oShadeBlur, BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A);
    }
    return l_iDraws;
}

int cPostPass::f_Submit(uint16_t l_u16First, bgfx::TextureHandle l_oScene, uint32_t l_uW, uint32_t l_uH, uint32_t l_uScreenW, uint32_t l_uScreenH,
                        const cGltfRenderer::sFinish& l_oF, const glm::mat4& l_mat4Proj, bool l_bSrgbOut, bgfx::TextureHandle l_oShafts, float l_fSeconds) {
    int l_iDraws = f_Shade(l_u16First, l_oScene, l_uW, l_uH, l_oF, l_mat4Proj);
    const bool l_bShade = l_iDraws > 0;
    const uint32_t l_uClamp = BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP;
    uint16_t l_u16V = uint16_t(l_u16First + 3);
    const bool l_bGlow = l_oF.m_iGlow > 0 && l_oF.m_fGlow > 0.0f && f_EnsureGlow(l_uW, l_uH, l_oF.m_iGlow == 1);
    if (!l_bGlow && m_iSteps > 0) f_ReleaseGlow();
    if (l_bGlow) {
        for (int l_iI = 0; l_iI < m_iSteps; l_iI++) {   // down
            const uint32_t l_uFromW = l_iI ? m_arrSteps[l_iI - 1].m_u16W : l_uW, l_uFromH = l_iI ? m_arrSteps[l_iI - 1].m_u16H : l_uH;
            const float l_fWide = l_iI == 0 && l_oF.m_iGlow == 1 ? 2.0f : 1.0f;   // (straight to a quarter: the taps twice as far apart)
            const glm::vec4 l_v4P(l_fWide / (float)l_uFromW, l_fWide / (float)l_uFromH, l_oF.m_fGlowFrom, l_iI == 0 ? 1.0f : 0.0f);
            bgfx::setUniform(m_oUParams, &l_v4P);
            bgfx::setTexture(0, m_oSTex, l_iI ? m_arrSteps[l_iI - 1].m_oTex : l_oScene, l_uClamp);
            l_iDraws += f_Quad(l_u16V++, m_arrSteps[l_iI].m_oFb, m_arrSteps[l_iI].m_u16W, m_arrSteps[l_iI].m_u16H, m_oDown, BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A);
        }
        for (int l_iI = m_iSteps - 1; l_iI > 0; l_iI--) {   // back up, each added to the bigger one
            const glm::vec4 l_v4P(1.0f / (float)m_arrSteps[l_iI].m_u16W, 1.0f / (float)m_arrSteps[l_iI].m_u16H, 0.0f, 0.0f);
            bgfx::setUniform(m_oUParams, &l_v4P);
            bgfx::setTexture(0, m_oSTex, m_arrSteps[l_iI].m_oTex, l_uClamp);
            l_iDraws += f_Quad(l_u16V++, m_arrSteps[l_iI - 1].m_oFb, m_arrSteps[l_iI - 1].m_u16W, m_arrSteps[l_iI - 1].m_u16H, m_oUp,
                               BGFX_STATE_WRITE_RGB | BGFX_STATE_BLEND_ADD);
        }
    }
    const glm::vec4 l_v4P(0.0f, l_bShade ? 1.0f : 0.0f, l_bGlow ? l_oF.m_fGlow / (float)m_iSteps : 0.0f, l_bSrgbOut ? 1.0f : 0.0f);
    const glm::vec4 l_v4Grade(l_oF.m_fSaturation, l_oF.m_fContrast, l_oF.m_fCorners, l_oF.m_fShimmer), l_v4Tint(l_oF.m_v3Tint, l_fSeconds);
    bgfx::setUniform(m_oUParams, &l_v4P);
    bgfx::setUniform(m_oUGrade, &l_v4Grade);
    bgfx::setUniform(m_oUTint, &l_v4Tint);
    const bool l_bShafts = bgfx::isValid(l_oShafts);
    const glm::vec4 l_v4Lens(l_oF.m_fSharpTo, std::max(l_oF.m_fSoftFrom, l_oF.m_fSharpTo + 0.01f), l_oF.m_fSoft, l_bShafts ? 1.0f : 0.0f);
    const glm::vec4 l_v4Texel(1.0f / (float)l_uW, 1.0f / (float)l_uH, 2.0f / (float)l_uW, 2.0f / (float)l_uH);
    bgfx::setUniform(m_oULens, &l_v4Lens);
    bgfx::setUniform(m_oUTexel, &l_v4Texel);
    bgfx::setTexture(3, m_oSShafts, l_bShafts ? l_oShafts : m_oBlack, l_uClamp);
    bgfx::setTexture(0, m_oSTex, l_oScene, l_uClamp);
    bgfx::setTexture(1, m_oSGlow, l_bGlow ? m_arrSteps[0].m_oTex : m_oBlack, l_uClamp);
    bgfx::setTexture(2, m_oSShade, l_bShade ? m_arrShade[0].m_oTex : m_oBlack, l_uClamp);
    l_iDraws += f_Quad(uint16_t(l_u16First + m_u16Views - 1), BGFX_INVALID_HANDLE, l_uScreenW, l_uScreenH, m_oFinish, BGFX_STATE_WRITE_RGB);
    return l_iDraws;
}

}  // namespace toms::next
