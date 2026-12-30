// cinema_system.cpp -- see cinema_system.h.
#include "cinema_system.h"

#include "Audio.h"
#include "actor_cast.h"
#include "battle_view_state.h"
#include "bond_names.h"
#include "cinema_names.h"
#include "field_keys.h"
#include "game_names.h"
#include "game_settings.h"
#include "localization.h"
#include "owned_gear.h"
#include "player.h"
#include "render_iface.h"
#include "res_keys.h"
#include "resource_types.h"
#include "text_keys.h"
#include "ui_names.h"
#include "ui_state.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace toms {
namespace {

constexpr float g_fSkipMs = 800.0f;        // the skip key held so long
constexpr int g_iMostWaitMs = 20000;       // files that never come: the scene goes on without them
constexpr size_t g_nSigns = 8;             // signs over heads at one time
constexpr float g_fHeroTall = 1.7f;        // the hero's height in a scene: on the floor all are as many times theirs as he is
constexpr float g_fSignLow = 0.19f;        // a sign is not higher than so much of the picture: under the upper bar

std::string f_Percent(float l_fShare) { return std::to_string((int)std::lround(std::clamp(l_fShare, 0.0f, 1.0f) * 100.0f)) + "%"; }

}  // namespace

cCinemaSystem::cCinemaSystem(const sData& l_oD) : sCinemaData(l_oD) {
    m_oCamera.f_Connect([this](const std::string& l_strWho, sSceneBody& l_oOut) { return m_oPeople.f_Where(l_strWho, l_oOut); }, [this] { return m_oPeople.f_Shown(); });
}

bool cCinemaSystem::f_CanPlay() const { return m_oBView.m_bBattle3DAllowed && m_oCast.f_On() && m_pRen && m_pRen->f_SupportsWorld(); }

bool cCinemaSystem::f_OnFloor() const {
    const sSceneStep* l_pS = m_oPlayer.f_Step();
    return l_pS && l_pS->m_bFloor;
}

bool cCinemaSystem::f_Start(const nlohmann::json& l_jScene, int l_iStep, const std::string& l_strFor) {
    sScene l_oScene = cSceneBook::f_Read(l_jScene);
    if (l_oScene.m_vSteps.empty() || !f_CanPlay()) return false;
    const nlohmann::json* l_pPlace = m_oAnswers.m_fnPlace ? m_oAnswers.m_fnPlace(l_oScene.m_strPlace) : nullptr;
    if (!l_pPlace) return false;
    m_jStage = *l_pPlace;
    m_strFor = l_strFor;
    m_bTown = l_oScene.m_strPlace == cinema_word::g_pszTown;
    m_oPeople.f_Start(l_oScene, m_oGear.f_Equipped().m_strWeaponId, m_bTown ? m_v3TownSpot : glm::vec3(0.0f));
    m_oCamera.f_Reset();
    m_bReady = m_bShown = m_bSkipKey = m_bSkipButton = false;
    m_iWaitedMs = 0;
    m_fSkipMs = m_fBlack = m_fBlackTo = m_fBlackMs = 0.0f;
    m_iFloorShots = 0;
    m_strMusicBefore = m_oAudio.f_MusicKey();
    m_oCinemaState.m_bOn = true;
    m_oCinemaState.m_bFight = false;
    if (m_oAnswers.m_fnLoadFx) m_oAnswers.m_fnLoadFx();
    m_oPeople.f_Ready(m_oCast);   // (asks for their files)
    m_bPriming = true;            // the steps before: their people end where they would
    const int l_iFirst = std::clamp(l_iStep, 0, (int)l_oScene.m_vSteps.size() - 1);
    for (int l_iS = 0; l_iS < l_iFirst; l_iS++) {
        const sSceneStep& l_oS = l_oScene.m_vSteps[(size_t)l_iS];
        int l_iAt = 0;
        for (const sSceneCue& l_oC : l_oS.m_vCues) {
            m_oPeople.f_Update((float)(l_oC.m_iAtMs - l_iAt));
            l_iAt = l_oC.m_iAtMs;
            if (l_oC.m_eTrack == eSceneTrack::Actor) m_oPeople.f_Do(l_oC.m_jData, true);
        }
        for (; l_iAt < l_oS.m_iLengthMs + 4000; l_iAt += 50) m_oPeople.f_Update(50.0f);   // (a walk is not cut short)
    }
    m_bPriming = false;
    sScenePlayerEvents l_oE;
    l_oE.m_fnCue = [this](const sSceneCue& l_oC, bool l_bQuick) { f_Cue(l_oC, l_bQuick); };
    l_oE.m_fnQuick = [this](int l_iMs, bool) { m_oPeople.f_Update((float)l_iMs); };
    l_oE.m_fnStep = [this](const sSceneStep& l_oS) { f_StepBegins(l_oS); };
    l_oE.m_fnFight = [this](const sSceneStep& l_oS) {
        if (m_oPreview.m_bOn) { m_oPlayer.f_FightWon(); return; }
        m_vWatch.clear();
        for (const auto& l_jW : l_oS.m_jData.value(field::g_pszWatch, nlohmann::json::array())) if (l_jW.is_string()) m_vWatch.push_back(l_jW.get<std::string>());
        m_oCinemaState.m_bFight = true;
        m_bShown = false;
        if (m_oAnswers.m_fnFight) m_oAnswers.m_fnFight(l_oS.m_jData[field::g_pszMonsters], m_jStage.value(field::g_pszId, std::string()));
    };
    l_oE.m_fnEnd = [this] { f_End(true); };
    l_oE.m_fnText = [this](const nlohmann::json& l_jT) { return m_oLocale.f_Field(l_jT); };
    m_oPlayer.f_Start(std::move(l_oScene), l_iFirst, std::move(l_oE));
    return true;
}

void cCinemaSystem::f_Stop() {
    m_oPlayer.f_Stop();
    m_oPeople.f_Clear();
    m_oCamera.f_Reset();
    m_oCinemaState = sCinemaState{};
    m_oPreview = sPreview{};
    m_bOwnView = m_bShown = false;
    m_jStage = nlohmann::json();
    m_bTown = false;
}

void cCinemaSystem::f_End(bool l_bSeen) {
    if (m_oPreview.m_bOn) { m_oPreview.m_bPaused = true; return; }   // (its last picture stays)
    const std::string l_strScene = m_oPlayer.f_Scene().m_strId, l_strFor = m_strFor;
    if (l_bSeen && !m_strMusicBefore.empty() && m_oAudio.f_MusicKey() != m_strMusicBefore) m_oAudio.f_StopMusic(800);   // (the floor's own begins again)
    f_Stop();
    if (m_oAnswers.m_fnEnd) m_oAnswers.m_fnEnd(l_strScene, l_strFor, l_bSeen);
}

void cCinemaSystem::f_FightOver(bool l_bWon) {
    if (!m_oCinemaState.m_bFight) return;
    if (!l_bWon) { f_End(false); return; }
    m_oCinemaState.m_bFight = false;
    m_vWatch.clear();
    m_oPlayer.f_FightWon();
}

void cCinemaSystem::f_StepBegins(const sSceneStep& l_oS) {
    if (l_oS.m_bFloor) { m_fFloorMs = 0.0f; m_strFloorAt.clear(); }
}

void cCinemaSystem::f_Music(const nlohmann::json& l_jC) {
    const int l_iMs = l_jC.value(field::g_pszMs, 1200);
    if (l_jC.value(field::g_pszStop, false)) m_oAudio.f_StopMusic(l_iMs);
    else if (const std::string l_strKey = l_jC.value(field::g_pszMusic, std::string()); !l_strKey.empty()) m_oAudio.f_PlayMusic(l_strKey, l_jC.value(field::g_pszVolume, 0.8f), l_iMs);
}

void cCinemaSystem::f_Cue(const sSceneCue& l_oC, bool l_bQuick) {
    const nlohmann::json& l_jC = l_oC.m_jData;
    switch (l_oC.m_eTrack) {
        case eSceneTrack::Actor: m_oPeople.f_Do(l_jC, l_bQuick); break;
        case eSceneTrack::Camera:
            if (f_OnFloor()) {
                const nlohmann::json l_jOf = l_jC.value(field::g_pszOf, nlohmann::json::array());
                m_strFloorAt = !l_jOf.empty() && l_jOf[0].is_string() ? l_jOf[0].get<std::string>() : std::string();
                m_fFloorGlide = std::max(1.0f, l_jC.value(field::g_pszMs, 1200.0f));
                m_fFloorNear = std::clamp(l_jC.value(field::g_pszDist, 0.55f), 0.2f, 2.0f);
                m_fFloorMs = 0.0f;
                m_iFloorShots++;
            } else m_oCamera.f_Cue(l_jC, l_bQuick);
            break;
        case eSceneTrack::Effect:
            if (l_jC.value(field::g_pszDo, std::string()) == cinema_word::g_pszFade) {
                m_fBlackTo = std::clamp(l_jC.value(field::g_pszTo, 1.0f), 0.0f, 1.0f);
                m_fBlackMs = l_bQuick ? 0.0f : l_jC.value(field::g_pszMs, 500.0f);
                if (m_fBlackMs <= 0.0f) m_fBlack = m_fBlackTo;
            } else if (!l_bQuick && m_spFx) m_oPeople.f_PlayFx(m_spFx->f_Find(l_jC.value(field::g_pszFx, std::string())), l_jC);
            break;
        case eSceneTrack::Sound:
            if (l_jC.contains(field::g_pszMusic) || l_jC.contains(field::g_pszStop)) f_Music(l_jC);
            else if (!l_bQuick) m_oAudio.f_Play(l_jC.value(field::g_pszSound, std::string()), l_jC.value(field::g_pszPitch, 1.0f), l_jC.value(field::g_pszVolume, 1.0f));
            break;
        case eSceneTrack::Story: if (!m_oPreview.m_bOn && m_oAnswers.m_fnStory) m_oAnswers.m_fnStory(l_jC); break;
        default: break;   // (the words: the player of steps keeps the line)
    }
}

void cCinemaSystem::f_Update(int l_iMs) {
    if (!m_oCinemaState.m_bOn) return;
    m_fClockMs += (float)l_iMs;
    if (m_oCinemaState.m_bFight) {   // they stand by and breathe
        m_oPeople.f_Update((float)l_iMs);
        return;
    }
    if (!m_bReady) m_bReady = m_oPeople.f_Ready(m_oCast);
    if (m_oPreview.m_bOn && m_oPreview.m_bPaused) return;
    if (f_ShowsPlace() && (!m_bReady || !m_bShown) && (m_iWaitedMs += l_iMs) < g_iMostWaitMs) return;   // black until the place and the people are here
    m_oCamera.f_SetCalm(m_oSettings.m_bReduceEffects);
    if (m_fBlack != m_fBlackTo) {
        const float l_fStep = m_fBlackMs > 0.0f ? (float)l_iMs / m_fBlackMs : 1.0f;
        m_fBlack = m_fBlack < m_fBlackTo ? std::min(m_fBlackTo, m_fBlack + l_fStep) : std::max(m_fBlackTo, m_fBlack - l_fStep);
    }
    if ((m_bSkipKey || m_bSkipButton) && !m_oPreview.m_bOn) {
        if ((m_fSkipMs += (float)l_iMs) >= g_fSkipMs) { m_fSkipMs = 0.0f; m_bSkipKey = m_bSkipButton = false; m_oPlayer.f_Skip(); }
    } else m_fSkipMs = std::max(0.0f, m_fSkipMs - 3.0f * (float)l_iMs);
    if (!m_oCinemaState.f_Shows()) return;
    m_oPeople.f_Update((float)l_iMs);
    m_oPlayer.f_Update(l_iMs);
    if (m_oCinemaState.f_Shows() && !f_OnFloor()) m_oCamera.f_Update((float)l_iMs);
}

// ---- the player ----

void cCinemaSystem::f_Press() {
    if (!m_oCinemaState.f_Shows() || f_Waiting()) return;
    const eSceneState l_eWas = m_oPlayer.f_State();
    const int l_iStep = m_oPlayer.f_StepIndex();
    m_oPlayer.f_Press();
    if (l_eWas == eSceneState::Choice || (l_eWas == eSceneState::Key && m_oPlayer.f_StepIndex() != l_iStep)) m_oAudio.f_Play(key::g_pszSfxDialoguePopup, 1.0f, 0.5f);
}

void cCinemaSystem::f_MoveChoice(int l_iDir) { if (m_oCinemaState.f_Shows()) m_oPlayer.f_MoveChoice(l_iDir); }

bool cCinemaSystem::f_UiEvent(const std::string& l_strName, int l_iArg) {
    if (l_strName == ui::g_pszCinPress) { f_Press(); return true; }
    if (l_strName == ui::g_pszCinChoose) {
        if (m_oPlayer.f_State() == eSceneState::Choice) { m_oPlayer.f_Choose(l_iArg); m_oAudio.f_Play(key::g_pszSfxDialoguePopup, 1.0f, 0.5f); }
        return true;
    }
    if (l_strName == ui::g_pszCinHover) { if (m_oPlayer.f_State() == eSceneState::Choice) m_oPlayer.f_MoveChoice(l_iArg - m_oPlayer.f_Choice()); return true; }
    if (l_strName == ui::g_pszCinSkip) { m_bSkipButton = l_iArg != 0; return true; }
    if (l_strName == ui::g_pszCinSkipNow) { if (m_oCinemaState.f_Shows()) m_oPlayer.f_Skip(); return true; }
    return false;
}

void cCinemaSystem::f_FillWords(sUiCinema& l_oU) const {
    const nlohmann::json& l_jLine = m_oPlayer.f_Line();
    if (l_jLine.is_null()) return;
    const std::string l_strWho = l_jLine.value(field::g_pszWho, std::string());
    if (l_strWho.empty()) { l_oU.m_strText = m_oPlayer.f_Shown(); return; }   // (told, by nobody)
    const nlohmann::json l_jC = m_oPlayer.f_Scene().m_jCast.value(l_strWho, nlohmann::json::object());
    if (l_jC.contains(field::g_pszName)) l_oU.m_strSpeaker = l_jC[field::g_pszName].is_string() ? m_oLocale.f_Tr(l_jC[field::g_pszName].get<std::string>()) : m_oLocale.f_Field(l_jC[field::g_pszName]);
    else if (m_oAnswers.m_fnNameOf) l_oU.m_strSpeaker = m_oAnswers.m_fnNameOf(l_jC.value(field::g_pszActor, std::string()));
    l_oU.m_strColor = l_jC.value(field::g_pszColor, std::string("#ffd98a"));
    l_oU.m_strText = m_oPlayer.f_Shown();
}

void cCinemaSystem::f_FillUi(sUiCinema& l_oU, bool l_bBlack) const {
    l_oU.m_vSigns.resize(g_nSigns);   // (always as many: a shorter list leaves RmlUi asking for one that is gone)
    if (l_bBlack) { l_oU.m_bVisible = l_oU.m_bBars = true; l_oU.m_fBlack = 1.0f; l_oU.m_strColor = "#ffffff"; return; }
    if (!m_oCinemaState.f_Shows()) return;
    l_oU.m_bVisible = true;
    l_oU.m_bBars = true;
    l_oU.m_fBlack = f_Waiting() ? 1.0f : m_fBlack;
    l_oU.m_strColor = "#ffffff";
    l_oU.m_strSkipLabel = m_oLocale.f_Tr(CINEMA_TEXT::g_pszSkip);
    l_oU.m_strSkipShare = f_Percent(m_fSkipMs / g_fSkipMs);
    if (f_Waiting()) return;
    f_FillWords(l_oU);
    l_oU.m_bKeyMark = m_oPlayer.f_KeyMark();
    if (m_oPlayer.f_State() == eSceneState::Choice) {
        const nlohmann::json l_jAll = m_oPlayer.f_Step()->m_jData.value(field::g_pszChoices, nlohmann::json::array());
        for (size_t l_nI = 0; l_nI < l_jAll.size(); l_nI++) {
            sUiRow l_oR;
            l_oR.m_strLabel = m_oLocale.f_Field(l_jAll[l_nI].value(field::g_pszLabel, nlohmann::json()));
            l_oR.m_bSelected = (int)l_nI == m_oPlayer.f_Choice();
            l_oU.m_vChoices.push_back(l_oR);
        }
    }
    if (m_oPlayer.f_State() == eSceneState::Play) {
        const std::pair<float, float> l_oGood = m_oPlayer.f_PlayGood();
        l_oU.m_bPlay = true;
        l_oU.m_strPlayText = m_oLocale.f_Tr(CINEMA_TEXT::g_pszPlayNow);
        l_oU.m_strPlayMark = f_Percent(m_oPlayer.f_PlayShare());
        l_oU.m_strPlayGoodAt = f_Percent(l_oGood.first);
        l_oU.m_strPlayGoodW = f_Percent(l_oGood.second - l_oGood.first);
    }
    size_t l_nSign = 0;
    if (!f_OnFloor())
        for (const sScenePerson& l_oP : m_oPeople.f_People()) {
            glm::vec2 l_v2At;
            if (!l_oP.m_strSign.empty() && l_nSign < g_nSigns && f_ToScreen(l_oP.m_oBody.m_v3Feet + glm::vec3(0.0f, l_oP.m_oBody.m_fHeight * 1.12f, 0.0f), l_v2At)) l_oU.m_vSigns[l_nSign++] = {l_oP.m_strSign, l_v2At.x, std::max(l_v2At.y, g_fSignLow * (float)m_pRen->f_Height())};
        }
}

// ---- the host ----

const nlohmann::json* cCinemaSystem::f_Stage() const { return f_ShowsPlace() && !m_bTown && m_jStage.is_object() ? &m_jStage : nullptr; }
nlohmann::json cCinemaSystem::f_StageAhead() const { return m_oCinemaState.m_bOn && !m_bTown && m_jStage.is_object() ? m_jStage : nlohmann::json(); }

sBattle3DCamera cCinemaSystem::f_Camera(const glm::vec2& l_v2Device, const glm::vec4& l_v4Canvas) {
    m_oCamera.f_SetPicture(l_v4Canvas.z, l_v4Canvas.w);
    const sSceneView l_oV = f_ViewNow();
    sBattle3DCamera l_oC;
    l_oC.m_v3Eye = l_oV.m_v3Eye;
    l_oC.m_v3Look = l_oV.m_v3Look;
    l_oC.m_fFovYDeg = l_oV.m_fFovY;   // the canvas's height; the window may be higher than it
    if (l_v4Canvas.w > 0.0f) l_oC.m_fFovYDeg = std::min(120.0f, glm::degrees(2.0f * std::atan(std::tan(glm::radians(l_oV.m_fFovY) * 0.5f) * l_v2Device.y / l_v4Canvas.w)));
    return l_oC;
}

sWalk3DCamera cCinemaSystem::f_TownCamera() {   // (for the window as the last frame had it)
    const glm::vec2 l_v2Screen(m_pRen ? (float)m_pRen->f_Width() : 16.0f, m_pRen ? (float)m_pRen->f_Height() : 9.0f);
    const bool l_bSeen = m_v2Device.y > 0.0f;
    const sBattle3DCamera l_oB = f_Camera(l_bSeen ? m_v2Device : l_v2Screen, l_bSeen ? m_v4Design : glm::vec4(0.0f, 0.0f, l_v2Screen));
    sWalk3DCamera l_oC;
    l_oC.m_v3Eye = l_oC.m_v3EyeTarget = l_oB.m_v3Eye;
    l_oC.m_v3Look = l_oC.m_v3LookTarget = l_oB.m_v3Look;
    l_oC.m_fFovYDeg = l_oB.m_fFovYDeg;
    return l_oC;
}

std::vector<sBattle3DLight> cCinemaSystem::f_Lights() const {   // the place's fires, flickering (their flames are the battle's)
    std::vector<sBattle3DLight> l_vOut;
    const float l_fT = m_fClockMs * 0.001f;
    for (const auto& l_jF : m_jStage.is_object() ? m_jStage.value(field::g_pszFires, nlohmann::json::array()) : nlohmann::json::array()) {
        const nlohmann::json l_jAt = l_jF.value(field::g_pszAt, nlohmann::json::array()), l_jC = l_jF.value(field::g_pszColor, nlohmann::json::array({1.0f, 0.55f, 0.22f}));
        const float l_fPower = l_jF.value(field::g_pszIntensity, 7.0f), l_fP = 1.7f * (float)l_vOut.size();
        if (l_jAt.size() < 3 || l_jC.size() < 3 || l_fPower <= 0.0f) continue;
        sBattle3DLight l_oL;
        l_oL.m_v3Pos = {l_jAt[0].get<float>(), l_jAt[1].get<float>() + l_jF.value(field::g_pszLightHeight, 0.6f), l_jAt[2].get<float>()};
        l_oL.m_v3Color = {l_jC[0].get<float>(), l_jC[1].get<float>(), l_jC[2].get<float>()};
        l_oL.m_fIntensity = l_fPower * (1.0f + l_jF.value(field::g_pszFlicker, 0.35f) * (0.6f * std::sin(l_fT * 7.3f + l_fP) + 0.4f * std::sin(l_fT * 13.1f + 2.0f * l_fP)));
        l_oL.m_fRange = l_jF.value(field::g_pszRange, 7.0f);
        l_vOut.push_back(l_oL);
    }
    return l_vOut;
}

void cCinemaSystem::f_SetView(bool l_bOn, const glm::mat4& l_mat4ViewProj, const glm::vec2& l_v2Device, const glm::vec4& l_v4Design) {
    m_bShown = l_bOn && m_bReady;
    if (!l_bOn) return;
    m_mat4ViewProj = l_mat4ViewProj;
    m_v2Device = l_v2Device;
    m_v4Design = l_v4Design;
}

bool cCinemaSystem::f_ToScreen(const glm::vec3& l_v3P, glm::vec2& l_v2Out) const {
    const glm::vec4 l_v4C = m_mat4ViewProj * glm::vec4(l_v3P, 1.0f);
    if (!m_pRen || l_v4C.w <= 0.1f || m_v2Device.x <= 0.0f) return false;
    const glm::vec2 l_v2Dev((l_v4C.x / l_v4C.w * 0.5f + 0.5f) * m_v2Device.x, (0.5f - l_v4C.y / l_v4C.w * 0.5f) * m_v2Device.y);
    l_v2Out = {(l_v2Dev.x - m_v4Design.x) / m_v4Design.z * (float)m_pRen->f_Width(), (l_v2Dev.y - m_v4Design.y) / m_v4Design.w * (float)m_pRen->f_Height()};
    return true;
}

// On the floor: the walking camera keeps its way of looking and goes to somebody's tile, nearer
void cCinemaSystem::f_LeadFloorCamera(sWalk3DCamera& l_oCam, float l_fDtSeconds) {
    if (!m_oCinemaState.f_Shows() || !f_OnFloor() || m_strFloorAt.empty()) return;
    m_fFloorMs += l_fDtSeconds * 1000.0f;
    const nlohmann::json l_jC = m_oPlayer.f_Scene().m_jCast.value(m_strFloorAt, nlohmann::json::object());
    const nlohmann::json l_jTile = l_jC.value(field::g_pszTile, nlohmann::json::array());
    glm::vec3 l_v3To((float)m_oPl.m_iX + 0.5f, 0.6f, (float)m_oPl.m_iY + 0.5f);
    if (l_jTile.is_array() && l_jTile.size() >= 2) l_v3To = {l_jTile[0].get<float>() + 0.5f, 0.6f, l_jTile[1].get<float>() + 0.5f};
    const float l_fT0 = std::min(1.0f, m_fFloorMs / m_fFloorGlide), l_fT = l_fT0 * l_fT0 * (3.0f - 2.0f * l_fT0);
    const glm::vec3 l_v3Arm = (l_oCam.m_v3EyeTarget - l_oCam.m_v3LookTarget) * m_fFloorNear;
    l_oCam.m_v3EyeTarget = l_v3To + l_v3Arm;
    l_oCam.m_v3LookTarget = l_v3To;
    l_oCam.m_v3Eye = glm::mix(l_oCam.m_v3Eye, l_oCam.m_v3EyeTarget, l_fT);
    l_oCam.m_v3Look = glm::mix(l_oCam.m_v3Look, l_oCam.m_v3LookTarget, l_fT);
    l_oCam.m_u64PoseKey ^= 0x9E3779B97F4A7C15ull * (uint64_t)(m_iFloorShots * 64 + (int)(l_fT * 12.0f) + 1);   // (the walls are chosen again on the way)
}

void cCinemaSystem::f_Draw() {
    if (!m_bShown || !m_pRen || !m_pRen->f_SupportsWorld()) return;
    m_oPeople.f_Draw(m_pRen);
    if (m_spFx) m_oPeople.f_DrawFx(m_pRen, m_spFx->f_Atlases(), m_mat4ViewProj);
}

void cCinemaSystem::f_DrawOnFloor(float l_fHeroHeight, const std::function<float(float, float)>& l_fnGround) {
    if (m_oCinemaState.f_Shows() && f_OnFloor() && m_pRen && m_pRen->f_SupportsWorld()) m_oPeople.f_DrawOnFloor(m_pRen, l_fHeroHeight / g_fHeroTall, l_fnGround);
}

void cCinemaSystem::f_DrawWatching() {
    if (m_oCinemaState.m_bFight && !m_vWatch.empty() && m_pRen && m_pRen->f_SupportsWorld()) m_oPeople.f_Draw(m_pRen, &m_vWatch);
}

// ---- the editor ----

void cCinemaSystem::f_Preview(const nlohmann::json& l_jScene, int l_iStep, int l_iMs, bool l_bPaused) {
    const bool l_bReady = m_bReady, l_bShown = m_bShown;
    m_oPreview = sPreview{true, l_bPaused};
    if (!f_Start(l_jScene, l_iStep, std::string())) { f_Stop(); return; }
    m_bReady = m_oPeople.f_Ready(m_oCast);
    m_bShown = l_bShown && l_bReady && m_bReady;   // (no black picture at every change)
    m_oPlayer.f_SeekTo(l_iMs);
    m_oCamera.f_Update((float)std::max(1, l_iMs));
}

}  // namespace toms
