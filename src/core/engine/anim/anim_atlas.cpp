// anim_atlas.cpp -- a clip's sprites: found in the atlases, and the sprite meshes its nodes need. See anim_player.h.
#include "anim_player.h"

#include <algorithm>
#include <map>

namespace toms::anim {

glm::mat3 f_Placement(float l_fX, float l_fY, float l_fScale, float l_fRotationDegrees) {
    return f_Flatten(f_Compose({l_fX, l_fY, 0}, {0, 0, l_fRotationDegrees}, {l_fScale, l_fScale, 1}));
}

const toms::sAtlasRegion* sAtlasSet::f_Find(const std::string& l_strRef, uint16_t* l_pTexture, int* l_pEntry) const {
    sSpriteRef l_oS = f_ParseSpriteRef(l_strRef);
    // An atlas id this set does not have (e.g. the game draws a clip with only its own atlas): look
    // the name up by order instead. The editor's check reports such references.
    if (!l_oS.m_strAtlas.empty() &&
        std::none_of(m_vEntries.begin(), m_vEntries.end(), [&](const sEntry& l_oE) { return l_oE.m_strId == l_oS.m_strAtlas; }))
        l_oS.m_strAtlas.clear();
    for (size_t l_nI = 0; l_nI < m_vEntries.size(); l_nI++) {
        const sEntry& l_oE = m_vEntries[l_nI];
        if (!l_oE.m_pAtlas || (!l_oS.m_strAtlas.empty() && l_oE.m_strId != l_oS.m_strAtlas)) continue;
        const toms::sAtlasRegion* l_pR = l_oE.m_pAtlas->f_Find(l_oS.m_strName);
        if (!l_pR) {
            if (!l_oS.m_strAtlas.empty()) return nullptr;   // the named atlas does not have it: no fallback
            continue;
        }
        if (l_pEntry) *l_pEntry = (int)l_nI;
        if (l_pTexture) {
            const bool l_bOwn = l_pR->m_iPage >= 0 && l_pR->m_iPage < (int)l_oE.m_vPageTextures.size();
            *l_pTexture = l_bOwn ? l_oE.m_vPageTextures[(size_t)l_pR->m_iPage] : g_u16SpriteAtlasTexture;
        }
        return l_pR;
    }
    return nullptr;
}

std::string f_MeshKey(const std::string& l_strSprite, int l_iCols, int l_iRows) {
    return l_iCols > 0 && l_iRows > 0 ? l_strSprite + "@" + std::to_string(l_iCols) + "x" + std::to_string(l_iRows) : l_strSprite;
}

std::string sAtlasSet::f_MeshKeyFor(const std::string& l_strRef, const sNode& l_oNode, int* l_pEntry) const {
    int l_iE = -1;
    const toms::sAtlasRegion* l_pR = f_Find(l_strRef, nullptr, &l_iE);
    if (l_pEntry) *l_pEntry = l_iE;
    if (!l_pR || l_iE < 0) return std::string();
    return l_oNode.f_HasMeshGrid() ? f_MeshKey(l_pR->m_strName, l_oNode.m_arrMeshGrid[0], l_oNode.m_arrMeshGrid[1]) : f_MeshKey(l_pR->m_strName);
}

const toms::sSpriteMesh* sAtlasSet::f_FindMesh(const std::string& l_strRef, const sNode& l_oNode) const {
    int l_iEntry = -1;
    const std::string l_strKey = f_MeshKeyFor(l_strRef, l_oNode, &l_iEntry);
    if (l_strKey.empty() || !m_vEntries[(size_t)l_iEntry].m_pMeshes) return nullptr;
    return m_vEntries[(size_t)l_iEntry].m_pMeshes->f_Find(l_strKey);
}

namespace {
void f_CollectNeeds(const sNode& l_oN, const sAtlasSet& l_oAtlases, std::map<std::string, sMeshNeed>& l_mapOut) {
    if (l_oN.f_UsesMesh()) {
        std::vector<std::string> l_vSprites;
        if (!l_oN.m_strSprite.empty()) l_vSprites.push_back(l_oN.m_strSprite);
        for (const auto& l_oK : l_oN.m_vSpriteKeys)
            if (!l_oK.m_oV.empty()) l_vSprites.push_back(l_oK.m_oV);
        for (const std::string& l_strS : l_vSprites) {
            sMeshNeed l_oNeed;
            l_oNeed.m_pRegion = l_oAtlases.f_Find(l_strS, nullptr, &l_oNeed.m_iEntry);
            if (!l_oNeed.m_pRegion || l_oNeed.m_iEntry < 0) continue;
            if (l_oN.f_HasMeshGrid()) { l_oNeed.m_iCols = l_oN.m_arrMeshGrid[0]; l_oNeed.m_iRows = l_oN.m_arrMeshGrid[1]; }
            l_oNeed.m_strKey = l_oAtlases.f_MeshKeyFor(l_strS, l_oN);
            char l_pszAt[16];
            std::snprintf(l_pszAt, sizeof l_pszAt, "%04d|", l_oNeed.m_iEntry);   // by atlas, then key
            l_mapOut.emplace(l_pszAt + l_oNeed.m_strKey, l_oNeed);
        }
    }
    for (const sNode& l_oC : l_oN.m_vChildren) f_CollectNeeds(l_oC, l_oAtlases, l_mapOut);
}
std::vector<sMeshNeed> f_Sorted(std::map<std::string, sMeshNeed>& l_mapM) {
    std::vector<sMeshNeed> l_vV;
    for (auto& l_pairKv : l_mapM) l_vV.push_back(l_pairKv.second);
    return l_vV;
}
}  // namespace

std::vector<sMeshNeed> f_MeshesNeeded(const sClip& l_oClip, const sAtlasSet& l_oAtlases) {
    std::map<std::string, sMeshNeed> l_mapM;
    f_CollectNeeds(l_oClip.m_oRoot, l_oAtlases, l_mapM);
    return f_Sorted(l_mapM);
}

toms::sSpriteMesh f_CutMesh(const sMeshNeed& l_oNeed, const uint8_t* l_pRgba, int l_iStride) {
    const toms::sAtlasRegion* l_pR = l_oNeed.m_pRegion;
    if (!l_pR || !l_pRgba || l_pR->m_bRotated || l_pR->m_bChild || l_pR->m_iW <= 0 || l_pR->m_iH <= 0) return toms::sSpriteMesh();
    if (l_oNeed.m_iCols > 0 && l_oNeed.m_iRows > 0)
        return toms::f_MeshFromAlphaGrid(l_pRgba, l_iStride, l_pR->m_iW, l_pR->m_iH, l_pR->m_iOffX, l_pR->m_iOffY, l_oNeed.m_iCols, l_oNeed.m_iRows);
    return toms::f_MeshFromAlpha(l_pRgba, l_iStride, l_pR->m_iW, l_pR->m_iH, l_pR->m_iOffX, l_pR->m_iOffY, g_iMeshCell);
}

std::vector<sMeshNeed> f_MeshesNeeded(const sAnimFile& l_oFile, const sAtlasSet& l_oAtlases) {
    std::map<std::string, sMeshNeed> l_mapM;
    for (const sClip& l_oC : l_oFile.m_vClips) f_CollectNeeds(l_oC.m_oRoot, l_oAtlases, l_mapM);
    return f_Sorted(l_mapM);
}

}  // namespace toms::anim
