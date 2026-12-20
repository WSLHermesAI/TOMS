// previews.cpp -- see previews.h.
#include "previews.h"

#include "anim_clip.h"
#include "anim_player.h"
#include "anim_set.h"
#include "atlas_file.h"
#include "battle_system.h"
#include "game_art.h"
#include "particle_fx.h"
#include "preview_state.h"
#include "render_iface.h"
#include "resource.h"
#include "resource_types.h"
#include "sprite_sheet.h"
#include "vfs.h"

#include "imgui.h"
#include <glm/glm.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>

// The cache's error for a file, worded as the previews always reported it.
static std::string f_ResourceError(const std::string& l_strFile, const toms::res::cResource& l_oR) {
    return l_oR.f_Error() == "cannot read" ? "cannot read " + l_strFile : l_strFile + ": " + l_oR.f_Error();
}

// A preview's file comes from the command line: relative to the working folder, not to assets/media (the cache's root).
static std::string f_FromWorkingDir(const std::string& l_strFile) {
#if !defined(__ANDROID__)
    if (!l_strFile.empty() && l_strFile[0] != '/' && l_strFile[0] != '\\' && !(l_strFile.size() > 1 && l_strFile[1] == ':')) {
        std::error_code l_oEc;
        const std::filesystem::path l_oAbs = std::filesystem::absolute(toms::f_VfsPath(l_strFile), l_oEc);
        if (!l_oEc) return toms::f_VfsUtf8(l_oAbs);
    }
#endif
    return l_strFile;
}

bool toms::cPreviews::f_PlayPreviewAnim(const std::string& l_strFileIn, const std::string& l_strClips, std::string& l_strError) {
    if (!m_upRes) { l_strError = "the renderer is not up yet"; return false; }
    std::string l_strFile = l_strFileIn;
    m_oPreviews.m_strPreviewHeldFarFile.clear();
    m_oPreviews.m_spPreviewHeldFar.reset();
    const std::string l_strSetExt = ".animset";
    if (l_strFile.size() > l_strSetExt.size() && l_strFile.compare(l_strFile.size() - l_strSetExt.size(), l_strSetExt.size(), l_strSetExt) == 0) {
        const std::string l_strSetPath = f_FromWorkingDir(l_strFile);
        std::string l_strText, l_strErr;
        toms::anim::sAnimSet l_oSet;
        if (!toms::f_VfsReadAll(m_upRes->f_Resolve(l_strSetPath), l_strText) || !toms::anim::f_ParseAnimSet(l_strText, l_oSet, &l_strErr)) {
            l_strError = l_strFile + ": " + (l_strErr.empty() ? std::string("cannot read") : l_strErr);
            return false;
        }
        l_oSet = toms::anim::f_Resolved(l_oSet, l_strSetPath);   // its files, from the set's folder
        l_strFile = l_oSet.m_strCharacter;
        m_oPreviews.m_strPreviewHeldFile = l_oSet.m_strHeld;
        m_oPreviews.m_strPreviewHeldFarFile = l_oSet.m_strHeldFar;
    }
    m_oPreviews.m_bPreviewSet = l_strFile != l_strFileIn;
    m_oPreviews.m_fPreviewSetScale = 0;
    std::shared_ptr<toms::res::cAnimRes> l_spA = m_upRes->f_Get<toms::res::cAnimRes>(f_FromWorkingDir(l_strFile));
    m_upRes->f_Refresh(l_spA);   // the anim editor may have saved it since it was last played
    if (!l_spA->f_Ok()) { l_strError = f_ResourceError(l_strFile, *l_spA); return false; }
    std::vector<std::string> l_vSeq;
    for (size_t l_nA = 0; l_nA <= l_strClips.size();) {
        const size_t l_nB = std::min(l_strClips.find(',', l_nA), l_strClips.size());
        if (l_nB > l_nA) l_vSeq.push_back(l_strClips.substr(l_nA, l_nB - l_nA));
        l_nA = l_nB + 1;
    }
    if (l_vSeq.empty()) { l_strError = l_strFile + ": no clip named"; return false; }
    for (const std::string& l_strClip : l_vSeq)
        if (!l_spA->f_Find(l_strClip)) { l_strError = l_strFile + " has no clip '" + l_strClip + "'"; return false; }
    const std::string l_strClip = l_vSeq.front();
    m_oPreviews.m_vPreviewSeq = l_vSeq;
    m_oPreviews.m_nPreviewSeq = 0;
    m_oPreviews.m_iPreviewSeqMs = 0;
    m_oPreviews.m_spPreviewAnim = l_spA;
    m_oPreviews.m_strPreviewClip = l_strClip;
    m_oPreviews.m_iPreviewAnimVer = l_spA->f_Version();
    f_StartPreviewClip();
    m_oPreviews.m_vPreviewMissing.clear();
    std::fprintf(stderr, "[anim] preview %s#%s (%.2fs, %zu atlas(es))\n", l_strFile.c_str(), l_strClip.c_str(),
                 l_spA->f_Find(l_strClip)->f_Duration(), l_spA->f_Atlases().m_vEntries.size());
    return true;
}

void toms::cPreviews::f_StartPreviewClip() {
    const toms::anim::sClip* l_pC = m_oPreviews.m_spPreviewAnim ? m_oPreviews.m_spPreviewAnim->f_Find(m_oPreviews.m_strPreviewClip) : nullptr;
    if (l_pC && !m_oPreviews.m_strPreviewCharacter.empty()) {
        m_oPreviews.m_oPreviewFitted = m_oArt.f_FitClipToCharacter(*l_pC, m_oPreviews.m_strPreviewCharacter);
        l_pC = &m_oPreviews.m_oPreviewFitted;
    }
    // A held thing (--held, an .animset's weapons): its clip of the same name (else its idle), bound at the character's
    // hand; they play as one.
    if (!m_oPreviews.m_strPreviewHeldFile.empty() && m_upRes) {
        auto l_fnHeld = [&](const std::string& l_strFile, std::shared_ptr<toms::res::cAnimRes>& l_spOut) -> const toms::anim::sClip* {
            if (l_strFile.empty()) { l_spOut.reset(); return nullptr; }
            l_spOut = m_upRes->f_Get<toms::res::cAnimRes>(f_FromWorkingDir(l_strFile));
            m_upRes->f_Refresh(l_spOut);
            const toms::anim::sClip* l_pH = nullptr;
            if (l_spOut->f_Ok()) {
                l_pH = l_spOut->f_Find(m_oPreviews.m_strPreviewClip);
                if (!l_pH && l_pC) l_pH = l_spOut->f_Find(toms::anim::g_pszHeldIdleClip);
            }
            if (!l_pH)
                std::fprintf(stderr, "[anim] --held=%s: %s\n", l_strFile.c_str(),
                             l_spOut->f_Ok() ? ("no clip '" + m_oPreviews.m_strPreviewClip + "'").c_str() : l_spOut->f_Error().c_str());
            return l_pH;
        };
        const toms::anim::sClip* l_pHeld = l_fnHeld(m_oPreviews.m_strPreviewHeldFile, m_oPreviews.m_spPreviewHeld);
        const toms::anim::sClip* l_pFar = l_fnHeld(m_oPreviews.m_strPreviewHeldFarFile, m_oPreviews.m_spPreviewHeldFar);
        m_oPreviews.m_oPreviewRig.f_Play(l_pC, l_pHeld, l_pFar);
        m_oPreviews.m_oPreviewPlayer.f_Stop();
        return;
    }
    m_oPreviews.m_oPreviewPlayer.f_Play(l_pC);
    m_oPreviews.m_vPreviewCrowd.assign(size_t(std::max(0, m_oPreviews.m_iPreviewCrowdN)), toms::anim::cAnimPlayer());
    for (size_t l_nI = 0; l_nI < m_oPreviews.m_vPreviewCrowd.size(); l_nI++) {   // each a little later: the crowd is not in step
        m_oPreviews.m_vPreviewCrowd[l_nI].f_Play(l_pC);
        m_oPreviews.m_vPreviewCrowd[l_nI].f_Update(int(l_nI * 37));
    }
}

void toms::cPreviews::f_UpdatePreviewRig(int l_iDtMs) {
    toms::anim::cCharacterRig& l_oRig = m_oPreviews.m_oPreviewRig;
    if (!l_oRig.f_Character() && !l_oRig.f_Held()) return;
    l_oRig.f_Update(l_iDtMs);
    for (const std::string& l_strE : l_oRig.f_TakeEvents()) std::fprintf(stderr, "[anim] event %s\n", l_strE.c_str());
    if (m_oPreviews.m_vPreviewSeq.size() < 2 || !l_oRig.f_Character()) return;
    m_oPreviews.m_iPreviewSeqMs += std::max(0, l_iDtMs);
    const toms::anim::sClip& l_oC = *l_oRig.f_Character();
    const bool l_bDone = l_oC.m_iPlayCount < 0 ? m_oPreviews.m_iPreviewSeqMs >= int(l_oC.f_Duration() * 1000.0f) : l_oRig.f_Finished();
    if (!l_bDone) return;
    m_oPreviews.m_nPreviewSeq = (m_oPreviews.m_nPreviewSeq + 1) % m_oPreviews.m_vPreviewSeq.size();
    m_oPreviews.m_iPreviewSeqMs = 0;
    m_oPreviews.m_strPreviewClip = m_oPreviews.m_vPreviewSeq[m_oPreviews.m_nPreviewSeq];
    std::fprintf(stderr, "[anim] next clip %s\n", m_oPreviews.m_strPreviewClip.c_str());
    f_StartPreviewClip();
}

bool toms::cPreviews::f_PlayPreviewFx(const std::string& l_strFile, const std::string& l_strEffect, std::string& l_strError) {
    if (!m_upRes) { l_strError = "the renderer is not up yet"; return false; }
    std::shared_ptr<toms::res::cParticleRes> l_spF = m_upRes->f_Get<toms::res::cParticleRes>(f_FromWorkingDir(l_strFile));
    m_upRes->f_Refresh(l_spF);   // the particle editor may have saved it since
    if (!l_spF->f_Ok()) { l_strError = f_ResourceError(l_strFile, *l_spF); return false; }
    if (!l_spF->f_Find(l_strEffect)) { l_strError = l_strFile + " has no effect '" + l_strEffect + "'"; return false; }
    for (const toms::fx::sProblem& l_oP : toms::fx::f_CheckParticles(l_spF->f_File(), &l_spF->f_Atlases()))
        std::fprintf(stderr, "[fx] %s %s: %s\n", l_oP.m_bWarning ? "warning" : "error", l_oP.m_strWhere.c_str(), l_oP.m_strText.c_str());
    m_oPreviews.m_spPreviewFxFile = l_spF;
    m_oPreviews.m_strPreviewFxName = l_strEffect;
    m_oPreviews.m_iPreviewFxVer = l_spF->f_Version();
    const toms::fx::sEffect* l_pE = l_spF->f_Find(l_strEffect);
    // Placed before play(): the prewarm already makes world-space particles where the effect is.
    m_oPreviews.m_oPreviewFx.f_SetTransform(toms::anim::f_Placement(m_pRen->f_Width() / 2.0f, m_pRen->f_Height() / 2.0f));
    m_oPreviews.m_oPreviewFx.f_SetGpuSimulation(m_pRen, m_oBattleSys.f_ParticleGpuThreshold());   // big emitters on the GPU (setting)
    m_oPreviews.m_oPreviewFx.f_Play(l_pE, l_pE->m_uSeed ? l_pE->m_uSeed : 1u);
    m_oPreviews.m_fPreviewFxIdle = 0;
    std::fprintf(stderr, "[fx] preview %s#%s (%zu emitter(s), %d on the GPU above %d particles, seed %u)\n", l_strFile.c_str(),
                 l_strEffect.c_str(), l_pE->m_vEmitters.size(), m_oPreviews.m_oPreviewFx.f_GpuEmitters(), m_oBattleSys.f_ParticleGpuThreshold(), m_oPreviews.m_oPreviewFx.f_Seed());
    return true;
}

bool toms::cPreviews::f_PlayPreviewMesh(const std::string& l_strSprite, std::string& l_strError) {
    const toms::sAtlasRegion* l_pR = m_oSprites.m_oSpriteAtlas.f_Find(l_strSprite);
    if (!l_pR) { l_strError = "no sprite '" + l_strSprite + "' in the game atlas"; return false; }
    if (l_pR->m_bRotated) { l_strError = "sprite '" + l_strSprite + "' is rotated in the atlas"; return false; }
    m_oPreviews.m_strPreviewMeshSprite = l_strSprite;
    m_oPreviews.m_dPreviewMeshMs = 0;
    std::fprintf(stderr, "[mesh] preview %s (%dx%d)\n", l_strSprite.c_str(), l_pR->m_iW, l_pR->m_iH);
    return true;
}

// --mesh-test: the sprite as a grid of triangles, each row swaying by a sine wave that grows towards the top (the
// bottom row stays put), 4x its size left of the centre; the plain sprite at the same size right of it. Both sit
// below the centre, clear of the floor-name banner.
void toms::cPreviews::f_DrawPreviewMesh() {
    const toms::sAtlasRegion* l_pR = m_oPreviews.m_strPreviewMeshSprite.empty() ? nullptr : m_oSprites.m_oSpriteAtlas.f_Find(m_oPreviews.m_strPreviewMeshSprite);
    if (!l_pR || l_pR->m_bRotated) return;
    constexpr int l_iCells = 8;
    // The sprite's whole original frame is laid out (4x); a trimmed region's pixels sit at their offset inside it.
    const float l_fFw = l_pR->m_iOrigW * 4.0f, l_fFh = l_pR->m_iOrigH * 4.0f;
    const float l_fW = l_pR->m_iW * 4.0f, l_fH = l_pR->m_iH * 4.0f, l_fOx = l_pR->m_iOffX * 4.0f, l_fOy = l_pR->m_iOffY * 4.0f;
    const float l_fX0 = m_pRen->f_Width() / 2.0f - l_fFw - 16.0f, l_fY0 = m_pRen->f_Height() * 0.65f - l_fFh / 2.0f;
    const float l_fT = (float)(m_oPreviews.m_dPreviewMeshMs / 1000.0);
    m_oPreviews.m_vPreviewMeshVerts.clear();
    for (int l_iJ = 0; l_iJ <= l_iCells; l_iJ++)
        for (int l_iI = 0; l_iI <= l_iCells; l_iI++) {
            const float l_fFx = (float)l_iI / l_iCells, l_fFy = (float)l_iJ / l_iCells;
            const float l_fDown = (l_fOy + l_fFy * l_fH) / l_fFh;   // 0 at the frame's top, 1 at its bottom: the feet stay put
            const float l_fSway = std::sin(l_fT * 4.0f + l_fDown * 3.0f) * l_fFw * 0.12f * (1.0f - l_fDown);
            m_oPreviews.m_vPreviewMeshVerts.push_back({l_fX0 + l_fOx + l_fFx * l_fW + l_fSway, l_fY0 + l_fOy + l_fFy * l_fH,
                                         l_pR->m_arrUv[0] + l_fFx * (l_pR->m_arrUv[2] - l_pR->m_arrUv[0]), l_pR->m_arrUv[1] + l_fFy * (l_pR->m_arrUv[3] - l_pR->m_arrUv[1])});
        }
    m_oPreviews.m_vPreviewMeshIdx.clear();
    for (int l_iJ = 0; l_iJ < l_iCells; l_iJ++)
        for (int l_iI = 0; l_iI < l_iCells; l_iI++) {
            const uint16_t l_u16A = (uint16_t)(l_iJ * (l_iCells + 1) + l_iI), l_u16B = (uint16_t)(l_u16A + 1);
            const uint16_t l_u16C = (uint16_t)(l_u16A + l_iCells + 1), l_u16D = (uint16_t)(l_u16C + 1);
            m_oPreviews.m_vPreviewMeshIdx.insert(m_oPreviews.m_vPreviewMeshIdx.end(), {l_u16A, l_u16B, l_u16D, l_u16A, l_u16D, l_u16C});
        }
    sMesh l_oM;
    l_oM.m_pVertices = m_oPreviews.m_vPreviewMeshVerts.data();
    l_oM.m_uVertexCount = (uint32_t)m_oPreviews.m_vPreviewMeshVerts.size();
    l_oM.m_pIndices = m_oPreviews.m_vPreviewMeshIdx.data();
    l_oM.m_uIndexCount = (uint32_t)m_oPreviews.m_vPreviewMeshIdx.size();
    m_pRen->f_DrawMesh(l_oM);
    sQuad l_oQ;
    l_oQ.m_arrRect[0] = m_pRen->f_Width() / 2.0f + 16.0f + l_fOx; l_oQ.m_arrRect[1] = l_fY0 + l_fOy; l_oQ.m_arrRect[2] = l_fW; l_oQ.m_arrRect[3] = l_fH;
    std::copy(l_pR->m_arrUv, l_pR->m_arrUv + 4, l_oQ.m_arrUv);
    for (float& l_fC : l_oQ.m_arrTint) l_fC = 1.0f;
    m_pRen->f_DrawSprite(l_oQ);
}

// The preview clip and/or effect, centred on the screen, over the world (before ren->end()).
void toms::cPreviews::f_DrawPreviewAnim() {
    f_DrawPreviewMesh();
    if (m_oPreviews.m_oPreviewFx.f_Effect() && m_oPreviews.m_spPreviewFxFile) {
        const size_t l_nKnown = m_oPreviews.m_vPreviewMissing.size();
        m_oPreviews.m_oPreviewFx.f_SetTransform(toms::anim::f_Placement(m_pRen->f_Width() / 2.0f, m_pRen->f_Height() / 2.0f));
        m_oPreviews.m_oPreviewFx.f_Draw(m_pRen, m_oPreviews.m_spPreviewFxFile->f_Atlases(), glm::mat3(1.0f), nullptr, &m_oPreviews.m_vPreviewMissing);   // CPU quads + GPU emitters
        for (size_t l_nI = l_nKnown; l_nI < m_oPreviews.m_vPreviewMissing.size(); l_nI++)
            std::fprintf(stderr, "[fx] sprite '%s' is not in the atlas\n", m_oPreviews.m_vPreviewMissing[l_nI].c_str());
    }
    if (m_oPreviews.m_spPreviewAnim && (m_oPreviews.m_oPreviewRig.f_Character() || m_oPreviews.m_oPreviewRig.f_Held())) {   // --held: the character and what it holds
        static const toms::anim::sAtlasSet l_oNone;
        const bool l_bFar = m_oPreviews.m_spPreviewHeldFar && m_oPreviews.m_spPreviewHeldFar->f_Ok();
        glm::mat3 l_mat3Place = toms::anim::f_Placement(m_pRen->f_Width() / 2.0f, m_pRen->f_Height() / 2.0f);
        if (m_oPreviews.m_bPreviewSet && m_oPreviews.m_oPreviewRig.f_Character()) {   // a set: its feet low on the right, 70% of the height
            const float l_fH = float(m_pRen->f_Height());
            if (m_oPreviews.m_fPreviewSetScale <= 0) {   // once, from the first frame: the same size all through
                float l_fTop = -1.0f;   // the highest node above the feet (the clip's origin), in its own units
                for (const toms::anim::sNodePose& l_oP : m_oPreviews.m_oPreviewRig.f_CharacterPlayer().f_PosesNow()) l_fTop = std::min(l_fTop, l_oP.m_mat4World[3].y);
                m_oPreviews.m_fPreviewSetScale = l_fH * 0.7f / (-l_fTop * 1.25f);
            }
            l_mat3Place = toms::anim::f_Placement(float(m_pRen->f_Width()) * 0.8f, l_fH * 0.92f, m_oPreviews.m_fPreviewSetScale);
        }
        m_oPreviews.m_oPreviewRig.f_Draw(m_pRen, m_oPreviews.m_spPreviewAnim->f_Atlases(), m_oPreviews.m_spPreviewHeld && m_oPreviews.m_spPreviewHeld->f_Ok() ? m_oPreviews.m_spPreviewHeld->f_Atlases() : l_oNone,
                         l_mat3Place, nullptr,
                         l_bFar ? &m_oPreviews.m_spPreviewHeldFar->f_Atlases() : nullptr);
        return;
    }
    if (!m_oPreviews.m_vPreviewCrowd.empty() && m_oPreviews.m_spPreviewAnim) {   // --anim-crowd: every one as the game draws a clip
        const auto l_oT0 = std::chrono::steady_clock::now();
        const int l_iN = int(m_oPreviews.m_vPreviewCrowd.size()), l_iCols = std::max(1, int(std::ceil(std::sqrt(double(l_iN)))));
        const int l_iRows = (l_iN + l_iCols - 1) / l_iCols;
        const float l_fCw = float(m_pRen->f_Width()) / float(l_iCols), l_fCh = float(m_pRen->f_Height()) / float(l_iRows);
        const float l_fS = std::min(l_fCw / 420.0f, l_fCh / 640.0f);
        for (int l_iI = 0; l_iI < l_iN; l_iI++)
            m_oPreviews.m_vPreviewCrowd[size_t(l_iI)].f_Draw(m_pRen, m_oPreviews.m_spPreviewAnim->f_Atlases(),
                                          toms::anim::f_Placement(l_fCw * (float(l_iI % l_iCols) + 0.5f), l_fCh * float(l_iI / l_iCols + 1) - 8.0f, l_fS));
        m_oPreviews.m_dPreviewDrawMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - l_oT0).count();
        return;
    }
    if (!m_oPreviews.m_oPreviewPlayer.f_Showing() || !m_oPreviews.m_spPreviewAnim) return;
    const size_t l_nKnown = m_oPreviews.m_vPreviewMissing.size();
    toms::anim::f_Evaluate(*m_oPreviews.m_oPreviewPlayer.f_Clip(), m_oPreviews.m_oPreviewPlayer.f_PoseTime(), m_oPreviews.m_vPreviewPoses);
    m_oPreviews.m_oPreviewDraws.f_Clear();
    toms::anim::f_AppendDraws(*m_oPreviews.m_oPreviewPlayer.f_Clip(), m_oPreviews.m_vPreviewPoses, m_oPreviews.m_spPreviewAnim->f_Atlases(),
                            toms::anim::f_Placement(m_pRen->f_Width() / 2.0f, m_pRen->f_Height() / 2.0f), nullptr, m_oPreviews.m_oPreviewDraws, &m_oPreviews.m_vPreviewMissing);
    m_oPreviews.m_oPreviewDraws.f_Submit(m_pRen);
    for (size_t l_nI = l_nKnown; l_nI < m_oPreviews.m_vPreviewMissing.size(); l_nI++)
        std::fprintf(stderr, "[anim] sprite '%s' is not in the atlas\n", m_oPreviews.m_vPreviewMissing[l_nI].c_str());
}

// M2 styling spike: an undecorated, transparent-background ImGui window positioned at the exact
// same rect as a scene-graph-drawn backdrop (drawStylingSpikeBackdrop(), called from draw()).
// If this reads as one seamless panel on screen rather than two overlapping things, it confirms
// the hybrid rendering approach Milestone 5 is about to commit real screens to.
void toms::cPreviews::f_DrawStylingSpike() {
    if (!m_pRen) return;
    float l_fScreenW = (float)m_pRen->f_Width(), l_fScreenH = (float)m_pRen->f_Height();
    // Arbitrary "a panel-sized rect" for this spike -- unlike the pause menu's sub-page sizes
    // (see computeSubPageLayout() in game_helpers.h), nothing else in the codebase shares this
    // size, so it is named here rather than promoted to a shared constant.
    constexpr float l_fSpikeW = 420.0f, l_fSpikeH = 260.0f;
    float l_fW = l_fSpikeW, l_fH = l_fSpikeH;
    float l_fX = (l_fScreenW - l_fW) * 0.5f, l_fY = (l_fScreenH - l_fH) * 0.5f;
    m_arrStylingSpikeRect[0] = l_fX; m_arrStylingSpikeRect[1] = l_fY; m_arrStylingSpikeRect[2] = l_fW; m_arrStylingSpikeRect[3] = l_fH;
    m_bStylingSpikeVisible = true;

    ImGui::SetNextWindowPos(ImVec2(l_fX, l_fY), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(l_fW, l_fH), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.0f);
    ImGuiWindowFlags l_iFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                             ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoCollapse;
    ImGui::Begin("StylingSpike", nullptr, l_iFlags);
    ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.7f, 1.0f), "M2 Styling Spike (F2 to toggle)");
    ImGui::TextWrapped("This text and button are drawn by ImGui with NoBackground. The panel "
                        "behind them is drawn by the scene-graph/renderer as a solid-tint quad "
                        "(standing in for real 9-slice art) at the exact same rect.");
    static int l_iClicks = 0;
    if (ImGui::Button("Click me")) l_iClicks++;
    ImGui::SameLine();
    ImGui::Text("clicks: %d", l_iClicks);
    ImGui::End();
}

void toms::cPreviews::f_DrawStylingSpikeBackdrop() {
    if (!m_bStylingSpikeVisible || !m_pRen) return;
    float l_fX = m_arrStylingSpikeRect[0], l_fY = m_arrStylingSpikeRect[1], l_fW = m_arrStylingSpikeRect[2], l_fH = m_arrStylingSpikeRect[3];
    // Outer rect (darker "border") + inset inner rect (lighter "fill") -- a cheap two-rect
    // stand-in for a real 9-slice panel; the point of this spike is the ImGui/scene-graph
    // alignment technique, not authoring actual 9-slice art.
    sQuad l_oOuter; l_oOuter.m_arrRect[0]=l_fX; l_oOuter.m_arrRect[1]=l_fY; l_oOuter.m_arrRect[2]=l_fW; l_oOuter.m_arrRect[3]=l_fH;
    l_oOuter.m_arrUv[0]=0;l_oOuter.m_arrUv[1]=0;l_oOuter.m_arrUv[2]=1;l_oOuter.m_arrUv[3]=1; l_oOuter.m_bSolid=true;
    l_oOuter.m_arrTint[0]=0.15f; l_oOuter.m_arrTint[1]=0.13f; l_oOuter.m_arrTint[2]=0.22f; l_oOuter.m_arrTint[3]=0.96f;
    m_pRen->f_DrawSprite(l_oOuter);
    float l_fInset = 6.0f;
    sQuad l_oInner; l_oInner.m_arrRect[0]=l_fX+l_fInset; l_oInner.m_arrRect[1]=l_fY+l_fInset; l_oInner.m_arrRect[2]=l_fW-2*l_fInset; l_oInner.m_arrRect[3]=l_fH-2*l_fInset;
    l_oInner.m_arrUv[0]=0;l_oInner.m_arrUv[1]=0;l_oInner.m_arrUv[2]=1;l_oInner.m_arrUv[3]=1; l_oInner.m_bSolid=true;
    l_oInner.m_arrTint[0]=0.10f; l_oInner.m_arrTint[1]=0.09f; l_oInner.m_arrTint[2]=0.16f; l_oInner.m_arrTint[3]=0.96f;
    m_pRen->f_DrawSprite(l_oInner);
}

// ---- short answers (the header has only their lines: it names the types, it does not read them) ----

void toms::cPreviews::f_SetPreviewCharacter(const std::string& l_strSprite) { m_oPreviews.m_strPreviewCharacter = l_strSprite; }

void toms::cPreviews::f_SetPreviewHeld(const std::string& l_strFile) { m_oPreviews.m_strPreviewHeldFile = l_strFile; }

void toms::cPreviews::f_SetPreviewCrowd(int l_iN) { m_oPreviews.m_iPreviewCrowdN = l_iN; }

double toms::cPreviews::f_PreviewDrawMs() const { return m_oPreviews.m_dPreviewDrawMs; }

int toms::cPreviews::f_PreviewFxLive() const { return m_oPreviews.m_oPreviewFx.f_LiveCount(); }

int toms::cPreviews::f_PreviewFxGpuEmitters() const { return m_oPreviews.m_oPreviewFx.f_GpuEmitters(); }

int toms::cPreviews::f_PreviewFxEmitters() const { return m_oPreviews.m_oPreviewFx.f_Effect() ? (int)m_oPreviews.m_oPreviewFx.f_Effect()->m_vEmitters.size() : 0; }
