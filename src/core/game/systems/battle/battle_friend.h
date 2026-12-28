// battle_friend.h -- who climbs along, in a fight (docs/gameplay/49 §6.4: Nia): stands behind the hero, and once a fight sees a
// monster's special attack coming before it comes, so there is more time to answer it. An object of its own: the battle tells it when
// a fight starts and when a special attack is on its way, and draws it.
#pragma once

#include <glm/glm.hpp>

#include <memory>
#include <string>

class cIRenderer;

namespace toms {
class cActor3D;
class cActorCast;
struct sTowerFriend;

struct sBattleFriendFrame {
    glm::vec3 m_v3Hero{0.0f}, m_v3Foe{0.0f};   // the hero's place and his monster's
    float m_fHeroTall = 1.8f;
    bool m_bWon = false;                       // the fight is won: glad with him
};

class cBattleFriend {
public:
    cBattleFriend();
    ~cBattleFriend();
    void f_Start(const sTowerFriend* l_pFriend);   // a fight starts (null: the hero is alone)
    // A special attack is on its way: how much later it lands because it was seen early (0: no help, or it was given already)
    int f_SeeAttack();
    bool f_CallNow(bool l_bSeen);   // true once, when their call can be read (l_bSeen: nothing covers the picture)
    const std::string& f_Word() const { return m_strWord; }   // the text key of what they call
    bool f_Here() const { return m_bHere; }
    void f_Step(int l_iDtMs) { m_iStepMs += l_iDtMs; }
    void f_Draw(cActorCast& l_oCast, cIRenderer* l_pRen, const sBattleFriendFrame& l_oF);

private:
    std::unique_ptr<cActor3D> m_upActor;
    std::string m_strActor, m_strMade, m_strWord;
    float m_fHeight = 0.7f;
    int m_iEarlyMs = 0, m_iCallMs = 0, m_iStepMs = 0;   // calling out, this much longer; the time since the last picture
    bool m_bHere = false, m_bHelped = false, m_bCallDue = false;
};

}  // namespace toms
