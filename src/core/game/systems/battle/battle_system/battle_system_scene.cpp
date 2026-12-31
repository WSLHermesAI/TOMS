// battle_system_scene.cpp -- part of cBattleSystem (battle_system.h): the fight's place and its music, by the floor's look and the
// boss (docs/gameplay/42_MODERN_BATTLE.md sections 4 and 9; battle_places.h and battle_music.h decide, this asks and answers).
#include "battle_system.h"

#include "Audio.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "climb_names.h"
#include "field_keys.h"   // toms::field: every data field by its constant
#include "game_content.h"
#include "game_names.h"
#include "gauntlet_state.h"
#include "scenario_state.h"
#include "stage.h"

#include <json.hpp>

const nlohmann::json* toms::cBattleSystem::f_FightPlace() const {
    std::string l_strOwn = !m_strAskedPlace.empty() ? m_strAskedPlace : m_oScenario.m_strPlace;   // else the first monster that names one: a boss's own place
    for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) {
        const auto l_itT = m_oData.m_mapEnemyTpl.find(l_oF.m_oEnemy.m_strId);
        if (l_strOwn.empty() && l_itT != m_oData.m_mapEnemyTpl.end()) l_strOwn = l_itT->second.value(toms::field::g_pszPlace, std::string());
    }
    return m_oPlaces.f_Pick(m_oSt.m_strTheme, f_BattleFloorNumber(), l_strOwn);
}

const nlohmann::json* toms::cBattleSystem::f_PlaceNamed(const std::string& l_strPlace) const { return m_oPlaces.f_Pick(m_oSt.m_strTheme, f_BattleFloorNumber(), l_strPlace); }

void toms::cBattleSystem::f_StepBattleMusic(int l_iDtMs) {
    if (m_oCs.m_bWon || m_oCs.m_bWinPending || (!m_oCs.m_bActive && m_oCs.m_iResultPauseMs > 0)) return;   // (the result's own piece plays)
    sMusicScene l_oS;
    l_oS.m_strLook = m_oSt.m_strTheme;
    int l_iTier = 0;   // the highest tier among the monsters: mini < stage < final
    const auto l_fnFoe = [&](const std::string& l_strId, float l_fHp) {
        const auto l_itT = m_oData.m_mapEnemyTpl.find(l_strId);
        const std::string l_strTier = l_itT != m_oData.m_mapEnemyTpl.end() ? l_itT->second.value(toms::field::g_pszBossTier, std::string()) : std::string();
        const int l_iRank = l_strTier == toms::boss_tier::g_pszFinal ? 3 : l_strTier == toms::boss_tier::g_pszStage ? 2 : l_strTier == toms::boss_tier::g_pszMini ? 1 : 0;
        if (l_iRank <= l_iTier) return;
        l_iTier = l_iRank;
        l_oS.m_strTier = l_strTier;
        l_oS.m_jOwn = l_itT->second.value(toms::field::g_pszMusic, nlohmann::json());
        l_oS.m_fBossHp = l_fHp;
    };
    if (m_oGauntlet.f_MoreToCome()) {   // a sequence: its last fight's music from the first one on, so that it never changes (the owner, 2026-12-31)
        l_fnFoe(m_oGauntlet.m_vSteps.back().m_strId, 1.0f);
        if (!m_oGauntlet.m_vParties.empty()) for (const sEnemyInst& l_oE : m_oGauntlet.m_vParties.back()) l_fnFoe(l_oE.m_strId, 1.0f);
    } else for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) l_fnFoe(l_oF.m_oEnemy.m_strId, l_oF.m_oEnemy.m_iHp > 0 ? (float)l_oF.m_iHp / (float)l_oF.m_oEnemy.m_iHp : 1.0f);
    const nlohmann::json& l_jMusic = m_oTuning.m_jBattleJson.contains(toms::field::g_pszMusic) ? m_oTuning.m_jBattleJson[toms::field::g_pszMusic] : m_oTuning.m_jBattleJson;
    if (const std::string l_strKey = m_oMusic.f_Track(l_oS); !l_strKey.empty() && l_strKey != m_oAudio.f_MusicKey())
        m_oAudio.f_PlayMusic(l_strKey, l_jMusic.value(toms::field::g_pszVolume, 0.5f), m_oMusic.f_FadeInMs(), m_oMusic.f_InSecondPart());
    const bool l_bIntroduced = m_oCs.m_iBossIntroMs > 0 || m_oCs.m_iBossIntroFoe >= 0 || m_oCs.m_iHeroIntroMs > 0;
    const sMusicNow l_oN = m_oMusic.f_Update(l_iDtMs, l_bIntroduced, f_PlayerHpPct() / 100.0f, m_oCs.m_bActive);
    m_oAudio.f_SetMusicMood(l_oN.m_fLevel, l_oN.m_bDull);
    if (l_oN.m_bHeartbeat) m_oAudio.f_Play(m_oMusic.f_Heartbeat());
}

void toms::cBattleSystem::f_PlayResultMusic(bool l_bWon) {
    const std::string l_strKey = m_oMusic.f_Result(l_bWon);
    if (l_strKey.empty()) return;
    const auto l_itMusic = m_oTuning.m_jBattleJson.find(toms::field::g_pszMusic);
    m_oAudio.f_StopMusic(l_itMusic != m_oTuning.m_jBattleJson.end() && l_itMusic->is_object() ? l_itMusic->value(toms::field::g_pszResultFadeOutMs, 250) : 250);
    m_oAudio.f_Play(l_strKey);
    f_BattleEvent(toms::battle_event::g_pszResultPiece, -1, -1, l_bWon ? 1 : 0);
}
