// gltf_draw.cpp -- cGltfRenderer's draws: a model, a crowd, lines, 2D sprites standing in the scene.
#include "gltf_renderer_parts.h"

#include "color_space.h"   // TOMS_GAMMA_SPACE: the 2D atlases are no sRGB textures on the web and Android

#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>

namespace toms::next {

void cGltfRenderer::f_DrawSeeThrough(sGpuModel& l_oGpu, const gltf::cPose& l_oPose, const glm::mat4& l_mat4Placement) {
    sImpl& l_oR = *m_upImpl;
    if (l_oR.m_oFrame.m_v4SeeThrough.w <= 0.0f) return;
    l_oR.m_bSeeThroughPass = true;
    f_Draw(l_oGpu, l_oPose, l_mat4Placement, false);
    l_oR.m_bSeeThroughPass = false;
}

void cGltfRenderer::f_DrawFigure(sGpuModel& l_oGpu, const gltf::cPose& l_oPose, const glm::mat4& l_mat4Placement, const sFigureLook& l_oLook) {
    if (l_oLook.m_v4Tint.a <= 0.0f) return;
    sImpl& l_oR = *m_upImpl;
    l_oR.m_pLook = &l_oLook;
    l_oR.m_fFogKind = l_oLook.m_iFogKind == 1 ? 2.0f : 1.0f;   // (as f_DrawSprites: 1 like the floor, 2 only in sight)
    f_Draw(l_oGpu, l_oPose, l_mat4Placement, true);
    l_oR.m_fFogKind = 0.0f;
    l_oR.m_pLook = nullptr;
}

void cGltfRenderer::f_Draw(sGpuModel& l_oGpu, const gltf::cPose& l_oPose, const glm::mat4& l_mat4Placement, bool l_bCastShadows) {
    sImpl& l_oR = *m_upImpl;
    if (!l_oR.m_bReady || !l_oGpu.m_pModel || l_oPose.f_Worlds().size() != l_oGpu.m_pModel->m_vNodes.size()) return;
    const gltf::sModel& l_oModel = *l_oGpu.m_pModel;
    const sFrame& l_oF = l_oR.m_oFrame;

    f_EachMeshNode(l_oModel, l_oGpu.m_vMeshes.size(), [&](int l_iNi, const gltf::sNode& l_oNode) {
        const gltf::sMesh& l_oMesh = l_oModel.m_vMeshes[(size_t)l_oNode.m_iMesh];
        const glm::mat4 l_mat4World = l_mat4Placement * l_oPose.f_World(l_iNi);
        const float l_fDet = glm::determinant(glm::mat3(l_mat4World));
        const bool l_bMirrored = l_fDet < 0.0f;
        const bool l_bSkinNode = l_oNode.m_iSkin >= 0;
        // A node scaled to nothing (a kit piece hidden by its pose, docs/gameplay/21) draws nothing: no draw calls, no
        // shadow casts (a skinned mesh is placed by its joints, not by its node: it is always drawn).
        if (!l_bSkinNode && std::fabs(l_fDet) < 1e-12f) return;
        if (l_bSkinNode) {
            l_oPose.f_JointMatrices(l_oNode.m_iSkin, l_oR.m_vJoints);
            if (l_oR.m_vJoints.empty()) l_oR.m_vJoints.assign(1, glm::mat4(1.0f));
        }
        for (size_t l_nPi = 0; l_nPi < l_oMesh.m_vPrimitives.size() && l_nPi < l_oGpu.m_vMeshes[(size_t)l_oNode.m_iMesh].size(); l_nPi++) {
            const gltf::sPrimitive& l_oP = l_oMesh.m_vPrimitives[l_nPi];
            sGpuModel::sPrim& l_oG = l_oGpu.m_vMeshes[(size_t)l_oNode.m_iMesh][l_nPi];
            const gltf::sMaterial& l_oFileMat = l_oP.m_iMaterial >= 0 && l_oP.m_iMaterial < (int)l_oModel.m_vMaterials.size() ? l_oModel.m_vMaterials[(size_t)l_oP.m_iMaterial] : f_DefaultMaterial();
            gltf::sMaterial l_oFigureMat;   // f_DrawFigure's look on the file's material
            if (l_oR.m_pLook) {
                const sFigureLook& l_oLook = *l_oR.m_pLook;
                l_oFigureMat = l_oFileMat;
                l_oFigureMat.m_v4BaseColor *= l_oLook.m_v4Tint;
                l_oFigureMat.m_v3Emissive *= glm::vec3(l_oLook.m_v4Tint) * l_oLook.m_fEmissive;   // (its own light is the shader's: u_rim.w)
                if (l_oLook.m_v4Tint.a < 0.999f) l_oFigureMat.m_eAlphaMode = gltf::eAlphaMode::Blend;
            }
            const gltf::sMaterial& l_oMat = l_oR.m_pLook ? l_oFigureMat : l_oFileMat;

            // Morph targets: CPU morph when this node's weights differ from the last upload.
            if (l_oG.m_bMorph) {
                const std::vector<float>& l_vW = l_oPose.f_Weights(l_iNi);
                if (l_vW != l_oG.m_vLastWeights) {
                    std::vector<glm::vec3> l_vPos, l_vNrm;
                    std::vector<glm::vec4> l_vTan;
                    gltf::f_Morph(l_oP, l_vW, l_vPos, l_vNrm, l_vTan);
                    f_FillVertices(l_oP, l_vPos, l_vNrm, l_vTan, l_oG.m_vVertices);
                    bgfx::update(l_oG.m_oDvb, 0, bgfx::copy(l_oG.m_vVertices.data(), uint32_t(l_oG.m_vVertices.size() * sizeof(sVertex))));
                    l_oG.m_vLastWeights = l_vW;
                    m_oStats.m_iMorphUploads++;
                }
            }

            // Placement: skinned vertices come out of the joints in model space; instances multiply in.
            const bool l_bSkinned = l_bSkinNode && l_oP.f_Skinned();
            const glm::mat4 l_mat4Base = l_bSkinned ? l_mat4Placement : l_mat4World;
            const size_t l_nInstances = l_oNode.m_vInstances.size();
            bgfx::InstanceDataBuffer l_oIdb{};
            bool l_bInstanced = false;
            if (l_nInstances > 0 && bgfx::isValid(l_oR.m_oMeshInst)) {
                if (bgfx::getAvailInstanceDataBuffer((uint32_t)l_nInstances, 64) < l_nInstances) continue;
                bgfx::allocInstanceDataBuffer(&l_oIdb, (uint32_t)l_nInstances, 64);
                glm::mat4* l_pOut = (glm::mat4*)l_oIdb.data;
                for (size_t l_nK = 0; l_nK < l_nInstances; l_nK++) l_pOut[l_nK] = l_mat4Base * l_oNode.m_vInstances[l_nK];
                l_bInstanced = true;
                m_oStats.m_iInstances += (int)l_nInstances;
            }
            const glm::vec4 l_v4MeshFlags(l_bSkinned ? 1.0f : 0.0f, l_oMat.m_fSway, 0, 0);
            const glm::vec4 l_v4Wind(l_oF.m_v2WindWay, l_oF.m_fWind, l_oF.m_fWindTime);
            const uint16_t l_u16JointCount = (uint16_t)std::min<size_t>(l_oR.m_vJoints.size(), gltf::g_iMaxJoints);
            auto l_fnGeometry = [&] {   // what the colour and the shadow draws share
                if (l_bInstanced) bgfx::setInstanceDataBuffer(&l_oIdb);
                else bgfx::setTransform(glm::value_ptr(l_mat4Base));
                if (l_bSkinned) bgfx::setUniform(l_oR.m_oUJoints, l_oR.m_vJoints.data(), l_u16JointCount);
                bgfx::setUniform(l_oR.m_oUMeshFlags, &l_v4MeshFlags);
                if (l_v4MeshFlags.y > 0.0f) {
                    bgfx::setUniform(l_oR.m_oUWind, &l_v4Wind);
                    bgfx::setUniform(l_oR.m_oUPush, &l_oF.m_v4Push);
                }
                if (bgfx::isValid(l_oG.m_oDvb)) bgfx::setVertexBuffer(0, l_oG.m_oDvb);
                else bgfx::setVertexBuffer(0, l_oG.m_oVb);
                bgfx::setIndexBuffer(l_oG.m_oIb, 0, l_oG.m_uIndexCount);
            };
            f_SubmitPrimitive(l_oGpu, l_oP, l_oMat, l_fnGeometry, l_bInstanced ? l_oR.m_oMeshInst : l_oR.m_oMesh, l_bInstanced ? l_oR.m_oShadowInst : l_oR.m_oShadow, l_mat4Base, l_bMirrored,
                            l_bCastShadows, l_bSkinned);
        }
    });
}

// One primitive's shadow casts (into every tile) and its colour draw: the material, the lights and the state.
// `geometry` binds what the draws share (vertex / index buffers, the transform or the instance data, joints).
void cGltfRenderer::f_SubmitPrimitive(sGpuModel& l_oGpu, const gltf::sPrimitive& l_oP, const gltf::sMaterial& l_oMat, const std::function<void()>& l_fnGeometry,
                                   bgfx::ProgramHandle l_oColourProg, bgfx::ProgramHandle l_oShadowProg, const glm::mat4& l_mat4SortBase,
                                   bool l_bMirrored, bool l_bCastShadows, bool l_bSkinned, float l_fSortDistance) {
    sImpl& l_oR = *m_upImpl;
    const sFrame& l_oF = l_oR.m_oFrame;
    const bool l_bGlass = l_oMat.m_fTransmission > 0.0f;
    const bool l_bBlend = l_oR.m_bSeeThroughPass || l_bGlass || l_oMat.m_bAdditive || l_oMat.m_eAlphaMode == gltf::eAlphaMode::Blend;

    // Shadow casters: opaque and masked triangles, into every tile.
    if (l_bCastShadows && l_oR.m_iTiles > 0 && !l_bBlend && l_oP.m_eTopology == gltf::eTopology::Triangles) {
        const bgfx::ProgramHandle l_oSp = l_oShadowProg;
        for (int l_iK = 0; l_iK < l_oR.m_iTiles; l_iK++) {
            l_fnGeometry();
            bgfx::setState(BGFX_STATE_WRITE_Z | BGFX_STATE_DEPTH_TEST_LESS);   // both faces: thin parts cast too
            bgfx::submit(uint16_t(l_oR.m_u16Base + l_iK), l_oSp);
            m_oStats.m_iShadowDraws++;
        }
    }

    l_fnGeometry();
    if (l_bSkinned) m_oStats.m_iSkinnedDraws++;

    // Material.
    auto l_fnSlot = [&](const gltf::sTextureRef& l_oRef, uint8_t l_u8Stage, bgfx::UniformHandle l_oSampler, bgfx::TextureHandle l_oFallback) {
        bgfx::TextureHandle l_oT = l_oRef.f_Valid() && l_oRef.m_iTexture < (int)l_oGpu.m_vTextures.size() ? l_oGpu.m_vTextures[(size_t)l_oRef.m_iTexture]
                                                                                     : bgfx::TextureHandle BGFX_INVALID_HANDLE;
        const bool l_bUse = bgfx::isValid(l_oT);
        bgfx::setTexture(l_u8Stage, l_oSampler, l_bUse ? l_oT : l_oFallback, (l_u8Stage == 0 || l_u8Stage == 4) ? l_oR.m_uSpriteSampler : UINT32_MAX);
        return l_bUse ? float(l_oRef.m_iUvSet + 1) : 0.0f;
    };
    // Frame m_bSimpleLight (Settings > Graphics > Lighting: simple): the detail textures (metal/rough, normal, occlusion,
    // specular) are left out -- their factors stay -- so each pixel reads the base colour and the emissive only.
    static const gltf::sTextureRef l_oNoTex;
    // A figure keeps its normal map: it is close, and that map is what gives a low-poly fighter its skin (docs/engine/30 §3 A).
    const gltf::sTextureRef& l_oNormalRef = l_oF.m_bSimpleLight && !l_oR.m_pLook ? l_oNoTex : l_oMat.m_oNormalTex;
    auto l_fnDetail = [&](const gltf::sTextureRef& l_oRef) -> const gltf::sTextureRef& { return l_oF.m_bSimpleLight && !l_oMat.m_bGround ? l_oNoTex : l_oRef; };   // (a ground's are its three kinds)
    glm::vec4 l_v4TexSet(l_fnSlot(l_oMat.m_oBaseColorTex, 0, l_oR.m_oSBase, l_oR.m_oWhite), l_fnSlot(l_fnDetail(l_oMat.m_oMetalRoughTex), 1, l_oR.m_oSMR, l_oR.m_oWhite),
                           l_fnSlot(l_oNormalRef, 2, l_oR.m_oSNormal, l_oR.m_oFlatNormal),
                           l_fnSlot(l_fnDetail(l_oMat.m_oOcclusionTex), 3, l_oR.m_oSOcc, l_oR.m_oWhite));
    if (l_oMat.m_bGround) l_v4TexSet.y = l_v4TexSet.w = 0.0f;   // (no metal/rough, no occlusion: other grounds)
    const glm::vec4 l_v4TexSet2(l_fnSlot(l_oMat.m_oEmissiveTex, 4, l_oR.m_oSEmissive, l_oR.m_oWhite), l_oMat.m_bUnlit ? 1.0f : 0.0f,
                            l_oP.m_vTangent.empty() ? 0.0f : 1.0f, float(l_oF.m_iDebug));
    bgfx::setTexture(5, l_oR.m_oSShadow, l_oR.m_iTiles > 0 ? l_oR.m_oAtlas : l_oR.m_oDummyShadow);
    const gltf::sTextureRef& l_oXf = l_oMat.m_oBaseColorTex.f_Valid() ? l_oMat.m_oBaseColorTex : l_oMat.m_oNormalTex;
    // a 2D sprite (m_fFogKind) in gamma space: its atlas is sampled as it is, and this shader works in linear and encodes
    // at the end, so it decodes the atlas first (or its colours come out pale)
    const float l_fDecode = TOMS_GAMMA_SPACE && l_oR.m_fFogKind > 0.5f && !l_oR.m_pLook ? 1.0f : 0.0f;
    const glm::vec4 l_v4UvT(l_oXf.m_v2Offset, l_oXf.m_v2Scale), l_v4UvR(l_oXf.m_fRotation, l_fDecode, l_oR.m_pLook ? l_oR.m_pLook->m_fSoft : 0.0f,
                              l_oMat.m_bGround ? -1.0f : l_oMat.m_fSway > 0.0f ? -2.0f : l_oR.m_pLook ? l_oR.m_pLook->m_fShine : 0.0f);
    const glm::vec4 l_v4Rim = l_oR.m_pLook ? glm::vec4(l_oR.m_pLook->m_v3Rim, l_oR.m_pLook->m_fGlow) : glm::vec4(0.0f);
    bgfx::setUniform(l_oR.m_oURim, &l_v4Rim);
    // Without the picture that says where it is metal its factors mean nothing (1 and 1: all of it metal, so black): not metal, rather dull.
    const bool l_bNoMetalMap = l_oF.m_bSimpleLight && l_oMat.m_oMetalRoughTex.f_Valid();
    const glm::vec4 l_v4Pbr(l_bNoMetalMap ? 0.0f : l_oMat.m_fMetallic, l_bNoMetalMap ? std::min(l_oMat.m_fRoughness, 0.8f) : l_oMat.m_fRoughness, l_oMat.m_fNormalScale, l_oMat.m_fOcclusionStrength);
    const glm::vec4 l_v4Emc(l_oMat.m_v3Emissive, l_oMat.m_eAlphaMode == gltf::eAlphaMode::Mask ? l_oMat.m_fAlphaCutoff : -1.0f);
    bgfx::setUniform(l_oR.m_oUBaseColor, &l_oMat.m_v4BaseColor);
    bgfx::setUniform(l_oR.m_oUPbr, &l_v4Pbr);
    bgfx::setUniform(l_oR.m_oUEmissiveCutoff, &l_v4Emc);
    bgfx::setUniform(l_oR.m_oUTexSet, &l_v4TexSet);
    bgfx::setUniform(l_oR.m_oUTexSet2, &l_v4TexSet2);
    bgfx::setUniform(l_oR.m_oUUvTransform, &l_v4UvT);
    bgfx::setUniform(l_oR.m_oUUvRotation, &l_v4UvR);
    // KHR_materials_specular / _ior (stages 7, 8: 6 is the crowd's animation texture): the dielectric F0 colour before
    // its texture, ((ior - 1) / (ior + 1))^2 x specularColorFactor, and the specular factor.
    const glm::vec4 l_v4MatParams(l_oMat.m_bDoubleSided ? 1.0f : 0.0f, l_oMat.m_fTransmission, l_fnSlot(l_fnDetail(l_oMat.m_oSpecularTex), 7, l_oR.m_oSSpecular, l_oR.m_oWhite),
                              l_fnSlot(l_fnDetail(l_oMat.m_oSpecularColorTex), 8, l_oR.m_oSSpecularColor, l_oR.m_oWhite));
    bgfx::setUniform(l_oR.m_oUMatParams, &l_v4MatParams);
    const float l_fF0Ior = (l_oMat.m_fIor - 1.0f) / (l_oMat.m_fIor + 1.0f);
    const glm::vec4 l_v4Specular(l_oMat.m_v3SpecularColor * (l_fF0Ior * l_fF0Ior), l_oMat.m_fSpecular);
    bgfx::setUniform(l_oR.m_oUSpecular, &l_v4Specular);
    bgfx::setTexture(9, l_oR.m_oSEnv, l_oR.m_v4EnvParams.x > 0.5f ? l_oR.m_oEnvTex : l_oR.m_oEnvDummy);
    bgfx::setUniform(l_oR.m_oUEnvParams, &l_oR.m_v4EnvParams);
    bgfx::setUniform(l_oR.m_oUEnvSH, l_oR.m_arrEnvSH, 9);
    const glm::vec4 l_v4Cam(l_oF.m_v3Eye, l_oF.m_fExposure);
    const glm::vec4 l_v4Sky(l_oF.m_v3Sky, l_oR.f_SrgbInShader() ? 1.0f : 0.0f), l_v4Ground(l_oF.m_v3Ground, l_oR.f_ToneMode(l_bBlend));
    bgfx::setUniform(l_oR.m_oUCamPos, &l_v4Cam);
    bgfx::setUniform(l_oR.m_oUSky, &l_v4Sky);
    bgfx::setUniform(l_oR.m_oUGround, &l_v4Ground);
    bgfx::setUniform(l_oR.m_oULightPos, l_oR.m_arrLightPos, m_iMaxLights);
    bgfx::setUniform(l_oR.m_oULightDirs, l_oR.m_arrLightDirs, m_iMaxLights);
    bgfx::setUniform(l_oR.m_oULightColors, l_oR.m_arrLightColors, m_iMaxLights);
    bgfx::setUniform(l_oR.m_oULightSpot, l_oR.m_arrLightSpot, m_iMaxLights);
    bgfx::setUniform(l_oR.m_oULightCount, &l_oR.m_v4LightCount);
    bgfx::setUniform(l_oR.m_oUShadowMtx, l_oR.m_arrShadowMtx, m_iMaxShadowTiles);
    bgfx::setUniform(l_oR.m_oUShadowRect, l_oR.m_arrShadowRect, m_iMaxShadowTiles);
    bgfx::setUniform(l_oR.m_oUSunAreas, &l_oR.m_v4SunAreas);
    l_oR.f_SetHaze(l_oMat.m_bAdditive);   // (added light takes no haze)
    // The fog: off (fade 0) unless the frame has it; the seen map's texels: tile (x, y) at texel (x + 1, y + 1)
    {
        const bool l_bFog = l_oF.m_fFogFade > 0.0f && !l_oR.m_bNoFog;
        const glm::vec4 l_v4Fog(l_oF.m_v2FogCenter, l_oF.m_fFogClear, l_bFog ? std::max(l_oF.m_fFogFade, l_oF.m_fFogClear + 0.01f) : 0.0f);
        const glm::vec4 l_v4FogColor(l_oF.m_v3FogColor, l_oF.m_fFogSeenBright);
        const bool l_bSeen = bgfx::isValid(l_oR.m_oFogSeen) && l_oR.m_iFogW > 0;
        const float l_fU = l_bSeen ? 1.0f / (float)(l_oR.m_iFogW + 2) : 0.0f, l_fV = l_bSeen ? 1.0f / (float)(l_oR.m_iFogH + 2) : 0.0f;
        const glm::vec4 l_v4FogMap(l_fU, l_fV, l_fU, l_fV);
        // z: the see-through pass (1: only the cone's pixels, w their alpha; 0: the cone's pixels left out)
        const glm::vec4 l_v4FogKind(l_oR.m_fFogKind, l_oF.m_bFogCheap ? 1.0f : 0.0f, l_oR.m_bSeeThroughPass ? 1.0f : 0.0f,
                                    std::clamp(l_oF.m_fSeeThroughAlpha, 0.0f, 1.0f));
        bgfx::setTexture(10, l_oR.m_oSFogSeen, l_bSeen ? l_oR.m_oFogSeen : l_oR.m_oFogNone,
                         l_oF.m_bFogCheap ? (BGFX_SAMPLER_POINT | BGFX_SAMPLER_UVW_CLAMP) : UINT32_MAX);
        bgfx::setUniform(l_oR.m_oUFog, &l_v4Fog);
        bgfx::setUniform(l_oR.m_oUFogColor, &l_v4FogColor);
        bgfx::setUniform(l_oR.m_oUFogMap, &l_v4FogMap);
        bgfx::setUniform(l_oR.m_oUFogKind, &l_v4FogKind);
        bgfx::setUniform(l_oR.m_oUSeeThrough, &l_oF.m_v4SeeThrough);
    }

    // State. glTF front faces are counter-clockwise: cull the clockwise ones (the other way
    // round under a mirroring transform).
    uint64_t l_u64State = BGFX_STATE_WRITE_RGB | BGFX_STATE_DEPTH_TEST_LESS | BGFX_STATE_MSAA;
    if (!l_oMat.m_bDoubleSided) l_u64State |= l_bMirrored ? BGFX_STATE_CULL_CCW : BGFX_STATE_CULL_CW;
    if (l_oP.m_eTopology == gltf::eTopology::Lines) l_u64State |= BGFX_STATE_PT_LINES;
    else if (l_oP.m_eTopology == gltf::eTopology::Points) l_u64State |= BGFX_STATE_PT_POINTS;
    // Glass (transmission): premultiplied, so its reflections stay bright over what is behind.
    if (l_bGlass) l_u64State |= BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_INV_SRC_ALPHA);
    else if (l_oMat.m_bAdditive) l_u64State |= BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_SRC_ALPHA, BGFX_STATE_BLEND_ONE);   // light added (depth tested, not written)
    else if (l_bBlend) l_u64State |= BGFX_STATE_BLEND_ALPHA;
    else l_u64State |= BGFX_STATE_WRITE_A | BGFX_STATE_WRITE_Z;
    bgfx::setState(l_u64State);

    const bgfx::ProgramHandle l_oProg = l_oColourProg;
    if (l_bBlend) {   // the second view sorts these far to near
        const glm::vec3 l_v3Cc = glm::vec3(l_mat4SortBase * glm::vec4((l_oP.m_v3BoundsMin + l_oP.m_v3BoundsMax) * 0.5f, 1.0f));
        // (the see-through pass: nearest of all, so drawn last, over the hero)
        const float l_fDist = l_oR.m_bSeeThroughPass ? 0.0f : l_fSortDistance >= 0.0f ? l_fSortDistance : glm::length(l_v3Cc - l_oF.m_v3Eye);
        bgfx::submit(uint16_t(l_oR.m_u16View + 1), l_oProg, (uint32_t)std::min(l_fDist * 1000.0f, 4.0e9f));
    } else {
        bgfx::submit(l_oR.m_u16View, l_oProg);
    }
    m_oStats.m_iDrawCalls++;
}

void cGltfRenderer::f_DrawCrowd(sGpuModel& l_oGpu, const sAnimTextureGpu& l_oAnim, const gltf::cCrowd& l_oCrowd, bool l_bCastShadows) {
    l_oCrowd.f_GpuInstances(m_upImpl->m_vCrowdScratch);
    f_DrawCrowd(l_oGpu, l_oAnim, m_upImpl->m_vCrowdScratch, l_bCastShadows);
}

void cGltfRenderer::f_DrawCrowd(sGpuModel& l_oGpu, const sAnimTextureGpu& l_oAnim, const std::vector<gltf::sCrowdGpuInstance>& l_vInstances,
                             bool l_bCastShadows) {
    sImpl& l_oR = *m_upImpl;
    if (!l_oR.m_bReady || !l_oR.m_bCrowdCaps || !l_oGpu.m_pModel || !l_oAnim.m_spData || !bgfx::isValid(l_oAnim.m_oTex) || l_vInstances.empty()) return;
    const gltf::sModel& l_oModel = *l_oGpu.m_pModel;
    const int l_iSkin = l_oAnim.m_spData->m_iSkin;
    if (l_oModel.m_vScenes.empty() || l_iSkin < 0) return;
    const uint32_t l_uCount = (uint32_t)l_vInstances.size();
    // Blended primitives sort by the first instance (one draw holds them all).
    glm::mat4 l_mat4SortBase(1.0f);
    for (int l_iC = 0; l_iC < 4; l_iC++)
        for (int l_iK = 0; l_iK < 3; l_iK++) l_mat4SortBase[l_iC][l_iK] = l_vInstances[0].m_arrRows[l_iK][l_iC];
    f_EachMeshNode(l_oModel, l_oGpu.m_vMeshes.size(), [&](int, const gltf::sNode& l_oNode) {
        if (l_oNode.m_iSkin != l_iSkin) return;
        const gltf::sMesh& l_oMesh = l_oModel.m_vMeshes[(size_t)l_oNode.m_iMesh];
        for (size_t l_nPi = 0; l_nPi < l_oMesh.m_vPrimitives.size() && l_nPi < l_oGpu.m_vMeshes[(size_t)l_oNode.m_iMesh].size(); l_nPi++) {
            const gltf::sPrimitive& l_oP = l_oMesh.m_vPrimitives[l_nPi];
            if (!l_oP.f_Skinned()) continue;
            sGpuModel::sPrim& l_oG = l_oGpu.m_vMeshes[(size_t)l_oNode.m_iMesh][l_nPi];
            const gltf::sMaterial& l_oMat = l_oP.m_iMaterial >= 0 && l_oP.m_iMaterial < (int)l_oModel.m_vMaterials.size() ? l_oModel.m_vMaterials[(size_t)l_oP.m_iMaterial] : f_DefaultMaterial();
            if (bgfx::getAvailInstanceDataBuffer(l_uCount, sizeof(gltf::sCrowdGpuInstance)) < l_uCount) continue;
            bgfx::InstanceDataBuffer l_oIdb;
            bgfx::allocInstanceDataBuffer(&l_oIdb, l_uCount, sizeof(gltf::sCrowdGpuInstance));
            std::memcpy(l_oIdb.data, l_vInstances.data(), l_uCount * sizeof(gltf::sCrowdGpuInstance));
            auto l_fnGeometry = [&] {
                bgfx::setInstanceDataBuffer(&l_oIdb);
                bgfx::setTexture(6, l_oR.m_oSAnimTex, l_oAnim.m_oTex);
                if (bgfx::isValid(l_oG.m_oDvb)) bgfx::setVertexBuffer(0, l_oG.m_oDvb);
                else bgfx::setVertexBuffer(0, l_oG.m_oVb);
                bgfx::setIndexBuffer(l_oG.m_oIb, 0, l_oG.m_uIndexCount);
            };
            f_SubmitPrimitive(l_oGpu, l_oP, l_oMat, l_fnGeometry, l_oR.m_oMeshAnimTex, l_oR.m_oShadowAnimTex, l_mat4SortBase, false, l_bCastShadows, true);
            m_oStats.m_iInstances += (int)l_uCount;
            m_oStats.m_iCrowdInstances += (int)l_uCount;
        }
    });
}

void cGltfRenderer::f_Lines(const std::vector<sLinePoint>& l_vPoints, bool l_bDepthTest) {
    sImpl& l_oR = *m_upImpl;
    if (!l_oR.m_bReady || l_vPoints.size() < 2) return;
    const uint32_t l_uN = (uint32_t)(l_vPoints.size() & ~size_t(1));
    if (bgfx::getAvailTransientVertexBuffer(l_uN, l_oR.m_oLineLay) < l_uN) return;
    bgfx::TransientVertexBuffer l_oTvb;
    bgfx::allocTransientVertexBuffer(&l_oTvb, l_uN, l_oR.m_oLineLay);
    std::memcpy(l_oTvb.data, l_vPoints.data(), l_uN * sizeof(sLinePoint));
    bgfx::setVertexBuffer(0, &l_oTvb);
    uint64_t l_u64State = BGFX_STATE_WRITE_RGB | BGFX_STATE_PT_LINES | BGFX_STATE_BLEND_ALPHA | BGFX_STATE_LINEAA;
    if (l_bDepthTest) l_u64State |= BGFX_STATE_DEPTH_TEST_LESS;
    bgfx::setState(l_u64State);
    bgfx::submit(uint16_t(l_oR.m_u16View + 1), l_oR.m_oLine, 0xffffffffu);   // with the blended draws, after the opaque ones
    m_oStats.m_iDrawCalls++;
}

void cGltfRenderer::f_DrawSprites(const sSprites& l_oS) {
    sImpl& l_oR = *m_upImpl;
    if (!l_oR.m_bReady || !l_oS.m_pVerts || !l_oS.m_pIdx || l_oS.m_uVertexCount == 0 || l_oS.m_uIndexCount < 3) return;
    const uint32_t l_uV = l_oS.m_uVertexCount, l_uI = l_oS.m_uIndexCount - l_oS.m_uIndexCount % 3;
    if (bgfx::getAvailTransientVertexBuffer(l_uV, l_oR.m_oLayout) < l_uV || bgfx::getAvailTransientIndexBuffer(l_uI) < l_uI) return;
    bgfx::TransientVertexBuffer l_oTvb;
    bgfx::allocTransientVertexBuffer(&l_oTvb, l_uV, l_oR.m_oLayout);
    sVertex* l_pOut = reinterpret_cast<sVertex*>(l_oTvb.data);
    for (uint32_t l_uK = 0; l_uK < l_uV; l_uK++) {
        const sSpriteVertex& l_oIn = l_oS.m_pVerts[l_uK];
        sVertex& l_oV = l_pOut[l_uK];
        std::memset(&l_oV, 0, sizeof(sVertex));
        l_oV.m_arrPos[0] = l_oIn.m_v3Pos.x; l_oV.m_arrPos[1] = l_oIn.m_v3Pos.y; l_oV.m_arrPos[2] = l_oIn.m_v3Pos.z;
        l_oV.m_arrNrm[0] = l_oS.m_v3Normal.x; l_oV.m_arrNrm[1] = l_oS.m_v3Normal.y; l_oV.m_arrNrm[2] = l_oS.m_v3Normal.z;
        l_oV.m_arrTan[0] = 1.0f; l_oV.m_arrTan[3] = 1.0f;
        l_oV.m_arrUv0[0] = l_oV.m_arrUv1[0] = l_oIn.m_v2Uv.x;
        l_oV.m_arrUv0[1] = l_oV.m_arrUv1[1] = l_oIn.m_v2Uv.y;
        for (int l_iC = 0; l_iC < 4; l_iC++) l_oV.m_arrColor[l_iC] = l_oIn.m_v4Color[l_iC];
        l_oV.m_arrWeights[0] = 1.0f;
    }
    bgfx::TransientIndexBuffer l_oTib;
    bgfx::allocTransientIndexBuffer(&l_oTib, l_uI);
    std::memcpy(l_oTib.data, l_oS.m_pIdx, l_uI * sizeof(uint16_t));

    // A material like a glTF one: matte, double sided, blended; its texture the 2D atlas (borrowed, not freed here).
    const bool l_bTex = l_oS.m_u16Texture != UINT16_MAX;
    sGpuModel& l_oGpu = l_oR.m_oSpriteGpu;
    l_oGpu.m_vTextures.assign(1, bgfx::TextureHandle{l_bTex ? l_oS.m_u16Texture : bgfx::kInvalidHandle});
    l_oGpu.m_vBorrowed.assign(1, true);
    gltf::sMaterial l_oMat;
    l_oMat.m_fMetallic = 0.0f;
    l_oMat.m_fRoughness = 1.0f;
    l_oMat.m_bDoubleSided = true;
    l_oMat.m_eAlphaMode = gltf::eAlphaMode::Blend;
    l_oMat.m_bAdditive = l_oS.m_bAdditive;
    // flat-colour shapes (a 2D "solid" quad, no texture) are drawn in their own colour: lit, the sprites' glow (an
    // emissive with no texture to shape it) washed them all to one grey (docs/gameplay/31: a monster's treasure box)
    l_oMat.m_bUnlit = !l_oS.m_bLit || l_oS.m_bAdditive || !l_bTex;
    if (l_bTex) l_oMat.m_oBaseColorTex.m_iTexture = 0;
    if (l_oS.m_bLit && !l_oS.m_bAdditive) {
        l_oMat.m_v3Emissive = l_oS.m_v3Emissive;
        if (l_bTex) l_oMat.m_oEmissiveTex.m_iTexture = 0;
    }
    gltf::sPrimitive l_oP;   // triangles, no tangents (no normal map: the plane's normal)
    const glm::mat4 l_mat4I(1.0f);
    const glm::vec4 l_v4MeshFlags(0.0f);
    auto l_fnGeometry = [&] {
        bgfx::setTransform(glm::value_ptr(l_mat4I));
        bgfx::setUniform(l_oR.m_oUMeshFlags, &l_v4MeshFlags);
        bgfx::setVertexBuffer(0, &l_oTvb);
        bgfx::setIndexBuffer(&l_oTib);
    };
    l_oR.m_uSpriteSampler = l_oS.m_bLinear ? BGFX_SAMPLER_UVW_CLAMP : (BGFX_SAMPLER_POINT | BGFX_SAMPLER_UVW_CLAMP);
    l_oR.m_fFogKind = l_oS.m_iFogKind == 1 ? 2.0f : 1.0f;   // (the shader's: 1 a sprite like the floor, 2 only in sight)
    f_SubmitPrimitive(l_oGpu, l_oP, l_oMat, l_fnGeometry, l_oR.m_oMesh, l_oR.m_oShadow, l_mat4I, false, false, false, std::max(0.0f, l_oS.m_fSortDistance));
    l_oR.m_uSpriteSampler = UINT32_MAX;
    l_oR.m_fFogKind = 0.0f;
}

}  // namespace toms::next
