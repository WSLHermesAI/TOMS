// battle_system_info.cpp -- what the rest of the game asks the fight in a line, and the switches it sets, part of
// cBattleSystem (see battle_system.h: its header only names the types, it does not read them).
#include "battle_system.h"

#include "attack_moment.h"
#include "battle_cells.h"
#include "battle_party.h"
#include "battle_rules.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "circle_symbols.h"
#include "combat_system.h"
#include "field_keys.h"
#include "game_settings.h"
#include "play_type.h"
#include "run_state.h"
#include "weapon_play.h"
#include "quick_kill.h"
#include <cmath>
#include "owned_gear.h"
#include "player.h"
#include "hero_progress.h"
#include "game_content.h"
#include "foe_traits.h"

#include <json.hpp>
#include <glm/glm.hpp>

#include <algorithm>
#include <cstdint>
#include <random>
#include <string>
#include <utility>
#include <vector>

void toms::cBattleSystem::f_StartCombat(const sEnemyInst& l_oE) { f_StartCombat(l_oE, std::vector<sEnemyInst>()); }

const std::vector<toms::sBattleEvent>& toms::cBattleSystem::f_BattleEvents() const { return m_oCs.m_vEvents; }

std::string toms::cBattleSystem::f_BattlePace() const { return toms::f_PaceName(m_oCs.m_ePace); }

bool toms::cBattleSystem::f_BattleCellsOn() const { return m_oCs.m_bActive && m_oCs.m_bCellsOn; }

bool toms::cBattleSystem::f_BattleCellsVisible() const {
    return f_BattleCellsOn() && m_oCs.m_bCellsShown && !f_UltimateShown() && m_oCs.m_iCellsIdleMs < m_oCellRules.m_iHideAfterMs + m_oCellRules.m_iPopMs;
}

bool toms::cBattleSystem::f_CellIntroOn() const { return m_oCs.m_iTravelMs > 0 || m_oCs.m_iRevealMs > 0 || m_oCs.m_iCellIntroMs > 0 || m_oCs.m_iBossIntroMs > 0 || m_oCs.m_iBossIntroFoe >= 0 || m_oCs.m_iIntroFoeFire >= 0 || m_oCs.m_iPhaseOwner >= 0; }

bool toms::cBattleSystem::f_FreePlayRunning() const { return m_oCs.m_oTouch.f_Running() && toms::f_IsFreePlay(m_oCs.m_oTouch.f_Type()); }

bool toms::cBattleSystem::f_Battle3DLight() const { return m_oSettings.m_iBattle3D == 1; }

void toms::cBattleSystem::f_DebugSetCircleSymbols(const nlohmann::json& l_jFile) { m_oTuning.m_oCircleSymbols = toms::f_CircleSymbolsFromJson(l_jFile); }

void toms::cBattleSystem::f_DebugForceCircleSymbol(const std::vector<glm::vec2>& l_vPoints, const std::vector<int>& l_vTimesMs) {
    m_vDebugSymbolPoints = l_vPoints; m_vDebugSymbolTimesMs = l_vTimesMs;
}

toms::sQuickFoe toms::cBattleSystem::f_QuickFoe(const sEnemyInst& l_oE) const {
    toms::sQuickFoe l_oQ;
    l_oQ.m_iHp = l_oE.m_iHp;
    const float l_fResist = l_oE.m_oWeaponResist.f_Of(m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).m_strKind);
    l_oQ.m_iTakes = (int)std::lround((float)m_oDamage.f_WeaponHit(m_oDamage.f_ExpectedBase(m_oProgress.f_EffectiveAtk(), l_oE.m_iDef)) * l_fResist);
    l_oQ.m_iDeals = m_oDamage.f_ExpectedBase(l_oE.m_iAtk, m_oProgress.f_EffectiveDef());
    const auto l_itT = m_oData.m_mapEnemyTpl.find(l_oE.m_strId);
    l_oQ.m_bSpecial = l_oE.m_bBoss || l_oE.m_bMetal || !l_oE.m_jEvents.empty() || (l_itT != m_oData.m_mapEnemyTpl.end() && l_itT->second.value(toms::field::g_pszGuardsStairs, false));
    return l_oQ;
}

void toms::cBattleSystem::f_WinAtOnce(const sEnemyInst& l_oE, const std::vector<sEnemyInst>& l_vParty) {
    f_EndGauntlet();
    m_oCs.m_vFoes.clear();
    std::vector<sEnemyInst> l_vAll{l_oE};
    l_vAll.insert(l_vAll.end(), l_vParty.begin(), l_vParty.end());
    for (const sEnemyInst& l_oM : l_vAll) {
        sCombatState::sFoe l_oF;
        l_oF.m_oEnemy = l_oM;
        if (l_oF.m_oEnemy.m_strMapId.empty()) l_oF.m_oEnemy.m_strMapId = l_oM.m_strId;
        l_oF.m_iHp = 0;
        m_oCs.m_vFoes.push_back(l_oF);
    }
    m_oCs.m_iTarget = 0;
    m_oCs.m_iPlayerHP = m_oPl.m_iHp;
    m_oCs.m_iClockMs = 3600000;   // (no grade to earn: an S would pay more)
    m_oCs.m_iDamageTaken = m_oCs.m_iAttacksDone = m_oCs.m_iPerfects = m_oCs.m_iBestChain = 0;
    f_FinishCombatWin();
    m_oCs.m_bWon = false;   // no result screen: the map says what he got
    m_oCs.m_strLog.clear();
}

bool toms::cBattleSystem::f_DebugFillUltimate() { if (!m_oCs.m_bActive) return false; m_oCs.m_iSuperCharge = f_SuperCap(); return true; }

int toms::cBattleSystem::f_BattleFoeCount() const { return m_oCs.m_bActive ? (int)m_oCs.m_vFoes.size() : 0; }

int toms::cBattleSystem::f_BattleFoeMoveMs(int l_iFoe) const {   // the wait before its next move (the editor's check)
    return m_oCs.m_bActive && l_iFoe >= 0 && l_iFoe < (int)m_oCs.m_vFoes.size() ? m_oCs.m_vFoes[(size_t)l_iFoe].m_iMoveMs : 0;
}

std::vector<std::string> toms::cBattleSystem::f_BattleFoeIds() const {   // the log's names (battleEventLine)
    std::vector<std::string> l_vV;
    for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) l_vV.push_back(l_oF.m_oEnemy.m_strId);
    return l_vV;
}

void toms::cBattleSystem::f_SetBattleLogToStderr(bool l_bOn) { m_bBattleLogToStderr = l_bOn; }

bool toms::cBattleSystem::f_CombatWon() const { return m_oCs.m_bWon; }

bool toms::cBattleSystem::f_CombatActive() const { return m_oCs.m_bActive; }

const std::string& toms::cBattleSystem::f_BattleRigState() const { return m_oBView.m_strBattleRigState; }

int toms::cBattleSystem::f_ParticleGpuThreshold() const { return m_iFxGpuThresholdOverride >= 0 ? m_iFxGpuThresholdOverride : m_oSettings.m_iParticleGpuThreshold; }

void toms::cBattleSystem::f_OverrideParticleGpuThreshold(int l_iN) { m_iFxGpuThresholdOverride = l_iN; }

void toms::cBattleSystem::f_UseDefaultBattleTuning() { m_oTuning.m_fBarSlowScale = 1.0f; m_oTuning.m_fBarFastScale = 1.0f; m_oTuning.m_iBarCooldownMs = sCombatState::m_iBarCooldownMs;
                                m_oCombat.m_oRules.m_iAttackPauseMs = 450; m_oTuning.m_iHitNumberDelayMs = 180; }

const toms::sWeaponPlayTable& toms::cBattleSystem::f_WeaponPlay() const { return m_oTuning.m_oWeaponPlay; }

void toms::cBattleSystem::f_SetComboPointsOnScreen(std::vector<glm::vec2> l_vPts) { m_oBView.m_vComboPointsOnScreen = std::move(l_vPts); }

void toms::cBattleSystem::f_SetRollSeed(uint32_t l_uSeed) { m_uRollSeed = l_uSeed; m_uRollFights = 0; }

uint32_t toms::cBattleSystem::f_RollSeed() const { return m_uRollSeed; }

uint32_t toms::cBattleSystem::f_RollFights() const { return m_uRollFights; }

void toms::cBattleSystem::f_SetRollFights(uint32_t l_uN) { m_uRollFights = l_uN; }

std::mt19937& toms::cBattleSystem::f_DamageRng() { return m_oDamageRng; }

void toms::cBattleSystem::f_SetNoVisuals(bool l_bOn) { m_bNoVisuals = l_bOn; }

void toms::cBattleSystem::f_SetFixedTimes(bool l_bOn) { m_bFixedTimes = l_bOn; }

bool toms::cBattleSystem::f_WantsLayout() const { return m_oCs.m_bActive && !m_oBView.m_bBattleBoxesKnown; }

void toms::cBattleSystem::f_SetBattleBoxes(const glm::vec4& l_v4Player, const std::vector<glm::vec4>& l_vFoes) {
    m_oBView.m_bBattleBoxesKnown = m_oCs.m_bActive && l_vFoes.size() >= m_oCs.m_vFoes.size();   // this battle's layout (all its monsters) is in
    m_oBView.m_v4PlayerBox = m_oBView.m_v4UiPlayerBox = l_v4Player;
    for (size_t l_nI = 0; l_nI < l_vFoes.size() && l_nI < (size_t)toms::g_iMaxFoes; l_nI++) m_oBView.m_arrFoeBox[l_nI] = m_oBView.m_arrUiFoeBox[l_nI] = l_vFoes[l_nI];
    if (m_oBView.m_bBattle3DOn) f_PlaceBattle3DBoxes();   // in 3D the boxes stand on the stage's marks (only their shape is the layout's)
}

void toms::cBattleSystem::f_SetBattle3DAllowed(bool l_bAllowed) { m_oBView.m_bBattle3DAllowed = l_bAllowed; }

bool toms::cBattleSystem::f_Battle3DOn() const { return m_oBView.m_bBattle3DOn; }

void toms::cBattleSystem::f_SetBattle3DComing(bool l_bComing) { m_oBView.m_bBattle3DComing = l_bComing; }

sCombatState& toms::cBattleSystem::f_Combat() { return m_oCs; }

bool toms::cBattleSystem::f_HeroAttackBusy() const { return m_oCombat.f_HeroBusy(m_oCs, f_AttackRunning()); }

bool toms::cBattleSystem::f_AttackRunning() const { return m_oCs.m_oCombo.f_Running() || (m_oCs.m_oTouch.f_Running() && m_oCs.m_oTouch.f_Started()); }

bool toms::cBattleSystem::f_HeroDown() const { return m_oCs.m_iHeroDownMs > 0; }

bool toms::cBattleSystem::f_MomentOn() const { return m_oAttackMoment.f_On(); }

glm::vec2 toms::cBattleSystem::f_FighterCentre(int l_iWho) const {
    glm::vec2 l_v2Aim(0.0f);
    if (f_ActorOnScreen(l_iWho, false, l_v2Aim)) return l_v2Aim;
    const glm::vec4 l_v4B = f_FighterBox(l_iWho); return {l_v4B.x + l_v4B.z * 0.5f, l_v4B.y + l_v4B.w * 0.5f};
}

glm::vec2 toms::cBattleSystem::f_WeaponPoint() const {
    glm::vec2 l_v2Aim(0.0f);
    if (f_ActorOnScreen(-1, true, l_v2Aim)) return l_v2Aim;
    const glm::vec4 l_v4B = f_FighterBox(-1); return {l_v4B.x + l_v4B.z * 0.731f, l_v4B.y + l_v4B.w * 0.493f};
}

const nlohmann::json& toms::cBattleSystem::f_FeelFx() const { return m_oTuning.m_jFeelFx; }

glm::vec4 toms::cBattleSystem::f_FighterBox(int l_iWho) const { return l_iWho < 0 ? m_oBView.m_v4PlayerBox : m_oBView.m_arrFoeBox[std::min(l_iWho, toms::g_iMaxFoes - 1)]; }
