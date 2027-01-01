// battle_system_traits.cpp -- the monsters' specials in a battle (docs/gameplay/34 §2.5), part of cBattleSystem (see
// battle_system.h): when each one acts and what is seen of it. The numbers are cFoeTraits' (foe_traits.h).
#include "battle_system.h"

#include "battle_state.h"
#include "battle_tuning.h"
#include "damage_formula.h"
#include "game_names.h"
#include "hero_progress.h"
#include "localization.h"
#include "owned_gear.h"
#include "text_keys.h"
#include "trait_names.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace { constexpr int g_iTipMs = 4500; }   // long enough to read a line

float toms::cBattleSystem::f_WeaponMul(int l_iFoe) const {
    return m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_oWeaponResist.f_Of(m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).m_strKind);
}

int toms::cBattleSystem::f_ShellHit(int l_iFoe, int l_iDmg) {
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return l_iDmg;
    if (l_iDmg > 0 && m_oCs.m_oSkill.m_bOn && m_oCs.m_oSkill.m_iOwner < 0) f_CrackShell(l_iFoe);   // an ultimate or a spell breaks it
    const sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    if (!(m_oCs.m_oSkill.m_bOn && m_oCs.m_oSkill.m_pSpell))   // (a spell goes by its element)
        l_iDmg = l_oF.m_oEnemy.m_oWeaponResist.f_Hit(m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).m_strKind, l_iDmg);
    return m_oTraits.f_OnShell(l_oF.m_oEnemy.m_uTraits, l_oF.m_bShellCracked, l_iDmg);
}

void toms::cBattleSystem::f_CrackShell(int l_iFoe) {
    sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    if (!(l_oF.m_oEnemy.m_uTraits & toms::eTRAIT_SHELL) || l_oF.m_bShellCracked || l_oF.f_Down()) return;
    l_oF.m_bShellCracked = true;
    f_BattleEvent(toms::battle_event::g_pszTrait, l_iFoe, -1, 0, toms::foe_trait::g_pszShell);
    f_PopWord(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszTraitShellCracked), l_iFoe, toms::pop_style::g_pszWeak);
    f_FeelMoment(toms::moment::g_pszBreak);
}

void toms::cBattleSystem::f_RageCheck(int l_iFoe) {
    sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    if (!m_oCs.m_bActive || l_oF.m_bRaging || !m_oTraits.f_Rages(l_oF.m_oEnemy.m_uTraits, l_oF.m_iHp, l_oF.m_oEnemy.m_iHp)) return;
    l_oF.m_bRaging = true;
    l_oF.m_fAtkMul *= m_oTraits.f_RageAtk();
    f_BattleEvent(toms::battle_event::g_pszTrait, l_iFoe, -1, (int)std::lround(100.0f * m_oTraits.f_RageAtk()), toms::foe_trait::g_pszRage);
    m_oBlows.f_With(l_iFoe, [this, l_iFoe] {   // (seen as the blow that did it lands)
        f_PopWord(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszTraitRaging), l_iFoe, toms::pop_style::g_pszCrit);
        f_PlayBattleFx("monster_power", l_iFoe);
    });
}

// The hero's attack with his weapon is over: thorns hurt whoever came close (Defend halves it; never his last HP); a whole
// shell says why it did so little.
void toms::cBattleSystem::f_AfterWeaponAttack(int l_iFoe, int l_iDealt, bool l_bUltimate) {
    const sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    if (!m_oCs.m_bActive || l_iDealt <= 0 || l_oF.f_Down()) return;
    if ((l_oF.m_oEnemy.m_uTraits & toms::eTRAIT_SHELL) && !l_oF.m_bShellCracked)
        m_oBlows.f_With(l_iFoe, [this, l_iFoe] { f_PopWord(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszTraitShell), l_iFoe, toms::pop_style::g_pszResist); });
    if (const float l_fMul = f_WeaponMul(l_iFoe); l_fMul != 1.0f) {   // the weapon's kind: said over it
        f_BattleEvent(toms::battle_event::g_pszWeaponMul, l_iFoe, -1, (int)std::lround(100.0f * l_fMul));
        m_oBlows.f_With(l_iFoe, [this, l_iFoe, l_fMul] {
            f_PopWord(m_oLocale.f_Tr(l_fMul < 1.0f ? toms::MAGIC_TEXT::g_pszResist : toms::MAGIC_TEXT::g_pszWeak), l_iFoe, l_fMul < 1.0f ? toms::pop_style::g_pszResist : toms::pop_style::g_pszWeak);
        });
    }
    if (l_bUltimate || !f_JumpsIn()) return;
    const int l_iBlow = m_oDefend.f_Damage(m_oDamage.f_ExpectedBase((int)std::lround((float)l_oF.m_oEnemy.m_iAtk * l_oF.m_fAtkMul), m_oProgress.f_EffectiveDef()));
    const int l_iPrick = m_oTraits.f_Prick(l_oF.m_oEnemy.m_uTraits, l_iBlow, m_oCs.m_iPlayerHP);
    if (l_iPrick <= 0) return;
    m_oCs.m_iPlayerHP -= l_iPrick;
    m_oCs.m_iDamageTaken += l_iPrick;
    f_BattleEvent(toms::battle_event::g_pszTrait, l_iFoe, -1, l_iPrick, toms::foe_trait::g_pszThorns);
    m_oBlows.f_With(l_iFoe, [this, l_iFoe, l_iPrick] {
        f_PopWord(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszTraitThorns), l_iFoe, toms::pop_style::g_pszResist);
        f_PopDamage(l_iPrick, -1, toms::pop_style::g_pszHurt, 0);
    });
}

void toms::cBattleSystem::f_FoeHeals(int l_iFoe, int l_iHp, const char* l_pszTrait) {
    sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    if (l_iHp <= 0 || l_oF.f_Down()) return;
    l_oF.m_iHp += l_iHp;
    f_BattleEvent(toms::battle_event::g_pszTrait, l_iFoe, -1, l_iHp, l_pszTrait);
    f_PopWord("+" + std::to_string(l_iHp) + " HP", l_iFoe, toms::pop_style::g_pszHeal);
}

void toms::cBattleSystem::f_TraitTip() {
    for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) {
        const std::vector<toms::sTraitText> l_vT = toms::f_TraitTexts(l_oF.m_oEnemy.m_uTraits);
        const std::vector<const char*> l_vMarks = toms::f_ResistMarks(l_oF.m_oEnemy.m_oWeaponResist);
        if ((l_vT.empty() && l_vMarks.empty()) || std::find(m_vTipped.begin(), m_vTipped.end(), l_oF.m_oEnemy.m_strId) != m_vTipped.end()) continue;
        m_vTipped.push_back(l_oF.m_oEnemy.m_strId);
        std::string l_strTip = l_vT.empty() ? std::string() : m_oLocale.f_Tr(l_vT.front().m_pszTip);
        for (const char* l_pszM : l_vMarks) l_strTip += (l_strTip.empty() ? "" : " \xC2\xB7 ") + m_oLocale.f_Tr(l_pszM);   // a weapon is changed between the fights
        if (!l_vMarks.empty()) l_strTip += " \xC2\xB7 " + m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszResistTip);
        m_oCs.m_strLog = l_oF.m_oEnemy.m_strName + ": " + l_strTip;
        f_ShowBanner(m_oCs.m_strLog, toms::banner::g_pszTip, g_iTipMs);
        return;
    }
}
