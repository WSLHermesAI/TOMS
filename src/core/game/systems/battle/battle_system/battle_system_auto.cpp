// battle_system_auto.cpp -- auto-play in a battle (docs/gameplay/34 §3; auto_pilot.h), part of cBattleSystem: what a player
// would see of the fight, and the pilot's commands carried out through the battle's own rules. A command done right
// answers every point of a play (the play's own hits and damage follow); a wrong one a third of them.
#include "battle_system.h"

#include "dodge_game.h"
#include "attack_moment.h"
#include "auto_pilot.h"
#include "battle_rules.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "combo_play.h"
#include "game_names.h"
#include "equipment_system.h"
#include "game_content.h"
#include "hero_progress.h"
#include "item_book.h"
#include "magic_book.h"
#include "owned_gear.h"
#include "play_type.h"
#include "player.h"
#include "touch_play.h"
#include "weapon_levels.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <string>

void toms::cBattleSystem::f_AutoView(toms::sAutoBattle& l_oB) const {
    l_oB = toms::sAutoBattle{};
    l_oB.m_iHeroNormal = m_oCs.m_iHeroNormal; l_oB.m_iHeroSpecial = m_oCs.m_iHeroSpecial; l_oB.m_iHeroMagic = m_oCs.m_iHeroMagic;
    l_oB.m_iFoeNormal = m_oCs.m_iFoeNormal; l_oB.m_iFoeSpecial = m_oCs.m_iFoeSpecial; l_oB.m_iFoeMagic = m_oCs.m_iFoeMagic;
    if (!m_oCs.m_bActive) return;
    const bool l_bFree = !m_oCs.m_bWinPending && !f_CellIntroOn() && !f_HeroDown() && !m_oCs.m_oSkill.m_bOn && !f_MomentOn() && !f_DodgeOn() && m_oCs.m_iIntroFoeFire < 0;
    if (l_bFree && m_oCommands.f_Choosing()) f_AutoMenuView(l_oB);
    else if (l_bFree && m_oCommands.f_Turn() == toms::eHeroTurn::Act) {
        if (f_BattlePlayType() == toms::ePlayType::eTRACK) {
            const bool l_bCooling = m_oCs.m_ePace == toms::ePace::Cooldown && m_oCs.m_oAtkBar.m_bCooling;
            const bool l_bPay = m_oCs.m_ePace != toms::ePace::Stamina || m_oCs.m_fStamina >= (float)m_oTuning.m_oPaceSettings.m_iAttackCost;
            l_oB.m_bCanAttack = m_oCs.m_oCombo.f_Running() || (!l_bCooling && l_bPay && !m_bWaiting);   // (running: it started as he landed)
        } else {
            const toms::cTouchPlay& l_oT = m_oCs.m_oTouch;
            l_oB.m_bCanAttack = l_oT.f_Running() && l_oT.f_Index() == 0 && l_oT.f_Hits() == 0;
        }
    }
    l_oB.m_bMomentAnswer = m_oAttackMoment.f_WaitsAnswer() || m_upDodge->f_WaitsAnswer();
    if (m_oTuning.m_oGuard.m_strMode == toms::guard_mode::g_pszWarn && !f_MomentOn() && !m_oCs.m_oSkill.m_bOn && m_oCs.m_iGuardLockMs <= 0 && m_oCs.m_iGuardAtMs < 0)
        for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size(); l_nI++) l_oB.m_bWarn = l_oB.m_bWarn || f_FoeWarning((int)l_nI);
    l_oB.m_bSkillPlay = m_oCs.m_oSkill.m_bOn && m_oCs.m_oSkill.m_ePhase == sCombatState::sSkillRun::ePhase::Play && m_oCs.m_oTouch.f_Running();
    l_oB.m_bSkillOwn = l_oB.m_bSkillPlay && m_oCs.m_oSkill.m_iOwner < 0;
    if (m_oCs.m_bCellsOn) {
        l_oB.m_iCols = m_oCs.m_iCellCols; l_oB.m_iRows = m_oCs.m_iCellRows; l_oB.m_iHeroCell = m_oCs.m_iHeroCell;
        for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) if (!l_oF.f_Down()) l_oB.m_uDanger |= l_oF.m_uDanger;
    }
    l_oB.m_iHeroHp = m_oCs.m_iPlayerHP;
    l_oB.m_iHeroMaxHp = m_oProgress.f_EffectiveMaxHp();
    for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) {
        l_oB.m_vFoes.push_back(l_oF.m_oEnemy.m_strId);
        l_oB.m_iExpAll += l_oF.m_oEnemy.m_iExp;
        l_oB.m_iGoldAll += l_oF.m_oEnemy.m_iGold;
    }
}

// The command menu is open: what he could pick (docs/gameplay/41)
void toms::cBattleSystem::f_AutoMenuView(toms::sAutoBattle& l_oB) const {
    l_oB.m_bChoosing = true;
    l_oB.m_bUltimateReady = f_SuperUsable();
    for (const std::string& l_strId : f_BattleItems()) {
        const toms::sStatChange l_oC = toms::cItemBook::f_StatChange(m_oItems.f_Stats(l_strId), {});
        if (l_oC.m_bHasHp && m_oCs.m_iPlayerHP < m_oProgress.f_EffectiveMaxHp()) l_oB.m_mapHeal[l_strId] = l_oC.m_iHp;
    }
    l_oB.m_bCanDefend = !m_oDefend.f_On();
    for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes)
        if (!l_oF.f_Down()) {
            l_oB.m_iFoesHp += l_oF.m_iHp;
            l_oB.m_iFoeHit = std::max(l_oB.m_iFoeHit, m_oDamage.f_ExpectedBase(l_oF.m_oEnemy.m_iAtk, m_oProgress.f_EffectiveDef()));
        }
    if (m_oCs.m_iTarget < 0 || m_oCs.m_iTarget >= (int)m_oCs.m_vFoes.size()) return;
    const float l_fMul = toms::f_EffectiveMaxMult(m_oGear.f_Equipped(), m_oData.m_mapEquipmentDefs);
    const sCombatState::sFoe& l_oAt = m_oCs.m_vFoes[(size_t)m_oCs.m_iTarget];
    const int l_iBase = m_oDamage.f_ExpectedBase(m_oProgress.f_EffectiveAtk(), (int)std::lround(l_oAt.m_oEnemy.m_iDef * l_oAt.m_fDefMul));
    l_oB.m_iHitDamage = std::min(l_oAt.m_iHp, m_oDamage.f_WeaponHit(toms::f_ComputeAttackDamage(l_iBase, 100.0f, l_fMul)));
    const toms::cMagicBook& l_oBook = m_oTuning.m_oMagic;
    for (const toms::sElementDef& l_oE : l_oBook.f_Elements())
        for (const toms::sSpellDef* l_pS : l_oBook.f_SpellsOf(l_oE.m_strId)) {
            if (!l_oBook.f_Learned(*l_pS, m_oPl.m_iLv) || m_oProgress.f_Mp() < l_pS->m_iMp) continue;
            toms::sAutoSpell l_oS;
            l_oS.m_strId = l_pS->m_strId;
            int l_iAll = 0, l_iBest = -1;
            for (int l_iI = 0; l_iI < (int)m_oCs.m_vFoes.size(); l_iI++) {
                const sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iI];
                if (l_oF.f_Down() || l_oF.m_oEnemy.m_bMetal) continue;
                const int l_iHit = std::min(l_oF.m_iHp, l_oBook.f_VsTarget(l_oBook.f_HeroRaw(*l_pS, 0.5f, 0.0f), l_oF.m_oEnemy.m_oMagic, l_pS->m_strElement));
                l_iAll += l_iHit;
                if (l_iHit > l_iBest) { l_iBest = l_iHit; l_oS.m_iFoe = l_iI; l_oS.m_bWeak = l_oBook.f_ResistMul(l_oF.m_oEnemy.m_oMagic, l_pS->m_strElement) >= l_oBook.f_Rules().m_fWeakAt; }
            }
            l_oS.m_iDamage = l_pS->m_bAll ? l_iAll : l_iBest;
            if (l_oS.m_iDamage > 0) l_oB.m_vSpells.push_back(l_oS);
        }
}

void toms::cBattleSystem::f_AutoCommand(toms::eAutoBattleDo l_eDo, const std::string& l_strId, int l_iFoe) {
    if (!m_oCs.m_bActive || !m_oCommands.f_Choosing()) return;
    if (l_eDo == toms::eAutoBattleDo::Attack) { m_oCommands.f_PickFoe(l_iFoe >= 0 ? l_iFoe : m_oCs.m_iTarget); return; }
    toms::sCommandChoice l_oC;
    l_oC.m_eDo = l_eDo == toms::eAutoBattleDo::Ultimate ? toms::eHeroCommand::Ultimate : l_eDo == toms::eAutoBattleDo::Spell ? toms::eHeroCommand::Spell
             : l_eDo == toms::eAutoBattleDo::Defend ? toms::eHeroCommand::Defend : toms::eHeroCommand::Item;
    l_oC.m_strId = l_strId;
    l_oC.m_iFoe = l_iFoe;
    f_DoCommand(l_oC);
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

void toms::cBattleSystem::f_AutoAnswer(bool l_bOk) {
    if (f_DodgeOn()) m_upDodge->f_AutoAnswer(l_bOk);
    else m_oAttackMoment.f_AutoAnswer(l_bOk);
}

void toms::cBattleSystem::f_AutoSkillPlay(bool l_bOk) {
    toms::cTouchPlay& l_oT = m_oCs.m_oTouch;
    if (!m_oCs.m_oSkill.m_bOn || m_oCs.m_oSkill.m_ePhase != sCombatState::sSkillRun::ePhase::Play || !l_oT.f_Running()) return;
    const int l_iIndex = l_oT.f_Index(), l_iHits = l_oT.f_Result().m_iHits;
    const int l_iPoints = std::max(0, l_oT.f_Points() - l_oT.f_Index());
    l_oT.f_AutoPlay(l_bOk ? l_iPoints : l_iPoints / 3, l_bOk ? 1.0f : 0.4f, -1.0f);
    f_TouchPlayed(l_iIndex, l_iHits);
}
