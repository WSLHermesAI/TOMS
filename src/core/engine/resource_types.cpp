// resource_types.cpp -- see resource_types.h.
#include "resource_types.h"

#include "render_iface.h"
#include "vfs.h"

#include "image_decode.h"


#include <cstdio>
#include <cstring>
#include <future>

namespace toms::res {

// ---- TextureRes --------------------------------------------------------------------------------------------------

void cTextureRes::f_ReleaseGpu() {
    if (m_spLink && m_spLink->m_pRen && m_u16Tex != g_u16SpriteAtlasTexture) m_spLink->m_pRen->f_ReleaseTexture(m_u16Tex);
    m_u16Tex = g_u16SpriteAtlasTexture;
}

namespace {
struct sPictureRead {   // a picture's file, unpacked (on any thread) unless it is one the GPU takes as it is
    std::string m_strBytes;
    std::vector<uint8_t> m_vPixels;
    int m_iW = 0, m_iH = 0;
    bool m_bRead = false;
};
sPictureRead f_ReadPicture(const std::string& l_strPath) {
    sPictureRead l_oR;
    if (!(l_oR.m_bRead = toms::f_VfsReadAll(l_strPath, l_oR.m_strBytes))) return l_oR;
    if (unsigned char* l_pPx = toms::f_DecodeImageRgba(l_oR.m_strBytes.data(), l_oR.m_strBytes.size(), &l_oR.m_iW, &l_oR.m_iH)) {   // PNG, WebP
        l_oR.m_vPixels.assign(l_pPx, l_pPx + (size_t)l_oR.m_iW * l_oR.m_iH * 4);
        toms::f_ImageFree(l_pPx);
    }
    return l_oR;
}
using PictureComing = std::future<sPictureRead>;
}  // namespace

void cTextureRes::f_ReadAhead(cResourceManager& l_oRm, const std::string& l_strName) {
#if !defined(__EMSCRIPTEN__) || defined(__EMSCRIPTEN_PTHREADS__)
    const std::string l_strPath = l_oRm.f_Resolve(l_strName);
    if (l_oRm.f_Find<cTextureRes>(l_strName) || !toms::f_VfsExists(l_strPath)) return;   // here already, or not yet (the web's downloads)
    l_oRm.f_ParkAhead(l_strPath, std::make_shared<PictureComing>(std::async(std::launch::async, &f_ReadPicture, l_strPath)));
#else
    (void)l_oRm; (void)l_strName;
#endif
}

bool cTextureRes::f_Load(cResourceManager& l_oRm, std::string& l_strError) {
    const std::shared_ptr<void> l_spAhead = l_oRm.f_TakeAhead(f_Path());   // read ahead: at most the rest of it is waited for
    sPictureRead l_oRead;
    if (l_spAhead) l_oRead = std::static_pointer_cast<PictureComing>(l_spAhead)->get();
    else l_oRead.m_bRead = toms::f_VfsReadAll(f_Path(), l_oRead.m_strBytes);
    if (!l_oRead.m_bRead) { l_strError = "cannot read"; return false; }
    std::string& l_strPng = l_oRead.m_strBytes;
    // An atlas page as ASTC (docs/engine/32 §6): unpacked, then handed to the GPU as it is.
    static const unsigned char l_arrKtx[4] = {0xAB, 'K', 'T', 'X'};
    if (toms::f_IsPackedTexture(l_strPng.data(), l_strPng.size())) {
        std::string l_strKtx;
        if (!toms::f_UnpackTexture(l_strPng.data(), l_strPng.size(), l_strKtx, &l_strError)) return false;
        l_strPng.swap(l_strKtx);
    }
    if (l_strPng.size() > 4 && std::memcmp(l_strPng.data(), l_arrKtx, 4) == 0) {
        cIRenderer* l_pRen = l_oRm.f_Renderer();
        if (!l_pRen) { l_strError = "a GPU texture file needs the renderer"; return false; }
        uint32_t l_uW = 0, l_uH = 0;
        const uint16_t l_u16Tex = l_pRen->f_LoadTextureFile(l_strPng, l_uW, l_uH);
        if (l_u16Tex == g_u16SpriteAtlasTexture) { l_strError = "the GPU cannot use this texture format"; return false; }
        f_ReleaseGpu();
        m_spLink = l_oRm.f_GpuLink();
        m_u16Tex = l_u16Tex;
        m_iW = (int)l_uW;
        m_iH = (int)l_uH;
        m_nBytes = l_strPng.size();
        return true;
    }
    int l_iW = l_oRead.m_iW, l_iH = l_oRead.m_iH;
    if (l_oRead.m_vPixels.empty())
        if (unsigned char* l_pPx = toms::f_DecodeImageRgba(l_strPng.data(), l_strPng.size(), &l_iW, &l_iH)) {   // PNG, WebP
            l_oRead.m_vPixels.assign(l_pPx, l_pPx + (size_t)l_iW * l_iH * 4);
            toms::f_ImageFree(l_pPx);
        }
    if (l_oRead.m_vPixels.empty()) { l_strError = "cannot decode the image"; return false; }
    uint16_t l_u16Tex = g_u16SpriteAtlasTexture;
    if (cIRenderer* l_pRen = l_oRm.f_Renderer()) l_u16Tex = l_pRen->f_LoadTexture(l_oRead.m_vPixels, (uint32_t)l_iW, (uint32_t)l_iH);
    f_ReleaseGpu();   // a reload: the old texture goes once the new one is up
    m_spLink = l_oRm.f_GpuLink();
    m_u16Tex = l_u16Tex;
    m_iW = l_iW;
    m_iH = l_iH;
    m_nBytes = (size_t)l_iW * l_iH * 4;
    return true;
}

// ---- AtlasRes ----------------------------------------------------------------------------------------------------

bool f_ReadMeshFile(const std::string& l_strPath, toms::sSpriteMeshFile& l_oOut, std::string& l_strError) {
    l_oOut = toms::sSpriteMeshFile();
    std::string l_strText;
    if (!toms::f_VfsExists(l_strPath) || !toms::f_VfsReadAll(l_strPath, l_strText)) return true;
    const std::string l_strDir = cResourceManager::f_DirOf(l_strPath);
    auto l_fnReadBuffer = [&](const std::string& l_strUri, std::string& l_strBytes) { return toms::f_VfsReadAll(cResourceManager::f_Join(l_strDir, l_strUri), l_strBytes); };
    if (toms::f_ParseSpriteMeshes(l_strText, l_fnReadBuffer, l_oOut, &l_strError)) return true;
    l_strError = l_strPath + ": " + l_strError;
    return false;
}

int cAtlasRes::f_ContentVersion() const {
    int l_iV = f_Version();
    for (const auto& l_spP : m_vPages) l_iV += l_spP->f_Version();
    return l_iV;
}

void cAtlasRes::f_ReadAhead(cResourceManager& l_oRm, const std::string& l_strName) {
    std::string l_strText;
    toms::sAtlasFile l_oAtlas;
    const std::string l_strPath = l_oRm.f_Resolve(l_strName);
    if (l_oRm.f_Find<cAtlasRes>(l_strName) || !toms::f_VfsReadAll(l_strPath, l_strText) || !toms::f_ParseAtlas(l_strText, l_oAtlas)) return;
    for (const toms::sAtlasPage& l_oPg : l_oAtlas.m_vPages) cTextureRes::f_ReadAhead(l_oRm, cResourceManager::f_DirOf(l_strPath) + l_oPg.m_strFile);
}

bool cAtlasRes::f_Load(cResourceManager& l_oRm, std::string& l_strError) {
    std::string l_strText;
    if (!toms::f_VfsReadAll(f_Path(), l_strText)) { l_strError = "cannot read"; return false; }
    toms::sAtlasFile l_oAtlas;
    if (!toms::f_ParseAtlas(l_strText, l_oAtlas, &l_strError)) return false;
    const std::string l_strDir = cResourceManager::f_DirOf(f_Path());
    std::vector<std::shared_ptr<cTextureRes>> l_vPages;
    std::vector<uint16_t> l_vPageTex;
    for (toms::sAtlasPage& l_oPg : l_oAtlas.m_vPages) {
        std::shared_ptr<cTextureRes> l_spT = l_oRm.f_Get<cTextureRes>(l_strDir + l_oPg.m_strFile);
        if (l_spT->f_Ok()) { l_oPg.m_iW = l_spT->f_Width(); l_oPg.m_iH = l_spT->f_Height(); }   // the image wins; UVs follow it
        if (cIRenderer* l_pRen = l_oRm.f_Renderer(); l_pRen && l_oPg.m_strFilter.rfind("Linear", 0) == 0) l_pRen->f_SetTextureFilter(l_spT->f_Texture(), true);
        l_vPageTex.push_back(l_spT->f_Texture());
        l_vPages.push_back(std::move(l_spT));
    }
    l_oAtlas.f_ComputeUVs();
    toms::sSpriteMeshFile l_oMeshes;   // its meshes (docs/engine/16_MESH_ANIMATION.md): skinned and deformed nodes bend them
    std::string l_strMeshError;
    if (!f_ReadMeshFile(toms::f_SpriteMeshPath(f_Path()), l_oMeshes, l_strMeshError)) std::fprintf(stderr, "[res] %s\n", l_strMeshError.c_str());
    m_oMeshes = std::move(l_oMeshes);
    m_oAtlas = std::move(l_oAtlas);
    m_vPages = std::move(l_vPages);
    m_vPageTex = std::move(l_vPageTex);
    m_nBytes = m_oAtlas.m_vRegions.size() * sizeof(toms::sAtlasRegion);
    return true;
}

// ---- AtlasList ---------------------------------------------------------------------------------------------------

void cAtlasList::f_Resolve(cResourceManager& l_oRm, const std::string& l_strFile, const std::vector<toms::anim::sAtlasRef>& l_vRefs) {
    std::vector<sItem> l_vItems;
    const std::string l_strDir = cResourceManager::f_DirOf(l_strFile);
    for (const toms::anim::sAtlasRef& l_oRef : l_vRefs) {
        std::shared_ptr<cAtlasRes> l_spA = l_oRm.f_Get<cAtlasRes>(cResourceManager::f_Join(l_strDir, l_oRef.m_strPath));
        if (l_spA->f_Ok()) l_vItems.push_back({l_oRef.m_strId, std::move(l_spA)});
    }
    if (l_vRefs.empty())
        if (std::shared_ptr<cAtlasRes> l_spGame = l_oRm.f_Find<cAtlasRes>(cResourceManager::m_pszSpriteAtlas)) l_vItems.push_back({std::string(), std::move(l_spGame)});
    m_vItems = std::move(l_vItems);
    m_iBuiltAt = -1;
}

int cAtlasList::f_ContentVersion() const {
    int l_iV = 0;
    for (const sItem& l_oI : m_vItems) l_iV += l_oI.m_spAtlas->f_ContentVersion() + 1;   // +1: a list of atlases at version 0 is not "unbuilt"
    return l_iV;
}

const toms::anim::sAtlasSet& cAtlasList::f_Set() const {
    const int l_iV = f_ContentVersion();
    if (l_iV != m_iBuiltAt) {
        m_oSet = toms::anim::sAtlasSet();
        for (const sItem& l_oI : m_vItems) {
            m_oSet.f_Add(l_oI.m_spAtlas->f_Atlas(), l_oI.m_strId, l_oI.m_spAtlas->f_PageTextures());
            if (!l_oI.m_spAtlas->f_Meshes().m_mapMeshes.empty()) m_oSet.m_vEntries.back().m_pMeshes = &l_oI.m_spAtlas->f_Meshes();
        }
        m_iBuiltAt = l_iV;
    }
    return m_oSet;
}

// ---- AnimRes / ParticleRes ---------------------------------------------------------------------------------------

bool cAnimRes::f_Load(cResourceManager& l_oRm, std::string& l_strError) {
    std::string l_strText;
    if (!toms::f_VfsReadAll(f_Path(), l_strText)) { l_strError = "cannot read"; return false; }
    toms::anim::sAnimFile l_oF;
    if (!toms::anim::f_ParseAnim(l_strText, l_oF, &l_strError)) return false;
    m_oFile = std::move(l_oF);
    m_oAtlases.f_Resolve(l_oRm, f_Path(), m_oFile.m_vAtlases);
    // A skinned sprite without a mesh still draws, as a flat quad: say so (docs/engine/16_MESH_ANIMATION.md).
    for (const toms::anim::sClip& l_oC : m_oFile.m_vClips)
        for (const toms::anim::sMissingMesh& l_oM : toms::anim::f_SkinnedWithoutMesh(l_oC, m_oAtlases.f_Set()))
            std::fprintf(stderr, "[res] %s: clip '%s', node %s: the skinned sprite '%s' has no mesh, so it is drawn unbent "
                                 "(open and save the clip in the anim editor, or anim_editor --headless meshes)\n",
                         f_Path().c_str(), l_oC.m_strName.c_str(), l_oM.m_strNode.c_str(), l_oM.m_strSprite.c_str());
    m_nBytes = l_strText.size();   // about what the parsed clips take
    return true;
}

namespace {
struct sParticlesRead {   // a particle file, read and parsed (on any thread)
    bool m_bOk = false;
    std::string m_strError;
    size_t m_nBytes = 0;
    toms::fx::sParticleFile m_oFile;
};
sParticlesRead f_ReadParticles(const std::string& l_strPath) {
    sParticlesRead l_oR;
    std::string l_strText;
    if (!toms::f_VfsReadAll(l_strPath, l_strText)) { l_oR.m_strError = "cannot read"; return l_oR; }
    l_oR.m_bOk = toms::fx::f_ParseParticles(l_strText, l_oR.m_oFile, &l_oR.m_strError);
    l_oR.m_nBytes = l_strText.size();
    return l_oR;
}
using ParticlesComing = std::future<sParticlesRead>;
}  // namespace

void cParticleRes::f_ReadAhead(cResourceManager& l_oRm, const std::string& l_strName) {
#if !defined(__EMSCRIPTEN__) || defined(__EMSCRIPTEN_PTHREADS__)
    const std::string l_strPath = l_oRm.f_Resolve(l_strName);
    if (l_oRm.f_Find<cParticleRes>(l_strName) || !toms::f_VfsExists(l_strPath)) return;   // here already, or not yet (the web's downloads)
    l_oRm.f_ParkAhead(l_strPath, std::make_shared<ParticlesComing>(std::async(std::launch::async, &f_ReadParticles, l_strPath)));
#else
    (void)l_oRm; (void)l_strName;
#endif
}

bool cParticleRes::f_Load(cResourceManager& l_oRm, std::string& l_strError) {
    const std::shared_ptr<void> l_spAhead = l_oRm.f_TakeAhead(f_Path());   // read ahead: at most the rest of it is waited for
    sParticlesRead l_oRead = l_spAhead ? std::static_pointer_cast<ParticlesComing>(l_spAhead)->get() : f_ReadParticles(f_Path());
    if (!l_oRead.m_bOk) { l_strError = l_oRead.m_strError; return false; }
    toms::fx::sParticleFile l_oF = std::move(l_oRead.m_oFile);
    cAtlasList l_oAtlases;
    l_oAtlases.f_Resolve(l_oRm, f_Path(), l_oF.m_vAtlases);
    m_oFile = std::move(l_oF);
    m_oAtlases = std::move(l_oAtlases);
    m_nBytes = l_oRead.m_nBytes;
    return true;
}

// ---- FontRes / JsonRes -------------------------------------------------------------------------------------------

bool cFontRes::f_Load(cResourceManager& l_oRm, std::string& l_strError) {
    std::string l_strText;
    if (!toms::f_VfsReadAll(f_Path(), l_strText)) { l_strError = "cannot read"; return false; }
    ::cBitmapFont l_oFont;
    if (!l_oFont.f_Parse(l_strText, &l_strError)) return false;
    if (l_oFont.m_vPages.empty() || l_oFont.m_vPages[0].empty()) { l_strError = "no page file"; return false; }
    std::shared_ptr<cTextureRes> l_spPage = l_oRm.f_Get<cTextureRes>(cResourceManager::f_DirOf(f_Path()) + l_oFont.m_vPages[0]);
    if (!l_spPage->f_Ok()) { l_strError = "cannot load its page " + l_spPage->f_Path(); return false; }
    if (l_oFont.m_iScaleW <= 0 || l_oFont.m_iScaleH <= 0) { l_oFont.m_iScaleW = l_spPage->f_Width(); l_oFont.m_iScaleH = l_spPage->f_Height(); }
    m_oFont = std::move(l_oFont);
    m_spPage = std::move(l_spPage);
    m_nBytes = m_oFont.m_vGlyphs.size() * sizeof(sBitmapGlyph);
    return true;
}

bool cJsonRes::f_Load(cResourceManager& l_oRm, std::string& l_strError) {
    (void)l_oRm;
    std::string l_strText;
    if (!toms::f_VfsReadAll(f_Path(), l_strText)) { l_strError = "cannot read"; return false; }
    nlohmann::json l_jJ = nlohmann::json::parse(l_strText, nullptr, false);
    if (l_jJ.is_discarded()) { l_strError = "not valid JSON"; return false; }
    m_jJson = std::move(l_jJ);
    m_nBytes = l_strText.size();
    return true;
}

}  // namespace toms::res

// ---- ResourceManager::preload (here: it needs the types) ---------------------------------------------------------

namespace toms::res {

int cResourceManager::f_Preload() {
    int l_iFailed = 0;
    for (const std::string& l_strK : f_Keys()) {
        const sManifestEntry& l_oE = m_mapManifest.at(l_strK);
        if (!l_oE.m_bPreload) continue;
        bool l_bOk = false;
        if (l_oE.m_strType == "texture") l_bOk = f_Get<cTextureRes>(l_strK)->f_Ok();
        else if (l_oE.m_strType == "atlas") l_bOk = f_Get<cAtlasRes>(l_strK)->f_Ok();
        else if (l_oE.m_strType == "anim") l_bOk = f_Get<cAnimRes>(l_strK)->f_Ok();
        else if (l_oE.m_strType == "particle") l_bOk = f_Get<cParticleRes>(l_strK)->f_Ok();
        else if (l_oE.m_strType == "font") l_bOk = f_Get<cFontRes>(l_strK)->f_Ok();
        else if (l_oE.m_strType == "json") l_bOk = f_Get<cJsonRes>(l_strK)->f_Ok();
        else if (m_fnOnMissing) m_fnOnMissing(l_strK, f_Resolve(l_strK), "unknown type '" + l_oE.m_strType + "'");
        if (!l_bOk) l_iFailed++;
    }
    return l_iFailed;
}

}  // namespace toms::res
