// battle_system_ultimate.cpp -- part of cBattleSystem (battle_system.h): a boss's ultimate (docs/gameplay/56_BOSS_ULTIMATES.md). What it
// plays and when is ultimate_show.h's; here the fight starts it, draws its effects, turns the camera to it and lights the place.
#include "battle_system.h"

#include "actor3d.h"
#include "battle_cells.h"
#include "battle_node.h"
#include "battle_rules.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "dodge_game.h"
#include "field_keys.h"
#include "fx_place.h"
#include "game_names.h"
#include "game_settings.h"
#include "localization.h"
#include "particle_fx.h"
#include "res_keys.h"
#include "resource.h"
#include "resource_types.h"
#include "scene_view.h"
#include "text_keys.h"
#include "ultimate_show.h"

#include <glm/glm.hpp>
#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace {
constexpr float g_fLowHp = 0.45f;   // badly hurt: at most this share of its HP
constexpr int g_iScreenBackMs = 250;   // the battle's own screen comes back this long before the show is over
}  // namespace

toms::cBattleSystem::cBattleSystem(const sData& l_oD) : sBattleSystemData(l_oD), m_upUltimate(std::make_unique<toms::cUltimateShow>()), m_upDodge(std::make_unique<toms::cDodgeGame>()) {
    m_upUltimate->f_SetOnCue([this](const toms::sUltimateCue& l_oC) { f_OnUltimateCue(l_oC); });
}

toms::cBattleSystem::~cBattleSystem() = default;

void toms::cBattleSystem::f_SetUpUltimates(const nlohmann::json& l_jFile) { m_upUltimate->f_Load(l_jFile); }

std::string toms::cBattleSystem::f_UltimateOf(int l_iFoe) const {
    for (const toms::sMoveChoice& l_oC : m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_vMoves) if (m_upUltimate->f_Find(l_oC.m_strId)) return l_oC.m_strId;
    return {};
}

void toms::cBattleSystem::f_ReadyUltimates() {
    m_upUltimate->f_Stop();
    m_bUltimateLands = false;
    f_ReadyDodge();
    bool l_bAny = false;
    for (int l_iI = 0; l_iI < (int)m_oCs.m_vFoes.size(); l_iI++) l_bAny = l_bAny || !f_UltimateOf(l_iI).empty();
    if (!l_bAny) m_spUltimateFx.reset();
    else if (!m_spUltimateFx && m_upRes) {
        m_spUltimateFx = m_upRes->f_Get<toms::res::cParticleRes>(toms::key::g_pszFxUltimates);
        if (!m_spUltimateFx->f_Ok()) m_spUltimateFx.reset();
    }
}

bool toms::cBattleSystem::f_UltimateDue(int l_iFoe) {
    sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    if (l_oF.m_bUltimateLow || l_oF.m_iHp <= 0 || (float)l_oF.m_iHp > g_fLowHp * (float)l_oF.m_oEnemy.m_iHp) return false;
    const std::string l_strMove = f_UltimateOf(l_iFoe);
    if (l_strMove.empty() || l_strMove == l_oF.m_strMove) return false;   // (not twice running: the time after)
    return l_oF.m_bUltimateLow = true;
}

// A boss opens with its special (the owner, 2026-11-28: "after its introduction it casts its magic at once"; docs/gameplay/27
// §3.3, Q133): its first move is its ultimate (docs/gameplay/56), else its first special (a move with a danger shape), its MP enough for it, its wind-up short, so
// its cells light as soon as the introduction ends. battle.json "bossOpensWithSpecial" (default on), "openerMs".
void toms::cBattleSystem::f_BossOpener(int l_iFoe) {
    if (!m_oTuning.m_jBattleJson.value(toms::field::g_pszBossOpensWithSpecial, true) || f_TutorialStepNow()) return;
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    const std::string l_strUltimate = f_UltimateOf(l_iFoe);
    for (const toms::sMoveChoice& l_oC : l_oF.m_oEnemy.m_vMoves) {
        const toms::sMoveDef& l_oM = m_oTuning.m_oMoves.f_Get(l_oC.m_strId);
        if (l_oM.m_strShape.empty() || (!l_strUltimate.empty() && l_oC.m_strId != l_strUltimate)) continue;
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
    f_PlayFoeSound(l_iFoe, l_jI.value(toms::field::g_pszSound, std::string(toms::key::g_pszSfxBossIntro)));
    if (f_StartUltimate(l_iFoe)) return;   // a boss's own: everything after this is its show's
    f_FoeLook(l_iFoe, toms::state::g_pszPower);
    f_PlayBattleFx(l_jI.value(toms::field::g_pszFx, std::string("monster_power")), l_iFoe);
    const bool l_bReduced = m_oSettings.m_bReduceEffects;
    const float l_fZoom = l_jI.value(toms::field::g_pszZoom, 1.45f);
    m_oCs.m_fCamZoom = l_bReduced ? 1.0f + (l_fZoom - 1.0f) * 0.4f : std::max(1.01f, l_fZoom);
    m_oCs.m_iCamMs = m_oCs.m_iCamMsMax = l_iMs;
    m_oCs.m_iCamOn = l_iFoe;
    m_oCs.m_strCamMove = "low";
    m_oCs.m_fCamDeg = l_jI.value(toms::field::g_pszDeg, 12.0f);
    m_oCs.m_fCamPan = std::clamp(l_jI.value(toms::field::g_pszPan, 0.85f), 0.0f, 1.0f);
}

// Its introduction is the start of its show: the fight waits until it strikes, seen or not (a run without pictures takes as long)
bool toms::cBattleSystem::f_StartUltimate(int l_iFoe) {
    const std::string& l_strMove = m_oCs.m_vFoes[(size_t)l_iFoe].m_strMove;
    const toms::sUltimateDef* l_pD = m_upUltimate->f_Find(l_strMove);
    if (!l_pD) return false;
    const toms::cActor3D* l_pA = f_ActorOf(l_iFoe);
    const bool l_bClip = l_pA && l_pA->f_Has(l_pD->m_strClip);
    m_upUltimate->f_Start(l_iFoe, l_strMove, l_bClip ? l_pA->f_Def().f_HitMs(l_pD->m_strClip) : 0);
    if (!l_bClip || l_pA->f_Def().f_HitMs(l_pD->m_strClip) < m_upUltimate->f_HitMs()) f_FoeLook(l_iFoe, toms::state::g_pszPower);   // (its own clip comes later, or never)
    m_oCs.m_iCamMs = m_oCs.m_iCamMsMax = 0;
    m_oCs.m_fCamZoom = 1.0f;
    m_oCs.m_strCamMove.clear();
    if (m_oSettings.m_bReduceEffects) {   // no flying camera: a little nearer, that is all
        m_oCs.m_iCamMs = m_oCs.m_iCamMsMax = m_upUltimate->f_HitMs();
        m_oCs.m_fCamZoom = 1.18f;
        m_oCs.m_iCamOn = l_iFoe;
    }
    return true;
}

void toms::cBattleSystem::f_StepUltimate(int l_iDtMs) {
    if (!m_upUltimate->f_On()) return;
    const int l_iFoe = m_upUltimate->f_Foe();
    if (l_iFoe >= (int)m_oCs.m_vFoes.size()) { m_upUltimate->f_Stop(); return; }
    m_upUltimate->f_Step(m_oCs.m_iHitStopMs > 0 ? 0 : l_iDtMs);   // (the blow's own freeze holds its picture too)
    if (!m_upUltimate->f_On() || !m_upUltimate->f_ClipDue()) return;
    const toms::cActor3D* l_pA = f_ActorOf(l_iFoe);
    if (l_pA && l_pA->f_Has(m_upUltimate->f_Now().m_strClip)) m_oBView.m_vFoeRigs[(size_t)l_iFoe].m_strRequest = m_upUltimate->f_Now().m_strClip;
}

void toms::cBattleSystem::f_OnUltimateCue(const toms::sUltimateCue& l_oC) { f_PlayUltimateCue(l_oC, m_upUltimate->f_Foe(), 1.0f); }

void toms::cBattleSystem::f_PlayUltimateCue(const toms::sUltimateCue& l_oC, int l_iFoe, float l_fScale) {
    if (m_bNoVisuals || l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    if (l_oC.m_bSound) { f_PlayFoeSound(l_iFoe, l_oC.m_strName); return; }
    if (!f_SceneOn() || !m_spUltimateFx) return;
    const glm::vec3 l_v3Foe = f_Battle3DMark(l_iFoe), l_v3Hero = l_oC.m_bFlat ? f_Battle3DHeroFeet() : f_StrikeFeet();
    const float l_fFoe = f_Battle3DHeight(l_iFoe), l_fHero = f_Battle3DHeight(-1);
    const float l_fAt = l_oC.m_eWhere == toms::eUltimateWhere::Foe ? 0.0f : l_oC.m_eWhere == toms::eUltimateWhere::Way ? l_oC.m_fShare : 1.0f;
    toms::sFxPlace l_oP;
    l_oP.m_bWorld = l_oP.m_bKeepSize = true;
    l_oP.m_bFlat = l_oC.m_bFlat;
    l_oP.m_v3At = glm::mix(l_v3Foe, l_v3Hero, l_fAt) + glm::vec3(0.0f, l_oC.m_bFlat ? 0.03f : l_oC.m_fUp * glm::mix(l_fFoe, l_fHero, l_fAt), 0.0f);
    l_oP.m_fScale = l_fScale * l_oC.m_fScale * (l_oC.m_eWhere == toms::eUltimateWhere::Foe ? std::max(0.6f, l_fFoe / 3.0f) : 1.0f);
    f_StartWorldFx(l_oC.m_strName, l_iFoe, l_oP);   // (the monster's own: gone with it)
}

// The fight's own view fades into the show's and back; a narrow screen sees as much across as a square one
void toms::cBattleSystem::f_ApplyUltimate(sBattle3DCamera& l_oC, const glm::vec2& l_v2Device, const glm::vec4& l_v4Canvas) const {
    const int l_iFoe = m_upUltimate->f_Foe();
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size() || m_oSettings.m_bReduceEffects) return;
    const toms::sUltimateView l_oV = m_upUltimate->f_View({f_Battle3DMark(l_iFoe), f_Battle3DHeroFeet(), f_Battle3DHeight(l_iFoe), f_Battle3DHeight(-1)});
    if (l_oV.m_fWeight <= 0.0f) return;
    const float l_fTan = std::tan(glm::radians(l_oV.m_fFovYDeg) * 0.5f);
    const float l_fWider = l_v4Canvas.z > 0.0f && l_v4Canvas.w > 0.0f ? std::max({1.0f, l_v2Device.y / l_v4Canvas.z, l_v2Device.y / l_v4Canvas.w}) : 1.0f;
    const float l_fFov = std::min(100.0f, glm::degrees(2.0f * std::atan(l_fTan * l_fWider)));
    l_oC.m_v3Eye = glm::mix(l_oC.m_v3Eye, l_oV.m_v3Eye, l_oV.m_fWeight);
    glm::vec3 l_v3Look = l_oV.m_v3Look;
    l_v3Look.y -= glm::length(l_v3Look - l_oV.m_v3Eye) * l_fTan * 0.5f * (l_fWider - 1.0f);   // a tall screen: the boss over the banner, less empty sky
    l_oC.m_v3Look = glm::mix(l_oC.m_v3Look, l_v3Look, l_oV.m_fWeight);
    l_oC.m_fFovYDeg = glm::mix(l_oC.m_fFovYDeg, l_fFov, l_oV.m_fWeight);
}

void toms::cBattleSystem::f_UltimateLight(std::vector<sBattle3DLight>& l_vOut) const {
    const int l_iFoe = m_upUltimate->f_Foe();
    const float l_fK = m_upUltimate->f_Light();
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size() || l_fK <= 0.01f) return;
    const float l_fAt = m_upUltimate->f_Waits() ? 0.15f : 0.85f;   // round it while it gathers, at him as it strikes
    sBattle3DLight l_oL;
    l_oL.m_v3Pos = glm::mix(f_Battle3DMark(l_iFoe), f_Battle3DHeroFeet(), l_fAt) + glm::vec3(0.0f, 1.3f, 0.5f);
    l_oL.m_v3Color = m_upUltimate->f_Now().m_v3Light;
    l_oL.m_fIntensity = 42.0f * l_fK;
    l_oL.m_fRange = 11.0f;
    l_vOut.push_back(l_oL);
}

bool toms::cBattleSystem::f_UltimateShown() const { return m_upUltimate->f_On() && m_upUltimate->f_NowMs() < m_upUltimate->f_ShowMs() - g_iScreenBackMs; }
