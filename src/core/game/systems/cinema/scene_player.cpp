// scene_player.cpp -- see scene_player.h.
#include "scene_player.h"

#include "cinema_names.h"
#include "field_keys.h"

#include <algorithm>
#include <cmath>

namespace toms {
namespace {

constexpr float g_fLettersPerMs = 0.045f;   // the typed letters (a Chinese one counts double)
constexpr int g_iSliceMs = 33;              // the unseen time goes by in steps of this
constexpr int g_iMostSteps = 200;           // a scene whose steps go round in a circle: skipping stops

bool f_Lead(char l_cC) { return ((unsigned char)l_cC & 0xC0) != 0x80; }   // the first byte of a letter (UTF-8)

int f_Letters(const std::string& l_strText) {   // counted for reading: a wide one is two
    int l_iN = 0;
    for (char l_cC : l_strText) if (f_Lead(l_cC)) l_iN += (unsigned char)l_cC >= 0xE0 ? 2 : 1;
    return l_iN;
}

nlohmann::json f_Object(const nlohmann::json& l_jIn, const char* l_pszField) {
    return l_jIn.is_object() && l_jIn.contains(l_pszField) && l_jIn[l_pszField].is_object() ? l_jIn[l_pszField] : nlohmann::json::object();
}

}  // namespace

int cScenePlayer::f_ReadMs(const std::string& l_strText) { return l_strText.empty() ? 0 : 900 + f_Letters(l_strText) * 55; }

void cScenePlayer::f_Start(sScene l_oScene, int l_iStep, sScenePlayerEvents l_oEvents) {
    m_oScene = std::move(l_oScene);
    m_oEvents = std::move(l_oEvents);
    m_eState = eSceneState::Running;
    f_Enter(std::max(0, l_iStep));
}

void cScenePlayer::f_Stop() {
    m_eState = eSceneState::Off;
    m_jLine = nlohmann::json();
    m_strLine.clear();
}

void cScenePlayer::f_Enter(int l_iStep) {
    m_iStep = l_iStep;
    m_iMs = m_iWaitMs = 0;
    m_nNext = 0;
    m_iChoice = 0;
    m_jLine = nlohmann::json();
    m_strLine.clear();
    m_iLineLong = 0;
    m_fTyped = 0.0f;
    if (l_iStep >= (int)m_oScene.m_vSteps.size()) {
        f_Stop();
        if (m_oEvents.m_fnEnd) m_oEvents.m_fnEnd();
        return;
    }
    m_eState = eSceneState::Running;
    if (m_oEvents.m_fnStep) m_oEvents.m_fnStep(m_oScene.m_vSteps[(size_t)l_iStep]);
}

void cScenePlayer::f_Fire(bool l_bQuick) {
    const std::vector<sSceneCue>& l_vCues = m_oScene.m_vSteps[(size_t)m_iStep].m_vCues;
    while (m_nNext < l_vCues.size() && l_vCues[m_nNext].m_iAtMs <= m_iMs) {
        const sSceneCue& l_oC = l_vCues[m_nNext++];
        if (l_oC.m_eTrack == eSceneTrack::Words) {
            m_jLine = l_oC.m_jData;
            const nlohmann::json l_jText = l_oC.m_jData.value(field::g_pszText, nlohmann::json());
            m_strLine = m_oEvents.m_fnText ? m_oEvents.m_fnText(l_jText) : l_jText.is_string() ? l_jText.get<std::string>() : std::string();
            m_iLineLong = f_Letters(m_strLine);
            m_iLineMs = 0;
            m_fTyped = 0.0f;
        }
        if (m_oEvents.m_fnCue) m_oEvents.m_fnCue(l_oC, l_bQuick);
        if (!f_On()) return;   // (what it did ended the scene)
    }
}

void cScenePlayer::f_RunTo(int l_iMs, bool l_bQuick) {
    f_Fire(l_bQuick);
    while (f_On() && m_iMs < l_iMs) {
        const int l_iSlice = std::min(g_iSliceMs, l_iMs - m_iMs);
        m_iMs += l_iSlice;
        if (l_bQuick && m_oEvents.m_fnQuick) m_oEvents.m_fnQuick(l_iSlice, l_bQuick);
        f_Fire(l_bQuick);
    }
}

void cScenePlayer::f_Update(int l_iMs) {
    const sSceneStep* l_pS = f_Step();
    if (!l_pS || l_iMs <= 0) return;
    m_fTyped = std::min((float)m_iLineLong, m_fTyped + (float)l_iMs * g_fLettersPerMs);
    m_iLineMs += l_iMs;
    if (m_eState == eSceneState::Play) {
        m_iWaitMs += l_iMs;
        if (f_PlayShare() >= 1.0f) f_PlayDone(false);
        return;
    }
    if (m_eState != eSceneState::Running) return;
    int l_iTo = m_iMs + l_iMs;
    if (!m_jLine.is_null())   // the next line waits until this one can be read
        for (size_t l_nI = m_nNext; l_nI < l_pS->m_vCues.size() && l_pS->m_vCues[l_nI].m_iAtMs <= l_iTo; l_nI++)
            if (l_pS->m_vCues[l_nI].m_eTrack == eSceneTrack::Words && m_iLineMs < f_ReadMs(m_strLine)) { l_iTo = std::max(m_iMs, l_pS->m_vCues[l_nI].m_iAtMs - 1); break; }
    const int l_iFrom = m_iStep;
    if (m_nNext < l_pS->m_vCues.size() && l_pS->m_vCues[m_nNext].m_iAtMs <= m_iMs) f_Fire(false);   // (its first moment)
    if (!f_On() || m_iStep != l_iFrom) return;
    if (l_iTo > m_iMs) { m_iMs = l_iTo; f_Fire(false); }
    if (!f_On() || m_iStep != l_iFrom) return;
    if (m_iMs >= l_pS->m_iLengthMs && m_nNext >= l_pS->m_vCues.size()) f_Wait();
}

// The step's time is over: it goes on by itself, or waits for what ends it
void cScenePlayer::f_Wait() {
    const sSceneStep& l_oS = *f_Step();
    switch (l_oS.m_eEnd) {
        case eSceneEnd::Time:   if (m_jLine.is_null() || m_iLineMs >= f_ReadMs(m_strLine)) f_Leave(nlohmann::json()); break;
        case eSceneEnd::Press:  m_eState = eSceneState::Key; break;
        case eSceneEnd::Choice: if (f_LineWhole()) m_eState = eSceneState::Choice; break;
        case eSceneEnd::Play:   if (f_LineWhole()) { m_eState = eSceneState::Play; m_iWaitMs = 0; } break;
        case eSceneEnd::Fight:  m_eState = eSceneState::Fight; if (m_oEvents.m_fnFight) m_oEvents.m_fnFight(l_oS); break;
    }
}

bool cScenePlayer::f_MoreWords() const {
    const std::vector<sSceneCue>& l_vCues = m_oScene.m_vSteps[(size_t)m_iStep].m_vCues;
    return std::any_of(l_vCues.begin() + (long long)std::min(m_nNext, l_vCues.size()), l_vCues.end(), [](const sSceneCue& l_oC) { return l_oC.m_eTrack == eSceneTrack::Words; });
}

void cScenePlayer::f_Press() {
    const sSceneStep* l_pS = f_Step();
    if (!l_pS || m_eState == eSceneState::Fight) return;
    if (!m_jLine.is_null() && !f_LineWhole()) { m_fTyped = (float)m_iLineLong; return; }
    if (m_eState == eSceneState::Choice) { f_Choose(-1); return; }
    if (m_eState == eSceneState::Play) {
        const std::pair<float, float> l_oGood = f_PlayGood();
        f_PlayDone(f_PlayShare() >= l_oGood.first && f_PlayShare() <= l_oGood.second);
        return;
    }
    if (m_jLine.is_null() && m_eState != eSceneState::Key) return;   // (nobody spoke yet: a picture is not cut short by a press; skipping is)
    if (f_MoreWords()) {             // on to the next line
        for (size_t l_nI = m_nNext; l_nI < l_pS->m_vCues.size(); l_nI++)
            if (l_pS->m_vCues[l_nI].m_eTrack == eSceneTrack::Words) { f_RunTo(l_pS->m_vCues[l_nI].m_iAtMs, true); return; }
    }
    f_RunTo(l_pS->m_iLengthMs, true);
    if (!f_On()) return;
    m_fTyped = (float)m_iLineLong;
    if (l_pS->m_eEnd == eSceneEnd::Press || l_pS->m_eEnd == eSceneEnd::Time) f_Leave(nlohmann::json());
    else f_Wait();
}

void cScenePlayer::f_MoveChoice(int l_iDir) {
    if (m_eState != eSceneState::Choice) return;
    const int l_iN = (int)f_Step()->m_jData[field::g_pszChoices].size();
    if (l_iN > 0) m_iChoice = (m_iChoice + l_iDir % l_iN + l_iN) % l_iN;
}

void cScenePlayer::f_Choose(int l_iWhich) {
    if (m_eState != eSceneState::Choice) return;
    const nlohmann::json l_jC = f_Step()->m_jData.value(field::g_pszChoices, nlohmann::json::array());
    const int l_iW = l_iWhich < 0 ? m_iChoice : l_iWhich;
    f_Leave(l_iW < (int)l_jC.size() ? l_jC[(size_t)l_iW] : nlohmann::json());
}

float cScenePlayer::f_PlayShare() const {
    return m_eState == eSceneState::Play ? std::min(1.0f, (float)m_iWaitMs / (float)std::max(200, f_Object(f_Step()->m_jData, field::g_pszPlay).value(field::g_pszMs, 1500))) : 0.0f;
}

std::pair<float, float> cScenePlayer::f_PlayGood() const {
    const sSceneStep* l_pS = f_Step();
    const nlohmann::json l_jP = l_pS ? f_Object(l_pS->m_jData, field::g_pszPlay) : nlohmann::json::object();
    return {l_jP.value(field::g_pszFrom, 0.5f), l_jP.value(field::g_pszTo, 0.85f)};
}

void cScenePlayer::f_PlayDone(bool l_bGood) { f_Leave(f_Object(f_Step()->m_jData, l_bGood ? field::g_pszGood : field::g_pszLate)); }

void cScenePlayer::f_FightWon() {
    if (m_eState == eSceneState::Fight) f_Leave(nlohmann::json());
}

void cScenePlayer::f_Leave(const nlohmann::json& l_jBranch) {
    const sSceneStep& l_oS = m_oScene.m_vSteps[(size_t)m_iStep];
    std::string l_strNext = l_oS.m_strNext;
    const int l_iHere = m_iStep;
    if (l_jBranch.is_object()) {
        if (l_jBranch.contains(field::g_pszNext) && l_jBranch[field::g_pszNext].is_string()) l_strNext = l_jBranch[field::g_pszNext].get<std::string>();
        for (const auto& l_jA : l_jBranch.value(field::g_pszStory, nlohmann::json::array())) {
            if (m_oEvents.m_fnCue) m_oEvents.m_fnCue({m_iMs, eSceneTrack::Story, l_jA}, false);
            if (!f_On() || m_iStep != l_iHere) return;
        }
    }
    const int l_iTo = l_strNext == cinema_word::g_pszEnd ? (int)m_oScene.m_vSteps.size() : m_oScene.f_Step(l_strNext);
    f_Enter(l_iTo >= 0 ? l_iTo : l_iHere + 1);
}

void cScenePlayer::f_Skip() {
    for (int l_iN = 0; l_iN < g_iMostSteps && f_On(); l_iN++) {
        if (m_eState == eSceneState::Choice || m_eState == eSceneState::Fight) return;
        const sSceneStep& l_oS = *f_Step();
        const int l_iHere = m_iStep;
        if (m_eState != eSceneState::Play) f_RunTo(l_oS.m_iLengthMs, true);
        if (!f_On() || m_iStep != l_iHere) continue;
        if (l_oS.m_eEnd == eSceneEnd::Play) f_PlayDone(true);   // (skipping costs nothing)
        else if (l_oS.m_eEnd == eSceneEnd::Choice || l_oS.m_eEnd == eSceneEnd::Fight) { m_fTyped = (float)m_iLineLong; f_Wait(); }
        else f_Leave(nlohmann::json());
    }
}

void cScenePlayer::f_SeekTo(int l_iMs) {
    if (f_On()) f_RunTo(l_iMs, true);
    m_fTyped = (float)m_iLineLong;
    m_iLineMs = 1 << 20;
}

std::string cScenePlayer::f_Shown() const {
    if (f_LineWhole()) return m_strLine;
    int l_iN = 0;
    size_t l_nEnd = 0;
    while (l_nEnd < m_strLine.size()) {
        l_iN += (unsigned char)m_strLine[l_nEnd] >= 0xE0 ? 2 : 1;
        if (l_iN > (int)m_fTyped) break;
        for (l_nEnd++; l_nEnd < m_strLine.size() && !f_Lead(m_strLine[l_nEnd]);) l_nEnd++;
    }
    return m_strLine.substr(0, l_nEnd);
}

bool cScenePlayer::f_KeyMark() const {
    const sSceneStep* l_pS = f_Step();
    return l_pS && (m_eState == eSceneState::Key || (m_eState == eSceneState::Running && l_pS->m_eEnd == eSceneEnd::Press && !m_jLine.is_null())) && f_LineWhole();
}

}  // namespace toms
