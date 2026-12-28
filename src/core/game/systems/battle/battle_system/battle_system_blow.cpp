// battle_system_blow.cpp -- the hero's blow lands (docs/gameplay/42 §6.1; part of cBattleSystem, see battle_system.h): everything
// that says "hit" comes with the contact, in one frame. When a blow lands is blow_queue.h's; what it is, sHeroBlow.
#include "battle_system.h"

#include "Audio.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "field_keys.h"
#include "game_content.h"
#include "game_names.h"
#include "game_settings.h"
#include "actor3d.h"
#include "fx_place.h"

#include <glm/glm.hpp>
#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <utility>

nlohmann::json toms::cBattleSystem::f_BlowRules() const { return m_oTuning.m_jBattleJson.value(toms::field::g_pszBlow, nlohmann::json::object()); }

// How long until the clip the hero has just started touches the monster (his clip says; in an auto-play run and its replay always battle.json's time, so both go the same way)
int toms::cBattleSystem::f_ContactMs() const {
    if (m_bNoVisuals) return 0;   // (nobody looks: an auto-play run)
    if (!m_bFixedTimes && f_ActorOf(-1) && m_oBView.m_iBlowInMs > 0) return m_oBView.m_iBlowInMs;
    return m_oTuning.m_iHitNumberDelayMs;
}

void toms::cBattleSystem::f_StartBlow(const toms::sHeroBlow& l_oB, int l_iMs) {
    if (l_iMs > 0) m_oBView.m_iBlowInMs = std::max(m_oBView.m_iBlowInMs, l_iMs);   // (the monster falls no sooner)
    m_oBlows.f_Add(l_oB.m_iFoe, l_oB.m_iDamage, l_iMs, [this, l_oB] { f_LandBlow(l_oB); });
}

void toms::cBattleSystem::f_StepBlows(int l_iDtMs) {
    if (!(m_oCs.m_bActive || m_oCs.m_bWon || m_oCs.m_iResultPauseMs > 0)) { m_oBlows.f_Clear(); return; }
    m_oBlows.f_Update(m_bFixedTimes ? l_iDtMs : f_ClipDt(-1, l_iDtMs));   // the hero's clip's own time: with his blade and his arrow
}

void toms::cBattleSystem::f_LandBlow(const toms::sHeroBlow& l_oB) {
    if (l_oB.m_iFoe < 0 || l_oB.m_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    m_oBView.m_iBlowsLanded++;
    if (l_oB.m_bArrow && f_ActorOf(-1) && !m_bNoVisuals) {   // (a test asks: the arrow arrives in the same frame)
        m_oBView.m_iArrowBlows++;
        if (m_oBView.m_iArrowBlows != m_oBView.m_iArrowsLanded) m_oBView.m_iBlowsOffTime++;
    }
    if (!l_oB.m_strFeel.empty()) f_FeelMoment(l_oB.m_strFeel);
    f_PlayHitFx(l_oB.m_strFx, l_oB.m_iFoe);
    f_PlayHitFx(l_oB.m_strSpray, l_oB.m_iFoe, l_oB.m_fSprayScale);
    f_PlayHitFx(l_oB.m_strSlash, l_oB.m_iFoe, l_oB.m_fSlashScale, l_oB.m_fSlashDeg);
    f_PlayHitFx(l_oB.m_strBurst, l_oB.m_iFoe, l_oB.m_fBurstScale);
    if (!l_oB.m_strSound.empty()) m_oAudio.f_Play(l_oB.m_strSound, l_oB.m_fPitch, l_oB.m_fVolume);
    if (l_oB.m_bNumber) f_ShowDamage(l_oB.m_iDamage, l_oB.m_iFoe, l_oB.m_strStyle);
    if (l_oB.m_iDamage > 0) f_HitMaterial(l_oB.m_iFoe, l_oB.m_strStyle);
    if (l_oB.m_iDamage > 0) f_RecoilFoe(l_oB.m_iFoe, l_oB.m_strStyle, l_oB.m_strSlash.empty() ? 90.0f : l_oB.m_fSlashDeg);
}

std::string toms::cBattleSystem::f_FoeWord(int l_iFoe, const char* l_pszField) const {
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return {};
    const auto l_itT = m_oData.m_mapEnemyTpl.find(m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strId);
    return l_itT != m_oData.m_mapEnemyTpl.end() ? l_itT->second.value(l_pszField, std::string()) : std::string();
}

void toms::cBattleSystem::f_PlayFoeVoice(int l_iFoe, const std::string& l_strWhat) {
    if (m_bNoVisuals) return;
    std::uniform_real_distribution<float> l_oPitch(0.94f, 1.06f);
    f_PlayFoeSound(l_iFoe, m_oMaterials.f_Voice(f_FoeWord(l_iFoe, toms::field::g_pszVoice), l_strWhat), l_oPitch(m_oShakeRng) * (f_FoeIsBig(l_iFoe) ? 0.85f : 1.0f) * (l_strWhat == toms::foe_voice::g_pszReady ? 0.7f : 1.0f));   // (ready: a low growl)
}

// What it is made of answers: stone rings and throws chips, jelly splashes; a good blow makes it cry out
void toms::cBattleSystem::f_HitMaterial(int l_iFoe, const std::string& l_strStyle) {
    if (m_bNoVisuals) return;
    const toms::sMaterialHit l_oH = m_oMaterials.f_Hit(f_FoeWord(l_iFoe, toms::field::g_pszMaterial), l_strStyle);
    f_PlayHitFx(l_oH.m_strFx, l_iFoe, l_oH.m_fScale);
    std::uniform_real_distribution<float> l_oPitch(0.94f, 1.06f);
    if (!l_oH.m_strSound.empty()) m_oAudio.f_Play(l_oH.m_strSound, l_oPitch(m_oShakeRng), l_oH.m_fVolume);
    const bool l_bGood = l_strStyle == toms::pop_style::g_pszPerfect || l_strStyle == toms::pop_style::g_pszGreat;
    if (l_bGood && l_iFoe < (int)m_oCs.m_vFoes.size() && !m_oCs.m_vFoes[(size_t)l_iFoe].f_Down()) f_PlayFoeVoice(l_iFoe, toms::foe_voice::g_pszHurt);
}

// The hero's own effect where his blow touches (a monster it kills does not take it away)
void toms::cBattleSystem::f_PlayHitFx(const std::string& l_strFx, int l_iFoe, float l_fScale, float l_fDeg) {
    if (l_strFx.empty() || m_bNoVisuals) return;
    if (!f_ActorOf(l_iFoe) || !f_SceneOn()) {
        const glm::vec2 l_v2C = f_FighterCentre(l_iFoe);
        f_PlayBattleFxAt(l_strFx, l_v2C.x, l_v2C.y, false, 0, l_fScale, l_fDeg);
        return;
    }
    f_AddBattle3DFlash(l_iFoe, 0);
    toms::sFxPlace l_oP;
    l_oP.m_bWorld = true;
    l_oP.m_v3At = f_TouchPoint(l_iFoe);
    l_oP.m_fScale = l_fScale;
    l_oP.m_fTurn = l_fDeg;
    f_StartWorldFx(l_strFx, -1, l_oP);
}

// The monster gives way: a twitch, a push or a stagger, by how good the hit was; a big one less. Its colours flash white
void toms::cBattleSystem::f_RecoilFoe(int l_iFoe, const std::string& l_strStyle, float l_fCutDeg) {
    const nlohmann::json l_jB = f_BlowRules();
    if (l_iFoe >= (int)m_oBView.m_vFoeRigs.size()) return;
    if (!m_oSettings.m_bReduceEffects) m_oBView.m_vFoeRigs[(size_t)l_iFoe].m_iFlashMs = l_jB.value(toms::field::g_pszFlashMs, 0);
    toms::cActor3D* l_pA = f_ActorOf(l_iFoe);
    if (!l_pA) return;
    const nlohmann::json l_jAll = l_jB.value(toms::field::g_pszRecoil, nlohmann::json::object());
    const nlohmann::json l_jR = l_jAll.value(l_strStyle, l_jAll.value(toms::pop_style::g_pszHit, nlohmann::json::object()));
    const float l_fK = f_FoeIsBig(l_iFoe) ? l_jB.value(toms::field::g_pszBig, 0.5f) : 1.0f;
    glm::vec3 l_v3Way = f_Battle3DMark(l_iFoe) - f_HeroGround();
    l_v3Way.y = 0.0f;
    l_v3Way = glm::length(l_v3Way) > 0.01f ? glm::normalize(l_v3Way) : glm::vec3(0.0f, 0.0f, -1.0f);
    const glm::vec3 l_v3Side(-l_v3Way.z, 0.0f, l_v3Way.x);   // to the right, seen from the hero
    l_v3Way = glm::normalize(l_v3Way + l_v3Side * (0.8f * std::cos(glm::radians(l_fCutDeg))));   // a cut across pushes it across too
    l_pA->f_Knock(l_v3Way * (l_jR.value(toms::field::g_pszPushM, 0.0f) * l_fK), l_jR.value(toms::field::g_pszLeanDeg, 0.0f) * l_fK, (float)l_jR.value(toms::field::g_pszMs, 0));
}

// Where a blow from the hero touches it: its aim point, out to its skin on his side
glm::vec3 toms::cBattleSystem::f_TouchPoint(int l_iFoe) const {
    constexpr float l_fSkin = 0.26f;   // from the aim point to the skin (heights)
    const glm::vec3 l_v3At = f_Battle3DMark(l_iFoe);
    const toms::cActor3D* l_pA = f_ActorOf(l_iFoe);
    glm::vec3 l_v3P = l_pA ? l_pA->f_FxPoint() : l_v3At + glm::vec3(0.0f, f_Battle3DHeight(l_iFoe) * 0.55f, 0.0f);
    const glm::vec3 l_v3Hero = f_Battle3DHeroFeet(), l_v3Out(l_v3Hero.x - l_v3At.x, 0.0f, l_v3Hero.z - l_v3At.z);
    if (l_pA && glm::length(l_v3Out) > 0.1f) l_v3P += glm::normalize(l_v3Out) * (l_fSkin * l_pA->f_Height());
    return l_v3P;
}

int toms::cBattleSystem::f_FoeHpShown(int l_iFoe) const {
    const sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    return std::clamp(l_oF.m_iHp + m_oBlows.f_Held(l_iFoe), 0, std::max(l_oF.m_iHp, std::max(0, l_oF.m_oEnemy.m_iHp)));
}

bool toms::cBattleSystem::f_BlowsOnTime(int l_iWant) const { return m_oBView.m_iBlowsLanded == l_iWant && m_oBView.m_iBlowsOffTime == 0; }
