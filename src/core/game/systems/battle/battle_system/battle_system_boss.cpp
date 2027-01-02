// battle_system_boss.cpp -- part of cBattleSystem (battle_system.h): how a boss arrives and its second phase, as boss_show.h
// decides them (docs/gameplay/42_MODERN_BATTLE.md section 7). Its introduction's banner is battle_system.cpp's.
#include "battle_system.h"

#include "battle_node.h"
#include "battle_rules.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "entrance_names.h"
#include "field_keys.h"
#include "game_content.h"
#include "game_names.h"
#include "game_settings.h"
#include "localization.h"
#include "res_keys.h"
#include "text_keys.h"

#include <glm/glm.hpp>
#include <json.hpp>

#include <algorithm>
#include <string>
#include <vector>

namespace {
float f_Done(int l_iLeft, int l_iWhole) { return l_iWhole > 0 ? 1.0f - (float)l_iLeft / (float)l_iWhole : 1.0f; }
}  // namespace

// Where its arrival has brought it: away from its mark while it waits in the dark, on it once it has landed
toms::sEntrancePose toms::cBattleSystem::f_EntranceNow(int l_iFoe) const {
    if (m_oCs.m_iBossIntroFoe == l_iFoe) return m_oBossShow.f_Pose(0.0f);
    if (m_oCs.m_iRevealFoe == l_iFoe) return m_oBossShow.f_Pose(f_Done(m_oCs.m_iRevealMs, m_oCs.m_iRevealMsMax));
    return {};
}

bool toms::cBattleSystem::f_DropsIn(const std::string& l_strEnemy) const {
    const auto l_itT = m_oData.m_mapEnemyTpl.find(l_strEnemy);
    return l_itT != m_oData.m_mapEnemyTpl.end() && m_oBossShow.f_Falls(l_itT->second.value(toms::field::g_pszEntrance, std::string()));
}

// It will fall from the sky and has not yet: nothing of it is drawn
bool toms::cBattleSystem::f_FoeStillAway(int l_iFoe) const {
    return m_oCs.m_iBossIntroFoe == l_iFoe && l_iFoe >= 0 && l_iFoe < (int)m_oCs.m_vFoes.size() && f_DropsIn(m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strId);
}

// A step of its arrival: a sign on its mark as it starts; as it touches the ground, the ground shakes
void toms::cBattleSystem::f_StepEntrance(int l_iFoe, int l_iLeftBefore) {
    if (l_iLeftBefore == m_oCs.m_iRevealMsMax && !m_bNoVisuals && m_oBossShow.f_Row().is_object() && f_ActorOf(l_iFoe))
        if (const std::string l_strSign = m_oBossShow.f_Row().value(toms::field::g_pszStartFx, std::string()); !l_strSign.empty()) {
            f_StartGroundFx(l_strSign, l_iFoe, true);
            f_PlayFoeSound(l_iFoe, toms::key::g_pszSfxMonsterLaunch);
        }
    const nlohmann::json* l_pRow = m_oBossShow.f_Lands(f_Done(l_iLeftBefore, m_oCs.m_iRevealMsMax), f_Done(m_oCs.m_iRevealMs, m_oCs.m_iRevealMsMax));
    if (!l_pRow || m_bNoVisuals) return;
    f_PlayFoeSound(l_iFoe, l_pRow->value(toms::field::g_pszSound, std::string()));
    const std::vector<std::string> l_vMore = l_pRow->value(toms::field::g_pszSounds, std::vector<std::string>());
    for (const std::string& l_strSound : l_vMore) f_PlayFoeSound(l_iFoe, l_strSound);
    if (const std::string l_strFlat = l_pRow->value(toms::field::g_pszFlatFx, std::string()); !l_strFlat.empty() && f_ActorOf(l_iFoe)) {
        f_StartGroundFx(l_strFlat, l_iFoe, true);
        f_AddBattle3DFlash(l_iFoe, 0);
    }
    if (const std::string l_strFx = l_pRow->value(toms::field::g_pszFx, std::string()); !l_strFx.empty() && f_ActorOf(l_iFoe)) f_StartGroundFx(l_strFx, l_iFoe);
    if (m_oSettings.m_bReduceEffects) return;
    m_oCs.m_fShakePx = std::max(m_oCs.m_fShakePx, l_pRow->value(toms::field::g_pszShakePx, 0.0f));
    m_oCs.m_iShakeMs = m_oCs.m_iShakeMsMax = std::max(m_oCs.m_iShakeMs, l_pRow->value(toms::field::g_pszShakeMs, 450));
}

// An effect of the monster's at its feet
void toms::cBattleSystem::f_StartGroundFx(const std::string& l_strFx, int l_iFoe, bool l_bFlat) {
    toms::sFxPlace l_oP;
    l_oP.m_bWorld = true;
    l_oP.m_v3At = f_Battle3DMark(l_iFoe) + glm::vec3(0.0f, l_bFlat ? 0.03f : 0.1f, 0.0f);
    l_oP.m_bFlat = l_oP.m_bKeepSize = l_bFlat;   // lying there: as big as its monster
    if (l_bFlat) l_oP.m_fScale = std::max(0.7f, f_Battle3DHeight(l_iFoe) / 2.6f);
    f_StartWorldFx(l_strFx, l_iFoe, l_oP);
}

// A phase waits for a quiet moment: the blow that brought it about has landed, the hero's attack is over. Then the fight
// waits for its short scene: the camera on it, its shout, its new name; its new moves, its light. True: the fight waits
bool toms::cBattleSystem::f_StepBossPhase() {
    if (m_oCs.m_iPhaseOwner >= 0) {
        if (m_oCs.m_iHeroIntroMs > 0) return true;
        m_oCs.m_iPhaseOwner = -1;
        m_oCs.m_iIntroOwner = -1;
        return false;
    }
    const int l_iFoe = m_oBossShow.f_Waiting();
    if (l_iFoe < 0 || !m_oCs.m_bActive || l_iFoe >= (int)m_oCs.m_vFoes.size() || m_oCs.m_vFoes[(size_t)l_iFoe].f_Down()) return false;
    if (m_oBlows.f_Any() || f_AttackRunning() || m_oCs.m_oSkill.m_bOn || m_oCs.m_iHeroIntroMs > 0 || m_oCs.m_iHitStopMs > 0 || f_MomentOn() || f_DodgeOn()) return false;
    const nlohmann::json l_jP = m_oBossShow.f_Take();
    sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    for (const toms::sMoveChoice& l_oC : toms::f_MoveChoicesFromJson(l_jP.value(toms::field::g_pszLearn, nlohmann::json::array()))) l_oF.m_oEnemy.m_vMoves.push_back(l_oC);
    f_BattleEvent(toms::battle_event::g_pszPhase, l_iFoe, -1, 0, l_jP.value(toms::field::g_pszTitle, std::string()));
    // (from here the same with nothing drawn: the scene takes its time, or a run without pictures goes another way)
    const nlohmann::json l_jI = f_FeelFx().value(toms::field::g_pszSpecialAttack, nlohmann::json::object()).value(toms::field::g_pszIntro, nlohmann::json::object());
    const int l_iMs = std::max(300, l_jP.value(toms::field::g_pszMs, 1700));
    m_oCs.m_iPhaseOwner = m_oCs.m_iIntroOwner = l_iFoe;
    m_oCs.m_iHeroIntroMs = m_oCs.m_iHeroIntroMsMax = l_iMs;
    m_oCs.m_strHeroIntroLabel = toms::BATTLE_TEXT::g_pszPhaseLabel;
    m_oCs.m_strIntroName = m_oLocale.f_Tr(l_jP.value(toms::field::g_pszTitle, std::string()));
    f_FoeLook(l_iFoe, toms::state::g_pszPower);
    f_PlayFoeVoice(l_iFoe, toms::foe_voice::g_pszRoar);
    f_PlayFoeSound(l_iFoe, toms::key::g_pszSfxBossIntro);
    f_PlayBattleFx(l_jI.value(toms::field::g_pszFx, std::string("monster_power")), l_iFoe);
    if (const std::string l_strFx = l_jP.value(toms::field::g_pszFx, std::string()); !l_strFx.empty() && f_ActorOf(l_iFoe)) f_StartGroundFx(l_strFx, l_iFoe);
    const bool l_bReduced = m_oSettings.m_bReduceEffects;
    const float l_fZoom = l_jI.value(toms::field::g_pszZoom, 1.45f);
    m_oCs.m_fCamZoom = l_bReduced ? 1.0f + (l_fZoom - 1.0f) * 0.4f : l_fZoom;
    m_oCs.m_iCamMs = m_oCs.m_iCamMsMax = l_iMs;
    m_oCs.m_iCamOn = l_iFoe;
    m_oCs.m_strCamMove = "low";
    m_oCs.m_fCamDeg = -l_jI.value(toms::field::g_pszDeg, 12.0f);
    m_oCs.m_fCamPan = std::clamp(l_jI.value(toms::field::g_pszPan, 0.85f), 0.0f, 1.0f);
    if (!l_bReduced) {
        m_oCs.m_fShakePx = std::max(m_oCs.m_fShakePx, 12.0f);
        m_oCs.m_iShakeMs = m_oCs.m_iShakeMsMax = std::max(m_oCs.m_iShakeMs, 700);
    }
    return true;
}

// A boss met again: a tap ends its introduction
void toms::cBattleSystem::f_SkipBossIntro() {
    if (!m_oBossShow.f_MetBefore() || m_oCs.m_iBossIntroMs <= 0) return;
    m_oCs.m_iBossIntroMs = std::min(m_oCs.m_iBossIntroMs, 1);
    m_oCs.m_iCamMs = std::min(m_oCs.m_iCamMs, 200);
}
