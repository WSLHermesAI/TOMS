// walk_friend.cpp -- see walk_friend.h.
#include "walk_friend.h"

#include "actor_cast.h"
#include "tower_run.h"   // toms::sTowerFriend

#include <cstdlib>

namespace toms {

void cWalkFriend::f_Follow(const sWalkFriendFrame& l_oF) {
    const glm::ivec2 l_v2Step = l_oF.m_v2Hero - m_v2Hero;
    if (l_oF.m_strFloor != m_strFloor || std::abs(l_v2Step.x) > 1 || std::abs(l_v2Step.y) > 1) {   // a floor entered, a jump: beside him
        m_v2At = l_oF.m_v2Hero;
        for (const glm::ivec2& l_v2D : {glm::ivec2(-1, 0), glm::ivec2(1, 0), glm::ivec2(0, 1), glm::ivec2(0, -1)})
            if (l_oF.m_fnFree && l_oF.m_fnFree(l_oF.m_v2Hero.x + l_v2D.x, l_oF.m_v2Hero.y + l_v2D.y)) { m_v2At = l_oF.m_v2Hero + l_v2D; break; }
    } else if (l_v2Step != glm::ivec2(0)) m_v2At = m_v2Hero;   // the tile he just left
    m_strFloor = l_oF.m_strFloor;
    m_v2Hero = l_oF.m_v2Hero;
}

void cWalkFriend::f_Draw(cActorCast& l_oCast, cIRenderer* l_pRen, const sWalkFriendFrame& l_oF) {
    if (!l_oF.m_pFriend) { m_strFloor.clear(); return; }
    f_Follow(l_oF);
    if (m_v2At == m_v2Hero) return;   // (no free tile beside him yet)
    sWalkHeroFrame l_oW;
    l_oW.m_strActor = l_oF.m_pFriend->m_strActor;
    l_oW.m_strFloor = l_oF.m_strFloor;
    l_oW.m_v3At = glm::vec3((float)m_v2At.x + 0.5f, 0.0f, (float)m_v2At.y + 0.55f);
    l_oW.m_v3At.y = l_oF.m_fnGround ? l_oF.m_fnGround(l_oW.m_v3At.x, l_oW.m_v3At.z) : 0.0f;
    l_oW.m_fHeight = l_oF.m_fHeroHeight * l_oF.m_pFriend->m_fHeight;
    l_oW.m_dClockMs = l_oF.m_dClockMs;
    m_oFigure.f_Draw(l_oCast, l_pRen, l_oW);
}

}  // namespace toms
