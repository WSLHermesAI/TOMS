// anim_effects.cpp -- a clip's draws with its nodes' effects: layers and afterimages (docs/engine/18_NODE_EFFECTS.md).
#include "anim_draw_parts.h"

#include <algorithm>
#include <cmath>

namespace toms::anim {

sEffectWalk::sEffectWalk(const sClip& l_oC, const std::vector<sNodePose>& l_vP, bool l_bEffects) : m_oClip(l_oC), m_vPoses(l_vP) {
    if (!l_bEffects) return;
    for (size_t l_nI = 0; l_nI < l_vP.size(); l_nI++) {
        const sNodePose& l_oQ = l_vP[l_nI];
        if (!l_oQ.m_pNode || !l_oQ.m_bVisible || l_oQ.m_v4Color.a <= 0.0f) continue;   // hidden: so is its subtree
        if (l_oQ.m_pNode->f_HasFx() || (l_oQ.m_pNode->f_HasTrail() && f_TrailAt(*l_oQ.m_pNode, l_oQ.m_fTime) > 0.0f)) m_vNodes.push_back(l_nI);
    }
    std::stable_sort(m_vNodes.begin(), m_vNodes.end(), [&](size_t l_nA, size_t l_nB) {
        return l_vP[l_nA].m_uFirst != l_vP[l_nB].m_uFirst ? l_vP[l_nA].m_uFirst < l_vP[l_nB].m_uFirst : l_vP[l_nA].m_iDepth < l_vP[l_nB].m_iDepth;
    });
    m_bAny = !m_vNodes.empty();
}

void sEffectWalk::f_Before(size_t l_nJ, const sAtlasSet& l_oAtlases, const std::vector<std::pair<const sNode*, glm::mat4>>& l_vRest,
                           const glm::mat3& l_mat3Place, const glm::vec4& l_v4T, sDrawList& l_oOut) {
    for (; m_nNext < m_vNodes.size() && m_vPoses[m_vNodes[m_nNext]].m_uFirst == l_nJ; m_nNext++) {
        const size_t l_nI = m_vNodes[m_nNext];
        const sNode& l_oN = *m_vPoses[l_nI].m_pNode;
        if (l_oN.f_HasTrail()) f_AppendTrail(m_oClip, m_vPoses, l_nI, l_oAtlases, l_vRest, l_mat3Place, l_v4T, l_oOut);   // behind it, outside its layer
        sLayerEffect l_oFx;
        if (l_oN.f_HasFx() && f_NodeLayerEffect(m_oClip, m_vPoses, l_nI, l_mat3Place, l_oFx)) {
            l_oOut.f_BeginLayer(l_oFx);
            m_vOpen.push_back(m_vPoses[l_nI].m_uEnd);
        }
    }
}

void sEffectWalk::f_After(size_t l_nJ, sDrawList& l_oOut) {
    while (!m_vOpen.empty() && m_vOpen.back() <= l_nJ + 1) {
        l_oOut.f_EndLayer();
        m_vOpen.pop_back();
    }
}

namespace {

float f_PlacementScale(const glm::mat3& l_mat3M) { return std::sqrt(std::fabs(l_mat3M[0][0] * l_mat3M[1][1] - l_mat3M[1][0] * l_mat3M[0][1])); }

}  // namespace

bool f_NodeLayerEffect(const sClip& l_oClip, const std::vector<sNodePose>& l_vPoses, size_t l_nI, const glm::mat3& l_mat3Place, sLayerEffect& l_oOut) {
    if (l_nI >= l_vPoses.size() || !l_vPoses[l_nI].m_pNode || !l_vPoses[l_nI].m_pNode->f_HasFx()) return false;
    const sNodePose& l_oP = l_vPoses[l_nI];
    if (!l_oP.m_bVisible || l_oP.m_v4Color.a <= 0.0f) return false;
    const sNode& l_oN = *l_oP.m_pNode;
    const glm::vec4 l_v4V = f_FxParamsAt(l_oN, l_oP.m_fTime);
    const float l_fScale = f_PlacementScale(l_mat3Place);
    l_oOut = sLayerEffect();
    for (int l_iK = 0; l_iK < 4; l_iK++) l_oOut.m_arrColor[l_iK] = l_oN.m_oFx.m_v4Color[l_iK];
    switch (l_oN.m_oFx.m_eShader) {
    case eFxShader::None: return false;
    case eFxShader::Group: l_oOut.m_eKind = sLayerEffect::None; break;
    case eFxShader::MotionBlur: {
        l_oOut.m_eKind = sLayerEffect::MotionBlur;
        glm::vec2 l_v2D(l_mat3Place * glm::vec3(l_v4V.x, l_v4V.y, 0.0f));   // a vector: the placement's turn and scale, not its move
        if (l_v4V.z > 0.0f) {   // + its own movement over the last 1/30 s
            static thread_local std::vector<sNodePose> l_vWas;   // reused: no allocation a frame
            f_Evaluate(l_oClip, std::max(0.0f, l_oP.m_fClipTime - 1.0f / 30.0f), l_vWas);
            if (l_nI < l_vWas.size() && l_vWas[l_nI].m_pNode == l_oP.m_pNode) {
                const glm::vec2 l_v2A(l_mat3Place * f_Flatten(l_vWas[l_nI].m_mat4World) * glm::vec3(0, 0, 1)), l_v2B(l_mat3Place * f_Flatten(l_oP.m_mat4World) * glm::vec3(0, 0, 1));
                l_v2D += l_v4V.z * (l_v2B - l_v2A);
            }
        }
        if (glm::length(l_v2D) < 0.5f) return false;   // nothing to smear: drawn as it is
        l_oOut.m_arrParams[0] = l_v2D.x;
        l_oOut.m_arrParams[1] = l_v2D.y;
        break;
    }
    case eFxShader::Glow:
        l_oOut.m_eKind = sLayerEffect::Glow;
        l_oOut.m_arrParams[0] = l_v4V.x;
        l_oOut.m_arrParams[1] = l_v4V.y * l_fScale;
        l_oOut.m_arrParams[2] = l_v4V.z;
        l_oOut.m_arrParams[3] = l_v4V.w;
        break;
    case eFxShader::Flash:
        if (l_v4V.x <= 0.0f) return false;
        l_oOut.m_eKind = sLayerEffect::Flash;
        l_oOut.m_arrParams[0] = l_v4V.x;
        break;
    case eFxShader::Outline:
        if (l_v4V.x <= 0.0f || l_oN.m_oFx.m_v4Color.a <= 0.0f) return false;
        l_oOut.m_eKind = sLayerEffect::Outline;
        l_oOut.m_arrParams[0] = l_v4V.x * l_fScale;
        l_oOut.m_arrParams[1] = l_v4V.y;
        break;
    }
    return true;
}

void f_AppendTrail(const sClip& l_oClip, const std::vector<sNodePose>& l_vPoses, size_t l_nI, const sAtlasSet& l_oAtlases,
                 const std::vector<std::pair<const sNode*, glm::mat4>>& l_vRest, const glm::mat3& l_mat3Place, const glm::vec4& l_v4T,
                 sDrawList& l_oOut) {
    if (l_nI >= l_vPoses.size() || !l_vPoses[l_nI].m_pNode) return;
    const sNodePose& l_oP = l_vPoses[l_nI];
    const sNodeTrail& l_oTr = l_oP.m_pNode->m_oTrail;
    const float l_fStrength = f_TrailAt(*l_oP.m_pNode, l_oP.m_fTime);
    if (l_oTr.m_iCount <= 0 || l_oTr.m_fGap <= 0.0f || l_fStrength <= 0.0f) return;
    static thread_local std::vector<sNodePose> l_vGhost;   // reused for every afterimage: no allocation a frame
    for (int l_iK = std::min(l_oTr.m_iCount, g_iMaxTrail); l_iK >= 1; l_iK--) {   // the oldest first: the newer ones over it
        const float l_fWhen = l_oP.m_fClipTime - (float)l_iK * l_oTr.m_fGap;
        if (l_fWhen < 0.0f) continue;
        f_Evaluate(l_oClip, l_fWhen, l_vGhost);
        if (l_nI >= l_vGhost.size() || l_vGhost[l_nI].m_pNode != l_oP.m_pNode) continue;
        const float l_fFade = (float)(l_oTr.m_iCount - l_iK + 1) / (float)l_oTr.m_iCount;
        const glm::vec4 l_v4Tint = l_v4T * glm::vec4(l_oTr.m_v4Color.r, l_oTr.m_v4Color.g, l_oTr.m_v4Color.b, l_oTr.m_v4Color.a * l_fStrength * l_fFade);
        for (uint32_t l_uG = l_vGhost[l_nI].m_uFirst; l_uG < l_vGhost[l_nI].m_uEnd && l_uG < l_vGhost.size(); l_uG++) {
            const size_t l_nQuads = l_oOut.m_vQuads.size(), l_nMeshes = l_oOut.m_vMeshes.size();
            if (!(l_vGhost[l_uG].m_pNode && l_vGhost[l_uG].m_pNode->f_UsesMesh() && f_MakeSkinnedMesh(l_vGhost, l_uG, l_vRest, l_oAtlases, l_mat3Place, l_v4Tint, l_oOut))) {
                sQuad l_oQ;
                if (f_MakeQuad(l_vGhost[l_uG], l_oAtlases, l_mat3Place, l_v4Tint, l_oQ)) l_oOut.f_AddQuad(l_oQ);
            }
            if (l_oTr.m_bAdditive) {
                for (size_t l_n2 = l_nQuads; l_n2 < l_oOut.m_vQuads.size(); l_n2++) l_oOut.m_vQuads[l_n2].m_bAdditive = true;
                for (size_t l_n2 = l_nMeshes; l_n2 < l_oOut.m_vMeshes.size(); l_n2++) l_oOut.m_vMeshes[l_n2].m_bAdditive = true;
            }
        }
    }
}

namespace {

void f_DrawPose(const sClip& l_oClip, const std::vector<sNodePose>& l_vPoses, size_t l_nI, const sAtlasSet& l_oAtlases, const glm::mat3& l_mat3Place,
              const glm::vec4& l_v4T, std::vector<std::pair<const sNode*, glm::mat4>>& l_vRest, bool& l_bRestMade, sDrawList& l_oOut,
              std::vector<std::string>* l_pMissing) {
    sQuad l_oQ;
    {
        const sNodePose& l_oP = l_vPoses[l_nI];
        if (l_oP.m_pNode && l_oP.m_pNode->f_UsesMesh()) {
            if (!l_bRestMade) { f_RestWorlds(l_oClip, l_vRest); l_bRestMade = true; }
            if (f_MakeSkinnedMesh(l_vPoses, l_nI, l_vRest, l_oAtlases, l_mat3Place, l_v4T, l_oOut)) return;
        }
        const toms::sAtlasRegion* l_pR = nullptr;
        if (f_MakeQuad(l_oP, l_oAtlases, l_mat3Place, l_v4T, l_oQ, &l_pR)) {
            l_oOut.f_AddQuad(l_oQ);
        } else if (!l_pR && l_pMissing && l_oP.m_bVisible && !l_oP.m_strSprite.empty() && l_oP.m_v4Color.a > 0.0f &&
                   std::find(l_pMissing->begin(), l_pMissing->end(), l_oP.m_strSprite) == l_pMissing->end()) {
            l_pMissing->push_back(l_oP.m_strSprite);
        }
    }
}

}  // namespace

void f_AppendDraws(const sClip& l_oClip, const std::vector<sNodePose>& l_vPoses, const sAtlasSet& l_oAtlases, const glm::mat3& l_mat3Place,
                 const float l_arrTint[4], sDrawList& l_oOut, std::vector<std::string>* l_pMissing) {
    const glm::vec4 l_v4T = l_arrTint ? glm::vec4(l_arrTint[0], l_arrTint[1], l_arrTint[2], l_arrTint[3]) : glm::vec4(1.0f);
    std::vector<std::pair<const sNode*, glm::mat4>> l_vRest;
    bool l_bRestMade = false;
    sEffectWalk l_oFx(l_oClip, l_vPoses, f_HasEffects(l_oClip));
    for (size_t l_nI = 0; l_nI < l_vPoses.size(); l_nI++) {
        if (l_oFx.m_bAny) {
            if (!l_bRestMade) { f_RestWorlds(l_oClip, l_vRest); l_bRestMade = true; }
            l_oFx.f_Before(l_nI, l_oAtlases, l_vRest, l_mat3Place, l_v4T, l_oOut);
        }
        f_DrawPose(l_oClip, l_vPoses, l_nI, l_oAtlases, l_mat3Place, l_v4T, l_vRest, l_bRestMade, l_oOut, l_pMissing);
        if (l_oFx.m_bAny) l_oFx.f_After(l_nI, l_oOut);
    }
}

bool f_MakeQuad(const sNodePose& l_oP, const sAtlasSet& l_oAtlases, const glm::mat3& l_mat3Place, const glm::vec4& l_v4T, sQuad& l_oQ,
              const toms::sAtlasRegion** l_pRegion) {
    if (l_pRegion) *l_pRegion = nullptr;
    if (!l_oP.m_bVisible || l_oP.m_strSprite.empty() || l_oP.m_v4Color.a <= 0.0f) return false;
    uint16_t l_u16Texture = g_u16SpriteAtlasTexture;
    const toms::sAtlasRegion* l_pR = l_oAtlases.f_Find(l_oP.m_strSprite, &l_u16Texture);
    if (l_pRegion) *l_pRegion = l_pR;
    if (!l_pR) return false;
    // The packed (trimmed) pixels, placed inside the original image, relative to the pivot.
    const glm::vec2 l_v2Pivot = l_oP.m_pNode->m_bHasPivot ? l_oP.m_pNode->m_v2Pivot : glm::vec2(l_pR->m_arrPivot[0], l_pR->m_arrPivot[1]);
    const float l_fX0 = l_pR->m_iOffX - l_v2Pivot.x * l_pR->m_iOrigW, l_fY0 = l_pR->m_iOffY - l_v2Pivot.y * l_pR->m_iOrigH;
    const float l_fX1 = l_fX0 + l_pR->m_iW, l_fY1 = l_fY0 + l_pR->m_iH;
    const glm::mat3 l_mat3M = l_mat3Place * f_Flatten(l_oP.m_mat4World);   // the orthographic screen camera
    const glm::vec3 l_arrC[4] = {l_mat3M * glm::vec3(l_fX0, l_fY0, 1), l_mat3M * glm::vec3(l_fX1, l_fY0, 1), l_mat3M * glm::vec3(l_fX1, l_fY1, 1),
                            l_mat3M * glm::vec3(l_fX0, l_fY1, 1)};
    l_oQ = sQuad();
    l_oQ.m_bHasCorners = true;
    float l_fMinX = l_arrC[0].x, l_fMinY = l_arrC[0].y, l_fMaxX = l_arrC[0].x, l_fMaxY = l_arrC[0].y;
    for (int l_iI = 0; l_iI < 4; l_iI++) {
        l_oQ.m_arrCorners[l_iI * 2] = l_arrC[l_iI].x;
        l_oQ.m_arrCorners[l_iI * 2 + 1] = l_arrC[l_iI].y;
        l_fMinX = std::min(l_fMinX, l_arrC[l_iI].x); l_fMaxX = std::max(l_fMaxX, l_arrC[l_iI].x);
        l_fMinY = std::min(l_fMinY, l_arrC[l_iI].y); l_fMaxY = std::max(l_fMaxY, l_arrC[l_iI].y);
    }
    l_oQ.m_arrRect[0] = l_fMinX; l_oQ.m_arrRect[1] = l_fMinY; l_oQ.m_arrRect[2] = l_fMaxX - l_fMinX; l_oQ.m_arrRect[3] = l_fMaxY - l_fMinY;   // bounds
    std::copy(l_pR->m_arrUv, l_pR->m_arrUv + 4, l_oQ.m_arrUv);
    const glm::vec4 l_v4Col = l_oP.m_v4Color * l_v4T;
    l_oQ.m_arrTint[0] = l_v4Col.r; l_oQ.m_arrTint[1] = l_v4Col.g; l_oQ.m_arrTint[2] = l_v4Col.b; l_oQ.m_arrTint[3] = l_v4Col.a;
    l_oQ.m_bAdditive = l_oP.m_pNode->m_eBlend == eBlend::Add;
    l_oQ.m_u16Texture = l_u16Texture;
    return true;
}

void f_AppendQuads(const std::vector<sNodePose>& l_vPoses, const sAtlasSet& l_oAtlases, const glm::mat3& l_mat3Place,
                 const float l_arrTint[4], std::vector<sQuad>& l_vOut, std::vector<std::string>* l_pMissing) {
    const glm::vec4 l_v4T = l_arrTint ? glm::vec4(l_arrTint[0], l_arrTint[1], l_arrTint[2], l_arrTint[3]) : glm::vec4(1.0f);
    sQuad l_oQ;
    for (const sNodePose& l_oP : l_vPoses) {
        const toms::sAtlasRegion* l_pR = nullptr;
        if (f_MakeQuad(l_oP, l_oAtlases, l_mat3Place, l_v4T, l_oQ, &l_pR)) {
            l_vOut.push_back(l_oQ);
        } else if (!l_pR && l_pMissing && l_oP.m_bVisible && !l_oP.m_strSprite.empty() && l_oP.m_v4Color.a > 0.0f &&
                   std::find(l_pMissing->begin(), l_pMissing->end(), l_oP.m_strSprite) == l_pMissing->end()) {
            l_pMissing->push_back(l_oP.m_strSprite);
        }
    }
}

}  // namespace toms::anim
