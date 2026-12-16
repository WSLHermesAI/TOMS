// scenario_arena.cpp -- the weapon test arena and the training ground: one fight after another (docs/gameplay/16 §5).
#include "battle_state.h"
#include "field_keys.h"
#include "game.h"
#include "floor_rules.h"
#include "hero_progress.h"
#include "battle_system.h"
#include "game_events.h"
#include "game_helpers.h"
#include "game_internal.h"
#include "text_keys.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <string>

using namespace toms::game_detail;

void cGame::f_ArenaNextFight() {
    if (m_oArena.m_vEnemies.empty()) { m_oArena.m_bOn = false; return; }
    sEnemyInst l_oEn;
    const std::string l_strId = m_oArena.m_vEnemies[m_oArena.m_nNext % m_oArena.m_vEnemies.size()];
    m_oArena.m_nNext++;
    if (!m_oFloorRules.f_EnemyFromData(l_strId, m_oArena.m_jOverrides, l_oEn)) { m_oArena.m_bOn = false; return; }
    m_oPl.m_iHp = m_oProgress.f_EffectiveMaxHp();   // every fight starts at full health
    m_oArena.m_iFights++;
    m_oBattleSys.f_StartCombat(l_oEn);
    m_oCs.m_strLog = f_TrParam(f_TrParam(f_TrParam(m_oLocale.f_Tr(toms::ARENA_TEXT::g_pszSummary), toms::field::g_pszN, std::to_string(m_oArena.m_iFights)),
                             "w", std::to_string(m_oArena.m_iWins)), "l", std::to_string(m_oArena.m_iLosses));
}

bool cGame::f_ArenaEndFight(bool l_bWon) {
    if (!m_oArena.m_bOn) return false;
    m_oCs.m_bActive = false;
    m_oCs.m_bWon = l_bWon;   // a win waits for the player's tap; a loss shows briefly
    if (l_bWon) { m_oArena.m_iWins++; m_oCs.m_strLog = m_oLocale.f_Tr(toms::ARENA_TEXT::g_pszWon); }
    else { m_oArena.m_iLosses++; m_oCs.m_strLog = m_oLocale.f_Tr(toms::ARENA_TEXT::g_pszLost); m_oCs.m_iResultPauseMs = 1200; }
    if (l_bWon && m_oArena.m_bTraining) {   // the training ground (docs/gameplay/16 §5): more EXP and weapon EXP
        const nlohmann::json l_jTr = m_oTuning.m_jBattleJson.value(toms::field::g_pszTraining, nlohmann::json::object());
        int l_iExp = 0;
        for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) l_iExp += l_oF.m_oEnemy.m_iExp;
        l_iExp = (int)std::lround(l_iExp * std::max(0.0f, l_jTr.value(toms::field::g_pszExp, 2.0f)));
        int l_iUses = 0;
        for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) l_iUses += l_oF.m_oEnemy.m_iWeaponExp;
        l_iUses = (int)std::lround(l_iUses * std::max(0.0f, l_jTr.value(toms::field::g_pszWeaponExp, 2.0f)));
        m_oProgress.f_GainExp(l_iExp);
        m_oProgress.f_AddWeaponExp(m_oGear.f_WeaponKey(), l_iUses);   // (past the next level: thrown away, docs/gameplay/30)
        m_oArena.m_iExpGained += l_iExp;
        m_oArena.m_iWeaponExpGained += l_iUses;
        m_oCs.m_strLog = f_TrParam(f_TrParam(m_oLocale.f_Tr(toms::TRAINING_TEXT::g_pszWon), toms::field::g_pszExp, std::to_string(l_iExp)), toms::field::g_pszUses, std::to_string(l_iUses));
        m_oBus.f_Publish(toms::sProgressChanged{});
    }
    return true;
}
