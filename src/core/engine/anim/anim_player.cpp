// anim_player.cpp -- playing a clip: cAnimPlayer, and a character with what it holds (cCharacterRig). See anim_player.h.
#include "anim_draw_parts.h"
#include "perf.h"   // toms::perf: the performance checker (F4)

#include <algorithm>
#include <cmath>

namespace toms::anim {

// ---- AnimPlayer --------------------------------------------------------------------------------

void cAnimPlayer::f_Play(const sClip* l_pClip) {
    m_pClip = l_pClip;
    m_oCache.f_Bind(l_pClip);
    m_vRest.clear();
    if (l_pClip) f_RestWorlds(*l_pClip, m_vRest);
    m_bLoops = l_pClip && f_HasLoopingNodes(*l_pClip);
    m_bEffects = l_pClip && f_HasEffects(*l_pClip);
    m_spRigs.reset();   // the shared one is asked for at the first draw (it needs the atlas set)
    m_pRigAtlases = nullptr;
    m_bRigsStale = false;
    m_pQuadAtlases = nullptr;
    m_dElapsed = 0;
    m_bStarted = false;
    m_vEvents.clear();
}

double cAnimPlayer::f_Total() const {
    if (!m_pClip || m_pClip->m_iPlayCount < 0) return -1;
    return (double)m_pClip->m_iPlayCount * m_pClip->f_Duration();
}

bool cAnimPlayer::f_Finished() const {
    const double l_dTot = f_Total();
    return m_pClip && l_dTot >= 0 && m_dElapsed >= l_dTot;
}

bool cAnimPlayer::f_Showing() const { return m_pClip && (!f_Finished() || m_pClip->m_bStayAtLastFrame); }

float cAnimPlayer::f_Time() const {
    if (!m_pClip) return 0;
    const double l_dD = m_pClip->f_Duration();
    if (l_dD <= 0) return 0;
    if (f_Finished()) return (float)l_dD;
    return (float)std::fmod(m_dElapsed, l_dD);
}

float cAnimPlayer::f_PoseTime() const {
    if (!m_pClip || !f_Finished() || !m_bLoops) return f_Time();
    const double l_dD = m_pClip->f_Duration();
    return (float)(m_dElapsed - (double)(m_pClip->m_iPlayCount - 1) * l_dD);   // into the last play, past its end
}

void cAnimPlayer::f_Seek(double l_dSeconds) {
    if (!m_pClip) return;
    m_dElapsed = std::max(0.0, l_dSeconds);
    m_bStarted = true;
    m_vEvents.clear();
}

void cAnimPlayer::f_Update(int l_iDtMs) {
    toms::perf::cScope l_oPerf(toms::perf::section::g_pszUpdateAnim);
    toms::perf::f_Count(toms::perf::counter::g_pszAnimPlayers, 1);
    if (!m_pClip) return;
    const double l_dD = m_pClip->f_Duration();
    const double l_dTot = f_Total();
    if (!m_bStarted) {   // keys at time 0 belong to the first update
        f_EventsBetween(*m_pClip, -1.0f, 0.0f, m_vEvents);
        m_bStarted = true;
    }
    double l_dA = m_dElapsed;
    m_dElapsed += std::max(0, l_iDtMs) / 1000.0;
    const double l_dB = l_dTot >= 0 ? std::min(m_dElapsed, l_dTot) : m_dElapsed;
    if (l_dD <= 0) return;
    // Walk the passed time one play at a time, so every event in it is sent once, in order.
    while (l_dA < l_dB) {
        double l_dLoopStart = std::floor(l_dA / l_dD) * l_dD;
        if (l_dLoopStart + l_dD <= l_dA) l_dLoopStart += l_dD;   // rounding put `a` on a boundary: that is the next play
        const double l_dEnd = std::min(l_dB, l_dLoopStart + l_dD);
        const float l_fT0 = l_dA == l_dLoopStart && l_dA > 0 ? -1.0f : (float)(l_dA - l_dLoopStart);   // a new play: include time 0
        f_EventsBetween(*m_pClip, l_fT0, (float)(l_dEnd - l_dLoopStart), m_vEvents);
        l_dA = l_dEnd;
    }
}

std::vector<std::string> cAnimPlayer::f_TakeEvents() {
    std::vector<std::string> l_vOut;
    l_vOut.swap(m_vEvents);
    return l_vOut;
}

void cAnimPlayer::f_Draw(cIRenderer* l_pRen, const sAtlasSet& l_oAtlases, const glm::mat3& l_mat3Place, const float l_arrTint[4]) const {
    if (!l_pRen || !f_Showing()) return;
    m_oCache.f_Seek(f_PoseTime());
    const std::vector<sNodePose>& l_vPoses = m_oCache.f_Poses();
    const glm::vec4 l_v4T = l_arrTint ? glm::vec4(l_arrTint[0], l_arrTint[1], l_arrTint[2], l_arrTint[3]) : glm::vec4(1.0f);
    const bool l_bAll = m_vQuads.size() != l_vPoses.size() || m_pQuadAtlases != &l_oAtlases || m_mat3QuadPlace != l_mat3Place || m_v4QuadTint != l_v4T;
    if (l_bAll) {
        m_vQuads.assign(l_vPoses.size(), sQuad());
        m_vHasQuad.assign(l_vPoses.size(), 0);
        m_pQuadAtlases = &l_oAtlases;
        m_mat3QuadPlace = l_mat3Place;
        m_v4QuadTint = l_v4T;
    }
    // The frame's draws in order -- the cached quads, the bent meshes, effect layers and afterimages -- then submitted
    // together, so the parts of one texture go as one batch.
    sDrawList& l_oFrame = m_oMeshScratch;
    l_oFrame.f_Clear();
    if (m_pRigAtlases != &l_oAtlases || !m_spRigs) {   // the clip's shared cache for these atlases (a reload: a new one)
        m_spRigs = f_SharedRigs(m_pClip, &l_oAtlases, m_bRigsStale);
        m_pRigAtlases = &l_oAtlases;
        m_bRigsStale = false;
    }
    sEffectWalk l_oFx(*m_pClip, l_vPoses, m_bEffects);
    for (size_t l_nI = 0; l_nI < l_vPoses.size(); l_nI++) {
        if (l_oFx.m_bAny) l_oFx.f_Before(l_nI, l_oAtlases, m_vRest, l_mat3Place, l_v4T, l_oFrame);   // afterimages and effect layers that start here
        bool l_bDrawn = false;
        if (l_vPoses[l_nI].m_pNode && l_vPoses[l_nI].m_pNode->f_UsesMesh())   // bent again every frame: its bones / lattice may move
            l_bDrawn = f_MakeSkinnedMesh(l_vPoses, l_nI, m_vRest, l_oAtlases, l_mat3Place, l_v4T, l_oFrame, m_spRigs.get());
        if (!l_bDrawn) {
            if (l_bAll || m_oCache.f_Changed(l_nI)) m_vHasQuad[l_nI] = f_MakeQuad(l_vPoses[l_nI], l_oAtlases, l_mat3Place, l_v4T, m_vQuads[l_nI]);
            if (m_vHasQuad[l_nI]) l_oFrame.f_AddQuad(m_vQuads[l_nI]);
        }
        if (l_oFx.m_bAny) l_oFx.f_After(l_nI, l_oFrame);
    }
    l_oFrame.f_Submit(l_pRen);
}

// ---- CharacterRig ------------------------------------------------------------------------------

bool f_AttachPlacement(const std::vector<sNodePose>& l_vPoses, const std::string& l_strNode, const glm::mat3& l_mat3Place, glm::mat3& l_mat3Out) {
    for (const sNodePose& l_oP : l_vPoses)
        if (l_oP.m_pNode && l_oP.m_pNode->m_strName == l_strNode) {
            l_mat3Out = l_mat3Place * f_Flatten(l_oP.m_mat4World);
            return true;
        }
    return false;
}

void cCharacterRig::f_Play(const sClip* l_pCharacter, const sClip* l_pHeld) {
    m_oBody.f_Play(l_pCharacter);
    m_oHeld.f_Play(l_pHeld);
}

void cCharacterRig::f_Update(int l_iDtMs) {
    m_oBody.f_Update(l_iDtMs);
    m_oHeld.f_Update(l_iDtMs);
}

std::vector<std::string> cCharacterRig::f_TakeEvents() {
    std::vector<std::string> l_vOut = m_oBody.f_TakeEvents();
    for (std::string& l_strE : m_oHeld.f_TakeEvents()) l_vOut.push_back(std::move(l_strE));
    return l_vOut;
}

bool cCharacterRig::f_Finished() const {
    return (!m_oBody.f_Clip() || m_oBody.f_Finished()) && (!m_oHeld.f_Clip() || m_oHeld.f_Finished());
}

void cCharacterRig::f_Draw(cIRenderer* l_pRen, const sAtlasSet& l_oCharacterAtlases, const sAtlasSet& l_oHeldAtlases, const glm::mat3& l_mat3Place,
                        const float l_arrTint[4]) const {
    if (!l_pRen) return;
    glm::mat3 l_mat3Hand = l_mat3Place;
    if (m_oBody.f_Clip()) {
        m_oBody.f_Draw(l_pRen, l_oCharacterAtlases, l_mat3Place, l_arrTint);   // also brings its poses to this frame
        if (!f_AttachPlacement(m_oBody.f_Poses().f_Poses(), "hand", l_mat3Place, l_mat3Hand)) l_mat3Hand = l_mat3Place;
    }
    if (m_oHeld.f_Clip()) m_oHeld.f_Draw(l_pRen, l_oHeldAtlases, l_mat3Hand, l_arrTint);
}

}  // namespace toms::anim
