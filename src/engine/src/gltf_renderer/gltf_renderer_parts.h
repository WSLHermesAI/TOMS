// gltf_renderer_parts.h -- the inside of cGltfRenderer (gltf_renderer.h): its GPU resources, uniforms and frame, for the .cpp
// files in this folder only.
#pragma once
#include "gltf_renderer.h"
#include "post_pass.h"
#include "rich_pass.h"

#include "../../../core/engine/resource_log.h"

#include <bgfx/bgfx.h>

#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace toms::next {

// One vertex layout for every primitive: what a file lacks gets a neutral value (white colour, no
// skin, zero tangent -- the shader then derives a tangent frame).
struct sVertex {
    float m_arrPos[3];
    float m_arrNrm[3];
    float m_arrTan[4];
    float m_arrUv0[2];
    float m_arrUv1[2];
    float m_arrColor[4];
    float m_arrJoints[4];
    float m_arrWeights[4];
};

bgfx::VertexLayout f_MeshLayout();   // sVertex
bgfx::VertexLayout f_LineLayout();
void f_FillVertices(const gltf::sPrimitive& l_oP, const std::vector<glm::vec3>& l_vPos, const std::vector<glm::vec3>& l_vNrm,
                    const std::vector<glm::vec4>& l_vTan, std::vector<sVertex>& l_vOut);
bgfx::TextureHandle f_MakeTexture(const gltf::sImage& l_oImg, const gltf::sTexture& l_oTex);   // with its mip chain
bgfx::TextureHandle f_SolidTexture(uint32_t l_uRgba);   // 1 x 1
const gltf::sMaterial& f_DefaultMaterial();             // a primitive without one

// Every node of the model's scene that has a mesh, parents first: l_oFnNode(node index, node).
template <class F> void f_EachMeshNode(const gltf::sModel& l_oModel, size_t l_nMeshes, F&& l_oFnNode) {
    if (l_oModel.m_vScenes.empty()) return;
    const gltf::sScene& l_oScene = l_oModel.m_vScenes[(size_t)std::clamp(l_oModel.m_iScene, 0, (int)l_oModel.m_vScenes.size() - 1)];
    std::vector<int> l_vStack(l_oScene.m_vRoots.rbegin(), l_oScene.m_vRoots.rend());
    while (!l_vStack.empty()) {
        const int l_iNi = l_vStack.back();
        l_vStack.pop_back();
        const gltf::sNode& l_oNode = l_oModel.m_vNodes[(size_t)l_iNi];
        for (auto l_itIt = l_oNode.m_vChildren.rbegin(); l_itIt != l_oNode.m_vChildren.rend(); ++l_itIt) l_vStack.push_back(*l_itIt);
        if (l_oNode.m_iMesh >= 0 && l_oNode.m_iMesh < (int)l_nMeshes) l_oFnNode(l_iNi, l_oNode);
    }
}

// A picture file several models name (gltf::sImage::m_strFile): on the GPU once, gone with the last of them
struct sSharedTexture {
    bgfx::TextureHandle m_oTex = BGFX_INVALID_HANDLE;
    toms::res::cResourceMark m_oMark;
    sSharedTexture() = default;
    sSharedTexture(const sSharedTexture&) = delete;
    sSharedTexture& operator=(const sSharedTexture&) = delete;
    ~sSharedTexture() { if (bgfx::isValid(m_oTex)) bgfx::destroy(m_oTex); }
};

struct cGltfRenderer::sGpuModel {
    struct sPrim {
        bgfx::VertexBufferHandle m_oVb = BGFX_INVALID_HANDLE;
        bgfx::DynamicVertexBufferHandle m_oDvb = BGFX_INVALID_HANDLE;   // morph targets: rewritten on change
        bgfx::IndexBufferHandle m_oIb = BGFX_INVALID_HANDLE;
        uint32_t m_uIndexCount = 0;
        std::vector<uint32_t> m_vLodStart, m_vShadowLodStart;   // gltf::sPrimitive::m_vLods, m_vShadowLods: behind the full mesh's triangles in m_oIb
        std::vector<sVertex> m_vVertices;            // morphed primitives only (the rest is uploaded once)
        std::vector<float> m_vLastWeights;
        bool m_bMorph = false;
    };
    toms::res::cResourceMark m_oMark;                 // its own pictures and meshes (resource_log.h)
    const gltf::sModel* m_pModel = nullptr;
    std::vector<std::vector<sPrim>> m_vMeshes;
    std::vector<bgfx::TextureHandle> m_vTextures;
    std::vector<std::shared_ptr<sSharedTexture>> m_vShared;   // those of m_vTextures other models use too (borrowed from here)
    std::vector<bool> m_vBorrowed;                    // a texture it does not own (f_DrawSprites'): not destroyed here

    ~sGpuModel() {
        for (auto& l_vM : m_vMeshes)
            for (sPrim& l_oP : l_vM) {
                if (bgfx::isValid(l_oP.m_oVb)) bgfx::destroy(l_oP.m_oVb);
                if (bgfx::isValid(l_oP.m_oDvb)) bgfx::destroy(l_oP.m_oDvb);
                if (bgfx::isValid(l_oP.m_oIb)) bgfx::destroy(l_oP.m_oIb);
            }
        for (size_t l_nI = 0; l_nI < m_vTextures.size(); l_nI++)
            if (bgfx::isValid(m_vTextures[l_nI]) && !(l_nI < m_vBorrowed.size() && m_vBorrowed[l_nI])) bgfx::destroy(m_vTextures[l_nI]);
    }
};

struct cGltfRenderer::sAnimTextureGpu {
    std::shared_ptr<const gltf::sAnimTexture> m_spData;
    bgfx::TextureHandle m_oTex = BGFX_INVALID_HANDLE;
    toms::res::cResourceMark m_oMark;
    ~sAnimTextureGpu() {
        if (bgfx::isValid(m_oTex)) bgfx::destroy(m_oTex);
    }
};

struct cGltfRenderer::sImpl {
    std::map<std::string, std::weak_ptr<sSharedTexture>> m_mapShared;   // by file and how it is read
    bgfx::ProgramHandle m_oMesh = BGFX_INVALID_HANDLE, m_oMeshInst = BGFX_INVALID_HANDLE, m_oLine = BGFX_INVALID_HANDLE;
    bgfx::ProgramHandle m_oMeshLite = BGFX_INVALID_HANDLE, m_oMeshLiteInst = BGFX_INVALID_HANDLE;       // sFrame::m_bLiteShader
    bgfx::ProgramHandle m_oMeshRich = BGFX_INVALID_HANDLE, m_oMeshRichInst = BGFX_INVALID_HANDLE;       // wet ground, water, skin (fs_mesh_rich.sc)
    bgfx::UniformHandle m_oUSurface = BGFX_INVALID_HANDLE, m_oUSurfaceColor = BGFX_INVALID_HANDLE;
    bgfx::ProgramHandle m_oMeshAnimTex = BGFX_INVALID_HANDLE, m_oShadowAnimTex = BGFX_INVALID_HANDLE;   // crowds
    // Image-based lighting: the prefiltered cubemap (or a black 1 x 1 one, so the sampler is always bound), its
    // diffuse terms, and the background (one screen triangle).
    bgfx::ProgramHandle m_oSky = BGFX_INVALID_HANDLE;
    bgfx::VertexBufferHandle m_oSkyVb = BGFX_INVALID_HANDLE;
    bgfx::TextureHandle m_oEnvTex = BGFX_INVALID_HANDLE, m_oEnvDummy = BGFX_INVALID_HANDLE;
    bgfx::UniformHandle m_oSEnv = BGFX_INVALID_HANDLE, m_oUEnvParams = BGFX_INVALID_HANDLE, m_oUEnvSH = BGFX_INVALID_HANDLE,
                        m_oUEnvSky = BGFX_INVALID_HANDLE, m_oUSkyMtx = BGFX_INVALID_HANDLE;
    glm::vec4 m_arrEnvSH[9];
    glm::vec4 m_v4EnvParams{0.0f};               // this frame: on, roughest mip, yaw, intensity
    bgfx::UniformHandle m_oSAnimTex = BGFX_INVALID_HANDLE;
    bool m_bCrowdCaps = false;
    std::vector<gltf::sCrowdGpuInstance> m_vCrowdScratch;
    bgfx::ProgramHandle m_oShadow = BGFX_INVALID_HANDLE, m_oShadowInst = BGFX_INVALID_HANDLE;
    bgfx::VertexLayout m_oLayout, m_oLineLay;
    bgfx::UniformHandle m_oSBase, m_oSMR, m_oSNormal, m_oSOcc, m_oSEmissive, m_oSShadow, m_oSSpecular, m_oSSpecularColor;
    bgfx::UniformHandle m_oUBaseColor, m_oUPbr, m_oUEmissiveCutoff, m_oUTexSet, m_oUTexSet2, m_oUUvTransform, m_oUUvRotation, m_oURim;
    bgfx::UniformHandle m_oUCamPos, m_oUSky, m_oUGround, m_oUJoints, m_oUMeshFlags, m_oUWind, m_oUPush, m_oUMatParams, m_oUSpecular;
    bgfx::UniformHandle m_oULightPos, m_oULightDirs, m_oULightColors, m_oULightSpot, m_oULightCount, m_oUShadowMtx, m_oUShadowRect;
    // The fog (Frame's fog, fs_mesh.sc): its uniforms, the seen map (R8, a tile a texel, a border of never-seen
    // tiles around it) and the kind of what is drawn now (f_DrawSprites' m_iFogKind; 0 for the models).
    bgfx::UniformHandle m_oSFogSeen = BGFX_INVALID_HANDLE, m_oUFog = BGFX_INVALID_HANDLE, m_oUFogColor = BGFX_INVALID_HANDLE,
                        m_oUFogMap = BGFX_INVALID_HANDLE, m_oUFogKind = BGFX_INVALID_HANDLE, m_oUSeeThrough = BGFX_INVALID_HANDLE;
    bgfx::TextureHandle m_oFogSeen = BGFX_INVALID_HANDLE, m_oFogNone = BGFX_INVALID_HANDLE;
    int m_iFogW = 0, m_iFogH = 0, m_iFogVersion = -1;
    float m_fFogKind = 0.0f;
    bool m_bShadowOnly = false;                       // f_DrawShadow is at work
    const sFigureLook* m_pLook = nullptr;      // f_DrawFigure: how this model's materials are changed
    bool m_bNoFog = false;                     // f_SetNoFog
    bool m_bSeeThroughPass = false;            // f_DrawSeeThrough: only the cone's pixels, blended, drawn last
    bgfx::TextureHandle m_oWhite = BGFX_INVALID_HANDLE, m_oFlatNormal = BGFX_INVALID_HANDLE;
    bool m_bReady = false;
    uint16_t m_u16Base = 0, m_u16View = 0;             // first view id; the opaque view (base + kMaxShadowTiles)
    sFrame m_oFrame;
    std::vector<glm::mat4> m_vJoints;
    // f_DrawSprites: its texture (borrowed: a 2D atlas), and the sampling of the base colour / emissive stages meanwhile
    sGpuModel m_oSpriteGpu;
    uint32_t m_uSpriteSampler = UINT32_MAX;   // UINT32_MAX: the texture's own

    // Shadows.
    bool m_bShadowCaps = false;
    bgfx::TextureHandle m_oAtlas = BGFX_INVALID_HANDLE;
    bgfx::FrameBufferHandle m_oAtlasFb = BGFX_INVALID_HANDLE;
    int m_iAtlasSize = 0;
    toms::res::cResourceMark m_oTargetMark, m_oAtlasMark, m_oEnvMark;   // what it makes itself: a performance recording lists it too
    bgfx::TextureHandle m_oDummyShadow = BGFX_INVALID_HANDLE;   // bound when shadows are off
    // Frame m_uTargetW: the smaller picture the colour views draw into (colour + depth), and the stretch onto the screen
    // (BgfxRenderer's layer program: vs_sprite + fs_layer, mode 0 = a plain copy).
    bgfx::FrameBufferHandle m_oTargetFb = BGFX_INVALID_HANDLE;
    bgfx::TextureHandle m_oTargetColor = BGFX_INVALID_HANDLE;
    uint32_t m_uTargetW = 0, m_uTargetH = 0;
    bool m_bTargetSrgb = false, m_bTargetHdr = false;
    int m_iTargetSamples = 0;
    uint32_t m_uDrawW = 0, m_uDrawH = 0;
    bgfx::ProgramHandle m_oCopy = BGFX_INVALID_HANDLE;
    bgfx::UniformHandle m_oSCopy = BGFX_INVALID_HANDLE, m_oUCopyMode = BGFX_INVALID_HANDLE;
    bgfx::VertexLayout m_oCopyLay;

    void f_ReleaseTarget();
    bool f_EnsureTarget(uint32_t l_uW, uint32_t l_uH, bool l_bSrgb, int l_iSamples, bool l_bHdr);
    cPostPass m_oPost;                          // the finishing pass
    cRichPass m_oRich;                          // reflections, leaves, the light in the air
    bool f_BindSurface(const gltf::sMaterial& l_oMat);   // one drawn by fs_mesh_rich.sc: its settings; false: it is not
    void f_BindLights();                        // the lights and their shadow maps
    bool m_bHdr = false;                        // this frame goes through it: the shaders write bright light (packHdr)
    float f_ToneMode() const { return m_bHdr ? -1.0f : m_oFrame.m_bTonemap ? 1.0f : 0.0f; }   // u_groundColor.w
    float f_ToneMode(bool l_bBlend) const { return m_bHdr && !l_bBlend ? -2.0f : f_ToneMode(); }   // (the opaque: their distance too)
    bgfx::UniformHandle m_oUSunAreas = BGFX_INVALID_HANDLE;
    glm::vec4 m_v4SunAreas{1.0f};               // the sun's shadow maps this frame, their texels against the first one's
    bool f_SrgbInShader() const { return m_oFrame.m_bSrgbOut && !m_bHdr; }                     // u_skyColor.w
    bgfx::UniformHandle m_oUHaze = BGFX_INVALID_HANDLE, m_oUHazeColor = BGFX_INVALID_HANDLE, m_oUHazeSun = BGFX_INVALID_HANDLE,
                        m_oUHazeSunColor = BGFX_INVALID_HANDLE;
    void f_SetHaze(bool l_bNone);               // its uniforms for the next draw
    int m_iTiles = 0;                           // shadow tiles this frame (views base .. base + tiles - 1)
    glm::mat4 m_arrShadowMtx[m_iMaxShadowTiles];
    glm::mat4 m_arrTileViewProj[m_iMaxShadowTiles];   // what each shadow picture sees (f_InPass)
    float m_fTilePixels = 0.0f, m_fViewPixels = 0.0f; // a shadow picture's height, the camera's
    glm::mat4 m_mat4ViewProj{1.0f};                   // what the camera sees
    static constexpr int m_iColourPass = -1;          // a pass: the camera's picture, or a shadow tile (0 ..)
    bool f_InPass(int l_iPass, const glm::vec3& l_v3Min, const glm::vec3& l_v3Max) const;   // a world box: is any of it seen there?
    // The solid draws go near to far (f_SolidOrder): what a near one hides is then not lit for nothing. This is the
    // place in that order of what is drawn now; the sky is after everything.
    uint32_t m_uSolidOrder = 0;
    float m_fTop = 1e9f;                              // ... and how high it reaches (metres)
    bool f_Lite(const gltf::sMaterial& l_oMat) const;   // may the light shader draw it? (solid scenery that needs none of what it leaves out)
    static constexpr uint32_t m_uSkyOrder = UINT32_MAX;
    float f_SolidOrder(const glm::vec3& l_v3Min, const glm::vec3& l_v3Max) const;   // a world box's place, in metres
    std::vector<std::pair<float, glm::mat4>> m_vPassInstances;   // f_Draw's scratch: the instances a pass sees, and their order
    glm::vec4 m_arrShadowRect[m_iMaxShadowTiles];
    glm::vec4 m_arrLightPos[m_iMaxLights], m_arrLightDirs[m_iMaxLights], m_arrLightColors[m_iMaxLights], m_arrLightSpot[m_iMaxLights], m_v4LightCount;

    void f_ReleaseAtlas();
    bool f_EnsureAtlas(int l_iSize);

    // ---- a frame's start, in this order (gltf_frame.cpp) ----
    struct sTileJob {
        glm::mat4 m_mat4View, m_mat4Proj;
    };
    struct sShadowPlan {
        std::vector<sTileJob> m_vJobs;      // a tile of the atlas each
        int m_iGrid = 1, m_iSize = 0, m_iTilePx = 0;
    };
    // The sun's three areas, near to far: added to l_vJobs. Returns the first one's radius (metres).
    float f_SunAreas(const glm::vec3& l_v3Dir, const glm::vec3& l_v3Centre, float l_fRadius, int l_iTilePx, std::vector<sTileJob>& l_vJobs);
    sShadowPlan f_SetLights();              // the lights' uniforms, and the shadow tiles they need
    void f_SetShadowViews(const sShadowPlan& l_oPlan);
    int f_SetColourViews(uint32_t l_uWidth, uint32_t l_uHeight, uint32_t l_uClearRgba);   // the draws it made
    int f_DrawSky();                        // the environment's settings and the picture behind everything: its draws
};

}  // namespace toms::next
