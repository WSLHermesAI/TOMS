// battle_system_finger.cpp -- the keys or a gamepad playing the fight's plays (docs/gameplay/46_CONTROLS.md §3), part of
// cBattleSystem (battle_system.h): cKeyFinger turns them into a finger, which goes the finger's own way (f_BattlePointer).
#include "battle_system.h"

#include "attack_moment.h"
#include "battle_state.h"
#include "battle_view_state.h"
#include "dodge_game.h"
#include "key_finger.h"
#include "render_iface.h"
#include "touch_play.h"

// True: the play took the directions and confirm, nothing else is to answer them.
bool toms::cBattleSystem::f_BattleFinger(const toms::sKeyFingerFrame& l_oIn) {
    toms::sKeyFingerFrame l_oF = l_oIn;
    if (m_pRen) l_oF.m_v2Middle = {(float)m_pRen->f_Width() * 0.5f, (float)m_pRen->f_Height() * 0.42f};
    auto l_fnPointer = [this](int l_iPhase, float l_fX, float l_fY) { f_BattlePointer(l_iPhase, l_fX, l_fY); };
    m_bFingerRing = l_oF.m_bShowRing;
    if (f_DodgeOn()) { m_oFinger.f_Idle(l_oF); m_upDodge->f_Keys(l_oF.m_v2Dir, l_oF.m_v2Stick, l_oF.m_bConfirm); return true; }
    if (f_MomentOn()) return m_oFinger.f_Moment(l_oF, m_oAttackMoment.f_State(), l_fnPointer);
    const bool l_bPlay = m_oCs.m_bActive && !m_oCs.m_bWinPending && !m_oCommands.f_Choosing() && !f_HeroDown() && m_oCs.m_oTouch.f_Running() &&
                         m_oCs.m_iIntroFoeFire < 0 && (!m_oCs.m_oSkill.m_bOn || m_oCs.m_oSkill.m_ePhase == sCombatState::sSkillRun::ePhase::Play);
    // the hero steps between his cells (a monster's danger cells): the directions are the cells', not the play's
    if (!l_bPlay || f_BattleCellsVisible()) { m_oFinger.f_Idle(l_oF); return false; }
    return m_oFinger.f_Play(l_oF, m_oCs.m_oTouch, l_fnPointer);
}

// The ring on the spot that confirm would tap (the staff's circles), shown while he plays by keys
bool toms::cBattleSystem::f_FingerRing(glm::vec2& l_v2At) const { return m_bFingerRing && m_oFinger.f_Ring(l_v2At); }
