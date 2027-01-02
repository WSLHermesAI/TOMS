// battle_system_hero.cpp -- game_combat_hero.cpp's code, part of cBattleSystem (see battle_system.h).
#include "battle_system.h"

#include "dodge_game.h"
#include "Audio.h"
#include "attack_moment.h"
#include "battle_cells.h"
#include "battle_party.h"
#include "battle_rules.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "combat_system.h"
#include "combo_play.h"
#include "damage_formula.h"
#include "equipment_actives.h"
#include "equipment_system.h"
#include "climb_names.h"
#include "field_keys.h"   // toms::field: every data field by its constant
#include "game_content.h"
#include "game_helpers.h"
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "game_settings.h"
#include "hero_progress.h"
#include "item_book.h"
#include "localization.h"
#include "owned_gear.h"
#include "play_type.h"
#include "power_bar.h"
#include "res_keys.h"
#include "run_state.h"
#include "scenario_state.h"
#include "skill_picker.h"
#include "special_moves.h"
#include "text_keys.h"   // toms::<GROUP>_TEXT: every line of text by its key
#include "weapon_levels.h"
#include "weapon_play.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace toms::game_detail;

// (each weapon's own play, skills and the training ground: game_skills.cpp)

// The damage pipeline (damage_formula.h; docs/gameplay/32 §9.4, the owner 2026-12-08). The hero on a monster: its
// evasion, his crit chance from DEX, his ATK against its DEF (with its events' multiplier).
toms::sHitRoll toms::cBattleSystem::f_RollHeroHit(int l_iFoe) {
    const sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)std::clamp(l_iFoe, 0, (int)m_oCs.m_vFoes.size() - 1)];
    toms::sHitInput l_oIn;
    l_oIn.m_iAtk = m_oProgress.f_EffectiveAtk();
    l_oIn.m_iDef = (int)std::lround(l_oF.m_oEnemy.m_iDef * l_oF.m_fDefMul);
    l_oIn.m_fCritChance = m_oDamage.f_HeroCritChance(m_oProgress.f_AttrValue(toms::field::g_pszDex));
    l_oIn.m_fEva = l_oF.m_oEnemy.m_fEva;
    return m_oDamage.f_Roll(l_oIn, m_oDamageRng);
}

// A monster on the hero: no dodge roll (the player's guard, cells and beat answer it), its crit chance from its DEX.
toms::sHitRoll toms::cBattleSystem::f_RollFoeHit(int l_iFoe, int l_iAtk) {
    const sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)std::clamp(l_iFoe, 0, (int)m_oCs.m_vFoes.size() - 1)];
    toms::sHitInput l_oIn;
    l_oIn.m_iAtk = l_iAtk;
    l_oIn.m_iDef = m_oProgress.f_EffectiveDef();
    l_oIn.m_fCritChance = m_oDamage.f_FoeCritChance(l_oF.m_oEnemy.m_iDex);
    l_oIn.m_bNoDodge = true;
    return m_oDamage.f_Roll(l_oIn, m_oDamageRng);
}

int toms::cBattleSystem::f_MetalCap(int l_iFoe, int l_iDmg, bool l_bCrit) {
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size() || !m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_bMetal) return l_iDmg;
    return toms::cDamageFormula::f_MetalHit(l_iDmg, l_bCrit, m_oDamageRng);
}

void toms::cBattleSystem::f_PopHitRoll(const toms::sHitRoll& l_oRoll, int l_iWho) {
    if (l_oRoll.m_bMiss) f_PopWord(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszWordMiss), l_iWho, toms::pop_style::g_pszMiss);
    else if (l_oRoll.m_bCrit) f_PopWord(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszWordCrit), l_iWho, toms::pop_style::g_pszCrit);
}

void toms::cBattleSystem::f_InterruptCombo(int l_iFoe) {
    if (!f_AttackRunning()) return;
    m_oCs.m_oCombo = toms::cComboPlay{};
    m_oCs.m_oTouch.f_Stop();
    m_oCs.m_iChargeMs = 0;
    if (m_oCs.m_ePace == toms::ePace::Cooldown) { m_oCs.m_oAtkBar.m_bCooling = true; m_oCs.m_oAtkBar.m_iCooldownMs = m_oProgress.f_BarCooldownMs(); }
    if (f_BattleRigReady()) f_SetBattleRigState(toms::state::g_pszMiss, true);
    m_oCs.m_strLog = f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszInterrupted), toms::field::g_pszName, f_FoeLogName(l_iFoe));
    f_BattleEvent(toms::battle_event::g_pszInterrupt, l_iFoe, -1);
}

// Attack bar tapped: apply damage to the enemy from wherever its auto-moving marker currently is
// (docs/design/FIGHT_SCENE_DESIGN.md §4's power_mult curve, with the equipped weapon's maxMult and
// Berserker's Red-zone-deals-0 rule per docs/design/MAIN_BATTLE_SCENE_DESIGN.md §4.2). A kill ends the fight
// immediately -- there's no "the enemy still gets to retaliate this round" any more, since the
// enemy's own clock is what decides when it attacks, independent of this tap.
void toms::cBattleSystem::f_ResolveAttackTap() {
    toms::sPowerBarParams l_oBar = m_oProgress.f_AttackBarParams();   // DEX widens its hit zone
    float l_fPos = m_oCs.m_oAtkBar.m_fPos;
    // S7 (equipment actives): an armed "guaranteed_crit_next_attack" bypasses the real marker
    // position entirely -- it's a scripted perfect release, not a well-timed one, so it also
    // bypasses the Berserker red-zone-zeroes-attacks rule below (a badly timed tap couldn't
    // otherwise ever be "guaranteed").
    bool l_bActiveCrit = m_oCs.m_bNextAttackGuaranteedCrit;
    float l_fPower = l_bActiveCrit ? 100.0f : toms::f_PowerFromPosition(l_oBar, l_fPos);
    float l_fMaxMult = toms::f_EffectiveMaxMult(m_oGear.f_Equipped(), m_oData.m_mapEquipmentDefs);
    const int l_iEffAtk = m_oProgress.f_EffectiveAtk();   // equipment, skills (half after a rebirth), STR
    sCombatState::sFoe& l_oFoe = m_oCs.m_vFoes[(size_t)m_oCs.m_iTarget];
    (void)l_iEffAtk;
    const toms::sHitRoll l_oRoll = f_RollHeroHit(m_oCs.m_iTarget);   // dodge, crit, ATK / 2 - DEF / 4, spread
    int l_iBaseHit = l_oRoll.m_iBase;
    int l_iDmg = (int)std::lround(m_oDamage.f_WeaponHit(toms::f_ComputeAttackDamage(l_iBaseHit, l_fPower, l_fMaxMult)) * l_oFoe.m_fStaggerDamage);   // x weaponScale
    if (!l_bActiveCrit && toms::f_ZoneFromPosition(l_oBar, l_fPos) == toms::ePowerZone::Red && toms::f_TalentZerosRedZoneAttacks(m_oGear.f_Equipped().m_strTalentId))
        l_iDmg = 0;   // Berserker: a high ceiling, but Red-zone releases deal nothing
    if (l_bActiveCrit) {
        l_iDmg = (int)std::lround(l_iDmg * m_oCs.m_fNextAttackCritDamageMult);
        m_oCs.m_bNextAttackGuaranteedCrit = false;
        m_oCs.m_fNextAttackCritDamageMult = 1.0f;
    }

    l_iDmg = f_MetalCap(m_oCs.m_iTarget, f_MemoryHit(m_oCs.m_iTarget, l_iDmg), l_oRoll.m_bCrit);
    f_BattleEvent(toms::battle_event::g_pszHit, -1, m_oCs.m_iTarget, l_iDmg);
    if (l_iDmg > 0) f_AttackCry();
    m_oVoice.f_AttackOver();
    toms::sHeroBlow l_oBlow;
    l_oBlow.m_iFoe = m_oCs.m_iTarget;
    l_oBlow.m_iDamage = l_iDmg;
    l_oBlow.m_strStyle = toms::pop_style::g_pszHit;
    f_StartBlow(l_oBlow, m_bNoVisuals ? 0 : m_oTuning.m_iHitNumberDelayMs);
    m_oBlows.f_With(m_oCs.m_iTarget, [this, l_oRoll, l_iWho = m_oCs.m_iTarget] { f_PopHitRoll(l_oRoll, l_iWho); });
    f_DamageFoe(m_oCs.m_iTarget, l_iDmg);
    m_oBView.m_iLastAttackDamage = l_iDmg;   // the battle rig shows attack or miss
    if (l_iDmg > 0) m_oCs.m_iSuperCharge = std::min(f_SuperCap(), m_oCs.m_iSuperCharge + 1);   // past superMax (per run, halved by rebirth()): more steps
    f_PlayerLook(toms::state::g_pszAttack);
    f_StartAttackPause(true);   // (the hero's own hit: the monsters fill on)
    f_AfterPlayerHit(f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszHit), toms::field::g_pszDmg, std::to_string(l_iDmg)), f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCritWin), toms::field::g_pszDmg, std::to_string(l_iDmg)));
}

// After the player's hit on the target: it may have fallen. The last one standing falling wins the battle (winLog);
// another falling moves the target on (the log says who fell); else the hit's own log.
bool toms::cBattleSystem::f_AfterPlayerHit(const std::string& l_strHitLog, const std::string& l_strWinLog) {
    if (!m_oCs.m_bActive) return true;   // a monster event already ended it (the last one fled)
    const int l_iT = m_oCs.m_iTarget;
    if (!m_oCs.m_vFoes[(size_t)l_iT].f_Down()) { m_oCs.m_strLog = l_strHitLog; return false; }
    if (toms::f_AllDown(m_oCs.f_FoeHp())) {
        f_BattleEvent(toms::battle_event::g_pszDown, l_iT, -1, 0, m_oCs.m_vFoes[(size_t)l_iT].m_oEnemy.m_strId);
        f_FoeEffectsOnDeath(l_iT);   // its effects: stopped, faded or kept
        m_oCs.m_strLog = l_strWinLog;
        f_FoeLook(l_iT, toms::state::g_pszDie);
        f_StartWinMoment();   // slow motion, then finishCombatWin (15 §3.8)
        return true;
    }
    const std::string l_strName = m_oCs.m_vFoes[(size_t)l_iT].m_oEnemy.m_strName;
    f_FoeDown(l_iT);
    m_oCs.m_strLog = f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszFoeDown), toms::field::g_pszName, l_strName);
    return false;
}

// Defense bar tapped: doesn't apply any damage itself -- it just banks whatever power the
// auto-moving marker currently reads as a shield (mitigation curve, Perfect Guard, and Guardian's
// flat mitigation floor per docs/design/MAIN_BATTLE_SCENE_DESIGN.md §4.2 are all applied later, in
// resolveEnemyClockFire(), when that shield is actually spent). A second tap before the enemy's
// clock fires simply overwrites the banked value -- most recent tap wins, no stacking.
void toms::cBattleSystem::f_ResolveDefenseTap() {
    toms::sPowerBarParams l_oBar = toms::f_EffectiveDefenseBar(m_oGear.f_Equipped(), m_oData.m_mapEquipmentDefs);
    float l_fPower = toms::f_PowerFromPosition(l_oBar, m_oCs.m_oDefBar.m_fPos);
    m_oCs.m_bShieldBanked = true;
    m_oCs.m_fShieldPower = l_fPower;
    m_oCs.m_strLog = f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszShieldLog), toms::field::g_pszPct, std::to_string((int)std::lround(l_fPower)));
}

// Battle v3 (docs/gameplay/07 phase 1): the first tap starts the combo with the charge built so far; the next taps hit the
// points. The combo's end (all hit, the sweeps run out, or two misses) resolves the attack.
void toms::cBattleSystem::f_BattleTapAttack() {
    if (f_CellIntroOn() || f_DodgeOn() || f_HeroDown()) return;   // (knocked down: nothing until he is up)
    if (!m_oCs.m_bActive || m_oCs.m_bWinPending || (m_oCs.m_ePace == toms::ePace::Cooldown && m_oCs.m_oAtkBar.m_bCooling)) return;
    if (m_oCommands.f_Turn() != toms::eHeroTurn::Act || m_bWaiting) return;   // (Attack chosen in the menu: docs/gameplay/41)
    if (f_BattlePlayType() != toms::ePlayType::eTRACK) return;   // the weapon's own play: by touch (battlePointer)
    if (!m_oCs.m_oCombo.f_Running()) {
        if (m_oCs.m_ePace == toms::ePace::Stamina) {   // the stamina pace: starting an attack costs it (docs/gameplay/13 §6.3)
            if (m_oCs.m_fStamina < (float)m_oTuning.m_oPaceSettings.m_iAttackCost) {
                m_oCs.m_strLog = m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszNoStamina);
                m_oAudio.f_Play(toms::key::g_pszSfxDeny);
                return;
            }
            m_oCs.m_fStamina -= (float)m_oTuning.m_oPaceSettings.m_iAttackCost;
        }
        const std::string l_strKey = m_oGear.f_WeaponKey();
        m_oCs.m_oCombo.f_Start(toms::f_ComboSettings(m_oTuning.m_oWeaponPlay.f_Get(l_strKey), m_oWeaponLevels.f_Level(l_strKey)), m_oProgress.f_ComboCharge());
        if (m_oTuning.m_oWeaponPlay.f_Get(l_strKey).m_bTapHits) m_oCs.m_iComboCount = m_oCs.m_iPlayDealt = 0;
        m_oCs.m_strLog = m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszComboGo);
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        return;
    }
    const std::vector<bool> l_vBefore = m_oCs.m_oCombo.f_PointsHit();
    switch (m_oCs.m_oCombo.f_Tap()) {
    case toms::cComboPlay::eTap::Hit:
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        for (size_t l_nI = 0; l_nI < l_vBefore.size() && l_nI < m_oCs.m_oCombo.f_PointsHit().size(); l_nI++)
            if (!l_vBefore[l_nI] && m_oCs.m_oCombo.f_PointsHit()[l_nI]) f_ComboHint((int)l_nI, /*hit=*/true);
        if (f_TrackCut()) return;
        break;
    case toms::cComboPlay::eTap::Miss: m_oCs.m_iComboCount = 0; m_oAudio.f_Play(toms::key::g_pszSfxDeny); break;
    case toms::cComboPlay::eTap::Ignored: break;
    }
    if (m_oCs.m_oCombo.f_Done()) f_ResolveCombo();
}

void toms::cBattleSystem::f_ResolveCombo(const toms::sComboResult* l_pPlayed) {
    const toms::sComboResult l_oR = l_pPlayed ? *l_pPlayed : m_oCs.m_oCombo.f_Result();
    m_oCs.m_oCombo = toms::cComboPlay{};
    m_oCs.m_iChargeMs = 0;
    const bool l_bActiveCrit = m_oCs.m_bNextAttackGuaranteedCrit;   // a scripted perfect release: every point counts
    const float l_fPower = l_bActiveCrit ? 100.0f : l_oR.f_Power();
    const float l_fMaxMult = toms::f_EffectiveMaxMult(m_oGear.f_Equipped(), m_oData.m_mapEquipmentDefs);
    const int l_iT = m_oCs.m_iTarget;   // the player's attacks go to the target
    const sCombatState::sFoe& l_oFoe = m_oCs.m_vFoes[(size_t)l_iT];
    const toms::sMoveDef& l_oFm = m_oTuning.m_oMoves.f_Get(l_oFoe.m_strMove);
    // the hit's roll (damage_formula.h): a dodge, a crit, ATK / 2 - DEF / 4 with its spread; a failed play rolls no crit
    const toms::sHitRoll l_oRoll = l_oR.m_bFailed || l_oR.m_iHits == 0 ? toms::sHitRoll{false, false, m_oDamage.f_ExpectedBase(m_oProgress.f_EffectiveAtk(), (int)std::lround(l_oFoe.m_oEnemy.m_iDef * l_oFoe.m_fDefMul))}
                                                                     : f_RollHeroHit(l_iT);
    const int l_iBaseHit = l_oRoll.m_iBase;
    int l_iDmg = m_oDamage.f_WeaponHit(toms::f_ComputeAttackDamage(l_iBaseHit, l_fPower, l_fMaxMult));   // x weaponScale (damage_formula.h step 6)
    l_iDmg = (int)std::lround(l_iDmg * (1.0f + m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).m_fChargeDamage * l_oR.m_fCharge));   // the charge
    // the result by points matched (weapon_play.json "results", docs/gameplay/13 §4.2): the weapon's, else the default's
    const toms::sWeaponPlay& l_oWp = m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey());
    // (a scripted perfect release counts every point)
    const bool l_bStopped = l_oR.m_bStopped && l_oR.m_iHits > 0;   // a miss ended it after some cuts: they are the attack, no closing blow
    const toms::sWeaponResult* l_pRes = l_bStopped ? nullptr : toms::f_WeaponResultFor(l_oWp.m_vResults.empty() ? m_oTuning.m_oWeaponPlay.f_Get("default") : l_oWp,
                                                          l_bActiveCrit ? l_oR.m_iPoints : l_oR.m_iHits, l_oR.m_iPoints, l_bActiveCrit ? false : l_oR.m_bFailed);
    if (l_pRes) l_iDmg = (int)std::lround(l_iDmg * l_pRes->m_fDamage);
    if (l_oR.m_fShotMul >= 0.0f) l_iDmg = (int)std::lround(l_iDmg * l_oR.m_fShotMul);   // the long bow: its rings, DEX and STR (26 §3)
    if (l_oR.m_fCueMul != 1.0f) l_iDmg = (int)std::lround(l_iDmg * l_oR.m_fCueMul);       // harder commands cut: more (cueDamage)
    const bool l_bGraze = l_oR.m_fShotMul > 0.0f && l_oR.m_fShotMul < 0.45f;           // a graze (x0.1): damage, but the combo breaks
    // the answers to its move (13 §6.2): a guard takes most of a hit unless a full charge breaks it; a spell breaks
    // when enough points match; a stunned monster takes more
    bool l_bGuardBroken = false;
    if (l_oFm.m_eKind == toms::eMoveKind::Guard && l_oFoe.m_iStaggerMs <= 0) {
        if (l_oR.m_fCharge >= 0.99f && !l_oR.m_bFailed && l_oR.m_iHits > 0) l_bGuardBroken = true;
        else l_iDmg = (int)std::lround(l_iDmg * l_oFm.m_fReduce);
    }
    const bool l_bSpellBroken = l_oFm.m_eKind == toms::eMoveKind::Spell && !l_oR.m_bFailed && l_oR.m_iHits >= l_oFm.m_iBreakHits;
    if (l_oFoe.m_iStaggerMs > 0) l_iDmg = (int)std::lround(l_iDmg * l_oFoe.m_fStaggerDamage);
    const bool l_bGuardedHit = l_oFm.m_eKind == toms::eMoveKind::Guard && !l_bGuardBroken && l_oFoe.m_iStaggerMs <= 0;
    if (!l_bActiveCrit && l_oR.m_bFailed && toms::f_TalentZerosRedZoneAttacks(m_oGear.f_Equipped().m_strTalentId)) l_iDmg = 0;   // Berserker: a fail deals nothing
    if (l_bActiveCrit) {
        l_iDmg = (int)std::lround(l_iDmg * m_oCs.m_fNextAttackCritDamageMult);
        m_oCs.m_bNextAttackGuaranteedCrit = false;
        m_oCs.m_fNextAttackCritDamageMult = 1.0f;
    }
    // the revamp (docs/gameplay/15 §3.3, §3.4): the result's tier, the perfect chain, the ultimate
    const bool l_bUlt = m_oCs.m_bUltimate;
    m_oCs.m_bUltimate = false;
    std::string l_strTier = l_oR.m_bFailed || l_oR.m_iHits == 0 ? toms::tier::g_pszMiss
                     : l_pRes && (l_pRes->m_strName == toms::tier::g_pszPerfect || l_pRes->m_strName == toms::tier::g_pszGreat) ? l_pRes->m_strName : toms::tier::g_pszHit;
    if (l_oR.m_iPerfects >= 0 && l_strTier != toms::tier::g_pszMiss)   // a touch play (16 §3): perfect when all hit and half were perfect
        l_strTier = l_oR.m_iHits >= l_oR.m_iPoints && l_oR.m_iPerfects * 2 >= l_oR.m_iPoints ? toms::tier::g_pszPerfect : l_oR.m_iHits >= l_oR.m_iPoints || l_oR.m_iHits * 5 >= l_oR.m_iPoints * 3 ? toms::tier::g_pszGreat : toms::tier::g_pszHit;
    if (l_strTier == toms::tier::g_pszPerfect) m_oCs.m_iChain = std::min(m_oTuning.m_oFeel.m_iChainMax, m_oCs.m_iChain + 1);
    else if (l_strTier == toms::tier::g_pszMiss) m_oCs.m_iChain = 0;
    m_oCs.m_iBestChain = std::max(m_oCs.m_iBestChain, m_oCs.m_iChain);
    if (l_strTier == toms::tier::g_pszPerfect) m_oCs.m_iPerfects++;
    m_oCs.m_iAttacksDone++;
    if (!l_bUlt) m_oCs.m_iHeroNormal++;   // (an ultimate is counted when it starts)
    if (m_oCs.m_iChain > 1) l_iDmg = (int)std::lround(l_iDmg * (1.0f + m_oTuning.m_oFeel.m_fChainStep * (float)(m_oCs.m_iChain - 1)));
    if (l_bUlt) l_iDmg = (int)std::lround(l_iDmg * (l_oFoe.m_iStaggerMs > 0 ? 4.0f : 2.0f));   // ×2, ×4 in a break
    f_BattleEvent(toms::battle_event::g_pszCombo, -1, l_iT, l_oR.m_iHits, std::to_string(l_oR.m_iHits) + "/" + std::to_string(l_oR.m_iPoints) + (l_oR.m_bFailed ? " failed" : "") +
                                          (l_pRes && !l_pRes->m_strName.empty() ? " " + l_pRes->m_strName : std::string()));
    const int l_iDealt = m_oCs.m_iPlayDealt;   // the play's answers already hit (16 §3): this is the rest of the attack
    m_oCs.m_iPlayDealt = 0;
    l_iDmg = f_MemoryHit(l_iT, l_iDmg);
    if (l_oR.m_bStopped) l_iDmg = 0;
    else if (l_iDealt > 0) l_iDmg = std::max(0, l_iDmg - l_iDealt);
    l_iDmg = f_MetalCap(l_iT, l_iDmg, l_oRoll.m_bCrit);   // a metal body: 0 or 1 unless critical
    f_BattleEvent(toms::battle_event::g_pszHit, -1, l_iT, l_iDmg);
    m_oBView.m_iLastAttackDamage = l_oR.m_bFailed || l_oR.m_iHits == 0 ? 0 : std::max(l_iDmg, l_iDealt);   // the battle rig: attack, or miss for a fail
    if (m_oBView.m_iLastAttackDamage > 0 && !l_bUlt) f_AttackCry();   // (a combo shouted at its first cut)
    m_oVoice.f_AttackOver();
    if (l_iDmg > 0 && !l_oR.m_bFailed) m_oCs.m_iSuperCharge = std::min(f_SuperCap(), m_oCs.m_iSuperCharge + 1);
    if (l_pRes && !l_pRes->m_strSound.empty()) m_oAudio.f_Play(l_pRes->m_strSound);
    else if (!l_bStopped) f_PlayerLook(toms::state::g_pszAttack);
    if (l_bStopped) f_PopWord(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszWordComboBreak), -1, toms::pop_style::g_pszEarly);
    f_StartAttackPause(true);   // (the hero's own hit: the monsters fill on)
    // a weapon whose count goes on from attack to attack (the bow): each attack is one hit of its combo (17 §19)
    const bool l_bKeepCombo = l_oWp.m_bComboKeep && !l_bUlt;
    if (l_bKeepCombo) m_oCs.m_iComboCount = l_oR.m_bFailed || l_oR.m_iHits == 0 || l_bGraze ? 0 : m_oCs.m_iComboCount + 1;
    const toms::sComboTier* l_pComboTier = l_bKeepCombo ? l_oWp.f_ComboTierAt(m_oCs.m_iComboCount) : nullptr;
    if (l_bKeepCombo) f_ComboWord();
    // what shows as it touches (docs/gameplay/42 §6.1)
    toms::sHeroBlow l_oBlow;
    l_oBlow.m_iFoe = l_iT;
    l_oBlow.m_iDamage = l_iDmg;
    l_oBlow.m_strStyle = l_bUlt ? toms::pop_style::g_pszPerfect : l_strTier;
    l_oBlow.m_bNumber = l_iDmg > 0 || (l_iDealt == 0 && !l_oR.m_bStopped);   // (stopped at the first hint: a miss, nothing was blocked)
    l_oBlow.m_strFeel = l_bUlt ? std::string(toms::moment::g_pszUltimate) : l_pComboTier && !l_pComboTier->m_strFeel.empty() ? l_pComboTier->m_strFeel : l_strTier;
    const float l_fBurst = std::exchange(m_oBView.m_fArrowBurst, 0.0f);
    // the clip it plays: the ultimate's or the result's big one, if the hero has it; its blow is when the number and the hit show
    const std::string l_strBigClip = l_bUlt ? std::string(toms::state::g_pszAttackBig) : l_pComboTier ? l_pComboTier->m_strClip : l_pRes ? l_pRes->m_strAnim : std::string();
    const bool l_bBig = m_oBView.m_iLastAttackDamage > 0 && !l_strBigClip.empty() && m_oBView.m_upHero && m_oBView.m_upHero->f_Has(l_strBigClip);
    if (m_oCs.m_iChain > 1) f_PopWord(f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszWordChain), toms::field::g_pszN, std::to_string(m_oCs.m_iChain)), -1, toms::pop_style::g_pszChain);
    if (l_bStopped) l_oBlow.m_strFeel.clear();
    if (m_oBView.m_iLastAttackDamage > 0 && !l_bStopped) {   // the weapon's particles for its level (or the result's): off it now, on the monster with the number
        if (const toms::sWeaponFx* l_pFx = f_BattleWeaponFx(l_bUlt)) {
            f_PlayReleaseFx(l_pFx->m_strRelease);
            l_oBlow.m_strFx = l_pComboTier && !l_pComboTier->m_strFx.empty() ? l_pComboTier->m_strFx : l_pRes && !l_pRes->m_strFx.empty() ? l_pRes->m_strFx : l_pFx->m_strHit;
        }
    } else if (l_pRes && !l_pRes->m_strFx.empty()) {
        f_PlayBattleFx(l_pRes->m_strFx, -1);   // a miss: the result's effect at the player (weapon_play.json "miss_puff")
    }
    if (f_BattleRigReady() && !l_bStopped) {   // (stopped: his last cut plays to its end)
        f_SetBattleRigState(m_oBView.m_iLastAttackDamage > 0 ? toms::state::g_pszAttack : toms::state::g_pszMiss, true, l_bBig ? l_strBigClip : std::string());
    }
    if (m_oBView.m_iLastAttackDamage > 0 && l_fBurst > 0.0f) {   // the arrow bursts where it hits (20 §4)
        l_oBlow.m_bArrow = true;
        l_oBlow.m_strBurst = toms::weapon_fx::g_pszBowExplode;
        l_oBlow.m_fBurstScale = l_fBurst;
        l_oBlow.m_strSound = f_FeelFx().value(toms::field::g_pszBow, nlohmann::json::object()).value(toms::field::g_pszExplodeSound, std::string(toms::key::g_pszSfxExplosion));
        l_oBlow.m_fPitch = 1.15f - 0.3f * l_oR.m_fCharge;
        l_oBlow.m_fVolume = 0.85f;
    }
    if (!l_bStopped) f_StartBlow(l_oBlow, f_ContactMs());
    m_oBlows.f_With(l_iT, [this, l_oRoll, l_iT, l_strTier, l_strMove = l_pRes ? l_pRes->m_strMove : std::string()] {
        f_PopHitRoll(l_oRoll, l_iT);
        // its named move (07 §5.4): the result row's "move", over the monster; the chain by the player
        if (!l_strMove.empty() && m_oLocale.f_Has(l_strMove)) f_PopWord(m_oLocale.f_Tr(l_strMove), l_iT, toms::pop_style::g_pszMove + l_strTier);
    });
    f_DamageFoe(l_iT, l_iDmg);
    f_AfterWeaponAttack(l_iT, l_iDealt + l_iDmg, l_bUlt);
    const std::string l_strCombo = f_TrParam(f_TrParam(m_oLocale.f_Tr(l_oR.m_bFailed ? toms::BATTLE_TEXT::g_pszComboFail : toms::BATTLE_TEXT::g_pszComboHits), toms::field::g_pszHits,
                                              std::to_string(l_oR.m_iHits)), "n", std::to_string(l_oR.m_iPoints));
    std::string l_strHitText = f_TrParam(m_oLocale.f_Tr(l_bGuardedHit ? toms::BATTLE_TEXT::g_pszGuarding : toms::BATTLE_TEXT::g_pszHit), toms::field::g_pszDmg, std::to_string(l_iDmg));
    l_strHitText = f_TrParam(l_strHitText, toms::field::g_pszName, f_FoeLogName(l_iT));
    if (l_pRes && !l_pRes->m_strName.empty() && m_oLocale.f_Has("battle.result." + l_pRes->m_strName))
        l_strHitText = m_oLocale.f_Tr("battle.result." + l_pRes->m_strName) + " " + l_strHitText;
    if (f_AfterPlayerHit(l_strCombo + " " + l_strHitText, l_strCombo + " " + f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCritWin), toms::field::g_pszDmg, std::to_string(l_iDmg))))
        return;
    if (!m_oCs.m_vFoes[(size_t)l_iT].f_Down()) {
        sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iT];
        std::string l_strExtra;
        if (l_bGuardBroken) {
            l_strExtra = f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszGuardBroken), toms::field::g_pszName, l_oF.m_oEnemy.m_strName);
            f_BattleEvent(toms::battle_event::g_pszGuardBreak, -1, l_iT);
            l_oF.m_iClockMs = 0;
            f_ChooseFoeMove(l_iT);
        } else if (l_bSpellBroken) {
            l_strExtra = f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszSpellBroken), toms::field::g_pszName, l_oF.m_oEnemy.m_strName);
            f_BattleEvent(toms::battle_event::g_pszSpellBreak, -1, l_iT);
            l_oF.m_iClockMs = 0;
            f_ChooseFoeMove(l_iT);
        }
        if (l_pRes) {
            if (l_pRes->m_iStunMs > 0) f_StunFoe(l_iT, l_pRes->m_iStunMs, 1.0f, false);
            if (l_pRes->m_iPushMs > 0) m_oCs.m_vFoes[(size_t)l_iT].m_iClockMs -= l_pRes->m_iPushMs;
        }
        // the break gauge (13 §6.4): matched points fill it; full, the monster is stunned and takes more
        const float l_fAdd = l_oR.m_bFailed ? 0.0f : (float)l_oR.m_iHits + (l_pRes ? l_pRes->m_fBreakAdd : 0.0f) +
                                                (l_bGuardBroken ? (float)m_oTuning.m_oBreakSettings.m_iGuardBreak : 0.0f);
        if (m_oCs.m_vFoes[(size_t)l_iT].m_iStaggerMs <= 0 || !m_oCs.m_vFoes[(size_t)l_iT].m_bBroken)
            if (toms::f_AddBreak(m_oCs.m_vFoes[(size_t)l_iT].m_fBreakGauge, l_fAdd, f_FoeBreakPoints(l_iT))) {
                f_StunFoe(l_iT, m_oTuning.m_oBreakSettings.m_iBrokenMs, m_oTuning.m_oBreakSettings.m_fBrokenDamage, true);
                l_strExtra = f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszBreak), toms::field::g_pszName, m_oCs.m_vFoes[(size_t)l_iT].m_oEnemy.m_strName);
            }
        if (l_oR.m_iHits == l_oR.m_iPoints && !l_oR.m_bFailed) {
            toms::sEventCheck l_oC;
            l_oC.m_strOn = "perfectHit";
            f_RunFoeEvents(l_iT, l_oC);
        }
        if (!l_strExtra.empty() && m_oCs.m_bActive) m_oCs.m_strLog += " " + l_strExtra;
    }
    if (m_oCs.m_bActive) f_EndTurn();   // he recovers (AGI shortens it), the monsters may attack
}

void toms::cBattleSystem::f_BattleMoveToCell(int l_iCell) {
    if (f_CellIntroOn() || f_DodgeOn()) return;
    if (!f_BattleCellsOn() || m_oCs.m_bWinPending || m_oCs.m_oSkill.m_bOn) return;
    if (l_iCell < 0 || l_iCell >= m_oCs.m_iCellCols * m_oCs.m_iCellRows || l_iCell == m_oCs.m_iHeroCell) return;
    m_oCs.m_iHeroCell = l_iCell;
    f_BattleEvent(toms::battle_event::g_pszMove, -1, -1, l_iCell);
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
}

void toms::cBattleSystem::f_BattleStepCell(int l_iDx, int l_iDy) { f_BattleMoveToCell(toms::f_CellStep(m_oCs.m_iHeroCell, l_iDx, l_iDy, m_oCs.m_iCellCols, m_oCs.m_iCellRows)); }

void toms::cBattleSystem::f_BattleTapDefense() {
    if (f_DodgeOn()) { m_upDodge->f_Press(); return; }
    if (f_MomentOn()) { m_oAttackMoment.f_Guard((int)std::lround((float)m_oTuning.m_oGuard.m_iParryMs * m_oDefend.f_ParryMul())); return; }   // a monster attack's beat: the guard answers it (docs/gameplay/27 §2.3)
    if (f_CellIntroOn()) return;
    if (!m_oCs.m_bActive || m_oCs.m_bWinPending || m_oCs.m_oSkill.m_bOn) return;
    if (m_oTuning.m_oGuard.m_strMode == toms::guard_mode::g_pszWarn) {   // only while an "!" shows over a monster (16 §4.2); it stops the player's attack
        if (m_oCs.m_iGuardLockMs > 0 || m_oCs.m_iGuardAtMs >= 0) return;
        f_StopOwnAttack();
        bool l_bWarned = false;
        for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size(); l_nI++) l_bWarned = l_bWarned || f_FoeWarning((int)l_nI);
        if (!l_bWarned) {   // no "!": too early; the guard locks a moment
            f_PopWord(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszWordEarly), -1, toms::pop_style::g_pszEarly);
            m_oCs.m_iGuardLockMs = m_oTuning.m_oGuard.m_iMissLockMs;
            m_oAudio.f_Play(toms::key::g_pszSfxDeny);
            return;
        }
        if (m_oCs.m_ePace == toms::ePace::Stamina) {
            if (m_oCs.m_fStamina < (float)m_oTuning.m_oPaceSettings.m_iGuardCost) { m_oCs.m_strLog = m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszNoStamina); m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }
            m_oCs.m_fStamina -= (float)m_oTuning.m_oPaceSettings.m_iGuardCost;
        }
        m_oCs.m_iGuardAtMs = m_oCs.m_iClockMs;
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        return;
    }
    if (m_oTuning.m_oGuard.m_strMode == toms::guard_mode::g_pszTiming) {   // one button (docs/gameplay/15 §3.2): it answers the next hit, judged when it lands
        if (m_oCs.m_iGuardCdMs > 0) return;
        if (m_oCs.m_ePace == toms::ePace::Stamina) {
            if (m_oCs.m_fStamina < (float)m_oTuning.m_oPaceSettings.m_iGuardCost) { m_oCs.m_strLog = m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszNoStamina); m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }
            m_oCs.m_fStamina -= (float)m_oTuning.m_oPaceSettings.m_iGuardCost;
        }
        m_oCs.m_iGuardAtMs = m_oCs.m_iClockMs;
        m_oCs.m_iGuardCdMs = m_oTuning.m_oGuard.m_iCooldownMs;
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        return;
    }
    if (m_oCs.m_ePace == toms::ePace::Stamina) {   // each guard tap costs stamina, no wait (docs/gameplay/13 §6.3)
        if (m_oCs.m_fStamina < (float)m_oTuning.m_oPaceSettings.m_iGuardCost) {
            m_oCs.m_strLog = m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszNoStamina);
            m_oAudio.f_Play(toms::key::g_pszSfxDeny);
            return;
        }
        m_oCs.m_fStamina -= (float)m_oTuning.m_oPaceSettings.m_iGuardCost;
        f_ResolveDefenseTap();
        return;
    }
    if (m_oCs.m_oDefBar.m_bCooling) return;
    f_ResolveDefenseTap();
    m_oCs.m_oDefBar.m_bCooling = true;
    m_oCs.m_oDefBar.m_iCooldownMs = m_oProgress.f_BarCooldownMs();
}

// Super Attack: a guaranteed, no-timing-required strong hit once the gauge is full (§4 of
// docs/design/BATTLE_SYSTEM_V2_PROPOSALS.md) -- resolved at power=100 against the Attack Bar's own
// (equipment-tuned) maxMult ceiling, the same number a manual Perfect release already reaches.
// Independent of the Attack bar's own cooldown; doesn't touch it.
// The ultimate (docs/gameplay/15 §3.4; 14's 絕招): when the super charge is full, the weapon's finisher. A cut-in holds the
// fight a moment, then a harder play starts at once with a full charge (two more points); its hit does ×2, ×4 in a
// break, with the weapon's best effects and its big clip (resolveCombo).
// It may be used now: the hero's turn to choose (docs/gameplay/41) and the gauge full.
bool toms::cBattleSystem::f_SuperUsable() const {
    return m_oCs.m_bActive && !m_oCs.m_bWinPending && f_MayAct() && m_oCs.m_iSuperCharge >= m_oRun.f_SuperMax();
}

// The moves this weapon may use now: a chained one among them keeps the charge filling
int toms::cBattleSystem::f_SuperCap() const {
    std::vector<const toms::sSpecialMove*> l_vMoves = toms::f_SkillPickMoves(m_oSpecialMoves, m_oGear.f_WeaponKey(), f_BoundUltimate());
    const int l_iLevel = m_oWeaponLevels.f_Level(m_oGear.f_WeaponKey());
    l_vMoves.erase(std::remove_if(l_vMoves.begin(), l_vMoves.end(), [l_iLevel](const toms::sSpecialMove* l_pM) { return l_iLevel < l_pM->m_iWeaponLevel; }), l_vMoves.end());
    return toms::f_ChargeCap(l_vMoves, m_oRun.f_SuperMax(), m_oRun.f_BaseSuperMax());
}

// The move bound to the weapon in data (17 §16 Q49; a scenario may bind another): "" for none.
std::string toms::cBattleSystem::f_BoundUltimate() const {
    return !m_oScenario.m_strUltimateOverride.empty() ? m_oScenario.m_strUltimateOverride : m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).m_strUltimate;
}

// A move used as the ultimate (the button, or the skill picker: Q37): the gauge spent, then the move cuts in (its
// introduction and play, docs/gameplay/22 §4.2).
void toms::cBattleSystem::f_UseMoveAsUltimate(const toms::sSpecialMove& l_oD) {
    m_oCommands.f_Act();
    const int l_iSteps = toms::f_ChargeSteps(l_oD, m_oCs.m_iSuperCharge, m_oRun.f_SuperMax(), m_oRun.f_BaseSuperMax());
    m_oCs.m_iSuperCharge = 0;
    m_oCs.m_bUltimate = true;
    m_oCs.m_iHeroSpecial++;
    const std::string l_strS = m_oTuning.m_oFeel.f_Sound(toms::moment::g_pszUltimate);
    if (!l_strS.empty()) m_oAudio.f_Play(l_strS);
    f_StartSkill(l_oD, -1);
    m_oCs.m_oSkill.m_iCut = toms::f_Chained(l_oD) ? l_iSteps : 0;
}

// The bound move, else one naming this weapon
const toms::sSpecialMove* toms::cBattleSystem::f_UltimateMove() const {
    const std::string l_strBound = f_BoundUltimate();
    const toms::sSpecialMove* l_pBound = l_strBound.empty() ? nullptr : m_oSpecialMoves.f_Find(l_strBound);
    if (!l_strBound.empty() && !l_pBound) std::fprintf(stderr, "[battle] the ultimate '%s' is not in special_moves.json\n", l_strBound.c_str());
    return l_pBound ? l_pBound : m_oSpecialMoves.f_ForWeapon(m_oGear.f_WeaponKey(), toms::move_use::g_pszUltimate);
}

void toms::cBattleSystem::f_BattleTapSuper() {
    if (!f_SuperUsable()) return;
    if (!m_bCommandStarts) {   // its key (G): the same as its row in the menu, the camera too
        toms::sCommandChoice l_oC;
        l_oC.m_eDo = toms::eHeroCommand::Ultimate;
        f_DoCommand(l_oC);
        return;
    }
    const std::string l_strKey = m_oGear.f_WeaponKey();
    if (const toms::sSpecialMove* l_pD = f_UltimateMove()) {   // the weapon's own move (16 §6): it cuts in
        f_UseMoveAsUltimate(*l_pD);
        return;
    }
    m_oCommands.f_Act();
    m_oCs.m_iSuperCharge = 0;
    m_oCs.m_bUltimate = true;
    m_oCs.m_iHeroSpecial++;
    const std::string l_strName = m_oData.m_mapEquipmentDefs.count(l_strKey) ? m_oItems.f_Name(l_strKey, m_oLocale) : m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszUnarmed);
    f_ShowBanner(f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszWordUltimate), toms::field::g_pszName, l_strName), toms::banner::g_pszUltimate, 900);
    m_oCs.m_iHitStopMs = std::max(m_oCs.m_iHitStopMs, m_oSettings.m_bReduceEffects ? 200 : 600);   // the cut-in holds the fight
    const std::string l_strS = m_oTuning.m_oFeel.f_Sound(toms::moment::g_pszUltimate);
    if (!l_strS.empty()) m_oAudio.f_Play(l_strS);
    toms::sComboSettings l_oCset = toms::f_ComboSettings(m_oTuning.m_oWeaponPlay.f_Get(l_strKey), m_oWeaponLevels.f_Level(l_strKey));
    l_oCset.m_iPoints += 2;
    m_oCs.m_oAtkBar.m_bCooling = false;
    if (f_BattlePlayType() != toms::ePlayType::eTRACK) {   // the weapon's own play, harder (it cuts in over the normal one)
        m_oCs.m_oTouch.f_Stop();
        m_oCs.m_bTouchPaid = false;
        m_oCs.m_iPlayDealt = 0;
        f_ArmTouchPlay(true, l_oCset.m_iPoints);
    } else {
        m_oCs.m_oCombo.f_Start(l_oCset, 1.0f);
    }
    f_BattleEvent(toms::battle_event::g_pszSuper, -1, m_oCs.m_iTarget, l_oCset.m_iPoints, toms::move_use::g_pszUltimate);
    m_oCs.m_strLog = m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszComboGo);
}

// Equipment actives (2026-09-17, rewired onto equipment_actives.h -- see CombatState's own
// comment for why): a no-op unless the currently equipped gear grants an active
// (equippedActives()) and toms::canUseActive() says this battle still has a use of it, off
// cooldown, with no st_silence in effect. Only one active fires at a time -- the first slice's
// single on-screen button -- matching ids[0], same as before this rewire. "guaranteedCrit" arms
// a flag consumed by the next resolveAttackTap() (a buff on the next attack, not an attack in its
// own right, per a_qingxiao_edge's "下一次攻擊..." description); "surviveLethal" arms a flag
// consumed by the next resolveEnemyClockFire() that would otherwise end the fight.
// ActiveDefinition carries no display name yet (a real, still-open content gap) -- the log falls
// back to the raw id rather than inventing a name lookup this rewire doesn't own.
void toms::cBattleSystem::f_BattleTapActive() {
    if (!m_oCs.m_bActive || !m_oCommands.f_Choosing()) return;
    auto l_vIds = toms::f_EquippedActives(m_oGear.f_Equipped(), m_oData.m_mapEquipmentDefs);
    if (l_vIds.empty()) return;
    const std::string& l_strId = l_vIds[0];
    if (!toms::f_CanUseActive(l_strId, m_oData.m_mapActiveDefs, m_oCs.m_mapActiveRuntime, m_oCs.m_oActiveStatus)) return;
    toms::sActiveEffect l_oEff = toms::f_UseActive(l_strId, m_oData.m_mapActiveDefs, m_oCs.m_mapActiveRuntime, m_oCs.m_oActiveStatus);
    if (!l_oEff.m_bFired) return;
    if (l_oEff.m_bGuaranteedCrit) {
        m_oCs.m_bNextAttackGuaranteedCrit = true;
        m_oCs.m_fNextAttackCritDamageMult = l_oEff.m_fDamageMultiplier;
    }
    if (l_oEff.m_bSurviveLethal) m_oCs.m_bSurvivalArmed = true;
    m_oCs.m_strLog = f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszActiveArmed), toms::field::g_pszName, l_strId);
    f_BattleEvent(toms::battle_event::g_pszActive, -1, -1, 0, l_strId);
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
}
