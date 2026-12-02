#include "text_keys.h"     // toms::text: every line of text by its key
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include <algorithm>
// game_combat.cpp — battle logic: start/finish, and Battle v2's action resolution
// (tap-to-freeze attack/defense bars, the enemy clock, super attack). Split out of game.cpp 2026-09-13.
#include "game_internal.h"

#include <limits>

using namespace toms::game_detail;

void Game::f_StartCombat(const EnemyInst& l_oE, const std::vector<EnemyInst>& l_vParty) {
    // the web: a battle whose files are not here yet waits for them, its clocks stopped (docs/engine/26 §4.3)
    f_GateOn(f_CombatParts(l_oE, l_vParty), true);
    // the lead (the map's monster) and its party, up to three (docs/gameplay/13 §4.6)
    m_oCs.m_vFoes.clear();
    m_oCs.m_vFoes.reserve(toms::g_iMaxFoes);   // a summon never moves them (references stay good)
    auto l_fnAdd = [this](const EnemyInst& l_oM) {
        CombatState::Foe l_oF;
        l_oF.m_oEnemy = l_oM;
        if (l_oF.m_oEnemy.m_strMapId.empty()) l_oF.m_oEnemy.m_strMapId = l_oM.m_strId;
        l_oF.m_iHp = l_oM.m_iHp;
        l_oF.m_vEvents = toms::f_MonsterEventsFromJson(l_oM.m_jEvents);
        f_InitFoeMp(l_oF);
        m_oCs.m_vFoes.push_back(l_oF);
    };
    l_fnAdd(l_oE);
    for (const EnemyInst& l_oM : l_vParty)
        if ((int)m_oCs.m_vFoes.size() < toms::g_iMaxFoes) l_fnAdd(l_oM);
    // the party's clocks start a little apart, so they do not all attack at the same moment
    for (size_t l_nI = 1; l_nI < m_oCs.m_vFoes.size(); l_nI++) m_oCs.m_vFoes[l_nI].m_iClockMs = -700 * (int)l_nI;
    m_oCs.m_iTarget = 0;
    m_oCs.m_vEvents.clear();
    // the cells (docs/gameplay/19 §2.1): only when a monster here has a move with a danger shape
    m_oCs.m_bCellsOn = false;
    m_oCs.m_iCellIntroMs = 0; m_oCs.m_bCellIntroStarted = m_oCs.m_bCellsShown = false; m_oCs.m_iCellsPopMs = 0; m_oCs.m_iCellsIdleMs = 1 << 20;
    for (const CombatState::Foe& l_oF : m_oCs.m_vFoes)
        for (const auto& l_oChoice : l_oF.m_oEnemy.m_vMoves)
            if (!m_oMoves.f_Get(l_oChoice.m_strId).m_strShape.empty()) m_oCs.m_bCellsOn = true;
    m_oCs.m_iCellCols = m_oCellRules.m_iCols; m_oCs.m_iCellRows = m_oCellRules.m_iRows;
    for (const CombatState::Foe& l_oF : m_oCs.m_vFoes)   // a monster may bring its own grid
        if (l_oF.m_oEnemy.m_iCellCols > 0) { m_oCs.m_iCellCols = l_oF.m_oEnemy.m_iCellCols; m_oCs.m_iCellRows = l_oF.m_oEnemy.m_iCellRows; break; }
    m_oCs.m_iHeroCell = toms::f_CellStart(m_oCellRules, m_oCs.m_iCellCols, m_oCs.m_iCellRows);
    m_v2HeroShift = glm::vec2(0.0f);
    m_oCs.m_iClockMs = 0;
    // the revamp (docs/gameplay/15): no moment running, a fresh chain and grade, the guard unpressed
    m_oCs.m_iHitStopMs = m_oCs.m_iSlowMs = m_oCs.m_iShakeMs = m_oCs.m_iDimMs = m_oCs.m_iBannerMs = 0;
    m_oCs.m_iEndLeftMs = 0; m_oCs.m_bLosePending = m_oCs.m_bEndClipDone = false; m_oCs.m_fSlowScale = 1.0f; m_oCs.m_fSlowCarry = 0.0f; m_oCs.m_bWinPending = false; m_oCs.m_fShakePx = 0.0f;
    m_oCs.m_strBanner.clear(); m_oCs.m_strBannerKind.clear();
    m_oCs.m_iChain = m_oCs.m_iBestChain = m_oCs.m_iPerfects = m_oCs.m_iAttacksDone = m_oCs.m_iDamageTaken = 0;
    m_oCs.m_iGuardAtMs = -1; m_oCs.m_iGuardCdMs = 0; m_oCs.m_bUltimate = false;
    m_oCs.m_iGuardLockMs = 0; m_oCs.m_iPlayDealt = 0; m_oCs.m_oSkill = CombatState::SkillRun{};
    m_oCs.m_fCamZoom = 1.0f; m_oCs.m_iCamMs = m_oCs.m_iCamMsMax = 0; m_oCs.m_iCamOn = -1; m_oCs.m_strCamMove.clear(); m_oCs.m_fCamPan = 0.0f;
    m_oCs.m_iHeroDownMs = 0;
    m_oCs.m_iBossIntroMs = m_oCs.m_iBossIntroMsMax = 0;
    m_oCs.m_iHeroIntroMs = m_oCs.m_iHeroIntroMsMax = 0; m_oCs.m_iIntroOwner = -1; m_oCs.m_iIntroFoeFire = -1; m_oCs.m_oMoment = CombatState::Moment{}; m_oCs.m_iMomentOutcome = -1; m_oCs.m_fMomentDamage = 1.0f;
    m_oCs.m_iBossIntroFoe = -1; m_oCs.m_iBossIntroWaitMs = m_oCs.m_iBossIntroFrames = 0;
    m_oCs.m_iRevealMs = m_oCs.m_iRevealMsMax = 0; m_oCs.m_iRevealFoe = -1;
    m_oCs.m_oResult = CombatState::Result{};
    m_oCs.m_ePace = f_EffectivePace();
    m_oCs.m_fStamina = (float)m_oPaceSettings.m_iStaminaMax;
    m_oMoveRng.seed(20261025u);   // the same battle goes the same way
    m_oPlayRng.seed(m_iScenarioTestFrames > 0 ? 20261031u : std::random_device{}());   // the plays: different every battle
    m_oCs.m_iPlayerHP = m_oPl.m_iHp; m_oCs.m_bActive = true; m_oCs.m_bWon = false;
    m_oCs.m_oAtkBar = CombatState::AutoBar{};
    m_oCs.m_oDefBar = CombatState::AutoBar{};
    m_oCs.m_oCombo = toms::ComboPlay{};
    m_oCs.m_oTouch = toms::TouchPlay{};
    m_bBattleBoxesKnown = false;   // the plays wait for this battle's layout (the screen reports it a frame later)
    m_oCs.m_fTouchCharge = 0.0f;
    m_oCs.m_bTouchPaid = false;
    m_bTouchHeld = false;
    m_oCs.m_iChargeMs = 0;
    m_oCs.m_bShieldBanked = false; m_oCs.m_fShieldPower = 0.0f;
    m_oCs.m_iSuperCharge = 0;
    m_oCs.m_mapActiveRuntime = toms::f_MakeBattleRuntime(m_mapActiveDefs);
    m_oCs.m_oActiveStatus = toms::ActiveStatusEffects{};
    m_oCs.m_bNextAttackGuaranteedCrit = false;
    m_oCs.m_fNextAttackCritDamageMult = 1.0f;
    m_oCs.m_bSurvivalArmed = false;
    m_oCs.m_iResultPauseMs = 0;
    m_oCs.m_iAttackPauseMs = 0;
    m_oCs.m_vPopups.clear();
    m_oBattleTimers.f_Reset();   // a number still waiting from the last fight never lands in this one
    m_vBattleFx.clear();
    m_uBattleFxSeed = 0;
    m_vFoeRigs.clear();        // the new monsters start idle (updateMonsterRig)
    m_vFoeRigs.resize(m_oCs.m_vFoes.size());
    m_oCs.m_strLog = m_oLocale.f_Tr(toms::text::g_pszBattleStart);
    std::string l_strIds;
    for (const CombatState::Foe& l_oF : m_oCs.m_vFoes) l_strIds += (l_strIds.empty() ? "" : " + ") + l_oF.m_oEnemy.m_strId;
    f_BattleEvent(toms::battle_event::g_pszStart, -1, -1, (int)m_oCs.m_vFoes.size(), l_strIds + " (" + toms::f_PaceName(m_oCs.m_ePace) + ")");
    for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size(); l_nI++) f_ChooseFoeMove((int)l_nI);
    // the monsters' first events: before the battle (its first line), then its start (docs/gameplay/13 §4.4)
    const std::string l_strStartLog = m_oCs.m_strLog;
    for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size() && m_oCs.m_bActive; l_nI++) {
        toms::EventCheck l_oC;
        l_oC.m_strOn = "beforeBattle";
        f_RunFoeEvents((int)l_nI, l_oC);
    }
    if (m_oCs.m_strLog != l_strStartLog) m_oCs.m_iAttackPauseMs = std::max(m_oCs.m_iAttackPauseMs, 1200);   // a line to read before it starts
    for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size() && m_oCs.m_bActive; l_nI++) {
        toms::EventCheck l_oC;
        l_oC.m_strOn = "battleStart";
        f_RunFoeEvents((int)l_nI, l_oC);
    }
    if (const auto l_itT = m_mapEnemyTpl.find(m_oCs.m_vFoes[0].m_oEnemy.m_strId);   // a boss: its introduction first
        m_oCs.m_bActive && l_itT != m_mapEnemyTpl.end() && l_itT->second.value(toms::field::g_pszIntro, false)) {
        f_StartBossIntro(0);
        f_BossOpener(0);
    }
}

// A boss opens with its special (the owner, 2026-11-28: "after its introduction it casts its magic at once"; docs/gameplay/27
// §3.3, Q133): its first move is its first special (a move with a danger shape), its MP enough for it, its wind-up short, so
// its cells light as soon as the introduction ends. battle.json "bossOpensWithSpecial" (default on), "openerMs".
void Game::f_BossOpener(int l_iFoe) {
    if (!m_jBattleJson.value(toms::field::g_pszBossOpensWithSpecial, true) || f_TutorialStepNow()) return;
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    CombatState::Foe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    for (const toms::MoveChoice& l_oC : l_oF.m_oEnemy.m_vMoves) {
        const toms::MoveDef& l_oM = m_oMoves.f_Get(l_oC.m_strId);
        if (l_oM.m_strShape.empty()) continue;
        l_oF.m_strMove = l_oC.m_strId;   // paid for (its MP spent, as a chosen move's is)
        l_oF.m_fMp = std::max(l_oF.m_fMp, (float)f_FoeMoveMp(l_iFoe, l_oC.m_strId)) - (float)f_FoeMoveMp(l_iFoe, l_oC.m_strId);
        l_oF.m_uDanger = 0u; l_oF.m_iPowerMs = 0; l_oF.m_bPowered = false;
        l_oF.m_iClockMs = 0;
        l_oF.m_iMoveMs = m_oCellRules.m_iWarnMs + std::max(0, m_jBattleJson.value(toms::field::g_pszOpenerMs, 200));
        f_BattleEvent(toms::battle_event::g_pszIntent, l_iFoe, -1, l_oF.m_iMoveMs, l_oF.m_strMove);
        return;
    }
}

void Game::f_StartBossIntro(int l_iFoe) {
    const nlohmann::json l_jC = f_FeelFx().value(toms::field::g_pszBossIntro, nlohmann::json::object());
    if (l_jC.value(toms::field::g_pszOff, false) || l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    // armed: the battle waits (f_CellIntroOn) until its first frame is drawn, then startDelayMs (the owner, 2026-11-14:
    // loading takes time, so the opening starts 0.3 s after the first frame is on screen; f_BattleFrame counts it)
    m_oCs.m_iBossIntroFoe = l_iFoe;
    m_oCs.m_iBossIntroWaitMs = std::max(0, l_jC.value(toms::field::g_pszStartDelayMs, 300));
    m_oCs.m_iBossIntroFrames = 0;
}

void Game::f_BeginBossIntro(int l_iFoe) {
    const nlohmann::json l_jC = f_FeelFx().value(toms::field::g_pszBossIntro, nlohmann::json::object());
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    const int l_iMs = std::max(800, l_jC.value(toms::field::g_pszMs, 3400));
    m_oCs.m_iBossIntroMs = m_oCs.m_iBossIntroMsMax = l_iMs;
    f_BattleEvent(toms::battle_event::g_pszBossIntro, l_iFoe, -1, l_iMs, m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strId);
    f_FoeLook(l_iFoe, l_jC.value(toms::field::g_pszClip, std::string(toms::state::g_pszSpecial)));   // its pose (its own clip, else the shared one)
    f_PlayBattleFx(l_jC.value(toms::field::g_pszFx, std::string("boss_intro")), l_iFoe, l_jC.value(toms::field::g_pszFxAtMs, 0));   // (its own: the rule)
    f_PlayFoeSound(l_iFoe, l_jC.value(toms::field::g_pszSound, std::string(toms::key::g_pszSfxBossIntro)));
    const bool l_bReduced = m_oSettings.m_bReduceEffects;   // the camera: low and close on it, for the whole introduction
    m_oCs.m_fCamZoom = l_bReduced ? 1.0f + (l_jC.value(toms::field::g_pszZoom, 1.7f) - 1.0f) * 0.4f : std::max(1.01f, l_jC.value(toms::field::g_pszZoom, 1.7f));
    m_oCs.m_iCamMs = m_oCs.m_iCamMsMax = l_iMs;
    m_oCs.m_iCamOn = l_iFoe;
    m_oCs.m_strCamMove = "low";
    m_oCs.m_fCamPan = 0.0f;
    m_oCs.m_fCamDeg = l_jC.value(toms::field::g_pszDeg, 10.0f);
}

// ---- the battle's rules (docs/gameplay/13; battle_rules.h) ----

// ---- the revamp: moments, words, the banner, the win (docs/gameplay/15_BATTLE_REVAMP.md) ----

// The battle's time this frame: a hit stop freezes it, the last hit's slow motion slows it (then the win). The
// screen's effects (shake, dim, banner, the guard's wait) run on real time.
float Game::f_BattleSpeed() const { return m_fScenarioBattleSpeed > 0.0f ? m_fScenarioBattleSpeed : m_oSettings.m_fBattleSpeed; }

void Game::f_CycleBattleSpeed() {
    if (m_vBattleSpeeds.empty()) return;
    float l_fNext = m_vBattleSpeeds.front();
    for (float l_fS : m_vBattleSpeeds) if (l_fS > m_oSettings.m_fBattleSpeed + 0.001f) { l_fNext = l_fS; break; }
    m_oSettings.m_fBattleSpeed = l_fNext;
    toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
    toms::f_SaveGameSettings(toms::f_SettingsPath(), m_oSettings);
}

int Game::f_BattleFrame(int l_iDtMs) {
    m_oCs.m_iShakeMs = std::max(0, m_oCs.m_iShakeMs - l_iDtMs);
    m_oCs.m_iDimMs = std::max(0, m_oCs.m_iDimMs - l_iDtMs);
    m_oCs.m_iBannerMs = std::max(0, m_oCs.m_iBannerMs - l_iDtMs);
    m_oCs.m_iHeroIntroMs = std::max(0, m_oCs.m_iHeroIntroMs - l_iDtMs);
    if (!m_oCs.m_oSkill.m_bOn) {   // a move's show: the whole fight waits, the guard's wait too (the owner, 2026-11-19)
        m_oCs.m_iGuardCdMs = std::max(0, m_oCs.m_iGuardCdMs - l_iDtMs);
        m_oCs.m_iGuardLockMs = std::max(0, m_oCs.m_iGuardLockMs - l_iDtMs);
    }
    m_oCs.m_iCamMs = std::max(0, m_oCs.m_iCamMs - l_iDtMs);
    m_oCs.m_iCellsPopMs += l_iDtMs;
    {   // the cells show only while a special attack is coming (the owner, 2026-11-25): a lit danger pops them up again
        bool l_bDanger = false;
        for (const CombatState::Foe& l_oF : m_oCs.m_vFoes) l_bDanger = l_bDanger || (!l_oF.f_Down() && l_oF.m_uDanger != 0u);
        if (l_bDanger) {
            if (!f_BattleCellsVisible()) m_oCs.m_iCellsPopMs = 0;
            m_oCs.m_iCellsIdleMs = 0;
        } else m_oCs.m_iCellsIdleMs = std::min(1 << 20, m_oCs.m_iCellsIdleMs + l_iDtMs);
    }
    m_oArena.m_iTutorialPopMs += l_iDtMs;
    int l_iBdt = l_iDtMs;
    if (m_oCs.m_iTravelMs > 0) {   // a boss sequence: the stage travels to the next monster; everything waits (game_gauntlet.cpp)
        f_StepGauntletTravel(l_iDtMs);
        l_iBdt = 0;
    } else if (m_oCs.m_iBossIntroFoe >= 0) {   // a boss's introduction, armed: wait for the first drawn frame, then startDelayMs
        // (the first battle frame runs before anything is drawn; from the second on, a frame is on screen. Each step
        // counts at most 34 ms, so the hitch of a first draw that loads textures does not eat the delay.)
        // The 3D stage still loading (in the background, after the battle opened) is darkness at 80 %: the introduction
        // waits for the stage itself, so it never plays under that black (the owner, 2026-11-15)
        if (m_bBattle3DComing && !m_bBattle3DOn) m_oCs.m_iBossIntroFrames = 0;
        else if (++m_oCs.m_iBossIntroFrames > 1) m_oCs.m_iBossIntroWaitMs -= std::min(l_iDtMs, 34);
        if (m_oCs.m_iBossIntroFrames > 1 && m_oCs.m_iBossIntroWaitMs <= 0) {
            const int l_iFoe = m_oCs.m_iBossIntroFoe;
            m_oCs.m_iBossIntroFoe = -1;
            // first it comes out of the dark (the owner, 2026-11-23), then its banner (f_BeginBossIntro)
            const int l_iReveal = std::max(0, f_FeelFx().value(toms::field::g_pszBossIntro, nlohmann::json::object()).value(toms::field::g_pszRevealMs, 1400));
            if (l_iReveal > 0) { m_oCs.m_iRevealMs = m_oCs.m_iRevealMsMax = l_iReveal; m_oCs.m_iRevealFoe = l_iFoe; }
            else f_BeginBossIntro(l_iFoe);
        }
        l_iBdt = 0;
    } else if (m_oCs.m_iRevealMs > 0) {   // a boss coming out of the dark: everything waits; then its banner
        m_oCs.m_iRevealMs = std::max(0, m_oCs.m_iRevealMs - l_iDtMs);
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
    } else if (f_MomentOn()) {   // a monster attack's beat (docs/gameplay/27 §2): it runs on real time, everything else waits
        f_StepAttackMoment(l_iDtMs);
        m_oCs.m_iHitStopMs = std::max(0, m_oCs.m_iHitStopMs - l_iDtMs);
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
    return l_iBdt;
}

void Game::f_FeelMoment(const std::string& l_strM) {
    const bool l_bReduced = m_oSettings.m_bReduceEffects;
    m_oCs.m_iHitStopMs = std::max(m_oCs.m_iHitStopMs, m_oFeel.f_Stop(l_strM, l_bReduced));
    const float l_fPx = m_oFeel.f_Shake(l_strM, l_bReduced);
    const float l_fNow = m_oCs.m_iShakeMs > 0 ? m_oCs.m_fShakePx * (float)m_oCs.m_iShakeMs / (float)m_oCs.m_iShakeMsMax : 0.0f;
    if (l_fPx > l_fNow) { m_oCs.m_fShakePx = l_fPx; m_oCs.m_iShakeMs = m_oCs.m_iShakeMsMax = std::max(1, m_oFeel.m_iShakeMs); }
    const std::string l_strS = m_oFeel.f_Sound(l_strM);
    if (!l_strS.empty()) m_oAudio.f_Play(l_strS);
}

void Game::f_PopWord(const std::string& l_strText, int l_iWho, const std::string& l_strStyle) {
    CombatState::Popup l_oP;
    l_oP.m_strText = l_strText; l_oP.m_iWho = l_iWho; l_oP.m_strStyle = l_strStyle; l_oP.m_iLift = 46;
    l_oP.m_oRise = toms::Tween(0.0f, 1.0f, 1100, toms::Ease::OutCubic);
    m_oCs.m_vPopups.push_back(l_oP);
}

void Game::f_ShowBanner(const std::string& l_strText, const std::string& l_strKind, int l_iMs) {
    m_oCs.m_strBanner = l_strText; m_oCs.m_strBannerKind = l_strKind;
    m_oCs.m_iBannerMs = m_oCs.m_iBannerMsMax = std::max(1, l_iMs);
}

// The last monster fell (15 §3.8): the moment plays in slow motion, then the win and its result screen.
void Game::f_StartWinMoment() {
    const int l_iMs = m_oSettings.m_bReduceEffects ? 0 : (int)std::lround(m_oFeel.m_iSlowMoMs * std::min(1.0f, m_oFeel.m_fStrength));
    if (m_oFeel.m_iEndMaxMs <= 0 || (m_oArena.m_bOn && !f_TutorialStepNow())) { f_FinishCombatWin(); return; }   // (the arena: the next fight at once, as before)
    m_oCs.m_bWinPending = true;
    m_oCs.m_bEndClipDone = false;
    m_oCs.m_iEndLeftMs = m_oFeel.m_iEndMaxMs;
    m_oCs.m_iSlowMs = l_iMs;
    m_oCs.m_fSlowScale = m_oFeel.m_fSlowMoScale;
    m_oCs.m_fSlowCarry = 0.0f;
}

void Game::f_StartLoseMoment() {
    if (m_oFeel.m_iEndMaxMs <= 0 || m_oArena.m_bOn) { f_FinishCombatLose(); return; }
    f_StopOwnAttack();
    m_oCs.m_iPlayerHP = 0;   // (the screen shows it during the fall)
    m_oCs.m_bWinPending = m_oCs.m_bLosePending = true;   // nothing moves on now: the monsters stop too
    m_oCs.m_bEndClipDone = false;
    m_oCs.m_iEndLeftMs = m_oFeel.m_iEndMaxMs;
    m_oCs.m_iSlowMs = 0;
}

std::string Game::f_EndClip() const {
    if (m_oCs.m_bLosePending) return m_oFeel.m_strLoseClip;
    if (m_oCs.m_iDamageTaken <= 0) return m_oFeel.m_strWinBigClip;
    return (float)m_oCs.m_iPlayerHP <= m_oFeel.m_fWinParHp * (float)f_EffectiveMaxHp() ? m_oFeel.m_strWinParClip : m_oFeel.m_strWinClip;
}

void Game::f_CycleBattle3DMode() {
    m_oSettings.m_iBattle3D = (m_oSettings.m_iBattle3D + 1) % 3;
    toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
    toms::f_SaveGameSettings(toms::f_SettingsPath(), m_oSettings);
}

void Game::f_SetReduceEffects(bool l_bOn) {
    m_oSettings.m_bReduceEffects = l_bOn;
    toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
    toms::f_SaveGameSettings(toms::f_SettingsPath(), m_oSettings);
}

toms::Pace Game::f_EffectivePace() const {
    toms::Pace l_eP = m_oPaceSettings.m_ePace;
    l_eP = toms::f_PaceFromString(f_WeaponPlayOf(f_WeaponKey()).m_strPace, l_eP);
    return toms::f_PaceFromString(m_strPaceOverride, l_eP);
}

void Game::f_SetBattlePace(const std::string& l_strPace) {
    m_strPaceOverride = l_strPace;
    if (!m_oCs.m_bActive) return;
    const toms::Pace l_eP = f_EffectivePace();
    if (l_eP == m_oCs.m_ePace) return;
    m_oCs.m_ePace = l_eP;
    m_oCs.m_oAtkBar.m_bCooling = m_oCs.m_oDefBar.m_bCooling = false;   // switching: no wait carried over
    m_oCs.m_fStamina = (float)m_oPaceSettings.m_iStaminaMax;
    f_BattleEvent(toms::battle_event::g_pszPace, -1, -1, 0, toms::f_PaceName(l_eP));
}

int Game::f_FoeBreakPoints(int l_iFoe) const {
    const int l_iOwn = m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_iBreakPoints;
    return l_iOwn > 0 ? l_iOwn : m_oBreakSettings.m_iPoints;
}

std::string Game::f_FoeLogName(int l_iFoe) const {
    return l_iFoe >= 0 && l_iFoe < (int)m_oCs.m_vFoes.size() ? m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strName : std::string();
}

float Game::f_PlayerHpPct() const {
    return 100.0f * (float)std::max(0, m_oCs.m_iPlayerHP) / (float)std::max(1, f_EffectiveMaxHp());
}

const toms::TutorialStep* Game::f_TutorialStepNow() const {
    if (!m_oArena.m_bOn || m_oArena.m_iTutorialStep < 0 || m_oArena.m_iTutorialStep >= (int)m_oTutorial.m_vSteps.size()) return nullptr;
    return &m_oTutorial.m_vSteps[(size_t)m_oArena.m_iTutorialStep];
}

void Game::f_TutorialGoTo(int l_iStep) {
    const int l_iCount = (int)m_oTutorial.m_vSteps.size();
    while (l_iStep < l_iCount && m_oTutorial.m_vSteps[(size_t)l_iStep].m_bOnce && m_setTutorialSeen.count(l_iStep)) l_iStep++;
    m_oArena.m_iTutorialStep = l_iStep < l_iCount ? l_iStep : -1;
    m_oArena.m_iTutorialCount = 0;
    m_oArena.m_iTutorialPopMs = 0;
    const toms::TutorialStep* l_pStep = f_TutorialStepNow();
    if (!l_pStep || l_pStep->m_strMove.empty()) return;
    for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size(); l_nI++) {   // the step's move, from the start of its wind-up
        if (m_oCs.m_vFoes[l_nI].f_Down()) continue;
        m_oCs.m_vFoes[l_nI].m_iClockMs = 0;
        f_ChooseFoeMove((int)l_nI);
    }
}

void Game::f_TutorialEvent(const std::string& l_strType, int l_iWho, const std::string& l_strDetail) {
    const toms::TutorialStep* l_pStep = f_TutorialStepNow();
    if (!l_pStep || l_pStep->m_strDoneOn.empty()) return;
    const bool l_bDone = l_pStep->m_strDoneOn == toms::tutorial_done::g_pszHeroHit ? l_strType == toms::battle_event::g_pszHit && l_iWho < 0
                       : l_pStep->m_strDoneOn == toms::tutorial_done::g_pszDodge ? l_strType == toms::battle_event::g_pszDodge
                       : l_pStep->m_strDoneOn == toms::tutorial_done::g_pszGuarded ? l_strType == toms::battle_event::g_pszParry || (l_strType == toms::battle_event::g_pszHit && l_iWho >= 0 && l_strDetail.find(" guarded") != std::string::npos)
                       : false;
    if (!l_bDone || ++m_oArena.m_iTutorialCount < l_pStep->m_iCount) return;
    if (l_pStep->m_bOnce) m_setTutorialSeen.insert(m_oArena.m_iTutorialStep);
    f_TutorialGoTo(m_oArena.m_iTutorialStep + 1);
}

void Game::f_StartCellIntro(int l_iFoe) {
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

void Game::f_InitFoeMp(CombatState::Foe& l_oF) const {
    l_oF.m_oMp = toms::f_MonsterMpFor(m_oMonsterMp, l_oF.m_oEnemy.m_jMp);
    l_oF.m_fMp = (float)l_oF.m_oMp.m_iStart;
}

int Game::f_FoeMoveMp(int l_iFoe, const std::string& l_strMove) const {
    const toms::MoveDef& l_oM = m_oMoves.f_Get(l_strMove);
    if (l_oM.m_iMp >= 0) return l_oM.m_iMp;
    return l_oM.m_strShape.empty() ? 0 : m_oCs.m_vFoes[(size_t)l_iFoe].m_oMp.m_iSpecialCost;
}

void Game::f_ChooseFoeMove(int l_iFoe) {
    CombatState::Foe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    const float l_fRoll = std::uniform_real_distribution<float>(0.0f, 1.0f)(m_oMoveRng);
    // the moves it cannot pay for (its MP: the owner, 2026-11-25) are left out of the roll; each move's "chance" shares the rest
    std::vector<bool> l_vAllowed;
    for (const toms::MoveChoice& l_oC : l_oF.m_oEnemy.m_vMoves) l_vAllowed.push_back((float)f_FoeMoveMp(l_iFoe, l_oC.m_strId) <= l_oF.m_fMp + 0.001f);
    l_oF.m_strMove = toms::f_PickMove(l_oF.m_oEnemy.m_vMoves, l_fRoll, &l_vAllowed);
    if (const toms::TutorialStep* l_pStep = f_TutorialStepNow(); l_pStep && !l_pStep->m_strMove.empty()) l_oF.m_strMove = l_pStep->m_strMove;
    l_oF.m_fMp = std::max(0.0f, l_oF.m_fMp - (float)f_FoeMoveMp(l_iFoe, l_oF.m_strMove));   // paid now (the tutorial's lesson too, down to 0)
    l_oF.m_uDanger = 0u;
    l_oF.m_iPowerMs = 0;
    l_oF.m_bPowered = false;
    const toms::MoveDef& l_oM = m_oMoves.f_Get(l_oF.m_strMove);
    l_oF.m_iMoveMs = l_oM.m_iChargeMs > 0 ? std::max(300, (int)std::lround(l_oM.m_iChargeMs * l_oF.m_fIntervalMul))   // its wind-up in ms (16 §4.1)
                              : std::max(300, (int)std::lround(std::max(500, l_oF.m_oEnemy.m_iAtkIntervalMs) * l_oM.m_fTime * l_oF.m_fIntervalMul));
    if (l_oM.m_strShape.empty())   // the gap between its attacks, longer (the owner, 2026-11-28; docs/gameplay/27 Q127): its specials keep theirs
        l_oF.m_iMoveMs = (int)std::lround((float)l_oF.m_iMoveMs * std::max(0.1f, m_jBattleJson.value(toms::field::g_pszAttackGapScale, 1.0f)));
    if (!l_oF.m_oEnemy.m_vMoves.empty()) f_BattleEvent(toms::battle_event::g_pszIntent, l_iFoe, -1, l_oF.m_iMoveMs, l_oF.m_strMove);   // (a plain striker: always the same)
}

void Game::f_StepFoes(int l_iDtMs) {
    for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size() && m_oCs.m_bActive; l_nI++) {
        const int l_iFoe = (int)l_nI;
        {
            toms::EventCheck l_oC;   // timed events run on battle time
            l_oC.m_strOn = "everyMs";
            l_oC.m_iMsBefore = m_oCs.m_iClockMs - l_iDtMs;
            l_oC.m_iMsAfter = m_oCs.m_iClockMs;
            if (!m_oCs.m_vFoes[l_nI].f_Down()) f_RunFoeEvents(l_iFoe, l_oC);
        }
        if (!m_oCs.m_bActive) return;
        CombatState::Foe& l_oF = m_oCs.m_vFoes[l_nI];
        if (l_oF.f_Down()) continue;
        if (const toms::TutorialStep* l_pStep = f_TutorialStepNow(); l_pStep && l_pStep->m_bHold) continue;   // the tutorial: it waits
        if (l_oF.m_iStaggerMs > 0) {   // stunned: its clock stops
            l_oF.m_iStaggerMs -= l_iDtMs;
            if (l_oF.m_iStaggerMs <= 0) { l_oF.m_iStaggerMs = 0; l_oF.m_fStaggerDamage = 1.0f; l_oF.m_bBroken = false; }
            l_oF.m_uDanger = 0u;   // stunned: the danger goes out, and lights again when its hit comes near
            continue;
        }
        // the owner 2026-10-26: they keep charging while the player's combo runs (their attack lands in the middle of
        // it; quick jabs also cut it short). data/battle.json "combo_holds_monsters": true brings back the old wait.
        if (l_oF.m_iVolleyHit > 0) {   // a run of hits (16 §4.1): the next one after its gap; the clock waits
            l_oF.m_iVolleyMs -= l_iDtMs;
            if (l_oF.m_iVolleyMs <= 0) f_ResolveEnemyClockFire(l_iFoe);
            continue;
        }
        if (m_bComboHoldsMonsters && f_AttackRunning() && m_oMoves.f_Get(l_oF.m_strMove).m_eKind != toms::MoveKind::Jabs) continue;
        if (l_oF.m_iPowerMs > 0) {   // its power-up: the clock waits (the cells stay lit)
            l_oF.m_iPowerMs = std::max(0, l_oF.m_iPowerMs - l_iDtMs);
            continue;
        }
        l_oF.m_iClockMs += l_iDtMs;
        l_oF.m_fMp = std::min((float)l_oF.m_oMp.m_iMax, l_oF.m_fMp + l_oF.m_oMp.m_fRegen * (float)l_iDtMs / 1000.0f);   // its MP refills on its own clock
        {   // the cells its hit covers light up, aimed at where the hero is now (docs/gameplay/19 §2.1)
            const toms::MoveDef& l_oMv = m_oMoves.f_Get(l_oF.m_strMove);
            if (!l_oMv.m_strShape.empty() && !l_oF.m_uDanger && l_oF.m_iMoveMs - l_oF.m_iClockMs <= m_oCellRules.m_iWarnMs) {
                l_oF.m_uDanger = toms::f_PickDanger(m_oCellRules, l_oMv.m_strShape, m_oCs.m_iHeroCell, std::uniform_real_distribution<float>(0.0f, 1.0f)(m_oMoveRng), m_oCs.m_iCellCols, m_oCs.m_iCellRows);
                f_BattleEvent(toms::battle_event::g_pszDanger, l_iFoe, -1, (int)l_oF.m_uDanger, l_oMv.m_strShape);
                const bool l_bIntro = !m_oCs.m_bCellIntroStarted;
                if (l_bIntro) f_StartCellIntro(l_iFoe);   // the fight's first: a moment of its own
                f_Battle3DDangerShot(l_iFoe, l_bIntro);
                f_StartFoePower(l_iFoe, l_bIntro);
            }
        }
        if (l_oF.m_bPowered && l_oF.m_uDanger) {   // charging: energy drawn in, again and again
            l_oF.m_iChargeFxMs -= l_iDtMs;
            if (l_oF.m_iChargeFxMs <= 0) {
                const nlohmann::json l_jS = f_FeelFx().value(toms::field::g_pszSpecialAttack, nlohmann::json::object());
                l_oF.m_iChargeFxMs = std::max(100, l_jS.value(toms::field::g_pszChargeFxEveryMs, 450));
                f_PlayBattleFx(l_jS.value(toms::field::g_pszChargeFx, std::string("monster_charge")), l_iFoe);
            }
        }
        if (l_oF.m_iClockMs >= l_oF.m_iMoveMs) {
            l_oF.m_iClockMs = 0;
            const toms::MoveDef& l_oFire = m_oMoves.f_Get(l_oF.m_strMove);
            const bool l_bIntro = l_oF.m_bPowered && l_oFire.m_strGuardPlay.empty() &&   // (a special guard play brings its own, in its move's finish)
                                  !f_FeelFx().value(toms::field::g_pszSpecialAttack, nlohmann::json::object()).value(toms::field::g_pszIntro, nlohmann::json::object()).value(toms::field::g_pszOff, false);
            if (l_bIntro) f_StartFoeIntro(l_iFoe);   // its introduction first; it lands after (f_BattleFrame)
            else if (f_UseAttackMoment(l_iFoe)) { f_StartAttackMoment(l_iFoe); return; }   // its beat: everything waits (game_moment.cpp)
            else f_ResolveEnemyClockFire(l_iFoe);
        }
    }
}

void Game::f_StunFoe(int l_iFoe, int l_iMs, float l_fDamage, bool l_bBroken) {
    if (l_iMs <= 0) return;
    CombatState::Foe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    l_oF.m_iStaggerMs = std::max(l_oF.m_iStaggerMs, l_iMs);
    l_oF.m_fStaggerDamage = std::max(l_oF.m_fStaggerDamage, l_fDamage);
    l_oF.m_bBroken = l_oF.m_bBroken || l_bBroken;
    l_oF.m_iPowerMs = 0;          // stunned: its power-up is lost (it powers up again when its danger lights again)
    l_oF.m_bPowered = false;
    f_BattleEvent(l_bBroken ? toms::battle_event::g_pszBreak : toms::battle_event::g_pszStagger, l_iFoe, -1, l_iMs);
    f_FoeLook(l_iFoe, l_bBroken ? toms::state::g_pszBroken : toms::state::g_pszParry);
    if (l_bBroken) {   // the break is a moment (15 §3.4): the banner, the screen dims, a stop and a shake
        f_ShowBanner(m_oLocale.f_Tr(toms::text::g_pszBattleWordBreak), toms::banner::g_pszBreak, 1300);
        m_oCs.m_iDimMs = m_oSettings.m_bReduceEffects ? 0 : 700;
        f_FeelMoment(toms::moment::g_pszBreak);
    }
}

void Game::f_DamageFoe(int l_iFoe, int l_iDmg) {
    CombatState::Foe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    const float l_fMaxHp = (float)std::max(1, l_oF.m_oEnemy.m_iHp);
    const float l_fBefore = 100.0f * (float)std::max(0, l_oF.m_iHp) / l_fMaxHp;
    l_oF.m_iHp -= l_iDmg;
    toms::EventCheck l_oC;
    l_oC.m_strOn = "hpBelow";
    l_oC.m_fHpPctBefore = l_fBefore;
    l_oC.m_fHpPctAfter = 100.0f * (float)std::max(0, m_oCs.m_vFoes[(size_t)l_iFoe].m_iHp) / l_fMaxHp;
    f_RunFoeEvents(l_iFoe, l_oC);
    if (m_oCs.m_bActive && m_oCs.m_vFoes[(size_t)l_iFoe].m_iHp <= 0) {   // its last words, or a heal that stands it up again
        toms::EventCheck l_oD;
        l_oD.m_strOn = "falls";
        f_RunFoeEvents(l_iFoe, l_oD);
    }
}

void Game::f_RunFoeEvents(int l_iFoe, const toms::EventCheck& l_oCheck) {
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    std::vector<toms::MonsterEvent>& l_vEvs = m_oCs.m_vFoes[(size_t)l_iFoe].m_vEvents;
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

void Game::f_RunFoeActions(int l_iFoe, const nlohmann::json& l_jActions) {
    if (!l_jActions.is_array()) return;
    bool l_bFled = false;
    for (const nlohmann::json& l_jA : l_jActions) {
        if (!l_jA.is_object() || !m_oCs.m_bActive) continue;
        CombatState::Foe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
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
        if (l_jA.contains(toms::field::g_pszTransformInto) && l_jA[toms::field::g_pszTransformInto].is_string()) {
            EnemyInst l_oN;
            const std::string l_strId = l_jA[toms::field::g_pszTransformInto].get<std::string>();
            if (f_EnemyFromData(l_strId, nlohmann::json::object(), l_oN)) {
                const std::string l_strFrom = l_oF.m_oEnemy.m_strName;
                const float l_fShare = (float)std::max(0, l_oF.m_iHp) / (float)std::max(1, l_oF.m_oEnemy.m_iHp);
                l_oN.m_iX = l_oF.m_oEnemy.m_iX; l_oN.m_iY = l_oF.m_oEnemy.m_iY; l_oN.m_strMapId = l_oF.m_oEnemy.m_strMapId;
                l_oF.m_iHp = l_jA.value(toms::field::g_pszHp, std::string("keepShare")) == "full" ? l_oN.m_iHp
                                                                        : std::max(1, (int)std::ceil(l_fShare * (float)l_oN.m_iHp));
                l_oF.m_oEnemy = l_oN;
                l_oF.m_vEvents = toms::f_MonsterEventsFromJson(l_oN.m_jEvents);
                l_oF.m_fAtkMul = l_oF.m_fDefMul = l_oF.m_fIntervalMul = 1.0f;
                l_oF.m_fBreakGauge = 0.0f;
                l_oF.m_iClockMs = 0;
                f_ChooseFoeMove(l_iFoe);
                if (l_iFoe < (int)m_vFoeRigs.size()) m_vFoeRigs[(size_t)l_iFoe].m_strState.clear();   // the new monster's clips
                f_FoeLook(l_iFoe, toms::state::g_pszTransform);
                m_oCs.m_strLog = f_TrParam(f_TrParam(m_oLocale.f_Tr(toms::text::g_pszBattleTransform), toms::field::g_pszName, l_strFrom), toms::field::g_pszTo, l_oN.m_strName);
                f_BattleEvent(toms::battle_event::g_pszTransform, l_iFoe, -1, l_oF.m_iHp, l_strId);
            }
        }
        if (l_jA.contains(toms::field::g_pszHeal)) {
            const int l_iHeal = (int)std::lround(l_oF.m_oEnemy.m_iHp * l_jA.value(toms::field::g_pszHeal, 0.0f) / 100.0f);
            l_oF.m_iHp = std::min(l_oF.m_oEnemy.m_iHp, std::max(0, l_oF.m_iHp) + l_iHeal);
            f_BattleEvent(toms::battle_event::g_pszHeal, l_iFoe, -1, l_iHeal);
        }
        if (l_jA.contains(toms::field::g_pszSummon) && l_jA[toms::field::g_pszSummon].is_string() && (int)m_oCs.m_vFoes.size() < toms::g_iMaxFoes) {
            EnemyInst l_oN;
            if (f_EnemyFromData(l_jA[toms::field::g_pszSummon].get<std::string>(), nlohmann::json::object(), l_oN)) {
                CombatState::Foe l_oS;
                l_oS.m_oEnemy = l_oN;
                l_oS.m_iHp = l_oN.m_iHp;
                l_oS.m_vEvents = toms::f_MonsterEventsFromJson(l_oN.m_jEvents);
                f_InitFoeMp(l_oS);
                m_oCs.m_vFoes.push_back(l_oS);
                m_vFoeRigs.resize(m_oCs.m_vFoes.size());
                f_ChooseFoeMove((int)m_oCs.m_vFoes.size() - 1);
                m_oCs.m_strLog = f_TrParam(m_oLocale.f_Tr(toms::text::g_pszBattleSummon), toms::field::g_pszName, l_oN.m_strName);
                f_BattleEvent(toms::battle_event::g_pszSummon, l_iFoe, (int)m_oCs.m_vFoes.size() - 1, 0, l_oN.m_strId);
            }
        }
        if (l_jA.value(toms::field::g_pszFlee, false)) {
            CombatState::Foe& l_oG = m_oCs.m_vFoes[(size_t)l_iFoe];
            l_oG.m_bFled = true;
            l_oG.m_iHp = 0;
            l_bFled = true;
            m_oCs.m_strLog = f_TrParam(m_oLocale.f_Tr(toms::text::g_pszBattleFlee), toms::field::g_pszName, l_oG.m_oEnemy.m_strName);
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

void Game::f_DebugForceWin() {
    if (!m_oCs.m_bActive) return;
    for (CombatState::Foe& l_oF : m_oCs.m_vFoes) l_oF.m_iHp = std::min(l_oF.m_iHp, 0);
    f_BattleEvent(toms::battle_event::g_pszWin, -1, -1, 0, "by hand");
    f_FinishCombatWin();
}

void Game::f_DebugUpdateMonster(const std::string& l_strId, const nlohmann::json& l_jM) {
    if (!m_oCs.m_bActive || !l_jM.is_object()) return;
    for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size(); l_nI++) {
        CombatState::Foe& l_oF = m_oCs.m_vFoes[l_nI];
        if (l_oF.m_oEnemy.m_strId != l_strId || l_oF.f_Down()) continue;
        EnemyInst& l_oE = l_oF.m_oEnemy;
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
        l_oE.m_iGold = l_jM.value(toms::field::g_pszGold, l_oE.m_iGold);
        l_oE.m_strLook = l_jM.value(toms::field::g_pszLook, std::string("monster"));
        l_oE.m_iBreakPoints = l_jM.value(toms::field::g_pszBreak, 0);
        l_oE.m_vMoves = toms::f_MoveChoicesFromJson(l_jM.value(toms::field::g_pszMoves, nlohmann::json::array()));   // from its next move on
        if (l_jM.contains(toms::field::g_pszMp)) {   // its MP's rules; it keeps the MP it has (up to the new max)
            l_oE.m_jMp = l_jM[toms::field::g_pszMp];
            l_oF.m_oMp = toms::f_MonsterMpFor(m_oMonsterMp, l_oE.m_jMp);
            l_oF.m_fMp = std::min(l_oF.m_fMp, (float)l_oF.m_oMp.m_iMax);
        }
        const int l_iInterval = l_jM.value(toms::field::g_pszAtkIntervalMs, 4000);
        if (l_iInterval != l_oE.m_iAtkIntervalMs) {   // the wind-up under way keeps how far along it is
            const double l_dDone = l_oF.m_iMoveMs > 0 ? std::clamp((double)l_oF.m_iClockMs / l_oF.m_iMoveMs, 0.0, 1.0) : 0.0;
            l_oE.m_iAtkIntervalMs = l_iInterval;
            const toms::MoveDef& l_oMv = m_oMoves.f_Get(l_oF.m_strMove);
            l_oF.m_iMoveMs = std::max(300, (int)std::lround(std::max(500, l_oE.m_iAtkIntervalMs) * l_oMv.m_fTime * l_oF.m_fIntervalMul));
            if (l_oF.m_iClockMs >= 0) l_oF.m_iClockMs = (int)std::lround(l_dDone * l_oF.m_iMoveMs);
        }
        const nlohmann::json l_jEv = l_jM.value(toms::field::g_pszEvents, nlohmann::json::array());
        if (l_jEv != l_oE.m_jEvents) { l_oE.m_jEvents = l_jEv; l_oF.m_vEvents = toms::f_MonsterEventsFromJson(l_jEv); }   // fresh: none fired yet
        f_BattleEvent(toms::battle_event::g_pszEdited, (int)l_nI, -1, l_oE.m_iAtkIntervalMs, "by the editor");
    }
}

void Game::f_DebugFireFoeEvent(int l_iFoe, int l_iEvent) {
    if (!m_oCs.m_bActive || l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    const std::vector<toms::MonsterEvent>& l_vEvs = m_oCs.m_vFoes[(size_t)l_iFoe].m_vEvents;
    if (l_iEvent < 0 || l_iEvent >= (int)l_vEvs.size()) return;
    f_BattleEvent(toms::battle_event::g_pszEvent, l_iFoe, -1, l_iEvent, "by hand");
    const nlohmann::json l_jActions = l_vEvs[(size_t)l_iEvent].m_jActions;
    f_RunFoeActions(l_iFoe, l_jActions);
}

void Game::f_FoeLook(int l_iFoe, const std::string& l_strState) {
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    if (const toms::LookState* l_pLs = m_oLooks.f_Find(m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strLook, l_strState)) {
        f_PlayFoeSound(l_iFoe, l_pLs->m_strSound);   // (bound to it, as its particles)
        if (!l_pLs->m_strFx.empty()) f_PlayBattleFx(l_pLs->m_strFx, l_iFoe);
    }
    if (l_strState != toms::state::g_pszIdle && l_iFoe < (int)m_vFoeRigs.size()) m_vFoeRigs[(size_t)l_iFoe].m_strRequest = l_strState;
}

void Game::f_PlayerLook(const std::string& l_strState) {
    if (const toms::LookState* l_pLs = m_oLooks.f_Find("player", l_strState, "player")) {
        if (!l_pLs->m_strSound.empty()) m_oAudio.f_Play(l_pLs->m_strSound);
        if (!l_pLs->m_strFx.empty()) f_PlayBattleFx(l_pLs->m_strFx, -1);
    }
}

void Game::f_InterruptCombo(int l_iFoe) {
    if (!f_AttackRunning()) return;
    m_oCs.m_oCombo = toms::ComboPlay{};
    m_oCs.m_oTouch.f_Stop();
    m_oCs.m_iChargeMs = 0;
    if (m_oCs.m_ePace == toms::Pace::Cooldown) { m_oCs.m_oAtkBar.m_bCooling = true; m_oCs.m_oAtkBar.m_iCooldownMs = f_BarCooldownMs(); }
    if (f_BattleRigReady()) f_SetBattleRigState(toms::state::g_pszMiss, true);
    m_oCs.m_strLog = f_TrParam(m_oLocale.f_Tr(toms::text::g_pszBattleInterrupted), toms::field::g_pszName, f_FoeLogName(l_iFoe));
    f_BattleEvent(toms::battle_event::g_pszInterrupt, l_iFoe, -1);
}

// ---- the battle's log (docs/gameplay/13 §4.5) and its monsters ----

void Game::f_BattleEvent(const std::string& l_strType, int l_iWho, int l_iWhom, int l_iValue, const std::string& l_strNote) {
    toms::BattleEvent l_oE;
    l_oE.m_iMs = m_oCs.m_iClockMs; l_oE.m_strType = l_strType; l_oE.m_iWho = l_iWho; l_oE.m_iWhom = l_iWhom; l_oE.m_iValue = l_iValue; l_oE.m_strNote = l_strNote;
    m_oCs.m_vEvents.push_back(l_oE);
    if (m_bBattleLogToStderr) {
        std::vector<std::string> l_vIds;
        for (const CombatState::Foe& l_oF : m_oCs.m_vFoes) l_vIds.push_back(l_oF.m_oEnemy.m_strId);
        std::fprintf(stderr, "[battle] %s\n", toms::f_BattleEventLine(l_oE, l_vIds).c_str());
    }
    f_TutorialEvent(l_strType, l_iWho, l_oE.m_strNote);
}

void Game::f_BattleSetTarget(int l_iFoe) {
    if (!m_oCs.m_bActive || l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size() || m_oCs.m_vFoes[(size_t)l_iFoe].f_Down() || l_iFoe == m_oCs.m_iTarget) return;
    m_oCs.m_iTarget = l_iFoe;
    f_BattleEvent(toms::battle_event::g_pszTarget, -1, l_iFoe);
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
}

void Game::f_BattleCycleTarget(int l_iDir) {
    if (!m_oCs.m_bActive || m_oCs.m_vFoes.size() < 2) return;
    const int l_iNext = toms::f_NextStanding(m_oCs.f_FoeHp(), m_oCs.m_iTarget, l_iDir);
    if (l_iNext >= 0) f_BattleSetTarget(l_iNext);
}

// A foe fell (the battle goes on: the caller has checked that some still stand): it plays its die clip and stays down,
// and the target moves to the next one standing.
void Game::f_FoeDown(int l_iFoe) {
    f_BattleEvent(toms::battle_event::g_pszDown, l_iFoe, -1, 0, m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strId);
    f_FoeEffectsOnDeath(l_iFoe);   // its effects: stopped, faded or kept
    f_FoeLook(l_iFoe, toms::state::g_pszDie);
    if (l_iFoe == m_oCs.m_iTarget) {
        const int l_iNext = toms::f_NextStanding(m_oCs.f_FoeHp(), l_iFoe, +1);
        if (l_iNext >= 0) { m_oCs.m_iTarget = l_iNext; f_BattleEvent(toms::battle_event::g_pszTarget, -1, l_iNext); }
    }
}

// ---- the battle rig (Game::battleRigState) ----

void Game::f_LoadBattleRig() {
    if (m_strBattleRigWeapon == m_oEquipped.m_strWeaponId && (m_upPlayerView || m_strBattleRigWeapon.empty())) return;
    m_strBattleRigWeapon = m_oEquipped.m_strWeaponId;
    m_upPlayerView.reset();
    m_strBattleRigState.clear();
    auto l_itIt = m_mapEquipmentDefs.find(m_oEquipped.m_strWeaponId);
    if (l_itIt == m_mapEquipmentDefs.end() || !m_upRes) return;
    toms::FighterLook l_oLook;
    l_oLook.m_strRender = l_itIt->second.m_strBattleRender;
    l_oLook.m_strCharacter = l_itIt->second.m_strBattleCharacterAnim;
    l_oLook.m_strHeld = l_itIt->second.m_strBattleHeldAnim;
    l_oLook.m_strModel = l_itIt->second.m_strBattleModel;
    m_upPlayerView = f_MakeFighterView(l_oLook, [this](const toms::anim::Clip& l_oC) { return f_FitClipToCharacter(l_oC, f_PlayerSprite()); },
                                  32.0f, false);
}

bool Game::f_BattleRigReady() const { return m_upPlayerView != nullptr; }

std::unique_ptr<toms::FighterView> Game::f_MakeFighterView(const toms::FighterLook& l_oLook, toms::AnimFighterView::Fit l_fnFit,
                                                         float l_fUnitsTall, bool l_bBoxSide) {
    if (!m_upRes) return nullptr;
    if (l_oLook.f_Is3d()) {   // the switch is in the data; the 3D view is not built yet (docs/gameplay/18)
        static bool l_bSaid = false;
        if (!l_bSaid) std::fprintf(stderr, "[battle] %s: 3D fighters are not drawn yet; the look's 2D clips are used\n",
                                l_oLook.m_strModel.c_str());
        l_bSaid = true;
    }
    auto l_fnLoad = [this](const std::string& l_strPath) -> std::shared_ptr<toms::res::AnimRes> {
        if (l_strPath.empty()) return nullptr;
        auto l_spA = m_upRes->f_Get<toms::res::AnimRes>(l_strPath);
        if (!l_spA->f_Ok()) { std::fprintf(stderr, "[battle] %s: %s\n", l_strPath.c_str(), l_spA->f_Error().c_str()); return nullptr; }
        return l_spA;
    };
    auto l_spCharacter = l_fnLoad(l_oLook.m_strCharacter), l_spHeld = l_fnLoad(l_oLook.m_strHeld);
    if (!l_spCharacter && !l_spHeld) return nullptr;
    return std::make_unique<toms::AnimFighterView>(l_spCharacter, l_spHeld, std::move(l_fnFit), l_fUnitsTall, l_bBoxSide);
}

void Game::f_SetBattleRigState(const std::string& l_strState, bool l_bRestart, const std::string& l_strClip, float l_fSpeed) {
    if (l_strState == m_strBattleRigState && !l_bRestart) return;
    m_strBattleRigState = l_strState;
    m_fBattleRigSpeed = std::max(0.1f, l_fSpeed);
    // The weapon's clip for this status (items.json "battleAnim" "clips"; docs/gameplay/07 phase 2), else the status's own name.
    auto l_itDef = m_mapEquipmentDefs.find(m_oEquipped.m_strWeaponId);
    const std::string l_strClipName = !l_strClip.empty() ? l_strClip : l_itDef != m_mapEquipmentDefs.end() ? l_itDef->second.f_BattleClip(l_strState) : l_strState;
    const bool l_bFound = m_upPlayerView && m_upPlayerView->f_Play(l_strClipName, true);
    if (!l_bFound && m_upPlayerView) m_upPlayerView->f_Stop();
    m_strBattleRigClip = l_bFound ? l_strClipName : std::string();   // what plays (a test scenario checks it)
}

void Game::f_UpdateBattleRig(int l_iDtMs) {
    const bool l_bShown = m_oCs.m_bActive || m_oCs.m_bWon || m_oCs.m_iResultPauseMs > 0;
    if (!l_bShown) {
        if (!m_strBattleRigState.empty()) {
            if (m_upPlayerView) m_upPlayerView->f_Stop();
            m_strBattleRigState.clear();
            m_strBattleRigClip.clear();
        }
        return;
    }
    f_LoadBattleRig();
    if (!f_BattleRigReady()) { m_oCs.m_bEndClipDone = m_oCs.m_bWinPending; return; }   // no picture: nothing to wait for
    if (m_strBattleRigState == toms::state::g_pszWin || m_strBattleRigState == toms::state::g_pszLose) {   // the end clip: it stays on its last pose
        m_upPlayerView->f_Update(l_iDtMs);
        if (m_oCs.m_bWinPending && m_upPlayerView->f_Finished()) m_oCs.m_bEndClipDone = true;
        return;
    }
    // An attack or a miss plays to its end; then the bar decides: waiting for the tap = charge, recovering = idle.
    const bool l_bShooting = (m_strBattleRigState == toms::state::g_pszAttack || m_strBattleRigState == toms::state::g_pszMiss || m_strBattleRigState == toms::state::g_pszHurtBig) && !m_upPlayerView->f_Finished();
    // the end: a win lets the last attack finish first; a fall starts at once
    if (m_oCs.m_bWinPending && m_oCs.m_iSlowMs <= 0 && (!l_bShooting || m_oCs.m_bLosePending)) {
        const std::string l_strClip = f_EndClip();
        if (m_upPlayerView->f_Has(l_strClip)) f_SetBattleRigState(m_oCs.m_bLosePending ? toms::state::g_pszLose : toms::state::g_pszWin, true, l_strClip);
        else m_oCs.m_bEndClipDone = true;
        m_upPlayerView->f_Update(l_iDtMs);
        return;
    }
    if (!l_bShooting) f_SetBattleRigState(m_oCs.m_bActive && !m_oCs.m_oAtkBar.m_bCooling ? toms::state::g_pszCharge : toms::state::g_pszIdle);
    m_upPlayerView->f_Update((int)std::lround((float)l_iDtMs * m_fBattleRigSpeed));   // (its events: the battle's own timers place the numbers)
}

void Game::f_DrawBattleRig() {
    // The battle screen's backdrop (common.rcss .focus: black at 80%). The UI draws over the game, so with the backdrop
    // in battle.rml the player and the monster would sit under it, drawn at a fifth of their brightness; it is drawn
    // here instead, under them (battle.rml has none).
    // a 3D stage is the backdrop (the host drew it); while it is still loading, darkness, not the painted one
    const bool l_bBackdrop = m_bBattle3DOn || (!m_bBattle3DComing && f_DrawBattleBackdrop());
    Quad l_oBackdrop;
    l_oBackdrop.m_arrRect[0] = -4096.0f; l_oBackdrop.m_arrRect[1] = -4096.0f; l_oBackdrop.m_arrRect[2] = 16384.0f; l_oBackdrop.m_arrRect[3] = 16384.0f;
    l_oBackdrop.m_arrUv[0] = 0; l_oBackdrop.m_arrUv[1] = 0; l_oBackdrop.m_arrUv[2] = 1; l_oBackdrop.m_arrUv[3] = 1;
    l_oBackdrop.m_bSolid = true;
    l_oBackdrop.m_arrTint[0] = l_oBackdrop.m_arrTint[1] = l_oBackdrop.m_arrTint[2] = 0.0f;
    l_oBackdrop.m_arrTint[3] = std::min(1.0f, (l_bBackdrop ? 0.0f : 0xcc / 255.0f) + (l_bBackdrop ? 0.45f : 0.15f) * (float)m_oCs.m_iDimMs / 700.0f);   // a break dims it a moment
    if (m_bBattle3DOn) l_oBackdrop.m_arrTint[3] = 0.0f;   // a 3D stage dims as light (Battle3DCamera::m_fDim), edge to edge
    if (m_pRen && l_oBackdrop.m_arrTint[3] > 0.0f) m_pRen->f_DrawSprite(l_oBackdrop);
    // the screen shake (docs/gameplay/15 §3.8): the fighters and their effects move together, fading out
    float l_fOx = 0.0f, l_fOy = 0.0f;
    if (m_oCs.m_iShakeMs > 0 && m_oCs.m_fShakePx > 0.0f && !m_bBattle3DOn) {   // (on a 3D stage the camera shakes: f_Battle3DCamera)
        const float l_fAmp = m_oCs.m_fShakePx * (float)m_oCs.m_iShakeMs / (float)m_oCs.m_iShakeMsMax;
        std::uniform_real_distribution<float> l_oU(-l_fAmp, l_fAmp);
        l_fOx = l_oU(m_oShakeRng); l_fOy = l_oU(m_oShakeRng);
    }
    // the camera's close-up (docs/gameplay/16 §6.1): the fighters and their effects scaled about the one it is on
    float l_fZoom = 1.0f;
    glm::vec2 l_v2Focus(0.0f);
    if (m_oCs.m_iCamMs > 0 && m_oCs.m_fCamZoom > 1.0f && !m_bBattle3DOn) {   // (on a 3D stage the camera moves in)
        const float l_fIn = std::min(1.0f, (float)(m_oCs.m_iCamMsMax - m_oCs.m_iCamMs) / 200.0f), l_fOut = std::min(1.0f, (float)m_oCs.m_iCamMs / 300.0f);
        const float l_fK = std::min(l_fIn, l_fOut);
        l_fZoom = 1.0f + (m_oCs.m_fCamZoom - 1.0f) * l_fK * (2.0f - l_fK);
        const glm::vec4 l_v4Fb = f_FighterBox(m_oCs.m_iCamOn);
        l_v2Focus = {l_v4Fb.x + l_v4Fb.z * 0.5f, l_v4Fb.y + l_v4Fb.w * 0.5f};
        if (m_oCs.m_fCamPan > 0.0f && m_pRen) {   // ...and moved toward the middle of the screen (a move's focus on the hero)
            const glm::vec2 l_v2Mid((float)m_pRen->f_Width() * 0.5f, (float)m_pRen->f_Height() * 0.62f);   // (a little low: a tall fighter's head stays in view)
            const glm::vec2 l_v2Pan = (l_v2Mid - l_v2Focus) * m_oCs.m_fCamPan * l_fK * (2.0f - l_fK);
            l_fOx += l_v2Pan.x; l_fOy += l_v2Pan.y;
        }
    }
    auto l_fnZoomed = [&](glm::vec4 l_v4B) {
        return glm::vec4(l_v2Focus.x + (l_v4B.x - l_v2Focus.x) * l_fZoom + l_fOx, l_v2Focus.y + (l_v4B.y - l_v2Focus.y) * l_fZoom + l_fOy, l_v4B.z * l_fZoom, l_v4B.w * l_fZoom);
    };
    if (m_bBattle3DOn) f_DrawBattle3DStageFx();
    // The player's place on the battle screen (battle.rcss #player, wherever the layout put it: playerBox_) and each
    // monster's (battle.rcss .foe .fbox: foeBox_): the view fills its box, the feet at the bottom centre.
    const bool l_bFocus = f_CellIntroOn() && m_oCs.m_iTravelMs <= 0 && !m_oCs.m_bCellsShown;   // the first danger's moment: only the monster
    if (f_Battle3DSpritesOn()) {   // on the 3D stage: their sprites placed in the scene (the host draws them there, lit)
        if (!l_bFocus && f_BattleRigReady() && !m_strBattleRigState.empty()) f_DrawBattle3DFighter(-1);
        for (size_t l_nI = 0; l_nI < m_vFoeRigs.size() && l_nI < m_oCs.m_vFoes.size(); l_nI++)
            if (m_vFoeRigs[l_nI].m_upView && !m_vFoeRigs[l_nI].m_strState.empty()) f_DrawBattle3DFighter((int)l_nI);
        if (!l_bFocus) f_DrawGauntletWaiting();   // a boss's sequence: the monsters still to come, further on
    } else {
        if (!l_bFocus && f_BattleRigReady() && !m_strBattleRigState.empty()) m_upPlayerView->f_Draw(m_pRen, l_fnZoomed(m_v4PlayerBox + glm::vec4(m_v2HeroShift.x, m_v2HeroShift.y, 0.0f, 0.0f)));
        for (size_t l_nI = 0; l_nI < m_vFoeRigs.size() && l_nI < m_oCs.m_vFoes.size(); l_nI++) {
            const FoeRig& l_oFr = m_vFoeRigs[l_nI];
            if (!l_oFr.m_upView || l_oFr.m_strState.empty()) continue;
            glm::vec4 l_v4Box = f_FighterBox((int)l_nI);
            const glm::vec4 l_v4Pose = f_MomentPose((int)l_nI);   // its attack beat's pose (docs/gameplay/27 §2.6): feet kept on the ground
            l_v4Box = glm::vec4(l_v4Box.x + l_v4Pose.x - l_v4Box.z * (l_v4Pose.z - 1.0f) * 0.5f, l_v4Box.y + l_v4Pose.y - l_v4Box.w * (l_v4Pose.w - 1.0f), l_v4Box.z * l_v4Pose.z, l_v4Box.w * l_v4Pose.w);
            l_oFr.m_upView->f_Draw(m_pRen, l_fnZoomed(l_v4Box));
        }
    }
    if (m_spBattleFxFile) {
        glm::mat3 l_mat3Shake(1.0f);   // (and the close-up's scale)
        l_mat3Shake[0][0] = l_mat3Shake[1][1] = l_fZoom;
        l_mat3Shake[2][0] = l_v2Focus.x * (1.0f - l_fZoom) + l_fOx; l_mat3Shake[2][1] = l_v2Focus.y * (1.0f - l_fZoom) + l_fOy;
        for (BattleFx& l_oB : m_vBattleFx)
            if (!l_oB.m_bOverUi) l_oB.m_oFx.f_Draw(m_pRen, m_spBattleFxFile->f_Atlases(), l_mat3Shake, nullptr);
        for (CombatState::Foe& l_oF : m_oCs.m_vFoes)   // each foe's own (f_PlayBattleFx on it)
            for (CombatState::Foe::OwnedFx& l_oO : l_oF.m_vFx) l_oO.m_oFx.f_Draw(m_pRen, m_spBattleFxFile->f_Atlases(), l_mat3Shake, nullptr);
        m_pRen->f_SetLayer(1);   // the track's hints: over the battle screen's UI
        for (BattleFx& l_oB : m_vBattleFx)
            if (l_oB.m_bOverUi) l_oB.m_oFx.f_Draw(m_pRen, m_spBattleFxFile->f_Atlases(), glm::mat3(1.0f), nullptr);
        m_pRen->f_SetLayer(0);
    }
}

// ---- the battle's background (battle.json "backdrops", docs/gameplay/17 §19) ----

void Game::f_UpdateBattleBackdrop(int l_iDtMs) {
    if (!(m_oCs.m_bActive || m_oCs.m_bWon || m_oCs.m_iResultPauseMs > 0)) {
        // no battle: walking on a stage plays the stage's music (battle.json "music" "stage", the owner, 2026-11-14);
        // anywhere else (the title, a preview) the battle's music fades out
        const nlohmann::json l_jMusic = m_jBattleJson.value(toms::field::g_pszMusic, nlohmann::json::object());
        const std::string l_strStageMusic = l_jMusic.value(toms::field::g_pszStage, std::string());
        if (!m_strCurStage.empty() && !m_oTitle.f_IsOpen() && !l_strStageMusic.empty()) {
            if (m_oAudio.f_MusicKey() != l_strStageMusic)
                m_oAudio.f_PlayMusic(l_strStageMusic, l_jMusic.value(toms::field::g_pszStageVolume, 0.35f), l_jMusic.value(toms::field::g_pszStageFadeInMs, 1200));
        } else if (!m_oAudio.f_MusicKey().empty()) {
            m_oAudio.f_StopMusic(l_jMusic.value(toms::field::g_pszFadeOutMs, 800));
        }
        m_strBackdropAnim.clear();
        m_oBackdrop.f_Stop();
        m_vBackdropFx.clear();
        m_jBattle3DStage = nullptr;
        m_iBattle3DTimeMs = 0;
        return;
    }
    m_iBattle3DTimeMs += l_iDtMs;
    for (toms::fx::EffectInstance& l_oFx : m_vStageFireFx) l_oFx.f_Update(l_iDtMs / 1000.0f);
    for (Battle3DFlash& l_oF : m_vBattle3DFlashes) {
        if (l_oF.m_iDelayMs > 0) l_oF.m_iDelayMs -= l_iDtMs;
        else l_oF.m_iMs -= l_iDtMs;
    }
    m_vBattle3DFlashes.erase(std::remove_if(m_vBattle3DFlashes.begin(), m_vBattle3DFlashes.end(),
                                            [](const Battle3DFlash& l_oF) { return l_oF.m_iDelayMs <= 0 && l_oF.m_iMs <= 0; }),
                             m_vBattle3DFlashes.end());
    if (m_strBackdropAnim.empty() && m_upRes) {   // this floor's row: the first whose floors hold it, else the first
        const nlohmann::json l_jRows = m_jBattleJson.value(toms::field::g_pszBackdrops, nlohmann::json::array());
        const int l_iFloor = f_BattleFloorNumber();
        m_jBattle3DStage = nullptr;   // the 3D stage of this floor (docs/gameplay/21): the first row whose floors hold it
        for (const auto& l_jR : m_jBattleJson.value(toms::field::g_pszStages3d, nlohmann::json::array()))
            if (l_iFloor >= l_jR.value(toms::field::g_pszFrom, 1) && l_iFloor <= l_jR.value(toms::field::g_pszTo, 9999)) { m_jBattle3DStage = l_jR; break; }
        m_vStageFireFx.clear();
        m_vBattle3DFlashes.clear();
        if (m_jBattle3DStage.is_object()) {   // the braziers' fire: already burning when the battle opens
            f_LoadBattleFxFile();
            for (const auto& l_jF : m_jBattle3DStage.value(toms::field::g_pszFires, nlohmann::json::array()))
                if (const toms::fx::Effect* l_pE = m_spBattleFxFile ? m_spBattleFxFile->f_Find(l_jF.value(toms::field::g_pszFx, std::string("stage_fire"))) : nullptr) {
                    m_vStageFireFx.emplace_back();
                    m_vStageFireFx.back().f_Play(l_pE, (uint32_t)(m_vStageFireFx.size() * 7919));
                    for (int l_iK = 0; l_iK < 30; l_iK++) m_vStageFireFx.back().f_Update(0.1f);
                }
        }
        nlohmann::json l_jRow = l_jRows.empty() ? nlohmann::json::object() : l_jRows[0];
        for (const auto& l_jR : l_jRows)
            if (l_iFloor >= l_jR.value(toms::field::g_pszFrom, 1) && l_iFloor <= l_jR.value(toms::field::g_pszTo, 9999)) { l_jRow = l_jR; break; }
        // the battle's music, by key: a boss's tier (enemies.json "bossTier": mini / stage / final; the highest among the
        // monsters), else this floor's row, else battle.json "music" "normal"
        const nlohmann::json l_jMusic = m_jBattleJson.value(toms::field::g_pszMusic, nlohmann::json::object());
        std::string l_strMusic;
        int l_iTierRank = 0;
        for (const CombatState::Foe& l_oF : m_oCs.m_vFoes) {
            const auto l_itT = m_mapEnemyTpl.find(l_oF.m_oEnemy.m_strId);
            const std::string l_strTier = l_itT != m_mapEnemyTpl.end() ? l_itT->second.value(toms::field::g_pszBossTier, std::string()) : std::string();
            const int l_iRank = l_strTier == "final" ? 3 : l_strTier == "stage" ? 2 : l_strTier == "mini" ? 1 : 0;
            const std::string l_strKey = l_jMusic.value(toms::field::g_pszBoss, nlohmann::json::object()).value(l_strTier, std::string());
            if (l_iRank > l_iTierRank && !l_strKey.empty()) { l_iTierRank = l_iRank; l_strMusic = l_strKey; }
        }
        if (l_strMusic.empty()) l_strMusic = l_jRow.value(toms::field::g_pszMusic, l_jMusic.value(toms::field::g_pszNormal, std::string()));
        if (!l_strMusic.empty()) m_oAudio.f_PlayMusic(l_strMusic, l_jMusic.value(toms::field::g_pszVolume, 0.5f), l_jMusic.value(toms::field::g_pszFadeInMs, 400));
        const std::string l_strAnim = l_jRow.value(toms::field::g_pszAnim, std::string());
        if (l_strAnim.empty()) return;
        m_strBackdropAnim = l_strAnim;
        auto l_spA = m_upRes->f_Get<toms::res::AnimRes>(l_strAnim);
        if (!l_spA->f_Ok()) { std::fprintf(stderr, "[battle] %s: %s\n", l_strAnim.c_str(), l_spA->f_Error().c_str()); return; }
        m_spBackdrop = l_spA;
        m_oBackdrop.f_Play(l_spA->f_Find(l_jRow.value(toms::field::g_pszClip, std::string(toms::state::g_pszIdle))));
        const nlohmann::json l_jSize = l_jRow.value(toms::field::g_pszSize, nlohmann::json::array({1, 1}));
        m_fBackdropW = l_jSize[0].get<float>();
        m_fBackdropH = l_jSize[1].get<float>();
        f_LoadBattleFxFile();
        m_vBackdropFx.clear();
        if (m_spBattleFxFile)
            for (const auto& l_jFx : l_jRow.value(toms::field::g_pszFx, nlohmann::json::array()))
                if (const toms::fx::Effect* l_pE = m_spBattleFxFile->f_Find(l_jFx.get<std::string>())) {
                    m_vBackdropFx.emplace_back();
                    m_vBackdropFx.back().f_Play(l_pE, (uint32_t)m_vBackdropFx.size());
                    for (int l_iK = 0; l_iK < 60; l_iK++) m_vBackdropFx.back().f_Update(0.1f);   // already in the air when the battle opens
                }
    }
    if (m_oCs.m_bCellsOn) {   // the hero's picture eases toward its cell
        const int l_iCol = m_oCs.m_iHeroCell % m_oCs.m_iCellCols, l_iRow = m_oCs.m_iHeroCell / m_oCs.m_iCellCols;
        const float l_fNear = m_oCs.m_iCellRows > 1 ? 1.0f - (float)l_iRow / (float)(m_oCs.m_iCellRows - 1) : 0.0f;   // 1 in the row near the monster, 0 in the far one
        const glm::vec2 l_v2Want(((float)l_iCol - (float)(m_oCs.m_iCellCols - 1) * 0.5f) * m_oCellRules.m_fShiftX + l_fNear * m_oCellRules.m_fShiftNear, -l_fNear * m_oCellRules.m_fShiftY);
        m_v2HeroShift += (l_v2Want - m_v2HeroShift) * std::min(1.0f, (float)l_iDtMs * 0.015f);
    } else {   // a beat's dodge (docs/gameplay/27 §2.3): a quick step its way, then back
        m_v2HeroShift += (f_MomentHeroStep() - m_v2HeroShift) * std::min(1.0f, (float)l_iDtMs * 0.03f);
    }
    m_oBackdrop.f_Update(l_iDtMs);
    for (toms::fx::EffectInstance& l_oFx : m_vBackdropFx) l_oFx.f_Update(l_iDtMs / 1000.0f);
}

bool Game::f_DrawBattleBackdrop() {
    if (!m_pRen || !m_spBackdrop || !m_oBackdrop.f_Clip()) return false;
    const float l_fW = (float)m_pRen->f_Width(), l_fH = (float)m_pRen->f_Height();
    const float l_fScale = std::max(l_fW / m_fBackdropW, l_fH / m_fBackdropH);   // it covers the screen, any shape, cut at the sides or top and bottom
    const glm::mat3 l_mat3At = toms::anim::f_Placement(l_fW * 0.5f, l_fH * 0.5f, l_fScale);
    m_oBackdrop.f_Draw(m_pRen, m_spBackdrop->f_Atlases(), l_mat3At);
    if (m_spBattleFxFile)
        for (toms::fx::EffectInstance& l_oFx : m_vBackdropFx) l_oFx.f_Draw(m_pRen, m_spBattleFxFile->f_Atlases(), l_mat3At, nullptr);
    return true;
}

// ---- the battle's particles (Game::battleFx_) ----

void Game::f_LoadBattleFxFile() {
    if (!m_spBattleFxFile && !m_bBattleFxTried && m_upRes) {   // once: without the file the battle has no particles
        m_bBattleFxTried = true;
        auto l_spF = m_upRes->f_Get<toms::res::ParticleRes>(m_pszBattleFxFile);
        if (l_spF->f_Ok()) m_spBattleFxFile = l_spF;
        else std::fprintf(stderr, "[battle] %s: %s\n", m_pszBattleFxFile, l_spF->f_Error().c_str());
    }
}

const toms::WeaponFx* Game::f_BattleWeaponFx(bool l_bTop) const {
    const std::string l_strKey = f_WeaponKey();
    const int l_iLv = l_bTop ? std::numeric_limits<int>::max() : f_WeaponLevel(l_strKey);
    if (const toms::WeaponFx* l_pF = toms::f_WeaponFxEntry(f_WeaponPlayOf(l_strKey), l_iLv)) return l_pF;
    return toms::f_WeaponFxEntry(m_oWeaponPlay.f_Get("default"), l_iLv);   // a weapon without its own: the default's
}

// One-shot, at the player's weapon (a little ahead of the character, in its box) or a monster's middle.
void Game::f_PlayBattleFx(const std::string& l_strEffect, int l_iWho, int l_iDelayMs) {
    const glm::vec4 l_v4B = f_FighterBox(l_iWho);
    if (l_iWho < 0) { f_PlayBattleFxAt(l_strEffect, l_v4B.x + l_v4B.z * 0.731f, l_v4B.y + l_v4B.w * 0.493f, false, l_iDelayMs); return; }
    // a foe's: into its own emitters (CombatState::Foe::m_vFx), which go when it falls
    if (l_strEffect.empty() || l_iWho >= (int)m_oCs.m_vFoes.size()) return;
    f_LoadBattleFxFile();
    if (!m_spBattleFxFile) return;
    const toms::fx::Effect* l_pE = m_spBattleFxFile->f_Find(l_strEffect);
    if (!l_pE) { std::fprintf(stderr, "[battle] %s has no effect '%s'\n", m_pszBattleFxFile, l_strEffect.c_str()); return; }
    if (m_bBattle3DOn) f_AddBattle3DFlash(l_iWho, l_iDelayMs);   // on a 3D stage it lights the stage at the foe
    const float l_fX = l_v4B.x + l_v4B.z * 0.5f, l_fY = l_v4B.y + l_v4B.w * 0.5f;
    auto l_fnStart = [this, l_pE, l_iWho, l_fX, l_fY] {
        if (l_iWho >= (int)m_oCs.m_vFoes.size() || m_oCs.m_vFoes[(size_t)l_iWho].f_Down()) return;   // (fell before it started)
        toms::fx::EffectInstance l_oFx;
        l_oFx.f_SetTransform(toms::anim::f_Placement(l_fX, l_fY, 1.0f, 0.0f));
        l_oFx.f_SetGpuSimulation(m_pRen, f_ParticleGpuThreshold());
        l_oFx.f_Play(l_pE, ++m_uBattleFxSeed);
        m_oCs.m_vFoes[(size_t)l_iWho].m_vFx.push_back({l_pE->m_strName, std::move(l_oFx)});
    };
    if (l_iDelayMs > 0) m_oTimers.f_After(m_oBattleTimers, l_iDelayMs, l_fnStart);
    else l_fnStart();
}

// What a fallen foe started (CLAUDE.md "Battle effects belong to their monster"): each of its effects and sounds by
// battle.json "onFoeDeath" ("fxRules" / "soundRules": its name -> "stop" at once, "fade": no more particles and those out finish /
// the sound fades out, "keep": it plays to its end, no longer the foe's; "default" for the rest). Its power-up and
// charge stop: no more charge particles, no release, no knock-down.
void Game::f_FoeEffectsOnDeath(int l_iFoe) {
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    CombatState::Foe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    auto l_fnRule = [this](const char* l_pszKind, const std::string& l_strName) {
        const nlohmann::json l_jK = m_jOnFoeDeath.value(l_pszKind, nlohmann::json::object());
        return l_jK.value(l_strName, l_jK.value(toms::field::g_pszDefault, std::string("stop")));
    };
    for (CombatState::Foe::OwnedFx& l_oO : l_oF.m_vFx) {
        const std::string l_strRule = l_fnRule("fxRules", l_oO.m_strName);
        if (l_strRule == "stop") continue;   // goes with the list
        if (l_strRule == "fade") l_oO.m_oFx.f_Stop(false);
        BattleFx l_oB;   // no longer the foe's: the battle's, to its end
        l_oB.m_oFx = std::move(l_oO.m_oFx);
        m_vBattleFx.push_back(std::move(l_oB));
    }
    l_oF.m_vFx.clear();
    for (const CombatState::Foe::OwnedSound& l_oS : l_oF.m_vSounds) {
        const std::string l_strRule = l_fnRule("soundRules", l_oS.m_strKey);
        if (l_strRule == "stop") m_oAudio.f_StopOwned(l_oS.m_uId, 60);
        else if (l_strRule == "fade") m_oAudio.f_StopOwned(l_oS.m_uId, std::max(60, m_jOnFoeDeath.value(toms::field::g_pszFadeMs, 400)));
    }
    l_oF.m_vSounds.clear();
    l_oF.m_bPowered = false;
    l_oF.m_iPowerMs = 0;
}

void Game::f_PlayFoeSound(int l_iFoe, const std::string& l_strKey, float l_fPitch) {
    if (l_strKey.empty()) return;
    const uint32_t l_uId = m_oAudio.f_PlayOwned(l_strKey, l_fPitch);
    if (l_uId && l_iFoe >= 0 && l_iFoe < (int)m_oCs.m_vFoes.size()) m_oCs.m_vFoes[(size_t)l_iFoe].m_vSounds.push_back({l_uId, l_strKey});
}

void Game::f_PlayBattleFxAt(const std::string& l_strEffect, float l_fX, float l_fY, bool l_bOverUi, int l_iDelayMs, float l_fScale, float l_fRotationDeg) {
    if (l_strEffect.empty()) return;
    f_LoadBattleFxFile();
    if (!m_spBattleFxFile) return;
    const toms::fx::Effect* l_pE = m_spBattleFxFile->f_Find(l_strEffect);
    if (!l_pE) { std::fprintf(stderr, "[battle] %s has no effect '%s'\n", m_pszBattleFxFile, l_strEffect.c_str()); return; }
    if (m_bBattle3DOn && !l_bOverUi) {   // on a 3D stage an effect in the scene also lights it, at the fighter nearest to it
        int l_iNear = -1;
        float l_fBest = 1e30f;
        for (int l_iW = -1; l_iW < (int)m_oCs.m_vFoes.size(); l_iW++) {
            const glm::vec4 l_v4B = f_FighterBox(l_iW);
            const float l_fDx = l_fX - (l_v4B.x + l_v4B.z * 0.5f), l_fDy = l_fY - (l_v4B.y + l_v4B.w * 0.5f);
            if (l_fDx * l_fDx + l_fDy * l_fDy < l_fBest) { l_fBest = l_fDx * l_fDx + l_fDy * l_fDy; l_iNear = l_iW; }
        }
        f_AddBattle3DFlash(l_iNear, l_iDelayMs);
    }
    auto l_fnStart = [this, l_pE, l_fX, l_fY, l_bOverUi, l_fScale, l_fRotationDeg] {
        BattleFx l_oB;
        l_oB.m_bOverUi = l_bOverUi;
        l_oB.m_oFx.f_SetTransform(toms::anim::f_Placement(l_fX, l_fY, l_fScale, l_fRotationDeg));
        if (!l_bOverUi) l_oB.m_oFx.f_SetGpuSimulation(m_pRen, f_ParticleGpuThreshold());   // the top layer draws quads only
        l_oB.m_oFx.f_Play(l_pE, ++m_uBattleFxSeed);
        m_vBattleFx.push_back(std::move(l_oB));
    };
    if (l_iDelayMs > 0) m_oTimers.f_After(m_oBattleTimers, l_iDelayMs, l_fnStart);   // dies with the battle, as the damage numbers
    else l_fnStart();
}

void Game::f_LaunchBattleFx(const std::string& l_strEffect, glm::vec2 l_v2From, glm::vec2 l_v2To, int l_iFlightMs, const std::string& l_strImpact,
                            const std::string& l_strImpactSound) {
    f_LoadBattleFxFile();
    if (!m_spBattleFxFile) return;
    const toms::fx::Effect* l_pE = m_spBattleFxFile->f_Find(l_strEffect);
    if (!l_pE) { std::fprintf(stderr, "[battle] %s has no effect '%s'\n", m_pszBattleFxFile, l_strEffect.c_str()); return; }
    BattleFx l_oB;
    l_oB.m_bFlying = true;
    l_oB.m_v2From = l_v2From;
    l_oB.m_v2To = l_v2To;
    l_oB.m_iFlightMs = std::max(1, l_iFlightMs);
    l_oB.m_strImpact = l_strImpact;
    l_oB.m_strImpactSound = l_strImpactSound;
    const float l_fAngle = std::atan2(l_v2To.y - l_v2From.y, l_v2To.x - l_v2From.x) * 57.29578f;   // its trail points back along the flight
    l_oB.m_oFx.f_SetTransform(toms::anim::f_Placement(l_v2From.x, l_v2From.y, 1.0f, l_fAngle));
    l_oB.m_oFx.f_SetGpuSimulation(m_pRen, f_ParticleGpuThreshold());
    l_oB.m_oFx.f_Play(l_pE, ++m_uBattleFxSeed);
    m_vBattleFx.push_back(std::move(l_oB));
}

bool Game::f_FoeIsBig(int l_iFoe) const {
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return false;
    const EnemyInst& l_oE = m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy;
    if (l_oE.m_bBoss) return true;
    const auto l_itT = m_mapEnemyTpl.find(l_oE.m_strId);
    return l_itT != m_mapEnemyTpl.end() && l_itT->second.value(toms::field::g_pszBig, false);
}

// A monster's attack (docs/gameplay/20 §5): data/battle.json "feelFx" "foeAttack", by kind. A spell, and any attack of a big
// monster, flies at the hero; a heavy blow or a special guard's attack is "special"; the rest strike where the hero stands.
// reaches: false when the hero stood clear (the projectile flies on and fades; no impact).
void Game::f_FoeAttackFx(int l_iFoe, const toms::MoveDef& l_oMove, bool l_bReaches) {
    const nlohmann::json l_jAll = f_FeelFx().value(toms::field::g_pszFoeAttack, nlohmann::json::object());
    std::string l_strKind = toms::foe_attack::g_pszStrike;
    if (l_oMove.m_eKind == toms::MoveKind::Spell) l_strKind = toms::foe_attack::g_pszSpell;
    else if (l_oMove.m_eKind == toms::MoveKind::Heavy || !l_oMove.m_strGuardPlay.empty()) l_strKind = f_FoeIsBig(l_iFoe) ? toms::foe_attack::g_pszBigSpecial : toms::foe_attack::g_pszSpecial;
    else if (f_FoeIsBig(l_iFoe)) l_strKind = toms::foe_attack::g_pszBig;
    const nlohmann::json l_jK = l_jAll.value(l_strKind, nlohmann::json::object());
    // the hero's chest: a third down the box (the box reaches below the drawn feet, so its middle is at the hips)
    const glm::vec4 l_v4Hero = f_FighterBox(-1);
    const glm::vec2 l_v2Foe = f_FighterCentre(l_iFoe), l_v2Hero(l_v4Hero.x + l_v4Hero.z * 0.55f, l_v4Hero.y + l_v4Hero.w * 0.3f);
    std::uniform_real_distribution<float> l_oPitch(0.92f, 1.08f);
    if (!l_jK.value(toms::field::g_pszCast, std::string()).empty()) f_PlayBattleFx(l_jK.value(toms::field::g_pszCast, std::string()), l_iFoe);
    if (!l_jK.value(toms::field::g_pszSound, std::string()).empty()) f_PlayFoeSound(l_iFoe, l_jK.value(toms::field::g_pszSound, std::string()), l_oPitch(m_oShakeRng));
    const std::string l_strImpact = l_bReaches ? l_jK.value(toms::field::g_pszImpact, std::string()) : std::string();
    const std::string l_strImpactSound = l_bReaches ? l_jK.value(toms::field::g_pszImpactSound, std::string()) : std::string();
    const std::string l_strProjectile = l_jK.value(toms::field::g_pszProjectile, std::string());
    if (!l_strProjectile.empty()) {
        f_LaunchBattleFx(l_strProjectile, l_v2Foe, l_v2Hero, l_jAll.value(toms::field::g_pszFlightMs, 180), l_strImpact, l_strImpactSound);
        return;
    }
    const int l_iDelay = l_jAll.value(toms::field::g_pszImpactDelayMs, 150);   // as the lunge lands (the number shows at hit_number_delay_ms)
    if (!l_strImpact.empty()) f_PlayBattleFxAt(l_strImpact, l_v2Hero.x, l_v2Hero.y, false, l_iDelay, 1.0f, l_oPitch(m_oShakeRng) * 40.0f - 40.0f);
    if (!l_strImpactSound.empty()) {
        const float l_fPitch = l_oPitch(m_oShakeRng);
        m_oTimers.f_After(m_oBattleTimers, l_iDelay, [this, l_strImpactSound, l_fPitch] { m_oAudio.f_Play(l_strImpactSound, l_fPitch); });
    }
}

void Game::f_UpdateBattleFx(int l_iDtMs) {
    if (!(m_oCs.m_bActive || m_oCs.m_bWon || m_oCs.m_iResultPauseMs > 0)) { m_vBattleFx.clear(); return; }
    std::vector<std::pair<glm::vec2, std::pair<std::string, std::string>>> l_vLanded;   // (played after: a push_back moves the list)
    for (BattleFx& l_oB : m_vBattleFx) {
        if (!l_oB.m_bFlying) continue;
        l_oB.m_iAgeMs += l_iDtMs;
        const float l_fT = std::min(1.0f, (float)l_oB.m_iAgeMs / (float)l_oB.m_iFlightMs);
        glm::vec2 l_v2P = l_oB.m_v2From + (l_oB.m_v2To - l_oB.m_v2From) * l_fT;
        l_v2P.y -= std::sin(l_fT * 3.14159f) * 40.0f;   // a low arc
        const float l_fAngle = std::atan2(l_oB.m_v2To.y - l_oB.m_v2From.y, l_oB.m_v2To.x - l_oB.m_v2From.x) * 57.29578f;
        l_oB.m_oFx.f_SetTransform(toms::anim::f_Placement(l_v2P.x, l_v2P.y, 1.0f, l_fAngle));
        if (l_fT >= 1.0f) {
            l_oB.m_bFlying = false;
            l_oB.m_oFx.f_Stop(false);   // its trail fades where it is
            l_vLanded.push_back({l_oB.m_v2To, {l_oB.m_strImpact, l_oB.m_strImpactSound}});
        }
    }
    for (const auto& l_pairLanded : l_vLanded) {
        f_PlayBattleFxAt(l_pairLanded.second.first, l_pairLanded.first.x, l_pairLanded.first.y, false);
        if (!l_pairLanded.second.second.empty()) m_oAudio.f_Play(l_pairLanded.second.second);
    }
    for (BattleFx& l_oB : m_vBattleFx) l_oB.m_oFx.f_Update(l_iDtMs / 1000.0f);
    for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size(); l_nI++) {
        CombatState::Foe& l_oF = m_oCs.m_vFoes[l_nI];
        if (l_oF.f_Down()) { if (!l_oF.m_vFx.empty() || !l_oF.m_vSounds.empty()) f_FoeEffectsOnDeath((int)l_nI); continue; }
        // its effects follow it (the camera moves, a close-up, a step): new particles come from where it stands now
        const glm::vec4 l_v4Box = f_FighterBox((int)l_nI);
        for (CombatState::Foe::OwnedFx& l_oO : l_oF.m_vFx) {
            l_oO.m_oFx.f_SetTransform(toms::anim::f_Placement(l_v4Box.x + l_v4Box.z * 0.5f, l_v4Box.y + l_v4Box.w * 0.5f, 1.0f, 0.0f));
            l_oO.m_oFx.f_Update(l_iDtMs / 1000.0f);
        }
        l_oF.m_vFx.erase(std::remove_if(l_oF.m_vFx.begin(), l_oF.m_vFx.end(), [](const CombatState::Foe::OwnedFx& l_oO) { return l_oO.m_oFx.f_Finished(); }),
                         l_oF.m_vFx.end());
        l_oF.m_vSounds.erase(std::remove_if(l_oF.m_vSounds.begin(), l_oF.m_vSounds.end(),
                                            [this](const CombatState::Foe::OwnedSound& l_oS) { return !m_oAudio.f_OwnedPlaying(l_oS.m_uId); }),
                             l_oF.m_vSounds.end());
    }
    m_vBattleFx.erase(std::remove_if(m_vBattleFx.begin(), m_vBattleFx.end(), [](const BattleFx& l_oB) { return l_oB.m_oFx.f_Finished(); }),
                    m_vBattleFx.end());
}

// The marker came into a point's window (hit = false): a sound and a flash on the point, "tap now". A point hit: a
// burst on it. On the track's points as the UI laid them out (setComboPointsOnScreen).
void Game::f_ComboHint(int l_iPoint, bool l_bHit) {
    if (!l_bHit) m_oAudio.f_Play(toms::key::g_pszSfxComboReady);
    if (l_iPoint < 0 || l_iPoint >= (int)m_vComboPointsOnScreen.size()) return;
    const glm::vec2 l_v2P = m_vComboPointsOnScreen[(size_t)l_iPoint];
    f_PlayBattleFxAt(l_bHit ? "combo_point_hit" : "combo_ready", l_v2P.x, l_v2P.y, /*overUi=*/true);
}

// ---- the monsters on the battle screen (Game::foeRigs_) ----

std::string Game::f_MonsterSprite(int l_iFoe) const {
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return std::string();
    const EnemyInst& l_oE = m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy;
    return l_oE.m_bBoss ? std::string("boss_demonlord") : f_TypeSprite("monster", l_oE.m_strId);
}

toms::FighterLook Game::f_MonsterLook(int l_iFoe) const {
    // The look's (looks.json "render" / "character" / "model", following "base"), else the shared monster clips.
    toms::FighterLook l_oLook;
    l_oLook.m_strCharacter = m_pszMonsterBattleAnim;
    const std::string& l_strOwn = m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strLook;
    std::string l_strName = l_strOwn.empty() ? std::string("monster") : l_strOwn;
    bool l_bCharacter = false, l_bRender = false, l_bModel = false;
    for (int l_iStep = 0; l_iStep < 6 && !l_strName.empty(); l_iStep++) {
        auto l_itIt = m_oLooks.m_mapLooks.find(l_strName);
        if (l_itIt == m_oLooks.m_mapLooks.end()) break;
        const toms::Look& l_oL = l_itIt->second;
        if (!l_bCharacter && !l_oL.m_strCharacter.empty()) { l_oLook.m_strCharacter = l_oL.m_strCharacter; l_bCharacter = true; }
        if (!l_bRender && !l_oL.m_strRender.empty()) { l_oLook.m_strRender = l_oL.m_strRender; l_bRender = true; }
        if (!l_bModel && !l_oL.m_strModel.empty()) { l_oLook.m_strModel = l_oL.m_strModel; l_bModel = true; }
        l_strName = l_oL.m_strBase;
    }
    return l_oLook;
}

void Game::f_SetFoeRigState(int l_iFoe, const std::string& l_strState) {
    FoeRig& l_oFr = m_vFoeRigs[(size_t)l_iFoe];
    l_oFr.m_strState = l_strState;
    // the view, made again when the monster changed (transformInto): its sprite's longer side fills the box (a 2-wide
    // golem as wide as the box), as the picture it replaces
    const std::string l_strSprite = f_MonsterSprite(l_iFoe);
    if (!l_oFr.m_upView || l_oFr.m_strSprite != l_strSprite) {
        l_oFr.m_strSprite = l_strSprite;
        const toms::AtlasRegion* l_pR = m_oSpriteAtlas.f_Find(l_strSprite);
        const float l_fLonger = l_pR ? (float)std::max(std::max(l_pR->m_iOrigW, l_pR->m_iOrigH), 1) : 32.0f;
        l_oFr.m_upView = f_MakeFighterView(f_MonsterLook(l_iFoe),
                                  [this, l_strSprite](const toms::anim::Clip& l_oC) { return f_FitClipToCharacter(l_oC, l_strSprite); },
                                  l_fLonger, true);
    }
    l_oFr.m_strClip.clear();
    if (!l_oFr.m_upView) return;
    // the look's clip for this status (data/looks.json), the monster's own version of it first, else the shared one
    const std::string& l_strId = m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strId;
    const toms::LookState* l_pLs = m_oLooks.f_Find(m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strLook, l_strState);
    const std::string l_strClip = l_pLs && !l_pLs->m_strClip.empty() ? l_pLs->m_strClip : l_strState;
    // a look without the special attack's clips: "power" plays its "special", "charge" its idle
    const std::string l_strFallback = l_strState == toms::state::g_pszPower ? toms::state::g_pszSpecial : l_strState == toms::state::g_pszCharge ? toms::state::g_pszIdle : std::string();
    // A monster borrowing another's look (enemies.json "look": "astrowl" on the sanctum_warden) finds the look's own
    // clips ("idle_astrowl"): without that it played nothing and stood invisible.
    const std::string& l_strLook = m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strLook;
    auto l_fnPlay = [&](const std::string& l_strName) {
        return l_oFr.m_upView->f_Play(l_strName + "_" + l_strId, true) ||
               (!l_strLook.empty() && l_strLook != l_strId && l_oFr.m_upView->f_Play(l_strName + "_" + l_strLook, true)) ||
               l_oFr.m_upView->f_Play(l_strName, true);
    };
    if (l_fnPlay(l_strClip) || l_oFr.m_upView->f_Play(l_strState, true) || (!l_strFallback.empty() && l_fnPlay(l_strFallback)))
        l_oFr.m_strClip = l_oFr.m_upView->f_Clip();
    else
        l_oFr.m_upView->f_Stop();
}

void Game::f_UpdateMonsterRig(int l_iDtMs) {
    const bool l_bShown = m_oCs.m_bActive || m_oCs.m_bWon || m_oCs.m_iResultPauseMs > 0;
    if (!l_bShown) {
        for (FoeRig& l_oFr : m_vFoeRigs) {
            if (l_oFr.m_upView) l_oFr.m_upView->f_Stop();
            l_oFr.m_strState.clear(); l_oFr.m_strClip.clear(); l_oFr.m_strRequest.clear();
        }
        return;
    }
    if (m_vFoeRigs.size() != m_oCs.m_vFoes.size()) m_vFoeRigs.resize(m_oCs.m_vFoes.size());
    for (size_t l_nI = 0; l_nI < m_vFoeRigs.size(); l_nI++) {
        FoeRig& l_oFr = m_vFoeRigs[l_nI];
        const int l_iFoe = (int)l_nI;
        if (!l_oFr.m_strRequest.empty() && l_oFr.m_strState != toms::state::g_pszDie) {   // an attack, a hit or its fall: from the start
            const std::string l_strReq = l_oFr.m_strRequest;
            l_oFr.m_strRequest.clear();
            f_SetFoeRigState(l_iFoe, l_strReq);
        } else {
            l_oFr.m_strRequest.clear();
            // every status but idle plays to its end; then the fight decides: down or won = die (it stays gone), else idle
            const bool l_bOneShot = !l_oFr.m_strState.empty() && l_oFr.m_strState != toms::state::g_pszIdle && l_oFr.m_strState != toms::state::g_pszCharge;
            if (l_oFr.m_strState != toms::state::g_pszDie && !(l_bOneShot && l_oFr.m_upView && !l_oFr.m_upView->f_Finished())) {
                // a special attack powering up or charging holds "charge" (a hurt plays and comes back to it)
                const std::string l_strNext = m_oCs.m_bWon || m_oCs.m_vFoes[l_nI].f_Down() ? toms::state::g_pszDie : f_FoeCharging(l_iFoe) ? toms::state::g_pszCharge : toms::state::g_pszIdle;
                if (l_strNext != l_oFr.m_strState) f_SetFoeRigState(l_iFoe, l_strNext);
            }
        }
        if (l_oFr.m_upView) l_oFr.m_upView->f_Update(l_iDtMs);   // (its events: the battle's own timers place the numbers)
    }
}

// The owner's rule (docs/gameplay/07_GAMEPLAY_PLAN.md §4): an attack pauses both sides' clocks until it is over.
void Game::f_StartAttackPause() { m_oCs.m_iAttackPauseMs = std::max(m_oCs.m_iAttackPauseMs, m_iAttackPauseMs); }

// The number appears when the swing lands, not when the button is pressed: a safe timer owned by this battle.
void Game::f_PopDamage(int l_iDmg, int l_iWho, const std::string& l_strStyle) {
    m_oTimers.f_After(m_oBattleTimers, m_iHitNumberDelayMs, [this, l_iDmg, l_iWho, l_strStyle] {
        CombatState::Popup l_oP;
        l_oP.m_strText = l_iDmg > 0 ? std::to_string(l_iDmg) : m_oLocale.f_Tr(toms::text::g_pszBattlePopupGuard);
        l_oP.m_iWho = l_iWho;
        l_oP.m_strStyle = l_iDmg > 0 ? l_strStyle : toms::pop_style::g_pszGuard;
        l_oP.m_oRise = toms::Tween(0.0f, 1.0f, 900, toms::Ease::OutCubic);
        m_oCs.m_vPopups.push_back(l_oP);
        // the monster flinches as the number appears (a fallen one keeps falling)
        if (l_iWho >= 0 && l_iWho < (int)m_vFoeRigs.size() && l_iWho < (int)m_oCs.m_vFoes.size() && l_iDmg > 0 &&
            m_vFoeRigs[(size_t)l_iWho].m_strRequest != toms::state::g_pszDie && !m_oCs.m_vFoes[(size_t)l_iWho].f_Down())
            f_FoeLook(l_iWho, toms::state::g_pszHurt);
    });
}

// Shared win/lose resolution -- identical to the pre-Milestone-6 auto-combat's own win/lose
// handling (rewards, level-up, boss warp, respawn), just extracted so resolveAttackTap/
// battleTapSuper (win) and resolveEnemyClockFire (lose) can all reach it without duplicating it.
void Game::f_FinishCombatWin() {
    if (f_ArenaEndFight(true)) return;   // the weapon test arena: no rewards, the next fight follows
    f_ClimbFightOver(true);   // a climb's numbers (docs/gameplay/27 §3.1)
    m_oCs.m_bActive = false; m_oCs.m_bWon = true; m_oCs.m_bWinPending = false;
    f_BattleEvent(toms::battle_event::g_pszWin, -1, -1);
    m_oPl.m_iHp = m_oCs.m_iPlayerHP;
    // the grade (docs/gameplay/15 §3.6): the time, the HP lost, the perfects and the chain
    CombatState::Result& l_oRes = m_oCs.m_oResult;
    l_oRes = CombatState::Result{};
    l_oRes.m_bValid = true;
    l_oRes.m_fSeconds = m_oCs.m_iClockMs / 1000.0f;
    {
        toms::GradeInput l_oGi;
        l_oGi.m_fSeconds = l_oRes.m_fSeconds;
        l_oGi.m_fLostShare = (float)m_oCs.m_iDamageTaken / (float)std::max(1, f_EffectiveMaxHp());
        l_oGi.m_fPerfectRate = m_oCs.m_iAttacksDone > 0 ? (float)m_oCs.m_iPerfects / (float)m_oCs.m_iAttacksDone : 0.0f;
        l_oGi.m_iBestChain = m_oCs.m_iBestChain;
        l_oRes.m_strGrade = toms::f_BattleGrade(l_oGi, m_oGrade, &l_oRes.m_iScore);
    }
    const bool l_bGradeS = l_oRes.m_strGrade == "S";
    const std::string l_strWinSound = m_oFeel.f_Sound(toms::moment::g_pszWin);
    if (!l_strWinSound.empty()) m_oAudio.f_Play(l_strWinSound);
    int l_iGold = 0, l_iExp = 0;   // every monster of the battle pays
    for (const CombatState::Foe& l_oF : m_oCs.m_vFoes)
        if (!l_oF.m_bFled) { l_iGold += l_oF.m_oEnemy.m_iGold; l_iExp += l_oF.m_oEnemy.m_iExp; }
    l_oRes.m_iGold = (int)std::lround(l_iGold * (1.0f + f_AttrEffect("goldGain") / 100.0f) * (l_bGradeS ? 1.0f + m_oGrade.m_fSGold : 1.0f));   // LUK, an S
    l_oRes.m_iExp = l_iExp;
    m_oPl.m_iGold += l_oRes.m_iGold;
    f_GainExp(l_iExp);   // level-ups by data/stats.json
    // Monster cards (docs/gameplay/07_GAMEPLAY_PLAN.md §3): each win is counted, and each card may drop (enemies.json "card").
    for (const CombatState::Foe& l_oF : m_oCs.m_vFoes) {
        auto l_itT = m_mapEnemyTpl.find(l_oF.m_oEnemy.m_strId);
        if (l_itT == m_mapEnemyTpl.end() || l_oF.m_bFled) continue;
        float l_fRoll = std::uniform_real_distribution<float>(0.0f, 1.0f)(m_oCardRng);
        if (l_bGradeS) l_fRoll *= 1.0f - m_oGrade.m_fSCard;   // an S: a likelier card
        if (toms::f_RecordCardWin(m_oMeta.m_mapCards, l_oF.m_oEnemy.m_strId, toms::f_CardChanceFromJson(l_itT->second), l_fRoll)) {
            const int l_iN = m_oMeta.m_mapCards[l_oF.m_oEnemy.m_strId].m_iCopies;   // (the result screen says it; no notice over it)
            if (l_oRes.m_strCard.empty())
                l_oRes.m_strCard = l_iN == 1 ? f_TrParam(m_oLocale.f_Tr(toms::text::g_pszCardsNew), toms::field::g_pszName, l_oF.m_oEnemy.m_strName)
                                  : f_TrParam(f_TrParam(m_oLocale.f_Tr(toms::text::g_pszCardsMore), toms::field::g_pszName, l_oF.m_oEnemy.m_strName), toms::field::g_pszN, std::to_string(l_iN));
            m_bNewsCards = true;
        }
    }
    // remove the lead's entity from the stage -- only when it stands on the map (a test scenario's enemy does not: x, y -1;
    // its party never does)
    const EnemyInst& l_oLead = m_oCs.f_Lead().m_oEnemy;
    const bool l_bOnMap = l_oLead.m_iY >= 0 && l_oLead.m_iY < (int)m_oSt.m_vTiles.size() && l_oLead.m_iX >= 0 && l_oLead.m_iX < (int)m_oSt.m_vTiles[l_oLead.m_iY].size();
    if (l_bOnMap) {
        const bool l_bWasGuard = !f_StairGuard().empty();
        for (auto& l_oE : m_oSt.m_vEntities) if (l_oE.m_iX==l_oLead.m_iX && l_oE.m_iY==l_oLead.m_iY && l_oE.m_strId==l_oLead.m_strMapId) { l_oE.m_bConsumed=true; f_FireLinkedEvents(l_oE); }
        if (l_bWasGuard && f_StairGuard().empty())   // the floor's boss beaten: its stair up opens (f_StairGuard)
            m_vNotifications.push_back({f_TrParam(m_oLocale.f_Tr(toms::text::g_pszStairsGuardBeaten), toms::field::g_pszName, l_oLead.m_strName), 4000});
        m_oSt.m_vTiles[l_oLead.m_iY][l_oLead.m_iX] = '.';
        // Milestone 7: persist the clear so it survives a reload of this floor (stairs or the Stage
        // Select hub) -- see entityStatus_'s declaration in game.h.
        toms::f_SetEntityStatus(m_mapEntityStatus, f_StatusKeyAt(l_oLead.m_iX, l_oLead.m_iY), toms::EntityStatus::Defeated);
    }
    {   // the monsters beaten give the weapon EXP (docs/gameplay/17 §19): enough makes it READY for its next level, and the
        // smith raises it (docs/gameplay/30); EXP past that need is thrown away (weapon_upgrade.json "keepExtraExp")
        const std::string l_strKey = f_WeaponKey();
        const bool l_bWasReady = f_WeaponReady(l_strKey);
        int l_iWeaponGain = 0;
        for (const CombatState::Foe& l_oF : m_oCs.m_vFoes) if (!l_oF.m_bFled) l_iWeaponGain += l_oF.m_oEnemy.m_iWeaponExp;
        f_AddWeaponExp(l_strKey, l_iWeaponGain);
        l_oRes.m_iWeaponExpGained = l_iWeaponGain;
        const int l_iLv = f_WeaponLevel(l_strKey);
        l_oRes.m_strWeapon = l_strKey; l_oRes.m_iLvBefore = l_iLv; l_oRes.m_iLvAfter = l_iLv; l_oRes.m_iWeaponExp = m_mapWeaponExp[l_strKey];   // (the result shows it)
        l_oRes.m_bReady = !l_bWasReady && f_WeaponReady(l_strKey);
    }
    // Drops (docs/gameplay/30 §2): each monster's "drops" (enemies.json), each item with its chance; into the bag
    for (const CombatState::Foe& l_oF : m_oCs.m_vFoes) {
        auto l_itT = m_mapEnemyTpl.find(l_oF.m_oEnemy.m_strId);
        if (l_itT == m_mapEnemyTpl.end() || l_oF.m_bFled || !l_itT->second.contains(toms::field::g_pszDrops)) continue;
        const std::vector<toms::DropEntry> l_vD = toms::f_DropsFromJson(l_itT->second[toms::field::g_pszDrops], toms::field::g_pszItem, toms::field::g_pszChance);
        for (const std::string& l_strItem : toms::f_RollDrops(l_vD, [&] { return std::uniform_real_distribution<float>(0.0f, 1.0f)(m_oDropRng); })) {
            if (!f_ItemDef(l_strItem)) continue;
            m_oPl.m_vInv.push_back(l_strItem);
            l_oRes.m_vDrops.push_back(l_strItem);
        }
    }
    bool l_bBoss = false;
    for (const CombatState::Foe& l_oF : m_oCs.m_vFoes) {
        if (l_oF.m_bFled) continue;
        toms::f_GlobalEventBus().f_Publish(toms::EnemyDefeated{l_oF.m_oEnemy.m_strId, m_strCurStage});
        l_bBoss = l_bBoss || l_oF.m_oEnemy.m_bBoss;
    }
    if (l_bBoss) { m_oCs.m_strLog = m_oLocale.f_Tr(toms::text::g_pszBattleBossWin); f_LoadStage("stage_11"); }
    // a guard of a boss's sequence beaten: no result screen; its pay as a notice, and on to the next fight (game.cpp)
    if (m_oGauntlet.m_bOn && m_oGauntlet.m_iStep + 1 < (int)m_oGauntlet.m_vSteps.size()) {
        m_oGauntlet.m_bAdvance = true;
        m_vNotifications.push_back({f_TrParam(f_TrParam(m_oLocale.f_Tr(toms::text::g_pszBattleGauntletReward), toms::field::g_pszGold, std::to_string(l_oRes.m_iGold)),
                                              "exp", std::to_string(l_oRes.m_iExp)), 2500});
    }
    f_MarkProgressDirty();   // gold/exp/level/entity-status all changed: autosave will flush it
}

void Game::f_FinishCombatLose() {
    if (f_ArenaEndFight(false)) return;   // the weapon test arena: no death counted, no respawn
    f_EndGauntlet();   // a boss sequence lost: the boss stays; the next try starts from its first guard
    m_oCs.m_bActive = false; m_oCs.m_bWon = false;
    f_BattleEvent(toms::battle_event::g_pszLose, -1, -1);
    // M7 (first slice): noteDeath() existed since S3 (schemaVersion 3's deathsTotal/deathsNonBoss)
    // but nothing ever actually called it -- a real, pre-existing gap found while scoping this
    // slice, since e_13's condition depends entirely on this counter being real.
    bool l_bBoss = false;
    for (const CombatState::Foe& l_oF : m_oCs.m_vFoes) {
        l_bBoss = l_bBoss || l_oF.m_oEnemy.m_bBoss;
        toms::f_RecordCardLoss(m_oMeta.m_mapCards, l_oF.m_oEnemy.m_strId);   // each monster's card record counts it
    }
    m_oRun.f_NoteDeath(l_bBoss);
    // docs/story/STORY_DATA_SCHEMA.md §7.3's wipe row: only e_10 (cycleIndex>=9 -- reachable now
    // that M8's rebirth actually increments it) and e_13 (12 non-boss deaths) are ever checked on a
    // plain wipe -- never the full 15-ending resolver (see checkNamedEndings's own comment for why:
    // the guaranteed fallback ending would otherwise wrongly end the run on literally every death).
    GameConditionContext l_oEndingCtx(m_oPl, m_oMeta, m_mapMissionTrackers, m_oRun, m_oEquipped);
    const toms::EndingDefinition* l_pEnding = toms::f_CheckNamedEndings(m_oEndingsTable, {toms::field::g_pszE10, toms::field::g_pszE13}, l_oEndingCtx);
    if (l_pEnding) {
        f_TriggerEnding(l_pEnding->m_strId);
        return;   // the run is over -- no respawn, no "you fell" pause
    }
    f_ClimbFightOver(false);
    if (m_oClimb.m_bOn) { f_ClimbDied(); return; }   // a climb: its tally, then continue or the main screen (docs/gameplay/27 §3.1)
    m_oCs.m_iResultPauseMs = 300;   // keep the "you fell" message on screen briefly (see CombatState)
    m_oPl.m_iHp = f_EffectiveMaxHp()/2; // respawn at stage start
    f_LoadStage(m_strCurStage); // reset monsters/items
    f_MarkProgressDirty();
}

// Attack bar tapped: apply damage to the enemy from wherever its auto-moving marker currently is
// (docs/design/FIGHT_SCENE_DESIGN.md §4's power_mult curve, with the equipped weapon's maxMult and
// Berserker's Red-zone-deals-0 rule per docs/design/MAIN_BATTLE_SCENE_DESIGN.md §4.2). A kill ends the fight
// immediately -- there's no "the enemy still gets to retaliate this round" any more, since the
// enemy's own clock is what decides when it attacks, independent of this tap.
void Game::f_ResolveAttackTap() {
    toms::PowerBarParams l_oBar = f_AttackBarParams();   // DEX widens its hit zone
    float l_fPos = m_oCs.m_oAtkBar.m_fPos;
    // S7 (equipment actives): an armed "guaranteed_crit_next_attack" bypasses the real marker
    // position entirely -- it's a scripted perfect release, not a well-timed one, so it also
    // bypasses the Berserker red-zone-zeroes-attacks rule below (a badly timed tap couldn't
    // otherwise ever be "guaranteed").
    bool l_bActiveCrit = m_oCs.m_bNextAttackGuaranteedCrit;
    float l_fPower = l_bActiveCrit ? 100.0f : toms::f_PowerFromPosition(l_oBar, l_fPos);
    float l_fMaxMult = toms::f_EffectiveMaxMult(m_oEquipped, m_mapEquipmentDefs);
    const int l_iEffAtk = f_EffectiveAtk();   // equipment, skills (half after a rebirth), STR
    CombatState::Foe& l_oFoe = m_oCs.m_vFoes[(size_t)m_oCs.m_iTarget];
    int l_iBaseHit = std::max(1, l_iEffAtk - (int)std::lround(l_oFoe.m_oEnemy.m_iDef * l_oFoe.m_fDefMul));
    int l_iDmg = (int)std::lround(toms::f_ComputeAttackDamage(l_iBaseHit, l_fPower, l_fMaxMult) * l_oFoe.m_fStaggerDamage);
    if (!l_bActiveCrit && toms::f_ZoneFromPosition(l_oBar, l_fPos) == toms::PowerZone::Red && toms::f_TalentZerosRedZoneAttacks(m_oEquipped.m_strTalentId))
        l_iDmg = 0;   // Berserker: a high ceiling, but Red-zone releases deal nothing
    if (l_bActiveCrit) {
        l_iDmg = (int)std::lround(l_iDmg * m_oCs.m_fNextAttackCritDamageMult);
        m_oCs.m_bNextAttackGuaranteedCrit = false;
        m_oCs.m_fNextAttackCritDamageMult = 1.0f;
    }

    f_BattleEvent(toms::battle_event::g_pszHit, -1, m_oCs.m_iTarget, l_iDmg);
    f_DamageFoe(m_oCs.m_iTarget, l_iDmg);
    m_iLastAttackDamage = l_iDmg;   // the battle rig shows attack or miss
    if (l_iDmg > 0) m_oCs.m_iSuperCharge = std::min(m_oRun.f_SuperMax(), m_oCs.m_iSuperCharge + 1);   // M8: superMax is per-run, halved by rebirth()
    f_PlayerLook(toms::state::g_pszAttack);
    f_StartAttackPause();
    f_PopDamage(l_iDmg, m_oCs.m_iTarget, toms::pop_style::g_pszHit);
    f_AfterPlayerHit(f_TrParam(m_oLocale.f_Tr(toms::text::g_pszBattleHit), toms::field::g_pszDmg, std::to_string(l_iDmg)), f_TrParam(m_oLocale.f_Tr(toms::text::g_pszBattleCritWin), toms::field::g_pszDmg, std::to_string(l_iDmg)));
}

// After the player's hit on the target: it may have fallen. The last one standing falling wins the battle (winLog);
// another falling moves the target on (the log says who fell); else the hit's own log.
bool Game::f_AfterPlayerHit(const std::string& l_strHitLog, const std::string& l_strWinLog) {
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
    m_oCs.m_strLog = f_TrParam(m_oLocale.f_Tr(toms::text::g_pszBattleFoeDown), toms::field::g_pszName, l_strName);
    return false;
}

// Defense bar tapped: doesn't apply any damage itself -- it just banks whatever power the
// auto-moving marker currently reads as a shield (mitigation curve, Perfect Guard, and Guardian's
// flat mitigation floor per docs/design/MAIN_BATTLE_SCENE_DESIGN.md §4.2 are all applied later, in
// resolveEnemyClockFire(), when that shield is actually spent). A second tap before the enemy's
// clock fires simply overwrites the banked value -- most recent tap wins, no stacking.
void Game::f_ResolveDefenseTap() {
    toms::PowerBarParams l_oBar = toms::f_EffectiveDefenseBar(m_oEquipped, m_mapEquipmentDefs);
    float l_fPower = toms::f_PowerFromPosition(l_oBar, m_oCs.m_oDefBar.m_fPos);
    m_oCs.m_bShieldBanked = true;
    m_oCs.m_fShieldPower = l_fPower;
    m_oCs.m_strLog = f_TrParam(m_oLocale.f_Tr(toms::text::g_pszBattleShieldLog), toms::field::g_pszPct, std::to_string((int)std::lround(l_fPower)));
}

// The enemy's own real-time clock fired (see update()): spend whatever shield is currently
// banked (if any) and apply the resulting damage to the player -- an un-shielded hit resolves at
// power=0, i.e. full damage, identical to whiffing the old press-and-hold Defense Bar entirely.
void Game::f_ResolveEnemyClockFire(int l_iFoe) {
    CombatState::Foe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    const bool l_bPoweredHit = l_oF.m_bPowered && l_oF.m_iVolleyHit == 0;
    if (l_bPoweredHit) f_UnleashFoePower(l_iFoe);   // a powered-up hit: it goes off with its shout
    const toms::MoveDef& l_oM = m_oMoves.f_Get(l_oF.m_strMove);   // its move, shown as its intent (docs/gameplay/13 §6.1, 6.2)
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
        if (const toms::SpecialMove* l_pD = m_oSpecialMoves.f_Find(l_oM.m_strGuardPlay)) { f_StartSkill(*l_pD, l_iFoe); return; }
    const bool l_bVolley = !l_oM.m_vGapsMs.empty() && l_oM.m_iHits > 1;   // its hits one by one, each with its "!" (16 §4.1)
    if (l_oF.m_iVolleyHit == 0) l_oF.m_iAttacks++;
    auto l_fnAfterMove = [this, l_iFoe] {   // the next move, then its "attacks" events
        if (!m_oCs.m_bActive) return;
        f_ChooseFoeMove(l_iFoe);
        toms::EventCheck l_oC;
        l_oC.m_strOn = "attacks";
        l_oC.m_iAttacks = m_oCs.m_vFoes[(size_t)l_iFoe].m_iAttacks;
        f_RunFoeEvents(l_iFoe, l_oC);
    };
    if (l_bClear) {   // it strikes where the hero is not
        f_BattleEvent(toms::battle_event::g_pszDodge, -1, l_iFoe, 0, l_oF.m_strMove);
        f_FoeLook(l_iFoe, toms::state::g_pszAttack);
        f_FoeAttackFx(l_iFoe, l_oM, false);
        f_PopWord(m_oLocale.f_Tr(toms::text::g_pszBattleWordDodge), -1, toms::pop_style::g_pszParry);
        m_oCs.m_iGuardAtMs = -1;
        f_StartAttackPause();
        l_fnAfterMove();
        return;
    }
    if (l_oM.m_eKind == toms::MoveKind::Guard) {   // its guard is over: no attack
        f_BattleEvent(toms::battle_event::g_pszGuardEnd, l_iFoe, -1);
        l_fnAfterMove();
        return;
    }
    const int l_iEffDef = f_EffectiveDef();   // equipment, skills (half after a rebirth), attributes
    const int l_iAtk = (int)std::lround(l_oF.m_oEnemy.m_iAtk * l_oF.m_fAtkMul * l_oM.m_fDamage);
    int l_iIncoming = std::max(1, l_iAtk - l_iEffDef);
    float l_fFloorMitigation = toms::f_TalentDefenseMitigationFloor(m_oEquipped.m_strTalentId);
    float l_fPower = m_oCs.m_bShieldBanked ? m_oCs.m_fShieldPower : 0.0f;
    bool l_bGuarded = m_oCs.m_bShieldBanked;
    bool l_bParried = l_bGuarded && l_fPower >= (float)m_oBreakSettings.m_iParryPower;
    m_oCs.m_bShieldBanked = false; m_oCs.m_fShieldPower = 0.0f;
    if (m_oCs.m_iMomentOutcome >= 0) {   // its beat's answer (docs/gameplay/27 §2.3): blocked, parried, or not
        l_bGuarded = m_oCs.m_iMomentOutcome == 1 || m_oCs.m_iMomentOutcome == 2;
        l_bParried = m_oCs.m_iMomentOutcome == 2;
        l_fPower = l_bParried ? 100.0f : l_bGuarded ? m_oGuard.m_fBlockPower : 0.0f;
        m_oCs.m_iGuardAtMs = -1;
    } else if (m_oGuard.m_strMode == toms::guard_mode::g_pszTiming || m_oGuard.m_strMode == toms::guard_mode::g_pszWarn) {   // one button: just before the hit (15 §3.2), or while its "!" shows (16 §4.2)
        const int l_iSince = m_oCs.m_iGuardAtMs < 0 ? -1 : m_oCs.m_iClockMs - m_oCs.m_iGuardAtMs;
        const toms::GuardTiming l_eGt = m_oGuard.m_strMode == toms::guard_mode::g_pszWarn ? toms::f_GuardWarn(l_iSince, f_MoveWarnMs(l_oM), m_oGuard)
                                                           : toms::f_GuardTiming(l_iSince, m_oGuard);
        m_oCs.m_iGuardAtMs = -1;   // a press answers one move
        l_bGuarded = l_eGt == toms::GuardTiming::Parry || l_eGt == toms::GuardTiming::Block;
        l_bParried = l_eGt == toms::GuardTiming::Parry;
        l_fPower = l_bParried ? 100.0f : l_eGt == toms::GuardTiming::Block ? m_oGuard.m_fBlockPower : 0.0f;
        if (l_bParried) { f_PopWord(m_oLocale.f_Tr(toms::text::g_pszBattleWordParry), -1, toms::pop_style::g_pszParry); f_FeelMoment(toms::moment::g_pszParry); }
        else if (l_eGt == toms::GuardTiming::Block) { f_PopWord(m_oLocale.f_Tr(toms::text::g_pszBattleWordBlock), -1, toms::pop_style::g_pszBlock); f_FeelMoment(toms::moment::g_pszBlock); }
        else if (l_eGt == toms::GuardTiming::Early) f_PopWord(m_oLocale.f_Tr(toms::text::g_pszBattleWordEarly), -1, toms::pop_style::g_pszEarly);
    }
    if (l_oM.m_eKind == toms::MoveKind::Heavy && l_bGuarded && l_bParried) {
        // a perfect guard parries a heavy blow: no damage, it staggers and takes more (13 §6.2)
        f_BattleEvent(toms::battle_event::g_pszParry, -1, l_iFoe, (int)std::lround(l_fPower));
        f_FoeAttackFx(l_iFoe, l_oM, true);   // the blow lands on the guard
        f_PlayerLook(toms::state::g_pszParry);
        if (m_oGuard.m_strMode == toms::guard_mode::g_pszBar) f_FeelMoment(toms::moment::g_pszParry);
        l_oF.m_iVolleyHit = 0;
        f_StartAttackPause();
        f_PopDamage(0, -1, toms::pop_style::g_pszGuard);
        f_StunFoe(l_iFoe, m_oBreakSettings.m_iParryMs, m_oBreakSettings.m_fParryDamage, false);
        if (toms::f_AddBreak(m_oCs.m_vFoes[(size_t)l_iFoe].m_fBreakGauge, (float)m_oBreakSettings.m_iParryBreak, f_FoeBreakPoints(l_iFoe)))
            f_StunFoe(l_iFoe, m_oBreakSettings.m_iBrokenMs, m_oBreakSettings.m_fBrokenDamage, true);
        m_oCs.m_strLog = f_TrParam(m_oLocale.f_Tr(toms::text::g_pszBattleParry), toms::field::g_pszName, l_oF.m_oEnemy.m_strName);
        l_fnAfterMove();
        return;
    }
    if (l_oM.m_eKind == toms::MoveKind::Spell) l_fPower *= 0.5f;   // a guard only halves a spell
    int l_iDmg = 0;
    const int l_iHits = l_bVolley ? 1 : l_oM.m_eKind == toms::MoveKind::Jabs ? l_oM.m_iHits : 1;
    for (int l_iK = 0; l_iK < l_iHits; l_iK++) l_iDmg += toms::f_ComputeDefenseDamage(l_iIncoming, l_fPower, l_fFloorMitigation);
    if (m_oCs.m_fMomentDamage < 1.0f) l_iDmg = (int)std::lround((float)l_iDmg * std::max(0.0f, m_oCs.m_fMomentDamage));   // a beat's waves: those not dodged
    if (l_oF.m_fGuardShare >= 0.0f) {   // the special guard play's result: what was done takes that much off (16 §4.3)
        l_iDmg = (int)std::lround((float)l_iDmg * (1.0f - std::clamp(l_oF.m_fGuardShare, 0.0f, 1.0f)));
        l_bGuarded = l_oF.m_fGuardShare > 0.0f;
        if (l_oF.m_fGuardShare >= 1.0f) {
            f_PopWord(m_oLocale.f_Tr(toms::text::g_pszBattleWordParry), -1, toms::pop_style::g_pszParry);
            f_StunFoe(l_iFoe, m_oBreakSettings.m_iParryMs, m_oBreakSettings.m_fParryDamage, false);
        }
        l_oF.m_fGuardShare = -1.0f;
    }
    if (l_oM.m_eKind == toms::MoveKind::Jabs) f_InterruptCombo(l_iFoe);

    const float l_fHpBefore = f_PlayerHpPct();
    m_oCs.m_iPlayerHP -= l_iDmg;
    if (f_TutorialStepNow()) m_oCs.m_iPlayerHP = std::max(1, m_oCs.m_iPlayerHP);   // nobody falls in the tutorial
    m_oCs.m_iDamageTaken += l_iDmg;
    if (l_iDmg > 0) f_FeelMoment(l_oM.m_eKind == toms::MoveKind::Heavy || l_oM.m_eKind == toms::MoveKind::Spell ? toms::moment::g_pszHeavyHurt : toms::moment::g_pszHurt);
    f_BattleEvent(toms::battle_event::g_pszHit, l_iFoe, -1, l_iDmg, l_oF.m_strMove + (l_bGuarded ? " guarded " + std::to_string((int)std::lround(l_fPower)) : std::string()));
    f_FoeLook(l_iFoe, toms::state::g_pszAttack);   // its sound; the lunge lands as the number appears
    f_FoeAttackFx(l_iFoe, l_oM, true);   // its strike, or what it throws (docs/gameplay/20 §5)
    f_StartAttackPause();
    f_PopDamage(l_iDmg, -1, toms::pop_style::g_pszHurt);
    if (l_bPoweredHit && l_iDmg > 0 && m_oCs.m_iPlayerHP > 0) f_KnockDownHero();   // the special attack's big hurt

    if (m_oCs.m_iPlayerHP <= 0 && m_oCs.m_bSurvivalArmed) {
        // a_sanctuary_echo: once per battle, a lethal hit leaves 1 HP instead of ending the fight.
        m_oCs.m_bSurvivalArmed = false;
        m_oCs.m_iPlayerHP = 1;
        m_oCs.m_strLog = m_oLocale.f_Tr(toms::text::g_pszBattleSanctuarySurvive);
    } else if (m_oCs.m_iPlayerHP <= 0) {
        m_oCs.m_strLog = m_oLocale.f_Tr(toms::text::g_pszBattlePlayerDown);
        f_BattleEvent(toms::battle_event::g_pszDown, -1, -1);
        f_StartLoseMoment();
    } else if (!f_AttackRunning() || l_oM.m_eKind != toms::MoveKind::Jabs) {
        m_oCs.m_strLog = l_iDmg == 0 ? m_oLocale.f_Tr(toms::text::g_pszBattlePerfectGuard) : f_TrParam(m_oLocale.f_Tr(toms::text::g_pszBattleGuardHit), toms::field::g_pszDmg, std::to_string(l_iDmg));
    }
    if (!m_oCs.m_bActive || m_oCs.m_bLosePending) return;
    if (l_bVolley && l_oF.m_iVolleyHit + 1 < l_oM.m_iHits) {   // more hits to come: the next after its gap (its "!" before it)
        l_oF.m_iVolleyHit++;
        l_oF.m_iVolleyMs = l_oM.f_GapBefore(l_oF.m_iVolleyHit);
    } else {
        l_oF.m_iVolleyHit = 0;
    }
    {
        toms::EventCheck l_oC;   // every monster hears the player's HP fall
        l_oC.m_strOn = "playerHpBelow";
        l_oC.m_fHpPctBefore = l_fHpBefore;
        l_oC.m_fHpPctAfter = f_PlayerHpPct();
        for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size() && m_oCs.m_bActive; l_nI++)
            if (!m_oCs.m_vFoes[l_nI].f_Down()) f_RunFoeEvents((int)l_nI, l_oC);
    }
    if (m_oCs.m_bActive && m_oCs.m_vFoes[(size_t)l_iFoe].m_iVolleyHit == 0) l_fnAfterMove();   // its whole move is done
}

// Battle v3 (docs/gameplay/07 phase 1): the first tap starts the combo with the charge built so far; the next taps hit the
// points. The combo's end (all hit, the sweeps run out, or two misses) resolves the attack.
void Game::f_BattleTapAttack() {
    if (f_CellIntroOn() || f_HeroDown()) return;   // (knocked down: nothing until he is up)
    if (!m_oCs.m_bActive || m_oCs.m_bWinPending || (m_oCs.m_ePace == toms::Pace::Cooldown && m_oCs.m_oAtkBar.m_bCooling)) return;
    if (f_BattlePlayType() != toms::PlayType::eTRACK) return;   // the weapon's own play: by touch (battlePointer)
    if (!m_oCs.m_oCombo.f_Running()) {
        if (m_oCs.m_ePace == toms::Pace::Stamina) {   // the stamina pace: starting an attack costs it (docs/gameplay/13 §6.3)
            if (m_oCs.m_fStamina < (float)m_oPaceSettings.m_iAttackCost) {
                m_oCs.m_strLog = m_oLocale.f_Tr(toms::text::g_pszBattleNoStamina);
                m_oAudio.f_Play(toms::key::g_pszSfxDeny);
                return;
            }
            m_oCs.m_fStamina -= (float)m_oPaceSettings.m_iAttackCost;
        }
        const std::string l_strKey = f_WeaponKey();
        m_oCs.m_oCombo.f_Start(toms::f_ComboSettings(f_WeaponPlayOf(l_strKey), f_WeaponLevel(l_strKey)), f_ComboCharge());
        m_oCs.m_strLog = m_oLocale.f_Tr(toms::text::g_pszBattleComboGo);
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        return;
    }
    const std::vector<bool> l_vBefore = m_oCs.m_oCombo.f_PointsHit();
    switch (m_oCs.m_oCombo.f_Tap()) {
    case toms::ComboPlay::Tap::Hit:
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        for (size_t l_nI = 0; l_nI < l_vBefore.size() && l_nI < m_oCs.m_oCombo.f_PointsHit().size(); l_nI++)
            if (!l_vBefore[l_nI] && m_oCs.m_oCombo.f_PointsHit()[l_nI]) f_ComboHint((int)l_nI, /*hit=*/true);
        break;
    case toms::ComboPlay::Tap::Miss: m_oAudio.f_Play(toms::key::g_pszSfxDeny); break;
    case toms::ComboPlay::Tap::Ignored: break;
    }
    if (m_oCs.m_oCombo.f_Done()) f_ResolveCombo();
}

void Game::f_ResolveCombo(const toms::ComboResult* l_pPlayed) {
    const toms::ComboResult l_oR = l_pPlayed ? *l_pPlayed : m_oCs.m_oCombo.f_Result();
    m_oCs.m_oCombo = toms::ComboPlay{};
    m_oCs.m_iChargeMs = 0;
    const bool l_bActiveCrit = m_oCs.m_bNextAttackGuaranteedCrit;   // a scripted perfect release: every point counts
    const float l_fPower = l_bActiveCrit ? 100.0f : l_oR.f_Power();
    const float l_fMaxMult = toms::f_EffectiveMaxMult(m_oEquipped, m_mapEquipmentDefs);
    const int l_iT = m_oCs.m_iTarget;   // the player's attacks go to the target
    const CombatState::Foe& l_oFoe = m_oCs.m_vFoes[(size_t)l_iT];
    const toms::MoveDef& l_oFm = m_oMoves.f_Get(l_oFoe.m_strMove);
    const int l_iBaseHit = std::max(1, f_EffectiveAtk() - (int)std::lround(l_oFoe.m_oEnemy.m_iDef * l_oFoe.m_fDefMul));
    int l_iDmg = toms::f_ComputeAttackDamage(l_iBaseHit, l_fPower, l_fMaxMult);
    l_iDmg = (int)std::lround(l_iDmg * (1.0f + f_WeaponPlayOf(f_WeaponKey()).m_fChargeDamage * l_oR.m_fCharge));   // the charge
    // the result by points matched (weapon_play.json "results", docs/gameplay/13 §4.2): the weapon's, else the default's
    const toms::WeaponPlay& l_oWp = f_WeaponPlayOf(f_WeaponKey());
    // (a scripted perfect release counts every point)
    const toms::WeaponResult* l_pRes = toms::f_WeaponResultFor(l_oWp.m_vResults.empty() ? m_oWeaponPlay.f_Get("default") : l_oWp,
                                                          l_bActiveCrit ? l_oR.m_iPoints : l_oR.m_iHits, l_oR.m_iPoints, l_bActiveCrit ? false : l_oR.m_bFailed);
    if (l_pRes) l_iDmg = (int)std::lround(l_iDmg * l_pRes->m_fDamage);
    if (l_oR.m_fShotMul >= 0.0f) l_iDmg = (int)std::lround(l_iDmg * l_oR.m_fShotMul);   // the long bow: its rings, DEX and STR (26 §3)
    if (l_oR.m_fCueMul != 1.0f) l_iDmg = (int)std::lround(l_iDmg * l_oR.m_fCueMul);       // harder commands cut: more (cueDamage)
    const bool l_bGraze = l_oR.m_fShotMul > 0.0f && l_oR.m_fShotMul < 0.45f;           // a graze (x0.1): damage, but the combo breaks
    // the answers to its move (13 §6.2): a guard takes most of a hit unless a full charge breaks it; a spell breaks
    // when enough points match; a stunned monster takes more
    bool l_bGuardBroken = false;
    if (l_oFm.m_eKind == toms::MoveKind::Guard && l_oFoe.m_iStaggerMs <= 0) {
        if (l_oR.m_fCharge >= 0.99f && !l_oR.m_bFailed && l_oR.m_iHits > 0) l_bGuardBroken = true;
        else l_iDmg = (int)std::lround(l_iDmg * l_oFm.m_fReduce);
    }
    const bool l_bSpellBroken = l_oFm.m_eKind == toms::MoveKind::Spell && !l_oR.m_bFailed && l_oR.m_iHits >= l_oFm.m_iBreakHits;
    if (l_oFoe.m_iStaggerMs > 0) l_iDmg = (int)std::lround(l_iDmg * l_oFoe.m_fStaggerDamage);
    const bool l_bGuardedHit = l_oFm.m_eKind == toms::MoveKind::Guard && !l_bGuardBroken && l_oFoe.m_iStaggerMs <= 0;
    if (!l_bActiveCrit && l_oR.m_bFailed && toms::f_TalentZerosRedZoneAttacks(m_oEquipped.m_strTalentId)) l_iDmg = 0;   // Berserker: a fail deals nothing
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
    if (l_strTier == toms::tier::g_pszPerfect) m_oCs.m_iChain = std::min(m_oFeel.m_iChainMax, m_oCs.m_iChain + 1);
    else if (l_strTier == toms::tier::g_pszMiss) m_oCs.m_iChain = 0;
    m_oCs.m_iBestChain = std::max(m_oCs.m_iBestChain, m_oCs.m_iChain);
    if (l_strTier == toms::tier::g_pszPerfect) m_oCs.m_iPerfects++;
    m_oCs.m_iAttacksDone++;
    if (m_oCs.m_iChain > 1) l_iDmg = (int)std::lround(l_iDmg * (1.0f + m_oFeel.m_fChainStep * (float)(m_oCs.m_iChain - 1)));
    if (l_bUlt) l_iDmg = (int)std::lround(l_iDmg * (l_oFoe.m_iStaggerMs > 0 ? 4.0f : 2.0f));   // ×2, ×4 in a break
    f_BattleEvent(toms::battle_event::g_pszCombo, -1, l_iT, l_oR.m_iHits, std::to_string(l_oR.m_iHits) + "/" + std::to_string(l_oR.m_iPoints) + (l_oR.m_bFailed ? " failed" : "") +
                                          (l_pRes && !l_pRes->m_strName.empty() ? " " + l_pRes->m_strName : std::string()));
    const int l_iDealt = m_oCs.m_iPlayDealt;   // the play's answers already hit (16 §3): this is the rest of the attack
    m_oCs.m_iPlayDealt = 0;
    if (l_iDealt > 0) l_iDmg = std::max(0, l_iDmg - l_iDealt);
    f_BattleEvent(toms::battle_event::g_pszHit, -1, l_iT, l_iDmg);
    m_iLastAttackDamage = l_oR.m_bFailed || l_oR.m_iHits == 0 ? 0 : std::max(l_iDmg, l_iDealt);   // the battle rig: attack, or miss for a fail
    if (l_iDmg > 0 && !l_oR.m_bFailed) m_oCs.m_iSuperCharge = std::min(m_oRun.f_SuperMax(), m_oCs.m_iSuperCharge + 1);
    if (l_pRes && !l_pRes->m_strSound.empty()) m_oAudio.f_Play(l_pRes->m_strSound);
    else f_PlayerLook(toms::state::g_pszAttack);
    f_StartAttackPause();
    // a weapon whose count goes on from attack to attack (the bow): each attack is one hit of its combo (17 §19)
    const bool l_bKeepCombo = l_oWp.m_bComboKeep && !l_bUlt;
    if (l_bKeepCombo) m_oCs.m_iComboCount = l_oR.m_bFailed || l_oR.m_iHits == 0 || l_bGraze ? 0 : m_oCs.m_iComboCount + 1;
    const toms::ComboTier* l_pComboTier = l_bKeepCombo ? l_oWp.f_ComboTierAt(m_oCs.m_iComboCount) : nullptr;
    if (l_bKeepCombo) f_ComboWord();
    f_FeelMoment(l_bUlt ? std::string(toms::moment::g_pszUltimate) : l_pComboTier && !l_pComboTier->m_strFeel.empty() ? l_pComboTier->m_strFeel : l_strTier);
    if (l_iDmg > 0 || l_iDealt == 0) f_PopDamage(l_iDmg, l_iT, l_bUlt ? toms::pop_style::g_pszPerfect : l_strTier);
    // its named move (07 §5.4): the result row's "move", over the monster; the chain by the player
    if (l_pRes && !l_pRes->m_strMove.empty() && m_oLocale.f_Has(l_pRes->m_strMove)) f_PopWord(m_oLocale.f_Tr(l_pRes->m_strMove), l_iT, toms::pop_style::g_pszMove + l_strTier);
    if (m_oCs.m_iChain > 1) f_PopWord(f_TrParam(m_oLocale.f_Tr(toms::text::g_pszBattleWordChain), toms::field::g_pszN, std::to_string(m_oCs.m_iChain)), -1, toms::pop_style::g_pszChain);
    if (m_iLastAttackDamage > 0) {   // the weapon's particles for its level (or the result's): off it now, on the monster with the number
        if (const toms::WeaponFx* l_pFx = f_BattleWeaponFx(l_bUlt)) {
            f_PlayBattleFx(l_pFx->m_strRelease, -1);
            const std::string& l_strHitFx = l_pComboTier && !l_pComboTier->m_strFx.empty() ? l_pComboTier->m_strFx : l_pRes && !l_pRes->m_strFx.empty() ? l_pRes->m_strFx : l_pFx->m_strHit;
            f_PlayBattleFx(l_strHitFx, l_iT, m_iHitNumberDelayMs);
        }
    } else if (l_pRes && !l_pRes->m_strFx.empty()) {
        f_PlayBattleFx(l_pRes->m_strFx, -1);   // a miss: the result's effect at the player (weapon_play.json "miss_puff")
    }
    if (f_BattleRigReady()) {
        const std::string l_strBigClip = l_bUlt ? std::string(toms::state::g_pszAttackBig) : l_pComboTier ? l_pComboTier->m_strClip : l_pRes ? l_pRes->m_strAnim : std::string();   // the ultimate: the big clip
        const bool l_bBig = m_iLastAttackDamage > 0 && !l_strBigClip.empty() && m_upPlayerView && m_upPlayerView->f_Has(l_strBigClip);
        f_SetBattleRigState(m_iLastAttackDamage > 0 ? toms::state::g_pszAttack : toms::state::g_pszMiss, true, l_bBig ? l_strBigClip : std::string());
    }
    f_DamageFoe(l_iT, l_iDmg);
    const std::string l_strCombo = f_TrParam(f_TrParam(m_oLocale.f_Tr(l_oR.m_bFailed ? toms::text::g_pszBattleComboFail : toms::text::g_pszBattleComboHits), toms::field::g_pszHits,
                                              std::to_string(l_oR.m_iHits)), "n", std::to_string(l_oR.m_iPoints));
    std::string l_strHitText = f_TrParam(m_oLocale.f_Tr(l_bGuardedHit ? toms::text::g_pszBattleGuarding : toms::text::g_pszBattleHit), toms::field::g_pszDmg, std::to_string(l_iDmg));
    l_strHitText = f_TrParam(l_strHitText, toms::field::g_pszName, f_FoeLogName(l_iT));
    if (l_pRes && !l_pRes->m_strName.empty() && m_oLocale.f_Has("battle.result." + l_pRes->m_strName))
        l_strHitText = m_oLocale.f_Tr("battle.result." + l_pRes->m_strName) + " " + l_strHitText;
    if (f_AfterPlayerHit(l_strCombo + " " + l_strHitText, l_strCombo + " " + f_TrParam(m_oLocale.f_Tr(toms::text::g_pszBattleCritWin), toms::field::g_pszDmg, std::to_string(l_iDmg))))
        return;
    if (!m_oCs.m_vFoes[(size_t)l_iT].f_Down()) {
        CombatState::Foe& l_oF = m_oCs.m_vFoes[(size_t)l_iT];
        std::string l_strExtra;
        if (l_bGuardBroken) {
            l_strExtra = f_TrParam(m_oLocale.f_Tr(toms::text::g_pszBattleGuardBroken), toms::field::g_pszName, l_oF.m_oEnemy.m_strName);
            f_BattleEvent(toms::battle_event::g_pszGuardBreak, -1, l_iT);
            l_oF.m_iClockMs = 0;
            f_ChooseFoeMove(l_iT);
        } else if (l_bSpellBroken) {
            l_strExtra = f_TrParam(m_oLocale.f_Tr(toms::text::g_pszBattleSpellBroken), toms::field::g_pszName, l_oF.m_oEnemy.m_strName);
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
                                                (l_bGuardBroken ? (float)m_oBreakSettings.m_iGuardBreak : 0.0f);
        if (m_oCs.m_vFoes[(size_t)l_iT].m_iStaggerMs <= 0 || !m_oCs.m_vFoes[(size_t)l_iT].m_bBroken)
            if (toms::f_AddBreak(m_oCs.m_vFoes[(size_t)l_iT].m_fBreakGauge, l_fAdd, f_FoeBreakPoints(l_iT))) {
                f_StunFoe(l_iT, m_oBreakSettings.m_iBrokenMs, m_oBreakSettings.m_fBrokenDamage, true);
                l_strExtra = f_TrParam(m_oLocale.f_Tr(toms::text::g_pszBattleBreak), toms::field::g_pszName, m_oCs.m_vFoes[(size_t)l_iT].m_oEnemy.m_strName);
            }
        if (l_oR.m_iHits == l_oR.m_iPoints && !l_oR.m_bFailed) {
            toms::EventCheck l_oC;
            l_oC.m_strOn = "perfectHit";
            f_RunFoeEvents(l_iT, l_oC);
        }
        if (!l_strExtra.empty() && m_oCs.m_bActive) m_oCs.m_strLog += " " + l_strExtra;
    }
    if (!m_oCs.m_bActive) return;
    if (m_oCs.m_ePace == toms::Pace::Cooldown) {
        m_oCs.m_oAtkBar.m_bCooling = true;
        m_oCs.m_oAtkBar.m_iCooldownMs = f_BarCooldownMs();   // AGI shortens it
    }
}

void Game::f_BattleMoveToCell(int l_iCell) {
    if (f_CellIntroOn()) return;
    if (!f_BattleCellsOn() || m_oCs.m_bWinPending || m_oCs.m_oSkill.m_bOn) return;
    if (l_iCell < 0 || l_iCell >= m_oCs.m_iCellCols * m_oCs.m_iCellRows || l_iCell == m_oCs.m_iHeroCell) return;
    m_oCs.m_iHeroCell = l_iCell;
    f_BattleEvent(toms::battle_event::g_pszMove, -1, -1, l_iCell);
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
}

void Game::f_BattleStepCell(int l_iDx, int l_iDy) { f_BattleMoveToCell(toms::f_CellStep(m_oCs.m_iHeroCell, l_iDx, l_iDy, m_oCs.m_iCellCols, m_oCs.m_iCellRows)); }

void Game::f_BattleTapDefense() {
    if (f_MomentOn()) { f_MomentGuard(); return; }   // a monster attack's beat: the guard answers it (docs/gameplay/27 §2.3)
    if (f_CellIntroOn()) return;
    if (!m_oCs.m_bActive || m_oCs.m_bWinPending || m_oCs.m_oSkill.m_bOn) return;
    if (m_oGuard.m_strMode == toms::guard_mode::g_pszWarn) {   // only while an "!" shows over a monster (16 §4.2); it stops the player's attack
        if (m_oCs.m_iGuardLockMs > 0 || m_oCs.m_iGuardAtMs >= 0) return;
        f_StopOwnAttack();
        bool l_bWarned = false;
        for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size(); l_nI++) l_bWarned = l_bWarned || f_FoeWarning((int)l_nI);
        if (!l_bWarned) {   // no "!": too early; the guard locks a moment
            f_PopWord(m_oLocale.f_Tr(toms::text::g_pszBattleWordEarly), -1, toms::pop_style::g_pszEarly);
            m_oCs.m_iGuardLockMs = m_oGuard.m_iMissLockMs;
            m_oAudio.f_Play(toms::key::g_pszSfxDeny);
            return;
        }
        if (m_oCs.m_ePace == toms::Pace::Stamina) {
            if (m_oCs.m_fStamina < (float)m_oPaceSettings.m_iGuardCost) { m_oCs.m_strLog = m_oLocale.f_Tr(toms::text::g_pszBattleNoStamina); m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }
            m_oCs.m_fStamina -= (float)m_oPaceSettings.m_iGuardCost;
        }
        m_oCs.m_iGuardAtMs = m_oCs.m_iClockMs;
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        return;
    }
    if (m_oGuard.m_strMode == toms::guard_mode::g_pszTiming) {   // one button (docs/gameplay/15 §3.2): it answers the next hit, judged when it lands
        if (m_oCs.m_iGuardCdMs > 0) return;
        if (m_oCs.m_ePace == toms::Pace::Stamina) {
            if (m_oCs.m_fStamina < (float)m_oPaceSettings.m_iGuardCost) { m_oCs.m_strLog = m_oLocale.f_Tr(toms::text::g_pszBattleNoStamina); m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }
            m_oCs.m_fStamina -= (float)m_oPaceSettings.m_iGuardCost;
        }
        m_oCs.m_iGuardAtMs = m_oCs.m_iClockMs;
        m_oCs.m_iGuardCdMs = m_oGuard.m_iCooldownMs;
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        return;
    }
    if (m_oCs.m_ePace == toms::Pace::Stamina) {   // each guard tap costs stamina, no wait (docs/gameplay/13 §6.3)
        if (m_oCs.m_fStamina < (float)m_oPaceSettings.m_iGuardCost) {
            m_oCs.m_strLog = m_oLocale.f_Tr(toms::text::g_pszBattleNoStamina);
            m_oAudio.f_Play(toms::key::g_pszSfxDeny);
            return;
        }
        m_oCs.m_fStamina -= (float)m_oPaceSettings.m_iGuardCost;
        f_ResolveDefenseTap();
        return;
    }
    if (m_oCs.m_oDefBar.m_bCooling) return;
    f_ResolveDefenseTap();
    m_oCs.m_oDefBar.m_bCooling = true;
    m_oCs.m_oDefBar.m_iCooldownMs = f_BarCooldownMs();
}

// Super Attack: a guaranteed, no-timing-required strong hit once the gauge is full (§4 of
// docs/design/BATTLE_SYSTEM_V2_PROPOSALS.md) -- resolved at power=100 against the Attack Bar's own
// (equipment-tuned) maxMult ceiling, the same number a manual Perfect release already reaches.
// Independent of the Attack bar's own cooldown; doesn't touch it.
// The ultimate (docs/gameplay/15 §3.4; 14's 絕招): when the super charge is full, the weapon's finisher. A cut-in holds the
// fight a moment, then a harder play starts at once with a full charge (two more points); its hit does ×2, ×4 in a
// break, with the weapon's best effects and its big clip (resolveCombo).
void Game::f_BattleTapSuper() {
    if (f_CellIntroOn() || f_HeroDown()) return;
    if (!m_oCs.m_bActive || m_oCs.m_bWinPending || m_oCs.m_iSuperCharge < m_oRun.f_SuperMax() || m_oCs.m_oCombo.f_Running() || m_oCs.m_oSkill.m_bOn) return;
    m_oCs.m_iSuperCharge = 0;
    m_oCs.m_bUltimate = true;
    const std::string l_strKey = f_WeaponKey();
    // the move bound to the weapon in data (17 §16 Q49; a scenario may bind another), else one naming this weapon
    const std::string l_strBound = !m_strUltimateOverride.empty() ? m_strUltimateOverride : f_WeaponPlayOf(l_strKey).m_strUltimate;
    const toms::SpecialMove* l_pBound = l_strBound.empty() ? nullptr : m_oSpecialMoves.f_Find(l_strBound);
    if (!l_strBound.empty() && !l_pBound) std::fprintf(stderr, "[battle] the ultimate '%s' is not in special_moves.json\n", l_strBound.c_str());
    if (const toms::SpecialMove* l_pD = l_pBound ? l_pBound : m_oSpecialMoves.f_ForWeapon(l_strKey, toms::move_use::g_pszUltimate)) {   // the weapon's own move (16 §6): it cuts in
        const std::string l_strS = m_oFeel.f_Sound(toms::moment::g_pszUltimate);
        if (!l_strS.empty()) m_oAudio.f_Play(l_strS);
        f_StartSkill(*l_pD, -1);
        return;
    }
    const std::string l_strName = m_mapEquipmentDefs.count(l_strKey) ? f_ItemName(l_strKey) : m_oLocale.f_Tr(toms::text::g_pszBattleUnarmed);
    f_ShowBanner(f_TrParam(m_oLocale.f_Tr(toms::text::g_pszBattleWordUltimate), toms::field::g_pszName, l_strName), toms::banner::g_pszUltimate, 900);
    m_oCs.m_iHitStopMs = std::max(m_oCs.m_iHitStopMs, m_oSettings.m_bReduceEffects ? 200 : 600);   // the cut-in holds the fight
    const std::string l_strS = m_oFeel.f_Sound(toms::moment::g_pszUltimate);
    if (!l_strS.empty()) m_oAudio.f_Play(l_strS);
    toms::ComboSettings l_oCset = toms::f_ComboSettings(f_WeaponPlayOf(l_strKey), f_WeaponLevel(l_strKey));
    l_oCset.m_iPoints += 2;
    m_oCs.m_oAtkBar.m_bCooling = false;
    if (f_BattlePlayType() != toms::PlayType::eTRACK) {   // the weapon's own play, harder (it cuts in over the normal one)
        m_oCs.m_oTouch.f_Stop();
        m_oCs.m_bTouchPaid = false;
        m_oCs.m_iPlayDealt = 0;
        f_ArmTouchPlay(true, l_oCset.m_iPoints);
    } else {
        m_oCs.m_oCombo.f_Start(l_oCset, 1.0f);
    }
    f_BattleEvent(toms::battle_event::g_pszSuper, -1, m_oCs.m_iTarget, l_oCset.m_iPoints, toms::move_use::g_pszUltimate);
    m_oCs.m_strLog = m_oLocale.f_Tr(toms::text::g_pszBattleComboGo);
}

// (each weapon's own play, skills and the training ground: game_skills.cpp)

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
void Game::f_BattleTapActive() {
    if (f_CellIntroOn() || f_HeroDown()) return;
    if (!m_oCs.m_bActive) return;
    auto l_vIds = toms::f_EquippedActives(m_oEquipped, m_mapEquipmentDefs);
    if (l_vIds.empty()) return;
    const std::string& l_strId = l_vIds[0];
    if (!toms::f_CanUseActive(l_strId, m_mapActiveDefs, m_oCs.m_mapActiveRuntime, m_oCs.m_oActiveStatus)) return;
    toms::ActiveEffect l_oEff = toms::f_UseActive(l_strId, m_mapActiveDefs, m_oCs.m_mapActiveRuntime, m_oCs.m_oActiveStatus);
    if (!l_oEff.m_bFired) return;
    if (l_oEff.m_bGuaranteedCrit) {
        m_oCs.m_bNextAttackGuaranteedCrit = true;
        m_oCs.m_fNextAttackCritDamageMult = l_oEff.m_fDamageMultiplier;
    }
    if (l_oEff.m_bSurviveLethal) m_oCs.m_bSurvivalArmed = true;
    m_oCs.m_strLog = f_TrParam(m_oLocale.f_Tr(toms::text::g_pszBattleActiveArmed), toms::field::g_pszName, l_strId);
    f_BattleEvent(toms::battle_event::g_pszActive, -1, -1, 0, l_strId);
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
}

// ---- the battle in 3D (docs/gameplay/21_BATTLE_3D.md) ----

int Game::f_BattleFloorNumber() const {
    const std::string& l_strHere = m_strCurFloorId.empty() ? m_strCurStage : m_strCurFloorId;
    std::string l_strDigits;
    for (char l_cC : l_strHere) if (l_cC >= '0' && l_cC <= '9') l_strDigits += l_cC;
    return l_strDigits.empty() || l_strDigits.size() > 6 ? 1 : std::stoi(l_strDigits);
}

const nlohmann::json* Game::f_Battle3DStage() const {
    if (m_oGate.m_bOn) return nullptr;   // its files still on their way: the host must not try it (a failure is not tried again)
    const bool l_bShown = m_oCs.m_bActive || m_oCs.m_bWon || m_oCs.m_iResultPauseMs > 0;
    return m_bBattle3DAllowed && m_oSettings.m_iBattle3D != 2 && l_bShown && m_jBattle3DStage.is_object() ? &m_jBattle3DStage : nullptr;
}

nlohmann::json Game::f_Battle3DStageForFloor() const {
    if (m_oGate.m_bOn) return nullptr;
    if (!m_bBattle3DAllowed || m_oSettings.m_iBattle3D == 2) return nullptr;   // (Settings > 3D battle: off)
    const int l_iFloor = f_BattleFloorNumber();
    for (const auto& l_jR : m_jBattleJson.value(toms::field::g_pszStages3d, nlohmann::json::array()))
        if (l_iFloor >= l_jR.value(toms::field::g_pszFrom, 1) && l_iFloor <= l_jR.value(toms::field::g_pszTo, 9999)) return l_jR;
    return nullptr;
}

namespace {
glm::vec3 f_Vec3Of(const nlohmann::json& l_jA, const glm::vec3& l_v3Default) {
    if (!l_jA.is_array() || l_jA.size() < 3) return l_v3Default;
    return {l_jA[0].get<float>(), l_jA[1].get<float>(), l_jA[2].get<float>()};
}
}  // namespace

Game::Battle3DCamera Game::f_Battle3DCamera(const glm::vec2& l_v2Device, const glm::vec4& l_v4Canvas) const {
    Battle3DCamera l_oC;
    const nlohmann::json l_jCam = m_jBattle3DStage.is_object() ? m_jBattle3DStage.value(toms::field::g_pszCamera, nlohmann::json::object()) : nlohmann::json::object();
    l_oC.m_v3Eye = f_Vec3Of(l_jCam.value(toms::field::g_pszEye, nlohmann::json()), l_oC.m_v3Eye);
    l_oC.m_v3Look = f_Vec3Of(l_jCam.value(toms::field::g_pszLook, nlohmann::json()), l_oC.m_v3Look);
    l_oC.m_v3Eye += m_v3BattleTravel;    // a boss sequence: the shot moved on with everyone (game_gauntlet.cpp)
    l_oC.m_v3Look += m_v3BattleTravel;
    l_oC.m_fFovYDeg = l_jCam.value(toms::field::g_pszFov, 45.0f);
    // The shot (made for a 4:3 screen) must fit the design canvas, where the fighters are drawn, across and up and
    // down: the canvas may be narrower than the screen (a tall window) or only part of it (letterboxed).
    const float l_fMade = l_jCam.value(toms::field::g_pszAspect, 4.0f / 3.0f);
    if (l_v2Device.y > 0.0f && l_v4Canvas.z > 0.0f && l_v4Canvas.w > 0.0f) {
        const float l_fTanMade = std::tan(glm::radians(l_oC.m_fFovYDeg) * 0.5f);
        const float l_fTan = std::max({l_fTanMade, l_fTanMade * l_fMade * l_v2Device.y / l_v4Canvas.z, l_fTanMade * l_v2Device.y / l_v4Canvas.w});
        l_oC.m_fFovYDeg = std::min(110.0f, glm::degrees(2.0f * std::atan(l_fTan)));
    }
    // breathing: a slow sway of a few centimetres, so the picture lives (21 §4.2)
    const float l_fT = (float)m_iBattle3DTimeMs / 1000.0f, l_fAmp = l_jCam.value(toms::field::g_pszBreathe, 0.04f);
    l_oC.m_v3Eye += glm::vec3(std::sin(l_fT * 0.37f) * l_fAmp, std::sin(l_fT * 0.53f + 1.0f) * l_fAmp * 0.6f, std::sin(l_fT * 0.29f + 2.0f) * l_fAmp * 0.5f);
    auto l_fnMiddle = [&](int l_iWho) { return f_Battle3DMark(l_iWho) + glm::vec3(0.0f, f_Battle3DHeight(l_iWho) * 0.55f, 0.0f); };
    // a close-up (a special move's "camera" block, the first danger's intro): a push in on its fighter, eased in and out;
    // "orbit": also part of a circle round it and back
    if (m_oCs.m_iCamMs > 0 && m_oCs.m_fCamZoom > 1.0f) {
        const float l_fIn = std::min(1.0f, (float)(m_oCs.m_iCamMsMax - m_oCs.m_iCamMs) / 250.0f), l_fOut = std::min(1.0f, (float)m_oCs.m_iCamMs / 350.0f);
        const float l_fK0 = std::min(l_fIn, l_fOut), l_fK = l_fK0 * l_fK0 * (3.0f - 2.0f * l_fK0);
        const glm::vec3 l_v3Target = l_fnMiddle(m_oCs.m_iCamOn);
        glm::vec3 l_v3Arm = l_oC.m_v3Eye - l_v3Target;
        if (m_oCs.m_strCamMove == "low") {   // a monster's special attack coming (21 §4.2): low and close, looking up at it
            const nlohmann::json l_jD = l_jCam.value(toms::field::g_pszDanger, nlohmann::json::object());
            const glm::vec3 l_v3Feet = f_Battle3DMark(m_oCs.m_iCamOn);
            const float l_fH = f_Battle3DHeight(m_oCs.m_iCamOn);
            const float l_fP = 1.0f - (float)m_oCs.m_iCamMs / (float)std::max(1, m_oCs.m_iCamMsMax);
            glm::vec3 l_v3Dir(l_oC.m_v3Eye.x - l_v3Feet.x, 0.0f, l_oC.m_v3Eye.z - l_v3Feet.z);
            const float l_fFar = std::max(0.5f, glm::length(l_v3Dir));
            l_v3Dir /= l_fFar;
            const float l_fA = glm::radians(m_oCs.m_fCamDeg) * l_fP;   // a slow swing to the side while it holds: the depth shows
            l_v3Dir = glm::vec3(l_v3Dir.x * std::cos(l_fA) + l_v3Dir.z * std::sin(l_fA), 0.0f, -l_v3Dir.x * std::sin(l_fA) + l_v3Dir.z * std::cos(l_fA));
            const glm::vec3 l_v3LowEye = l_v3Feet + l_v3Dir * (l_fFar / std::max(1.0f, m_oCs.m_fCamZoom)) + glm::vec3(0.0f, l_jD.value(toms::field::g_pszHeight, 0.35f), 0.0f);
            const glm::vec3 l_v3LowLook = l_v3Feet + glm::vec3(0.0f, l_fH * l_jD.value(toms::field::g_pszLookAt, 0.75f), 0.0f);
            l_oC.m_v3Eye = glm::mix(l_oC.m_v3Eye, l_v3LowEye, l_fK);
            l_oC.m_v3Look = glm::mix(l_oC.m_v3Look, l_v3LowLook, l_fK);
            l_oC.m_fFovYDeg += l_fK * l_jD.value(toms::field::g_pszFovAdd, 6.0f);   // a little wider: what is near grows more
            l_v3Arm = glm::vec3(0.0f);
        }
        if (m_oCs.m_strCamMove == "orbit") {
            const float l_fP = 1.0f - (float)m_oCs.m_iCamMs / (float)std::max(1, m_oCs.m_iCamMsMax);
            const float l_fA = glm::radians(m_oCs.m_fCamDeg) * std::sin(l_fP * 3.14159265f);
            l_v3Arm = glm::vec3(l_v3Arm.x * std::cos(l_fA) + l_v3Arm.z * std::sin(l_fA), l_v3Arm.y, -l_v3Arm.x * std::sin(l_fA) + l_v3Arm.z * std::cos(l_fA));
        }
        // "behind" (an ultimate fired: the owner, 2026-11-22): from behind the hero, over his shoulder, looking past him at
        // the monster -- the shot goes where he looks. "rain": from there the camera cranes up and looks down on the monster
        // (a meteor shower falling on it), eased back down as it ends. "deg": the shoulder's side offset in degrees.
        if ((m_oCs.m_strCamMove == "behind" || m_oCs.m_strCamMove == "rain") && !m_oCs.m_vFoes.empty()) {
            const nlohmann::json l_jB = l_jCam.value(toms::field::g_pszBehind, nlohmann::json::object());
            const int l_iFoe = std::clamp(m_oCs.m_iTarget, 0, (int)m_oCs.m_vFoes.size() - 1);
            const glm::vec3 l_v3Hero = f_Battle3DHeroFeet(), l_v3Foe = f_Battle3DMark(l_iFoe);
            glm::vec3 l_v3Back(l_v3Hero.x - l_v3Foe.x, 0.0f, l_v3Hero.z - l_v3Foe.z);   // from the monster through the hero
            l_v3Back = glm::length(l_v3Back) > 1e-3f ? glm::normalize(l_v3Back) : glm::vec3(0.0f, 0.0f, 1.0f);
            const float l_fSide = glm::radians(m_oCs.m_fCamDeg != 0.0f ? m_oCs.m_fCamDeg : l_jB.value(toms::field::g_pszDeg, 26.0f));
            l_v3Back = glm::vec3(l_v3Back.x * std::cos(l_fSide) + l_v3Back.z * std::sin(l_fSide), 0.0f, -l_v3Back.x * std::sin(l_fSide) + l_v3Back.z * std::cos(l_fSide));
            const float l_fHeroH = f_Battle3DHeight(-1), l_fFoeH = f_Battle3DHeight(l_iFoe);
            glm::vec3 l_v3NewEye = l_v3Hero + l_v3Back * l_jB.value(toms::field::g_pszDistance, 3.8f) + glm::vec3(0.0f, l_fHeroH * l_jB.value(toms::field::g_pszHeight, 1.2f), 0.0f);
            glm::vec3 l_v3NewLook = l_v3Foe + glm::vec3(0.0f, l_fFoeH * 0.55f, 0.0f);
            if (m_oCs.m_strCamMove == "rain") {   // up high behind the hero, looking down on the monster as it is struck
                const nlohmann::json l_jR = l_jCam.value(toms::field::g_pszRain, nlohmann::json::object());
                const float l_fP = 1.0f - (float)m_oCs.m_iCamMs / (float)std::max(1, m_oCs.m_iCamMsMax);
                // behind him while the arrows go up (the first quarter), then up as they fall, holding there
                const float l_fQ = std::clamp((l_fP - l_jR.value(toms::field::g_pszHoldShare, 0.25f)) / std::max(0.05f, l_jR.value(toms::field::g_pszRiseShare, 0.35f)), 0.0f, 1.0f);
                const float l_fUp = l_fQ * l_fQ * (3.0f - 2.0f * l_fQ);
                l_v3NewEye += glm::vec3(0.0f, l_jR.value(toms::field::g_pszRise, 4.5f) * l_fUp, 0.0f) + l_v3Back * (l_jR.value(toms::field::g_pszBack, 1.2f) * l_fUp);
                l_v3NewLook = glm::mix(l_v3NewLook, l_v3Foe + glm::vec3(0.0f, l_fFoeH * 0.25f, 0.0f), l_fUp);
            }
            l_oC.m_v3Eye = glm::mix(l_oC.m_v3Eye, l_v3NewEye, l_fK);
            l_oC.m_v3Look = glm::mix(l_oC.m_v3Look, l_v3NewLook, l_fK);
        } else if (m_oCs.m_strCamMove != "low") {
            const float l_fNear = 1.0f / (1.0f + (m_oCs.m_fCamZoom - 1.0f) * l_fK);
            l_oC.m_v3Eye = glm::mix(l_oC.m_v3Eye, l_v3Target + l_v3Arm * l_fNear, l_fK);
            l_oC.m_v3Look = glm::mix(l_oC.m_v3Look, l_v3Target, l_fK);
        }
    }
    // slow motion (the last blow): a slow drift in toward the target
    if (m_oCs.m_iSlowMs > 0 && !m_oCs.m_vFoes.empty()) {
        const glm::vec3 l_v3Target = l_fnMiddle(std::clamp(m_oCs.m_iTarget, 0, (int)m_oCs.m_vFoes.size() - 1));
        const float l_fK = std::min(1.0f, (float)m_oCs.m_iSlowMs / 400.0f) * l_jCam.value(toms::field::g_pszSlowPush, 0.18f);
        l_oC.m_v3Eye = glm::mix(l_oC.m_v3Eye, l_v3Target, l_fK);
        l_oC.m_v3Look = glm::mix(l_oC.m_v3Look, l_v3Target, l_fK);
    }
    l_oC.m_fDim = std::min(1.0f, 0.45f * (float)m_oCs.m_iDimMs / 700.0f);   // as the 2D veil, but as the stage's light
    // clouds passing the moon: its light drifts between "min" and full (two slow waves, so it never repeats plainly)
    const nlohmann::json l_jClouds = m_jBattle3DStage.is_object() ? m_jBattle3DStage.value(toms::field::g_pszClouds, nlohmann::json::object()) : nlohmann::json::object();
    if (!l_jClouds.empty()) {
        const float l_fSpeed = l_jClouds.value(toms::field::g_pszSpeed, 0.08f), l_fMin = l_jClouds.value(toms::field::g_pszMin, 0.65f);
        const float l_fW = 0.5f + 0.32f * std::sin(l_fT * l_fSpeed * 6.2832f) + 0.18f * std::sin(l_fT * l_fSpeed * 15.1f + 1.3f);
        l_oC.m_fMoon = l_fMin + (1.0f - l_fMin) * glm::clamp(l_fW, 0.0f, 1.0f);
    }
    // a shake: the camera itself, fading out (the 2D one's pixels as centimetres: 8 px ~ 5 cm)
    if (m_oCs.m_iShakeMs > 0 && m_oCs.m_fShakePx > 0.0f) {
        const float l_fS = m_oCs.m_fShakePx * l_jCam.value(toms::field::g_pszShakeScale, 0.006f) * (float)m_oCs.m_iShakeMs / (float)std::max(1, m_oCs.m_iShakeMsMax);
        const float l_fMs = (float)m_iBattle3DTimeMs;
        const glm::vec3 l_v3D(std::sin(l_fMs * 0.091f) * l_fS, std::sin(l_fMs * 0.077f + 1.3f) * l_fS, std::sin(l_fMs * 0.063f + 2.1f) * l_fS * 0.5f);
        l_oC.m_v3Eye += l_v3D;
        l_oC.m_v3Look += l_v3D * 0.6f;
    }
    return l_oC;
}

glm::vec3 Game::f_Battle3DMark(int l_iWho) const {
    const nlohmann::json l_jMarks = m_jBattle3DStage.is_object() ? m_jBattle3DStage.value(toms::field::g_pszMarks, nlohmann::json::object()) : nlohmann::json::object();
    // (a boss sequence: everyone moved on to the next monster's place, m_v3BattleTravel)
    if (l_iWho < 0) return f_Vec3Of(l_jMarks.value(toms::field::g_pszHero, nlohmann::json()), glm::vec3(-1.2f, 0.0f, 2.0f)) + m_v3BattleTravel;
    // the monsters: their own marks for this many (monsters2, monsters3), else spread across from the one mark
    const int l_iCount = std::max(1, (int)m_oCs.m_vFoes.size());
    const nlohmann::json l_jMany = l_jMarks.value(toms::field::g_pszMonsters + std::to_string(l_iCount), nlohmann::json::array());
    if (l_iCount > 1 && l_jMany.is_array() && l_iWho < (int)l_jMany.size()) return f_Vec3Of(l_jMany[(size_t)l_iWho], glm::vec3(0.0f)) + m_v3TravelTo;
    const glm::vec3 l_v3One = f_Vec3Of(l_jMarks.value(toms::field::g_pszMonster, nlohmann::json()), glm::vec3(0.6f, 0.0f, -1.0f));
    // four (a boss's third round): closer together and moved off the hero ("spacingMany", "shiftMany")
    const float l_fGap = l_iCount >= 4 ? l_jMarks.value(toms::field::g_pszSpacingMany, 1.4f) : l_jMarks.value(toms::field::g_pszSpacing, 1.8f);
    const float l_fShift = l_iCount >= 4 ? l_jMarks.value(toms::field::g_pszShiftMany, 0.8f) : 0.0f;
    return l_v3One + glm::vec3(((float)l_iWho - (float)(l_iCount - 1) * 0.5f) * l_fGap + l_fShift, 0.0f, 0.0f) + m_v3TravelTo;   // (its own place: the hero travels to it)
}

float Game::f_Battle3DHeight(int l_iWho) const {
    const nlohmann::json l_jH = m_jBattle3DStage.is_object() ? m_jBattle3DStage.value(toms::field::g_pszHeights, nlohmann::json::object()) : nlohmann::json::object();
    if (l_iWho < 0) return l_jH.value(toms::field::g_pszHero, 1.8f);
    // Its body type (the owner, 2026-11-13: "5 body type values (1-5) ... the stronger monster should look bigger but some
    // special monster not"): enemies.json "body" picks battle.json "bodyScale" times the stage's monster height (the
    // thicketoad, body 3: 2 x 1.6 m). Without a body: the stage's monster or big height. "scale3d": a monster's own
    // factor on top. Its picture's size there, its shadow, its head's name and HP all follow.
    float l_fHeight = f_FoeIsBig(l_iWho) ? l_jH.value(toms::field::g_pszBig, 3.0f) : l_jH.value(toms::field::g_pszMonster, 1.6f);
    float l_fScale = 1.0f;
    if (l_iWho < (int)m_oCs.m_vFoes.size()) {
        const auto l_itT = m_mapEnemyTpl.find(m_oCs.m_vFoes[(size_t)l_iWho].m_oEnemy.m_strId);
        if (l_itT != m_mapEnemyTpl.end()) {
            const int l_iBody = l_itT->second.value(toms::field::g_pszBody, 0);
            if (l_iBody >= 1 && l_iBody <= 5) l_fHeight = l_jH.value(toms::field::g_pszMonster, 1.6f) * std::clamp(m_jBodyScale.value(std::to_string(l_iBody), 1.0f), 0.1f, 10.0f);
            l_fScale = std::clamp(l_itT->second.value(toms::field::g_pszScale3d, 1.0f), 0.1f, 10.0f);
        }
    }
    return l_fHeight * l_fScale;
}

void Game::f_SetBattle3DView(bool l_bOn, const glm::mat4& l_mat4ViewProj, const glm::vec2& l_v2Device, const glm::vec4& l_v4DesignInDevice) {
    const bool l_bWas = m_bBattle3DOn;
    m_bBattle3DOn = l_bOn;
    if (!l_bOn) {
        if (l_bWas) {   // back to the layout's boxes
            m_v4PlayerBox = m_v4UiPlayerBox;
            for (int l_iI = 0; l_iI < toms::g_iMaxFoes; l_iI++) m_arrFoeBox[l_iI] = m_arrUiFoeBox[l_iI];
        }
        return;
    }
    m_mat4Battle3DViewProj = l_mat4ViewProj;
    m_v4Battle3DDesign = l_v4DesignInDevice;
    m_v2Battle3DDevice = l_v2Device;
    f_PlaceBattle3DBoxes();
}

// Each fighter's box from its mark: the feet and the head projected (device -> design pixels); the layout's box gives
// only the shape (width / height). FighterView draws the feet at the box's bottom centre.
void Game::f_PlaceBattle3DBoxes() {
    if (!m_pRen || m_v4Battle3DDesign.z <= 0.0f || m_v4Battle3DDesign.w <= 0.0f || m_v2Battle3DDevice.x <= 0.0f) return;
    const float l_fDw = (float)m_pRen->f_Width(), l_fDh = (float)m_pRen->f_Height();
    (void)l_fDw; (void)l_fDh;
    auto l_fnToDesign = [&](const glm::vec3& l_v3P, bool& l_bOk) { return f_Battle3DToDesign(l_v3P, l_bOk); };
    auto l_fnBox = [&](int l_iWho, const glm::vec4& l_v4Shape) {
        const glm::vec3 l_v3Feet = f_Battle3DMark(l_iWho);
        // behind the camera or right at it (a low shot near the monster passes the hero): off the screen, not at the
        // layout's place
        if ((m_mat4Battle3DViewProj * glm::vec4(l_v3Feet + glm::vec3(0.0f, f_Battle3DHeight(l_iWho) * 0.5f, 0.0f), 1.0f)).w < 0.6f)
            return glm::vec4(-100000.0f, -100000.0f, 1.0f, 1.0f);
        bool l_bA = false, l_bB = false;
        const glm::vec2 l_v2Feet = l_fnToDesign(l_v3Feet, l_bA), l_v2Head = l_fnToDesign(l_v3Feet + glm::vec3(0.0f, f_Battle3DHeight(l_iWho), 0.0f), l_bB);
        if (!l_bA || !l_bB) return l_v4Shape;
        const float l_fH = std::max(4.0f, l_v2Feet.y - l_v2Head.y);
        const float l_fW = l_fH * (l_v4Shape.w > 0.0f ? l_v4Shape.z / l_v4Shape.w : 1.0f);
        return glm::vec4(l_v2Feet.x - l_fW * 0.5f, l_v2Feet.y - l_fH, l_fW, l_fH);
    };
    m_v4PlayerBox = l_fnBox(-1, m_v4UiPlayerBox);
    for (int l_iI = 0; l_iI < toms::g_iMaxFoes; l_iI++) m_arrFoeBox[l_iI] = l_fnBox(l_iI, m_arrUiFoeBox[l_iI]);
}

std::vector<glm::vec4> Game::f_Battle3DShadows() const {
    std::vector<glm::vec4> l_vOut;
    if (!m_jBattle3DStage.is_object()) return l_vOut;
    const bool l_bFocus = f_CellIntroOn() && m_oCs.m_iTravelMs <= 0 && !m_oCs.m_bCellsShown;   // the first danger's moment: only the monster (as drawn)
    if (!l_bFocus && f_BattleRigReady() && !m_strBattleRigState.empty())
        l_vOut.push_back(glm::vec4(f_Battle3DHeroFeet(), f_Battle3DHeight(-1) * 0.32f));
    for (size_t l_nI = 0; l_nI < m_vFoeRigs.size() && l_nI < m_oCs.m_vFoes.size(); l_nI++)
        if (m_vFoeRigs[l_nI].m_upView && !m_vFoeRigs[l_nI].m_strState.empty())
            l_vOut.push_back(glm::vec4(f_Battle3DMark((int)l_nI), f_Battle3DHeight((int)l_nI) * 0.42f));
    return l_vOut;
}

glm::vec2 Game::f_Battle3DToDesign(const glm::vec3& l_v3P, bool& l_bOk, float* l_pPxPerMetre) const {
    l_bOk = false;
    if (!m_pRen || m_v4Battle3DDesign.z <= 0.0f || m_v4Battle3DDesign.w <= 0.0f || m_v2Battle3DDevice.x <= 0.0f) return glm::vec2(0.0f);
    const float l_fDw = (float)m_pRen->f_Width(), l_fDh = (float)m_pRen->f_Height();
    auto l_fnOne = [&](const glm::vec3& l_v3Q, bool& l_bIn) {
        const glm::vec4 l_v4C = m_mat4Battle3DViewProj * glm::vec4(l_v3Q, 1.0f);
        l_bIn = l_v4C.w > 1e-4f;
        const glm::vec2 l_v2Ndc = l_bIn ? glm::vec2(l_v4C.x, l_v4C.y) / l_v4C.w : glm::vec2(0.0f);
        // NDC -> device pixels (y down; the projection covers the whole backbuffer) -> the canvas's design pixels
        const glm::vec2 l_v2Dev((l_v2Ndc.x * 0.5f + 0.5f) * m_v2Battle3DDevice.x, (0.5f - l_v2Ndc.y * 0.5f) * m_v2Battle3DDevice.y);
        return glm::vec2((l_v2Dev.x - m_v4Battle3DDesign.x) / m_v4Battle3DDesign.z * l_fDw, (l_v2Dev.y - m_v4Battle3DDesign.y) / m_v4Battle3DDesign.w * l_fDh);
    };
    const glm::vec2 l_v2P = l_fnOne(l_v3P, l_bOk);
    if (l_pPxPerMetre) {
        bool l_bUp = false;
        const glm::vec2 l_v2Up = l_fnOne(l_v3P + glm::vec3(0.0f, 1.0f, 0.0f), l_bUp);
        *l_pPxPerMetre = l_bUp ? std::fabs(l_v2P.y - l_v2Up.y) : 0.0f;
    }
    return l_v2P;
}

// A hit, a spell, a monster's blow: the stage lit a moment where it lands (battle.json stage "flash": the colours for the
// player's blows on a monster and a monster's on the player, the intensity, range and time).
void Game::f_AddBattle3DFlash(int l_iWho, int l_iDelayMs) {
    if (!m_jBattle3DStage.is_object() || m_oSettings.m_bReduceEffects) return;
    const nlohmann::json l_jF = m_jBattle3DStage.value(toms::field::g_pszFlash, nlohmann::json::object());
    if (l_jF.value(toms::field::g_pszOff, false)) return;
    Battle3DFlash l_oF;
    const int l_iAt = l_iWho < 0 ? -1 : std::min(l_iWho, std::max(0, (int)m_oCs.m_vFoes.size() - 1));
    // a little in front of the fighter, at its middle: the light falls on the ground around it and on the stage near it
    l_oF.m_v3Pos = f_Battle3DMark(l_iAt) + glm::vec3(0.0f, f_Battle3DHeight(l_iAt) * 0.55f, 0.5f);
    const nlohmann::json l_jC = l_jF.value(l_iAt < 0 ? "onHero" : "onMonster", nlohmann::json());
    l_oF.m_v3Color = l_jC.is_array() && l_jC.size() >= 3 ? glm::vec3(l_jC[0].get<float>(), l_jC[1].get<float>(), l_jC[2].get<float>())
                                                       : (l_iAt < 0 ? glm::vec3(1.0f, 0.45f, 0.35f) : glm::vec3(1.0f, 0.85f, 0.6f));
    l_oF.m_fIntensity = l_jF.value(toms::field::g_pszIntensity, 9.0f);
    l_oF.m_fRange = l_jF.value(toms::field::g_pszRange, 6.0f);
    l_oF.m_iDelayMs = std::max(0, l_iDelayMs);
    l_oF.m_iMs = l_oF.m_iMsMax = std::max(60, l_jF.value(toms::field::g_pszMs, 260));
    if (m_vBattle3DFlashes.size() >= 6) m_vBattle3DFlashes.erase(m_vBattle3DFlashes.begin());
    m_vBattle3DFlashes.push_back(l_oF);
}

std::vector<Game::Battle3DLight> Game::f_Battle3DLights() const {
    std::vector<Battle3DLight> l_vOut;
    if (!m_jBattle3DStage.is_object()) return l_vOut;
    const float l_fT = (float)m_iBattle3DTimeMs / 1000.0f;
    int l_iN = 0;
    for (const auto& l_jF : m_jBattle3DStage.value(toms::field::g_pszFires, nlohmann::json::array())) {
        Battle3DLight l_oL;
        const nlohmann::json l_jAt = l_jF.value(toms::field::g_pszAt, nlohmann::json::array());
        if (l_jAt.is_array() && l_jAt.size() >= 3) l_oL.m_v3Pos = glm::vec3(l_jAt[0].get<float>(), l_jAt[1].get<float>(), l_jAt[2].get<float>());
        l_oL.m_v3Pos.y += l_jF.value(toms::field::g_pszLightHeight, 0.6f);
        const nlohmann::json l_jC = l_jF.value(toms::field::g_pszColor, nlohmann::json::array({1.0f, 0.55f, 0.22f}));
        l_oL.m_v3Color = glm::vec3(l_jC[0].get<float>(), l_jC[1].get<float>(), l_jC[2].get<float>());
        // a flame's flicker: a few unrelated waves (each fire its own) and a quick shiver on top
        const float l_fK = l_jF.value(toms::field::g_pszFlicker, 0.35f), l_fP = 1.7f * (float)l_iN++;
        const float l_fWave = 0.5f * std::sin(l_fT * 7.3f + l_fP) + 0.3f * std::sin(l_fT * 13.1f + 2.0f * l_fP) + 0.2f * std::sin(l_fT * 23.7f + 3.0f * l_fP);
        l_oL.m_fIntensity = l_jF.value(toms::field::g_pszIntensity, 7.0f) * (1.0f + l_fK * l_fWave);
        l_oL.m_fRange = l_jF.value(toms::field::g_pszRange, 7.0f);
        l_oL.m_v3Pos += glm::vec3(0.04f * std::sin(l_fT * 9.0f + l_fP), 0.05f * std::sin(l_fT * 11.0f + l_fP), 0.0f);   // the flame sways: so do its shadows
        l_vOut.push_back(l_oL);
    }
    for (const Battle3DFlash& l_oF : m_vBattle3DFlashes) {
        if (l_oF.m_iDelayMs > 0 || l_oF.m_iMs <= 0) continue;
        const float l_fK = (float)l_oF.m_iMs / (float)l_oF.m_iMsMax;   // bright at once, fading
        Battle3DLight l_oL;
        l_oL.m_v3Pos = l_oF.m_v3Pos;
        l_oL.m_v3Color = l_oF.m_v3Color;
        l_oL.m_fIntensity = l_oF.m_fIntensity * l_fK * l_fK;
        l_oL.m_fRange = l_oF.m_fRange;
        l_vOut.push_back(l_oL);
    }
    std::sort(l_vOut.begin(), l_vOut.end(), [](const Battle3DLight& l_oA, const Battle3DLight& l_oB) { return l_oA.m_fIntensity > l_oB.m_fIntensity; });
    return l_vOut;
}

// The fires' particles at their places (scaled by the distance: the effect is made at 100 px a metre), and the floor's
// ambient motes and fireflies (battle.json backdrops "fx") over the whole stage, as they were over the painted one.
void Game::f_DrawBattle3DStageFx() {
    if (!m_pRen || !m_spBattleFxFile) return;
    const nlohmann::json l_jFires = m_jBattle3DStage.is_object() ? m_jBattle3DStage.value(toms::field::g_pszFires, nlohmann::json::array()) : nlohmann::json::array();
    for (size_t l_nI = 0; l_nI < m_vStageFireFx.size() && l_nI < l_jFires.size(); l_nI++) {
        const nlohmann::json l_jAt = l_jFires[l_nI].value(toms::field::g_pszAt, nlohmann::json::array());
        if (!l_jAt.is_array() || l_jAt.size() < 3) continue;
        bool l_bOk = false;
        float l_fPx = 0.0f;
        if (f_Battle3DSpritesOn()) {   // in the scene at the fire (the effect is made at 100 px a metre), as it is (not lit)
            const glm::vec3 l_v3At(l_jAt[0].get<float>(), l_jAt[1].get<float>(), l_jAt[2].get<float>());
            const glm::mat4 l_mat4M = f_Battle3DSpriteMatrix(glm::vec2(0.0f), l_v3At, 0.01f);
            m_pRen->f_BeginWorld(&l_mat4M[0][0], false);
            m_vStageFireFx[l_nI].f_Draw(m_pRen, m_spBattleFxFile->f_Atlases(), toms::anim::f_Placement(0.0f, 0.0f, l_jFires[l_nI].value(toms::field::g_pszSize, 1.0f)), nullptr);
            m_pRen->f_EndWorld();
            continue;
        }
        const glm::vec2 l_v2At = f_Battle3DToDesign(glm::vec3(l_jAt[0].get<float>(), l_jAt[1].get<float>(), l_jAt[2].get<float>()), l_bOk, &l_fPx);
        if (!l_bOk || l_fPx <= 0.0f) continue;
        m_vStageFireFx[l_nI].f_Draw(m_pRen, m_spBattleFxFile->f_Atlases(), toms::anim::f_Placement(l_v2At.x, l_v2At.y, l_fPx / 100.0f * l_jFires[l_nI].value(toms::field::g_pszSize, 1.0f)), nullptr);
    }
    if (!m_vBackdropFx.empty()) {
        const float l_fW = (float)m_pRen->f_Width(), l_fH = (float)m_pRen->f_Height();
        const glm::mat3 l_mat3At = toms::anim::f_Placement(l_fW * 0.5f, l_fH * 0.5f, std::max(l_fW / m_fBackdropW, l_fH / m_fBackdropH));
        for (toms::fx::EffectInstance& l_oFx : m_vBackdropFx) l_oFx.f_Draw(m_pRen, m_spBattleFxFile->f_Atlases(), l_mat3At, nullptr);
    }
}

// A monster's special attack coming (its danger cells light, docs/gameplay/19 §2.1): on a 3D stage the camera goes low
// and close, looking up at it, swinging a little to the side (the depth shows), with a rumble; it is back before the
// hit, so the cells can be read. The fight's first danger (the cells' intro) holds it for the intro; the later ones for
// battle.json stage camera "danger" "ms". Never with Reduce effects.
void Game::f_Battle3DDangerShot(int l_iFoe, bool l_bIntro) {
    if (!m_bBattle3DOn || m_oSettings.m_bReduceEffects || !m_jBattle3DStage.is_object()) return;
    const nlohmann::json l_jD = m_jBattle3DStage.value(toms::field::g_pszCamera, nlohmann::json::object()).value(toms::field::g_pszDanger, nlohmann::json::object());
    if (l_jD.value(toms::field::g_pszOff, false)) return;
    (void)l_iFoe; (void)l_bIntro;   // the danger: a rumble only; the close-up waits for the attack itself (f_StartFoeIntro, the owner 2026-11-27)
    const float l_fRumble = l_jD.value(toms::field::g_pszRumble, 6.0f);
    if (l_fRumble > 0.0f) {
        m_oCs.m_fShakePx = std::max(m_oCs.m_fShakePx, l_fRumble);
        m_oCs.m_iShakeMs = m_oCs.m_iShakeMsMax = std::max(m_oCs.m_iShakeMs, 380);
    }
}

// A special attack's wind-up (the owner, 2026-11-13: "the camera roll in to close monster, in that time monster should
// play a special animation to show next attack is going to be very hurt ... then a charge power stage and when the time
// is come make some particles with monster's attack shout"). battle.json feelFx "specialAttack": powerMs (its clock
// waits this long: the "power" clip is made 3.5 s), powerFx, powerSound; chargeFx every chargeFxEveryMs while it
// charges; at the hit unleashFx, shout, shakePx / shakeMs; off. The cells' warning time (cells warnMs) is the charge.
void Game::f_StartFoePower(int l_iFoe, bool l_bIntro) {
    const nlohmann::json l_jS = f_FeelFx().value(toms::field::g_pszSpecialAttack, nlohmann::json::object());
    if (l_jS.value(toms::field::g_pszOff, false) || l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    CombatState::Foe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    const int l_iPower = std::max(0, l_jS.value(toms::field::g_pszPowerMs, 3500));
    // the fight's first: the cells' intro (everything waits) is the start of it
    l_oF.m_iPowerMs = l_bIntro ? std::max(0, l_iPower - m_oCellRules.m_iIntroMs) : l_iPower;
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
void Game::f_StartFoeIntro(int l_iFoe) {
    const nlohmann::json l_jI = f_FeelFx().value(toms::field::g_pszSpecialAttack, nlohmann::json::object()).value(toms::field::g_pszIntro, nlohmann::json::object());
    const CombatState::Foe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    const toms::MoveDef& l_oM = m_oMoves.f_Get(l_oF.m_strMove);
    const int l_iMs = std::max(300, l_jI.value(toms::field::g_pszMs, 1700));
    m_oCs.m_iIntroFoeFire = l_iFoe;
    m_oCs.m_iIntroOwner = l_iFoe;
    if (!m_oCs.m_oSkill.m_bOn) { m_oCs.m_oTouch.f_CancelHold(); m_bTouchHeld = false; }   // the player cannot attack now (the owner, 2026-11-27)
    m_oCs.m_iHeroIntroMs = m_oCs.m_iHeroIntroMsMax = l_iMs;
    m_oCs.m_strHeroIntroLabel = l_jI.value(toms::field::g_pszLabel, std::string(toms::text::g_pszBattleFoeSpecialLabel));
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

void Game::f_UnleashFoePower(int l_iFoe) {
    CombatState::Foe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    l_oF.m_bPowered = false;
    l_oF.m_iPowerMs = 0;
    const nlohmann::json l_jS = f_FeelFx().value(toms::field::g_pszSpecialAttack, nlohmann::json::object());
    f_BattleEvent(toms::battle_event::g_pszUnleash, l_iFoe, -1);
    f_PlayBattleFx(l_jS.value(toms::field::g_pszUnleashFx, std::string("monster_unleash")), l_iFoe);
    f_PlayFoeSound(l_iFoe, l_jS.value(toms::field::g_pszShout, std::string(toms::key::g_pszSfxMonsterRoar)));
    if (!m_oSettings.m_bReduceEffects) {
        m_oCs.m_fShakePx = std::max(m_oCs.m_fShakePx, l_jS.value(toms::field::g_pszShakePx, 16.0f));
        m_oCs.m_iShakeMs = m_oCs.m_iShakeMsMax = std::max(m_oCs.m_iShakeMs, l_jS.value(toms::field::g_pszShakeMs, 520));
    }
}

// A special attack's hit hurt the hero (the owner, 2026-11-13: "the big damage player should play a big hurt animation
// and can't do any attack until big hurt animation was finished"): what he was doing stops, his "hurt_big" clip plays
// (knocked back, down on a knee, up again: 1.6 s), and no attack starts for "downMs" (the clip's length). Moving between
// the cells and guarding still work.
void Game::f_KnockDownHero() {
    const nlohmann::json l_jS = f_FeelFx().value(toms::field::g_pszSpecialAttack, nlohmann::json::object());
    const int l_iMs = std::max(0, l_jS.value(toms::field::g_pszDownMs, 1600));
    if (l_iMs <= 0) return;
    m_oCs.m_iHeroDownMs = l_iMs;
    m_oCs.m_oCombo = toms::ComboPlay{};   // the attack he was in is lost
    m_oCs.m_oTouch.f_Stop();
    m_oCs.m_iChargeMs = 0;
    m_bTouchHeld = false;
    f_BattleEvent(toms::battle_event::g_pszHeroDown, -1, -1, l_iMs);
    if (f_BattleRigReady() && m_upPlayerView && m_upPlayerView->f_Has(toms::state::g_pszHurtBig)) f_SetBattleRigState(toms::state::g_pszHurtBig, true, toms::state::g_pszHurtBig);
}

bool Game::f_FoeCharging(int l_iFoe) const {
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return false;
    const CombatState::Foe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    return m_oCs.m_bActive && l_oF.m_bPowered && !l_oF.f_Down() && l_oF.m_iStaggerMs <= 0;
}

// ---- the fighters as objects of the 3D stage (docs/gameplay/21 §4.3) ----

bool Game::f_Battle3DSpritesOn() const {
    if (!m_bBattle3DOn || !m_pRen || !m_pRen->f_SupportsWorld() || !m_jBattle3DStage.is_object()) return false;
    return !m_jBattle3DStage.value(toms::field::g_pszSprites, nlohmann::json::object()).value(toms::field::g_pszOff, false);
}

glm::mat4 Game::f_Battle3DSpriteMatrix(const glm::vec2& l_v2Anchor, const glm::vec3& l_v3At, float l_fMetresPerPx) const {
    // the camera's right on the ground (the view-projection's first row: where the screen's x grows), the plane's normal
    // toward the camera, up is up: a pixel down the screen is a metre down the world
    glm::vec3 l_v3Right(m_mat4Battle3DViewProj[0][0], 0.0f, m_mat4Battle3DViewProj[2][0]);
    l_v3Right = glm::length(l_v3Right) > 1e-6f ? glm::normalize(l_v3Right) : glm::vec3(1.0f, 0.0f, 0.0f);
    const glm::vec3 l_v3Up(0.0f, 1.0f, 0.0f), l_v3Normal(-l_v3Right.z, 0.0f, l_v3Right.x);
    glm::mat4 l_mat4M(1.0f);
    l_mat4M[0] = glm::vec4(l_v3Right * l_fMetresPerPx, 0.0f);
    l_mat4M[1] = glm::vec4(-l_v3Up * l_fMetresPerPx, 0.0f);
    l_mat4M[2] = glm::vec4(l_v3Normal, 0.0f);
    l_mat4M[3] = glm::vec4(l_v3At - l_v3Right * (l_v2Anchor.x * l_fMetresPerPx) + l_v3Up * (l_v2Anchor.y * l_fMetresPerPx), 1.0f);
    return l_mat4M;
}

// The fighter's view draws into its layout box as on the 2D screen (the same pixels, clips and weapons); the world group
// stands that box on the fighter's feet, its height the fighter's height in metres. Whatever the clip draws outside the
// box (a raised arm, the bow, a lunge) is placed the same way: nothing is cut.
void Game::f_DrawBattle3DFighter(int l_iWho) {
    glm::vec4 l_v4Box = l_iWho < 0 ? m_v4UiPlayerBox : m_arrUiFoeBox[std::min(std::max(l_iWho, 0), toms::g_iMaxFoes - 1)];
    if (l_v4Box.z <= 1.0f || l_v4Box.w <= 1.0f) l_v4Box = glm::vec4(0.0f, 0.0f, 240.0f, 320.0f);   // (no layout yet: any shape)
    const glm::vec2 l_v2Feet(l_v4Box.x + l_v4Box.z * 0.5f, l_v4Box.y + l_v4Box.w);
    glm::vec3 l_v3Feet = l_iWho < 0 ? f_Battle3DHeroFeet() : f_Battle3DMark(l_iWho);
    float l_fTall = f_Battle3DHeight(l_iWho);
    if (l_iWho >= 0) {   // its attack beat's pose (docs/gameplay/27 §2.6): moved across the screen and up, stretched
        const glm::vec4 l_v4Pose = f_MomentPose(l_iWho);
        if (l_v4Pose.x != 0.0f || l_v4Pose.y != 0.0f) {
            bool l_bOk = false;
            float l_fPx = 0.0f;
            f_Battle3DToDesign(l_v3Feet, l_bOk, &l_fPx);
            if (l_bOk && l_fPx > 1.0f) {
                const glm::vec3 l_v3Right = glm::normalize(glm::vec3(m_mat4Battle3DViewProj[0][0], 0.0f, m_mat4Battle3DViewProj[2][0]) + glm::vec3(1e-6f, 0.0f, 0.0f));
                l_v3Feet += l_v3Right * (l_v4Pose.x / l_fPx) + glm::vec3(0.0f, -l_v4Pose.y / l_fPx, 0.0f);
            }
        }
        l_fTall *= l_v4Pose.w;
    }
    const glm::mat4 l_mat4M = f_Battle3DSpriteMatrix(l_v2Feet, l_v3Feet, l_fTall / l_v4Box.w);
    glm::mat4 l_mat4Draw = l_mat4M;
    if (l_iWho < 0 && m_oCs.m_iTravelMs > 0) {   // a boss's sequence: the hero runs on to the next monster (the owner, 2026-11-23)
        const nlohmann::json l_jRun = m_jBattleJson.value(toms::field::g_pszGauntlet, nlohmann::json::object()).value(toms::field::g_pszRun, nlohmann::json::object());
        const float l_fT = (float)(m_oCs.m_iTravelMsMax - m_oCs.m_iTravelMs) / 1000.0f;
        const float l_fStride = l_jRun.value(toms::field::g_pszStridesPerS, 2.6f);
        const float l_fBob = std::fabs(std::sin(l_fT * l_fStride * 3.14159265f)) * l_jRun.value(toms::field::g_pszBounce, 0.09f);   // a bounce each step
        // leaning into the run: the picture's up tilted a little toward the way he goes (the monster's side of the screen)
        const float l_fLean = glm::radians(l_jRun.value(toms::field::g_pszLeanDeg, 9.0f));
        const glm::vec3 l_v3Feet = f_Battle3DHeroFeet();
        const glm::vec3 l_v3Normal = glm::normalize(glm::vec3(l_mat4M[2]));
        const glm::mat4 l_mat4Tilt = glm::rotate(glm::mat4(1.0f), -l_fLean, l_v3Normal);
        l_mat4Draw = glm::translate(glm::mat4(1.0f), l_v3Feet + glm::vec3(0.0f, l_fBob, 0.0f)) * l_mat4Tilt * glm::translate(glm::mat4(1.0f), -l_v3Feet) * l_mat4M;
        // a puff of dust at his feet each step
        const int l_iStepMs = (int)(1000.0f / std::max(0.5f, l_fStride));
        const int l_iNow = m_oCs.m_iTravelMsMax - m_oCs.m_iTravelMs;
        if (l_iNow / l_iStepMs != m_iRunPuffStep) {
            m_iRunPuffStep = l_iNow / l_iStepMs;
            bool l_bOk = false;
            const glm::vec2 l_v2At = f_Battle3DToDesign(l_v3Feet, l_bOk);
            if (l_bOk) f_PlayBattleFxAt(l_jRun.value(toms::field::g_pszDust, std::string("miss_puff")), l_v2At.x, l_v2At.y, false, 0, l_jRun.value(toms::field::g_pszDustScale, 0.6f));
        }
    }
    m_pRen->f_BeginWorld(&l_mat4Draw[0][0], true);
    if (l_iWho < 0) m_upPlayerView->f_Draw(m_pRen, l_v4Box);
    else m_vFoeRigs[(size_t)l_iWho].m_upView->f_Draw(m_pRen, l_v4Box);
    m_pRen->f_EndWorld();
    const float l_fDark = l_iWho >= 0 ? f_FoeDarkness(l_iWho) : 0.0f;
    if (l_fDark > 0.0f) {   // a boss before its banner: drawn again in black over itself, 10 cm nearer the camera (it sorts after the lit one), fading
        glm::mat4 l_mat4Over = l_mat4M;
        l_mat4Over[3] += glm::vec4(glm::normalize(glm::vec3(l_mat4M[2])) * 0.1f, 0.0f);
        const float l_arrBlack[4] = {0.0f, 0.0f, 0.0f, l_fDark};
        m_pRen->f_BeginWorld(&l_mat4Over[0][0], false);
        m_pRen->f_SetWorldTint(l_arrBlack);
        m_vFoeRigs[(size_t)l_iWho].m_upView->f_Draw(m_pRen, l_v4Box);
        m_pRen->f_EndWorld();
    }
}

// The hero's feet: the mark, moved by its step between the cells (m_v2HeroShift, design pixels: made metres where it stands).
glm::vec3 Game::f_Battle3DHeroFeet() const {
    glm::vec3 l_v3Feet = f_Battle3DMark(-1);
    if (m_v2HeroShift.x == 0.0f && m_v2HeroShift.y == 0.0f) return l_v3Feet;
    bool l_bOk = false;
    float l_fPx = 0.0f;
    f_Battle3DToDesign(l_v3Feet, l_bOk, &l_fPx);
    if (!l_bOk || l_fPx <= 1.0f) return l_v3Feet;
    // across the screen: the camera's right on the ground; up the screen (y < 0): away from the camera
    const glm::vec3 l_v3Right = glm::normalize(glm::vec3(m_mat4Battle3DViewProj[0][0], 0.0f, m_mat4Battle3DViewProj[2][0]) + glm::vec3(1e-6f, 0.0f, 0.0f));
    const glm::vec3 l_v3Away(l_v3Right.z, 0.0f, -l_v3Right.x);   // (the camera looks along it: right x up, turned)
    return l_v3Feet + l_v3Right * (m_v2HeroShift.x / l_fPx) + l_v3Away * (-m_v2HeroShift.y / l_fPx * 2.0f);
}

// A boss before its banner (the owner, 2026-11-23: "half black, then turn to colored, then the Mega Man effect"): dark
// while its introduction waits to start (bossIntro "dark"), then its colours come in over revealMs, then the banner.
float Game::f_FoeDarkness(int l_iFoe) const {
    const float l_fDark = std::clamp(f_FeelFx().value(toms::field::g_pszBossIntro, nlohmann::json::object()).value(toms::field::g_pszDark, 0.85f), 0.0f, 1.0f);
    if (m_oCs.m_iBossIntroFoe == l_iFoe) return l_fDark;
    if (m_oCs.m_iRevealFoe == l_iFoe && m_oCs.m_iRevealMsMax > 0) {
        const float l_fLeft = (float)m_oCs.m_iRevealMs / (float)m_oCs.m_iRevealMsMax;   // 1 .. 0
        const float l_fK = std::clamp(l_fLeft / 0.7f, 0.0f, 1.0f);                       // dark a moment, then the colours come
        return l_fDark * l_fK * l_fK;
    }
    return 0.0f;
}
