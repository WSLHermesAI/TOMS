// battle_system_dodge.cpp -- part of cBattleSystem (battle_system.h): a boss's ultimate is dodged by a small game (docs/gameplay/57_DODGE_GAMES.md).
// Its rules are dodge_game.h's; here the fight starts it in the place of the danger cells, plays what it says (effects, sounds, his
// running), draws the rocks and turns the camera. It over, the ultimate comes at once with the damage it left (sFoe::m_fDodgeShare).
#include "battle_system.h"

#include "actor3d.h"
#include "actor_cast.h"
#include "audio.h"
#include "battle_cells.h"
#include "battle_node.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "dodge_game.h"
#include "dodge_names.h"
#include "field_keys.h"
#include "fx_place.h"
#include "game_names.h"
#include "game_settings.h"
#include "localization.h"
#include "render_iface.h"
#include "res_keys.h"
#include "scene_view.h"
#include "text_keys.h"
#include "ui_state.h"
#include "ultimate_show.h"

#include <glm/glm.hpp>
#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <string>

namespace {
constexpr float g_fRockFront = 1.05f;      // metres from his lane to the rocks, toward the monster
constexpr float g_fRockTall = 1.95f;
constexpr float g_fEyeBack = 5.6f, g_fEyeUp = 3.1f, g_fLaneShown = 3.5f;   // the camera behind him; metres to each side it must show
constexpr int g_iChargeMs = 520;
constexpr int g_iPieces = 9, g_iPiecesMs = 1500;   // of a rock that breaks
}  // namespace

void toms::cBattleSystem::f_SetUpDodge(const nlohmann::json& l_jFile) {
    m_upDodge->f_Load(l_jFile);
    m_upDodge->f_SetOnEvent([this](toms::eDodgeEvent l_eE, int l_iN) { f_OnDodge(l_eE, l_iN); });
}

bool toms::cBattleSystem::f_DodgeOn() const { return m_upDodge->f_On(); }

// A fight starts: none running; the rocks' files asked for when a monster here has a game with them
void toms::cBattleSystem::f_ReadyDodge() {
    m_upDodge->f_Stop();
    m_vDodgeRocks.clear();
    bool l_bRocks = false;
    for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes)
        for (const toms::sMoveChoice& l_oC : l_oF.m_oEnemy.m_vMoves)
            if (const toms::sDodgeDef* l_pD = m_upDodge->f_Find(l_oC.m_strId)) l_bRocks = l_bRocks || l_pD->m_eKind == toms::eDodgeKind::Hide;
    if (l_bRocks) for (const char* l_pszRock : toms::dodge_actor::g_arrRocks) m_oCast.f_Ready(m_oCast.f_Book().f_Find(l_pszRock));
}

// True: its move has a game and it begins now (false: the lit cells, as every other special)
bool toms::cBattleSystem::f_StartDodge(int l_iFoe) {
    sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    const nlohmann::json l_jS = f_FeelFx().value(toms::field::g_pszSpecialAttack, nlohmann::json::object());
    if (f_DodgeOn() || f_TutorialStepNow() || l_jS.value(toms::field::g_pszOff, false) || !m_upDodge->f_Find(l_oF.m_strMove)) return false;
    f_StartFoePower(l_iFoe, false);   // it gathers its power while he plays; a friend's warning is more time
    const int l_iExtra = std::max(0, l_oF.m_iPowerMs - std::max(0, l_jS.value(toms::field::g_pszPowerMs, 3500)));
    l_oF.m_iPowerMs = 0;
    m_oCs.m_oTouch.f_CancelHold();
    m_oBView.m_bTouchHeld = false;
    m_oCs.m_iGuardAtMs = -1;
    m_oCs.m_fCamZoom = 1.0f;
    m_oCs.m_iCamMs = m_oCs.m_iCamMsMax = 0;
    m_oCs.m_strCamMove.clear();
    m_iDodgeChargeMs = 0;
    m_vDodgeRocks.clear();
    m_upDodge->f_Start(l_iFoe, l_oF.m_strMove, (uint32_t)m_oMoveRng(), l_iExtra);
    const toms::eDodgeKind l_eK = m_upDodge->f_Kind();
    f_PromptSound(l_iFoe);
    f_BattleEvent(toms::battle_event::g_pszDodgeGame, l_iFoe, -1, l_iExtra,
                  l_eK == toms::eDodgeKind::Mash ? toms::dodge_kind::g_pszMash : l_eK == toms::eDodgeKind::Draw ? toms::dodge_kind::g_pszDraw : toms::dodge_kind::g_pszHide);
    return true;
}

// Every frame, the fight waiting or not
void toms::cBattleSystem::f_StepDodge(int l_iDtMs) {
    if (!m_upDodge->f_On() && !m_upDodge->f_Away() && m_upDodge->f_RocksUp() <= 0.0f) return;
    if (!m_oCs.m_bActive) { m_upDodge->f_Stop(); m_vDodgeRocks.clear(); return; }
    if (m_pRen) m_upDodge->f_SetScreen({(float)m_pRen->f_Width(), (float)m_pRen->f_Height()});
    if (m_upDodge->f_On()) {
        bool l_bA = false, l_bC = false;   // his lane on the screen: a tap says where to run
        const glm::vec2 l_v2A = f_Battle3DToDesign(f_DodgeLaneAt(-1.0f, 0.0f), l_bA), l_v2C = f_Battle3DToDesign(f_DodgeLaneAt(1.0f, 0.0f), l_bC);
        if (f_SceneOn() && l_bA && l_bC) m_upDodge->f_SetLane((l_v2A.x + l_v2C.x) * 0.5f, (l_v2C.x - l_v2A.x) * 0.5f);
        else if (m_pRen) m_upDodge->f_SetLane((float)m_pRen->f_Width() * 0.5f, (float)m_pRen->f_Width() / 7.0f);
        m_iDodgeChargeMs -= l_iDtMs;
        if (m_iDodgeChargeMs <= 0 && m_upDodge->f_Foe() < (int)m_oCs.m_vFoes.size()) {
            m_iDodgeChargeMs = g_iChargeMs;
            f_PlayBattleFx(f_FeelFx().value(toms::field::g_pszSpecialAttack, nlohmann::json::object()).value(toms::field::g_pszChargeFx, std::string("monster_charge")), m_upDodge->f_Foe());
        }
    } else {   // the ultimate has struck and its show is over: he goes back to his spot
        bool l_bComing = m_oCs.m_iIntroFoeFire >= 0 || f_UltimateShown() || f_HeroDown() || m_oCs.m_bLosePending;
        for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) l_bComing = l_bComing || (!l_oF.f_Down() && l_oF.m_fDodgeShare >= 0.0f);
        if (!l_bComing) m_upDodge->f_Release();
    }
    m_upDodge->f_Step(l_iDtMs);
}

void toms::cBattleSystem::f_OnDodge(toms::eDodgeEvent l_eE, int l_iN) {
    const int l_iFoe = m_upDodge->f_Foe();
    switch (l_eE) {
        case toms::eDodgeEvent::Tap: m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick, 0.9f + 0.6f * m_upDodge->f_Progress(), 0.7f); break;
        case toms::eDodgeEvent::Corner: m_oAudio.f_Play(toms::key::g_pszSfxWandHint, 0.9f + 0.1f * (float)l_iN); break;
        case toms::eDodgeEvent::Shape: m_oAudio.f_Play(toms::key::g_pszSfxComboReady); break;
        case toms::eDodgeEvent::Launch:
            f_FoeLook(l_iFoe, toms::state::g_pszAttack);
            f_DodgeWaveFx(l_iFoe, false);
            f_PromptSound(l_iFoe);
            break;
        case toms::eDodgeEvent::Struck:
            f_BattleEvent(toms::battle_event::g_pszDodgeWave, l_iFoe, -1, 1);
            f_DodgeWaveFx(l_iFoe, true);
            f_FeelMoment(toms::moment::g_pszHurt);
            if (m_oBView.m_upHero && m_oBView.m_upHero->f_Has(toms::state::g_pszHurt)) f_SetBattleRigState(toms::state::g_pszHurt, true);
            break;
        case toms::eDodgeEvent::Shelter:
            if (m_upDodge->f_On()) {
                f_BattleEvent(toms::battle_event::g_pszDodgeWave, l_iFoe, -1, 0);
                m_iDodgeTook = l_iN;
                f_DodgeWaveFx(l_iFoe, true);
                m_iDodgeTook = -1;
            }
            f_BreakRockFx(l_iN);
            break;
        case toms::eDodgeEvent::Result:
            m_oAudio.f_Play(l_iN ? toms::key::g_pszSfxBattleParry : toms::key::g_pszSfxBattleMiss);
            if (l_iN && m_upDodge->f_Kind() == toms::eDodgeKind::Mash) f_FeelMoment(toms::moment::g_pszParry);
            break;
        case toms::eDodgeEvent::End: f_EndDodge(); break;
    }
}

// The ultimate comes now: its introduction and its show (f_StartFoeIntro), then the hit with what the game left of it
void toms::cBattleSystem::f_EndDodge() {
    for (sCombatState::sFoe& l_oF : m_oCs.m_vFoes) {
        if (l_oF.f_Down() || !l_oF.m_bPowered || l_oF.m_fDodgeShare >= 0.0f || !m_upDodge->f_Find(l_oF.m_strMove)) continue;
        l_oF.m_fDodgeShare = m_upDodge->f_Share();
        l_oF.m_iClockMs = l_oF.m_iMoveMs;
        f_BattleEvent(toms::battle_event::g_pszDodgeGameEnd, (int)(&l_oF - m_oCs.m_vFoes.data()), -1, (int)std::lround(100.0f * l_oF.m_fDodgeShare));
    }
}

void toms::cBattleSystem::f_DodgeStruck() { m_upDodge->f_BreakShelter(); }

// ---- what is seen ----

// His lane: across the line from the monster to his spot, its right the screen's right from behind him
glm::vec3 toms::cBattleSystem::f_DodgeLaneAt(float l_fAlong, float l_fFront) const {
    const glm::vec3 l_v3Home = f_Battle3DHeroHome();
    const int l_iFoe = m_upDodge->f_On() ? m_upDodge->f_Foe() : m_oCs.m_iTarget;
    const glm::vec3 l_v3Foe = f_Battle3DMark(std::clamp(l_iFoe, 0, std::max(0, (int)m_oCs.m_vFoes.size() - 1)));
    glm::vec3 l_v3To(l_v3Foe.x - l_v3Home.x, 0.0f, l_v3Foe.z - l_v3Home.z);
    l_v3To = glm::length(l_v3To) > 1e-3f ? glm::normalize(l_v3To) : glm::vec3(0.0f, 0.0f, -1.0f);
    return l_v3Home + glm::vec3(-l_v3To.z, 0.0f, l_v3To.x) * l_fAlong + l_v3To * l_fFront;
}

glm::vec3 toms::cBattleSystem::f_DodgeStep() const { return m_upDodge->f_HeroX() == 0.0f ? glm::vec3(0.0f) : f_DodgeLaneAt(m_upDodge->f_HeroX(), 0.0f) - f_Battle3DHeroHome(); }

bool toms::cBattleSystem::f_DodgeRuns(float& l_fYaw) const {
    if (m_upDodge->f_Moving() == 0) return false;
    const glm::vec3 l_v3Way = (f_DodgeLaneAt(1.0f, 0.0f) - f_DodgeLaneAt(0.0f, 0.0f)) * (float)m_upDodge->f_Moving();
    l_fYaw = std::atan2(l_v3Way.x, l_v3Way.z);
    return true;
}

// A wave of the ultimate's own magic, smaller: on its way, then where it strikes
void toms::cBattleSystem::f_DodgeWaveFx(int l_iFoe, bool l_bLands) {
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    const toms::sUltimateDef* l_pD = m_upUltimate->f_Find(m_oCs.m_vFoes[(size_t)l_iFoe].m_strMove);
    if (!l_pD) return;
    const int l_iHitMs = m_upUltimate->f_HitMs();
    for (const toms::sUltimateCue& l_oC : l_pD->m_vCues) {
        const bool l_bWay = !l_oC.m_bSound && (l_oC.m_eWhere == toms::eUltimateWhere::Way || l_oC.m_eWhere == toms::eUltimateWhere::Sky);
        const bool l_bHit = l_oC.m_iAtMs == l_iHitMs && !l_bWay;
        if (l_bLands ? l_bHit : l_bWay) f_PlayUltimateCue(l_oC, l_iFoe, 0.6f);
    }
}

void toms::cBattleSystem::f_BreakRockFx(int l_iRock) {
    m_oAudio.f_Play(toms::key::g_pszSfxHitStone3);
    if (!f_SceneOn() || l_iRock < 0 || l_iRock >= (int)m_upDodge->f_Rocks().size()) return;
    toms::sFxPlace l_oP;
    l_oP.m_bWorld = l_oP.m_bKeepSize = true;
    l_oP.m_v3At = f_DodgeLaneAt(m_upDodge->f_Rocks()[(size_t)l_iRock].m_fX, g_fRockFront) + glm::vec3(0.0f, g_fRockTall * 0.45f, 0.0f);
    l_oP.m_fScale = 0.9f;
    f_StartWorldFx("mat_stone", -1, l_oP);   // name-ok
}

glm::vec3 toms::cBattleSystem::f_StrikeFeet() const {
    const int l_iRock = m_iDodgeTook >= 0 ? m_iDodgeTook : m_upDodge->f_Away() ? m_upDodge->f_RockAt(m_upDodge->f_HeroX()) : -1;
    return l_iRock < 0 ? f_Battle3DHeroFeet() : f_DodgeLaneAt(m_upDodge->f_Rocks()[(size_t)l_iRock].m_fX, g_fRockFront + 0.2f);
}

// A rock that broke: its pieces fly off, tumble and fall through the ground
void toms::cBattleSystem::f_DrawRockPieces(toms::cActor3D& l_oRock, const glm::vec3& l_v3At, int l_iMs) {
    const float l_fT = (float)l_iMs / 1000.0f;
    for (int l_iK = 0; l_iK < g_iPieces; l_iK++) {
        const float l_fA = 2.4f * (float)l_iK, l_fTall = g_fRockTall * (0.16f + 0.05f * (float)(l_iK % 4)), l_fOut = 1.5f + 0.5f * (float)(l_iK % 3);
        glm::vec3 l_v3P = l_v3At + glm::vec3(std::cos(l_fA), 0.0f, std::sin(l_fA)) * (0.2f + l_fOut * l_fT);
        l_v3P.y += g_fRockTall * (0.10f + 0.10f * (float)(l_iK % 8)) + (2.6f + 0.5f * (float)(l_iK % 3)) * l_fT - 6.5f * l_fT * l_fT;
        if (l_v3P.y < -l_fTall * 1.5f) continue;
        l_oRock.f_SetTilt({(3.0f + (float)(l_iK % 4)) * l_fT + l_fA, 2.0f * l_fT});
        l_oRock.f_Stand(l_v3P, l_fA, l_fTall);
        l_oRock.f_Draw(m_pRen, glm::vec4(1.0f));
    }
    l_oRock.f_SetTilt({0.0f, 0.0f});
}

void toms::cBattleSystem::f_DrawDodgeRocks() {
    const std::vector<toms::sDodgeRock>& l_vR = m_upDodge->f_Rocks();
    const float l_fUp = m_upDodge->f_RocksUp();
    if (l_vR.empty() || l_fUp <= 0.0f || !m_pRen) return;
    m_vDodgeRocks.resize(l_vR.size());
    for (size_t l_nI = 0; l_nI < l_vR.size(); l_nI++) {
        if (l_vR[l_nI].m_iBrokenMs > g_iPiecesMs) continue;
        if (!m_vDodgeRocks[l_nI]) {
            const toms::sActorDef* l_pDef = m_oCast.f_Book().f_Find(toms::dodge_actor::g_arrRocks[l_nI % std::size(toms::dodge_actor::g_arrRocks)]);
            if (m_oCast.f_Ready(l_pDef)) m_vDodgeRocks[l_nI] = m_oCast.f_Make(*l_pDef);
            if (!m_vDodgeRocks[l_nI]) continue;
        }
        if (l_vR[l_nI].m_bBroken) { f_DrawRockPieces(*m_vDodgeRocks[l_nI], f_DodgeLaneAt(l_vR[l_nI].m_fX, g_fRockFront), l_vR[l_nI].m_iBrokenMs); continue; }
        const glm::vec3 l_v3Way = f_DodgeLaneAt(0.0f, 1.0f) - f_DodgeLaneAt(0.0f, 0.0f);
        const float l_fEase = l_fUp * l_fUp * (3.0f - 2.0f * l_fUp);   // out of the ground, and back into it
        m_vDodgeRocks[l_nI]->f_Stand(f_DodgeLaneAt(l_vR[l_nI].m_fX, g_fRockFront) - glm::vec3(0.0f, (1.0f - l_fEase) * g_fRockTall * 1.1f, 0.0f),
                                     std::atan2(l_v3Way.x, l_v3Way.z) + 0.25f * ((float)l_nI - 1.0f), g_fRockTall);
        m_vDodgeRocks[l_nI]->f_Draw(m_pRen, glm::vec4(1.0f));
    }
}

void toms::cBattleSystem::f_DodgeShadows(std::vector<glm::vec4>& l_vOut) const {
    for (const toms::sDodgeRock& l_oR : m_upDodge->f_Rocks())
        if (!l_oR.m_bBroken && m_upDodge->f_RocksUp() > 0.3f) l_vOut.push_back(glm::vec4(f_DodgeLaneAt(l_oR.m_fX, g_fRockFront), 0.8f * m_upDodge->f_RocksUp()));
}

// Running from rock to rock: from behind and above him, the lane across the screen and the monster beyond it
void toms::cBattleSystem::f_ApplyDodge(sBattle3DCamera& l_oC, const glm::vec2& l_v2Device, const glm::vec4& l_v4Canvas) const {
    if (m_upDodge->f_Rocks().empty() || l_v2Device.y <= 0.0f || l_v4Canvas.z <= 0.0f) return;
    const float l_fUp = m_upDodge->f_RocksUp(), l_fK = l_fUp * l_fUp * (3.0f - 2.0f * l_fUp);
    if (l_fK <= 0.0f) return;
    const float l_fWider = std::max(1.0f, l_v2Device.y / l_v4Canvas.z), l_fBack = g_fEyeBack * (1.0f + 0.35f * (l_fWider - 1.0f));
    const glm::vec3 l_v3Eye = f_DodgeLaneAt(0.0f, -l_fBack) + glm::vec3(0.0f, g_fEyeUp * (1.0f + 0.25f * (l_fWider - 1.0f)), 0.0f);
    const glm::vec3 l_v3Look = f_DodgeLaneAt(0.0f, 1.6f) + glm::vec3(0.0f, 1.25f, 0.0f);
    const float l_fAcross = g_fLaneShown / l_fBack * l_v2Device.y / l_v4Canvas.z;   // the whole lane on the canvas, however narrow
    const float l_fFov = std::clamp(glm::degrees(2.0f * std::atan(l_fAcross)), 42.0f, 84.0f);
    l_oC.m_v3Eye = glm::mix(l_oC.m_v3Eye, l_v3Eye, l_fK);
    l_oC.m_v3Look = glm::mix(l_oC.m_v3Look, l_v3Look, l_fK);
    l_oC.m_fFovYDeg = glm::mix(l_oC.m_fFovYDeg, l_fFov, l_fK);
}

void toms::cBattleSystem::f_DodgeUi(toms::sUiBattle& l_oB) const {
    toms::sDodgeUiFrame l_oF;
    l_oF.m_v4FoeBox = f_FighterBox(m_upDodge->f_Foe());
    l_oF.m_fnTr = [this](const char* l_pszKey) { return m_oLocale.f_Tr(l_pszKey); };
    for (const toms::sDodgeRock& l_oR : m_upDodge->f_Rocks()) {
        bool l_bOk = false;
        const glm::vec2 l_v2At = f_Battle3DToDesign(f_DodgeLaneAt(l_oR.m_fX, g_fRockFront) + glm::vec3(0.0f, g_fRockTall, 0.0f), l_bOk);
        if (f_SceneOn() && l_bOk) l_oF.m_vRocks.push_back(l_v2At);
    }
    m_upDodge->f_BuildUi(l_oF, l_oB);
}
