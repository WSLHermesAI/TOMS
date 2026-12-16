// battle_system_auto.cpp -- auto-play in a battle (docs/gameplay/34 §3; auto_pilot.h), part of cBattleSystem: what a player
// would see of the fight, and the pilot's commands carried out through the battle's own rules. A command done right
// answers every point of a play (the play's own hits and damage follow); a wrong one a third of them.
#include "battle_system.h"

#include "attack_moment.h"
#include "auto_pilot.h"
#include "battle_rules.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "combo_play.h"
#include "game_names.h"
#include "hero_progress.h"
#include "owned_gear.h"
#include "play_type.h"
#include "player.h"
#include "touch_play.h"
#include "weapon_levels.h"

#include <algorithm>
#include <string>

void toms::cBattleSystem::f_AutoView(toms::sAutoBattle& l_oB) const {
    l_oB = toms::sAutoBattle{};
    l_oB.m_iHeroNormal = m_oCs.m_iHeroNormal; l_oB.m_iHeroSpecial = m_oCs.m_iHeroSpecial; l_oB.m_iHeroMagic = m_oCs.m_iHeroMagic;
    l_oB.m_iFoeNormal = m_oCs.m_iFoeNormal; l_oB.m_iFoeSpecial = m_oCs.m_iFoeSpecial; l_oB.m_iFoeMagic = m_oCs.m_iFoeMagic;
    if (!m_oCs.m_bActive) return;
    const bool l_bFree = !m_oCs.m_bWinPending && !f_CellIntroOn() && !f_HeroDown() && !m_oCs.m_oSkill.m_bOn && !f_MomentOn() && m_oCs.m_iIntroFoeFire < 0;
    if (l_bFree) {
        if (f_BattlePlayType() == toms::ePlayType::eTRACK) {
            const bool l_bCooling = m_oCs.m_ePace == toms::ePace::Cooldown && m_oCs.m_oAtkBar.m_bCooling;
            const bool l_bPay = m_oCs.m_ePace != toms::ePace::Stamina || m_oCs.m_fStamina >= (float)m_oTuning.m_oPaceSettings.m_iAttackCost;
            l_oB.m_bCanAttack = !l_bCooling && l_bPay && !m_oCs.m_oCombo.f_Running();
        } else {
            const toms::cTouchPlay& l_oT = m_oCs.m_oTouch;
            l_oB.m_bCanAttack = l_oT.f_Running() && l_oT.f_Index() == 0 && l_oT.f_Hits() == 0;
        }
    }
    l_oB.m_bMomentAnswer = m_oAttackMoment.f_WaitsAnswer();
    if (m_oTuning.m_oGuard.m_strMode == toms::guard_mode::g_pszWarn && !f_MomentOn() && !m_oCs.m_oSkill.m_bOn && m_oCs.m_iGuardLockMs <= 0 && m_oCs.m_iGuardAtMs < 0)
        for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size(); l_nI++) l_oB.m_bWarn = l_oB.m_bWarn || f_FoeWarning((int)l_nI);
    l_oB.m_bSkillPlay = m_oCs.m_oSkill.m_bOn && m_oCs.m_oSkill.m_ePhase == sCombatState::sSkillRun::ePhase::Play && m_oCs.m_oTouch.f_Running();
    if (m_oCs.m_bCellsOn) {
        l_oB.m_iCols = m_oCs.m_iCellCols; l_oB.m_iRows = m_oCs.m_iCellRows; l_oB.m_iHeroCell = m_oCs.m_iHeroCell;
        for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) if (!l_oF.f_Down()) l_oB.m_uDanger |= l_oF.m_uDanger;
    }
    l_oB.m_iHeroHp = m_oPl.m_iHp;
    l_oB.m_iHeroMaxHp = m_oProgress.f_EffectiveMaxHp();
    for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) {
        l_oB.m_vFoes.push_back(l_oF.m_oEnemy.m_strId);
        l_oB.m_iExpAll += l_oF.m_oEnemy.m_iExp;
        l_oB.m_iGoldAll += l_oF.m_oEnemy.m_iGold;
    }
}

void toms::cBattleSystem::f_AutoAttack(bool l_bOk) {
    if (!m_oCs.m_bActive) return;
    if (f_BattlePlayType() == toms::ePlayType::eTRACK) {
        if (!m_oCs.m_oCombo.f_Running()) f_BattleTapAttack();   // its start (and its stamina), by the game's rules
        if (!m_oCs.m_oCombo.f_Running()) return;
        const std::string l_strKey = m_oGear.f_WeaponKey();
        toms::sComboResult l_oR;
        l_oR.m_iPoints = std::max(1, toms::f_ComboSettings(m_oTuning.m_oWeaponPlay.f_Get(l_strKey), m_oWeaponLevels.f_Level(l_strKey)).m_iPoints);
        l_oR.m_iHits = l_bOk ? l_oR.m_iPoints : l_oR.m_iPoints / 3;
        l_oR.m_bFailed = l_oR.m_iHits == 0;
        l_oR.m_fCharge = m_oProgress.f_ComboCharge();
        m_oCs.m_oCombo.f_Stop();
        f_ResolveCombo(&l_oR);
        return;
    }
    toms::cTouchPlay& l_oT = m_oCs.m_oTouch;
    if (!l_oT.f_Running()) return;
    const int l_iIndex = l_oT.f_Index(), l_iHits = l_oT.f_Result().m_iHits;
    if (!m_oCs.m_bTouchPaid) {   // the attack starts (as the bow's first pull)
        m_oCs.m_bTouchPaid = true;
        m_oCs.m_fTouchCharge = m_oProgress.f_ComboCharge();
        if (m_oCs.m_ePace == toms::ePace::Stamina) m_oCs.m_fStamina = std::max(0.0f, m_oCs.m_fStamina - (float)m_oTuning.m_oPaceSettings.m_iAttackCost);
    }
    const int l_iPoints = std::max(0, l_oT.f_Points() - l_oT.f_Index());
    l_oT.f_AutoPlay(l_bOk ? l_iPoints : l_iPoints / 3, l_bOk ? 1.0f : 0.4f, l_oT.f_GrowMode() ? (l_bOk ? 1.0f : 0.5f) : -1.0f);
    f_TouchPlayed(l_iIndex, l_iHits);
}

void toms::cBattleSystem::f_AutoAnswer(bool l_bOk) { m_oAttackMoment.f_AutoAnswer(l_bOk); }

void toms::cBattleSystem::f_AutoSkillPlay(bool l_bOk) {
    toms::cTouchPlay& l_oT = m_oCs.m_oTouch;
    if (!m_oCs.m_oSkill.m_bOn || m_oCs.m_oSkill.m_ePhase != sCombatState::sSkillRun::ePhase::Play || !l_oT.f_Running()) return;
    const int l_iIndex = l_oT.f_Index(), l_iHits = l_oT.f_Result().m_iHits;
    const int l_iPoints = std::max(0, l_oT.f_Points() - l_oT.f_Index());
    l_oT.f_AutoPlay(l_bOk ? l_iPoints : l_iPoints / 3, l_bOk ? 1.0f : 0.4f, -1.0f);
    f_TouchPlayed(l_iIndex, l_iHits);
}
