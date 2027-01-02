// battle_system_moment.cpp -- game_moment.cpp's code, part of cBattleSystem (see battle_system.h).
#include "battle_system.h"
#include "entrance_names.h"
#include "screen_size.h"
#include "tower_names.h"

#include "Audio.h"
#include "attack_moment.h"
#include "battle_rules.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "field_keys.h"   // toms::field: every data field by its constant
#include "game_content.h"
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "actor_cast.h"
#include "game_settings.h"
#include "localization.h"
#include "render_iface.h"
#include "text_keys.h"   // toms::<GROUP>_TEXT: every line of text by its key
#include "tower_state.h"
#include "ui_state.h"

#include <json.hpp>

#include <algorithm>

// Set once (f_LoadAssets): the beat's rules and its events
void toms::cBattleSystem::f_SetUpAttackMoment(const nlohmann::json& l_jBattle) {
    m_oAttackMoment.f_LoadRules(l_jBattle.value(toms::field::g_pszAttackMoment, nlohmann::json::object()));
    f_SetUpCommands();   // (the command menu: battle_system_commands.cpp)
    m_oPlaces.f_SetRows(l_jBattle.value(toms::field::g_pszStages3d, nlohmann::json::array()));
    m_oPlaces.f_SetReal([this] { return m_oCast.f_Real(); });   // (docs/engine/34)
    m_oMusic.f_SetRules(l_jBattle.value(toms::field::g_pszMusic, nlohmann::json::object()));
    m_oVoice.f_SetRules(l_jBattle.value(toms::field::g_pszHeroVoice, nlohmann::json::object()));
    m_oMemory.f_SetRules(toms::f_MemoryRulesFromJson(l_jBattle.value(toms::field::g_pszMemory, nlohmann::json())));
    m_oBossShow.f_SetRules(l_jBattle.value(toms::field::g_pszFeelFx, nlohmann::json::object()).value(toms::field::g_pszBossIntro, nlohmann::json::object()));
    m_oMaterials.f_SetRules(l_jBattle.value(toms::field::g_pszMaterials, nlohmann::json::object()), l_jBattle.value(toms::field::g_pszVoices, nlohmann::json::object()));
    m_oAttackMoment.f_SetOnEvent([this](const toms::sMomentEvent& l_oE) { f_OnAttackMomentEvent(l_oE); });
}

bool toms::cBattleSystem::f_UseAttackMoment(int l_iFoe) const {
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size() || m_oCs.m_oSkill.m_bOn) return false;
    if (f_TutorialStepNow()) return false;   // the trial fight's lessons keep their own guard
    const sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    if (l_oF.m_bPowered) return false;   // a special has its own rundown
    const toms::sMoveDef& l_oM = m_oTuning.m_oMoves.f_Get(l_oF.m_strMove);
    const bool l_bPlain = l_oM.m_eKind != toms::eMoveKind::Guard && l_oM.m_strShape.empty() && l_oM.m_strGuardPlay.empty();
    return m_oAttackMoment.f_Wanted(l_bPlain);
}

void toms::cBattleSystem::f_StartAttackMoment(int l_iFoe) {
    const nlohmann::json* l_pAttacks = nullptr;   // the monster's enemies.json "attacks"
    const auto l_itT = m_oData.m_mapEnemyTpl.find(m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strId);
    if (l_itT != m_oData.m_mapEnemyTpl.end() && l_itT->second.contains(toms::field::g_pszAttacks)) l_pAttacks = &l_itT->second[toms::field::g_pszAttacks];
    const toms::sMomentStart l_oS = m_oAttackMoment.f_Start(l_iFoe, l_pAttacks, m_oMoveRng, m_oSettings.m_bReduceEffects, m_oCs.m_vFoes[(size_t)l_iFoe].m_iVolleyHit,
                                                          m_oTuning.m_oMoves.f_Get(m_oCs.m_vFoes[(size_t)l_iFoe].m_strMove).m_iHits);   // (each hit of several has its own beat)
    // the player's attack stops: a play running is cut off, its hits so far counting (Q128); a held pull is let go
    if (m_oCs.m_oTouch.f_Running()) {
        if (m_oCs.m_bTouchPaid) {
            const int l_iIndex = m_oCs.m_oTouch.f_Index(), l_iHits = m_oCs.m_oTouch.f_Result().m_iHits;
            m_oCs.m_oTouch.f_EndNow();
            f_TouchPlayed(l_iIndex, l_iHits);
        } else m_oCs.m_oTouch.f_CancelHold();
    } else if (f_AttackRunning()) f_InterruptCombo(l_iFoe);
    m_oBView.m_bTouchHeld = false;
    m_oCs.m_iGuardAtMs = -1;
    // (the camera goes close to it itself, for the whole beat: f_StepCloseup)
    m_oCs.m_fCamZoom = 1.0f;
    m_oCs.m_iCamMs = m_oCs.m_iCamMsMax = 0;
    m_oCs.m_iCamOn = l_iFoe;
    m_oCs.m_strCamMove.clear();
    m_oCs.m_fCamPan = 0.0f;
    f_BattleEvent(toms::battle_event::g_pszMoment, l_iFoe, -1, l_oS.m_iAnswerMs, m_oAttackMoment.f_State().m_strAnswer);
}

// A hit of a move of several is over, dodged or not: the next one comes after its gap. False: that was the last
bool toms::cBattleSystem::f_NextHitComes(int l_iFoe) {
    sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    const toms::sMoveDef& l_oM = m_oTuning.m_oMoves.f_Get(l_oF.m_strMove);
    if (l_oF.m_iVolleyHit + 1 >= l_oM.m_iHits) { l_oF.m_iVolleyHit = 0; return false; }
    l_oF.m_iVolleyHit++;
    l_oF.m_iVolleyMs = l_oM.f_GapBefore(l_oF.m_iVolleyHit);
    return true;
}

// Something has to be dodged or guarded now: heard, whatever shows it (the owner, 2027-01-02)
void toms::cBattleSystem::f_PromptSound(int l_iFoe) { f_PlayFoeSound(l_iFoe, m_oAttackMoment.f_Word(toms::field::g_pszPromptSound)); }

void toms::cBattleSystem::f_StepAttackMoment(int l_iDtMs) {
    const int l_iFoe = m_oAttackMoment.f_State().m_iFoe;
    const bool l_bGone = !m_oCs.m_bActive || l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size();
    m_oAttackMoment.f_Step(l_iDtMs, l_bGone, !l_bGone && m_oCs.m_vFoes[(size_t)l_iFoe].f_Down());
    f_StepBeatActor(l_iDtMs);   // (its figure winds up, then strikes)
}

void toms::cBattleSystem::f_OnAttackMomentEvent(const toms::sMomentEvent& l_oE) {
    switch (l_oE.m_eKind) {
        case toms::eMomentEvent::Sound: m_oAudio.f_Play(l_oE.m_pszName); break;
        case toms::eMomentEvent::Feel: f_FeelMoment(l_oE.m_pszName); break;
        case toms::eMomentEvent::Impact: {   // the hit lands (or is dodged): resolved with the answer
            if (l_oE.m_iOutcome == 1) { f_PopWord(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszWordBlock), -1, toms::pop_style::g_pszBlock); f_FeelMoment(toms::moment::g_pszBlock); }
            if (l_oE.m_iOutcome == 2) { f_PopWord(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszWordParry), -1, toms::pop_style::g_pszParry); f_FeelMoment(toms::moment::g_pszParry); }
            if (l_oE.m_iOutcome == 1 || l_oE.m_iOutcome == 2) f_PlayerLook(toms::state::g_pszParry);
            if (m_oTower.m_oClimb.m_bOn && (l_oE.m_iOutcome == 2 || l_oE.m_iOutcome == 3)) m_oTower.m_oClimb.m_iPerfects++;   // a climb's perfects (27 §3.1)
            m_oCs.m_iMomentOutcome = l_oE.m_iOutcome;
            m_oCs.m_fMomentDamage = l_oE.m_fShare;
            m_oCs.m_strMomentClip = m_oAttackMoment.f_State().m_strClip;   // a boss's own animation for this attack
            f_ResolveEnemyClockFire(l_oE.m_iFoe);   // its look, its effects, the damage (or "Dodged!"), its next move
            m_oCs.m_iMomentOutcome = -1;
            m_oCs.m_fMomentDamage = 1.0f;
            m_oCs.m_strMomentClip.clear();
            break;
        }
        case toms::eMomentEvent::Prompt: f_PromptSound(l_oE.m_iFoe); break;
        case toms::eMomentEvent::WindUp:   // it gathers strength: a growl, light drawn in
            f_PlayFoeVoice(l_oE.m_iFoe, toms::foe_voice::g_pszReady);
            [[fallthrough]];
        case toms::eMomentEvent::Gather: f_PlayBattleFx(m_oAttackMoment.f_Word(toms::field::g_pszWindFx), l_oE.m_iFoe); break;
        case toms::eMomentEvent::Tell:   // about to come: a flash, a ring of a bell
            f_PlayBattleFx(m_oAttackMoment.f_Word(toms::field::g_pszTellFx), l_oE.m_iFoe);
            f_PlayFoeSound(l_oE.m_iFoe, m_oAttackMoment.f_Word(toms::field::g_pszTellSound));
            break;
        case toms::eMomentEvent::End:   // the result shown: the camera goes back, the fight goes on
            m_oCs.m_iCamMs = std::min(m_oCs.m_iCamMs, l_oE.m_iBackMs);
            m_oCs.m_iCamMsMax = std::max(m_oCs.m_iCamMsMax, m_oCs.m_iCamMs);
            break;
    }
}

bool toms::cBattleSystem::f_MomentAsks() const { return m_oAttackMoment.f_On() && m_oAttackMoment.f_State().f_Answering(); }

void toms::cBattleSystem::f_MomentUi(toms::sUiBattle& l_oB) const {
    if (!m_oAttackMoment.f_On()) return;
    toms::sMomentUiFrame l_oF;
    l_oF.m_v4FoeBox = f_FighterBox(m_oAttackMoment.f_State().m_iFoe);
    const glm::vec2 l_v2Screen = toms::f_ScreenSize(m_pRen);
    l_oF.m_fWidth = l_v2Screen.x;
    l_oF.m_fHeight = l_v2Screen.y;
    l_oF.m_fnTr = [this](const char* l_pszKey) { return m_oLocale.f_Tr(l_pszKey); };
    m_oAttackMoment.f_BuildUi(l_oF, l_oB);
}
