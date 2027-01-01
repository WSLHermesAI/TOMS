// town_view.cpp -- see town_view.h.
#include "town_view.h"

#include "Audio.h"
#include "actor_cast.h"
#include "field_keys.h"
#include "game_art.h"
#include "game_helpers.h"
#include "game_settings.h"
#include "localization.h"
#include "owned_gear.h"
#include "render_iface.h"
#include "res_keys.h"
#include "screen_size.h"
#include "text_keys.h"
#include "town_labels.h"
#include "town_names.h"
#include "town_work_book.h"
#include "ui_names.h"
#include "ui_state.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace toms {
namespace {
constexpr float g_fDragFrom = 10.0f;           // design pixels: less is a tap
constexpr float g_fTurnPerPx = 0.0055f, g_fTiltPerPx = 0.004f, g_fKeyTurn = 1.9f;   // radians
constexpr float g_fArrived = 0.06f;
constexpr float g_fWalkIn = 2.5f;              // metres: the last of a way he walks
constexpr float g_fZoomPress = 2.0f;           // a press of + or - is so many turns of the wheel
}  // namespace

void cTownView::f_Load(const nlohmann::json& l_jFile, const nlohmann::json& l_jPeople, std::function<bool(const std::string&)> l_fnHasFile) {
    m_jWhole = l_jFile;
    m_strBuilt.clear();
    m_jFile = l_jFile.is_object() ? cTownWorkBook::f_BuiltTown(l_jFile, m_fnFlag) : l_jFile;
    m_strStageFor.clear();
    m_bOpen = false;
    m_iGrownAt = -1;
    m_oCrowd.f_Load(l_jPeople);
    if (!m_jFile.is_object()) { m_oPlan.f_Load(nlohmann::json()); return; }
    m_bWebLocked = m_jFile.value(field::g_pszWebLocked, false);
    m_bFiles = true;
    for (const auto& l_jM : m_jFile.value(field::g_pszModels, nlohmann::json::object())) m_bFiles = m_bFiles && l_fnHasFile(l_jM.value(field::g_pszModel, std::string()));
    m_oPlan.f_Load(m_jFile);
    m_oCamera.f_Load(m_jFile.value(field::g_pszCamera, nlohmann::json::object()));
    const nlohmann::json l_jHero = m_jFile.value(field::g_pszHero, nlohmann::json::object());
    m_fSpeed = l_jHero.value(field::g_pszSpeed, 3.6f);
    m_fWalkSpeed = l_jHero.value(field::g_pszWalkSpeed, m_fSpeed);
    m_fRunAfter = l_jHero.value(field::g_pszRunAfterMs, 0) / 1000.0f;
    m_fHeroHeight = l_jHero.value(field::g_pszHeight, 1.6f);
    m_fHeroShadow = l_jHero.value(field::g_pszShadow, 0.45f);
    m_strWeapon = l_jHero.value(field::g_pszWeapon, std::string());
    m_v2Hero = m_oPlan.f_Start();
}

void cTownView::f_Grow(bool l_bFresh) {
    const bool l_bCame = m_oCrowd.f_Read();
    const int l_iAt = cTownPlan::f_Stage(m_jFile, m_oCrowd.f_Rescued());
    const std::string l_strBuilt = cTownWorkBook::f_BuiltKey(m_jWhole, m_fnFlag);   // what the board's quests built (docs/gameplay/50 §4)
    const bool l_bGrown = l_iAt != m_iGrownAt || l_strBuilt != m_strBuilt;
    if (l_strBuilt != m_strBuilt) { m_strBuilt = l_strBuilt; m_jFile = cTownWorkBook::f_BuiltTown(m_jWhole, m_fnFlag); m_strStageFor.clear(); }
    if (l_bGrown) {   // another plan: its walls, roads and areas, and what can be walked made again from it
        m_iGrownAt = l_iAt;
        m_oPlan.f_Load(m_jFile, l_iAt);
        f_Stop();
        if (!m_oPlan.f_Free(m_v2Hero)) m_v2Hero = m_oPlan.f_Start();
    }
    if (l_bGrown || l_bCame || l_bFresh) m_oCrowd.f_Enter(m_oPlan, l_bFresh || !m_bOpen, l_bGrown, m_v2Hero + glm::vec2(std::sin(m_fFace), -std::cos(m_fFace)) * 4.0f);
}

void cTownView::f_Stop() {
    m_vWay.clear();
    m_iGoingTo = -1;
    if (m_iTalkTo >= 0) m_oCrowd.f_Hold(-1);
    m_iTalkTo = -1;
}

void cTownView::f_SetOpen(bool l_bOpen) {
    if (l_bOpen == m_bOpen || (l_bOpen && (!f_Has() || f_Locked()))) return;
    m_bOpen = l_bOpen;
    if (l_bOpen && !f_FilesHere() && m_fnAsk) m_fnAsk();   // (the box shows until they are here: file_gate.h)
    f_Stop();
    m_iTalking = -1;
    m_v2Way = glm::vec2(0.0f);
    m_v3Held = glm::ivec3(0);
    m_bPressed = false;
    if (l_bOpen) { m_oCrowd.f_Seed((uint32_t)m_dClockMs + 1u); f_Grow(true); }   // (another day in the streets each time)
    if (l_bOpen) m_oCamera.f_Start(false, m_fFace);   // the whole town first (docs/gameplay/39 §4.3)
}

void cTownView::f_SwitchView() {
    m_oCamera.f_Look(!m_oCamera.f_OnHero(), m_fFace);
    m_oAudio.f_Play(key::g_pszSfxConfirmClick);
}

bool cTownView::f_Event(const std::string& l_strName, int l_iArg) {
    if (l_strName == ui::g_pszMainTown) {
        if (f_Has() && !f_Locked()) { f_SetOpen(true); m_oAudio.f_Play(key::g_pszSfxConfirmClick); }
        return true;
    }
    if (!m_bOpen) return false;
    if (l_strName == ui::g_pszMainTownView) { f_SwitchView(); return true; }
    if (l_strName == ui::g_pszMainTownZoom) { m_oCamera.f_Zoom((float)l_iArg * g_fZoomPress); m_oAudio.f_Play(key::g_pszSfxConfirmClick); return true; }
    if (l_strName == ui::g_pszMainTownGo) { f_GoTo(l_iArg); return true; }   // a place's sign
    if (l_strName == ui::g_pszMainTownTalk) { f_GoTalk(l_iArg); return true; }   // a person's name or words
    if (l_strName == ui::g_pszMainTownEnter) { f_EnterNear(); return true; }
    if (l_strName == ui::g_pszMainTownLeave) { f_SetOpen(false); m_oAudio.f_Play(key::g_pszSfxCloseUi); return true; }
    return false;
}

const nlohmann::json* cTownView::f_RuinOf(const std::string& l_strAct) const { return f_Has() && !f_Locked() ? cTownWorkBook::f_RuinOf(m_jWhole, l_strAct, m_fnFlag) : nullptr; }

void cTownView::f_FillUi(sUiMain& l_oM) const {
    l_oM.m_bTownHas = f_Has();
    l_oM.m_bTownLocked = f_Locked();
    l_oM.m_strTownLabel = m_oLocale.f_Tr(TOWER_TEXT::g_pszTown);
    l_oM.m_bTown = m_bOpen;
    if (!m_bOpen) return;
    l_oM.m_strTownViewLabel = m_oLocale.f_Tr(f_OnHero() ? TOWER_TEXT::g_pszTownSeeAll : TOWER_TEXT::g_pszTownSeeHero);
    l_oM.m_bTownNearer = m_oCamera.f_CanZoom(true);
    l_oM.m_bTownFarther = m_oCamera.f_CanZoom(false);
    l_oM.m_strTownLeaveLabel = m_oLocale.f_Tr(TOWER_TEXT::g_pszTownLeave);
    l_oM.m_strTownHint = m_oLocale.f_Tr(f_OnHero() ? TOWER_TEXT::g_pszTownHintHero : TOWER_TEXT::g_pszTownHintAll);
    const int l_iNear = m_oPlan.f_DoorNear(m_v2Hero), l_iWho = m_oCrowd.f_Near(m_v2Hero);
    if (l_iWho >= 0) l_oM.m_strTownEnter = game_detail::f_TrParam(m_oLocale.f_Tr(TOWER_TEXT::g_pszTownTalk), field::g_pszName, m_oCrowd.f_Name(l_iWho));
    else if (l_iNear >= 0) l_oM.m_strTownEnter = game_detail::f_TrParam(m_oLocale.f_Tr(TOWER_TEXT::g_pszTownEnter), field::g_pszName, m_oLocale.f_Tr(m_oPlan.f_Plots()[(size_t)l_iNear].m_strName.c_str()));
    if (!m_bShown) return;
    cTownLabels l_oLabels(glm::vec2((float)m_pRen->f_Width(), (float)m_pRen->f_Height()), m_bPhone);
    for (size_t l_nI = 0; l_nI < m_oPlan.f_Plots().size(); l_nI++) {   // the signs over the places, and the hero's mark on the whole town
        const sTownPlot& l_oP = m_oPlan.f_Plots()[l_nI];
        glm::vec2 l_v2At;
        if (l_oP.m_strName.empty() || !f_ToScreen(f_OnHero() ? glm::vec3(glm::mix(l_oP.m_v2Door.x, l_oP.m_v2At.x, 0.25f), 3.1f, glm::mix(l_oP.m_v2Door.y, l_oP.m_v2At.y, 0.25f)) : glm::vec3(l_oP.m_v2At.x, l_oP.m_fHeight + 0.4f, l_oP.m_v2At.y), l_v2At)) continue;   // (near: over its door)
        if (f_OnHero() && glm::length(l_oP.m_v2Door - m_v2Hero) > 20.0f) continue;
        if (!l_oLabels.f_Sign(l_v2At) && f_OnHero()) continue;   // (on the whole town every place keeps its sign: it is a button)
        const std::string l_strName = m_oLocale.f_Tr(l_oP.m_strName.c_str());
        l_oM.m_vTownSigns.push_back({l_oP.m_bBuilt ? l_strName : game_detail::f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszRuinSign), field::g_pszName, l_strName), l_v2At.x, l_v2At.y, (int)l_nI, false});
    }
    glm::vec2 l_v2At;
    if ((!f_OnHero() || !m_oHero3D.f_On()) && f_ToScreen(glm::vec3(m_v2Hero.x, m_fHeroHeight + 0.3f, m_v2Hero.y), l_v2At) && l_oLabels.f_Mark(l_v2At)) l_oM.m_vTownSigns.push_back({m_oLocale.f_Tr(TOWER_TEXT::g_pszTownYou), l_v2At.x, l_v2At.y, -1, true});
    if (m_iTalking < 0) m_oCrowd.f_FillUi(l_oM, f_LookNow(), m_v2Hero, l_oLabels);
}

// ---- the player ----

void cTownView::f_Hold(int l_iDx, int l_iDy, int l_iTurn) { m_v3Held = glm::ivec3(l_iDx, l_iDy, l_iTurn); }

void cTownView::f_Pointer(int l_iPhase, float l_fPx, float l_fPy) {
    const glm::vec2 l_v2At(l_fPx, l_fPy);
    if (l_iPhase == 0) { m_bPressed = true; m_bDragged = false; m_v2PressAt = m_v2LastAt = l_v2At; return; }
    if (!m_bPressed) return;
    if (l_iPhase == 1) {
        if (!m_bDragged && glm::length(l_v2At - m_v2PressAt) < g_fDragFrom) return;
        m_bDragged = true;
        // the camera goes the finger's way (the owner, 2026-12-27); Settings > Controls, reversed: the town follows the finger
        const float l_fWay = m_oSettings.m_bSwipeReversed ? -1.0f : 1.0f;
        m_oCamera.f_Turn((l_v2At.x - m_v2LastAt.x) * l_fWay * g_fTurnPerPx, (l_v2At.y - m_v2LastAt.y) * g_fTiltPerPx);
        m_v2LastAt = l_v2At;
        return;
    }
    m_bPressed = false;
    if (!m_bDragged) f_Tap(l_fPx, l_fPy);
}

// A tap: on a building with a door, he goes in; else he walks to that ground
void cTownView::f_Tap(float l_fPx, float l_fPy) {
    if (!m_bShown || !m_pRen || m_v2Device.x <= 0.0f || m_v2Device.y <= 0.0f) return;
    const glm::vec2 l_v2Dev(m_v4Design.x + l_fPx / (float)m_pRen->f_Width() * m_v4Design.z, m_v4Design.y + l_fPy / (float)m_pRen->f_Height() * m_v4Design.w);
    const glm::vec4 l_v4P = glm::inverse(m_mat4ViewProj) * glm::vec4(l_v2Dev.x / m_v2Device.x * 2.0f - 1.0f, 1.0f - l_v2Dev.y / m_v2Device.y * 2.0f, 0.5f, 1.0f);
    const glm::vec3 l_v3Eye = m_oCamera.f_View().m_v3Eye, l_v3Dir = glm::normalize(glm::vec3(l_v4P) / l_v4P.w - l_v3Eye);
    const int l_iWho = m_oCrowd.f_Under(glm::vec2(l_fPx, l_fPy), f_LookNow());
    if (l_iWho >= 0) { f_GoTalk(l_iWho); return; }
    float l_fAt = 0.0f;
    const int l_iHit = m_oPlan.f_Hit(l_v3Eye, l_v3Dir, l_fAt);
    f_Stop();
    if (l_iHit >= 0) f_GoTo(l_iHit);
    else if (l_v3Dir.y < -1e-3f) {
        const glm::vec3 l_v3G = l_v3Eye + l_v3Dir * (l_v3Eye.y / -l_v3Dir.y);
        m_vWay = m_oPlan.f_Way(m_v2Hero, glm::vec2(l_v3G.x, l_v3G.z));
    }
}

void cTownView::f_GoTo(int l_iPlot) {
    if (l_iPlot < 0 || l_iPlot >= (int)m_oPlan.f_Plots().size() || m_oPlan.f_Plots()[(size_t)l_iPlot].m_strAct.empty()) return;
    f_Stop();
    m_vWay = m_oPlan.f_Way(m_v2Hero, m_oPlan.f_Plots()[(size_t)l_iPlot].m_v2Door);
    m_iGoingTo = l_iPlot;
}

void cTownView::f_EnterNear() {
    const int l_iWho = m_oCrowd.f_Near(m_v2Hero);
    if (l_iWho >= 0) f_Talk(l_iWho);
    else f_GoIn(m_oPlan.f_DoorNear(m_v2Hero));
}

void cTownView::f_GoTalk(int l_iWho) {
    f_Stop();
    if (!m_oCrowd.f_IsOut(l_iWho)) return;
    m_iTalkTo = l_iWho;   // (they wait: f_Hold)
    m_fTalkWay = 0.0f;
    m_oCrowd.f_Hold(l_iWho);
}

void cTownView::f_Talk(int l_iWho) {
    f_Stop();
    if (!m_oCrowd.f_IsOut(l_iWho)) return;
    const glm::vec2 l_v2To = m_oCrowd.f_At(l_iWho) - m_v2Hero;
    if (glm::dot(l_v2To, l_v2To) > 1e-6f) m_fFace = std::atan2(l_v2To.x, -l_v2To.y);
    m_iTalking = l_iWho;
    m_oCrowd.f_Hold(l_iWho);   // they stand by until the talk is over
    if (m_fnOnTalk) m_fnOnTalk(m_oCrowd.f_Person(l_iWho).m_strPlace, m_oCrowd.f_Person(l_iWho).m_strId);
}

void cTownView::f_GoIn(int l_iPlot) {
    if (l_iPlot < 0) return;
    f_Stop();
    if (m_fnOnEnter) m_fnOnEnter(m_oPlan.f_Plots()[(size_t)l_iPlot].m_strAct);
}

void cTownView::f_KeepReady(int l_iDtMs) {
    if (m_bOpen || !f_Has() || f_Locked() || (m_fReadIn -= (float)l_iDtMs / 1000.0f) > 0.0f) return;
    m_fReadIn = 1.0f;
    f_Grow(false);
}

float cTownView::f_Pace(bool l_bKeys, float l_fDt) {
    float l_fLeft = l_bKeys ? 1e6f : 0.0f;
    if (!l_bKeys) {
        glm::vec2 l_v2From = m_v2Hero;
        for (const glm::vec2& l_v2P : m_vWay) { l_fLeft += glm::length(l_v2P - l_v2From); l_v2From = l_v2P; }
    }
    m_fGoing = l_bKeys || !m_vWay.empty() ? m_fGoing + l_fDt : 0.0f;
    if (m_fGoing <= 0.0f) return m_fPace = 0.0f;
    const float l_fWant = m_fGoing > m_fRunAfter && l_fLeft > g_fWalkIn ? m_fSpeed : m_fWalkSpeed;
    if (m_fPace <= 0.0f) m_fPace = m_fWalkSpeed * 0.5f;
    m_fPace += (l_fWant - m_fPace) * std::min(1.0f, l_fDt * 5.0f);
    return m_fPace;
}

void cTownView::f_Update(int l_iDtMs, bool l_bFree) {
    m_v2Way = glm::vec2(0.0f);
    m_dClockMs += l_iDtMs;
    if (!m_bOpen) return;
    const float l_fDt = std::min(l_iDtMs, 100) / 1000.0f;
    if (l_bFree && m_iTalking >= 0) { m_oCrowd.f_Met(m_iTalking); m_iTalking = -1; }   // the talk is over
    if (l_bFree && (m_fReadIn -= l_fDt) <= 0.0f) { m_fReadIn = 1.0f; f_Grow(false); }
    m_oCrowd.f_Update(l_fDt, m_v2Hero);   // the town lives on behind a talk
    if (!l_bFree) { m_bPressed = false; return; }
    if (m_iTalkTo >= 0) {   // up to the person, who may still have moved
        if (!m_oCrowd.f_IsOut(m_iTalkTo)) f_Stop();
        else if (glm::length(m_oCrowd.f_At(m_iTalkTo) - m_v2Hero) < cTownFolk::m_fTalkNear * 0.8f) { f_Talk(m_iTalkTo); return; }
        else if ((m_fTalkWay -= l_fDt) <= 0.0f) { m_fTalkWay = 0.5f; m_vWay = m_oPlan.f_Way(m_v2Hero, m_oCrowd.f_At(m_iTalkTo)); }
    }
    if (m_v3Held.z != 0) m_oCamera.f_Turn((float)m_v3Held.z * g_fKeyTurn * l_fDt, 0.0f);
    glm::vec2 l_v2Step(0.0f);
    const bool l_bKeys = m_v3Held.x != 0 || m_v3Held.y != 0;
    const float l_fPace = f_Pace(l_bKeys, l_fDt);
    if (l_bKeys) {   // the keys: up is away from the camera
        f_Stop();
        l_v2Step = m_oCamera.f_OnMap(glm::normalize(glm::vec2((float)m_v3Held.x, (float)-m_v3Held.y))) * l_fPace * l_fDt;
    } else if (!m_vWay.empty()) {
        const glm::vec2 l_v2To = m_vWay.front() - m_v2Hero;
        const float l_fFar = glm::length(l_v2To);
        if (l_fFar > 1e-4f) l_v2Step = l_v2To / l_fFar * std::min(l_fFar, l_fPace * l_fDt);
    }
    if (glm::dot(l_v2Step, l_v2Step) > 0.0f) {
        const glm::vec2 l_v2New = m_oPlan.f_Walk(m_v2Hero, l_v2Step);
        const bool l_bMoved = glm::length(l_v2New - m_v2Hero) > 1e-5f;
        m_v2Hero = l_v2New;
        if (l_bMoved) m_v2Way = glm::normalize(l_v2Step);
        else m_vWay.clear();
        const float l_fOff = std::remainder(std::atan2(l_v2Step.x, -l_v2Step.y) - m_fFace, 6.2831853f);
        m_fFace += l_fOff * std::min(1.0f, l_fDt * 14.0f);
    }
    if (!m_vWay.empty() && glm::length(m_vWay.front() - m_v2Hero) < g_fArrived) {
        m_vWay.erase(m_vWay.begin());
        if (m_vWay.empty()) f_GoIn(m_iGoingTo);
    }
}

// ---- the host ----

bool cTownView::f_FilesHere() const {   // (a stage asked for before its files is not tried again)
    if (!m_fnHere) return true;
    if (!m_bHere) m_bHere = m_fnHere();
    return m_bHere;
}

static const nlohmann::json g_jNone;
const nlohmann::json& cTownView::f_Stage() const { return m_bOpen && f_FilesHere() ? f_StageNow() : g_jNone; }
const nlohmann::json& cTownView::f_StageAhead() const { return f_Has() && !f_Locked() && m_iGrownAt >= 0 && f_FilesHere() ? f_StageNow() : g_jNone; }

glm::vec3 cTownView::f_SceneSpot(const nlohmann::json& l_jSpots) const {
    for (const nlohmann::json& l_jS : l_jSpots)
        if (cTownPlan::f_Stands(l_jS, m_oCrowd.f_Rescued())) return {l_jS[field::g_pszAt][0].get<float>(), 0.03f, l_jS[field::g_pszAt][1].get<float>()};
    return {m_oPlan.f_Start().x, 0.03f, m_oPlan.f_Start().y};
}

const nlohmann::json& cTownView::f_StageNow() const {
    const std::string l_strFor = std::to_string(m_iGrownAt) + ":" + m_strBuilt;   // how big it is, and which houses stand: another picture only when one is built
    if (l_strFor == m_strStageFor) return m_jStage;
    const int l_iPeople = std::max(0, m_iGrownAt);
    m_strStageFor = l_strFor;
    m_vLights.clear();
    m_jStage = m_jFile.value(field::g_pszStage, nlohmann::json::object());
    nlohmann::json l_jProps = nlohmann::json::array();
    const nlohmann::json l_jModels = m_jFile.value(field::g_pszModels, nlohmann::json::object());
    auto l_fnAdd = [&](const std::string& l_strModel, const nlohmann::json& l_jAt, float l_fTurn, float l_fScale, float l_fY) {
        const auto l_itM = l_jModels.find(l_strModel);
        if (l_itM == l_jModels.end() || !l_jAt.is_array()) return;
        nlohmann::json l_jP = *l_itM;   // "model" (and "node"); "scale", "y", "turn": how it stands on the ground by itself
        const float l_fS = l_itM->value(field::g_pszScale, 1.0f) * l_fScale;
        l_jP[field::g_pszAt] = {l_jAt[0], l_itM->value(field::g_pszY, 0.0f) * l_fScale + l_fY, l_jAt[1]};
        l_jP[field::g_pszTurn] = l_itM->value(field::g_pszTurn, 0.0f) + l_fTurn;
        l_jP[field::g_pszScale] = l_fS;
        l_jP.erase(field::g_pszLights);
        l_jProps.push_back(std::move(l_jP));
        const nlohmann::json l_jLights = l_itM->value(field::g_pszLights, nlohmann::json::array());   // its lamps, its fire
        const float l_fA = glm::radians(l_fTurn);
        for (const nlohmann::json& l_jL : l_jLights) {
            const nlohmann::json& l_jP3 = l_jL[field::g_pszAt];
            const glm::vec3 l_v3P = glm::vec3(l_jP3[0].get<float>(), l_jP3[1].get<float>(), l_jP3[2].get<float>()) * l_fScale;
            sBattle3DLight l_oL;
            l_oL.m_v3Pos = {l_jAt[0].get<float>() + l_v3P.x * std::cos(l_fA) + l_v3P.z * std::sin(l_fA), l_v3P.y + l_fY, l_jAt[1].get<float>() - l_v3P.x * std::sin(l_fA) + l_v3P.z * std::cos(l_fA)};
            const nlohmann::json l_jC = l_jL.value(field::g_pszColor, nlohmann::json::array({1, 1, 1}));
            l_oL.m_v3Color = {l_jC[0].get<float>(), l_jC[1].get<float>(), l_jC[2].get<float>()};
            l_oL.m_fIntensity = l_jL.value(field::g_pszIntensity, l_oL.m_fIntensity);
            l_oL.m_fRange = l_jL.value(field::g_pszRange, l_oL.m_fRange);
            m_vLights.push_back(l_oL);
        }
    };
    l_jProps.push_back({{field::g_pszTerrain, m_oPlan.f_Terrain(m_jFile, l_iPeople)}, {field::g_pszCastShadows, false}});   // the ground, its roads and its grass
    const nlohmann::json l_jPlots = m_jFile.value(field::g_pszPlots, nlohmann::json::array()), l_jThings = m_jFile.value(field::g_pszProps, nlohmann::json::array());
    for (const nlohmann::json& l_jP : l_jPlots) {
        if (!cTownPlan::f_Stands(l_jP, l_iPeople)) continue;
        l_fnAdd(l_jP.value(field::g_pszModel, std::string()), l_jP.value(field::g_pszAt, nlohmann::json()), l_jP.value(field::g_pszTurn, 0.0f), l_jP.value(field::g_pszScale, 1.0f), l_jP.value(field::g_pszY, 0.0f));
    }
    for (const nlohmann::json& l_jP : l_jThings)
        if (cTownPlan::f_Stands(l_jP, l_iPeople)) l_fnAdd(l_jP.value(field::g_pszModel, std::string()), l_jP.value(field::g_pszAt, nlohmann::json()), l_jP.value(field::g_pszTurn, 0.0f), l_jP.value(field::g_pszScale, 1.0f), l_jP.value(field::g_pszY, 0.0f));
    m_jStage[field::g_pszProps] = std::move(l_jProps);
    m_jStage[field::g_pszShadowBounds] = {{m_oPlan.f_From().x, 0.0f, m_oPlan.f_From().y}, {m_oPlan.f_From().x + m_oPlan.f_Size().x, 14.0f, m_oPlan.f_From().y + m_oPlan.f_Size().y}};
    m_strStageKey = m_jStage.dump();
    return m_jStage;
}

sWalk3DCamera cTownView::f_Camera(float l_fDtSeconds) {
    const float l_fAspect = m_v2Device.y > 0.0f ? m_v2Device.x / m_v2Device.y : toms::f_ScreenSize(m_pRen).x / toms::f_ScreenSize(m_pRen).y;
    m_oCamera.f_Update(l_fDtSeconds, m_oPlan, m_v2Hero, m_v2Way, l_fAspect);
    return m_oCamera.f_View();
}

void cTownView::f_SetView(bool l_bOn, const glm::mat4& l_mat4ViewProj, const glm::vec2& l_v2Device, const glm::vec4& l_v4Design) {
    m_bShown = l_bOn;
    if (!l_bOn) return;
    m_mat4ViewProj = l_mat4ViewProj;
    m_v2Device = l_v2Device;
    m_v4Design = l_v4Design;
}

bool cTownView::f_ToScreen(const glm::vec3& l_v3P, glm::vec2& l_v2Out) const {
    const glm::vec4 l_v4C = m_mat4ViewProj * glm::vec4(l_v3P, 1.0f);
    if (!m_pRen || l_v4C.w <= 0.1f) return false;
    const glm::vec2 l_v2Dev((l_v4C.x / l_v4C.w * 0.5f + 0.5f) * m_v2Device.x, (0.5f - l_v4C.y / l_v4C.w * 0.5f) * m_v2Device.y);
    l_v2Out = glm::vec2((l_v2Dev.x - m_v4Design.x) / m_v4Design.z * (float)m_pRen->f_Width(), (l_v2Dev.y - m_v4Design.y) / m_v4Design.w * (float)m_pRen->f_Height());
    return l_v2Out.x > 0.0f && l_v2Out.y > 0.0f && l_v2Out.x < (float)m_pRen->f_Width() && l_v2Out.y < (float)m_pRen->f_Height();
}

std::vector<sBattle3DLight> cTownView::f_Lights(int l_iMost) const {
    const glm::vec3 l_v3At = m_oCamera.f_View().m_v3Look;
    auto l_fnFar = [&](const sBattle3DLight& l_oL) { return glm::length(glm::vec2(l_oL.m_v3Pos.x - l_v3At.x, l_oL.m_v3Pos.z - l_v3At.z)); };
    std::vector<sBattle3DLight> l_vOut = m_vLights;
    std::sort(l_vOut.begin(), l_vOut.end(), [&](const sBattle3DLight& l_oA, const sBattle3DLight& l_oB) { return l_fnFar(l_oA) < l_fnFar(l_oB); });
    if (l_iMost < 0 || (int)l_vOut.size() <= l_iMost) return l_vOut;
    const float l_fNext = l_fnFar(l_vOut[(size_t)l_iMost]);   // (one goes out slowly while the next comes nearer than it, not at once)
    l_vOut.resize((size_t)l_iMost);
    for (sBattle3DLight& l_oL : l_vOut) l_oL.m_fIntensity *= std::clamp((l_fNext - l_fnFar(l_oL)) / 2.5f, 0.0f, 1.0f);
    return l_vOut;
}

std::vector<glm::vec4> cTownView::f_Shadows() const {
    std::vector<glm::vec4> l_vOut = {glm::vec4(m_v2Hero.x, 0.05f, m_v2Hero.y, m_fHeroShadow)};
    m_oCrowd.f_AddShadows(l_vOut);
    return l_vOut;
}

sTownLook cTownView::f_LookNow() const {
    return {m_mat4ViewProj, m_oCamera.f_View().m_v3Eye, [this](const glm::vec3& l_v3P, glm::vec2& l_v2Out) { return f_ToScreen(l_v3P, l_v2Out); }, &m_oPlan, f_OnHero()};
}

void cTownView::f_Draw() {
    if (!m_bShown || !m_pRen || !m_pRen->f_SupportsWorld()) return;
    sWalkHeroFrame l_oF;
    l_oF.m_strWeapon = m_oGear.f_Equipped().m_strWeaponId;
    if (!m_oCast.f_Hero(l_oF.m_strWeapon, false)) l_oF.m_strWeapon = m_strWeapon;
    l_oF.m_strFloor = field::g_pszTown;
    l_oF.m_v3At = glm::vec3(m_v2Hero.x, 0.05f, m_v2Hero.y);
    l_oF.m_bNear = true;
    l_oF.m_bEased = l_oF.m_bTurned = true;
    l_oF.m_fFaceYaw = std::atan2(std::sin(m_fFace), -std::cos(m_fFace));
    l_oF.m_fHeight = m_fHeroHeight;
    l_oF.m_dClockMs = m_dClockMs;
    m_oHero3D.f_Draw(m_oCast, m_pRen, l_oF);
    m_oCrowd.f_Draw(f_LookNow(), m_dClockMs);
}

}  // namespace toms
