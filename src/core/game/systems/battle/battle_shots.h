// battle_shots.h -- the battle camera's standing shots (docs/gameplay/41 §5; the owner, 2026-12-24): while the hero shoots (a
// bow, a staff, any spell) the camera stays behind his shoulder and looks at the monster, or at the middle of the group,
// far enough back to hold all of it. While he jumps in with a close weapon (§4) it goes to him, follows him, and stays low at
// his side with both of them in the picture.
//
// Pure logic: no drawing, no fight. The battle makes it once, gives it the rules (battle.json "commands" "shoot"
// and "jump" "camera"), starts and
// releases a shot, and each frame asks for the view from where everyone stands. The shot takes the place of the stage's
// own view: close-ups, introductions, slow motion and shakes still go on top of it (f_Battle3DCamera).
#pragma once

#include "json_fwd.h"

#include <glm/glm.hpp>

#include <vector>

namespace toms {

struct sShotRules {
    int m_iInMs = 350, m_iBackMs = 300;   // the way behind him, the way back
    int m_iHoldMs = 450;                  // it stays this long after the action: its last hit is seen
    float m_fDistance = 3.8f;             // metres behind him
    float m_fHeight = 1.2f;               // the eye's height, times his
    float m_fDeg = 26.0f;                 // round to his side, so he does not cover the target
    float m_fPushIn = 0.5f;               // metres nearer at a full pull of the bow
    float m_fMargin = 0.12f;              // free at each edge of the picture round the targets (a share of its half)
    float m_fMaxBack = 5.0f;              // metres it may move back to hold them all
    float m_fReduced = 0.4f;              // "Reduce effects": this share of the way
    float m_fLookUp = 0.0f;               // beside him: it looks this many metres higher, room over their heads for the play's marks
};
sShotRules f_ShotRulesFromJson(const nlohmann::json& l_jShoot);

struct sShotSubject {
    glm::vec3 m_v3Feet{0.0f};
    float m_fHeight = 1.8f;
};

struct sShotView {
    glm::vec3 m_v3Eye{0.0f}, m_v3Look{0.0f};
};

enum class eShotKind { Behind, Beside };   // he shoots; he is at the monster

class cBattleShots {
public:
    void f_SetRules(const sShotRules& l_oBehind, const sShotRules& l_oBeside) { m_oBehind = l_oBehind; m_oBeside = l_oBeside; }
    void f_Reset();                                       // a new fight: the stage's own view at once

    void f_Start(const std::vector<int>& l_vTargets, eShotKind l_eKind = eShotKind::Behind);   // on these monsters (by index)
    void f_Turn(const std::vector<int>& l_vTargets);      // the same shot turns to others (its monster fell, the move goes on)
    void f_Release(bool l_bNow = false);                  // back to the stage's view, after holdMs or now
    // pull: 0..1, how far the bow is pulled: the camera comes slowly nearer
    void f_Update(int l_iDtMs, float l_fPull);

    eShotKind f_Kind() const { return m_eKind; }
    bool f_On() const { return m_bOn; }                   // started and not released
    bool f_Still() const { return m_bOn && m_bStill; }    // there since the last frame: what is on the screen stays where it is
    float f_Weight(bool l_bReduced) const;                // 0: the stage's view, 1: the shot
    const std::vector<int>& f_Targets() const { return m_vTargets; }
    const std::vector<int>& f_TargetsBefore() const { return m_vBefore; }

    // The view from where they stand. tan: half the picture, across and up, at one metre; before: the targets it turns from.
    sShotView f_View(const sShotSubject& l_oHero, const std::vector<sShotSubject>& l_vTargets, const std::vector<sShotSubject>& l_vBefore, const glm::vec2& l_v2Tan) const;
    // Beside: from the hero on his spot (way 0) to him in front of the monster (way 1)
    sShotView f_ViewBeside(const sShotSubject& l_oHome, const sShotSubject& l_oThere, const sShotSubject& l_oFoe, float l_fWay, const glm::vec2& l_v2Tan) const;

private:
    const sShotRules& f_Rules() const { return m_eKind == eShotKind::Beside ? m_oBeside : m_oBehind; }
    sShotView f_Behind(const sShotSubject& l_oHero, const std::vector<sShotSubject>& l_vTargets, const glm::vec2& l_v2Tan) const;

    sShotRules m_oBehind, m_oBeside;
    eShotKind m_eKind = eShotKind::Behind;
    std::vector<int> m_vTargets, m_vBefore;
    bool m_bOn = false, m_bStill = false;
    int m_iHoldMs = -1;     // released: this long until it goes back (-1: not released)
    float m_fWay = 0.0f;    // 0..1 along the way in
    float m_fTurn = 1.0f;   // 0..1 from the targets before to these
    float m_fPull = 0.0f;   // the pull, followed slowly
};

}  // namespace toms
