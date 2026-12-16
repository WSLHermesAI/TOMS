// anim_skin.cpp -- sprites bent by bones and by a lattice (docs/engine/16_MESH_ANIMATION.md): rest transforms, automatic
// weights, the bent mesh of a frame, what a clip's skinned nodes keep from frame to frame.
#include "anim_draw_parts.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <unordered_map>

namespace toms::anim {

namespace {

void f_RestWalk(const sNode& l_oN, const glm::mat4& l_mat4Parent, std::vector<std::pair<const sNode*, glm::mat4>>& l_vOut) {
    const glm::mat4 l_mat4W = l_mat4Parent * f_Compose(l_oN.m_v3Pos, l_oN.m_v3Rot, l_oN.m_v3Scale);
    l_vOut.push_back({&l_oN, l_mat4W});
    for (const sNode& l_oC : l_oN.m_vChildren) f_RestWalk(l_oC, l_mat4W, l_vOut);
}
const glm::mat4* f_RestOf(const std::vector<std::pair<const sNode*, glm::mat4>>& l_vRest, const sNode* l_pN) {
    for (const auto& l_pairR : l_vRest) if (l_pairR.first == l_pN) return &l_pairR.second;
    return nullptr;
}
const std::pair<const sNode*, glm::mat4>* f_RestNamed(const std::vector<std::pair<const sNode*, glm::mat4>>& l_vRest, const std::string& l_strName) {
    for (const auto& l_pairR : l_vRest) if (l_pairR.first->m_strName == l_strName) return &l_pairR;
    return nullptr;
}
float f_SegmentDistance(const glm::vec2& l_v2P, const glm::vec2& l_v2A, const glm::vec2& l_v2B) {
    const glm::vec2 l_v2Ab = l_v2B - l_v2A;
    const float l_fLen2 = glm::dot(l_v2Ab, l_v2Ab);
    const float l_fT = l_fLen2 > 1e-9f ? std::clamp(glm::dot(l_v2P - l_v2A, l_v2Ab) / l_fLen2, 0.0f, 1.0f) : 0.0f;
    return glm::length(l_v2P - (l_v2A + l_fT * l_v2Ab));
}
}  // namespace

void f_RestWorlds(const sClip& l_oClip, std::vector<std::pair<const sNode*, glm::mat4>>& l_vOut) {
    l_vOut.clear();
    f_RestWalk(l_oClip.m_oRoot, glm::mat4(1.0f), l_vOut);
}

void f_AutoSkinWeights(const std::vector<float>& l_vRestVerts, const std::vector<glm::mat4>& l_vBoneRest,
                     const std::vector<glm::vec2>& l_vBoneEnd, std::vector<float>& l_vOut) {
    const size_t l_nVerts = l_vRestVerts.size() / 2, l_nBones = l_vBoneRest.size();
    l_vOut.assign(l_nVerts * 2 * g_iSkinInfluences, 0.0f);
    std::vector<std::pair<float, int>> l_vW(l_nBones);
    for (size_t l_nV = 0; l_nV < l_nVerts; l_nV++) {
        const glm::vec2 l_v2P(l_vRestVerts[2 * l_nV], l_vRestVerts[2 * l_nV + 1]);
        for (size_t l_nB = 0; l_nB < l_nBones; l_nB++) {
            const float l_fD = f_SegmentDistance(l_v2P, glm::vec2(l_vBoneRest[l_nB][3]), l_vBoneEnd[l_nB]);
            l_vW[l_nB] = {1.0f / (l_fD * l_fD + 1.0f), (int)l_nB};   // inverse square: the nearest bone leads, joints blend
        }
        std::sort(l_vW.begin(), l_vW.end(), [](const std::pair<float, int>& l_pairX, const std::pair<float, int>& l_pairY) {
            return l_pairX.first > l_pairY.first || (l_pairX.first == l_pairY.first && l_pairX.second < l_pairY.second);
        });
        const size_t l_nK = std::min<size_t>(l_nBones, g_iSkinInfluences);
        float l_fSum = 0;
        for (size_t l_nI = 0; l_nI < l_nK; l_nI++) l_fSum += l_vW[l_nI].first;
        for (size_t l_nI = 0; l_nI < l_nK; l_nI++) {
            l_vOut[l_nV * 2 * g_iSkinInfluences + 2 * l_nI] = (float)l_vW[l_nI].second;
            l_vOut[l_nV * 2 * g_iSkinInfluences + 2 * l_nI + 1] = l_fSum > 0 ? l_vW[l_nI].first / l_fSum : 0.0f;
        }
    }
}

namespace {
// A skinned pose's mesh bent for this frame, and how (what makeSkinnedMesh draws and skinView shows).
struct sBent {
    const toms::sAtlasRegion* m_pRegion = nullptr;
    uint16_t m_u16Texture = g_u16SpriteAtlasTexture;
    const toms::sSpriteMesh* m_pMesh = nullptr;
    toms::sSpriteMesh m_oOwn;              // a deformed sprite without a mesh file: a plain grid over it
    sSkinView m_oView;                     // placed vertices, weights, bones
    // what a SkinRig keeps (a skinned node): the mesh at rest in clip space, each bone's rest transform and pose (-1: none)
    std::vector<float> m_vRestV;
    std::vector<glm::mat4> m_vBoneRest;
    std::vector<int> m_vBonePose;
    std::vector<const sNode*> m_vBoneNode;
};

// A plain grid of cols x rows cells over a region's packed pixels (every cell, transparent or not), in original pixels.
toms::sSpriteMesh f_GridMesh(const toms::sAtlasRegion& l_oR, int l_iCols, int l_iRows) {
    toms::sSpriteMesh l_oM;
    for (int l_iY = 0; l_iY <= l_iRows; l_iY++)
        for (int l_iX = 0; l_iX <= l_iCols; l_iX++) {
            l_oM.m_vVertices.push_back((float)l_oR.m_iOffX + (float)l_oR.m_iW * l_iX / l_iCols);
            l_oM.m_vVertices.push_back((float)l_oR.m_iOffY + (float)l_oR.m_iH * l_iY / l_iRows);
        }
    for (int l_iY = 0; l_iY < l_iRows; l_iY++)
        for (int l_iX = 0; l_iX < l_iCols; l_iX++) {
            const uint16_t l_u16A = (uint16_t)(l_iY * (l_iCols + 1) + l_iX), l_u16B = (uint16_t)(l_u16A + 1), l_u16C = (uint16_t)(l_u16A + l_iCols + 2), l_u16D = (uint16_t)(l_u16A + l_iCols + 1);
            l_oM.m_vTriangles.insert(l_oM.m_vTriangles.end(), {l_u16A, l_u16B, l_u16C, l_u16A, l_u16C, l_u16D});
        }
    return l_oM;
}
}  // namespace

glm::vec2 f_LatticeOffset(const std::vector<glm::vec2>& l_vOffsets, int l_iCols, int l_iRows, float l_fX, float l_fY, float l_fOrigW, float l_fOrigH) {
    if (l_iCols < 2 || l_iRows < 2 || l_vOffsets.size() < (size_t)l_iCols * l_iRows || l_fOrigW <= 0 || l_fOrigH <= 0) return glm::vec2(0.0f);
    const float l_fU = std::clamp(l_fX / l_fOrigW, 0.0f, 1.0f) * (l_iCols - 1), l_fV = std::clamp(l_fY / l_fOrigH, 0.0f, 1.0f) * (l_iRows - 1);
    const int l_iC0 = std::min((int)l_fU, l_iCols - 2), l_iR0 = std::min((int)l_fV, l_iRows - 2);
    const float l_fFu = l_fU - l_iC0, l_fFv = l_fV - l_iR0;
    auto l_fnAt = [&](int l_iC, int l_iR) { return l_vOffsets[(size_t)l_iR * l_iCols + l_iC]; };
    return (l_fnAt(l_iC0, l_iR0) * (1 - l_fFu) + l_fnAt(l_iC0 + 1, l_iR0) * l_fFu) * (1 - l_fFv) + (l_fnAt(l_iC0, l_iR0 + 1) * (1 - l_fFu) + l_fnAt(l_iC0 + 1, l_iR0 + 1) * l_fFu) * l_fFv;
}

namespace {

// Automatic weights depend only on what they are made from -- the mesh at rest and the bones' rest segments -- so they
// are made once and kept by a hash of exactly that (an edit of the rest pose, another mesh: other weights). Without
// this, every skinned node made them again every frame.
const std::vector<float>& f_CachedAutoWeights(const std::vector<float>& l_vRestV, const std::vector<glm::mat4>& l_vBoneRest,
                                            const std::vector<glm::vec2>& l_vBoneEnd) {
    uint64_t l_u64H = 1469598103934665603ull;
    auto l_fnMix = [&](const void* l_pP, size_t l_nN) {
        const auto* l_pB = static_cast<const unsigned char*>(l_pP);
        for (size_t l_nI = 0; l_nI < l_nN; l_nI++) l_u64H = (l_u64H ^ l_pB[l_nI]) * 1099511628211ull;
    };
    l_fnMix(l_vRestV.data(), l_vRestV.size() * sizeof(float));
    for (const glm::mat4& l_mat4M : l_vBoneRest) l_fnMix(&l_mat4M[3][0], 2 * sizeof(float));
    l_fnMix(l_vBoneEnd.data(), l_vBoneEnd.size() * sizeof(glm::vec2));
    const size_t l_nN = l_vBoneRest.size();
    l_fnMix(&l_nN, sizeof l_nN);
    static thread_local std::unordered_map<uint64_t, std::vector<float>> l_mapCache;
    auto l_itIt = l_mapCache.find(l_u64H);
    if (l_itIt != l_mapCache.end()) return l_itIt->second;
    if (l_mapCache.size() > 512) l_mapCache.clear();   // an editor dragging bones at rest makes new ones: keep it bounded
    std::vector<float>& l_vW = l_mapCache[l_u64H];
    f_AutoSkinWeights(l_vRestV, l_vBoneRest, l_vBoneEnd, l_vW);
    return l_vW;
}

eSkinState f_Bend(const std::vector<sNodePose>& l_vPoses, size_t l_nI, const std::vector<std::pair<const sNode*, glm::mat4>>& l_vRest,
               const sAtlasSet& l_oAtlases, const glm::mat3& l_mat3Place, sBent& l_oOut) {
    const sNodePose& l_oP = l_vPoses[l_nI];
    if (!l_oP.m_pNode || !l_oP.m_pNode->f_UsesMesh()) return eSkinState::NotSkinned;
    const sNode& l_oN = *l_oP.m_pNode;
    const toms::sAtlasRegion* l_pR = l_oP.m_strSprite.empty() ? nullptr : l_oAtlases.f_Find(l_oP.m_strSprite, &l_oOut.m_u16Texture);
    if (!l_pR || l_pR->m_iW <= 0 || l_pR->m_iH <= 0) return eSkinState::NoSprite;
    if (l_pR->m_bRotated) return eSkinState::Rotated;   // meshes are cut from unrotated pixels: drawn as a quad
    const toms::sSpriteMesh* l_pMesh = l_oAtlases.f_FindMesh(l_oP.m_strSprite, l_oN);
    if ((!l_pMesh || l_pMesh->m_vTriangles.empty()) && !l_oN.f_Skinned()) {   // a deform only: a plain grid, twice the lattice
        l_oOut.m_oOwn = f_GridMesh(*l_pR, (l_oN.f_LatticeCols() - 1) * 2, (l_oN.f_LatticeRows() - 1) * 2);
        l_pMesh = &l_oOut.m_oOwn;
    }
    const glm::mat4* l_pNodeRest = f_RestOf(l_vRest, &l_oN);
    if (!l_pMesh || l_pMesh->m_vTriangles.empty() || (l_oN.f_Skinned() && !l_pNodeRest)) return eSkinState::NoMesh;
    l_oOut.m_pRegion = l_pR;
    l_oOut.m_pMesh = l_pMesh;
    sSkinView& l_oV = l_oOut.m_oView;
    auto l_fnPlaced = [&](const glm::vec2& l_v2C) { const glm::vec3 l_v3S = l_mat3Place * glm::vec3(l_v2C, 1.0f); return glm::vec2(l_v3S); };
    // Each vertex around the pivot, moved by the lattice (at the node's own time): the shape the rest works on.
    const glm::vec2 l_v2Pivot = l_oN.m_bHasPivot ? l_oN.m_v2Pivot : glm::vec2(l_pR->m_arrPivot[0], l_pR->m_arrPivot[1]);
    const uint32_t l_uVerts = l_pMesh->f_VertexCount();
    const std::vector<glm::vec2> l_vLattice = l_oN.f_Deformed() ? f_DeformAt(l_oN, l_oP.m_fTime) : std::vector<glm::vec2>();
    auto l_fnLocal = [&](uint32_t l_uK) {
        const float l_fX = l_pMesh->m_vVertices[2 * l_uK], l_fY = l_pMesh->m_vVertices[2 * l_uK + 1];
        glm::vec2 l_v2L(l_fX - l_v2Pivot.x * l_pR->m_iOrigW, l_fY - l_v2Pivot.y * l_pR->m_iOrigH);
        if (!l_vLattice.empty()) l_v2L += f_LatticeOffset(l_vLattice, l_oN.f_LatticeCols(), l_oN.f_LatticeRows(), l_fX, l_fY, (float)l_pR->m_iOrigW, (float)l_pR->m_iOrigH);
        return l_v2L;
    };
    if (!l_oN.f_Skinned()) {   // a deform only: the bent shape, carried by the node itself
        l_oV.m_vVertices.resize(l_uVerts);
        for (uint32_t l_uK = 0; l_uK < l_uVerts; l_uK++) l_oV.m_vVertices[l_uK] = l_fnPlaced(glm::vec2(l_oP.m_mat4World * glm::vec4(l_fnLocal(l_uK), 0, 1)));
        l_oV.m_vTriangles = l_pMesh->m_vTriangles;
        return eSkinState::Ok;
    }

    // The bones: rest transform, where they are now (a bone left out of the poses, e.g. by an editor's solo,
    // stays at rest), and the segment the automatic weights measure against. A bone name no node has is the
    // skinned node itself.
    const size_t l_nBones = l_oN.m_vSkinBones.size();
    std::vector<glm::mat4> l_vBoneRest(l_nBones), l_vBoneSkin(l_nBones);
    std::vector<glm::vec2> l_vBoneEnd(l_nBones);
    l_oV.m_vBones = l_oN.m_vSkinBones;
    l_oV.m_vBoneFound.assign(l_nBones, false);
    for (size_t l_nB = 0; l_nB < l_nBones; l_nB++) {
        const auto* l_pNamed = f_RestNamed(l_vRest, l_oN.m_vSkinBones[l_nB]);
        l_oV.m_vBoneFound[l_nB] = l_pNamed != nullptr;
        const sNode* l_pBn = l_pNamed ? l_pNamed->first : &l_oN;
        l_vBoneRest[l_nB] = l_pNamed ? l_pNamed->second : *l_pNodeRest;
        glm::mat4 l_mat4Now = l_vBoneRest[l_nB];
        int l_iAt = -1;
        for (size_t l_nQi = 0; l_nQi < l_vPoses.size(); l_nQi++)
            if (l_vPoses[l_nQi].m_pNode == l_pBn) { l_mat4Now = l_vPoses[l_nQi].m_mat4World; l_iAt = (int)l_nQi; break; }
        l_oOut.m_vBonePose.push_back(l_iAt);
        l_oOut.m_vBoneNode.push_back(l_pBn);
        l_vBoneSkin[l_nB] = std::fabs(glm::determinant(l_vBoneRest[l_nB])) > 1e-12f ? l_mat4Now * glm::inverse(l_vBoneRest[l_nB]) : glm::mat4(1.0f);
        // A bone reaches to its first child that is a bone; a last bone (a head, a hand) reaches on past its origin as
        // far as from its parent bone to it, so what lies beyond it follows it.
        l_vBoneEnd[l_nB] = glm::vec2(l_vBoneRest[l_nB][3]);
        bool l_bReaches = false;
        for (const sNode& l_oC : l_pBn->m_vChildren)
            if (std::find(l_oN.m_vSkinBones.begin(), l_oN.m_vSkinBones.end(), l_oC.m_strName) != l_oN.m_vSkinBones.end())
                if (const glm::mat4* l_pCr = f_RestOf(l_vRest, &l_oC)) { l_vBoneEnd[l_nB] = glm::vec2((*l_pCr)[3]); l_bReaches = true; break; }
        if (!l_bReaches)
            for (const auto& l_pairRr : l_vRest)
                if (std::find(l_oN.m_vSkinBones.begin(), l_oN.m_vSkinBones.end(), l_pairRr.first->m_strName) != l_oN.m_vSkinBones.end() &&
                    std::any_of(l_pairRr.first->m_vChildren.begin(), l_pairRr.first->m_vChildren.end(), [&](const sNode& l_oC) { return &l_oC == l_pBn; })) {
                    l_vBoneEnd[l_nB] = 2.0f * glm::vec2(l_vBoneRest[l_nB][3]) - glm::vec2(l_pairRr.second[3]);
                    break;
                }
        // The segment as it is now: carried by its own bone.
        l_oV.m_vBoneStart.push_back(l_fnPlaced(glm::vec2(l_vBoneSkin[l_nB] * glm::vec4(glm::vec2(l_vBoneRest[l_nB][3]), 0, 1))));
        l_oV.m_vBoneEnd.push_back(l_fnPlaced(glm::vec2(l_vBoneSkin[l_nB] * glm::vec4(l_vBoneEnd[l_nB], 0, 1))));
    }

    // The mesh at rest in clip space: its (deformed) vertices through the node's rest transform; the bones carry it.
    std::vector<float> l_vRestV((size_t)l_uVerts * 2);
    for (uint32_t l_uK = 0; l_uK < l_uVerts; l_uK++) {
        const glm::vec4 l_v4C = *l_pNodeRest * glm::vec4(l_fnLocal(l_uK), 0, 1);
        l_vRestV[2 * l_uK] = l_v4C.x;
        l_vRestV[2 * l_uK + 1] = l_v4C.y;
    }
    l_oOut.m_vBoneRest = l_vBoneRest;
    l_oV.m_bAutoWeights = l_oN.m_vSkinWeights.size() != (size_t)l_uVerts * 2 * g_iSkinInfluences;   // automatic, or painted for another mesh
    if (l_oV.m_bAutoWeights) l_oV.m_vWeights = f_CachedAutoWeights(l_vRestV, l_vBoneRest, l_vBoneEnd);
    else l_oV.m_vWeights = l_oN.m_vSkinWeights;

    l_oV.m_vVertices.resize(l_uVerts);
    for (uint32_t l_uK = 0; l_uK < l_uVerts; l_uK++) {
        const glm::vec4 l_v4RestPos(l_vRestV[2 * l_uK], l_vRestV[2 * l_uK + 1], 0, 1);
        glm::vec4 l_v4Acc(0.0f);
        float l_fSum = 0;
        for (int l_iJ = 0; l_iJ < g_iSkinInfluences; l_iJ++) {
            const float l_fW = l_oV.m_vWeights[(size_t)l_uK * 2 * g_iSkinInfluences + 2 * l_iJ + 1];
            const int l_iB = (int)l_oV.m_vWeights[(size_t)l_uK * 2 * g_iSkinInfluences + 2 * l_iJ];
            if (l_fW == 0.0f || l_iB < 0 || l_iB >= (int)l_nBones) continue;
            l_v4Acc += l_fW * (l_vBoneSkin[(size_t)l_iB] * l_v4RestPos);
            l_fSum += l_fW;
        }
        l_v4Acc = l_fSum > 0 ? l_v4Acc / l_fSum : l_v4RestPos;
        l_oV.m_vVertices[l_uK] = l_fnPlaced(glm::vec2(l_v4Acc));
    }
    l_oV.m_vTriangles = l_pMesh->m_vTriangles;
    l_oOut.m_vRestV = std::move(l_vRestV);
    return eSkinState::Ok;
}
}  // namespace

struct sSkinRigCache {
    struct sRig {
        std::string m_strSprite;                       // the sprite it was made for (sprite keys switch meshes)
        const toms::sSpriteMesh* m_pMesh = nullptr;
        uint16_t m_u16Texture = g_u16SpriteAtlasTexture;
        std::vector<float> m_vRestV, m_vUv, m_vWeights;    // per vertex: at rest (clip space), texture, kSkinInfluences pairs
        std::vector<int> m_vBonePose;                // per bone: its pose, -1 = stays at rest
        std::vector<const sNode*> m_vBoneNode;
        std::vector<glm::mat4> m_vRestInv;           // per bone: its rest transform inverted (identity when degenerate)
    };
    std::unordered_map<const sNode*, std::vector<sRig>> m_mapRigs;
};

// The shared caches, by clip and atlas set, held weakly: the players keep them alive. fresh: a new one replaces the
// shared one (the atlases were reloaded under the same AtlasSet; players still on the old one keep it until they ask
// again).
std::shared_ptr<sSkinRigCache> f_SharedRigs(const sClip* l_pClip, const sAtlasSet* l_pAtlases, bool l_bFresh) {
    static std::map<std::pair<const sClip*, const sAtlasSet*>, std::weak_ptr<sSkinRigCache>> l_mapShared;
    static int l_iCalls = 0;
    if (++l_iCalls % 256 == 0)   // now and then: forget the ones nobody plays any more
        for (auto l_itIt = l_mapShared.begin(); l_itIt != l_mapShared.end();) l_itIt = l_itIt->second.expired() ? l_mapShared.erase(l_itIt) : std::next(l_itIt);
    std::weak_ptr<sSkinRigCache>& l_wpSlot = l_mapShared[{l_pClip, l_pAtlases}];
    std::shared_ptr<sSkinRigCache> l_spC = l_bFresh ? nullptr : l_wpSlot.lock();
    if (!l_spC) {
        l_spC = std::make_shared<sSkinRigCache>();
        l_wpSlot = l_spC;
    }
    return l_spC;
}

bool f_MakeSkinnedMesh(const std::vector<sNodePose>& l_vPoses, size_t l_nI, const std::vector<std::pair<const sNode*, glm::mat4>>& l_vRest,
                     const sAtlasSet& l_oAtlases, const glm::mat3& l_mat3Place, const glm::vec4& l_v4T, sDrawList& l_oOut, sSkinRigCache* l_pRigs) {
    const sNodePose& l_oP = l_vPoses[l_nI];
    if (!l_oP.m_bVisible || l_oP.m_v4Color.a <= 0.0f) return false;
    // A skinned node without a lattice, its rig made: only its bones are new this frame.
    const bool l_bCachable = l_pRigs && l_oP.m_pNode->f_Skinned() && !l_oP.m_pNode->f_Deformed();
    if (l_bCachable) {
        for (const sSkinRigCache::sRig& l_oG : l_pRigs->m_mapRigs[l_oP.m_pNode]) {
            if (l_oG.m_strSprite != l_oP.m_strSprite) continue;
            const size_t l_nBones = l_oG.m_vBonePose.size();
            glm::mat4 l_arrSkin[16];
            for (size_t l_nB = 0; l_nB < l_nBones && l_nB < 16; l_nB++) {
                const int l_iAt = l_oG.m_vBonePose[l_nB];
                l_arrSkin[l_nB] = l_iAt >= 0 && (size_t)l_iAt < l_vPoses.size() && l_vPoses[(size_t)l_iAt].m_pNode == l_oG.m_vBoneNode[l_nB] ? l_vPoses[(size_t)l_iAt].m_mat4World * l_oG.m_vRestInv[l_nB]
                                                                                                          : glm::mat4(1.0f);
            }
            sDrawList::sMeshItem l_oItem;
            l_oItem.m_uFirstVertex = (uint32_t)l_oOut.m_vVertices.size();
            l_oItem.m_uVertexCount = l_oG.m_pMesh->f_VertexCount();
            l_oItem.m_uFirstIndex = (uint32_t)l_oOut.m_vIndices.size();
            l_oItem.m_uIndexCount = (uint32_t)l_oG.m_pMesh->m_vTriangles.size();
            for (uint32_t l_uV = 0; l_uV < l_oItem.m_uVertexCount; l_uV++) {
                const glm::vec4 l_v4RestPos(l_oG.m_vRestV[2 * l_uV], l_oG.m_vRestV[2 * l_uV + 1], 0, 1);
                glm::vec4 l_v4Acc(0.0f);
                float l_fSum = 0;
                for (int l_iJ = 0; l_iJ < g_iSkinInfluences; l_iJ++) {
                    const float l_fW = l_oG.m_vWeights[(size_t)l_uV * 2 * g_iSkinInfluences + 2 * l_iJ + 1];
                    const int l_iB = (int)l_oG.m_vWeights[(size_t)l_uV * 2 * g_iSkinInfluences + 2 * l_iJ];
                    if (l_fW == 0.0f || l_iB < 0 || l_iB >= (int)l_nBones || l_iB >= 16) continue;
                    l_v4Acc += l_fW * (l_arrSkin[l_iB] * l_v4RestPos);
                    l_fSum += l_fW;
                }
                l_v4Acc = l_fSum > 0 ? l_v4Acc / l_fSum : l_v4RestPos;
                const glm::vec3 l_v3S = l_mat3Place * glm::vec3(l_v4Acc.x, l_v4Acc.y, 1.0f);
                l_oOut.m_vVertices.push_back({l_v3S.x, l_v3S.y, l_oG.m_vUv[2 * l_uV], l_oG.m_vUv[2 * l_uV + 1]});
            }
            l_oOut.m_vIndices.insert(l_oOut.m_vIndices.end(), l_oG.m_pMesh->m_vTriangles.begin(), l_oG.m_pMesh->m_vTriangles.end());
            const glm::vec4 l_v4Col = l_oP.m_v4Color * l_v4T;
            l_oItem.m_arrTint[0] = l_v4Col.r; l_oItem.m_arrTint[1] = l_v4Col.g; l_oItem.m_arrTint[2] = l_v4Col.b; l_oItem.m_arrTint[3] = l_v4Col.a;
            l_oItem.m_bAdditive = l_oP.m_pNode->m_eBlend == eBlend::Add;
            l_oItem.m_u16Texture = l_oG.m_u16Texture;
            l_oOut.m_vOrder.push_back({sDrawList::MeshItemKind, (uint32_t)l_oOut.m_vMeshes.size()});
            l_oOut.m_vMeshes.push_back(l_oItem);
            return true;
        }
    }
    sBent l_oB;
    if (f_Bend(l_vPoses, l_nI, l_vRest, l_oAtlases, l_mat3Place, l_oB) != eSkinState::Ok) return false;
    const toms::sAtlasRegion* l_pR = l_oB.m_pRegion;
    const toms::sSpriteMesh* l_pMesh = l_oB.m_pMesh;
    sDrawList::sMeshItem l_oItem;
    l_oItem.m_uFirstVertex = (uint32_t)l_oOut.m_vVertices.size();
    l_oItem.m_uVertexCount = l_pMesh->f_VertexCount();
    l_oItem.m_uFirstIndex = (uint32_t)l_oOut.m_vIndices.size();
    l_oItem.m_uIndexCount = (uint32_t)l_pMesh->m_vTriangles.size();
    // The UVs stay inside the region: a mesh cut from another packing or art style (the game's sprite atlas follows the
    // chosen style, a clip file has one mesh file) must not sample the neighbouring sprites.
    const float l_fDu = (l_pR->m_arrUv[2] - l_pR->m_arrUv[0]) / l_pR->m_iW, l_fDv = (l_pR->m_arrUv[3] - l_pR->m_arrUv[1]) / l_pR->m_iH;
    sSkinRigCache::sRig* l_pRig = nullptr;
    if (l_bCachable && l_oB.m_vBoneRest.size() <= 16) {   // keep what the next frames need
        l_pRigs->m_mapRigs[l_oP.m_pNode].push_back(sSkinRigCache::sRig());
        l_pRig = &l_pRigs->m_mapRigs[l_oP.m_pNode].back();
        l_pRig->m_strSprite = l_oP.m_strSprite;
        l_pRig->m_pMesh = l_pMesh;
        l_pRig->m_u16Texture = l_oB.m_u16Texture;
        l_pRig->m_vRestV = l_oB.m_vRestV;
        l_pRig->m_vWeights = l_oB.m_oView.m_vWeights;
        l_pRig->m_vBonePose = l_oB.m_vBonePose;
        l_pRig->m_vBoneNode = l_oB.m_vBoneNode;
        for (const glm::mat4& l_mat4M : l_oB.m_vBoneRest)
            l_pRig->m_vRestInv.push_back(std::fabs(glm::determinant(l_mat4M)) > 1e-12f ? glm::inverse(l_mat4M) : glm::mat4(1.0f));
    }
    for (uint32_t l_uV = 0; l_uV < l_oItem.m_uVertexCount; l_uV++) {
        const float l_fPx = std::clamp(l_pMesh->m_vVertices[2 * l_uV] - l_pR->m_iOffX, 0.0f, (float)l_pR->m_iW);
        const float l_fPy = std::clamp(l_pMesh->m_vVertices[2 * l_uV + 1] - l_pR->m_iOffY, 0.0f, (float)l_pR->m_iH);
        l_oOut.m_vVertices.push_back({l_oB.m_oView.m_vVertices[l_uV].x, l_oB.m_oView.m_vVertices[l_uV].y, l_pR->m_arrUv[0] + l_fPx * l_fDu, l_pR->m_arrUv[1] + l_fPy * l_fDv});
        if (l_pRig) { l_pRig->m_vUv.push_back(l_pR->m_arrUv[0] + l_fPx * l_fDu); l_pRig->m_vUv.push_back(l_pR->m_arrUv[1] + l_fPy * l_fDv); }
    }
    l_oOut.m_vIndices.insert(l_oOut.m_vIndices.end(), l_pMesh->m_vTriangles.begin(), l_pMesh->m_vTriangles.end());
    const glm::vec4 l_v4Col = l_oP.m_v4Color * l_v4T;
    l_oItem.m_arrTint[0] = l_v4Col.r; l_oItem.m_arrTint[1] = l_v4Col.g; l_oItem.m_arrTint[2] = l_v4Col.b; l_oItem.m_arrTint[3] = l_v4Col.a;
    l_oItem.m_bAdditive = l_oP.m_pNode->m_eBlend == eBlend::Add;
    l_oItem.m_u16Texture = l_oB.m_u16Texture;
    l_oOut.m_vOrder.push_back({sDrawList::MeshItemKind, (uint32_t)l_oOut.m_vMeshes.size()});
    l_oOut.m_vMeshes.push_back(l_oItem);
    return true;
}

eSkinState f_SkinView(const sClip& l_oClip, const std::vector<sNodePose>& l_vPoses, size_t l_nI, const sAtlasSet& l_oAtlases,
                   const glm::mat3& l_mat3Place, sSkinView* l_pOut) {
    if (l_nI >= l_vPoses.size()) return eSkinState::NotSkinned;
    std::vector<std::pair<const sNode*, glm::mat4>> l_vRest;
    f_RestWorlds(l_oClip, l_vRest);
    sBent l_oB;
    const eSkinState l_eS = f_Bend(l_vPoses, l_nI, l_vRest, l_oAtlases, l_mat3Place, l_oB);
    if (l_pOut) *l_pOut = l_eS == eSkinState::Ok ? std::move(l_oB.m_oView) : sSkinView();
    return l_eS;
}

namespace {
void f_FindMissingMeshes(const sNode& l_oN, const std::string& l_strParent, const sAtlasSet& l_oAtlases, std::vector<sMissingMesh>& l_vOut) {
    const std::string l_strPath = l_strParent.empty() ? l_oN.m_strName : l_strParent + "/" + l_oN.m_strName;
    if (l_oN.f_Skinned()) {
        std::vector<std::string> l_vSprites;
        if (!l_oN.m_strSprite.empty()) l_vSprites.push_back(l_oN.m_strSprite);
        for (const auto& l_oK : l_oN.m_vSpriteKeys)
            if (!l_oK.m_oV.empty()) l_vSprites.push_back(l_oK.m_oV);
        std::sort(l_vSprites.begin(), l_vSprites.end());
        l_vSprites.erase(std::unique(l_vSprites.begin(), l_vSprites.end()), l_vSprites.end());
        for (const std::string& l_strS : l_vSprites) {
            if (!l_oAtlases.f_Find(l_strS)) continue;
            const toms::sSpriteMesh* l_pM = l_oAtlases.f_FindMesh(l_strS, l_oN);
            if (!l_pM || l_pM->m_vTriangles.empty()) l_vOut.push_back({l_strPath, l_strS});
        }
    }
    for (const sNode& l_oC : l_oN.m_vChildren) f_FindMissingMeshes(l_oC, l_strPath, l_oAtlases, l_vOut);
}
}  // namespace

std::vector<sMissingMesh> f_SkinnedWithoutMesh(const sClip& l_oClip, const sAtlasSet& l_oAtlases) {
    std::vector<sMissingMesh> l_vOut;
    f_FindMissingMeshes(l_oClip.m_oRoot, std::string(), l_oAtlases, l_vOut);
    return l_vOut;
}

// ---- the lattice --------------------------------------------------------------------------------

bool f_LatticeView(const std::vector<sNodePose>& l_vPoses, size_t l_nI, const sAtlasSet& l_oAtlases, const glm::mat3& l_mat3Place, sLatticeView& l_oOut) {
    if (l_nI >= l_vPoses.size() || !l_vPoses[l_nI].m_pNode || l_vPoses[l_nI].m_strSprite.empty()) return false;
    const sNodePose& l_oP = l_vPoses[l_nI];
    const sNode& l_oN = *l_oP.m_pNode;
    const toms::sAtlasRegion* l_pR = l_oAtlases.f_Find(l_oP.m_strSprite);
    if (!l_pR || l_pR->m_iOrigW <= 0 || l_pR->m_iOrigH <= 0) return false;
    l_oOut.m_iCols = l_oN.f_LatticeCols();
    l_oOut.m_iRows = l_oN.f_LatticeRows();
    const glm::vec2 l_v2Pivot = l_oN.m_bHasPivot ? l_oN.m_v2Pivot : glm::vec2(l_pR->m_arrPivot[0], l_pR->m_arrPivot[1]);
    // sprite pixels -> placed: around the pivot, through the node's world transform, placed
    glm::mat3 l_mat3ToLocal(1.0f);
    l_mat3ToLocal[2] = glm::vec3(-l_v2Pivot.x * l_pR->m_iOrigW, -l_v2Pivot.y * l_pR->m_iOrigH, 1.0f);
    l_oOut.m_mat3SpriteToPlaced = l_mat3Place * f_Flatten(l_oP.m_mat4World) * l_mat3ToLocal;
    const std::vector<glm::vec2> l_vOffsets = f_DeformAt(l_oN, l_oP.m_fTime);
    l_oOut.m_vRest.clear();
    l_oOut.m_vPoints.clear();
    for (int l_iRow = 0; l_iRow < l_oOut.m_iRows; l_iRow++)
        for (int l_iCol = 0; l_iCol < l_oOut.m_iCols; l_iCol++) {
            const glm::vec2 l_v2At((float)l_pR->m_iOrigW * l_iCol / (l_oOut.m_iCols - 1), (float)l_pR->m_iOrigH * l_iRow / (l_oOut.m_iRows - 1));
            l_oOut.m_vRest.push_back(l_v2At);
            l_oOut.m_vPoints.push_back(glm::vec2(l_oOut.m_mat3SpriteToPlaced * glm::vec3(l_v2At + l_vOffsets[(size_t)l_iRow * l_oOut.m_iCols + l_iCol], 1.0f)));
        }
    l_oOut.m_vOffsets = l_vOffsets;
    return true;
}

}  // namespace toms::anim
