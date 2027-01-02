// walk_hero3d.cpp -- see walk_hero3d.h.
#include "walk_hero3d.h"

#include "actor3d.h"
#include "actor_cast.h"
#include "game_names.h"   // toms::state

#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <cmath>

namespace toms {
namespace {
constexpr float g_fJump = 2.5f;          // metres: farther than this he was put there (a stair, a door): no walk
constexpr float g_fStillMs = 120.0f;     // his legs stop this long after he does (a held arrow steps again sooner)
constexpr float g_fRunFrom = 2.6f, g_fWalkFrom = 2.2f;   // metres a second: above the first he runs, below the second he walks again
}  // namespace

cWalkHero3D::cWalkHero3D() = default;
cWalkHero3D::~cWalkHero3D() = default;

void cWalkHero3D::f_Move(const sWalkHeroFrame& l_oF, float l_fMs) {
    const float l_fS = l_fMs / 1000.0f;
    const glm::vec3 l_v3To = l_oF.m_v3At - m_v3Feet;
    const float l_fFar = glm::length(l_v3To);
    if (l_oF.m_bEased || l_fFar > g_fJump || l_oF.m_strFloor != m_strFloor) m_v3Feet = l_oF.m_v3At;
    else if (l_fFar > 1e-4f) m_v3Feet += l_v3To / l_fFar * std::min(l_fFar, l_fS * std::max(4.5f, l_fFar * 7.0f));
    const glm::vec3 l_v3Went = m_v3Feet - m_v3Before;
    const float l_fWent = glm::length(l_v3Went);
    const bool l_bWalked = l_fMs > 0.0f && l_fWent > 0.002f && l_fWent < g_fJump && l_oF.m_strFloor == m_strFloor;
    m_fStillMs = l_bWalked ? 0.0f : m_fStillMs + l_fMs;
    if (l_bWalked) m_fSpeed += (l_fWent / l_fS - m_fSpeed) * std::min(1.0f, l_fS * 12.0f);
    // turned the way he goes, the short way round; a new way asked for turns him also where a wall or a monster stops him
    if (l_oF.m_bEased || l_oF.m_fFaceYaw != m_fFaceWas) m_fYawTo = l_oF.m_fFaceYaw;
    else if (l_bWalked) m_fYawTo = std::atan2(l_v3Went.x, l_v3Went.z);
    m_fFaceWas = l_oF.m_fFaceYaw;
    m_fYaw += std::remainder(m_fYawTo - m_fYaw, glm::two_pi<float>()) * (l_oF.m_bTurned ? 1.0f : std::min(1.0f, l_fS * 16.0f));
    m_v3Before = m_v3Feet;
    m_strFloor = l_oF.m_strFloor;
}

bool cWalkHero3D::f_Draw(cActorCast& l_oCast, cIRenderer* l_pRen, const sWalkHeroFrame& l_oF) {
    const sActorDef* l_pDef = l_oF.m_strActor.empty() ? l_oCast.f_Hero(l_oF.m_strWeapon, !l_oF.m_bNear) : l_oCast.f_On() ? l_oCast.f_Book().f_Find(l_oF.m_strActor) : nullptr;
    m_bOn = l_oCast.f_Ready(l_pDef);
    if (!m_bOn) { m_upActor.reset(); return false; }
    if (!m_upActor || m_strMade != l_pDef->m_strName) {
        m_upActor = l_oCast.f_Make(*l_pDef);
        m_bOn = m_upActor != nullptr;
        if (!m_bOn) return false;
        m_strMade = l_pDef->m_strName;
        m_v3Feet = m_v3Before = l_oF.m_v3At;
        m_fFaceWas = l_oF.m_fFaceYaw;
        if (l_oF.m_bEased) m_fYaw = l_oF.m_fFaceYaw;
    }
    const float l_fMs = m_dClockMs < 0.0 ? 0.0f : (float)std::clamp(l_oF.m_dClockMs - m_dClockMs, 0.0, 100.0);
    m_dClockMs = l_oF.m_dClockMs;
    f_Move(l_oF, l_fMs);
    const bool l_bGoing = m_fStillMs < g_fStillMs && m_fSpeed > 0.05f;
    const bool l_bRun = m_fSpeed >= (m_upActor->f_Clip() == state::g_pszRun ? g_fWalkFrom : g_fRunFrom);
    const bool l_bActs = !l_oF.m_strClip.empty() && m_upActor->f_Has(l_oF.m_strClip);
    if (l_bActs) { if (m_upActor->f_Clip() != l_oF.m_strClip) m_upActor->f_Play(l_oF.m_strClip, true); }
    else m_upActor->f_Play(!l_bGoing ? state::g_pszIdle : l_bRun ? state::g_pszRun : state::g_pszWalk, false);
    if (!l_bGoing) m_fSpeed = 0.0f;
    m_upActor->f_Stand(m_v3Feet, m_fYaw, l_oF.m_fHeight);
    if (l_bGoing && !l_bActs) m_upActor->f_PaceTo(m_fSpeed, 0.6f, 1.6f);   // (his feet do not slide)
    m_upActor->f_Update(l_fMs);
    m_upActor->f_Draw(l_pRen, glm::vec4(1.0f, 1.0f, 1.0f, l_oF.m_fAlpha));
    return true;
}

}  // namespace toms
