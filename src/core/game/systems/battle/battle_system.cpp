// battle_system.cpp -- game_combat.cpp's code, part of cBattleSystem (see battle_system.h).
#include "battle_system.h"

#include "actor_cast.h"

#include "Audio.h"
#include "arena_state.h"
#include "attack_moment.h"
#include "battle_cells.h"
#include "battle_party.h"
#include "battle_rules.h"
#include "battle_signals.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "card_collection.h"
#include "combat_system.h"
#include "combo_play.h"
#include "damage_formula.h"
#include "ending_system.h"
#include "entity_status.h"
#include "equipment_actives.h"
#include "event_bus.h"
#include "field_keys.h"   // toms::field: every data field by its constant
#include "floor_rules.h"
#include "floor_signals.h"
#include "game_condition.h"
#include "game_content.h"
#include "game_events.h"
#include "game_helpers.h"
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "game_settings.h"
#include "gauntlet_state.h"
#include "hero_progress.h"
#include "item_book.h"
#include "localization.h"
#include "menu_state.h"
#include "mission_system.h"
#include "owned_gear.h"
#include "player.h"
#include "res_keys.h"
#include "run_state.h"
#include "safe_timer.h"
#include "save_slots.h"
#include "save_system.h"
#include "scenario_state.h"
#include "stage.h"
#include "text_keys.h"   // toms::<GROUP>_TEXT: every line of text by its key
#include "touch_play.h"
#include "tower_state.h"
#include "weapon_levels.h"
#include "weapon_upgrade.h"

#include <json.hpp>
#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

using namespace toms::game_detail;

void toms::cBattleSystem::f_StartCombat(const sEnemyInst& l_oE, const std::vector<sEnemyInst>& l_vParty) {
    // the web: a battle whose files are not here yet waits for them, its clocks stopped (docs/engine/26 §4.3)
    m_oBus.f_Publish(sFilesNeeded{f_CombatParts(l_oE, l_vParty), true});
    // the lead (the map's monster) and its party, up to three (docs/gameplay/13 §4.6)
    m_oCs.m_vFoes.clear();
    m_oCs.m_vFoes.reserve(toms::g_iMaxFoes);   // a summon never moves them (references stay good)
    auto l_fnAdd = [this](const sEnemyInst& l_oM) {
        sCombatState::sFoe l_oF;
        l_oF.m_oEnemy = l_oM;
        if (l_oF.m_oEnemy.m_strMapId.empty()) l_oF.m_oEnemy.m_strMapId = l_oM.m_strId;
        l_oF.m_iHp = l_oM.m_iHp;
        l_oF.m_vEvents = toms::f_MonsterEventsFromJson(l_oM.m_jEvents);
        f_InitFoeMp(l_oF);
        m_oCs.m_vFoes.push_back(l_oF);
    };
    l_fnAdd(l_oE);
    for (const sEnemyInst& l_oM : l_vParty)
        if ((int)m_oCs.m_vFoes.size() < toms::g_iMaxFoes) l_fnAdd(l_oM);
    // the party's clocks start a little apart, so they do not all attack at the same moment
    for (size_t l_nI = 1; l_nI < m_oCs.m_vFoes.size(); l_nI++) m_oCs.m_vFoes[l_nI].m_iClockMs = -700 * (int)l_nI;
    m_oCs.m_iTarget = 0;
    m_oCs.m_vEvents.clear();
    m_oBlows.f_Clear();
    m_oBossShow.f_Start();
    m_oMemory.f_Start(std::any_of(m_oCs.m_vFoes.begin(), m_oCs.m_vFoes.end(), [](const sCombatState::sFoe& l_oF) { return l_oF.m_oEnemy.m_bEcho; }));
    m_bEchoLit = false;
    m_oFriend.f_Start(m_oCast.f_Friend());
    m_oCs.m_iPhaseOwner = -1;
    m_oBView.m_iBlowInMs = m_oBView.m_iBlowMostMs = 0;
    m_oBView.m_fArrowBurst = 0.0f;
    m_oBView.m_iBlowsLanded = m_oBView.m_iArrowsLanded = m_oBView.m_iArrowBlows = m_oBView.m_iBlowsOffTime = 0;
    // the cells (docs/gameplay/19 §2.1): only when a monster here has a move with a danger shape
    m_oCs.m_bCellsOn = false;
    m_oCs.m_iCellIntroMs = 0; m_oCs.m_bCellIntroStarted = m_oCs.m_bCellsShown = false; m_oCs.m_iCellsPopMs = 0; m_oCs.m_iCellsIdleMs = 1 << 20;
    for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes)
        for (const auto& l_oChoice : l_oF.m_oEnemy.m_vMoves)
            if (!m_oTuning.m_oMoves.f_Get(l_oChoice.m_strId).m_strShape.empty()) m_oCs.m_bCellsOn = true;
    m_oCs.m_iCellCols = m_oCellRules.m_iCols; m_oCs.m_iCellRows = m_oCellRules.m_iRows;
    for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes)   // a monster may bring its own grid
        if (l_oF.m_oEnemy.m_iCellCols > 0) { m_oCs.m_iCellCols = l_oF.m_oEnemy.m_iCellCols; m_oCs.m_iCellRows = l_oF.m_oEnemy.m_iCellRows; break; }
    m_oCs.m_iHeroCell = toms::f_CellStart(m_oCellRules, m_oCs.m_iCellCols, m_oCs.m_iCellRows);
    m_oBView.m_v2HeroShift = glm::vec2(0.0f);
    m_oCs.m_iClockMs = 0;
    // the revamp (docs/gameplay/15): no moment running, a fresh chain and grade, the guard unpressed
    m_oCs.m_iHitStopMs = m_oCs.m_iSlowMs = m_oCs.m_iShakeMs = m_oCs.m_iDimMs = m_oCs.m_iBannerMs = 0;
    m_oCs.m_iEndLeftMs = 0; m_oCs.m_bLosePending = m_oCs.m_bEndClipDone = false; m_oCs.m_fSlowScale = 1.0f; m_oCs.m_fSlowCarry = 0.0f; m_oCs.m_bWinPending = false; m_oCs.m_fShakePx = 0.0f;
    m_oCs.m_strBanner.clear(); m_oCs.m_strBannerKind.clear();
    m_oCs.m_iChain = m_oCs.m_iBestChain = m_oCs.m_iPerfects = m_oCs.m_iAttacksDone = m_oCs.m_iDamageTaken = 0;
    m_oCs.m_iHeroNormal = m_oCs.m_iHeroSpecial = m_oCs.m_iHeroMagic = m_oCs.m_iFoeNormal = m_oCs.m_iFoeSpecial = m_oCs.m_iFoeMagic = 0;
    m_oCs.m_iGuardAtMs = -1; m_oCs.m_iGuardCdMs = 0; m_oCs.m_bUltimate = false;
    m_oCs.m_iGuardLockMs = 0; m_oCs.m_iPlayDealt = 0; m_oCs.m_oSkill = sCombatState::sSkillRun{};
    m_oCs.m_fCamZoom = 1.0f; m_oCs.m_iCamMs = m_oCs.m_iCamMsMax = 0; m_oCs.m_iCamOn = -1; m_oCs.m_strCamMove.clear(); m_oCs.m_fCamPan = 0.0f;
    m_oCs.m_iHeroDownMs = 0;
    m_oCs.m_iBossIntroMs = m_oCs.m_iBossIntroMsMax = 0;
    m_oCs.m_iHeroIntroMs = m_oCs.m_iHeroIntroMsMax = 0; m_oCs.m_iIntroOwner = -1; m_oCs.m_iIntroFoeFire = -1; m_oAttackMoment.f_Clear(); m_oCs.m_iMomentOutcome = -1; m_oCs.m_fMomentDamage = 1.0f; m_oCs.m_strMomentClip.clear();
    m_oCs.m_iBossIntroFoe = -1; m_oCs.m_iBossIntroWaitMs = m_oCs.m_iBossIntroFrames = 0;
    m_oCs.m_iRevealMs = m_oCs.m_iRevealMsMax = 0; m_oCs.m_iRevealFoe = -1;
    m_oCs.m_oResult = sCombatState::sResult{};
    m_oCs.m_ePace = f_EffectivePace();
    m_oCs.m_fStamina = (float)m_oTuning.m_oPaceSettings.m_iStaminaMax;
    m_oMoveRng.seed(20261025u);   // the same battle goes the same way
    if (m_uRollSeed != 0) {   // an auto-play run: from its seed and the fight's number (the same run goes the same way)
        std::seed_seq l_oSeq{m_uRollSeed, m_uRollFights++, 20261214u};
        uint32_t l_arrS[2];
        l_oSeq.generate(l_arrS, l_arrS + 2);
        m_oPlayRng.seed(l_arrS[0]);
        m_oDamageRng.seed(l_arrS[1]);
    } else {
        m_oPlayRng.seed(m_oScenario.m_iScenarioTestFrames > 0 ? 20261031u : std::random_device{}());   // the plays: different every battle
    }
    m_oDamage.m_oRules = toms::f_DamageRulesFromJson(m_oTuning.m_jBattleJson.value(toms::field::g_pszDamageFormula, nlohmann::json::object()));
    if (m_uRollSeed == 0) m_oDamageRng.seed(m_oScenario.m_iScenarioTestFrames > 0 ? 20261208u : std::random_device{}());   // the rolls: as the plays
    m_oCs.m_iPlayerHP = m_oPl.m_iHp; m_oCs.m_bActive = true; m_oCs.m_bWon = false;
    m_oCs.m_oAtkBar = sCombatState::sAutoBar{};
    m_oCs.m_oDefBar = sCombatState::sAutoBar{};
    m_oCs.m_oCombo = toms::cComboPlay{};
    m_oCs.m_oTouch = toms::cTouchPlay{};
    m_oBView.m_bBattleBoxesKnown = false;   // the plays wait for this battle's layout (the screen reports it a frame later)
    m_oCs.m_fTouchCharge = 0.0f;
    m_oCs.m_bTouchPaid = false;
    m_oBView.m_bTouchHeld = false;
    m_oCs.m_iChargeMs = 0;
    m_oCs.m_bShieldBanked = false; m_oCs.m_fShieldPower = 0.0f;
    m_oCs.m_iSuperCharge = 0;
    m_oCs.m_pHeroPoison = nullptr; m_oCs.m_iHeroPoisonTicks = m_oCs.m_iHeroPoisonMs = 0; m_oCs.m_iHeroPoisonFrom = -1;   // the magic (33)
    m_oCommands.f_Reset();   // the command menu (docs/gameplay/41)
    m_oShots.f_Reset();
    m_oCloseup.f_Reset();
    m_oApproach.f_Reset();
    m_bWaiting = m_bCommandStarts = false;
    m_oCs.m_bDefending = false; m_oCs.m_iDefendMs = 0;
    m_oCs.m_mapActiveRuntime = toms::f_MakeBattleRuntime(m_oData.m_mapActiveDefs);
    m_oCs.m_oActiveStatus = toms::sActiveStatusEffects{};
    m_oCs.m_bNextAttackGuaranteedCrit = false;
    m_oCs.m_fNextAttackCritDamageMult = 1.0f;
    m_oCs.m_bSurvivalArmed = false;
    m_oCs.m_iResultPauseMs = 0;
    m_oCs.m_iAttackPauseMs = 0;
    m_oCs.m_vPopups.clear();
    m_oBattleTimers.f_Reset();   // a number still waiting from the last fight never lands in this one
    m_oBView.m_vBattleFx.clear();
    m_oBView.m_uBattleFxSeed = 0;
    m_oBView.m_vFoeRigs.clear();        // the new monsters start idle (updateMonsterRig)
    m_oBView.m_vFoeRigs.resize(m_oCs.m_vFoes.size());
    m_oCs.m_strLog = m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszStart);
    std::string l_strIds;
    for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) l_strIds += (l_strIds.empty() ? "" : " + ") + l_oF.m_oEnemy.m_strId;
    f_BattleEvent(toms::battle_event::g_pszStart, -1, -1, (int)m_oCs.m_vFoes.size(), l_strIds + " (" + toms::f_PaceName(m_oCs.m_ePace) + ")");
    for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size(); l_nI++) f_ChooseFoeMove((int)l_nI);
    // the monsters' first events: before the battle (its first line), then its start (docs/gameplay/13 §4.4)
    const std::string l_strStartLog = m_oCs.m_strLog;
    for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size() && m_oCs.m_bActive; l_nI++) {
        toms::sEventCheck l_oC;
        l_oC.m_strOn = "beforeBattle";
        f_RunFoeEvents((int)l_nI, l_oC);
    }
    if (m_oCs.m_strLog != l_strStartLog) m_oCs.m_iAttackPauseMs = std::max(m_oCs.m_iAttackPauseMs, 1200);   // a line to read before it starts
    for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size() && m_oCs.m_bActive; l_nI++) {
        toms::sEventCheck l_oC;
        l_oC.m_strOn = "battleStart";
        f_RunFoeEvents((int)l_nI, l_oC);
    }
    if (const auto l_itT = m_oData.m_mapEnemyTpl.find(m_oCs.m_vFoes[0].m_oEnemy.m_strId);   // a boss: its introduction first
        m_oCs.m_bActive && l_itT != m_oData.m_mapEnemyTpl.end() && l_itT->second.value(toms::field::g_pszIntro, false)) {
        f_StartBossIntro(0);
        f_BossOpener(0);
    }
}

// A boss opens with its special (the owner, 2026-11-28: "after its introduction it casts its magic at once"; docs/gameplay/27
// §3.3, Q133): its first move is its first special (a move with a danger shape), its MP enough for it, its wind-up short, so
// its cells light as soon as the introduction ends. battle.json "bossOpensWithSpecial" (default on), "openerMs".
void toms::cBattleSystem::f_BossOpener(int l_iFoe) {
    if (!m_oTuning.m_jBattleJson.value(toms::field::g_pszBossOpensWithSpecial, true) || f_TutorialStepNow()) return;
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    for (const toms::sMoveChoice& l_oC : l_oF.m_oEnemy.m_vMoves) {
        const toms::sMoveDef& l_oM = m_oTuning.m_oMoves.f_Get(l_oC.m_strId);
        if (l_oM.m_strShape.empty()) continue;
        l_oF.m_strMove = l_oC.m_strId;   // paid for (its MP spent, as a chosen move's is)
        l_oF.m_fMp = std::max(l_oF.m_fMp, (float)f_FoeMoveMp(l_iFoe, l_oC.m_strId)) - (float)f_FoeMoveMp(l_iFoe, l_oC.m_strId);
        l_oF.m_uDanger = 0u; l_oF.m_iPowerMs = 0; l_oF.m_bPowered = false;
        l_oF.m_iClockMs = 0;
        l_oF.m_bOpener = true;   // (before the hero's first command)
        l_oF.m_iMoveMs = m_oCellRules.m_iWarnMs + std::max(0, m_oTuning.m_jBattleJson.value(toms::field::g_pszOpenerMs, 200));
        f_BattleEvent(toms::battle_event::g_pszIntent, l_iFoe, -1, l_oF.m_iMoveMs, l_oF.m_strMove);
        return;
    }
}

void toms::cBattleSystem::f_StartBossIntro(int l_iFoe) {
    const nlohmann::json l_jC = f_FeelFx().value(toms::field::g_pszBossIntro, nlohmann::json::object());
    if (l_jC.value(toms::field::g_pszOff, false) || l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    // armed: the battle waits (f_CellIntroOn) until its first frame is drawn, then startDelayMs (the owner, 2026-11-14:
    // loading takes time, so the opening starts 0.3 s after the first frame is on screen; f_BattleFrame counts it)
    m_oCs.m_iBossIntroFoe = l_iFoe;
    m_oBossShow.f_Meet(m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strId, f_FoeWord(l_iFoe, toms::field::g_pszEntrance));
    m_oCs.m_iBossIntroWaitMs = std::max(0, l_jC.value(toms::field::g_pszStartDelayMs, 300));
    m_oCs.m_iBossIntroFrames = 0;
}

void toms::cBattleSystem::f_BeginBossIntro(int l_iFoe) {
    const nlohmann::json l_jC = f_FeelFx().value(toms::field::g_pszBossIntro, nlohmann::json::object());
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    const int l_iMs = m_oBossShow.f_IntroMs(std::max(800, l_jC.value(toms::field::g_pszMs, 3400)));
    m_oCs.m_iBossIntroMs = m_oCs.m_iBossIntroMsMax = l_iMs;
    f_BattleEvent(toms::battle_event::g_pszBossIntro, l_iFoe, -1, l_iMs, m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strId);
    f_FoeLook(l_iFoe, l_jC.value(toms::field::g_pszClip, std::string(toms::state::g_pszSpecial)));   // its pose (its own clip, else the shared one)
    f_PlayBattleFx(l_jC.value(toms::field::g_pszFx, std::string("boss_intro")), l_iFoe, l_jC.value(toms::field::g_pszFxAtMs, 0));   // (its own: the rule)
    f_PlayFoeSound(l_iFoe, l_jC.value(toms::field::g_pszSound, std::string(toms::key::g_pszSfxBossIntro)));
    f_PlayFoeVoice(l_iFoe, toms::foe_voice::g_pszRoar);
    const bool l_bReduced = m_oSettings.m_bReduceEffects;   // the camera: low and close on it, for the whole introduction
    m_oCs.m_fCamZoom = l_bReduced ? 1.0f + (l_jC.value(toms::field::g_pszZoom, 1.7f) - 1.0f) * 0.4f : std::max(1.01f, l_jC.value(toms::field::g_pszZoom, 1.7f));
    m_oCs.m_iCamMs = m_oCs.m_iCamMsMax = l_iMs;
    m_oCs.m_iCamOn = l_iFoe;
    m_oCs.m_strCamMove = "low";
    m_oCs.m_fCamPan = 0.0f;
    m_oCs.m_fCamDeg = l_jC.value(toms::field::g_pszDeg, 10.0f);
}

// The battle's time this frame: a hit stop freezes it, the last hit's slow motion slows it (then the win). The
// screen's effects (shake, dim, banner, the guard's wait) run on real time.
float toms::cBattleSystem::f_BattleSpeed() const { return m_oScenario.m_fScenarioBattleSpeed > 0.0f ? m_oScenario.m_fScenarioBattleSpeed : m_oSettings.m_fBattleSpeed; }

void toms::cBattleSystem::f_CycleBattleSpeed() {
    if (m_oTuning.m_vBattleSpeeds.empty()) return;
    float l_fNext = m_oTuning.m_vBattleSpeeds.front();
    for (float l_fS : m_oTuning.m_vBattleSpeeds) if (l_fS > m_oSettings.m_fBattleSpeed + 0.001f) { l_fNext = l_fS; break; }
    m_oSettings.m_fBattleSpeed = l_fNext;
    toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
    toms::f_SaveGameSettings(toms::f_SettingsPath(), m_oSettings);
}

int toms::cBattleSystem::f_BattleFrame(int l_iDtMs) {
    m_oCs.m_iShakeMs = std::max(0, m_oCs.m_iShakeMs - l_iDtMs);
    m_oCs.m_iDimMs = std::max(0, m_oCs.m_iDimMs - l_iDtMs);
    m_oCs.m_iBannerMs = std::max(0, m_oCs.m_iBannerMs - l_iDtMs);
    m_oCs.m_iHeroIntroMs = std::max(0, m_oCs.m_iHeroIntroMs - l_iDtMs);
    if (!m_oCs.m_oSkill.m_bOn) {   // a move's show: the whole fight waits, the guard's wait too (the owner, 2026-11-19)
        m_oCs.m_iGuardCdMs = std::max(0, m_oCs.m_iGuardCdMs - l_iDtMs);
        m_oCs.m_iGuardLockMs = std::max(0, m_oCs.m_iGuardLockMs - l_iDtMs);
    }
    m_oCs.m_iCamMs = std::max(0, m_oCs.m_iCamMs - l_iDtMs);
    m_oCs.m_oTouch.f_AgeMarks(l_iDtMs);   // each answer's mark fades on, also in a hit's pause and after the last blow (the bow's yellow ring stayed)
    f_StepApproach(l_iDtMs);
    f_StepShots(l_iDtMs);
    m_oCs.m_iCellsPopMs += l_iDtMs;
    {   // the cells show only while a special attack is coming (the owner, 2026-11-25): a lit danger pops them up again
        bool l_bDanger = false;
        for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) l_bDanger = l_bDanger || (!l_oF.f_Down() && l_oF.m_uDanger != 0u);
        if (l_bDanger) {
            if (!f_BattleCellsVisible()) m_oCs.m_iCellsPopMs = 0;
            m_oCs.m_iCellsIdleMs = 0;
        } else m_oCs.m_iCellsIdleMs = std::min(1 << 20, m_oCs.m_iCellsIdleMs + l_iDtMs);
    }
    m_oArena.m_iTutorialPopMs += l_iDtMs;
    m_oCs.m_iFoeAttackDt = 0;
    int l_iBdt = l_iDtMs;
    if (m_oCs.m_iTravelMs > 0) {   // a boss sequence: the stage travels to the next monster; everything waits (game_gauntlet.cpp)
        f_StepGauntletTravel(l_iDtMs);
        l_iBdt = 0;
    } else if (m_oCs.m_iBossIntroFoe >= 0) {   // a boss's introduction, armed: wait for the first drawn frame, then startDelayMs
        // (the first battle frame runs before anything is drawn; from the second on, a frame is on screen. Each step
        // counts at most 34 ms, so the hitch of a first draw that loads textures does not eat the delay.)
        // The 3D stage still loading (in the background, after the battle opened) is darkness at 80 %: the introduction
        // waits for the stage itself, so it never plays under that black (the owner, 2026-11-15)
        if (m_oBView.m_bBattle3DComing && !m_oBView.m_bBattle3DOn) m_oCs.m_iBossIntroFrames = 0;
        else if (++m_oCs.m_iBossIntroFrames > 1) m_oCs.m_iBossIntroWaitMs -= std::min(l_iDtMs, 34);
        if (m_oCs.m_iBossIntroFrames > 1 && m_oCs.m_iBossIntroWaitMs <= 0) {
            const int l_iFoe = m_oCs.m_iBossIntroFoe;
            m_oCs.m_iBossIntroFoe = -1;
            // first it comes out of the dark (the owner, 2026-11-23), then its banner (f_BeginBossIntro)
            const int l_iReveal = m_oBossShow.f_RevealMs(std::max(0, f_FeelFx().value(toms::field::g_pszBossIntro, nlohmann::json::object()).value(toms::field::g_pszRevealMs, 1400)));
            if (l_iReveal > 0) { m_oCs.m_iRevealMs = m_oCs.m_iRevealMsMax = l_iReveal; m_oCs.m_iRevealFoe = l_iFoe; }
            else f_BeginBossIntro(l_iFoe);
        }
        l_iBdt = 0;
    } else if (m_oCs.m_iRevealMs > 0) {   // a boss coming out of the dark: everything waits; then its banner
        const int l_iLeft = m_oCs.m_iRevealMs;
        m_oCs.m_iRevealMs = std::max(0, m_oCs.m_iRevealMs - l_iDtMs);
        f_StepEntrance(m_oCs.m_iRevealFoe, l_iLeft);
        if (m_oCs.m_iRevealMs == 0) {
            const int l_iFoe = m_oCs.m_iRevealFoe;
            m_oCs.m_iRevealFoe = -1;
            f_BeginBossIntro(l_iFoe);
        }
        l_iBdt = 0;
    } else if (m_oCs.m_iIntroFoeFire >= 0) {   // a monster's special attack's introduction: everything waits, then it lands
        if (m_oCs.m_iHeroIntroMs <= 0) {
            const int l_iFoe = m_oCs.m_iIntroFoeFire;
            m_oCs.m_iIntroFoeFire = -1;
            m_oCs.m_iIntroOwner = -1;
            if (m_oCs.m_bActive && l_iFoe < (int)m_oCs.m_vFoes.size() && !m_oCs.m_vFoes[(size_t)l_iFoe].f_Down()) f_ResolveEnemyClockFire(l_iFoe);
        }
        l_iBdt = 0;
    } else if (f_StepBossPhase()) {   // a boss changes: its short scene, everything waits (battle_system_boss.cpp)
        l_iBdt = 0;
    } else if (f_MomentOn()) {   // a monster attack's beat (docs/gameplay/27 §2): it runs on real time, everything else waits
        f_StepAttackMoment(l_iDtMs);
        m_oCs.m_iHitStopMs = std::max(0, m_oCs.m_iHitStopMs - l_iDtMs);
        if (m_oCombat.m_oRules.m_bAttackHoldsFoeFire) m_oCs.m_iFoeAttackDt = l_iDtMs;   // (the hero's attack bar fills on: f_StepHeroBarInFoeAttack)
        l_iBdt = 0;
    } else if (m_oCs.m_iBossIntroMs > 0) {   // a boss's introduction: everything waits (f_StartBossIntro)
        m_oCs.m_iBossIntroMs = std::max(0, m_oCs.m_iBossIntroMs - l_iDtMs);
        l_iBdt = 0;
    } else if (m_oCs.m_iCellIntroMs > 0) {   // the first danger's moment: everything waits (f_StartCellIntro)
        m_oCs.m_iCellIntroMs = std::max(0, m_oCs.m_iCellIntroMs - l_iDtMs);
        // (no dim here: the owner, 2026-11-15: the black mask over a special attack made the whole screen look wrong)
        if (!m_oCs.m_bCellsShown && m_oCellRules.m_iIntroMs - m_oCs.m_iCellIntroMs >= m_oCellRules.m_iIntroUiMs) {
            m_oCs.m_bCellsShown = true;   // they pop up, and the player has a moment to read them
            m_oCs.m_iCellsPopMs = 0;
            m_oArena.m_iTutorialPopMs = 0;
            f_FeelMoment(toms::moment::g_pszPhase);
        }
        l_iBdt = 0;
    } else if (m_oBView.m_iBlowInMs > 0 && m_oCs.m_iHitStopMs <= 0 && m_oCs.m_iSlowMs > 0) {   // the last blow is on its way: the slow motion starts as it lands
    } else if (m_oCs.m_iHitStopMs > 0) {
        m_oCs.m_iHitStopMs = std::max(0, m_oCs.m_iHitStopMs - l_iDtMs);
        l_iBdt = 0;
    } else if (m_oCs.m_iSlowMs > 0) {
        m_oCs.m_iSlowMs -= l_iDtMs;
        m_oCs.m_fSlowCarry += l_iDtMs * m_oCs.m_fSlowScale;
        l_iBdt = (int)m_oCs.m_fSlowCarry;
        m_oCs.m_fSlowCarry -= (float)l_iBdt;
        if (m_oCs.m_iSlowMs <= 0) {
            m_oCs.m_iSlowMs = 0;
        }
    } else if (m_oCs.m_bWinPending) {   // the last attack clip and the end clip play out (updateBattleRig), then the result
        m_oCs.m_iEndLeftMs -= l_iDtMs;
        if (m_oCs.m_bEndClipDone || m_oCs.m_iEndLeftMs <= 0) {
            m_oCs.m_bWinPending = false;
            if (m_oCs.m_bLosePending) { m_oCs.m_bLosePending = false; f_FinishCombatLose(); }
            else f_FinishCombatWin();
        }
    } else if (m_oCs.m_bActive && f_BattleSpeed() != 1.0f) {   // the player's battle speed (17 I10, Q53)
        m_oCs.m_fSlowCarry += l_iDtMs * f_BattleSpeed();
        l_iBdt = (int)m_oCs.m_fSlowCarry;
        m_oCs.m_fSlowCarry -= (float)l_iBdt;
    }
    m_oCs.m_iFrameDt = l_iBdt;
    const bool l_bShown = m_oCs.m_iIntroFoeFire >= 0 || f_MomentOn() || m_oCs.m_iBossIntroMs > 0 || m_oCs.m_iRevealMs > 0 || m_oCs.m_iBossIntroFoe >= 0;
    m_oBView.m_iActorDt = l_bShown && m_oCs.m_iHitStopMs <= 0 ? l_iDtMs : l_iBdt;
    return l_iBdt;
}

// The last monster fell (15 §3.8): the moment plays in slow motion, then the win and its result screen.
void toms::cBattleSystem::f_StartWinMoment() {
    const int l_iMs = m_oSettings.m_bReduceEffects ? 0 : (int)std::lround(m_oTuning.m_oFeel.m_iSlowMoMs * std::min(1.0f, m_oTuning.m_oFeel.m_fStrength));
    if (m_oTuning.m_oFeel.m_iEndMaxMs <= 0 || (m_oArena.m_bOn && !f_TutorialStepNow())) { f_FinishCombatWin(); return; }   // (the arena: the next fight at once, as before)
    m_oCs.m_bWinPending = true;
    if (!m_oGauntlet.f_MoreToCome()) f_PlayResultMusic(true);   // (one of a sequence, not its last: the same music goes on, the owner, 2026-12-31)
    m_oCs.m_bEndClipDone = false;
    m_oCs.m_iEndLeftMs = m_oTuning.m_oFeel.m_iEndMaxMs;
    m_oCs.m_iSlowMs = l_iMs;
    m_oCs.m_fSlowScale = m_oTuning.m_oFeel.m_fSlowMoScale;
    m_oCs.m_fSlowCarry = 0.0f;
}

void toms::cBattleSystem::f_StartLoseMoment() {
    if (m_oTuning.m_oFeel.m_iEndMaxMs <= 0 || m_oArena.m_bOn) { f_FinishCombatLose(); return; }
    f_StopOwnAttack();
    m_oCs.m_iPlayerHP = 0;   // (the screen shows it during the fall)
    f_PlayResultMusic(false);
    m_oCs.m_bWinPending = m_oCs.m_bLosePending = true;   // nothing moves on now: the monsters stop too
    m_oCs.m_bEndClipDone = false;
    m_oCs.m_iEndLeftMs = m_oTuning.m_oFeel.m_iEndMaxMs;
    m_oCs.m_iSlowMs = 0;
}

std::string toms::cBattleSystem::f_EndClip() const {
    if (m_oCs.m_bLosePending) return m_oTuning.m_oFeel.m_strLoseClip;
    if (m_oCs.m_iDamageTaken <= 0) return m_oTuning.m_oFeel.m_strWinBigClip;
    return (float)m_oCs.m_iPlayerHP <= m_oTuning.m_oFeel.m_fWinParHp * (float)m_oProgress.f_EffectiveMaxHp() ? m_oTuning.m_oFeel.m_strWinParClip : m_oTuning.m_oFeel.m_strWinClip;
}

void toms::cBattleSystem::f_CycleBattle3DMode() {
    m_oSettings.m_iBattle3D = (m_oSettings.m_iBattle3D + 1) % 2;
    toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
    toms::f_SaveGameSettings(toms::f_SettingsPath(), m_oSettings);
}

void toms::cBattleSystem::f_SetReduceEffects(bool l_bOn) {
    m_oSettings.m_bReduceEffects = l_bOn;
    toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
    toms::f_SaveGameSettings(toms::f_SettingsPath(), m_oSettings);
}

toms::ePace toms::cBattleSystem::f_EffectivePace() const {
    toms::ePace l_eP = m_oTuning.m_oPaceSettings.m_ePace;
    l_eP = toms::f_PaceFromString(m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).m_strPace, l_eP);
    return toms::f_PaceFromString(m_oScenario.m_strPaceOverride, l_eP);
}

void toms::cBattleSystem::f_SetBattlePace(const std::string& l_strPace) {
    m_oScenario.m_strPaceOverride = l_strPace;
    if (!m_oCs.m_bActive) return;
    const toms::ePace l_eP = f_EffectivePace();
    if (l_eP == m_oCs.m_ePace) return;
    m_oCs.m_ePace = l_eP;
    m_oCs.m_oAtkBar.m_bCooling = m_oCs.m_oDefBar.m_bCooling = false;   // switching: no wait carried over
    m_oCs.m_fStamina = (float)m_oTuning.m_oPaceSettings.m_iStaminaMax;
    f_BattleEvent(toms::battle_event::g_pszPace, -1, -1, 0, toms::f_PaceName(l_eP));
}

float toms::cBattleSystem::f_PlayerHpPct() const {
    return 100.0f * (float)std::max(0, m_oCs.m_iPlayerHP) / (float)std::max(1, m_oProgress.f_EffectiveMaxHp());
}

const toms::sTutorialStep* toms::cBattleSystem::f_TutorialStepNow() const {
    if (!m_oArena.m_bOn || m_oArena.m_iTutorialStep < 0 || m_oArena.m_iTutorialStep >= (int)m_oTuning.m_oTutorial.m_vSteps.size()) return nullptr;
    return &m_oTuning.m_oTutorial.m_vSteps[(size_t)m_oArena.m_iTutorialStep];
}

void toms::cBattleSystem::f_TutorialGoTo(int l_iStep) {
    const int l_iCount = (int)m_oTuning.m_oTutorial.m_vSteps.size();
    while (l_iStep < l_iCount && m_oTuning.m_oTutorial.m_vSteps[(size_t)l_iStep].m_bOnce && m_setTutorialSeen.count(l_iStep)) l_iStep++;
    m_oArena.m_iTutorialStep = l_iStep < l_iCount ? l_iStep : -1;
    m_oArena.m_iTutorialCount = 0;
    m_oArena.m_iTutorialPopMs = 0;
    const toms::sTutorialStep* l_pStep = f_TutorialStepNow();
    if (!l_pStep || l_pStep->m_strMove.empty()) return;
    for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size(); l_nI++) {   // the step's move, from the start of its wind-up
        if (m_oCs.m_vFoes[l_nI].f_Down()) continue;
        m_oCs.m_vFoes[l_nI].m_iClockMs = 0;
        f_ChooseFoeMove((int)l_nI);
    }
}

void toms::cBattleSystem::f_TutorialEvent(const std::string& l_strType, int l_iWho, const std::string& l_strDetail) {
    const toms::sTutorialStep* l_pStep = f_TutorialStepNow();
    if (!l_pStep || l_pStep->m_strDoneOn.empty()) return;
    const bool l_bDone = l_pStep->m_strDoneOn == toms::tutorial_done::g_pszHeroHit ? l_strType == toms::battle_event::g_pszHit && l_iWho < 0
                       : l_pStep->m_strDoneOn == toms::tutorial_done::g_pszDodge ? l_strType == toms::battle_event::g_pszDodge
                       : l_pStep->m_strDoneOn == toms::tutorial_done::g_pszGuarded ? l_strType == toms::battle_event::g_pszParry || (l_strType == toms::battle_event::g_pszHit && l_iWho >= 0 && l_strDetail.find(" guarded") != std::string::npos)
                       : false;
    if (!l_bDone || ++m_oArena.m_iTutorialCount < l_pStep->m_iCount) return;
    if (l_pStep->m_bOnce) m_setTutorialSeen.insert(m_oArena.m_iTutorialStep);
    f_TutorialGoTo(m_oArena.m_iTutorialStep + 1);
}

void toms::cBattleSystem::f_DebugForceWin() {
    if (!m_oCs.m_bActive) return;
    for (sCombatState::sFoe& l_oF : m_oCs.m_vFoes) l_oF.m_iHp = std::min(l_oF.m_iHp, 0);
    f_BattleEvent(toms::battle_event::g_pszWin, -1, -1, 0, "by hand");
    f_FinishCombatWin();
}

void toms::cBattleSystem::f_BattleEvent(const std::string& l_strType, int l_iWho, int l_iWhom, int l_iValue, const std::string& l_strNote) {
    toms::sBattleEvent l_oE;
    l_oE.m_iMs = m_oCs.m_iClockMs; l_oE.m_strType = l_strType; l_oE.m_iWho = l_iWho; l_oE.m_iWhom = l_iWhom; l_oE.m_iValue = l_iValue; l_oE.m_strNote = l_strNote;
    m_oCs.m_vEvents.push_back(l_oE);
    if (m_bBattleLogToStderr) {
        std::vector<std::string> l_vIds;
        for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) l_vIds.push_back(l_oF.m_oEnemy.m_strId);
        std::fprintf(stderr, "[battle] %s\n", toms::f_BattleEventLine(l_oE, l_vIds).c_str());
    }
    f_TutorialEvent(l_strType, l_iWho, l_oE.m_strNote);
}

void toms::cBattleSystem::f_BattleSetTarget(int l_iFoe) {
    if (!m_oCs.m_bActive || l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size() || m_oCs.m_vFoes[(size_t)l_iFoe].f_Down() || l_iFoe == m_oCs.m_iTarget) return;
    if (m_oCommands.f_Turn() == toms::eHeroTurn::Act) return;   // his command runs: its target stays
    if (f_MomentOn()) return;   // a monster attack's beat: a tap on it answers the attack, it does not change the target (owner, 2026-12-03)
    m_oCs.m_iTarget = l_iFoe;
    f_BattleEvent(toms::battle_event::g_pszTarget, -1, l_iFoe);
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
}

void toms::cBattleSystem::f_BattleCycleTarget(int l_iDir) {
    if (!m_oCs.m_bActive || m_oCs.m_vFoes.size() < 2) return;
    const int l_iNext = toms::f_NextStanding(m_oCs.f_FoeHp(), m_oCs.m_iTarget, l_iDir);
    if (l_iNext >= 0) f_BattleSetTarget(l_iNext);
}

// The owner's rule (docs/gameplay/07_GAMEPLAY_PLAN.md §4): an attack cannot be cut into; the other side's bar fills on
// through it (2026-12-03 the monsters' clocks in the hero's attack, 2026-12-08 the hero's attack bar in a monster's).
void toms::cBattleSystem::f_StartAttackPause(bool l_bHero) { m_oCombat.f_StartPause(m_oCs, l_bHero); }

// A monster is attacking (its hit's pause, its beat): the hero starts nothing, but his attack bar cools down, his charge
// builds and his stamina comes back, so his wait is shorter when it is over (the owner, 2026-12-08).
void toms::cBattleSystem::f_StepHeroBarInFoeAttack(int l_iDtMs) {
    if (l_iDtMs <= 0 || !m_oCs.m_bActive || m_oCs.m_bWinPending || m_oCs.m_oSkill.m_bOn) return;
    if (m_oCs.m_oAtkBar.m_bCooling) {
        m_oCs.m_oAtkBar.m_iCooldownMs -= l_iDtMs;
        if (m_oCs.m_oAtkBar.m_iCooldownMs <= 0) { m_oCs.m_oAtkBar.m_bCooling = false; m_oCs.m_iChargeMs = 0; }
    } else if (!f_AttackRunning()) {
        m_oCs.m_iChargeMs = std::min(m_oCs.m_iChargeMs + l_iDtMs, std::max(1, m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).m_iChargeMs));
    }
    if (m_oCs.m_ePace == toms::ePace::Stamina && !f_AttackRunning())
        m_oCs.m_fStamina = std::min((float)m_oTuning.m_oPaceSettings.m_iStaminaMax, m_oCs.m_fStamina + m_oTuning.m_oPaceSettings.m_fStaminaRegenPerS * l_iDtMs / 1000.0f);
}

// Shared win/lose resolution -- identical to the pre-Milestone-6 auto-combat's own win/lose
// handling (rewards, level-up, boss warp, respawn), just extracted so resolveAttackTap/
// battleTapSuper (win) and resolveEnemyClockFire (lose) can all reach it without duplicating it.
void toms::cBattleSystem::f_FinishCombatWin() {
    { bool l_bTaken = false; m_oBus.f_Publish(sArenaFightOver{true, &l_bTaken}); if (l_bTaken) return; }   // the weapon test arena: no rewards, the next fight follows
    m_oBus.f_Publish(sClimbFightOver{true});   // a climb's numbers (docs/gameplay/27 §3.1)
    m_oCs.m_bActive = false; m_oCs.m_bWon = true; m_oCs.m_bWinPending = false;
    f_BattleEvent(toms::battle_event::g_pszWin, -1, -1);
    m_oPl.m_iHp = m_oCs.m_iPlayerHP;
    // the grade (docs/gameplay/15 §3.6): the time, the HP lost, the perfects and the chain
    sCombatState::sResult& l_oRes = m_oCs.m_oResult;
    l_oRes = sCombatState::sResult{};
    l_oRes.m_bValid = true;
    l_oRes.m_fSeconds = m_oCs.m_iClockMs / 1000.0f;
    {
        toms::sGradeInput l_oGi;
        l_oGi.m_fSeconds = l_oRes.m_fSeconds;
        l_oGi.m_fLostShare = (float)m_oCs.m_iDamageTaken / (float)std::max(1, m_oProgress.f_EffectiveMaxHp());
        l_oGi.m_fPerfectRate = m_oCs.m_iAttacksDone > 0 ? (float)m_oCs.m_iPerfects / (float)m_oCs.m_iAttacksDone : 0.0f;
        l_oGi.m_iBestChain = m_oCs.m_iBestChain;
        l_oRes.m_strGrade = toms::f_BattleGrade(l_oGi, m_oTuning.m_oGrade, &l_oRes.m_iScore);
    }
    const bool l_bGradeS = l_oRes.m_strGrade == "S";
    const std::string l_strWinSound = m_oTuning.m_oFeel.f_Sound(toms::moment::g_pszWin);
    if (!l_strWinSound.empty()) m_oAudio.f_Play(l_strWinSound);
    int l_iGold = 0, l_iExp = 0;   // every monster of the battle pays
    for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes)
        if (!l_oF.m_bFled) { l_iGold += l_oF.m_oEnemy.m_iGold; l_iExp += l_oF.m_oEnemy.m_iExp; }
    l_oRes.m_iGold = (int)std::lround(l_iGold * (1.0f + m_oProgress.f_AttrEffect("goldGain") / 100.0f) * (l_bGradeS ? 1.0f + m_oTuning.m_oGrade.m_fSGold : 1.0f));   // LUK, an S
    l_oRes.m_iExp = l_iExp;
    // a boss's sequence (docs/gameplay/25): each guard's gold and EXP wait; the whole sum is paid once, when the boss falls
    const bool l_bGuardStep = m_oGauntlet.m_bOn && m_oGauntlet.m_iStep + 1 < (int)m_oGauntlet.m_vSteps.size();
    if (l_bGuardStep) { m_oGauntlet.m_iGold += l_oRes.m_iGold; m_oGauntlet.m_iExp += l_oRes.m_iExp; }
    else {
        if (m_oGauntlet.m_bOn) { l_oRes.m_iGold += m_oGauntlet.m_iGold; l_oRes.m_iExp += m_oGauntlet.m_iExp; m_oGauntlet.m_iGold = 0; m_oGauntlet.m_iExp = 0; }
        m_oPl.m_iGold += l_oRes.m_iGold;
        m_oProgress.f_GainExp(l_oRes.m_iExp);   // level-ups by data/stats.json
    }
    // Monster cards (docs/gameplay/07_GAMEPLAY_PLAN.md §3): each win is counted, and each card may drop (enemies.json "card").
    for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) {
        auto l_itT = m_oData.m_mapEnemyTpl.find(l_oF.m_oEnemy.m_strId);
        if (l_itT == m_oData.m_mapEnemyTpl.end() || l_oF.m_bFled) continue;
        float l_fRoll = std::uniform_real_distribution<float>(0.0f, 1.0f)(m_oMenuState.m_oCardRng);
        if (l_bGradeS) l_fRoll *= 1.0f - m_oTuning.m_oGrade.m_fSCard;   // an S: a likelier card
        if (toms::f_RecordCardWin(m_oMeta.m_mapCards, l_oF.m_oEnemy.m_strId, toms::f_CardChanceFromJson(l_itT->second), l_fRoll)) {
            const int l_iN = m_oMeta.m_mapCards[l_oF.m_oEnemy.m_strId].m_iCopies;   // (the result screen says it; no notice over it)
            if (l_oRes.m_strCard.empty())
                l_oRes.m_strCard = l_iN == 1 ? f_TrParam(m_oLocale.f_Tr(toms::CARDS_TEXT::g_pszNew), toms::field::g_pszName, l_oF.m_oEnemy.m_strName)
                                  : f_TrParam(f_TrParam(m_oLocale.f_Tr(toms::CARDS_TEXT::g_pszMore), toms::field::g_pszName, l_oF.m_oEnemy.m_strName), toms::field::g_pszN, std::to_string(l_iN));
            m_oMenuState.m_bNewsCards = true;
        }
    }
    // remove the lead's entity from the stage -- only when it stands on the map (a test scenario's enemy does not: x, y -1;
    // its party never does)
    const sEnemyInst& l_oLead = m_oCs.f_Lead().m_oEnemy;
    const bool l_bOnMap = l_oLead.m_iY >= 0 && l_oLead.m_iY < (int)m_oSt.m_vTiles.size() && l_oLead.m_iX >= 0 && l_oLead.m_iX < (int)m_oSt.m_vTiles[l_oLead.m_iY].size();
    if (l_bOnMap) {
        const std::string l_strStatusKey = m_oFloorRules.f_StatusKeyAt(l_oLead.m_iX, l_oLead.m_iY);   // (asked before it is used up: one that moved is kept by its home tile)
        const bool l_bWasGuard = !m_oFloorRules.f_StairGuard().empty();
        for (auto& l_oE : m_oSt.m_vEntities) if (l_oE.m_iX==l_oLead.m_iX && l_oE.m_iY==l_oLead.m_iY && l_oE.m_strId==l_oLead.m_strMapId) { l_oE.m_bConsumed=true; m_oBus.f_Publish(sLinkedEventsAsked{&l_oE}); }
        if (l_bWasGuard && m_oFloorRules.f_StairGuard().empty())   // the floor's boss beaten: its stair up opens (f_StairGuard)
            m_oBus.f_Publish(toms::sAnnounce{m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszProgressTitle), f_TrParam(m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszGuardBeaten), toms::field::g_pszName, l_oLead.m_strName)});   // (a dialog: announce.h)
        m_oSt.m_vTiles[l_oLead.m_iY][l_oLead.m_iX] = '.';
        // Milestone 7: persist the clear so it survives a reload of this floor (stairs or the Stage
        // Select hub) -- see entityStatus_'s declaration in game.h.
        toms::f_SetEntityStatus(m_mapEntityStatus, l_strStatusKey, toms::eEntityStatus::Defeated);
        if (m_oGauntlet.m_bPacks) m_oGauntlet.m_vBeaten.push_back(l_strStatusKey);
    }
    {   // the monsters beaten give the weapon EXP (docs/gameplay/17 §19): enough makes it READY for its next level, and the
        // smith raises it (docs/gameplay/30); EXP past that need is thrown away (weapon_upgrade.json "keepExtraExp")
        const std::string l_strKey = m_oGear.f_WeaponKey();
        const bool l_bWasReady = m_oWeaponLevels.f_Ready(l_strKey, m_oTuning.m_oWeaponPlay.f_Get(l_strKey));
        int l_iWeaponGain = 0;
        for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) if (!l_oF.m_bFled) l_iWeaponGain += l_oF.m_oEnemy.m_iWeaponExp;
        m_oProgress.f_AddWeaponExp(l_strKey, l_iWeaponGain);
        l_oRes.m_iWeaponExpGained = l_iWeaponGain;
        const int l_iLv = m_oWeaponLevels.f_Level(l_strKey);
        l_oRes.m_strWeapon = l_strKey; l_oRes.m_iLvBefore = l_iLv; l_oRes.m_iLvAfter = l_iLv; l_oRes.m_iWeaponExp = m_oWeaponLevels.f_Exp()[l_strKey];   // (the result shows it)
        l_oRes.m_bReady = !l_bWasReady && m_oWeaponLevels.f_Ready(l_strKey, m_oTuning.m_oWeaponPlay.f_Get(l_strKey));
    }
    // Drops (docs/gameplay/30 §2): each monster's "drops" (enemies.json), each item with its chance; into the bag
    std::vector<std::string> l_vGot = std::move(m_oGauntlet.m_vDrops);   // (packs one after another: what the others dropped)
    m_oGauntlet.m_vDrops.clear();
    for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) {
        if (!l_oF.m_bFled && !l_oF.m_oEnemy.m_strSureDrop.empty()) l_vGot.push_back(l_oF.m_oEnemy.m_strSureDrop);
        auto l_itT = m_oData.m_mapEnemyTpl.find(l_oF.m_oEnemy.m_strId);
        if (l_itT == m_oData.m_mapEnemyTpl.end() || l_oF.m_bFled || !l_itT->second.contains(toms::field::g_pszDrops)) continue;
        const std::vector<toms::sDropEntry> l_vD = toms::f_DropsFromJson(l_itT->second[toms::field::g_pszDrops], toms::field::g_pszItem, toms::field::g_pszChance);
        for (const std::string& l_strItem : toms::f_RollDrops(l_vD, [&] { return std::uniform_real_distribution<float>(0.0f, 1.0f)(m_oTower.m_oDropRng); }))
            l_vGot.push_back(l_strItem);
    }
    if (l_bGuardStep && m_oGauntlet.m_bPacks) m_oGauntlet.m_vDrops = std::move(l_vGot);   // given with the pay, after the last
    else for (const std::string& l_strItem : l_vGot) {
        if (!m_oItems.f_Def(l_strItem)) continue;
        m_oPl.m_vInv.push_back(l_strItem);
        l_oRes.m_vDrops.push_back(l_strItem);
    }
    bool l_bBoss = false;
    for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) {
        if (l_oF.m_bFled) continue;
        toms::f_GlobalEventBus().f_Publish(toms::sEnemyDefeated{l_oF.m_oEnemy.m_strId, m_strCurStage});
        l_bBoss = l_bBoss || l_oF.m_oEnemy.m_bBoss;
    }
    if (l_bBoss) { m_oCs.m_strLog = m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszBossWin); m_oBus.f_Publish(sFloorAsked{"stage_11"}); }
    // a guard of a boss's sequence beaten: no result screen and no pay yet (above); on to the next fight (game.cpp)
    if (l_bGuardStep) m_oGauntlet.m_bAdvance = true;
    m_oBus.f_Publish(toms::sProgressChanged{});   // gold/exp/level/entity-status all changed: autosave will flush it
}

void toms::cBattleSystem::f_FinishCombatLose() {
    { bool l_bTaken = false; m_oBus.f_Publish(sArenaFightOver{false, &l_bTaken}); if (l_bTaken) return; }   // the weapon test arena: no death counted, no respawn
    for (const std::string& l_strKey : m_oGauntlet.m_vBeaten) m_mapEntityStatus.erase(l_strKey);   // packs one after another, lost: nothing was paid, all of them are back
    f_EndGauntlet();   // a boss sequence lost: the boss stays; the next try starts from its first guard
    m_oCs.m_bActive = false; m_oCs.m_bWon = false;
    f_BattleEvent(toms::battle_event::g_pszLose, -1, -1);
    // M7 (first slice): noteDeath() existed since S3 (schemaVersion 3's deathsTotal/deathsNonBoss)
    // but nothing ever actually called it -- a real, pre-existing gap found while scoping this
    // slice, since e_13's condition depends entirely on this counter being real.
    bool l_bBoss = false;
    for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) {
        l_bBoss = l_bBoss || l_oF.m_oEnemy.m_bBoss;
        toms::f_RecordCardLoss(m_oMeta.m_mapCards, l_oF.m_oEnemy.m_strId);   // each monster's card record counts it
    }
    m_oRun.f_NoteDeath(l_bBoss);
    // docs/story/STORY_DATA_SCHEMA.md §7.3's wipe row: only e_10 (cycleIndex>=9 -- reachable now
    // that M8's rebirth actually increments it) and e_13 (12 non-boss deaths) are ever checked on a
    // plain wipe -- never the full 15-ending resolver (see checkNamedEndings's own comment for why:
    // the guaranteed fallback ending would otherwise wrongly end the run on literally every death).
    cGameConditionContext l_oEndingCtx(m_oPl, m_oMeta, m_mapMissionTrackers, m_oRun, m_oGear.f_Equipped());
    const toms::sEndingDefinition* l_pEnding = m_oSt.m_bTest ? nullptr   // (a test maze ends no run)
                                             : toms::f_CheckNamedEndings(m_oData.m_oEndingsTable, {toms::field::g_pszE10, toms::field::g_pszE13}, l_oEndingCtx);
    if (l_pEnding) {
        m_oBus.f_Publish(sEndingAsked{l_pEnding->m_strId});
        return;   // the run is over -- no respawn, no "you fell" pause
    }
    m_oBus.f_Publish(sClimbFightOver{false});
    if (m_oTower.m_oClimb.m_bOn) { m_oBus.f_Publish(sClimbDied{}); return; }   // a climb: its tally, then continue or the main screen (docs/gameplay/27 §3.1)
    m_oCs.m_iResultPauseMs = 300;   // keep the "you fell" message on screen briefly (see CombatState)
    m_oPl.m_iHp = m_oProgress.f_EffectiveMaxHp()/2; // respawn at stage start
    m_oBus.f_Publish(sFloorAsked{m_strCurStage}); // reset monsters/items
    m_oBus.f_Publish(toms::sProgressChanged{});
}

// ---- the files a battle needs (the web; docs/engine/26 §4) ----

std::vector<std::string> toms::cBattleSystem::f_CombatParts(const sEnemyInst& l_oE, const std::vector<sEnemyInst>& l_vParty) const {
    std::vector<std::string> l_vParts = {toms::download_part::g_pszFight, std::string(toms::download_part::g_pszFoe) + l_oE.m_strId};
    for (const sEnemyInst& l_oM : l_vParty) l_vParts.push_back(std::string(toms::download_part::g_pszFoe) + l_oM.m_strId);
    l_vParts.push_back(std::string(toms::download_part::g_pszGear) + m_oGear.f_WeaponKey());
    return l_vParts;
}
