// particle_draw.cpp -- a playing effect drawn: its CPU emitters as quads, its GPU ones handed to the renderer.
#include "particle_fx.h"
#include "particle_math.h"
#include "perf.h"   // toms::perf: the performance checker (F4)

#include <algorithm>
#include <cmath>

namespace toms::fx {

void cEffectInstance::f_AppendQuads(const toms::anim::sAtlasSet& l_oAtlases, const glm::mat3& l_mat3Placement, const float l_arrTint[4],
                                 std::vector<sQuad>& l_vOut, std::vector<std::string>* l_pMissing) const {
    if (!m_pEffect) return;
    const glm::vec4 l_v4TintV = l_arrTint ? glm::vec4(l_arrTint[0], l_arrTint[1], l_arrTint[2], l_arrTint[3]) : glm::vec4(1.0f);
    for (size_t l_nEi : m_vDrawOrder)
        if (!m_vGpu[l_nEi]) f_AppendEmitterQuads(l_nEi, l_oAtlases, l_mat3Placement, l_v4TintV, l_vOut, l_pMissing);
}

void cEffectInstance::f_AppendEmitterQuads(size_t l_nEi, const toms::anim::sAtlasSet& l_oAtlases, const glm::mat3& l_mat3Placement,
                                        const glm::vec4& l_v4TintV, std::vector<sQuad>& l_vOut, std::vector<std::string>* l_pMissing) const {
    auto l_fnReport = [&](const std::string& l_strRef) {
        if (l_pMissing && std::find(l_pMissing->begin(), l_pMissing->end(), l_strRef) == l_pMissing->end()) l_pMissing->push_back(l_strRef);
    };
    struct sLook { const toms::sAtlasRegion* m_pR = nullptr; uint16_t m_u16Tex = g_u16SpriteAtlasTexture; };
    std::vector<sLook> l_vLooks;
    {
        const sEmitter& l_oEm = m_pEffect->m_vEmitters[l_nEi];
        const sPool& l_oP = m_vPools[l_nEi];
        if (l_oP.m_iCount == 0) return;
        // The sprites of this emitter, looked up once per draw.
        const std::vector<std::string> l_vSingle{l_oEm.m_strSprite};
        const std::vector<std::string>& l_vRefs = l_oEm.m_vFrames.empty() ? l_vSingle : l_oEm.m_vFrames;
        for (const std::string& l_strRef : l_vRefs) {
            sLook l_oL;
            l_oL.m_pR = l_oAtlases.f_Find(l_strRef, &l_oL.m_u16Tex);
            if (!l_oL.m_pR) l_fnReport(l_strRef);
            l_vLooks.push_back(l_oL);
        }
        const glm::mat3 l_mat3Base = l_oEm.m_bLocalSpace ? l_mat3Placement * m_mat3Transform : l_mat3Placement;
        const bool l_bAdditive = l_oEm.m_oBlend == sBlend::f_Add();
        for (int l_iK = 0; l_iK < l_oP.m_iCount; l_iK++) {
            const size_t l_nI = (size_t)(l_oEm.m_bOldestOnTop ? l_oP.m_iCount - 1 - l_iK : l_iK);
            const float l_fU = l_oP.m_vAge[l_nI] / l_oP.m_vLife[l_nI];
            size_t l_nF = 0;
            if (l_vLooks.size() > 1) {
                l_nF = l_oEm.m_bFramesByFps ? (size_t)(l_oP.m_vFrame[l_nI] + int(l_oP.m_vAge[l_nI] * l_oEm.m_fFps)) % l_vLooks.size()
                                   : (size_t)(l_oP.m_vFrame[l_nI] + std::min(int(l_fU * l_vLooks.size()), int(l_vLooks.size()) - 1)) % l_vLooks.size();
            }
            const sLook& l_oLook = l_vLooks[l_nF];
            if (!l_oLook.m_pR || l_oLook.m_pR->m_iOrigW <= 0) continue;
            const glm::vec4 l_v4Col = l_oP.m_vColor[l_nI] * l_oEm.m_oColorOverLife.f_At(l_fU, glm::vec4(1.0f)) * l_v4TintV;
            if (l_v4Col.a <= 0.0f) continue;
            const float l_fSize = l_oP.m_vSize[l_nI] * l_oEm.m_oSizeOverLife.f_At(l_fU, 1.0f);
            if (l_fSize <= 0.0f) continue;
            const toms::sAtlasRegion& l_oR = *l_oLook.m_pR;
            float l_fAngle = l_oP.m_vRot[l_nI];
            if (l_oEm.m_bAlignToVelocity && (l_oP.m_vVel[l_nI].x != 0 || l_oP.m_vVel[l_nI].y != 0)) l_fAngle += glm::degrees(std::atan2(l_oP.m_vVel[l_nI].y, l_oP.m_vVel[l_nI].x));
            // The packed pixels inside the original image, around its centre, scaled to `size` wide.
            const float l_f2 = l_fSize / float(l_oR.m_iOrigW);
            const float l_fX0 = (l_oR.m_iOffX - 0.5f * l_oR.m_iOrigW) * l_f2, l_fY0 = (l_oR.m_iOffY - 0.5f * l_oR.m_iOrigH) * l_f2;
            const float l_fX1 = l_fX0 + l_oR.m_iW * l_f2, l_fY1 = l_fY0 + l_oR.m_iH * l_f2;
            const float l_fRad = glm::radians(l_fAngle), l_fC = std::cos(l_fRad), l_fS = std::sin(l_fRad);
            glm::mat3 l_mat3Local(1.0f);
            l_mat3Local[0] = glm::vec3(l_fC, l_fS, 0);
            l_mat3Local[1] = glm::vec3(-l_fS, l_fC, 0);
            l_mat3Local[2] = glm::vec3(l_oP.m_vPos[l_nI], 1);
            const glm::mat3 l_mat3M = l_mat3Base * l_mat3Local;
            const glm::vec3 l_arrCs[4] = {l_mat3M * glm::vec3(l_fX0, l_fY0, 1), l_mat3M * glm::vec3(l_fX1, l_fY0, 1), l_mat3M * glm::vec3(l_fX1, l_fY1, 1),
                                     l_mat3M * glm::vec3(l_fX0, l_fY1, 1)};
            sQuad l_oQ;
            l_oQ.m_bHasCorners = true;
            float l_fMinX = l_arrCs[0].x, l_fMinY = l_arrCs[0].y, l_fMaxX = l_arrCs[0].x, l_fMaxY = l_arrCs[0].y;
            for (int l_iV = 0; l_iV < 4; l_iV++) {
                l_oQ.m_arrCorners[l_iV * 2] = l_arrCs[l_iV].x;
                l_oQ.m_arrCorners[l_iV * 2 + 1] = l_arrCs[l_iV].y;
                l_fMinX = std::min(l_fMinX, l_arrCs[l_iV].x); l_fMaxX = std::max(l_fMaxX, l_arrCs[l_iV].x);
                l_fMinY = std::min(l_fMinY, l_arrCs[l_iV].y); l_fMaxY = std::max(l_fMaxY, l_arrCs[l_iV].y);
            }
            l_oQ.m_arrRect[0] = l_fMinX; l_oQ.m_arrRect[1] = l_fMinY; l_oQ.m_arrRect[2] = l_fMaxX - l_fMinX; l_oQ.m_arrRect[3] = l_fMaxY - l_fMinY;
            std::copy(l_oR.m_arrUv, l_oR.m_arrUv + 4, l_oQ.m_arrUv);
            l_oQ.m_arrTint[0] = l_v4Col.r; l_oQ.m_arrTint[1] = l_v4Col.g; l_oQ.m_arrTint[2] = l_v4Col.b; l_oQ.m_arrTint[3] = l_v4Col.a;
            l_oQ.m_bAdditive = l_bAdditive;   // other blend modes: phase 2b (docs/engine/07_PARTICLES.md 3a)
            l_oQ.m_u16Texture = l_oLook.m_u16Tex;
            l_vOut.push_back(l_oQ);
        }
    }
}

void cEffectInstance::f_Draw(cIRenderer* l_pRen, const toms::anim::sAtlasSet& l_oAtlases, const glm::mat3& l_mat3Placement, const float l_arrTint[4],
                          std::vector<std::string>* l_pMissing) {
    if (!m_pEffect || !l_pRen) return;
    toms::perf::cScope l_oPerf(toms::perf::section::g_pszRenderParticles);
    toms::perf::f_Count(toms::perf::counter::g_pszParticleEffects, 1);
    toms::perf::f_Count(toms::perf::counter::g_pszParticlesLive, f_LiveCount());
    toms::perf::f_Count(toms::perf::counter::g_pszParticlesGpu, f_GpuEmitters());
    const glm::vec4 l_v4TintV = l_arrTint ? glm::vec4(l_arrTint[0], l_arrTint[1], l_arrTint[2], l_arrTint[3]) : glm::vec4(1.0f);
    std::vector<sQuad> l_vQuads;
    for (size_t l_nEi : m_vDrawOrder) {
        sGpu* l_pG = m_vGpu[l_nEi].get();
        if (!l_pG) {
            l_vQuads.clear();
            f_AppendEmitterQuads(l_nEi, l_oAtlases, l_mat3Placement, l_v4TintV, l_vQuads, l_pMissing);
            for (const sQuad& l_oQ : l_vQuads) l_pRen->f_DrawSprite(l_oQ);
            continue;
        }
        const sEmitter& l_oEm = m_pEffect->m_vEmitters[l_nEi];
        // The sprite / flipbook frames: their uv rects and, for size 1, their rects around the centre.
        const std::vector<std::string> l_vSingle{l_oEm.m_strSprite};
        const std::vector<std::string>& l_vRefs = l_oEm.m_vFrames.empty() ? l_vSingle : l_oEm.m_vFrames;
        const uint32_t l_uFrames = std::min<uint32_t>((uint32_t)l_vRefs.size(), sGpuParticleFrame::m_uMaxFrames);
        float l_arrUv[sGpuParticleFrame::m_uMaxFrames * 4] = {}, l_arrRect[sGpuParticleFrame::m_uMaxFrames * 4] = {};
        uint16_t l_u16Texture = g_u16SpriteAtlasTexture;
        for (uint32_t l_uF = 0; l_uF < l_uFrames; l_uF++) {
            uint16_t l_u16Tex = g_u16SpriteAtlasTexture;
            const toms::sAtlasRegion* l_pR = l_oAtlases.f_Find(l_vRefs[l_uF], &l_u16Tex);
            if (!l_pR || l_pR->m_iOrigW <= 0) {   // nothing to draw for this frame (a zero rect)
                if (l_pMissing && std::find(l_pMissing->begin(), l_pMissing->end(), l_vRefs[l_uF]) == l_pMissing->end()) l_pMissing->push_back(l_vRefs[l_uF]);
                continue;
            }
            if (l_uF == 0) l_u16Texture = l_u16Tex;   // one texture per draw: frames on other pages draw from the first's
            std::copy(l_pR->m_arrUv, l_pR->m_arrUv + 4, l_arrUv + l_uF * 4);
            const float l_fK = 1.0f / float(l_pR->m_iOrigW);
            l_arrRect[l_uF * 4 + 0] = (l_pR->m_iOffX - 0.5f * l_pR->m_iOrigW) * l_fK;
            l_arrRect[l_uF * 4 + 1] = (l_pR->m_iOffY - 0.5f * l_pR->m_iOrigH) * l_fK;
            l_arrRect[l_uF * 4 + 2] = l_arrRect[l_uF * 4 + 0] + l_pR->m_iW * l_fK;
            l_arrRect[l_uF * 4 + 3] = l_arrRect[l_uF * 4 + 1] + l_pR->m_iH * l_fK;
        }
        sGpuParticleFrame l_oFr;
        l_oFr.m_uEmitter = l_pG->m_uId;
        l_oFr.m_pSpawn = l_pG->m_vSpawn.data();
        l_oFr.m_uSpawnCount = uint32_t(l_pG->m_vSpawn.size() / 20);
        l_oFr.m_uSteps = l_pG->m_uPendingSteps;
        l_oFr.m_fDt = m_fStep;
        l_oFr.m_arrGravity[0] = l_oEm.m_v2Gravity.x;
        l_oFr.m_arrGravity[1] = l_oEm.m_v2Gravity.y;
        l_oFr.m_fDragPerStep = l_oEm.m_fDrag > 0 ? std::exp(-l_oEm.m_fDrag * m_fStep) : 1.0f;
        const glm::vec2 l_v2Origin = l_oEm.m_bLocalSpace ? l_oEm.m_v2Offset : f_Apply(m_mat3Transform, l_oEm.m_v2Offset);
        l_oFr.m_arrOrigin[0] = l_v2Origin.x;
        l_oFr.m_arrOrigin[1] = l_v2Origin.y;
        l_oFr.m_bAlignToVelocity = l_oEm.m_bAlignToVelocity;
        l_oFr.m_pColorLut = l_pG->m_vColorLut.data();
        l_oFr.m_pScalarLut = l_pG->m_vScalarLut.data();
        l_oFr.m_uFrameCount = std::max(1u, l_uFrames);
        l_oFr.m_fFps = l_oEm.m_bFramesByFps && l_uFrames > 1 ? l_oEm.m_fFps : 0.0f;
        l_oFr.m_pFrameUv = l_arrUv;
        l_oFr.m_pFrameRect = l_arrRect;
        const glm::mat3 l_mat3M = l_oEm.m_bLocalSpace ? l_mat3Placement * m_mat3Transform : l_mat3Placement;
        l_oFr.m_arrXform[0] = l_mat3M[0][0]; l_oFr.m_arrXform[1] = l_mat3M[1][0]; l_oFr.m_arrXform[2] = l_mat3M[2][0];
        l_oFr.m_arrXform[3] = l_mat3M[0][1]; l_oFr.m_arrXform[4] = l_mat3M[1][1]; l_oFr.m_arrXform[5] = l_mat3M[2][1];
        for (int l_iK = 0; l_iK < 4; l_iK++) l_oFr.m_arrTint[l_iK] = l_v4TintV[l_iK];
        l_oFr.m_u16Texture = l_u16Texture;
        l_oFr.m_bAdditive = l_oEm.m_oBlend == sBlend::f_Add();
        l_pRen->f_DrawGpuParticles(l_oFr);
        l_pG->m_vSpawn.clear();
        l_pG->m_uPendingSteps = 0;
    }
}

}  // namespace toms::fx
