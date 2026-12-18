// battle_system_skill_pick.cpp -- the battle's skill picker (Q37, the owner 2026-12-18; skill_picker.h): the Skills button
// opens the moves of the weapon held, one picked is used as the ultimate (the super gauge full). While the list is open
// the monsters cannot attack, but their power bars fill on ("the monster can't attack the player but its power bar still
// charges, to reduce the waiting"); a full one, and a special's warning, wait for the list to close.
#include "battle_system.h"

#include "battle_state.h"
#include "battle_tuning.h"
#include "combat_system.h"
#include "owned_gear.h"
#include "run_state.h"
#include "skill_picker.h"
#include "special_moves.h"

#include <string>
#include <vector>

std::vector<const toms::sSpecialMove*> toms::cBattleSystem::f_SkillPickMoves() const {
    return toms::f_SkillPickMoves(m_oSpecialMoves, m_oGear.f_WeaponKey(), f_BoundUltimate());
}

bool toms::cBattleSystem::f_SkillPickShown() const { return m_oCs.m_bActive && !f_SkillPickMoves().empty(); }

// As the spellbook (f_MagicUsable): the hero free to act. A monster whose time is up does not stop a pick from the open
// list: it filled while the list was open, and it strikes after the move.
bool toms::cBattleSystem::f_SkillPickUsable() const {
    if (!m_oCs.m_bActive || m_oCs.m_bWinPending || m_oCs.m_oSkill.m_bOn || m_oCs.m_bMagicOpen) return false;
    if (f_CellIntroOn() || f_HeroDown() || f_MomentOn() || f_AttackRunning()) return false;
    if (m_oCs.m_iAttackPauseMs > 0 && m_oCombat.f_HeroFillsInPause(m_oCs)) return false;
    return true;
}

void toms::cBattleSystem::f_SkillPickOpen() {
    if (!f_SkillPickShown() || !f_SkillPickUsable() || f_FoeReadyToFire()) return;   // (a monster due strikes first)
    m_oCs.m_bSkillPickOpen = true;
}

void toms::cBattleSystem::f_SkillPickClose() { m_oCs.m_bSkillPickOpen = false; }

bool toms::cBattleSystem::f_SkillPickUse(int l_iRow) {
    if (!m_oCs.m_bSkillPickOpen) return false;
    const std::vector<const toms::sSpecialMove*> l_vMoves = f_SkillPickMoves();
    if (l_iRow < 0 || l_iRow >= (int)l_vMoves.size()) return false;
    if (m_oCs.m_iSuperCharge < m_oRun.f_SuperMax() || !f_SkillPickUsable()) return false;   // (the row is gray)
    f_SkillPickClose();
    f_UseMoveAsUltimate(*l_vMoves[(size_t)l_iRow]);
    return true;
}

// A frame with the list open: the battle's time runs for the monsters only; f_StepFoes holds a full one
// (sFoeContext::m_bOtherAttackOn) and a special's warning while m_bSkillPickOpen.
void toms::cBattleSystem::f_StepSkillPick(int l_iDtMs) {
    if (!m_oCs.m_bActive || !m_oCs.m_bSkillPickOpen) return;
    m_oCs.m_iClockMs += l_iDtMs;
    f_StepFoes(l_iDtMs);
}
