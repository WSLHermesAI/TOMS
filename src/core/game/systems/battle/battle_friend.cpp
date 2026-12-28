// battle_friend.cpp -- see battle_friend.h.
#include "battle_friend.h"

#include "actor3d.h"
#include "actor_cast.h"
#include "game_names.h"
#include "tower_names.h"
#include "tower_run.h"   // toms::sTowerFriend

#include <algorithm>
#include <cmath>

namespace toms {
namespace {
constexpr int g_iCallMs = 1800;          // hopping and pointing, this long
constexpr float g_fBehind = 0.55f, g_fAside = 0.85f;   // metres from the hero: away from the monster, and to his left
}  // namespace

cBattleFriend::cBattleFriend() = default;
cBattleFriend::~cBattleFriend() = default;

void cBattleFriend::f_Start(const sTowerFriend* l_pFriend) {
    m_bHere = l_pFriend != nullptr;
    m_bHelped = m_bCallDue = false;
    m_iCallMs = m_iStepMs = 0;
    m_strActor = l_pFriend ? l_pFriend->m_strActor : std::string();
    m_strWord = l_pFriend ? l_pFriend->m_strWord : std::string();
    m_fHeight = l_pFriend ? l_pFriend->m_fHeight : m_fHeight;
    m_iEarlyMs = l_pFriend ? l_pFriend->m_iEarlyMs : 0;
}

int cBattleFriend::f_SeeAttack() {
    if (!m_bHere || m_bHelped || m_iEarlyMs <= 0) return 0;
    m_bHelped = m_bCallDue = true;
    return m_iEarlyMs;
}

bool cBattleFriend::f_CallNow(bool l_bSeen) {
    if (!m_bCallDue || !l_bSeen) return false;
    m_bCallDue = false;
    m_iCallMs = g_iCallMs;
    return true;
}

void cBattleFriend::f_Draw(cActorCast& l_oCast, cIRenderer* l_pRen, const sBattleFriendFrame& l_oF) {
    const int l_iMs = std::min(100, m_iStepMs);
    m_iStepMs = 0;
    const sActorDef* l_pDef = m_bHere && l_oCast.f_On() ? l_oCast.f_Book().f_Find(m_strActor) : nullptr;
    if (!l_oCast.f_Ready(l_pDef)) { m_upActor.reset(); return; }
    if (!m_upActor || m_strMade != m_strActor) { m_upActor = l_oCast.f_Make(*l_pDef); m_strMade = m_strActor; }
    if (!m_upActor) return;
    m_iCallMs = std::max(0, m_iCallMs - l_iMs);
    m_upActor->f_Play(l_oF.m_bWon ? state::g_pszCheer : m_iCallMs > 0 ? state::g_pszHopClip : state::g_pszIdle, false);
    const glm::vec2 l_v2To(l_oF.m_v3Foe.x - l_oF.m_v3Hero.x, l_oF.m_v3Foe.z - l_oF.m_v3Hero.z);
    const float l_fFar = std::max(0.01f, glm::length(l_v2To));
    const glm::vec2 l_v2Dir = l_v2To / l_fFar;
    const glm::vec3 l_v3At = l_oF.m_v3Hero + glm::vec3(-l_v2Dir.x * g_fBehind + l_v2Dir.y * g_fAside, 0.0f, -l_v2Dir.y * g_fBehind - l_v2Dir.x * g_fAside);
    m_upActor->f_Stand(l_v3At, std::atan2(l_oF.m_v3Foe.x - l_v3At.x, l_oF.m_v3Foe.z - l_v3At.z), l_oF.m_fHeroTall * m_fHeight);
    m_upActor->f_Update((float)l_iMs);
    m_upActor->f_Draw(l_pRen, glm::vec4(1.0f));
}

}  // namespace toms
