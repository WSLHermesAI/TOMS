// rich_pass.h -- what the realistic look needs beside the scene itself (docs/engine/34_REALISTIC_ART.md): the last frame's picture, for the
// wet and watery places to reflect (mirror_common.sh); the leaves over the place (leaf_common.sh); and the light in the air (fs_shafts.sc).
// An object of cGltfRenderer's, like cPostPass: asked for nothing, it holds nothing on the GPU but its programs and one small picture.
#pragma once
#include "gltf_renderer.h"

#include <bgfx/bgfx.h>

namespace toms::next {

class cRichPass {
public:
    void f_Init();
    void f_Shutdown();
    // A frame's start, before any draw of it. l_oScene: the picture it is drawn into (w x h); it is kept for the next frame's reflections
    // in l_u16View, after the scene's own views (invalid: this frame has no such picture). Returns the draws made.
    int f_Begin(const cGltfRenderer::sFrame& l_oFrame, uint16_t l_u16View, bgfx::TextureHandle l_oScene, uint32_t l_uW, uint32_t l_uH);
    // Where lava lies (lava_common.sh): cGltfRenderer::f_SetHeatMap
    void f_SetHeatMap(int l_iW, int l_iH, const std::vector<uint8_t>& l_vNear, const glm::vec2& l_v2From, float l_fTexel);
    // A draw's: the leaves and the lava's light (every shader but the light one); the reflections (fs_mesh_rich.sc)
    void f_BindLeaves() const;
    void f_BindMirror() const;

    // The light in the air into a half-size picture; what it reads of the lights and their shadow maps is bound by l_fnLights.
    // Invalid when there is none.
    template <class F> bgfx::TextureHandle f_Shafts(uint16_t l_u16View, bgfx::TextureHandle l_oScene, uint32_t l_uW, uint32_t l_uH,
                                                    const cGltfRenderer::sFrame& l_oFrame, F&& l_fnLights) {
        if (!f_ShaftsBegin(l_oScene, l_uW, l_uH, l_oFrame)) return BGFX_INVALID_HANDLE;
        l_fnLights();
        return f_ShaftsDraw(l_u16View);
    }

private:
    struct sPicture { bgfx::FrameBufferHandle m_oFb = BGFX_INVALID_HANDLE; bgfx::TextureHandle m_oTex = BGFX_INVALID_HANDLE; uint16_t m_u16W = 0, m_u16H = 0; };
    static void f_Release(sPicture& l_oP);
    static bool f_Ensure(sPicture& l_oP, uint32_t l_uW, uint32_t l_uH, bool l_bMips);
    bool f_ShaftsBegin(bgfx::TextureHandle l_oScene, uint32_t l_uW, uint32_t l_uH, const cGltfRenderer::sFrame& l_oFrame);
    bgfx::TextureHandle f_ShaftsDraw(uint16_t l_u16View);
    bool f_Quad(uint16_t l_u16View, const sPicture& l_oTo, bgfx::ProgramHandle l_oProgram) const;

    sPicture m_oLast, m_oShafts;
    struct sSeen { bool m_bThere = false; glm::mat4 m_mat4ViewProj{1.0f}; glm::vec3 m_v3Eye{0.0f}; float m_fExposure = 1.0f; };
    sSeen m_oWas, m_oWill;                 // how the kept picture was seen; and the one this frame keeps
    glm::vec4 m_v4Leaf{0.0f}, m_v4Mirror{0.0f}, m_v4Heat{0.0f}, m_v4HeatMap{0.0f};
    bgfx::ProgramHandle m_oKeep = BGFX_INVALID_HANDLE, m_oShaft = BGFX_INVALID_HANDLE;
    bgfx::UniformHandle m_oSTex = BGFX_INVALID_HANDLE, m_oSLeaf = BGFX_INVALID_HANDLE, m_oSLast = BGFX_INVALID_HANDLE, m_oULeaf = BGFX_INVALID_HANDLE,
                        m_oUMirror = BGFX_INVALID_HANDLE, m_oUMirrorEye = BGFX_INVALID_HANDLE, m_oUMirrorMtx = BGFX_INVALID_HANDLE,
                        m_oUShaftMtx = BGFX_INVALID_HANDLE, m_oUShaftEye = BGFX_INVALID_HANDLE, m_oUShaftParams = BGFX_INVALID_HANDLE;
    bgfx::UniformHandle m_oSHeat = BGFX_INVALID_HANDLE, m_oUHeat = BGFX_INVALID_HANDLE, m_oUHeatMap = BGFX_INVALID_HANDLE;
    bgfx::TextureHandle m_oHeat = BGFX_INVALID_HANDLE;
    bgfx::TextureHandle m_oLeaves = BGFX_INVALID_HANDLE, m_oBlack = BGFX_INVALID_HANDLE;
    bgfx::VertexLayout m_oLayout;
};

}  // namespace toms::next
