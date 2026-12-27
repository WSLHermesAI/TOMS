// foe_closeup.h -- the battle camera close on one monster (docs/gameplay/41 §5b; the owner, 2026-12-26: "the camera goes close
// to the enemy" while he picks whom to attack, and while a monster attacks, "or everything looks small").
//
// Pure logic: no drawing, no fight. The battle makes it once, gives it the rules (battle.json "commands" "closeup"), says
// each frame which monster it wants close (or none) and where on the picture it stands (beside an open menu, or in the
// middle), and asks for the view. It eases in, turns from one monster to another, and eases back. It lies on the stage's
// own view, under the hero's shots, the introductions and the slow motion (f_Battle3DCamera).
#pragma once

#include "battle_shots.h"   // sShotSubject, sShotView
#include "json_fwd.h"

#include <glm/glm.hpp>

namespace toms {

struct sCloseupRules {
    int m_iInMs = 350, m_iBackMs = 300, m_iTurnMs = 300;
    float m_fFill = 0.52f;       // the monster's height, a share of the picture's
    float m_fFillWide = 0.7f;    // at most this share of its width
    float m_fPitch = 0.22f;      // looking down at it at most this steeply (up per metre away)
    float m_fNear = 0.9f;        // never farther than this share of the stage's own distance
    float m_fReduced = 0.4f;     // "Reduce effects": this share of the way
    glm::vec2 m_v2Wide{-0.55f, 0.0f}, m_v2Tall{0.0f, 0.25f};   // where it stands beside the open menu, a wide and a tall screen
};
sCloseupRules f_CloseupRulesFromJson(const nlohmann::json& l_jCloseup);

class cFoeCloseup {
public:
    void f_SetRules(const sCloseupRules& l_oR) { m_oR = l_oR; }
    void f_Reset();                                     // a new fight: the stage's own view at once
    // -1: none. at: where it stands on the picture, -1..1 from the middle (x right, y up)
    void f_Want(int l_iFoe, const glm::vec2& l_v2At);
    void f_Update(int l_iDtMs);
    glm::vec2 f_BesideMenu(bool l_bTall) const { return l_bTall ? m_oR.m_v2Tall : m_oR.m_v2Wide; }

    int f_Foe() const { return m_iFoe; }                // the monster on the picture (also on the way back); -1: none yet
    int f_FoeBefore() const { return m_iBefore; }       // the one it turns from
    bool f_On() const { return m_bOn; }
    float f_Weight(bool l_bReduced) const;              // 0: the stage's view, 1: the close-up
    // tan: the picture's half width and half height at one metre
    sShotView f_View(const sShotSubject& l_oFoe, const sShotSubject& l_oBefore, const glm::vec3& l_v3StageEye, const glm::vec2& l_v2Tan) const;

private:
    sShotView f_OnOne(const sShotSubject& l_oFoe, const glm::vec3& l_v3StageEye, const glm::vec2& l_v2Tan) const;

    sCloseupRules m_oR;
    int m_iFoe = -1, m_iBefore = -1;
    bool m_bOn = false;
    float m_fWay = 0.0f, m_fTurn = 1.0f;                // 0..1
    glm::vec2 m_v2At{0.0f}, m_v2AtWanted{0.0f};
};

}  // namespace toms
