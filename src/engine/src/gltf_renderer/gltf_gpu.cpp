// gltf_gpu.cpp -- what cGltfRenderer puts on the GPU: a model's vertices and textures, a crowd's animation, the fog's map.
#include "gltf_renderer_parts.h"

#include "gltf/mesh_refine.h"

#include <cstdio>
#include <cstring>

namespace toms::next {

bgfx::VertexLayout f_MeshLayout() {
    bgfx::VertexLayout l_oL;
    l_oL.begin()
        .add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float)
        .add(bgfx::Attrib::Normal, 3, bgfx::AttribType::Float)
        .add(bgfx::Attrib::Tangent, 4, bgfx::AttribType::Float)
        .add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
        .add(bgfx::Attrib::TexCoord1, 2, bgfx::AttribType::Float)
        .add(bgfx::Attrib::Color0, 4, bgfx::AttribType::Float)
        .add(bgfx::Attrib::Indices, 4, bgfx::AttribType::Float)
        .add(bgfx::Attrib::Weight, 4, bgfx::AttribType::Float)
        .end();
    return l_oL;
}

bgfx::VertexLayout f_LineLayout() {
    bgfx::VertexLayout l_oL;
    l_oL.begin().add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float).add(bgfx::Attrib::Color0, 4, bgfx::AttribType::Uint8, true).end();
    return l_oL;
}

void f_FillVertices(const gltf::sPrimitive& l_oP, const std::vector<glm::vec3>& l_vPos, const std::vector<glm::vec3>& l_vNrm,
                  const std::vector<glm::vec4>& l_vTan, std::vector<sVertex>& l_vOut) {
    l_vOut.resize(l_vPos.size());
    for (size_t l_nI = 0; l_nI < l_vPos.size(); l_nI++) {
        sVertex& l_oV = l_vOut[l_nI];
        std::memset(&l_oV, 0, sizeof l_oV);
        std::memcpy(l_oV.m_arrPos, &l_vPos[l_nI], 12);
        const glm::vec3 l_v3N = l_nI < l_vNrm.size() ? l_vNrm[l_nI] : glm::vec3(0, 0, 1);
        std::memcpy(l_oV.m_arrNrm, &l_v3N, 12);
        if (l_nI < l_vTan.size()) std::memcpy(l_oV.m_arrTan, &l_vTan[l_nI], 16);
        if (l_nI < l_oP.m_vUv0.size()) std::memcpy(l_oV.m_arrUv0, &l_oP.m_vUv0[l_nI], 8);
        if (l_nI < l_oP.m_vUv1.size()) std::memcpy(l_oV.m_arrUv1, &l_oP.m_vUv1[l_nI], 8);
        const glm::vec4 l_v4C = l_nI < l_oP.m_vColor.size() ? l_oP.m_vColor[l_nI] : glm::vec4(1.0f);
        std::memcpy(l_oV.m_arrColor, &l_v4C, 16);
        if (l_oP.f_Skinned()) {
            std::memcpy(l_oV.m_arrJoints, &l_oP.m_vJoints[l_nI], 16);
            glm::vec4 l_v4W = l_oP.m_vWeights[l_nI];
            const float l_fSum = l_v4W.x + l_v4W.y + l_v4W.z + l_v4W.w;
            if (l_fSum > 0) l_v4W /= l_fSum;   // exporters do not always normalize
            std::memcpy(l_oV.m_arrWeights, &l_v4W, 16);
        }
    }
}

uint64_t f_TextureFlags(const gltf::sTexture& l_oTex) {
    uint64_t l_u64Flags = 0;
    if (l_oTex.m_bSrgb) l_u64Flags |= BGFX_TEXTURE_SRGB;
    if (!l_oTex.m_bRepeatS) l_u64Flags |= l_oTex.m_bMirrorS ? BGFX_SAMPLER_U_MIRROR : BGFX_SAMPLER_U_CLAMP;
    if (!l_oTex.m_bRepeatT) l_u64Flags |= l_oTex.m_bMirrorT ? BGFX_SAMPLER_V_MIRROR : BGFX_SAMPLER_V_CLAMP;
    if (l_oTex.m_bNearest) l_u64Flags |= BGFX_SAMPLER_MAG_POINT;
    else l_u64Flags |= BGFX_SAMPLER_MIN_ANISOTROPIC | BGFX_SAMPLER_MAG_ANISOTROPIC;
    return l_u64Flags;
}

// RGBA8 with its mips (gltf::f_MakeMips: bgfx does not make them itself).
bgfx::TextureHandle f_MakeTexture(const gltf::sImage& l_oImg, const gltf::sTexture& l_oTex) {
    if (!l_oImg.m_vGpuFile.empty()) return bgfx::createTexture(bgfx::copy(l_oImg.m_vGpuFile.data(), (uint32_t)l_oImg.m_vGpuFile.size()), f_TextureFlags(l_oTex));
    if (l_oImg.m_vRgba.empty() || l_oImg.m_iWidth <= 0 || l_oImg.m_iHeight <= 0) return BGFX_INVALID_HANDLE;
    gltf::sImage l_oOwn;   // (no mips yet: made now)
    if (l_oImg.m_iLevels <= 1) {
        l_oOwn = l_oImg;
        gltf::f_MakeMips(l_oOwn);
    }
    const gltf::sImage& l_oAll = l_oImg.m_iLevels > 1 ? l_oImg : l_oOwn;
    return bgfx::createTexture2D((uint16_t)l_oAll.m_iWidth, (uint16_t)l_oAll.m_iHeight, l_oAll.m_iLevels > 1, 1, bgfx::TextureFormat::RGBA8, f_TextureFlags(l_oTex),
                                 bgfx::copy(l_oAll.m_vRgba.data(), (uint32_t)l_oAll.m_vRgba.size()));
}

// About what f_MakeTexture puts on the card for it (a picture with its smaller copies: a third more)
static size_t f_TextureBytes(const gltf::sImage& l_oImg) {
    return !l_oImg.m_vGpuFile.empty() ? l_oImg.m_vGpuFile.size() : l_oImg.m_vRgba.empty() ? 0 : (size_t)l_oImg.m_iWidth * (size_t)l_oImg.m_iHeight * 4 * 4 / 3;
}

bgfx::TextureHandle f_SolidTexture(uint32_t l_uRgba) {
    const uint8_t l_arrPx[4] = {uint8_t(l_uRgba >> 24), uint8_t(l_uRgba >> 16), uint8_t(l_uRgba >> 8), uint8_t(l_uRgba)};
    return bgfx::createTexture2D(1, 1, false, 1, bgfx::TextureFormat::RGBA8, 0, bgfx::copy(l_arrPx, 4));
}

const gltf::sMaterial& f_DefaultMaterial() {
    static const gltf::sMaterial l_oDefault = [] {
        gltf::sMaterial l_oM;
        l_oM.m_fMetallic = 0.0f;
        l_oM.m_fRoughness = 0.6f;
        return l_oM;
    }();
    return l_oDefault;
}

std::shared_ptr<cGltfRenderer::sGpuModel> cGltfRenderer::f_Upload(const gltf::sModel& l_oModel, int l_iSmooth) {
    auto l_spGpu = std::make_shared<sGpuModel>();
    l_spGpu->m_pModel = &l_oModel;
    size_t l_nBytes = 0;   // its own (a shared picture is marked by its file)
    for (size_t l_nI = 0; l_nI < l_oModel.m_vTextures.size(); l_nI++) {
        const gltf::sTexture& l_oT = l_oModel.m_vTextures[l_nI];
        if (l_oT.m_iImage >= 0 && l_oT.m_iImage < (int)l_oModel.m_vImages.size() && !l_oModel.m_vImages[(size_t)l_oT.m_iImage].m_strFile.empty()) {
            const gltf::sImage& l_oImg = l_oModel.m_vImages[(size_t)l_oT.m_iImage];
            std::weak_ptr<sSharedTexture>& l_wpKept = m_upImpl->m_mapShared[l_oImg.m_strFile + '|' + std::to_string(f_TextureFlags(l_oT))];
            std::shared_ptr<sSharedTexture> l_spTex = l_wpKept.lock();
            if (!l_spTex) {
                l_spTex = std::make_shared<sSharedTexture>();
                l_spTex->m_oTex = f_MakeTexture(l_oImg, l_oT);
                l_spTex->m_oMark.f_Set(l_oImg.m_strFile, toms::res::eMemoryPlace::Video, f_TextureBytes(l_oImg));
                l_wpKept = l_spTex;
            }
            l_spGpu->m_vBorrowed.resize(l_nI + 1, false);
            l_spGpu->m_vBorrowed[l_nI] = true;
            l_spGpu->m_vTextures.push_back(l_spTex->m_oTex);
            l_spGpu->m_vShared.push_back(std::move(l_spTex));
            continue;
        }
        if (l_oT.m_iImage >= 0 && l_oT.m_iImage < (int)l_oModel.m_vImages.size()) l_nBytes += f_TextureBytes(l_oModel.m_vImages[(size_t)l_oT.m_iImage]);
        l_spGpu->m_vTextures.push_back(l_oT.m_iImage >= 0 && l_oT.m_iImage < (int)l_oModel.m_vImages.size() ? f_MakeTexture(l_oModel.m_vImages[(size_t)l_oT.m_iImage], l_oT)
                                                                                   : bgfx::TextureHandle BGFX_INVALID_HANDLE);
    }
    l_spGpu->m_vMeshes.resize(l_oModel.m_vMeshes.size());
    const gltf::cMeshRefine l_oRefine(l_iSmooth);
    for (size_t l_nM = 0; l_nM < l_oModel.m_vMeshes.size(); l_nM++)
        for (const gltf::sPrimitive& l_oFile : l_oModel.m_vMeshes[l_nM].m_vPrimitives) {
            gltf::sPrimitive l_oRound;   // (what is drawn: the rounder copy; the rest is still the file's)
            if (l_iSmooth > 0) l_oRound = l_oRefine.f_Run(l_oFile);
            const gltf::sPrimitive& l_oP = l_iSmooth > 0 ? l_oRound : l_oFile;
            sGpuModel::sPrim l_oG;
            std::vector<sVertex> l_vVerts;
            f_FillVertices(l_oP, l_oP.m_vPosition, l_oP.m_vNormal, l_oP.m_vTangent, l_vVerts);
            l_oG.m_bMorph = !l_oP.m_vTargets.empty();
            const bgfx::Memory* l_pMem = bgfx::copy(l_vVerts.data(), uint32_t(l_vVerts.size() * sizeof(sVertex)));
            if (l_oG.m_bMorph) {
                l_oG.m_oDvb = bgfx::createDynamicVertexBuffer(l_pMem, m_upImpl->m_oLayout);
                l_oG.m_vVertices = std::move(l_vVerts);
            } else {
                l_oG.m_oVb = bgfx::createVertexBuffer(l_pMem, m_upImpl->m_oLayout);
            }
            const bool l_bBig = l_oP.m_vPosition.size() > 65535;
            std::vector<uint32_t> l_vI32 = l_oP.m_vIndices;   // the full mesh's, then each lighter copy's (gltf/gltf_lod.h)
            const auto l_fnAppend = [&](const std::vector<gltf::sMeshLod>& l_vLods, std::vector<uint32_t>& l_vStart) {
                for (const gltf::sMeshLod& l_oLod : l_vLods) {
                    l_vStart.push_back((uint32_t)l_vI32.size());
                    l_vI32.insert(l_vI32.end(), l_oLod.m_vIndices.begin(), l_oLod.m_vIndices.end());
                }
            };
            l_fnAppend(l_oP.m_vLods, l_oG.m_vLodStart);
            l_fnAppend(l_oP.m_vShadowLods, l_oG.m_vShadowLodStart);
            if (l_bBig) {
                l_oG.m_oIb = bgfx::createIndexBuffer(bgfx::copy(l_vI32.data(), uint32_t(l_vI32.size() * 4)), BGFX_BUFFER_INDEX32);
            } else {
                std::vector<uint16_t> l_vI16(l_vI32.begin(), l_vI32.end());
                l_oG.m_oIb = bgfx::createIndexBuffer(bgfx::copy(l_vI16.data(), uint32_t(l_vI16.size() * 2)));
            }
            l_oG.m_uIndexCount = (uint32_t)l_oP.m_vIndices.size();
            l_nBytes += l_oP.m_vPosition.size() * sizeof(sVertex) + l_vI32.size() * (l_bBig ? 4u : 2u);
            l_spGpu->m_vMeshes[l_nM].push_back(std::move(l_oG));
        }
    l_spGpu->m_oMark.f_Set(l_oModel.m_strPath, toms::res::eMemoryPlace::Video, l_nBytes);
    return l_spGpu;
}

void cGltfRenderer::f_SetHeatMap(int l_iW, int l_iH, const std::vector<uint8_t>& l_vNear, const glm::vec2& l_v2From, float l_fTexel) {
    if (m_upImpl->m_bReady) m_upImpl->m_oRich.f_SetHeatMap(l_iW, l_iH, l_vNear, l_v2From, l_fTexel);
}

void cGltfRenderer::f_SetNoFog(bool l_bNoFog) { m_upImpl->m_bNoFog = l_bNoFog; }

void cGltfRenderer::f_SetFogSeen(int l_iW, int l_iH, const std::vector<uint8_t>& l_vSeen, int l_iVersion) {
    sImpl& l_oR = *m_upImpl;
    if (!l_oR.m_bReady || l_iW <= 0 || l_iH <= 0 || l_iW > 2000 || l_iH > 2000 || l_vSeen.size() < (size_t)l_iW * (size_t)l_iH) return;
    if (l_iVersion == l_oR.m_iFogVersion && l_iW == l_oR.m_iFogW && l_iH == l_oR.m_iFogH && bgfx::isValid(l_oR.m_oFogSeen)) return;
    // a border of one never-seen tile all round: past the map's edge is fog, and the bilinear blend fades into it
    const int l_iTw = l_iW + 2, l_iTh = l_iH + 2;
    std::vector<uint8_t> l_vTex((size_t)l_iTw * (size_t)l_iTh, 0);
    for (int l_iY = 0; l_iY < l_iH; l_iY++)
        std::memcpy(&l_vTex[(size_t)(l_iY + 1) * (size_t)l_iTw + 1], &l_vSeen[(size_t)l_iY * (size_t)l_iW], (size_t)l_iW);
    if (!bgfx::isValid(l_oR.m_oFogSeen) || l_iW != l_oR.m_iFogW || l_iH != l_oR.m_iFogH) {
        if (bgfx::isValid(l_oR.m_oFogSeen)) bgfx::destroy(l_oR.m_oFogSeen);
        l_oR.m_oFogSeen = bgfx::createTexture2D((uint16_t)l_iTw, (uint16_t)l_iTh, false, 1, bgfx::TextureFormat::R8, BGFX_SAMPLER_UVW_CLAMP);
    }
    if (!bgfx::isValid(l_oR.m_oFogSeen)) return;
    bgfx::updateTexture2D(l_oR.m_oFogSeen, 0, 0, 0, 0, (uint16_t)l_iTw, (uint16_t)l_iTh, bgfx::copy(l_vTex.data(), (uint32_t)l_vTex.size()));
    l_oR.m_iFogW = l_iW;
    l_oR.m_iFogH = l_iH;
    l_oR.m_iFogVersion = l_iVersion;
}

std::shared_ptr<cGltfRenderer::sAnimTextureGpu> cGltfRenderer::f_UploadAnimTexture(std::shared_ptr<const gltf::sAnimTexture> l_spAnim) {
    sImpl& l_oR = *m_upImpl;
    if (!l_oR.m_bReady || !l_oR.m_bCrowdCaps || !l_spAnim || l_spAnim->m_iRows <= 0 || l_spAnim->m_iWidth <= 0) return nullptr;
    const uint32_t l_uMaxSize = bgfx::getCaps()->limits.maxTextureSize;
    if ((uint32_t)l_spAnim->m_iWidth > l_uMaxSize || (uint32_t)l_spAnim->m_iRows > l_uMaxSize) {
        std::fprintf(stderr, "[gltf] animation texture %dx%d is larger than this GPU allows (%u): bake at a lower fps\n", l_spAnim->m_iWidth,
                     l_spAnim->m_iRows, l_uMaxSize);
        return nullptr;
    }
    auto l_spGpu = std::make_shared<sAnimTextureGpu>();
    l_spGpu->m_spData = l_spAnim;
    l_spGpu->m_oTex = bgfx::createTexture2D((uint16_t)l_spAnim->m_iWidth, (uint16_t)l_spAnim->m_iRows, false, 1, bgfx::TextureFormat::RGBA32F,
                                     BGFX_SAMPLER_POINT | BGFX_SAMPLER_UVW_CLAMP, bgfx::copy(l_spAnim->m_vTexels.data(), (uint32_t)l_spAnim->f_Bytes()));
    if (!bgfx::isValid(l_spGpu->m_oTex)) return nullptr;
    l_spGpu->m_oMark.f_Set("(a crowd's animation)", toms::res::eMemoryPlace::Video, l_spAnim->f_Bytes());
    return l_spGpu;
}

}  // namespace toms::next
