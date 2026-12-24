// hero_approach.h -- a close weapon's way to its monster and back (docs/gameplay/41 §4; the owner, 2026-12-24): the hero
// crouches, jumps to the monster in an arc, lands in front of its body, stays for the play, and jumps back to his spot.
//
// Pure logic: no drawing, no fight. The battle makes it once, gives it the rules (battle.json "commands" "jump"), starts it at a
// monster and lets him leave; each frame it moves on by the fight's time and says how far he is from one place to the other. The
// places are the battle's (metres on a 3D stage, pixels on the 2D screen).
#pragma once

#include "json_fwd.h"

#include <glm/glm.hpp>

namespace toms {

struct sApproachRules {
    int m_iCrouchMs = 250, m_iJumpMs = 350, m_iLandMs = 150;
    int m_iStayMs = 120;             // after the action, before he jumps back
    int m_iBackMs = 350;
    float m_fArc = 0.8f;             // metres up at the middle of the jump
    float m_fGap = 0.75f;            // he lands this far from the monster's middle...
    float m_fGapPerHeight = 0.3f;    // ...and this much more for each metre of its height
    float m_fFront = 0.5f;           // 0: on the straight way to it, 1: right in front of it
    float m_fStepM = 0.25f;          // his attack's own step forward is at most this while he is there
};
sApproachRules f_ApproachRulesFromJson(const nlohmann::json& l_jJump);

enum class eApproachPhase { Home, Crouch, Jump, Land, There, Back };

class cHeroApproach {
public:
    static constexpr int g_iHome = -1;

    void f_SetRules(const sApproachRules& l_oRules) { m_oRules = l_oRules; }
    const sApproachRules& f_Rules() const { return m_oRules; }
    void f_Reset();                              // a new fight: at home

    void f_Start(int l_iFoe);                    // to this monster; from another one when he is already there
    void f_Leave();                              // the action is over: back home, stayMs from now
    void f_Update(int l_iDtMs);

    eApproachPhase f_Phase() const { return m_ePhase; }
    bool f_On() const { return m_ePhase != eApproachPhase::Home; }
    bool f_There() const { return m_ePhase == eApproachPhase::There; }
    bool f_Moving() const { return f_On() && !f_There(); }
    int f_Foe() const { return m_iTo != g_iHome ? m_iTo : m_iFrom; }   // the monster he is at, goes to or comes from

    int f_From() const { return m_iFrom; }       // between which places: a monster's index, or g_iHome
    int f_To() const { return m_iTo; }
    float f_Way() const;                         // 0..1 from f_From to f_To
    float f_Up() const;                          // 0..1 of the arc
    float f_CameraWay() const;                   // 0..1, smooth over the jump and the landing: the camera follows a little later

    // Where he stands in front of a monster: its feet and height, his own spot, and the way the monsters look
    glm::vec3 f_Spot(const glm::vec3& l_v3Home, const glm::vec3& l_v3Foe, float l_fFoeHeight, const glm::vec3& l_v3Front) const;

private:
    int f_PhaseMs() const;
    void f_Next();

    sApproachRules m_oRules;
    eApproachPhase m_ePhase = eApproachPhase::Home;
    int m_iFrom = g_iHome, m_iTo = g_iHome;
    int m_iMs = 0;                               // into the phase
    int m_iLeaveMs = -1;                         // There: this long until he goes back (-1: he stays)
};

}  // namespace toms
