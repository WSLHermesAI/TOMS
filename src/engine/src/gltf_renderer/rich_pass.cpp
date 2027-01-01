// rich_pass.cpp -- see rich_pass.h.
#include "rich_pass.h"

#include "embedded_shaders.h"
#include "leaf_mask.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cmath>

namespace toms::next {

namespace {
constexpr int g_iLeafSide = 256;   // the leaves' picture, pixels
}

void cRichPass::f_Init() {
    if (bgfx::isValid(m_oSTex)) return;
    const uint32_t l_uCaps = bgfx::getCaps()->formats[bgfx::TextureFormat::RGBA16F];
    if ((l_uCaps & BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER) != 0) {
        m_oKeep = f_CreateEmbeddedProgram(eShaderProgram::Keep);
        m_oShaft = f_CreateEmbeddedProgram(eShaderProgram::Shafts);
    }
    m_oSTex = bgfx::createUniform("s_tex", bgfx::UniformType::Sampler);
    m_oSLeaf = bgfx::createUniform("s_leaf", bgfx::UniformType::Sampler);
    m_oSLast = bgfx::createUniform("s_lastFrame", bgfx::UniformType::Sampler);
    m_oULeaf = bgfx::createUniform("u_leaf", bgfx::UniformType::Vec4);
    m_oUMirror = bgfx::createUniform("u_mirror", bgfx::UniformType::Vec4);
    m_oUMirrorEye = bgfx::createUniform("u_mirrorEye", bgfx::UniformType::Vec4);
    m_oUMirrorMtx = bgfx::createUniform("u_mirrorMtx", bgfx::UniformType::Mat4);
    m_oUShaftMtx = bgfx::createUniform("u_shaftMtx", bgfx::UniformType::Mat4);
    m_oUShaftEye = bgfx::createUniform("u_shaftEye", bgfx::UniformType::Vec4);
    m_oUShaftParams = bgfx::createUniform("u_shaftParams", bgfx::UniformType::Vec4);
    m_oSHeat = bgfx::createUniform("s_heat", bgfx::UniformType::Sampler);
    m_oUHeat = bgfx::createUniform("u_heat", bgfx::UniformType::Vec4);
    m_oUHeatMap = bgfx::createUniform("u_heatMap", bgfx::UniformType::Vec4);
    const std::vector<uint8_t> l_vLeaves = f_LeafMask(g_iLeafSide);
    m_oLeaves = bgfx::createTexture2D((uint16_t)g_iLeafSide, (uint16_t)g_iLeafSide, true, 1, bgfx::TextureFormat::R8, 0, bgfx::copy(l_vLeaves.data(), (uint32_t)l_vLeaves.size()));
    static const uint32_t l_uBlack = 0u;
    m_oBlack = bgfx::createTexture2D(1, 1, false, 1, bgfx::TextureFormat::RGBA8, BGFX_SAMPLER_UVW_CLAMP, bgfx::copy(&l_uBlack, 4));
    m_oLayout.begin()   // (what vs_sprite reads)
        .add(bgfx::Attrib::Position, 2, bgfx::AttribType::Float)
        .add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
        .add(bgfx::Attrib::Color0, 4, bgfx::AttribType::Float)
        .add(bgfx::Attrib::TexCoord1, 1, bgfx::AttribType::Float)
        .end();
}

void cRichPass::f_Shutdown() {
    f_Release(m_oLast);
    f_Release(m_oShafts);
    m_oWas = m_oWill = sSeen();
    for (bgfx::ProgramHandle* l_pP : {&m_oKeep, &m_oShaft}) {
        if (bgfx::isValid(*l_pP)) bgfx::destroy(*l_pP);
        *l_pP = BGFX_INVALID_HANDLE;
    }
    for (bgfx::UniformHandle* l_pU : {&m_oSTex, &m_oSLeaf, &m_oSLast, &m_oULeaf, &m_oUMirror, &m_oUMirrorEye, &m_oUMirrorMtx, &m_oUShaftMtx, &m_oUShaftEye, &m_oUShaftParams, &m_oSHeat, &m_oUHeat, &m_oUHeatMap}) {
        if (bgfx::isValid(*l_pU)) bgfx::destroy(*l_pU);
        *l_pU = BGFX_INVALID_HANDLE;
    }
    for (bgfx::TextureHandle* l_pT : {&m_oLeaves, &m_oBlack, &m_oHeat}) {
        if (bgfx::isValid(*l_pT)) bgfx::destroy(*l_pT);
        *l_pT = BGFX_INVALID_HANDLE;
    }
}

void cRichPass::f_Release(sPicture& l_oP) {
    if (bgfx::isValid(l_oP.m_oFb)) bgfx::destroy(l_oP.m_oFb);   // (its texture too: it owns it)
    l_oP = sPicture();
}

bool cRichPass::f_Ensure(sPicture& l_oP, uint32_t l_uW, uint32_t l_uH, bool l_bMips) {
    if (bgfx::isValid(l_oP.m_oFb) && l_oP.m_u16W == l_uW && l_oP.m_u16H == l_uH) return true;
    f_Release(l_oP);
    l_oP.m_oTex = bgfx::createTexture2D((uint16_t)l_uW, (uint16_t)l_uH, l_bMips, 1, bgfx::TextureFormat::RGBA16F, BGFX_TEXTURE_RT | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
    if (!bgfx::isValid(l_oP.m_oTex)) return false;
    bgfx::Attachment l_oAt;
    l_oAt.init(l_oP.m_oTex, bgfx::Access::Write, 0, 1, 0, l_bMips ? BGFX_ATTACHMENT_AUTO_GEN_MIPS : BGFX_ATTACHMENT_NONE);
    l_oP.m_oFb = bgfx::createFrameBuffer(1, &l_oAt, true);
    if (!bgfx::isValid(l_oP.m_oFb)) { bgfx::destroy(l_oP.m_oTex); l_oP = sPicture(); return false; }
    l_oP.m_u16W = (uint16_t)l_uW;
    l_oP.m_u16H = (uint16_t)l_uH;
    return true;
}

int cRichPass::f_Begin(const cGltfRenderer::sFrame& l_oFrame, uint16_t l_u16View, bgfx::TextureHandle l_oScene, uint32_t l_uW, uint32_t l_uH) {
    const cGltfRenderer::sAir& l_oA = l_oFrame.m_oAir;
    m_v4Leaf = glm::vec4(std::clamp(l_oA.m_fLeaves, 0.0f, 1.0f), 1.0f / std::max(0.1f, l_oA.m_fLeafSize), l_oA.m_fLeafSway, l_oFrame.m_fWindTime);
    m_v4Heat = bgfx::isValid(m_oHeat) ? l_oFrame.m_v4Heat : glm::vec4(0.0f);
    m_oWas = m_oWill;
    m_oWill = sSeen();
    int l_iDraws = 0;
    if (l_oFrame.m_bReflections && bgfx::isValid(l_oScene) && bgfx::isValid(m_oKeep)) {
        const uint32_t l_uHalfW = std::max(l_uW / 2, 1u), l_uHalfH = std::max(l_uH / 2, 1u);
        if (m_oLast.m_u16W != l_uHalfW || m_oLast.m_u16H != l_uHalfH) m_oWas = sSeen();   // (made anew: nothing in it yet)
        if (f_Ensure(m_oLast, l_uHalfW, l_uHalfH, true)) {
            bgfx::setTexture(0, m_oSTex, l_oScene, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
            if (f_Quad(l_u16View, m_oLast, m_oKeep)) {
                l_iDraws = 1;
                m_oWill = {true, l_oFrame.m_mat4Proj * l_oFrame.m_mat4View, l_oFrame.m_v3Eye, l_oFrame.m_fExposure};
            }
        }
    } else {
        f_Release(m_oLast);
        m_oWas = sSeen();
    }
    const float l_fMips = m_oWas.m_bThere ? std::min(6.0f, std::floor(std::log2((float)std::max(m_oLast.m_u16W, m_oLast.m_u16H)))) : 0.0f;
    m_v4Mirror = glm::vec4(m_oWas.m_bThere ? 1.0f : 0.0f, bgfx::getCaps()->originBottomLeft ? 1.0f : 0.0f, l_fMips, 1.0f / std::max(0.01f, m_oWas.m_fExposure));
    return l_iDraws;
}

void cRichPass::f_BindLeaves() const {
    bgfx::setUniform(m_oULeaf, &m_v4Leaf);
    bgfx::setTexture(12, m_oSLeaf, m_oLeaves);
    bgfx::setUniform(m_oUHeat, &m_v4Heat);
    bgfx::setUniform(m_oUHeatMap, &m_v4HeatMap);
    bgfx::setTexture(13, m_oSHeat, bgfx::isValid(m_oHeat) ? m_oHeat : m_oBlack);
}

void cRichPass::f_SetHeatMap(int l_iW, int l_iH, const std::vector<uint8_t>& l_vNear, const glm::vec2& l_v2From, float l_fTexel) {
    if (bgfx::isValid(m_oHeat)) bgfx::destroy(m_oHeat);
    m_oHeat = BGFX_INVALID_HANDLE;
    if (l_iW <= 0 || l_iH <= 0 || l_iW > 4096 || l_iH > 4096 || l_fTexel <= 0.0f || l_vNear.size() != (size_t)l_iW * (size_t)l_iH) return;
    m_oHeat = bgfx::createTexture2D((uint16_t)l_iW, (uint16_t)l_iH, false, 1, bgfx::TextureFormat::R8, BGFX_SAMPLER_UVW_CLAMP, bgfx::copy(l_vNear.data(), (uint32_t)l_vNear.size()));
    const glm::vec2 l_v2Each(1.0f / ((float)l_iW * l_fTexel), 1.0f / ((float)l_iH * l_fTexel));
    m_v4HeatMap = glm::vec4(l_v2Each, -l_v2From * l_v2Each);
}

void cRichPass::f_BindMirror() const {
    const glm::vec4 l_v4Eye(m_oWas.m_v3Eye, 0.0f);
    bgfx::setUniform(m_oUMirror, &m_v4Mirror);
    bgfx::setUniform(m_oUMirrorEye, &l_v4Eye);
    bgfx::setUniform(m_oUMirrorMtx, glm::value_ptr(m_oWas.m_mat4ViewProj));
    bgfx::setTexture(11, m_oSLast, m_v4Mirror.x > 0.5f ? m_oLast.m_oTex : m_oBlack);
}

bool cRichPass::f_Quad(uint16_t l_u16View, const sPicture& l_oTo, bgfx::ProgramHandle l_oProgram) const {
    if (bgfx::getAvailTransientVertexBuffer(6, m_oLayout) < 6) return false;
    const bgfx::Caps* l_pCaps = bgfx::getCaps();
    const float l_fW = (float)l_oTo.m_u16W, l_fH = (float)l_oTo.m_u16H;
    bgfx::setViewFrameBuffer(l_u16View, l_oTo.m_oFb);
    bgfx::setViewRect(l_u16View, 0, 0, l_oTo.m_u16W, l_oTo.m_u16H);
    bgfx::setViewClear(l_u16View, BGFX_CLEAR_NONE);
    const glm::mat4 l_mat4Ortho = l_pCaps->homogeneousDepth ? glm::orthoRH_NO(0.0f, l_fW, l_fH, 0.0f, -1.0f, 1.0f) : glm::orthoRH_ZO(0.0f, l_fW, l_fH, 0.0f, -1.0f, 1.0f);
    bgfx::setViewTransform(l_u16View, nullptr, glm::value_ptr(l_mat4Ortho));
    struct sPoint { float m_fX, m_fY, m_fU, m_fV, m_fR, m_fG, m_fB, m_fA, m_fSolid; };
    bgfx::TransientVertexBuffer l_oTvb;
    bgfx::allocTransientVertexBuffer(&l_oTvb, 6, m_oLayout);
    sPoint* l_pV = reinterpret_cast<sPoint*>(l_oTvb.data);
    const float l_fV0 = l_pCaps->originBottomLeft ? 1.0f : 0.0f, l_fV1 = 1.0f - l_fV0;
    const sPoint l_oA{0, 0, 0, l_fV0, 1, 1, 1, 1, 0}, l_oB{l_fW, 0, 1, l_fV0, 1, 1, 1, 1, 0}, l_oC{l_fW, l_fH, 1, l_fV1, 1, 1, 1, 1, 0}, l_oD{0, l_fH, 0, l_fV1, 1, 1, 1, 1, 0};
    l_pV[0] = l_oA; l_pV[1] = l_oB; l_pV[2] = l_oC; l_pV[3] = l_oA; l_pV[4] = l_oC; l_pV[5] = l_oD;
    bgfx::setVertexBuffer(0, &l_oTvb);
    bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A);
    bgfx::submit(l_u16View, l_oProgram);
    return true;
}

bool cRichPass::f_ShaftsBegin(bgfx::TextureHandle l_oScene, uint32_t l_uW, uint32_t l_uH, const cGltfRenderer::sFrame& l_oFrame) {
    const cGltfRenderer::sAir& l_oA = l_oFrame.m_oAir;
    if ((l_oA.m_fShafts <= 0.0f && l_oA.m_fFireGlow <= 0.0f) || !bgfx::isValid(m_oShaft) || l_oFrame.m_vLights.empty() ||
        !f_Ensure(m_oShafts, std::max(l_uW / 2, 1u), std::max(l_uH / 2, 1u), false)) {
        f_Release(m_oShafts);
        return false;
    }
    const glm::mat4 l_mat4Back = glm::inverse(l_oFrame.m_mat4Proj * l_oFrame.m_mat4View);
    const glm::vec4 l_v4Eye(l_oFrame.m_v3Eye, bgfx::getCaps()->originBottomLeft ? 1.0f : 0.0f);
    const glm::vec4 l_v4Params(l_oA.m_fShafts, l_oA.m_fFireGlow, std::max(1.0f, l_oA.m_fShaftFar), l_oA.m_fShaftThin);
    bgfx::setUniform(m_oUShaftMtx, glm::value_ptr(l_mat4Back));
    bgfx::setUniform(m_oUShaftEye, &l_v4Eye);
    bgfx::setUniform(m_oUShaftParams, &l_v4Params);
    bgfx::setTexture(0, m_oSTex, l_oScene, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP | BGFX_SAMPLER_POINT);
    f_BindLeaves();
    return true;
}

bgfx::TextureHandle cRichPass::f_ShaftsDraw(uint16_t l_u16View) {
    return f_Quad(l_u16View, m_oShafts, m_oShaft) ? m_oShafts.m_oTex : bgfx::TextureHandle BGFX_INVALID_HANDLE;
}

}  // namespace toms::next
