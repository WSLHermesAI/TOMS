// actor3d.cpp -- see actor3d.h.
#include "actor3d.h"

#include "actor_models.h"
#include "game_names.h"   // toms::actor_do
#include "render_iface.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <utility>

namespace toms {
namespace {

// Clips made for another model with the same bones, and what is wrong with them in the log
std::vector<gltf::sAnimation> f_Bind(const gltf::sModel* l_pClips, const gltf::sModel& l_oModel, const std::string& l_strClips) {
    if (!l_pClips) return {};
    std::vector<std::string> l_vMissing;
    std::vector<gltf::sAnimation> l_vOut = gltf::f_ClipsFor(*l_pClips, l_oModel, &l_vMissing);
    if (!l_vMissing.empty()) std::fprintf(stderr, "[actor] %s moves %zu bone(s) the model does not have: %s, ...\n", l_strClips.c_str(), l_vMissing.size(), l_vMissing[0].c_str());
    return l_vOut;
}

// A bone's place and directions without its size
glm::mat4 f_NoScale(const glm::mat4& l_mat4M) {
    glm::mat4 l_mat4Out = l_mat4M;
    for (int l_iI = 0; l_iI < 3; l_iI++) {
        const float l_fL = glm::length(glm::vec3(l_mat4M[l_iI]));
        if (l_fL > 1e-8f) l_mat4Out[l_iI] = l_mat4M[l_iI] / l_fL;
    }
    return l_mat4Out;
}

const gltf::sAnimation* f_ClipByName(const std::vector<gltf::sAnimation>& l_vClips, const std::string& l_strName) {
    for (const gltf::sAnimation& l_oA : l_vClips) if (l_oA.m_strName == l_strName) return &l_oA;
    return nullptr;
}

}  // namespace

std::unique_ptr<cActor3D> cActor3D::f_Make(const sActorDef& l_oDef, cActorModels& l_oModels) {
    if (!l_oModels.f_Ready(l_oDef.f_Files())) return nullptr;
    std::unique_ptr<cActor3D> l_upA(new cActor3D());
    l_upA->m_oDef = l_oDef;
    sPart& l_oB = l_upA->m_oBody;
    l_oB.m_spModel = l_oModels.f_Get(l_oDef.m_strModel);
    if (!l_oB.m_spModel) return nullptr;
    l_oB.m_vClips = f_Bind(l_oModels.f_Get(l_oDef.m_strClips).get(), *l_oB.m_spModel, l_oDef.m_strClips);
    if (!l_oDef.m_strMoreClips.empty())
        for (gltf::sAnimation& l_oA : f_Bind(l_oModels.f_Get(l_oDef.m_strMoreClips).get(), *l_oB.m_spModel, l_oDef.m_strMoreClips)) l_oB.m_vClips.push_back(std::move(l_oA));
    l_oB.m_oPose.f_Bind(l_oB.m_spModel.get());
    for (const sActorAttach& l_oT : l_oDef.m_vAttach) {
        sPart l_oP;
        l_oP.m_spModel = l_oModels.f_Get(l_oT.m_strModel);
        if (l_oP.m_spModel) l_oP.m_vClips = f_Bind(l_oModels.f_Get(l_oT.m_strClips).get(), *l_oP.m_spModel, l_oT.m_strClips);
        l_oP.m_iBone = gltf::f_NodeByName(*l_oB.m_spModel, l_oT.m_strBone);
        if (l_oP.m_iBone < 0) std::fprintf(stderr, "[actor] %s: no bone '%s' to hold '%s'\n", l_oDef.m_strName.c_str(), l_oT.m_strBone.c_str(), l_oT.m_strName.c_str());
        l_upA->m_vAttached.push_back(std::move(l_oP));
    }
    for (sPart& l_oP : l_upA->m_vAttached) l_oP.m_oPose.f_Bind(l_oP.m_spModel.get());   // (after the list stopped growing)
    l_upA->m_spShot = l_oModels.f_Get(l_oDef.m_oShot.m_strModel);
    l_upA->m_oShotPose.f_Bind(l_upA->m_spShot.get());
    glm::vec3 l_v3Low(0.0f), l_v3High(0.0f);
    if (l_upA->m_spShot && l_upA->m_oShotPose.f_Bounds(l_v3Low, l_v3High)) l_upA->m_fShotLong = l_v3High.z;
    l_upA->m_vFrom.clear();
    return l_upA;
}

// ---- clips ----

int cActor3D::f_Index(const std::string& l_strClip) const {
    const auto l_itA = m_oDef.m_mapAliases.find(l_strClip);
    const std::string& l_strName = l_itA == m_oDef.m_mapAliases.end() ? l_strClip : l_itA->second;
    for (size_t l_nI = 0; l_nI < m_oBody.m_vClips.size(); l_nI++) if (m_oBody.m_vClips[l_nI].m_strName == l_strName) return (int)l_nI;
    return -1;
}

std::string cActor3D::f_ClipName(const std::string& l_strClip) const {
    const int l_iI = f_Index(l_strClip);
    return l_iI < 0 ? std::string() : m_oBody.m_vClips[(size_t)l_iI].m_strName;
}

std::string cActor3D::f_Playing() const { return m_iClip < 0 ? std::string() : m_oBody.m_vClips[(size_t)m_iClip].m_strName; }

std::vector<std::string> cActor3D::f_ClipNames() const {
    std::vector<std::string> l_vOut;
    for (const gltf::sAnimation& l_oA : m_oBody.m_vClips) l_vOut.push_back(l_oA.m_strName);
    return l_vOut;
}

int cActor3D::f_LengthMs(const std::string& l_strClip) const {
    const int l_iI = f_Index(l_strClip);
    return l_iI < 0 ? 0 : (int)std::lround(m_oBody.m_vClips[(size_t)l_iI].m_fDuration * 1000.0f);
}

bool cActor3D::f_Play(const std::string& l_strClip, bool l_bRestart) {
    const int l_iI = f_Index(l_strClip);
    if (l_iI < 0) return false;
    if (!l_bRestart && m_strClip == l_strClip) return true;
    if (m_iClip >= 0) {   // out of the pose shown now
        const size_t l_nN = m_oBody.m_spModel->m_vNodes.size();
        m_vFrom.resize(l_nN);
        for (size_t l_nK = 0; l_nK < l_nN; l_nK++) m_vFrom[l_nK] = {m_oBody.m_oPose.f_Translation((int)l_nK), m_oBody.m_oPose.f_Scale((int)l_nK), m_oBody.m_oPose.f_Rotation((int)l_nK)};
        m_fBlendMs = 0.0f;
    } else m_vFrom.clear();
    // from a walk into a run and back: the same foot goes on
    const auto l_fnSteps = [&](int l_iC) { return l_iC >= 0 && m_oDef.m_mapPace.count(m_oBody.m_vClips[(size_t)l_iC].m_strName) > 0; };
    const float l_fPart = l_fnSteps(m_iClip) && l_fnSteps(l_iI) ? m_fMs / std::max(1.0f, m_oBody.m_vClips[(size_t)m_iClip].m_fDuration * 1000.0f) : 0.0f;
    m_strClip = l_strClip;
    m_iClip = l_iI;
    m_fMs = l_fPart * m_oBody.m_vClips[(size_t)l_iI].m_fDuration * 1000.0f;
    m_fSpeed = 1.0f;
    m_fOverMs = 0.0f;
    m_bNocked = false;   // (a clip that starts with an arrow on the string says so at 0 ms)
    f_Pose();
    f_FireEvents(-1.0f, 0.0f);
    return true;
}

bool cActor3D::f_PaceTo(float l_fMetresPerS, float l_fLeast, float l_fMost) {
    const auto l_itP = m_oDef.m_mapPace.find(f_Playing());
    if (l_itP == m_oDef.m_mapPace.end() || l_itP->second <= 0.0f) return false;
    m_fSpeed = std::clamp(l_fMetresPerS / (l_itP->second * std::max(0.1f, m_fHeight)), l_fLeast, l_fMost);
    return true;
}

void cActor3D::f_Stop() {
    m_strClip.clear();
    m_iClip = -1;
    m_bNocked = false;
    m_vFrom.clear();
    m_vFlying.clear();
    m_vStuck.clear();
    m_fKnockLong = 0.0f;
}

bool cActor3D::f_Finished() const {
    if (m_iClip < 0) return true;
    const gltf::sAnimation& l_oA = m_oBody.m_vClips[(size_t)m_iClip];
    return !m_oDef.f_Loops(l_oA.m_strName) && m_fMs >= l_oA.m_fDuration * 1000.0f - 0.01f;
}

void cActor3D::f_Update(float l_fMs) {
    if (l_fMs < 0.0f) return;
    f_Fly(l_fMs);   // (first: an arrow let go in this step has flown only the rest of it)
    m_fKnockMs += l_fMs;
    if (m_iClip >= 0) {
        const gltf::sAnimation& l_oA = m_oBody.m_vClips[(size_t)m_iClip];
        const float l_fLong = l_oA.m_fDuration * 1000.0f, l_fFrom = m_fMs;
        const int l_iClip = m_iClip;
        m_fBlendMs += l_fMs;
        float l_fTo = m_fMs + l_fMs * m_fSpeed;
        if (m_oDef.f_Loops(l_oA.m_strName) && l_fLong > 0.0f && l_fTo >= l_fLong) {
            f_FireEvents(l_fFrom, l_fLong);
            l_fTo = std::fmod(l_fTo, l_fLong);
            m_fMs = l_fTo;
            f_Pose();
            if (m_iClip == l_iClip) f_FireEvents(-1.0f, l_fTo);
        } else {
            m_fMs = std::min(l_fTo, l_fLong);
            f_Pose();   // (first: an event's place is this moment's)
            f_FireEvents(l_fFrom, m_fMs);
        }
    }
    m_fOverMs = f_Finished() ? m_fOverMs + l_fMs : 0.0f;
    f_StepOn(l_fMs);
}

// To its target as the blow lands, and back (its data's "stepM" of the clip, about its "hitMs")
void cActor3D::f_StepOn(float l_fMs) {
    const std::string l_strClip = f_Playing();
    const auto l_itS = m_oDef.m_mapStepM.find(l_strClip);
    const int l_iHit = m_oDef.f_HitMs(l_strClip);
    const bool l_bIn = l_itS != m_oDef.m_mapStepM.end() && l_iHit >= 0 && m_fMs >= (float)l_iHit - 240.0f && m_fMs < (float)l_iHit + 120.0f && !f_Finished();
    const float l_fTo = l_bIn ? std::min(l_itS->second, m_fStepMost) : 0.0f;
    m_fStepM += (l_fTo - m_fStepM) * std::min(1.0f, l_fMs / (l_bIn ? 70.0f : 110.0f));
    if (std::fabs(l_fTo - m_fStepM) < 0.002f) m_fStepM = l_fTo;
    f_Stand(m_v3Feet, m_fYaw, m_fHeight / std::max(1e-4f, m_oDef.m_fScale));
}

void cActor3D::f_SkipTo(float l_fMs) {
    if (m_iClip < 0) return;
    m_fMs = std::clamp(l_fMs, 0.0f, m_oBody.m_vClips[(size_t)m_iClip].m_fDuration * 1000.0f);
    f_NockAt(m_fMs);
    f_Pose();
}

void cActor3D::f_JumpIn(float l_fMs) {
    if (m_iClip < 0) return;
    m_fBlendMs = l_fMs;
    f_SkipTo(l_fMs);
}

// ---- the blow ----

int cActor3D::f_LooseAtMs(const std::string& l_strClip) const {
    const auto l_itE = m_oDef.m_mapEvents.find(l_strClip);
    if (!m_spShot || l_itE == m_oDef.m_mapEvents.end()) return -1;
    for (const sActorEvent& l_oE : l_itE->second) if (l_oE.m_strDo == actor_do::g_pszRelease) return l_oE.m_iMs;
    return -1;
}

float cActor3D::f_FlightMs() const {
    const sActorShot& l_oS = m_oDef.m_oShot;
    const float l_fLeast = (float)std::max(1, l_oS.m_iFlightMs);
    if (l_oS.m_fSpeed <= 0.0f) return l_fLeast;
    return std::clamp(glm::length(m_v3Target - m_v3Feet) / l_oS.m_fSpeed * 1000.0f, l_fLeast, std::max(l_fLeast, (float)l_oS.m_iFlightMostMs));
}

int cActor3D::f_BlowMs(const std::string& l_strClip) const {
    const int l_iLoose = f_LooseAtMs(l_strClip);
    return l_iLoose >= 0 ? l_iLoose + (int)std::ceil(f_FlightMs()) : m_oDef.f_HitMs(l_strClip);
}

int cActor3D::f_HurryToBlow(int l_iMostMs, int l_iLooseMs) {
    const std::string l_strClip = f_Playing();
    const int l_iBlow = f_BlowMs(l_strClip), l_iLoose = f_LooseAtMs(l_strClip);
    if (l_iBlow < 0) return -1;
    const int l_iSkip = std::max(0, l_iLoose >= 0 ? l_iLoose - l_iLooseMs : l_iBlow - l_iMostMs);
    if (l_iSkip > 0) f_SkipTo((float)l_iSkip);
    m_fNextFlightMs = l_iLoose >= 0 ? (float)(l_iBlow - l_iLoose) : 0.0f;
    return l_iBlow - l_iSkip;
}

void cActor3D::f_SetTarget(const glm::vec3& l_v3Target) {
    if (glm::length(l_v3Target - m_v3Target) > 1.0f) m_vStuck.clear();   // (another target now)
    m_v3Target = l_v3Target;
}

void cActor3D::f_Knock(const glm::vec3& l_v3Push, float l_fLeanDeg, float l_fMs) {
    m_v3Knock = l_v3Push;
    m_fKnockLean = glm::radians(l_fLeanDeg);
    m_fKnockLong = l_fMs;
    m_fKnockMs = 0.0f;
}

// Most of the way at once (the freeze of the hit shows it), the rest quickly, then slowly back
float cActor3D::f_KnockNow() const {
    if (m_fKnockLong <= 0.0f || m_fKnockMs >= m_fKnockLong) return 0.0f;
    const float l_fT = m_fKnockMs / m_fKnockLong, l_fTop = 0.2f;
    if (l_fT < l_fTop) return 0.6f + 0.4f * l_fT / l_fTop;
    const float l_fBack = 1.0f - (l_fT - l_fTop) / (1.0f - l_fTop);
    return l_fBack * l_fBack * (3.0f - 2.0f * l_fBack);
}

void cActor3D::f_Seek(float l_fMs) {
    if (m_iClip < 0) return;
    m_fMs = std::clamp(l_fMs, 0.0f, m_oBody.m_vClips[(size_t)m_iClip].m_fDuration * 1000.0f);
    m_vFrom.clear();
    m_vFlying.clear();
    m_vStuck.clear();
    f_NockAt(m_fMs);
    f_Pose();
}

void cActor3D::f_NockAt(float l_fMs) {
    m_bNocked = false;
    const auto l_itE = m_oDef.m_mapEvents.find(f_Playing());
    if (l_itE != m_oDef.m_mapEvents.end())
        for (const sActorEvent& l_oE : l_itE->second) {   // the arrow as it is at that moment
            if ((float)l_oE.m_iMs > l_fMs) break;
            if (l_oE.m_strDo == actor_do::g_pszNock) m_bNocked = true;
            else if (l_oE.m_strDo == actor_do::g_pszRelease) m_bNocked = false;
        }
}

void cActor3D::f_Pose() {
    if (m_iClip < 0) return;
    const gltf::sAnimation& l_oA = m_oBody.m_vClips[(size_t)m_iClip];
    gltf::cPose& l_oP = m_oBody.m_oPose;
    l_oP.f_Reset();
    l_oP.f_BlendClip(l_oA, m_fMs / 1000.0f);
    const float l_fW = m_oDef.m_iBlendMs > 0 ? m_fBlendMs / (float)m_oDef.m_iBlendMs : 1.0f;
    if (!m_vFrom.empty() && l_fW < 1.0f) {
        const float l_fS = l_fW * l_fW * (3.0f - 2.0f * l_fW);
        for (size_t l_nK = 0; l_nK < m_vFrom.size(); l_nK++) {
            const sLocal& l_oF = m_vFrom[l_nK];
            const int l_iK = (int)l_nK;
            l_oP.f_SetLocal(l_iK, glm::mix(l_oF.m_v3T, l_oP.f_Translation(l_iK), l_fS), glm::normalize(glm::slerp(l_oF.m_qR, l_oP.f_Rotation(l_iK), l_fS)),
                            glm::mix(l_oF.m_v3S, l_oP.f_Scale(l_iK), l_fS));
        }
    }
    l_oP.f_UpdateWorld();
    for (sPart& l_oT : m_vAttached) {   // the weapon's own clip of the same name, if it has one
        l_oT.m_oPose.f_Reset();
        if (const gltf::sAnimation* l_pOwn = f_ClipByName(l_oT.m_vClips, l_oA.m_strName)) l_oT.m_oPose.f_BlendClip(*l_pOwn, m_fMs / 1000.0f);
        l_oT.m_oPose.f_UpdateWorld();
    }
}

// ---- events ----

void cActor3D::f_FireEvents(float l_fFrom, float l_fTo) {
    const auto l_itE = m_oDef.m_mapEvents.find(f_Playing());
    if (l_itE == m_oDef.m_mapEvents.end()) return;
    const std::vector<sActorEvent> l_vNow = l_itE->second;   // (a listener may change the clip or the data)
    for (const sActorEvent& l_oE : l_vNow) if ((float)l_oE.m_iMs > l_fFrom && (float)l_oE.m_iMs <= l_fTo) f_Do(l_oE, l_fTo - (float)l_oE.m_iMs);
}

// An arrow leaves the string, this long before the step's end: its tip ends in the target's skin, or it flies past
void cActor3D::f_Loose(float l_fLateMs) {
    glm::mat4 l_mat4On(1.0f);
    m_bNocked = false;
    if (!m_spShot || !f_OnString(l_mat4On)) return;
    sFlying l_oF;
    l_oF.m_v3From = glm::vec3(l_mat4On[3]);
    l_oF.m_v3Hit = m_v3Target;
    l_oF.m_bWide = m_bWide;
    l_oF.m_fFlightMs = m_fNextFlightMs > 0.0f ? std::exchange(m_fNextFlightMs, 0.0f) : std::ceil(f_FlightMs());
    const glm::vec3 l_v3Whole = m_v3Target - l_oF.m_v3From;
    const float l_fFar = glm::length(l_v3Whole), l_fLong = m_fShotLong * m_fHeight * m_oDef.m_oShot.m_fScale;
    const glm::vec3 l_v3Way = l_fFar > 1e-4f ? l_v3Whole / l_fFar : glm::vec3(0.0f, 0.0f, 1.0f);
    if (m_bWide) {
        const glm::vec3 l_v3Side = glm::cross(l_v3Way, glm::vec3(0.0f, 1.0f, 0.0f));
        l_oF.m_v3To = l_oF.m_v3From + l_v3Whole * 2.0f + l_v3Side * (0.9f * m_fHeight);
        l_oF.m_fFlightMs *= 2.0f;
    } else l_oF.m_v3To = l_oF.m_v3From + l_v3Way * std::max(l_fFar * 0.3f, l_fFar - l_fLong * 0.7f);
    l_oF.m_fMs = l_oF.m_fTrailMs = l_fLateMs;
    m_vFlying.push_back(l_oF);
}

void cActor3D::f_Do(const sActorEvent& l_oE, float l_fLateMs) {
    if (l_oE.m_strDo == actor_do::g_pszNock) { m_bNocked = m_spShot != nullptr; return; }
    if (l_oE.m_strDo == actor_do::g_pszRelease) { f_Loose(l_fLateMs); return; }
    sActorCue l_oC;
    l_oC.m_eKind = l_oE.m_strDo == actor_do::g_pszSound ? sActorCue::eKind::Sound : sActorCue::eKind::Fx;
    l_oC.m_strName = l_oE.m_strName;
    const std::string& l_strOn = l_oE.m_strOn.empty() ? m_oDef.m_strFxAt : l_oE.m_strOn;
    if (!f_Point(l_strOn, l_oE.m_v3At, l_oC.m_v3At)) l_oC.m_v3At = f_FxPoint();
    if (l_oE.m_bFollow) { l_oC.m_strFollow = l_strOn; l_oC.m_v3Offset = l_oE.m_v3At; }
    l_oC.m_fScale = l_oE.m_fScale;
    l_oC.m_fTurn = l_oE.m_fTurn;
    f_Tell(l_oC);
}

glm::vec3 cActor3D::f_FlightPoint(const sFlying& l_oF, float l_fMs) const {
    const float l_fT = std::clamp(l_fMs / l_oF.m_fFlightMs, 0.0f, 1.0f);
    return glm::mix(l_oF.m_v3From, l_oF.m_v3To, l_fT) + glm::vec3(0.0f, m_oDef.m_oShot.m_fArc * 4.0f * l_fT * (1.0f - l_fT), 0.0f);
}

void cActor3D::f_Fly(float l_fMs) {
    std::vector<sActorCue> l_vTell;   // (told after: a listener may look at the actor)
    const sActorShot& l_oS = m_oDef.m_oShot;
    for (sStuck& l_oT : m_vStuck) l_oT.m_fMs += l_fMs;
    m_vStuck.erase(std::remove_if(m_vStuck.begin(), m_vStuck.end(), [&](const sStuck& l_oT) { return l_oT.m_fMs >= (float)l_oS.m_iStickMs; }), m_vStuck.end());
    for (sFlying& l_oF : m_vFlying) {
        l_oF.m_fMs += l_fMs;
        l_oF.m_fTrailMs += l_fMs;
        const bool l_bThere = l_oF.m_fMs >= l_oF.m_fFlightMs;
        while (!l_oS.m_strTrailFx.empty() && l_oF.m_fTrailMs >= (float)l_oS.m_iTrailEveryMs) {
            l_oF.m_fTrailMs -= (float)l_oS.m_iTrailEveryMs;
            sActorCue l_oC;
            l_oC.m_strName = l_oS.m_strTrailFx;
            l_oC.m_v3At = f_FlightPoint(l_oF, l_oF.m_fMs - l_oF.m_fTrailMs + l_fMs);   // (it is seen a frame later: the arrow is there then)
            l_vTell.push_back(l_oC);
        }
        if (!l_bThere || l_oF.m_bWide) continue;
        if (l_oS.m_iStickMs > 0) m_vStuck.push_back({l_oF.m_v3To - l_oF.m_v3Hit, l_oF.m_v3To - f_FlightPoint(l_oF, l_oF.m_fFlightMs - 8.0f), 0.0f});
        sActorCue l_oC;
        l_oC.m_bOnTarget = true;
        l_oC.m_v3At = l_oF.m_v3Hit;
        l_oC.m_strName = l_oS.m_strHitFx;
        l_vTell.push_back(l_oC);   // (it has landed, with or without an effect of its own)
        l_oC.m_eKind = sActorCue::eKind::Sound;
        l_oC.m_strName = l_oS.m_strHitSound;
        if (!l_oC.m_strName.empty()) l_vTell.push_back(l_oC);
    }
    m_vFlying.erase(std::remove_if(m_vFlying.begin(), m_vFlying.end(), [](const sFlying& l_oF) { return l_oF.m_fMs >= l_oF.m_fFlightMs; }), m_vFlying.end());
    for (const sActorCue& l_oC : l_vTell) f_Tell(l_oC);
}

// ---- places ----

void cActor3D::f_Stand(const glm::vec3& l_v3Feet, float l_fYaw, float l_fHeight) {
    m_fHeight = l_fHeight * m_oDef.m_fScale;
    m_v3Feet = l_v3Feet;
    m_fYaw = l_fYaw;
    m_mat4Place = glm::translate(glm::mat4(1.0f), l_v3Feet + glm::vec3(std::sin(l_fYaw), 0.0f, std::cos(l_fYaw)) * m_fStepM);
    if (const float l_fK = f_KnockNow(); l_fK > 0.0f) {   // hit: pushed, and leaning that way from the feet
        m_mat4Place = glm::translate(glm::mat4(1.0f), m_v3Knock * l_fK) * m_mat4Place;
        const glm::vec3 l_v3Over = glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), m_v3Knock);
        if (glm::length(l_v3Over) > 1e-5f) m_mat4Place = glm::rotate(m_mat4Place, m_fKnockLean * l_fK, glm::normalize(l_v3Over));
    }
    m_mat4Place = glm::rotate(m_mat4Place, l_fYaw + glm::radians(m_oDef.m_fTurn), glm::vec3(0.0f, 1.0f, 0.0f));
    if (m_v2Tilt != glm::vec2(0.0f)) {
        m_mat4Place = glm::translate(m_mat4Place, glm::vec3(0.0f, 0.5f * l_fHeight, 0.0f));
        m_mat4Place = glm::rotate(m_mat4Place, m_v2Tilt.x, glm::vec3(1.0f, 0.0f, 0.0f));
        m_mat4Place = glm::rotate(m_mat4Place, m_v2Tilt.y, glm::vec3(0.0f, 0.0f, 1.0f));
        m_mat4Place = glm::translate(m_mat4Place, glm::vec3(0.0f, -0.5f * l_fHeight, 0.0f));
    }
    m_mat4Place = glm::scale(m_mat4Place, glm::vec3(m_fHeight));
}

glm::mat4 cActor3D::f_AttachMatrix(size_t l_nI) const {
    const sActorAttach& l_oT = m_oDef.m_vAttach[l_nI];
    const int l_iBone = m_vAttached[l_nI].m_iBone;
    glm::mat4 l_mat4M = l_iBone >= 0 ? f_NoScale(m_oBody.m_oPose.f_World(l_iBone)) : glm::mat4(1.0f);
    l_mat4M = glm::translate(l_mat4M, l_oT.m_v3At);
    l_mat4M = l_mat4M * glm::mat4_cast(glm::quat(glm::radians(l_oT.m_v3Turn)));
    return glm::scale(l_mat4M, glm::vec3(l_oT.m_fScale));
}

bool cActor3D::f_PlaceMatrix(const std::string& l_strPlace, glm::mat4& l_mat4Out) const {
    const size_t l_nColon = l_strPlace.find(':');
    const std::string l_strFirst = l_strPlace.substr(0, l_nColon);
    for (size_t l_nI = 0; l_nI < m_oDef.m_vAttach.size() && l_nI < m_vAttached.size(); l_nI++) {
        if (m_oDef.m_vAttach[l_nI].m_strName != l_strFirst) continue;
        l_mat4Out = f_AttachMatrix(l_nI);
        if (l_nColon == std::string::npos) return true;
        const sPart& l_oP = m_vAttached[l_nI];
        const int l_iN = l_oP.m_spModel ? gltf::f_NodeByName(*l_oP.m_spModel, l_strPlace.substr(l_nColon + 1)) : -1;
        if (l_iN < 0) return false;
        l_mat4Out = l_mat4Out * f_NoScale(l_oP.m_oPose.f_World(l_iN));
        return true;
    }
    const int l_iN = gltf::f_NodeByName(*m_oBody.m_spModel, l_strPlace);
    if (l_iN < 0) return false;
    l_mat4Out = f_NoScale(m_oBody.m_oPose.f_World(l_iN));
    return true;
}

bool cActor3D::f_Point(const std::string& l_strPlace, const glm::vec3& l_v3Offset, glm::vec3& l_v3Out) const {
    glm::mat4 l_mat4M(1.0f);
    if (l_strPlace.empty() || !f_PlaceMatrix(l_strPlace, l_mat4M)) return false;
    l_v3Out = glm::vec3(m_mat4Place * l_mat4M * glm::vec4(l_v3Offset, 1.0f));
    return true;
}

float cActor3D::f_Tall() const {
    glm::vec3 l_v3Low(0.0f), l_v3High(0.0f);
    return m_oBody.m_oPose.f_Bounds(l_v3Low, l_v3High) ? l_v3High.y * m_fHeight : m_fHeight;
}

glm::vec3 cActor3D::f_FxPoint() const {
    glm::vec3 l_v3P(0.0f);
    return f_Point(m_oDef.m_strFxAt, glm::vec3(0.0f), l_v3P) ? l_v3P : glm::vec3(m_mat4Place * glm::vec4(0.0f, 0.55f, 0.0f, 1.0f));
}

std::vector<std::string> cActor3D::f_Places() const {
    std::vector<std::string> l_vOut;
    auto l_fnBones = [&](const gltf::sModel& l_oM, const std::string& l_strBefore) {
        for (const gltf::sNode& l_oN : l_oM.m_vNodes) if (l_oN.m_iMesh < 0 && !l_oN.m_strName.empty()) l_vOut.push_back(l_strBefore + l_oN.m_strName);
    };
    l_fnBones(*m_oBody.m_spModel, std::string());
    for (size_t l_nI = 0; l_nI < m_vAttached.size(); l_nI++) {
        l_vOut.push_back(m_oDef.m_vAttach[l_nI].m_strName);
        if (m_vAttached[l_nI].m_spModel) l_fnBones(*m_vAttached[l_nI].m_spModel, m_oDef.m_vAttach[l_nI].m_strName + ":");
    }
    return l_vOut;
}

// The arrow's +Z along `way`, its end at `at`
glm::mat4 cActor3D::f_ShotMatrix(const glm::vec3& l_v3At, const glm::vec3& l_v3Way) const {
    const glm::vec3 l_v3Z = glm::length(l_v3Way) > 1e-6f ? glm::normalize(l_v3Way) : glm::vec3(0.0f, 0.0f, 1.0f);
    const glm::vec3 l_v3Side = glm::normalize(glm::cross(std::fabs(l_v3Z.y) > 0.99f ? glm::vec3(1.0f, 0.0f, 0.0f) : glm::vec3(0.0f, 1.0f, 0.0f), l_v3Z));
    const glm::mat4 l_mat4M(glm::vec4(l_v3Side, 0.0f), glm::vec4(glm::cross(l_v3Z, l_v3Side), 0.0f), glm::vec4(l_v3Z, 0.0f), glm::vec4(l_v3At, 1.0f));
    return glm::scale(l_mat4M, glm::vec3(m_fHeight * m_oDef.m_oShot.m_fScale));
}

bool cActor3D::f_OnString(glm::mat4& l_mat4Out) const {
    glm::vec3 l_v3End(0.0f), l_v3Rest(0.0f);
    if (!f_Point(m_oDef.m_oShot.m_strOn, m_oDef.m_oShot.m_v3At, l_v3End) || !f_Point(m_oDef.m_oShot.m_strToward, glm::vec3(0.0f), l_v3Rest)) return false;
    l_mat4Out = f_ShotMatrix(l_v3End, l_v3Rest - l_v3End);
    return true;
}

void cActor3D::f_ShowPart(const std::string& l_strName, bool l_bShow) {
    for (size_t l_nI = 0; l_nI < m_vAttached.size(); l_nI++) if (m_oDef.m_vAttach[l_nI].m_strName == l_strName) m_vAttached[l_nI].m_bShown = l_bShow;
}

void cActor3D::f_Draw(cIRenderer* l_pRen, const glm::vec4& l_v4Tint, int l_iFogKind) const {
    glm::vec4 l_v4Now = l_v4Tint;
    if (m_oDef.m_iFadeMs > 0 && m_fOverMs > 0.0f && f_Playing() == state::g_pszDie) l_v4Now.a *= std::max(0.0f, 1.0f - m_fOverMs / (float)m_oDef.m_iFadeMs);
    if (!l_pRen || l_v4Now.a <= 0.0f) return;
    auto l_fnDraw = [&](const std::shared_ptr<const gltf::sModel>& l_spM, const gltf::cPose& l_oPose, const glm::mat4& l_mat4M, int l_iSmooth = 0, float l_fAlpha = 1.0f) {
        if (!l_spM) return;
        sWorldModel l_oW;
        l_oW.m_spModel = l_spM;
        l_oW.m_pPose = &l_oPose;
        std::copy_n(glm::value_ptr(l_mat4M), 16, l_oW.m_arrPlace);
        std::copy_n(glm::value_ptr(l_v4Now), 4, l_oW.m_arrTint);
        l_oW.m_arrTint[3] *= l_fAlpha;
        l_oW.m_iFogKind = l_iFogKind;
        l_oW.m_iSmooth = l_iSmooth;   // (the body only: a blade stays sharp)
        l_oW.m_fRim = m_oDef.m_fRim;
        l_oW.m_fSoft = m_oDef.m_fSoft;
        l_oW.m_fShine = m_oDef.m_fShine;
        l_oW.m_fSkin = m_oDef.m_fSkin;
        l_oW.m_fWet = m_oDef.m_fWet;
        l_pRen->f_DrawWorldModel(l_oW);
    };
    l_fnDraw(m_oBody.m_spModel, m_oBody.m_oPose, m_mat4Place, m_oDef.m_iSmooth);
    for (size_t l_nI = 0; l_nI < m_vAttached.size(); l_nI++) if (m_vAttached[l_nI].m_bShown) l_fnDraw(m_vAttached[l_nI].m_spModel, m_vAttached[l_nI].m_oPose, m_mat4Place * f_AttachMatrix(l_nI));
    glm::mat4 l_mat4On(1.0f);
    if (m_bNocked && f_OnString(l_mat4On)) l_fnDraw(m_spShot, m_oShotPose, l_mat4On);
    for (const sStuck& l_oT : m_vStuck)   // (it moves with the target; gone softly)
        l_fnDraw(m_spShot, m_oShotPose, f_ShotMatrix(m_v3Target + l_oT.m_v3Off, l_oT.m_v3Way), 0, std::min(1.0f, ((float)m_oDef.m_oShot.m_iStickMs - l_oT.m_fMs) / 150.0f));
    for (const sFlying& l_oF : m_vFlying) {
        const glm::vec3 l_v3Now = f_FlightPoint(l_oF, l_oF.m_fMs), l_v3Before = f_FlightPoint(l_oF, l_oF.m_fMs - 8.0f);
        const glm::vec3 l_v3Way = l_oF.m_fMs > 8.0f ? l_v3Now - l_v3Before : f_FlightPoint(l_oF, l_oF.m_fMs + 8.0f) - l_v3Now;
        l_fnDraw(m_spShot, m_oShotPose, f_ShotMatrix(l_v3Now, l_v3Way));
    }
}

}  // namespace toms
