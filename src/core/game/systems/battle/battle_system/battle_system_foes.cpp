// battle_system_foes.cpp -- game_combat_foes.cpp's code, part of cBattleSystem (see battle_system.h).
#include "battle_system.h"

#include "actor_cast.h"

#include "Audio.h"
#include "battle_cells.h"
#include "battle_party.h"
#include "battle_rules.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "combat_system.h"
#include "combo_play.h"
#include "damage_formula.h"
#include "equipment_system.h"
#include "field_keys.h"   // toms::field: every data field by its constant
#include "floor_rules.h"
#include "game_helpers.h"
#include "game_names.h"
#include "tower_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "game_settings.h"
#include "localization.h"
#include "magic_book.h"
#include "owned_gear.h"
#include "power_bar.h"
#include "res_keys.h"
#include "save_system.h"
#include "special_moves.h"
#include "story_controller.h"
#include "safe_timer.h"
#include "text_keys.h"   // toms::<GROUP>_TEXT: every line of text by its key

#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

using namespace toms::game_detail;

int toms::cBattleSystem::f_FoeBreakPoints(int l_iFoe) const {
    const int l_iOwn = m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_iBreakPoints;
    return l_iOwn > 0 ? l_iOwn : m_oTuning.m_oBreakSettings.m_iPoints;
}

std::string toms::cBattleSystem::f_FoeLogName(int l_iFoe) const {
    return l_iFoe >= 0 && l_iFoe < (int)m_oCs.m_vFoes.size() ? m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strName : std::string();
}

void toms::cBattleSystem::f_StartCellIntro(int l_iFoe) {
    m_oCs.m_bCellIntroStarted = true;
    m_oCs.m_iCellIntroMs = m_oCellRules.m_iIntroMs;
    if (m_oCellRules.m_iIntroMs <= 0) { m_oCs.m_bCellsShown = true; return; }
    f_BattleEvent(toms::battle_event::g_pszCellIntro, l_iFoe, -1, m_oCellRules.m_iIntroMs);
    f_FoeLook(l_iFoe, m_oCellRules.m_strIntroClip);
    f_PlayBattleFx(m_oCellRules.m_strIntroFx, l_iFoe);
    const bool l_bReduced = m_oSettings.m_bReduceEffects;
    // (no close-up here: the camera comes close on a monster only as it is about to attack, f_StartFoeIntro; the owner,
    // 2026-11-27: "make the camera close to the boss only when it is going to attack")
    if (!m_oCellRules.m_strIntroText.empty())
        f_ShowBanner(f_TrParam(m_oLocale.f_Tr(m_oCellRules.m_strIntroText), toms::field::g_pszName, m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strName), toms::banner::g_pszLine, m_oCellRules.m_iIntroUiMs);
    f_FeelMoment(toms::moment::g_pszPhase);
}

void toms::cBattleSystem::f_InitFoeMp(sCombatState::sFoe& l_oF) const {
    l_oF.m_oMp = toms::f_MonsterMpFor(m_oTuning.m_oMonsterMp, l_oF.m_oEnemy.m_jMp);
    l_oF.m_fMp = (float)l_oF.m_oMp.m_iStart;
}

int toms::cBattleSystem::f_FoeMoveMp(int l_iFoe, const std::string& l_strMove) const {
    const toms::sMoveDef& l_oM = m_oTuning.m_oMoves.f_Get(l_strMove);
    if (l_oM.m_iMp >= 0) return l_oM.m_iMp;
    return l_oM.m_strShape.empty() ? 0 : m_oCs.m_vFoes[(size_t)l_iFoe].m_oMp.m_iSpecialCost;
}

void toms::cBattleSystem::f_ChooseFoeMove(int l_iFoe) {
    sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    const float l_fRoll = std::uniform_real_distribution<float>(0.0f, 1.0f)(m_oMoveRng);
    // the moves it cannot pay for (its MP: the owner, 2026-11-25) are left out of the roll; each move's "chance" shares the rest
    std::vector<bool> l_vAllowed;
    for (const toms::sMoveChoice& l_oC : l_oF.m_oEnemy.m_vMoves) l_vAllowed.push_back((float)f_FoeMoveMp(l_iFoe, l_oC.m_strId) <= l_oF.m_fMp + 0.001f);
    l_oF.m_strMove = toms::f_PickMove(l_oF.m_oEnemy.m_vMoves, l_fRoll, &l_vAllowed);
    if (const toms::sTutorialStep* l_pStep = f_TutorialStepNow(); l_pStep && !l_pStep->m_strMove.empty()) l_oF.m_strMove = l_pStep->m_strMove;
    l_oF.m_fMp = std::max(0.0f, l_oF.m_fMp - (float)f_FoeMoveMp(l_iFoe, l_oF.m_strMove));   // paid now (the tutorial's lesson too, down to 0)
    l_oF.m_uDanger = 0u;
    l_oF.m_iPowerMs = 0;
    l_oF.m_bPowered = false;
    l_oF.m_bOpener = false;
    const toms::sMoveDef& l_oM = m_oTuning.m_oMoves.f_Get(l_oF.m_strMove);
    l_oF.m_iMoveMs = f_FoeMoveMs(l_oF, l_oM);
    if (!l_oF.m_oEnemy.m_vMoves.empty()) f_BattleEvent(toms::battle_event::g_pszIntent, l_iFoe, -1, l_oF.m_iMoveMs, l_oF.m_strMove);   // (a plain striker: always the same)
}

void toms::cBattleSystem::f_StepFoes(int l_iDtMs) {
    for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size() && m_oCs.m_bActive; l_nI++) {
        const int l_iFoe = (int)l_nI;
        {
            toms::sEventCheck l_oC;   // timed events run on battle time
            l_oC.m_strOn = "everyMs";
            l_oC.m_iMsBefore = m_oCs.m_iClockMs - l_iDtMs;
            l_oC.m_iMsAfter = m_oCs.m_iClockMs;
            if (!m_oCs.m_vFoes[l_nI].f_Down()) f_RunFoeEvents(l_iFoe, l_oC);
        }
        if (!m_oCs.m_bActive) return;
        sCombatState::sFoe& l_oF = m_oCs.m_vFoes[l_nI];
        if (l_oF.f_Down()) continue;
        if (const toms::sTutorialStep* l_pStep = f_TutorialStepNow(); l_pStep && l_pStep->m_bHold) continue;   // the tutorial: it waits
        // its clock: toms::CombatSystem (combat_system.h) says what it did; what that shows or starts is the game's
        toms::sFoeContext l_oCtx;
        l_oCtx.m_bComboRunning = f_AttackRunning();
        l_oCtx.m_bMoveIsJabs = m_oTuning.m_oMoves.f_Get(l_oF.m_strMove).m_eKind == toms::eMoveKind::Jabs;
        // (Defend: the monsters' bars run faster until one attacks)
        const toms::eFoeStep l_eStep = m_oCombat.f_StepFoe(l_oF, (int)std::lround((float)l_iDtMs * f_DefendValue(toms::field::g_pszClock, 3.0f)), l_oCtx);
        // the command menu (docs/gameplay/41): no monster attacks before the hero's command is finished, and then each once
        const bool l_bHeld = f_FoesHeld() || l_oF.m_bStruck;
        if (l_eStep == toms::eFoeStep::Stunned || l_eStep == toms::eFoeStep::StunOver) {
            if (l_eStep == toms::eFoeStep::StunOver) { l_oF.m_fStaggerDamage = 1.0f; l_oF.m_bBroken = false; }
            l_oF.m_uDanger = 0u;   // stunned: the danger goes out, and lights again when its hit comes near
            continue;
        }
        if (l_eStep == toms::eFoeStep::VolleyHit) { f_ResolveEnemyClockFire(l_iFoe); continue; }   // a run of hits: the next one
        if (l_eStep != toms::eFoeStep::Ticked) continue;   // a run's gap, a combo waited for, a power-up (the cells stay lit)
        l_oF.m_fMp = std::min((float)l_oF.m_oMp.m_iMax, l_oF.m_fMp + l_oF.m_oMp.m_fRegen * (float)l_iDtMs / 1000.0f);   // its MP refills on its own clock
        {   // the cells its hit covers light up, aimed at where the hero is now (docs/gameplay/19 §2.1)
            const toms::sMoveDef& l_oMv = m_oTuning.m_oMoves.f_Get(l_oF.m_strMove);
            const bool l_bWarnDue = !l_oMv.m_strShape.empty() && !l_oF.m_uDanger && l_oF.m_iMoveMs - l_oF.m_iClockMs <= m_oCellRules.m_iWarnMs;
            if (l_bWarnDue && l_bHeld) {
                // its warning (cells, power-up) waits as its attack does; its clock fills on to full meanwhile
            } else if (l_bWarnDue && m_oCombat.m_oRules.m_bAttackHoldsFoeFire && f_HeroAttackBusy()) {
                // the hero's attack is never cut into (the owner, 2026-12-08: "苔蛙要使出特殊攻擊" stopped it): its special's
                // warning (the cells, the first one's moment that stops the fight, its power-up) waits for the attack to end.
                // Its clock counts on to full meanwhile (the owner, 2026-12-08: "it should keep reduce time"); full, it waits
                // for the attack (f_FoeFire), then shows its warning and strikes right after it
            } else if (l_bWarnDue) {
                const bool l_bLate = l_oF.m_iClockMs >= l_oF.m_iMoveMs;   // its time ran out in the hero's attack
                l_oF.m_uDanger = toms::f_PickDanger(m_oCellRules, l_oMv.m_strShape, m_oCs.m_iHeroCell, std::uniform_real_distribution<float>(0.0f, 1.0f)(m_oMoveRng), m_oCs.m_iCellCols, m_oCs.m_iCellRows);
                f_BattleEvent(toms::battle_event::g_pszDanger, l_iFoe, -1, (int)l_oF.m_uDanger, l_oMv.m_strShape);
                const bool l_bIntro = !m_oCs.m_bCellIntroStarted;
                if (l_bIntro) f_StartCellIntro(l_iFoe);   // the fight's first: a moment of its own
                f_Battle3DDangerShot(l_iFoe, l_bIntro);
                f_StartFoePower(l_iFoe, l_bIntro);
                if (l_bLate) continue;   // its warning first (the cells, the power-up: the time to dodge), then it strikes at once
            }
        }
        // held with no beat of its own to show the attack (the lessons): it keeps the time of its "!", so it can be guarded
        if (l_bHeld && !f_UseAttackMoment(l_iFoe) && !l_oF.m_uDanger)
            l_oF.m_iClockMs = std::min(l_oF.m_iClockMs, std::max(0, l_oF.m_iMoveMs - f_MoveWarnMs(m_oTuning.m_oMoves.f_Get(l_oF.m_strMove)) - 1));
        if (l_oF.m_bPowered && l_oF.m_uDanger) {   // charging: energy drawn in, again and again
            l_oF.m_iChargeFxMs -= l_iDtMs;
            if (l_oF.m_iChargeFxMs <= 0) {
                const nlohmann::json l_jS = f_FeelFx().value(toms::field::g_pszSpecialAttack, nlohmann::json::object());
                l_oF.m_iChargeFxMs = std::max(100, l_jS.value(toms::field::g_pszChargeFxEveryMs, 450));
                f_PlayBattleFx(l_jS.value(toms::field::g_pszChargeFx, std::string("monster_charge")), l_iFoe);
            }
        }
        // full: it strikes, or waits (the hero's attack is never cut off; one monster's attack at a time: combat_system.h)
        l_oCtx.m_bHeroBusy = f_HeroAttackBusy();
        l_oCtx.m_bOtherAttackOn = f_MomentOn() || m_oCs.m_iIntroFoeFire >= 0 || l_bHeld;
        if (m_oCombat.f_FoeFire(l_oF, l_oCtx) == toms::eFoeFire::Fire) {
            l_oF.m_bStruck = true;
            const toms::sMoveDef& l_oFire = m_oTuning.m_oMoves.f_Get(l_oF.m_strMove);
            const bool l_bIntro = l_oF.m_bPowered && l_oFire.m_strGuardPlay.empty() &&   // (a special guard play brings its own, in its move's finish)
                                  !f_FeelFx().value(toms::field::g_pszSpecialAttack, nlohmann::json::object()).value(toms::field::g_pszIntro, nlohmann::json::object()).value(toms::field::g_pszOff, false);
            if (l_bIntro) f_StartFoeIntro(l_iFoe);   // its introduction first; it lands after (f_BattleFrame)
            else if (f_UseAttackMoment(l_iFoe)) { f_StartAttackMoment(l_iFoe); return; }   // its beat: everything waits (game_moment.cpp)
            else f_ResolveEnemyClockFire(l_iFoe);
        }
    }
}

bool toms::cBattleSystem::f_FoeReadyToFire() const {
    if (!m_oCs.m_bActive || m_oCs.m_bWinPending) return false;
    if (const toms::sTutorialStep* l_pStep = f_TutorialStepNow(); l_pStep && l_pStep->m_bHold) return false;   // (its monsters wait)
    for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes)
        if (!l_oF.f_Down() && (l_oF.m_iVolleyHit > 0 || !l_oF.m_bStruck) && m_oCombat.f_FoeReady(l_oF)) return true;
    return false;
}

int toms::cBattleSystem::f_FoeMoveMs(const sCombatState::sFoe& l_oF, const toms::sMoveDef& l_oM) const {
    return toms::cCombatSystem::f_MoveMs(l_oM.m_iChargeMs, l_oF.m_oEnemy.m_iAtkIntervalMs, l_oM.m_fTime, l_oF.m_fIntervalMul, !l_oM.m_strShape.empty(),
                                        m_oTuning.m_jBattleJson.value(toms::field::g_pszAttackGapScale, 1.0f));
}

void toms::cBattleSystem::f_StunFoe(int l_iFoe, int l_iMs, float l_fDamage, bool l_bBroken) {
    if (l_iMs <= 0) return;
    sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    l_oF.m_iStaggerMs = std::max(l_oF.m_iStaggerMs, l_iMs);
    l_oF.m_fStaggerDamage = std::max(l_oF.m_fStaggerDamage, l_fDamage);
    l_oF.m_bBroken = l_oF.m_bBroken || l_bBroken;
    l_oF.m_iPowerMs = 0;          // stunned: its power-up is lost (it powers up again when its danger lights again)
    l_oF.m_bPowered = false;
    f_BattleEvent(l_bBroken ? toms::battle_event::g_pszBreak : toms::battle_event::g_pszStagger, l_iFoe, -1, l_iMs);
    m_oBlows.f_With(l_iFoe, [this, l_iFoe, l_bBroken] {   // (seen as the blow that did it lands)
        f_FoeLook(l_iFoe, l_bBroken ? toms::state::g_pszBroken : toms::state::g_pszParry);
        if (!l_bBroken) return;   // the break is a moment (15 §3.4): the banner, the screen dims, a stop and a shake
        f_ShowBanner(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszWordBreak), toms::banner::g_pszBreak, 1300);
        m_oCs.m_iDimMs = m_oSettings.m_bReduceEffects ? 0 : 700;
        f_FeelMoment(toms::moment::g_pszBreak);
    });
}

void toms::cBattleSystem::f_DamageFoe(int l_iFoe, int l_iDmg) {
    sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    const float l_fMaxHp = (float)std::max(1, l_oF.m_oEnemy.m_iHp);
    const float l_fBefore = 100.0f * (float)std::max(0, l_oF.m_iHp) / l_fMaxHp;
    l_oF.m_iHp -= l_iDmg;
    toms::sEventCheck l_oC;
    l_oC.m_strOn = "hpBelow";
    l_oC.m_fHpPctBefore = l_fBefore;
    l_oC.m_fHpPctAfter = 100.0f * (float)std::max(0, m_oCs.m_vFoes[(size_t)l_iFoe].m_iHp) / l_fMaxHp;
    f_RunFoeEvents(l_iFoe, l_oC);
    if (m_oCs.m_bActive && m_oCs.m_vFoes[(size_t)l_iFoe].m_iHp <= 0) {   // its last words, or a heal that stands it up again
        toms::sEventCheck l_oD;
        l_oD.m_strOn = "falls";
        f_RunFoeEvents(l_iFoe, l_oD);
    }
}

void toms::cBattleSystem::f_RunFoeEvents(int l_iFoe, const toms::sEventCheck& l_oCheck) {
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    std::vector<toms::sMonsterEvent>& l_vEvs = m_oCs.m_vFoes[(size_t)l_iFoe].m_vEvents;
    std::vector<nlohmann::json> l_vTodo;   // copied: an action may replace the monster and its events
    for (int l_iIdx : toms::f_FireMonsterEvents(l_vEvs, l_oCheck)) {
        f_BattleEvent(toms::battle_event::g_pszEvent, l_iFoe, -1, l_iIdx, l_oCheck.m_strOn);
        l_vTodo.push_back(l_vEvs[(size_t)l_iIdx].m_jActions);
    }
    for (const nlohmann::json& l_jA : l_vTodo) {
        if (!m_oCs.m_bActive) return;
        f_RunFoeActions(l_iFoe, l_jA);
    }
}

void toms::cBattleSystem::f_RunFoeActions(int l_iFoe, const nlohmann::json& l_jActions) {
    if (!l_jActions.is_array()) return;
    bool l_bFled = false;
    for (const nlohmann::json& l_jA : l_jActions) {
        if (!l_jA.is_object() || !m_oCs.m_bActive) continue;
        sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
        if (l_jA.contains(toms::field::g_pszSay) && l_jA[toms::field::g_pszSay].is_string()) {
            const std::string l_strS = l_jA[toms::field::g_pszSay].get<std::string>();
            m_oCs.m_strLog = m_oLocale.f_Has(l_strS) ? m_oLocale.f_Tr(l_strS) : l_strS;
            f_ShowBanner(m_oCs.m_strLog, toms::banner::g_pszLine, 2000);   // a phase change is a moment too (15 §3.5)
            f_FeelMoment(toms::moment::g_pszPhase);
            f_BattleEvent(toms::battle_event::g_pszSay, l_iFoe, -1, 0, l_strS);
        }
        if (l_jA.contains(toms::field::g_pszStat) && l_jA[toms::field::g_pszStat].is_string()) {
            const std::string l_strSt = l_jA[toms::field::g_pszStat].get<std::string>();
            const float l_fMul = l_jA.value(toms::field::g_pszMul, 1.0f);
            const int l_iAdd = l_jA.value(toms::field::g_pszAdd, 0);
            if (l_strSt == "atk") { l_oF.m_fAtkMul *= l_fMul; l_oF.m_oEnemy.m_iAtk += l_iAdd; }
            else if (l_strSt == "def") { l_oF.m_fDefMul *= l_fMul; l_oF.m_oEnemy.m_iDef += l_iAdd; }
            else if (l_strSt == "interval") { l_oF.m_fIntervalMul *= l_fMul; l_oF.m_oEnemy.m_iAtkIntervalMs += l_iAdd; }
            f_BattleEvent(toms::battle_event::g_pszStat, l_iFoe, -1, l_iAdd, l_strSt + " x" + std::to_string(l_fMul).substr(0, 4));
        }
        if (const auto l_oItPhase = l_jA.find(toms::field::g_pszPhase); l_oItPhase != l_jA.end() && l_oItPhase->is_object()) m_oBossShow.f_Queue(l_iFoe, *l_oItPhase);
        if (l_jA.contains(toms::field::g_pszTransformInto) && l_jA[toms::field::g_pszTransformInto].is_string()) {
            sEnemyInst l_oN;
            const std::string l_strId = l_jA[toms::field::g_pszTransformInto].get<std::string>();
            if (m_oFloorRules.f_EnemyFromData(l_strId, nlohmann::json::object(), l_oN)) {
                const std::string l_strFrom = l_oF.m_oEnemy.m_strName;
                const float l_fShare = (float)std::max(0, l_oF.m_iHp) / (float)std::max(1, l_oF.m_oEnemy.m_iHp);
                l_oN.m_iX = l_oF.m_oEnemy.m_iX; l_oN.m_iY = l_oF.m_oEnemy.m_iY; l_oN.m_strMapId = l_oF.m_oEnemy.m_strMapId;
                l_oF.m_iHp = l_jA.value(toms::field::g_pszHp, std::string("keepShare")) == "full" ? l_oN.m_iHp  // name-ok
                                                                        : std::max(1, (int)std::ceil(l_fShare * (float)l_oN.m_iHp));
                l_oF.m_oEnemy = l_oN;
                l_oF.m_vEvents = toms::f_MonsterEventsFromJson(l_oN.m_jEvents);
                l_oF.m_fAtkMul = l_oF.m_fDefMul = l_oF.m_fIntervalMul = 1.0f;
                l_oF.m_fBreakGauge = 0.0f;
                l_oF.m_iClockMs = 0;
                f_ChooseFoeMove(l_iFoe);
                if (l_iFoe < (int)m_oBView.m_vFoeRigs.size()) m_oBView.m_vFoeRigs[(size_t)l_iFoe].m_strState.clear();   // the new monster's clips
                f_FoeLook(l_iFoe, toms::state::g_pszTransform);
                m_oCs.m_strLog = f_TrParam(f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszTransform), toms::field::g_pszName, l_strFrom), toms::field::g_pszTo, l_oN.m_strName);
                f_BattleEvent(toms::battle_event::g_pszTransform, l_iFoe, -1, l_oF.m_iHp, l_strId);
            }
        }
        if (l_jA.contains(toms::field::g_pszHeal)) {
            const int l_iHeal = (int)std::lround(l_oF.m_oEnemy.m_iHp * l_jA.value(toms::field::g_pszHeal, 0.0f) / 100.0f);
            l_oF.m_iHp = std::min(l_oF.m_oEnemy.m_iHp, std::max(0, l_oF.m_iHp) + l_iHeal);
            f_BattleEvent(toms::battle_event::g_pszHeal, l_iFoe, -1, l_iHeal);
        }
        if (l_jA.contains(toms::field::g_pszSummon) && l_jA[toms::field::g_pszSummon].is_string() && (int)m_oCs.m_vFoes.size() < toms::g_iMaxFoes) {
            sEnemyInst l_oN;
            if (m_oFloorRules.f_EnemyFromData(l_jA[toms::field::g_pszSummon].get<std::string>(), nlohmann::json::object(), l_oN)) {
                sCombatState::sFoe l_oS;
                l_oS.m_oEnemy = l_oN;
                l_oS.m_iHp = l_oN.m_iHp;
                l_oS.m_vEvents = toms::f_MonsterEventsFromJson(l_oN.m_jEvents);
                f_InitFoeMp(l_oS);
                m_oCs.m_vFoes.push_back(l_oS);
                m_oBView.m_vFoeRigs.resize(m_oCs.m_vFoes.size());
                f_ChooseFoeMove((int)m_oCs.m_vFoes.size() - 1);
                m_oCs.m_strLog = f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszSummon), toms::field::g_pszName, l_oN.m_strName);
                f_BattleEvent(toms::battle_event::g_pszSummon, l_iFoe, (int)m_oCs.m_vFoes.size() - 1, 0, l_oN.m_strId);
            }
        }
        if (l_jA.value(toms::field::g_pszFlee, false)) {
            sCombatState::sFoe& l_oG = m_oCs.m_vFoes[(size_t)l_iFoe];
            l_oG.m_bFled = true;
            l_oG.m_iHp = 0;
            l_bFled = true;
            m_oCs.m_strLog = f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszFlee), toms::field::g_pszName, l_oG.m_oEnemy.m_strName);
            f_BattleEvent(toms::battle_event::g_pszFlee, l_iFoe, -1);
        }
        if (l_jA.contains(toms::field::g_pszAnim) && l_jA[toms::field::g_pszAnim].is_string()) f_FoeLook(l_iFoe, l_jA[toms::field::g_pszAnim].get<std::string>());
        if (l_jA.contains(toms::field::g_pszFx) && l_jA[toms::field::g_pszFx].is_string()) f_PlayBattleFx(l_jA[toms::field::g_pszFx].get<std::string>(), l_iFoe);
        if (l_jA.contains(toms::field::g_pszSound) && l_jA[toms::field::g_pszSound].is_string()) m_oAudio.f_Play(l_jA[toms::field::g_pszSound].get<std::string>());
        if (l_jA.contains(toms::field::g_pszFlag) && l_jA[toms::field::g_pszFlag].is_string()) toms::f_SetStoryFlag(m_oMeta, l_jA[toms::field::g_pszFlag].get<std::string>());
        if (l_jA.contains(toms::field::g_pszDialogue))   // (not yet: a dialogue in the middle of a battle)
            std::fprintf(stderr, "[battle] %s: a \"dialogue\" action is not supported yet; use \"say\"\n",
                         m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strId.c_str());
    }
    if (l_bFled && m_oCs.m_bActive) {   // it left: the battle may be over, or the target moves on
        if (toms::f_AllDown(m_oCs.f_FoeHp())) f_FinishCombatWin();
        else if (m_oCs.m_vFoes[(size_t)m_oCs.m_iTarget].f_Down()) m_oCs.m_iTarget = toms::f_NextStanding(m_oCs.f_FoeHp(), m_oCs.m_iTarget, +1);
    }
}

void toms::cBattleSystem::f_DebugUpdateMonster(const std::string& l_strId, const nlohmann::json& l_jM) {
    if (!m_oCs.m_bActive || !l_jM.is_object()) return;
    for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size(); l_nI++) {
        sCombatState::sFoe& l_oF = m_oCs.m_vFoes[l_nI];
        if (l_oF.m_oEnemy.m_strId != l_strId || l_oF.f_Down()) continue;
        sEnemyInst& l_oE = l_oF.m_oEnemy;
        if (l_jM.contains(toms::field::g_pszName)) l_oE.m_strName = m_oLocale.f_Field(l_jM[toms::field::g_pszName]);
        const int l_iMaxHp = std::max(1, l_jM.value(toms::field::g_pszHp, l_oE.m_iHp));
        if (l_iMaxHp != l_oE.m_iHp) {   // its HP keeps its share of the new top
            l_oF.m_iHp = std::max(1, (int)std::lround((double)l_oF.m_iHp * l_iMaxHp / std::max(1, l_oE.m_iHp)));
            l_oE.m_iHp = l_iMaxHp;
        }
        l_oE.m_iAtk = l_jM.value(toms::field::g_pszAtk, l_oE.m_iAtk);
        l_oE.m_iDef = l_jM.value(toms::field::g_pszDef, l_oE.m_iDef);
        l_oE.m_iExp = l_jM.value(toms::field::g_pszExp, l_oE.m_iExp);
        l_oE.m_iWeaponExp = std::max(0, l_jM.value(toms::field::g_pszWeaponExp, l_oE.m_iWeaponExp));
        l_oE.m_fEva = std::clamp(l_jM.value(toms::field::g_pszEva, l_oE.m_fEva), 0.0f, 1.0f);
        l_oE.m_iDex = std::max(0, l_jM.value(toms::field::g_pszDex, l_oE.m_iDex));
        l_oE.m_bMetal = l_jM.value(toms::field::g_pszMetal, l_oE.m_bMetal);
        l_oE.m_iGold = l_jM.value(toms::field::g_pszGold, l_oE.m_iGold);
        l_oE.m_strLook = l_jM.value(toms::field::g_pszLook, std::string("monster"));
        l_oE.m_iBreakPoints = l_jM.value(toms::field::g_pszBreak, 0);
        l_oE.m_vMoves = toms::f_MoveChoicesFromJson(l_jM.value(toms::field::g_pszMoves, nlohmann::json::array()));   // from its next move on
        l_oE.m_oMagic = toms::f_MagicResistFromJson(l_jM.value(toms::field::g_pszMagic, nlohmann::json()));   // its magic (docs/gameplay/33)
        toms::f_AddSpellChoices(l_oE.m_vMoves, l_jM.value(toms::field::g_pszMagic, nlohmann::json()));
        if (l_jM.contains(toms::field::g_pszMp)) {   // its MP's rules; it keeps the MP it has (up to the new max)
            l_oE.m_jMp = l_jM[toms::field::g_pszMp];
            l_oF.m_oMp = toms::f_MonsterMpFor(m_oTuning.m_oMonsterMp, l_oE.m_jMp);
            l_oF.m_fMp = std::min(l_oF.m_fMp, (float)l_oF.m_oMp.m_iMax);
        }
        const int l_iInterval = l_jM.value(toms::field::g_pszAtkIntervalMs, 4000);
        if (l_iInterval != l_oE.m_iAtkIntervalMs) {   // the wind-up under way keeps how far along it is
            const double l_dDone = l_oF.m_iMoveMs > 0 ? std::clamp((double)l_oF.m_iClockMs / l_oF.m_iMoveMs, 0.0, 1.0) : 0.0;
            l_oE.m_iAtkIntervalMs = l_iInterval;
            const toms::sMoveDef& l_oMv = m_oTuning.m_oMoves.f_Get(l_oF.m_strMove);
            l_oF.m_iMoveMs = f_FoeMoveMs(l_oF, l_oMv);   // (the same rule as every move: combat_system.h)
            if (l_oF.m_iClockMs >= 0) l_oF.m_iClockMs = (int)std::lround(l_dDone * l_oF.m_iMoveMs);
        }
        const nlohmann::json l_jEv = l_jM.value(toms::field::g_pszEvents, nlohmann::json::array());
        if (l_jEv != l_oE.m_jEvents) { l_oE.m_jEvents = l_jEv; l_oF.m_vEvents = toms::f_MonsterEventsFromJson(l_jEv); }   // fresh: none fired yet
        f_BattleEvent(toms::battle_event::g_pszEdited, (int)l_nI, -1, l_oE.m_iAtkIntervalMs, "by the editor");
    }
}

void toms::cBattleSystem::f_DebugFireFoeEvent(int l_iFoe, int l_iEvent) {
    if (!m_oCs.m_bActive || l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    const std::vector<toms::sMonsterEvent>& l_vEvs = m_oCs.m_vFoes[(size_t)l_iFoe].m_vEvents;
    if (l_iEvent < 0 || l_iEvent >= (int)l_vEvs.size()) return;
    f_BattleEvent(toms::battle_event::g_pszEvent, l_iFoe, -1, l_iEvent, "by hand");
    const nlohmann::json l_jActions = l_vEvs[(size_t)l_iEvent].m_jActions;
    f_RunFoeActions(l_iFoe, l_jActions);
}

// A foe fell (the battle goes on: the caller has checked that some still stand): it plays its die clip and stays down,
// and the target moves to the next one standing.
void toms::cBattleSystem::f_FoeDown(int l_iFoe) {
    f_BattleEvent(toms::battle_event::g_pszDown, l_iFoe, -1, 0, m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strId);
    f_FoeEffectsOnDeath(l_iFoe);   // its effects: stopped, faded or kept
    f_FoeLook(l_iFoe, toms::state::g_pszDie);
    if (l_iFoe == m_oCs.m_iTarget) {
        const int l_iNext = toms::f_NextStanding(m_oCs.f_FoeHp(), l_iFoe, +1);
        if (l_iNext >= 0) { m_oCs.m_iTarget = l_iNext; f_BattleEvent(toms::battle_event::g_pszTarget, -1, l_iNext); }
    }
}

// The enemy's own real-time clock fired (see update()): spend whatever shield is currently
// banked (if any) and apply the resulting damage to the player -- an un-shielded hit resolves at
// power=0, i.e. full damage, identical to whiffing the old press-and-hold Defense Bar entirely.
void toms::cBattleSystem::f_ResolveEnemyClockFire(int l_iFoe) {
    sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    const bool l_bPoweredHit = l_oF.m_bPowered && l_oF.m_iVolleyHit == 0;
    if (l_bPoweredHit) f_UnleashFoePower(l_iFoe);   // a powered-up hit: it goes off with its shout
    const toms::sMoveDef& l_oM = m_oTuning.m_oMoves.f_Get(l_oF.m_strMove);   // its move, shown as its intent (docs/gameplay/13 §6.1, 6.2)
    // a hit with a danger shape reaches only its cells: a hero standing clear takes nothing (docs/gameplay/19 §2.1)
    bool l_bClear = false;
    if (!l_oM.m_strShape.empty() && l_oF.m_iVolleyHit == 0) {
        const uint32_t l_uDanger = l_oF.m_uDanger ? l_oF.m_uDanger
                                                 : toms::f_PickDanger(m_oCellRules, l_oM.m_strShape, m_oCs.m_iHeroCell, 0.0f, m_oCs.m_iCellCols, m_oCs.m_iCellRows);
        l_bClear = l_uDanger != 0u && !(l_uDanger & (1u << m_oCs.m_iHeroCell));
    }
    if (m_oCs.m_iMomentOutcome == 3) l_bClear = true;   // dodged in its beat (docs/gameplay/27 §2.3)
    // a special guard play (docs/gameplay/16 §4.3): the hit waits for it; endSkill comes back here with its result
    if (!l_bClear && !l_oM.m_strGuardPlay.empty() && l_oF.m_fGuardShare < 0.0f && l_oF.m_iVolleyHit == 0 && !m_oCs.m_oSkill.m_bOn)
        if (const toms::sSpecialMove* l_pD = m_oSpecialMoves.f_Find(l_oM.m_strGuardPlay)) { f_StartSkill(*l_pD, l_iFoe); return; }
    const bool l_bVolley = !l_oM.m_vGapsMs.empty() && l_oM.m_iHits > 1;   // its hits one by one, each with its "!" (16 §4.1)
    if (l_oF.m_iVolleyHit == 0) {
        l_oF.m_iAttacks++;
        if (l_oM.m_eKind != toms::eMoveKind::Guard) {   // a move, counted by its kind (once, at its first hit)
            if (m_oTuning.m_oMagic.f_ForFoeMove(l_oM.m_strId)) m_oCs.m_iFoeMagic++;
            else if (l_bPoweredHit || !l_oM.m_strGuardPlay.empty()) m_oCs.m_iFoeSpecial++;
            else m_oCs.m_iFoeNormal++;
        }
    }
    const bool l_bAttack = l_oM.m_eKind != toms::eMoveKind::Guard;
    auto l_fnAfterMove = [this, l_iFoe, l_bAttack] {   // the next move, then its "attacks" events
        if (l_bAttack) m_oCs.m_bDefending = false;   // (Defend holds for one attack)
        if (!m_oCs.m_bActive) return;
        f_ChooseFoeMove(l_iFoe);
        toms::sEventCheck l_oC;
        l_oC.m_strOn = "attacks";
        l_oC.m_iAttacks = m_oCs.m_vFoes[(size_t)l_iFoe].m_iAttacks;
        f_RunFoeEvents(l_iFoe, l_oC);
    };
    if (l_bClear) {   // it strikes where the hero is not
        f_BattleEvent(toms::battle_event::g_pszDodge, -1, l_iFoe, 0, l_oF.m_strMove);
        f_FoeLook(l_iFoe, toms::state::g_pszAttack);
        f_FoeAttackFx(l_iFoe, l_oM, false);
        f_PopWord(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszWordDodge), -1, toms::pop_style::g_pszParry);
        m_oCs.m_iGuardAtMs = -1;
        f_StartAttackPause(false);   // (a monster's hit: both sides wait)
        l_fnAfterMove();
        return;
    }
    if (l_oM.m_eKind == toms::eMoveKind::Guard) {   // its guard is over: no attack
        f_BattleEvent(toms::battle_event::g_pszGuardEnd, l_iFoe, -1);
        l_fnAfterMove();
        return;
    }
    // its ATK against the hero's DEF (equipment, skills, attributes): the damage pipeline (damage_formula.h; docs/gameplay/32
    // §9.4): a crit from its DEX, ATK / 2 - DEF / 4, the spread; no dodge roll, the player's answer decides that
    const int l_iAtk = (int)std::lround(l_oF.m_oEnemy.m_iAtk * l_oF.m_fAtkMul * l_oM.m_fDamage);
    toms::sHitRoll l_oRoll = f_RollFoeHit(l_iFoe, l_iAtk);
    int l_iIncoming = l_oRoll.m_iBase;
    // a spell (docs/gameplay/33 §6): the magic's own damage, not its ATK against the hero's DEF; no crit, no miss
    const toms::sSpellDef* l_pSpell = m_oTuning.m_oMagic.f_ForFoeMove(l_oF.m_strMove);
    if (l_pSpell) { l_oRoll = toms::sHitRoll{}; l_iIncoming = l_oRoll.m_iBase = f_FoeSpellRaw(l_iFoe, *l_pSpell); }
    float l_fFloorMitigation = toms::f_TalentDefenseMitigationFloor(m_oGear.f_Equipped().m_strTalentId);
    float l_fPower = m_oCs.m_bShieldBanked ? m_oCs.m_fShieldPower : 0.0f;
    bool l_bGuarded = m_oCs.m_bShieldBanked;
    bool l_bParried = l_bGuarded && l_fPower >= (float)m_oTuning.m_oBreakSettings.m_iParryPower;
    m_oCs.m_bShieldBanked = false; m_oCs.m_fShieldPower = 0.0f;
    if (m_oCs.m_iMomentOutcome >= 0) {   // its beat's answer (docs/gameplay/27 §2.3): blocked, parried, or not
        l_bGuarded = m_oCs.m_iMomentOutcome == 1 || m_oCs.m_iMomentOutcome == 2;
        l_bParried = m_oCs.m_iMomentOutcome == 2;
        l_fPower = l_bParried ? 100.0f : l_bGuarded ? m_oTuning.m_oGuard.m_fBlockPower : 0.0f;
        m_oCs.m_iGuardAtMs = -1;
    } else if (m_oTuning.m_oGuard.m_strMode == toms::guard_mode::g_pszTiming || m_oTuning.m_oGuard.m_strMode == toms::guard_mode::g_pszWarn) {   // one button: just before the hit (15 §3.2), or while its "!" shows (16 §4.2)
        toms::sGuardSettings l_oGuard = m_oTuning.m_oGuard;   // (Defend: a perfect guard is easier)
        const float l_fEasier = f_DefendValue(toms::field::g_pszParry, 1.5f);
        l_oGuard.m_iParryMs = (int)std::lround((float)l_oGuard.m_iParryMs * l_fEasier);
        l_oGuard.m_fParryShare = std::min(1.0f, l_oGuard.m_fParryShare * l_fEasier);
        const int l_iSince = m_oCs.m_iGuardAtMs < 0 ? -1 : m_oCs.m_iClockMs - m_oCs.m_iGuardAtMs;
        const toms::eGuardTiming l_eGt = m_oTuning.m_oGuard.m_strMode == toms::guard_mode::g_pszWarn ? toms::f_GuardWarn(l_iSince, f_MoveWarnMs(l_oM), l_oGuard)
                                                           : toms::f_GuardTiming(l_iSince, l_oGuard);
        m_oCs.m_iGuardAtMs = -1;   // a press answers one move
        l_bGuarded = l_eGt == toms::eGuardTiming::Parry || l_eGt == toms::eGuardTiming::Block;
        l_bParried = l_eGt == toms::eGuardTiming::Parry;
        l_fPower = l_bParried ? 100.0f : l_eGt == toms::eGuardTiming::Block ? m_oTuning.m_oGuard.m_fBlockPower : 0.0f;
        if (l_bParried) { f_PopWord(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszWordParry), -1, toms::pop_style::g_pszParry); f_FeelMoment(toms::moment::g_pszParry); }
        else if (l_eGt == toms::eGuardTiming::Block) { f_PopWord(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszWordBlock), -1, toms::pop_style::g_pszBlock); f_FeelMoment(toms::moment::g_pszBlock); }
        else if (l_eGt == toms::eGuardTiming::Early) f_PopWord(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszWordEarly), -1, toms::pop_style::g_pszEarly);
    }
    if (l_oM.m_eKind == toms::eMoveKind::Heavy && l_bGuarded && l_bParried) {
        // a perfect guard parries a heavy blow: no damage, it staggers and takes more (13 §6.2)
        f_BattleEvent(toms::battle_event::g_pszParry, -1, l_iFoe, (int)std::lround(l_fPower));
        f_FoeAttackFx(l_iFoe, l_oM, true);   // the blow lands on the guard
        f_PlayerLook(toms::state::g_pszParry);
        if (m_oTuning.m_oGuard.m_strMode == toms::guard_mode::g_pszBar) f_FeelMoment(toms::moment::g_pszParry);
        l_oF.m_iVolleyHit = 0;
        f_StartAttackPause(false);   // (a monster's hit: both sides wait)
        f_PopDamage(0, -1, toms::pop_style::g_pszGuard);
        f_StunFoe(l_iFoe, m_oTuning.m_oBreakSettings.m_iParryMs, m_oTuning.m_oBreakSettings.m_fParryDamage, false);
        if (toms::f_AddBreak(m_oCs.m_vFoes[(size_t)l_iFoe].m_fBreakGauge, (float)m_oTuning.m_oBreakSettings.m_iParryBreak, f_FoeBreakPoints(l_iFoe)))
            f_StunFoe(l_iFoe, m_oTuning.m_oBreakSettings.m_iBrokenMs, m_oTuning.m_oBreakSettings.m_fBrokenDamage, true);
        m_oCs.m_strLog = f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszParry), toms::field::g_pszName, l_oF.m_oEnemy.m_strName);
        l_fnAfterMove();
        return;
    }
    if (l_oM.m_eKind == toms::eMoveKind::Spell) l_fPower *= 0.5f;   // a guard only halves a spell
    int l_iDmg = 0;
    const int l_iHits = l_bVolley ? 1 : l_oM.m_eKind == toms::eMoveKind::Jabs ? l_oM.m_iHits : 1;
    for (int l_iK = 0; l_iK < l_iHits; l_iK++) l_iDmg += toms::f_ComputeDefenseDamage(l_iIncoming, l_fPower, l_fFloorMitigation);
    if (m_oCs.m_fMomentDamage < 1.0f) l_iDmg = (int)std::lround((float)l_iDmg * std::max(0.0f, m_oCs.m_fMomentDamage));   // a beat's waves: those not dodged
    if (m_oCs.m_bDefending) l_iDmg = (int)std::lround((float)l_iDmg * f_DefendValue(toms::field::g_pszDamage, 0.5f));
    if (l_oF.m_fGuardShare >= 0.0f) {   // the special guard play's result: what was done takes that much off (16 §4.3)
        l_iDmg = (int)std::lround((float)l_iDmg * (1.0f - std::clamp(l_oF.m_fGuardShare, 0.0f, 1.0f)));
        l_bGuarded = l_oF.m_fGuardShare > 0.0f;
        if (l_oF.m_fGuardShare >= 1.0f) {
            f_PopWord(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszWordParry), -1, toms::pop_style::g_pszParry);
            f_StunFoe(l_iFoe, m_oTuning.m_oBreakSettings.m_iParryMs, m_oTuning.m_oBreakSettings.m_fParryDamage, false);
        }
        l_oF.m_fGuardShare = -1.0f;
    }
    if (l_oM.m_eKind == toms::eMoveKind::Jabs) f_InterruptCombo(l_iFoe);

    const float l_fHpBefore = f_PlayerHpPct();
    m_oCs.m_iPlayerHP -= l_iDmg;
    if (f_TutorialStepNow()) m_oCs.m_iPlayerHP = std::max(1, m_oCs.m_iPlayerHP);   // nobody falls in the tutorial
    m_oCs.m_iDamageTaken += l_iDmg;
    const int l_iContact = f_FoeContactMs(l_iFoe, l_oM);   // the freeze, the shake, the number: all as it touches him (docs/gameplay/42 §6.1)
    if (l_iDmg > 0) {
        const char* l_pszFeel = l_oM.m_eKind == toms::eMoveKind::Heavy || l_oM.m_eKind == toms::eMoveKind::Spell ? toms::moment::g_pszHeavyHurt : toms::moment::g_pszHurt;
        if (l_iContact <= 0) f_FeelMoment(l_pszFeel);
        else m_oTimers.f_After(m_oBattleTimers, l_iContact, [this, l_pszFeel] { f_FeelMoment(l_pszFeel); });
    }
    f_BattleEvent(toms::battle_event::g_pszHit, l_iFoe, -1, l_iDmg, l_oF.m_strMove + (l_bGuarded ? " guarded " + std::to_string((int)std::lround(l_fPower)) : std::string()));
    f_FoeLook(l_iFoe, toms::state::g_pszAttack);   // its sound; the lunge lands as the number appears
    f_FoeAttackFx(l_iFoe, l_oM, true);   // its strike, or what it throws (docs/gameplay/20 §5)
    f_StartAttackPause(false);   // (a monster's hit: both sides wait)
    f_PopDamage(l_iDmg, -1, toms::pop_style::g_pszHurt, l_iContact);
    if (l_iDmg > 0) f_PopHitRoll(l_oRoll, -1);   // "Critical!" over the hero
    if (l_bPoweredHit && l_iDmg > 0 && m_oCs.m_iPlayerHP > 0) f_KnockDownHero();   // the special attack's big hurt
    if (l_pSpell && l_iDmg > 0 && m_oCs.m_iPlayerHP > 0) f_PoisonHero(l_iFoe, *l_pSpell);   // a poison spell leaves its sickness

    if (m_oCs.m_iPlayerHP <= 0 && m_oCs.m_bSurvivalArmed) {
        // a_sanctuary_echo: once per battle, a lethal hit leaves 1 HP instead of ending the fight.
        m_oCs.m_bSurvivalArmed = false;
        m_oCs.m_iPlayerHP = 1;
        m_oCs.m_strLog = m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszSanctuarySurvive);
    } else if (m_oCs.m_iPlayerHP <= 0) {
        m_oCs.m_strLog = m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszPlayerDown);
        f_BattleEvent(toms::battle_event::g_pszDown, -1, -1);
        f_StartLoseMoment();
    } else if (!f_AttackRunning() || l_oM.m_eKind != toms::eMoveKind::Jabs) {
        m_oCs.m_strLog = l_iDmg == 0 ? m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszPerfectGuard) : f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszGuardHit), toms::field::g_pszDmg, std::to_string(l_iDmg));
    }
    if (!m_oCs.m_bActive || m_oCs.m_bLosePending) return;
    if (l_bVolley && l_oF.m_iVolleyHit + 1 < l_oM.m_iHits) {   // more hits to come: the next after its gap (its "!" before it)
        l_oF.m_iVolleyHit++;
        l_oF.m_iVolleyMs = l_oM.f_GapBefore(l_oF.m_iVolleyHit);
    } else {
        l_oF.m_iVolleyHit = 0;
    }
    {
        toms::sEventCheck l_oC;   // every monster hears the player's HP fall
        l_oC.m_strOn = "playerHpBelow";
        l_oC.m_fHpPctBefore = l_fHpBefore;
        l_oC.m_fHpPctAfter = f_PlayerHpPct();
        for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size() && m_oCs.m_bActive; l_nI++)
            if (!m_oCs.m_vFoes[l_nI].f_Down()) f_RunFoeEvents((int)l_nI, l_oC);
    }
    if (m_oCs.m_bActive && m_oCs.m_vFoes[(size_t)l_iFoe].m_iVolleyHit == 0) l_fnAfterMove();   // its whole move is done
}

// A special attack's wind-up (the owner, 2026-11-13: "the camera roll in to close monster, in that time monster should
// play a special animation to show next attack is going to be very hurt ... then a charge power stage and when the time
// is come make some particles with monster's attack shout"). battle.json feelFx "specialAttack": powerMs (its clock
// waits this long: the "power" clip is made 3.5 s), powerFx, powerSound; chargeFx every chargeFxEveryMs while it
// charges; at the hit unleashFx, shout, shakePx / shakeMs; off. The cells' warning time (cells warnMs) is the charge.
void toms::cBattleSystem::f_StartFoePower(int l_iFoe, bool l_bIntro) {
    const nlohmann::json l_jS = f_FeelFx().value(toms::field::g_pszSpecialAttack, nlohmann::json::object());
    if (l_jS.value(toms::field::g_pszOff, false) || l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    const int l_iPower = std::max(0, l_jS.value(toms::field::g_pszPowerMs, 3500));
    // the fight's first: the cells' intro (everything waits) is the start of it
    l_oF.m_iPowerMs = l_bIntro ? std::max(0, l_iPower - m_oCellRules.m_iIntroMs) : l_iPower;
    if (const int l_iEarly = m_oFriend.f_SeeAttack(); l_iEarly > 0) {   // seen before it comes: more time to answer it (docs/gameplay/49 §6.4)
        l_oF.m_iPowerMs += l_iEarly;
        f_BattleEvent(toms::battle_event::g_pszFriendSees, l_iFoe, -1, l_iEarly);
    }
    l_oF.m_bPowered = true;
    l_oF.m_iChargeFxMs = 0;
    f_BattleEvent(toms::battle_event::g_pszPower, l_iFoe, -1, l_iPower);
    f_FoeLook(l_iFoe, toms::state::g_pszPower);   // its clip (a look's "power" state may add a sound or particles of its own)
    f_PlayBattleFx(l_jS.value(toms::field::g_pszPowerFx, std::string("monster_power")), l_iFoe);
    f_PlayFoeSound(l_iFoe, l_jS.value(toms::field::g_pszPowerSound, std::string(toms::key::g_pszSfxMonsterPower)));
}

// A monster's special attack, its power-up done (the dodge): its introduction (the owner, 2026-11-20: the same rundown as
// the hero's ultimates, docs/gameplay/22 §4.2). The fight waits; the camera low and close on it, brought to the middle;
// the boss banner from the left: "必殺技！" and the attack's name typed in; its power pose, a burst, the boss sting.
// battle.json feelFx "specialAttack" "intro": ms, zoom, pan, label, fx, sound, off. Then it lands (f_BattleFrame).
void toms::cBattleSystem::f_StartFoeIntro(int l_iFoe) {
    const nlohmann::json l_jI = f_FeelFx().value(toms::field::g_pszSpecialAttack, nlohmann::json::object()).value(toms::field::g_pszIntro, nlohmann::json::object());
    const sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    const toms::sMoveDef& l_oM = m_oTuning.m_oMoves.f_Get(l_oF.m_strMove);
    const int l_iMs = std::max(300, l_jI.value(toms::field::g_pszMs, 1700));
    m_oCs.m_iIntroFoeFire = l_iFoe;
    m_oCs.m_iIntroOwner = l_iFoe;
    if (!m_oCs.m_oSkill.m_bOn) { m_oCs.m_oTouch.f_CancelHold(); m_oBView.m_bTouchHeld = false; }   // the player cannot attack now (the owner, 2026-11-27)
    m_oCs.m_iHeroIntroMs = m_oCs.m_iHeroIntroMsMax = l_iMs;
    m_oCs.m_strHeroIntroLabel = l_jI.value(toms::field::g_pszLabel, std::string(toms::BATTLE_TEXT::g_pszFoeSpecialLabel));
    m_oCs.m_strIntroName = !l_oM.m_strText.empty() && m_oLocale.f_Has(l_oM.m_strText) ? m_oLocale.f_Tr(l_oM.m_strText) : l_oF.m_oEnemy.m_strName;
    f_BattleEvent(toms::battle_event::g_pszFoeIntro, l_iFoe, -1, l_iMs, l_oF.m_strMove);
    f_FoeLook(l_iFoe, toms::state::g_pszPower);
    f_PlayBattleFx(l_jI.value(toms::field::g_pszFx, std::string("monster_power")), l_iFoe);
    f_PlayFoeSound(l_iFoe, l_jI.value(toms::field::g_pszSound, std::string(toms::key::g_pszSfxBossIntro)));
    const bool l_bReduced = m_oSettings.m_bReduceEffects;
    const float l_fZoom = l_jI.value(toms::field::g_pszZoom, 1.45f);
    m_oCs.m_fCamZoom = l_bReduced ? 1.0f + (l_fZoom - 1.0f) * 0.4f : std::max(1.01f, l_fZoom);
    m_oCs.m_iCamMs = m_oCs.m_iCamMsMax = l_iMs;
    m_oCs.m_iCamOn = l_iFoe;
    m_oCs.m_strCamMove = "low";
    m_oCs.m_fCamDeg = l_jI.value(toms::field::g_pszDeg, 12.0f);
    m_oCs.m_fCamPan = std::clamp(l_jI.value(toms::field::g_pszPan, 0.85f), 0.0f, 1.0f);
}

void toms::cBattleSystem::f_UnleashFoePower(int l_iFoe) {
    sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    l_oF.m_bPowered = false;
    l_oF.m_iPowerMs = 0;
    const nlohmann::json l_jS = f_FeelFx().value(toms::field::g_pszSpecialAttack, nlohmann::json::object());
    f_BattleEvent(toms::battle_event::g_pszUnleash, l_iFoe, -1);
    f_PlayBattleFx(l_jS.value(toms::field::g_pszUnleashFx, std::string("monster_unleash")), l_iFoe);
    f_PlayFoeSound(l_iFoe, l_jS.value(toms::field::g_pszShout, std::string(toms::key::g_pszSfxMonsterRoar)));
    f_PlayFoeVoice(l_iFoe, toms::foe_voice::g_pszRoar);
    if (!m_oSettings.m_bReduceEffects) {
        m_oCs.m_fShakePx = std::max(m_oCs.m_fShakePx, l_jS.value(toms::field::g_pszShakePx, 16.0f));
        m_oCs.m_iShakeMs = m_oCs.m_iShakeMsMax = std::max(m_oCs.m_iShakeMs, l_jS.value(toms::field::g_pszShakeMs, 520));
    }
}

// A special attack's hit hurt the hero (the owner, 2026-11-13: "the big damage player should play a big hurt animation
// and can't do any attack until big hurt animation was finished"): what he was doing stops, his "hurt_big" clip plays
// (knocked back, down on a knee, up again: 1.6 s), and no attack starts for "downMs" (the clip's length). Moving between
// the cells and guarding still work.
void toms::cBattleSystem::f_KnockDownHero() {
    const nlohmann::json l_jS = f_FeelFx().value(toms::field::g_pszSpecialAttack, nlohmann::json::object());
    const int l_iMs = std::max(0, l_jS.value(toms::field::g_pszDownMs, 1600));
    if (l_iMs <= 0) return;
    m_oCs.m_iHeroDownMs = l_iMs;
    m_oCs.m_oCombo = toms::cComboPlay{};   // the attack he was in is lost
    m_oCs.m_oTouch.f_Stop();
    m_oCs.m_iChargeMs = 0;
    m_oBView.m_bTouchHeld = false;
    f_BattleEvent(toms::battle_event::g_pszHeroDown, -1, -1, l_iMs);
    if (f_BattleRigReady() && m_oBView.m_upHero && m_oBView.m_upHero->f_Has(toms::state::g_pszHurtBig)) f_SetBattleRigState(toms::state::g_pszHurtBig, true, toms::state::g_pszHurtBig);
}

bool toms::cBattleSystem::f_FoeCharging(int l_iFoe) const {
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return false;
    const sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    return m_oCs.m_bActive && l_oF.m_bPowered && !l_oF.f_Down() && l_oF.m_iStaggerMs <= 0;
}
