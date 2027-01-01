// post_pass.h -- the finishing of a bright (HDR) picture (docs/gameplay/39_TOWN_3D.md §9.3): the scene is drawn into f_SceneTarget's
// picture, then f_Submit takes what is brighter than white, spreads it (the glow: smaller and smaller pictures, then back up)
// and draws the picture onto the screen with its glow, graded, tone mapped. An object of cGltfRenderer's; its views follow the
// scene's, in order. Off (never asked for), it holds nothing on the GPU but its programs.
#pragma once
#include "gltf_renderer.h"

#include <bgfx/bgfx.h>

namespace toms::next {

class cPostPass {
public:
    static constexpr int m_iMaxSteps = cGltfRenderer::m_iGlowSteps;                 // the glow's pictures
    static constexpr uint16_t m_u16Views = uint16_t(4 + 2 * m_iMaxSteps);           // the contact shading and its two blurs, down, up, the light in the air (rich_pass.h), the finish
    static_assert(m_u16Views == cGltfRenderer::m_u16FinishViews);

    void f_Init();
    void f_Shutdown();
    bool f_Supported() const { return m_bSupported; }   // an RGBA16F picture can be drawn into, blended and read here
    int f_Samples(int l_iWanted) const { return m_bSamples ? l_iWanted : 0; }   // smooth edges in such a picture

    // l_oScene: the scene's picture (w x h, packHdr's light, farIn's distances); l_mat4Proj: its camera's; the screen: l_uScreenW x l_uScreenH;
    // l_oShafts: the light in the air (half its size), or invalid. Returns the draws made.
    int f_Submit(uint16_t l_u16First, bgfx::TextureHandle l_oScene, uint32_t l_uW, uint32_t l_uH, uint32_t l_uScreenW, uint32_t l_uScreenH,
                 const cGltfRenderer::sFinish& l_oF, const glm::mat4& l_mat4Proj, bool l_bSrgbOut, bgfx::TextureHandle l_oShafts, float l_fSeconds);
    void f_ReleaseGlow();
    void f_ReleaseShade();

private:
    struct sStep { bgfx::FrameBufferHandle m_oFb = BGFX_INVALID_HANDLE; bgfx::TextureHandle m_oTex = BGFX_INVALID_HANDLE; uint16_t m_u16W = 0, m_u16H = 0; };
    bool f_EnsureGlow(uint32_t l_uW, uint32_t l_uH, bool l_bHalf);
    // the contact shading (fs_shade.sc) at half the size, smoothed across and down: the draws made, 0 when there is none
    int f_Shade(uint16_t l_u16First, bgfx::TextureHandle l_oScene, uint32_t l_uW, uint32_t l_uH, const cGltfRenderer::sFinish& l_oF, const glm::mat4& l_mat4Proj);
    // one picture drawn over all of l_oTo (invalid: the screen), its programs' settings set before
    bool f_Quad(uint16_t l_u16View, bgfx::FrameBufferHandle l_oTo, uint32_t l_uW, uint32_t l_uH, bgfx::ProgramHandle l_oProgram, uint64_t l_u64State);

    sStep m_arrSteps[m_iMaxSteps];
    int m_iSteps = 0;
    sStep m_arrShade[2];                       // the shading; and between its two blurs
    uint32_t m_uForW = 0, m_uForH = 0;
    bool m_bForHalf = false, m_bSupported = false, m_bSamples = false;
    bgfx::ProgramHandle m_oDown = BGFX_INVALID_HANDLE, m_oUp = BGFX_INVALID_HANDLE, m_oFinish = BGFX_INVALID_HANDLE;
    bgfx::ProgramHandle m_oShade = BGFX_INVALID_HANDLE, m_oShadeBlur = BGFX_INVALID_HANDLE;
    bgfx::UniformHandle m_oSShade = BGFX_INVALID_HANDLE, m_oUShadeView = BGFX_INVALID_HANDLE, m_oUShadeMore = BGFX_INVALID_HANDLE;
    bgfx::UniformHandle m_oSTex = BGFX_INVALID_HANDLE, m_oSGlow = BGFX_INVALID_HANDLE, m_oUParams = BGFX_INVALID_HANDLE, m_oUGrade = BGFX_INVALID_HANDLE,
                        m_oUTint = BGFX_INVALID_HANDLE, m_oSShafts = BGFX_INVALID_HANDLE, m_oULens = BGFX_INVALID_HANDLE, m_oUTexel = BGFX_INVALID_HANDLE;
    bgfx::TextureHandle m_oBlack = BGFX_INVALID_HANDLE;   // the glow when there is none
    bgfx::VertexLayout m_oLayout;
};

}  // namespace toms::next
