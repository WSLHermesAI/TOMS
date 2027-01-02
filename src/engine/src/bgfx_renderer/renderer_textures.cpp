// renderer_textures.cpp -- cBgfxRenderer's textures: the sprite atlas, loaded pictures, an editor's changing one, filters.
#include "bgfx_renderer.h"
#include "color_space.h"   // TOMS_GAMMA_SPACE: web and Android blend in gamma space
#include "shared_textures.h"

#include <bgfx/bgfx.h>

#include <algorithm>
#include <cstdio>

namespace toms::next {

void cBgfxRenderer::f_DestroyTexture(uint16_t& l_u16Handle) {
    if (l_u16Handle != m_u16Invalid) { bgfx::destroy(bgfx::TextureHandle{l_u16Handle}); l_u16Handle = m_u16Invalid; }
}

uint16_t cBgfxRenderer::f_CreateAtlas(const std::vector<uint8_t>& l_vPx, uint32_t l_uW, uint32_t l_uH) {
    if (l_uW == 0 || l_uH == 0 || l_vPx.size() < (size_t)l_uW * l_uH * 4) return m_u16Invalid;
    const uint32_t l_uMaxSize = bgfx::getCaps()->limits.maxTextureSize;
    if (l_uW > l_uMaxSize || l_uH > l_uMaxSize) {
        std::fprintf(stderr, "[toms] atlas %ux%u exceeds the GPU limit %u -- not uploaded\n", l_uW, l_uH, l_uMaxSize);
        return m_u16Invalid;
    }
#if TOMS_GAMMA_SPACE
    // No sRGB backbuffer (the web, Android: color_space.h), so sampling sRGB textures would darken everything. Same
    // as the old WebGL renderer: plain RGBA8, blending in gamma space.
    const uint64_t l_u64Flags = BGFX_SAMPLER_POINT | BGFX_SAMPLER_UVW_CLAMP;
#else
    const uint64_t l_u64Flags = BGFX_TEXTURE_SRGB | BGFX_SAMPLER_POINT | BGFX_SAMPLER_UVW_CLAMP;
#endif
    return bgfx::createTexture2D((uint16_t)l_uW, (uint16_t)l_uH, false, 1, bgfx::TextureFormat::RGBA8, l_u64Flags,
                                 bgfx::copy(l_vPx.data(), (uint32_t)((size_t)l_uW * l_uH * 4))).idx;
}

void cBgfxRenderer::f_LoadSprites(const std::vector<std::vector<uint8_t>>& l_vLayers, uint32_t l_uSw, uint32_t l_uSh) {
    uint32_t l_uAw = 0, l_uAh = 0;
    std::vector<uint8_t> l_vAtlas;
    if (!f_PackAtlas(l_vLayers, l_uSw, l_uSh, 9, l_vAtlas, l_uAw, l_uAh)) {
        std::fprintf(stderr, "[toms] loadSprites: bad layers\n");
        return;
    }
    f_WithdrawAllTextures();   // the runtime grid is no file the UI could ask for
    f_DestroyTexture(m_u16SpriteTex);
    m_u16SpriteTex = f_CreateAtlas(l_vAtlas, l_uAw, l_uAh);
}

void cBgfxRenderer::f_LoadSpriteAtlas(const std::vector<uint8_t>& l_vRgba, uint32_t l_uW, uint32_t l_uH, const std::string& l_strFile) {
    f_WithdrawAllTextures();   // before the old texture goes: the UI must not draw with it again
    f_DestroyTexture(m_u16SpriteTex);
    m_u16SpriteTex = f_CreateAtlas(l_vRgba, l_uW, l_uH);
    m_oSpriteMark.f_Set(l_strFile.empty() ? std::string("(the sprites)") : l_strFile, toms::res::eMemoryPlace::Video, (size_t)l_uW * l_uH * 4);
    if (m_u16SpriteTex != m_u16Invalid && !l_strFile.empty())   // the UI's icons come from the same file (shared_textures.h)
        f_LendTexture(l_strFile, sSharedTexture{m_u16SpriteTex, (int)l_uW, (int)l_uH, true});
}

uint16_t cBgfxRenderer::f_LoadTexture(const std::vector<uint8_t>& l_vRgba, uint32_t l_uW, uint32_t l_uH) {
    const uint16_t l_u16T = f_CreateAtlas(l_vRgba, l_uW, l_uH);   // same sampling as the sprite atlas
    if (l_u16T == m_u16Invalid) return g_u16SpriteAtlasTexture;
    m_vExtraTex.push_back(l_u16T);
    return l_u16T;
}

uint16_t cBgfxRenderer::f_LoadTextureFile(const std::string& l_strBytes, uint32_t& l_uW, uint32_t& l_uH) {
    l_uW = l_uH = 0;
#if TOMS_GAMMA_SPACE
    const uint64_t l_u64Flags = BGFX_SAMPLER_POINT | BGFX_SAMPLER_UVW_CLAMP;   // as f_CreateAtlas
#else
    const uint64_t l_u64Flags = BGFX_TEXTURE_SRGB | BGFX_SAMPLER_POINT | BGFX_SAMPLER_UVW_CLAMP;
#endif
    if (l_strBytes.empty()) return g_u16SpriteAtlasTexture;
    bgfx::TextureInfo l_oInfo;   // bgfx reads the KTX container (bimg) and uploads its blocks as they are
    const bgfx::TextureHandle l_oT = bgfx::createTexture(bgfx::copy(l_strBytes.data(), (uint32_t)l_strBytes.size()), l_u64Flags, 0, &l_oInfo);
    if (!bgfx::isValid(l_oT)) return g_u16SpriteAtlasTexture;
    l_uW = l_oInfo.width;
    l_uH = l_oInfo.height;
    m_vExtraTex.push_back(l_oT.idx);
    return l_oT.idx;
}

bool cBgfxRenderer::f_SupportsTextureFormat(const std::string& l_strFormat, bool l_bAllowEmulated) const {
    bgfx::TextureFormat::Enum l_eF = bgfx::TextureFormat::Count;
    if (l_strFormat == "astc6x6") l_eF = bgfx::TextureFormat::ASTC6x6;
    else if (l_strFormat == "astc8x8") l_eF = bgfx::TextureFormat::ASTC8x8;
    if (l_eF == bgfx::TextureFormat::Count) return false;
    const bgfx::Caps* l_pCaps = bgfx::getCaps();   // the GPU itself (not bgfx's CPU emulation, which would gain nothing)
    const uint32_t l_uWant = BGFX_CAPS_FORMAT_TEXTURE_2D | (l_bAllowEmulated ? BGFX_CAPS_FORMAT_TEXTURE_2D_EMULATED : 0u);
    return l_pCaps && (l_pCaps->formats[l_eF] & l_uWant) != 0;
}

uint16_t cBgfxRenderer::f_CreateDynamicTexture(uint32_t l_uW, uint32_t l_uH) {
    if (l_uW == 0 || l_uH == 0) return g_u16SpriteAtlasTexture;
#if TOMS_GAMMA_SPACE
    const uint64_t l_u64Flags = BGFX_SAMPLER_POINT | BGFX_SAMPLER_UVW_CLAMP;
#else
    const uint64_t l_u64Flags = BGFX_TEXTURE_SRGB | BGFX_SAMPLER_POINT | BGFX_SAMPLER_UVW_CLAMP;
#endif
    // No initial pixels: an updatable texture (updateTexture).
    const uint16_t l_u16T = bgfx::createTexture2D((uint16_t)l_uW, (uint16_t)l_uH, false, 1, bgfx::TextureFormat::RGBA8, l_u64Flags, nullptr).idx;
    if (l_u16T == m_u16Invalid) return g_u16SpriteAtlasTexture;
    m_vExtraTex.push_back(l_u16T);
    return l_u16T;
}

void cBgfxRenderer::f_UpdateTexture(uint16_t l_u16Texture, const uint8_t* l_pRgba, uint32_t l_uW, uint32_t l_uH) {
    if (l_u16Texture == m_u16Invalid || l_u16Texture == g_u16SpriteAtlasTexture || !l_pRgba) return;
    bgfx::updateTexture2D(bgfx::TextureHandle{l_u16Texture}, 0, 0, 0, 0, (uint16_t)l_uW, (uint16_t)l_uH, bgfx::copy(l_pRgba, l_uW * l_uH * 4));
}

void cBgfxRenderer::f_ReleaseTexture(uint16_t l_u16Texture) {
    auto l_itIt = std::find(m_vExtraTex.begin(), m_vExtraTex.end(), l_u16Texture);
    if (l_itIt == m_vExtraTex.end()) return;   // not ours (or the sprite atlas): nothing to free
    m_vLinearTex.erase(std::remove(m_vLinearTex.begin(), m_vLinearTex.end(), l_u16Texture), m_vLinearTex.end());
    f_DestroyTexture(*l_itIt);
    m_vExtraTex.erase(l_itIt);
}

void cBgfxRenderer::f_SetTextureFilter(uint16_t l_u16Texture, bool l_bLinear) {
    if (l_u16Texture == m_u16Invalid) return;
    m_vLinearTex.erase(std::remove(m_vLinearTex.begin(), m_vLinearTex.end(), l_u16Texture), m_vLinearTex.end());
    if (l_bLinear) m_vLinearTex.push_back(l_u16Texture);
}

void cBgfxRenderer::f_BindTexture(uint16_t l_u16Texture) {
    if (l_u16Texture == m_u16Invalid) return;
    // A linear texture: this draw's sampler flags replace the texture's point sampling (sRGB belongs to the texture).
    const bool l_bLinear = std::find(m_vLinearTex.begin(), m_vLinearTex.end(), l_u16Texture) != m_vLinearTex.end();
    bgfx::setTexture(0, bgfx::UniformHandle{m_u16Sampler}, bgfx::TextureHandle{l_u16Texture}, l_bLinear ? BGFX_SAMPLER_UVW_CLAMP : UINT32_MAX);
}

}  // namespace toms::next
