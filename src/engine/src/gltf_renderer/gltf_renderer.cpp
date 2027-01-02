// gltf_renderer.cpp -- cGltfRenderer's start and end: its programs, uniforms, pictures. Its parts beside this file: gltf_gpu
// (uploads), gltf_frame (lights, shadows, views), gltf_draw. See gltf_renderer.h.
#include "embedded_shaders.h"
#include "gltf_renderer_parts.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cstdio>

namespace toms::next {

bool cGltfRenderer::f_OriginBottomLeft() { return bgfx::getCaps()->originBottomLeft; }

namespace {

// The depth of a picture drawn into: the first of these the GPU has. Not every GPU has D24S8 (AMD's, with Vulkan); without a
// depth format there was no picture, and 3D resolution, smooth edges and film light were left out unseen (2026-12-30).
bgfx::TextureFormat::Enum f_DepthFormat(uint64_t l_u64Flags) {
    for (const bgfx::TextureFormat::Enum l_eF : {bgfx::TextureFormat::D24S8, bgfx::TextureFormat::D32F, bgfx::TextureFormat::D16})
        if (bgfx::isTextureValid(0, false, 1, l_eF, l_u64Flags)) return l_eF;
    static bool g_bSaid = false;
    if (!g_bSaid) std::fprintf(stderr, "[gltf] no depth format for a picture: the 3D resolution and smooth edges cannot be used\n");
    g_bSaid = true;
    return bgfx::TextureFormat::Unknown;
}

}  // namespace

void cGltfRenderer::sImpl::f_ReleaseTarget() {
    if (bgfx::isValid(m_oTargetFb)) bgfx::destroy(m_oTargetFb);   // destroys its textures too (it owns them)
    m_oTargetMark.f_Clear();
    m_oTargetFb = BGFX_INVALID_HANDLE;
    m_oTargetColor = BGFX_INVALID_HANDLE;
    m_uTargetW = m_uTargetH = 0;
}

bool cGltfRenderer::sImpl::f_EnsureTarget(uint32_t l_uW, uint32_t l_uH, bool l_bSrgb, int l_iSamples, bool l_bHdr) {
    if (bgfx::isValid(m_oTargetFb) && m_uTargetW == l_uW && m_uTargetH == l_uH && m_bTargetSrgb == l_bSrgb && m_iTargetSamples == l_iSamples &&
        m_bTargetHdr == l_bHdr) return true;
    f_ReleaseTarget();
    // sRGB when the shader writes linear (the desktop: its backbuffer is sRGB): stored encoded, read back linear.
    // More samples a pixel (smooth edges): bgfx puts them together when the picture is read.
    const uint64_t l_u64Rt = l_iSamples >= 4 ? BGFX_TEXTURE_RT_MSAA_X4 : l_iSamples >= 2 ? BGFX_TEXTURE_RT_MSAA_X2 : BGFX_TEXTURE_RT;
    const uint64_t l_u64Flags = l_u64Rt | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP | (l_bSrgb && !l_bHdr ? BGFX_TEXTURE_SRGB : 0);
    const uint64_t l_u64DepthFlags = BGFX_TEXTURE_RT_WRITE_ONLY | (l_iSamples >= 2 ? l_u64Rt : 0);
    const bgfx::TextureFormat::Enum l_eDepth = f_DepthFormat(l_u64DepthFlags);
    if (l_eDepth == bgfx::TextureFormat::Unknown) return false;
    bgfx::TextureHandle l_arrT[2] = {
        bgfx::createTexture2D((uint16_t)l_uW, (uint16_t)l_uH, false, 1, l_bHdr ? bgfx::TextureFormat::RGBA16F : bgfx::TextureFormat::RGBA8, l_u64Flags),
        bgfx::createTexture2D((uint16_t)l_uW, (uint16_t)l_uH, false, 1, l_eDepth, l_u64DepthFlags)};
    if (!bgfx::isValid(l_arrT[0]) || !bgfx::isValid(l_arrT[1])) {
        for (bgfx::TextureHandle l_oT : l_arrT) if (bgfx::isValid(l_oT)) bgfx::destroy(l_oT);
        return false;
    }
    m_oTargetFb = bgfx::createFrameBuffer(2, l_arrT, true);
    if (!bgfx::isValid(m_oTargetFb)) return false;
    m_oTargetColor = l_arrT[0];
    m_uTargetW = l_uW;
    m_uTargetH = l_uH;
    m_bTargetSrgb = l_bSrgb;
    m_iTargetSamples = l_iSamples;
    m_bTargetHdr = l_bHdr;
    m_oTargetMark.f_Set("(3D picture " + std::to_string(l_uW) + " x " + std::to_string(l_uH) + ")", toms::res::eMemoryPlace::Video,
                        (size_t)l_uW * l_uH * (size_t)std::max(1, l_iSamples) * (l_bHdr ? 12u : 8u));
    return true;
}

void cGltfRenderer::sImpl::f_ReleaseAtlas() {
    if (bgfx::isValid(m_oAtlasFb)) bgfx::destroy(m_oAtlasFb);   // destroys the texture too (it owns it)
    m_oAtlasMark.f_Clear();
    m_oAtlasFb = BGFX_INVALID_HANDLE;
    m_oAtlas = BGFX_INVALID_HANDLE;
    m_iAtlasSize = 0;
}

bool cGltfRenderer::sImpl::f_EnsureAtlas(int l_iSize) {
    if (m_iAtlasSize == l_iSize && bgfx::isValid(m_oAtlasFb)) return true;
    f_ReleaseAtlas();
    const bgfx::Caps* l_pCaps = bgfx::getCaps();
    const bool l_bD32 = (l_pCaps->formats[bgfx::TextureFormat::D32F] & BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER) != 0;
    m_oAtlas = bgfx::createTexture2D((uint16_t)l_iSize, (uint16_t)l_iSize, false, 1, l_bD32 ? bgfx::TextureFormat::D32F : bgfx::TextureFormat::D16,
                                  BGFX_TEXTURE_RT | BGFX_SAMPLER_COMPARE_LEQUAL | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
    if (!bgfx::isValid(m_oAtlas)) return false;
    m_oAtlasFb = bgfx::createFrameBuffer(1, &m_oAtlas, true);
    m_iAtlasSize = l_iSize;
    m_oAtlasMark.f_Set("(shadow map " + std::to_string(l_iSize) + ")", toms::res::eMemoryPlace::Video, (size_t)l_iSize * (size_t)l_iSize * (l_bD32 ? 4u : 2u));
    return bgfx::isValid(m_oAtlasFb);
}

std::vector<cGltfRenderer::sLight> cGltfRenderer::f_DefaultLights() {
    sLight l_oKey;   // upper left-front, with shadows
    l_oKey.m_v3Direction = glm::normalize(glm::vec3(0.45f, -0.75f, -0.5f));
    l_oKey.m_v3Color = glm::vec3(1.0f, 0.97f, 0.92f);
    l_oKey.m_fIntensity = 3.0f;
    sLight l_oFill = l_oKey;   // the other side, softer, no shadows
    l_oFill.m_v3Direction = glm::normalize(glm::vec3(-0.45f, -0.35f, 0.5f));
    l_oFill.m_fIntensity = 0.75f;
    l_oFill.m_bCastShadows = false;
    return {l_oKey, l_oFill};
}

cGltfRenderer::cGltfRenderer() : m_upImpl(new sImpl) {}
cGltfRenderer::~cGltfRenderer() { f_Shutdown(); }
bool cGltfRenderer::f_Ready() const { return m_upImpl->m_bReady; }
bool cGltfRenderer::f_ShadowsSupported() const { return m_upImpl->m_bShadowCaps; }

bool cGltfRenderer::f_Init() {
    sImpl& l_oR = *m_upImpl;
    if (l_oR.m_bReady) return true;
    l_oR.m_oMesh = f_CreateEmbeddedProgram(eShaderProgram::Mesh);
    l_oR.m_oMeshInst = f_CreateEmbeddedProgram(eShaderProgram::MeshInstanced);
    l_oR.m_oMeshLite = f_CreateEmbeddedProgram(eShaderProgram::MeshLite);
    l_oR.m_oMeshLiteInst = f_CreateEmbeddedProgram(eShaderProgram::MeshLiteInstanced);
    l_oR.m_oMeshRich = f_CreateEmbeddedProgram(eShaderProgram::MeshRich);
    l_oR.m_oMeshRichInst = f_CreateEmbeddedProgram(eShaderProgram::MeshRichInstanced);
    l_oR.m_oLine = f_CreateEmbeddedProgram(eShaderProgram::Line);
    l_oR.m_oShadow = f_CreateEmbeddedProgram(eShaderProgram::MeshShadow);
    l_oR.m_oShadowInst = f_CreateEmbeddedProgram(eShaderProgram::MeshShadowInstanced);
    l_oR.m_oMeshAnimTex = f_CreateEmbeddedProgram(eShaderProgram::MeshAnimTex);
    l_oR.m_oShadowAnimTex = f_CreateEmbeddedProgram(eShaderProgram::MeshShadowAnimTex);
    l_oR.m_oSky = f_CreateEmbeddedProgram(eShaderProgram::Sky);
    l_oR.m_oCopy = f_CreateEmbeddedProgram(eShaderProgram::Layer);   // the smaller picture stretched onto the screen
    l_oR.m_oPost.f_Init();
    l_oR.m_oRich.f_Init();
    l_oR.m_oUSurface = bgfx::createUniform("u_surface", bgfx::UniformType::Vec4);
    l_oR.m_oUSurfaceColor = bgfx::createUniform("u_surfaceColor", bgfx::UniformType::Vec4);
    l_oR.m_oSCopy = bgfx::createUniform("s_tex", bgfx::UniformType::Sampler);
    l_oR.m_oUCopyMode = bgfx::createUniform("u_layerMode", bgfx::UniformType::Vec4);
    l_oR.m_oCopyLay.begin()   // (BgfxRenderer's sprite layout: what vs_sprite reads)
        .add(bgfx::Attrib::Position, 2, bgfx::AttribType::Float)
        .add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
        .add(bgfx::Attrib::Color0, 4, bgfx::AttribType::Float)
        .add(bgfx::Attrib::TexCoord1, 1, bgfx::AttribType::Float)
        .end();
    if (!bgfx::isValid(l_oR.m_oMesh) || !bgfx::isValid(l_oR.m_oLine)) {
        std::fprintf(stderr, "[gltf] no mesh shaders for this backend\n");
        return false;
    }
    l_oR.m_oLayout = f_MeshLayout();
    l_oR.m_oLineLay = f_LineLayout();
    l_oR.m_oSBase = bgfx::createUniform("s_baseColor", bgfx::UniformType::Sampler);
    l_oR.m_oSMR = bgfx::createUniform("s_metalRough", bgfx::UniformType::Sampler);
    l_oR.m_oSNormal = bgfx::createUniform("s_normalMap", bgfx::UniformType::Sampler);
    l_oR.m_oSOcc = bgfx::createUniform("s_occlusion", bgfx::UniformType::Sampler);
    l_oR.m_oSEmissive = bgfx::createUniform("s_emissive", bgfx::UniformType::Sampler);
    l_oR.m_oSSpecular = bgfx::createUniform("s_specular", bgfx::UniformType::Sampler);
    l_oR.m_oSSpecularColor = bgfx::createUniform("s_specularColor", bgfx::UniformType::Sampler);
    l_oR.m_oSShadow = bgfx::createUniform("s_shadowMap", bgfx::UniformType::Sampler);
    l_oR.m_oSAnimTex = bgfx::createUniform("s_animTex", bgfx::UniformType::Sampler);
    l_oR.m_oUBaseColor = bgfx::createUniform("u_baseColor", bgfx::UniformType::Vec4);
    l_oR.m_oUPbr = bgfx::createUniform("u_pbr", bgfx::UniformType::Vec4);
    l_oR.m_oUEmissiveCutoff = bgfx::createUniform("u_emissiveCutoff", bgfx::UniformType::Vec4);
    l_oR.m_oUTexSet = bgfx::createUniform("u_texSet", bgfx::UniformType::Vec4);
    l_oR.m_oUTexSet2 = bgfx::createUniform("u_texSet2", bgfx::UniformType::Vec4);
    l_oR.m_oUUvTransform = bgfx::createUniform("u_uvTransform", bgfx::UniformType::Vec4);
    l_oR.m_oUUvRotation = bgfx::createUniform("u_uvRotation", bgfx::UniformType::Vec4);
    l_oR.m_oURim = bgfx::createUniform("u_rim", bgfx::UniformType::Vec4);
    l_oR.m_oUCamPos = bgfx::createUniform("u_camPos", bgfx::UniformType::Vec4);
    l_oR.m_oUSky = bgfx::createUniform("u_skyColor", bgfx::UniformType::Vec4);
    l_oR.m_oUGround = bgfx::createUniform("u_groundColor", bgfx::UniformType::Vec4);
    l_oR.m_oUJoints = bgfx::createUniform("u_joints", bgfx::UniformType::Mat4, gltf::g_iMaxJoints);
    l_oR.m_oUMeshFlags = bgfx::createUniform("u_meshFlags", bgfx::UniformType::Vec4);
    l_oR.m_oUWind = bgfx::createUniform("u_wind", bgfx::UniformType::Vec4);
    l_oR.m_oUPush = bgfx::createUniform("u_push", bgfx::UniformType::Vec4);
    l_oR.m_oUMatParams = bgfx::createUniform("u_matParams", bgfx::UniformType::Vec4);
    l_oR.m_oUSpecular = bgfx::createUniform("u_specular", bgfx::UniformType::Vec4);
    l_oR.m_oSEnv = bgfx::createUniform("s_envMap", bgfx::UniformType::Sampler);
    l_oR.m_oUEnvParams = bgfx::createUniform("u_envParams", bgfx::UniformType::Vec4);
    l_oR.m_oUEnvSH = bgfx::createUniform("u_envSH", bgfx::UniformType::Vec4, 9);
    l_oR.m_oUEnvSky = bgfx::createUniform("u_envSky", bgfx::UniformType::Vec4);
    l_oR.m_oUSkyMtx = bgfx::createUniform("u_skyMtx", bgfx::UniformType::Mat4);
    {
        static const uint32_t l_arrBlack[6] = {0xff000000u, 0xff000000u, 0xff000000u, 0xff000000u, 0xff000000u, 0xff000000u};
        l_oR.m_oEnvDummy = bgfx::createTextureCube(1, false, 1, bgfx::TextureFormat::RGBA8, BGFX_SAMPLER_UVW_CLAMP,
                                             bgfx::copy(l_arrBlack, sizeof(l_arrBlack)));
        bgfx::VertexLayout l_oSkyLay;
        l_oSkyLay.begin().add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float).end();
        static const float l_arrTri[9] = {-1.0f, -1.0f, 0.0f, 3.0f, -1.0f, 0.0f, -1.0f, 3.0f, 0.0f};   // covers the screen
        l_oR.m_oSkyVb = bgfx::createVertexBuffer(bgfx::copy(l_arrTri, sizeof(l_arrTri)), l_oSkyLay);
    }
    l_oR.m_oULightPos = bgfx::createUniform("u_lightPos", bgfx::UniformType::Vec4, m_iMaxLights);
    l_oR.m_oULightDirs = bgfx::createUniform("u_lightDirs", bgfx::UniformType::Vec4, m_iMaxLights);
    l_oR.m_oULightColors = bgfx::createUniform("u_lightColors", bgfx::UniformType::Vec4, m_iMaxLights);
    l_oR.m_oULightSpot = bgfx::createUniform("u_lightSpot", bgfx::UniformType::Vec4, m_iMaxLights);
    l_oR.m_oULightCount = bgfx::createUniform("u_lightCount", bgfx::UniformType::Vec4);
    l_oR.m_oUShadowMtx = bgfx::createUniform("u_shadowMtx", bgfx::UniformType::Mat4, m_iMaxShadowTiles);
    l_oR.m_oUShadowRect = bgfx::createUniform("u_shadowRect", bgfx::UniformType::Vec4, m_iMaxShadowTiles);
    l_oR.m_oSFogSeen = bgfx::createUniform("s_fogSeen", bgfx::UniformType::Sampler);
    l_oR.m_oUFog = bgfx::createUniform("u_fog", bgfx::UniformType::Vec4);
    l_oR.m_oUFogColor = bgfx::createUniform("u_fogColor", bgfx::UniformType::Vec4);
    l_oR.m_oUFogMap = bgfx::createUniform("u_fogMap", bgfx::UniformType::Vec4);
    l_oR.m_oUFogKind = bgfx::createUniform("u_fogKind", bgfx::UniformType::Vec4);
    l_oR.m_oUSeeThrough = bgfx::createUniform("u_seeThrough", bgfx::UniformType::Vec4);
    l_oR.m_oUHaze = bgfx::createUniform("u_haze", bgfx::UniformType::Vec4);
    l_oR.m_oUHazeColor = bgfx::createUniform("u_hazeColor", bgfx::UniformType::Vec4);
    l_oR.m_oUHazeSun = bgfx::createUniform("u_hazeSun", bgfx::UniformType::Vec4);
    l_oR.m_oUHazeSunColor = bgfx::createUniform("u_hazeSunColor", bgfx::UniformType::Vec4);
    l_oR.m_oUSunAreas = bgfx::createUniform("u_sunAreas", bgfx::UniformType::Vec4);
    {
        static const uint8_t l_u8None = 0;   // (bound while there is no seen map: every tile never seen)
        l_oR.m_oFogNone = bgfx::createTexture2D(1, 1, false, 1, bgfx::TextureFormat::R8, BGFX_SAMPLER_UVW_CLAMP, bgfx::copy(&l_u8None, 1));
    }
    l_oR.m_oWhite = f_SolidTexture(0xffffffff);
    l_oR.m_oFlatNormal = f_SolidTexture(0x8080ffff);
    l_oR.m_vJoints.assign(gltf::g_iMaxJoints, glm::mat4(1.0f));
    const bgfx::Caps* l_pCaps = bgfx::getCaps();
    // Depth compare sampling is in every bgfx backend; what can differ is a depth format that can be
    // both rendered to and sampled.
    // OpenGL ES / WebGL: fs_mesh.sc is built without shadow lookups there (WebGL on Windows cannot link it
    // with them -- see the shader), so no shadows on that backend.
    l_oR.m_bShadowCaps = bgfx::isValid(l_oR.m_oShadow) && bgfx::getRendererType() != bgfx::RendererType::OpenGLES &&
                   (l_pCaps->formats[bgfx::TextureFormat::D16] & BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER) != 0 &&
                   (l_pCaps->formats[bgfx::TextureFormat::D16] & BGFX_CAPS_FORMAT_TEXTURE_2D) != 0;
    if (!l_oR.m_bShadowCaps) std::fprintf(stderr, "[gltf] no shadow maps on this backend\n");
    // Crowds read their joints from an RGBA32F texture in the vertex shader (texelFetch: no filtering needed).
    l_oR.m_bCrowdCaps = bgfx::isValid(l_oR.m_oMeshAnimTex) && (l_pCaps->formats[bgfx::TextureFormat::RGBA32F] & BGFX_CAPS_FORMAT_TEXTURE_2D) != 0;
    if (!l_oR.m_bCrowdCaps) std::fprintf(stderr, "[gltf] no crowd (animation texture) support on this backend\n");
    // A 1x1 depth texture so the sampler always has something of the right kind bound.
    l_oR.m_oDummyShadow = bgfx::createTexture2D(1, 1, false, 1, bgfx::TextureFormat::D16, BGFX_TEXTURE_RT | BGFX_SAMPLER_COMPARE_LEQUAL);
    for (int l_iI = 0; l_iI < m_iMaxShadowTiles; l_iI++) {
        l_oR.m_arrShadowMtx[l_iI] = glm::mat4(1.0f);
        l_oR.m_arrShadowRect[l_iI] = glm::vec4(0.0f);
    }
    l_oR.m_bReady = true;
    return true;
}

void cGltfRenderer::f_Shutdown() {
    sImpl& l_oR = *m_upImpl;
    if (!l_oR.m_bReady) return;
    l_oR.f_ReleaseAtlas();
    l_oR.f_ReleaseTarget();
    l_oR.m_oPost.f_Shutdown();
    l_oR.m_oRich.f_Shutdown();
    f_ClearEnvironment();
    for (bgfx::ProgramHandle l_oP : {l_oR.m_oMesh, l_oR.m_oMeshInst, l_oR.m_oMeshLite, l_oR.m_oMeshLiteInst, l_oR.m_oMeshRich, l_oR.m_oMeshRichInst, l_oR.m_oLine, l_oR.m_oShadow, l_oR.m_oShadowInst, l_oR.m_oMeshAnimTex, l_oR.m_oShadowAnimTex, l_oR.m_oSky,
                                     l_oR.m_oCopy})
        if (bgfx::isValid(l_oP)) bgfx::destroy(l_oP);
    l_oR.m_oCopy = BGFX_INVALID_HANDLE;
    for (bgfx::UniformHandle* l_pU : {&l_oR.m_oSCopy, &l_oR.m_oUCopyMode}) {
        if (bgfx::isValid(*l_pU)) bgfx::destroy(*l_pU);
        *l_pU = BGFX_INVALID_HANDLE;
    }
    for (bgfx::UniformHandle l_oU : {l_oR.m_oSBase, l_oR.m_oSMR, l_oR.m_oSNormal, l_oR.m_oSOcc, l_oR.m_oSEmissive, l_oR.m_oSShadow, l_oR.m_oUBaseColor, l_oR.m_oUPbr, l_oR.m_oUEmissiveCutoff,
                                  l_oR.m_oUTexSet, l_oR.m_oUTexSet2, l_oR.m_oUUvTransform, l_oR.m_oUUvRotation, l_oR.m_oURim, l_oR.m_oUCamPos, l_oR.m_oUSky, l_oR.m_oUGround, l_oR.m_oUJoints,
                                  l_oR.m_oUMeshFlags, l_oR.m_oUWind, l_oR.m_oUPush, l_oR.m_oUMatParams, l_oR.m_oULightPos, l_oR.m_oULightDirs, l_oR.m_oULightColors, l_oR.m_oULightSpot, l_oR.m_oULightCount,
                                  l_oR.m_oUShadowMtx, l_oR.m_oUShadowRect, l_oR.m_oSAnimTex, l_oR.m_oSSpecular, l_oR.m_oSSpecularColor, l_oR.m_oUSpecular, l_oR.m_oSEnv,
                                  l_oR.m_oUEnvParams, l_oR.m_oUEnvSH, l_oR.m_oUEnvSky, l_oR.m_oUSkyMtx, l_oR.m_oSFogSeen, l_oR.m_oUFog, l_oR.m_oUFogColor,
                                  l_oR.m_oUFogMap, l_oR.m_oUFogKind, l_oR.m_oUSeeThrough, l_oR.m_oUHaze, l_oR.m_oUHazeColor, l_oR.m_oUHazeSun,
                                  l_oR.m_oUHazeSunColor, l_oR.m_oUSunAreas, l_oR.m_oUSurface, l_oR.m_oUSurfaceColor})
        bgfx::destroy(l_oU);
    for (bgfx::TextureHandle* l_pT : {&l_oR.m_oFogSeen, &l_oR.m_oFogNone}) {
        if (bgfx::isValid(*l_pT)) bgfx::destroy(*l_pT);
        *l_pT = BGFX_INVALID_HANDLE;
    }
    l_oR.m_iFogW = l_oR.m_iFogH = 0;
    l_oR.m_iFogVersion = -1;
    bgfx::destroy(l_oR.m_oWhite);
    bgfx::destroy(l_oR.m_oFlatNormal);
    if (bgfx::isValid(l_oR.m_oDummyShadow)) bgfx::destroy(l_oR.m_oDummyShadow);
    if (bgfx::isValid(l_oR.m_oEnvDummy)) bgfx::destroy(l_oR.m_oEnvDummy);
    if (bgfx::isValid(l_oR.m_oSkyVb)) bgfx::destroy(l_oR.m_oSkyVb);
    l_oR.m_oEnvDummy = BGFX_INVALID_HANDLE;
    l_oR.m_oSkyVb = BGFX_INVALID_HANDLE;
    l_oR.m_bReady = false;
}

bool cGltfRenderer::f_CrowdsSupported() const { return m_upImpl->m_bReady && m_upImpl->m_bCrowdCaps; }

glm::mat4 cGltfRenderer::f_Projection(float l_fFovYDegrees, float l_fAspect, float l_fZNear, float l_fZFar) {
    const bool l_bGl = bgfx::getCaps() && bgfx::getCaps()->homogeneousDepth;
    return l_bGl ? glm::perspectiveRH_NO(glm::radians(l_fFovYDegrees), l_fAspect, l_fZNear, l_fZFar)
              : glm::perspectiveRH_ZO(glm::radians(l_fFovYDegrees), l_fAspect, l_fZNear, l_fZFar);
}

bool cGltfRenderer::f_HasEnvironment() const { return bgfx::isValid(m_upImpl->m_oEnvTex); }

void cGltfRenderer::f_DrawSize(uint32_t& l_uW, uint32_t& l_uH) const {
    l_uW = m_upImpl->m_uDrawW;
    l_uH = m_upImpl->m_uDrawH;
}

}  // namespace toms::next
