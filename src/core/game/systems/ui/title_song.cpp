// title_song.cpp -- see title_song.h.
#include "title_song.h"

#include "field_keys.h"
#include "song_names.h"

#include <json.hpp>

#include <algorithm>

void toms::cTitleSong::f_Load(const nlohmann::json& l_jSong) {
    m_strKey.clear();
    if (!l_jSong.is_object()) return;
    m_strKey = l_jSong.value(field::g_pszMusic, std::string());
    m_fVolume = l_jSong.value(field::g_pszVolume, m_fVolume);
    m_fSeconds = l_jSong.value(field::g_pszSeconds, m_fSeconds);
    m_fNightSeconds = std::max(0.1f, l_jSong.value(field::g_pszNightSeconds, m_fNightSeconds));
    m_fDawnSeconds = std::max(0.1f, l_jSong.value(field::g_pszDawnSeconds, m_fDawnSeconds));
}

bool toms::cTitleSong::f_Press() {
    switch (m_eState) {
        case eSongState::Playing: f_Stop(); return false;
        case eSongState::Loading: return false;
        case eSongState::Failed:
            m_eState = eSongState::Loading;
            if (m_oHooks.m_fnFetch) m_oHooks.m_fnFetch(true);
            return false;
        case eSongState::Idle: break;
    }
    if (!f_On()) return false;
    if (!f_File().m_bHere) return true;
    f_Play();
    return false;
}

void toms::cTitleSong::f_Download() {
    if (!f_On() || m_eState == eSongState::Playing) return;
    m_eState = eSongState::Loading;
    if (m_oHooks.m_fnFetch) m_oHooks.m_fnFetch(false);
}

void toms::cTitleSong::f_Play() {
    m_eState = eSongState::Playing;
    m_fPlayed = 0.0f;
    if (m_oHooks.m_fnPlay) m_oHooks.m_fnPlay(m_strKey, m_fVolume);
}

void toms::cTitleSong::f_Stop() {
    if (m_eState == eSongState::Playing && m_oHooks.m_fnStop) m_oHooks.m_fnStop();
    m_eState = eSongState::Idle;
}

void toms::cTitleSong::f_Update(int l_iDtMs, bool l_bTitle) {
    if (!l_bTitle) {   // a game began: quiet, and day again when the title comes back
        if (m_eState != eSongState::Idle) f_Stop();
        m_fNight = 0.0f;
        return;
    }
    const float l_fDt = (float)std::max(0, l_iDtMs) / 1000.0f;
    if (m_eState == eSongState::Loading) {
        const sSongFile l_oF = f_File();
        if (l_oF.m_bHere) f_Play();
        else if (l_oF.m_bFailed) m_eState = eSongState::Failed;
        else if (m_oHooks.m_fnFetch) m_oHooks.m_fnFetch(false);   // (a change of quality drops what was asked for: again)
    } else if (m_eState == eSongState::Playing) {
        m_fPlayed += l_fDt;
        const bool l_bOver = m_fPlayed > 1.0f && m_oHooks.m_fnOver && m_oHooks.m_fnOver();
        if (l_bOver || m_fPlayed > m_fSeconds + 2.0f) f_Stop();
    }
    const float l_fStep = m_eState == eSongState::Playing ? l_fDt / m_fNightSeconds : -l_fDt / m_fDawnSeconds;
    m_fNight = std::clamp(m_fNight + l_fStep, 0.0f, 1.0f);
}

const char* toms::cTitleSong::f_StateName() const {
    switch (m_eState) {
        case eSongState::Loading: return song_state::g_pszLoading;
        case eSongState::Failed:  return song_state::g_pszFailed;
        case eSongState::Playing: return song_state::g_pszPlaying;
        case eSongState::Idle:    break;
    }
    return song_state::g_pszIdle;
}

int toms::cTitleSong::f_Percent() const {
    const sSongFile l_oF = f_File();
    if (l_oF.m_bHere) return 100;
    return l_oF.m_u64Bytes ? (int)(std::min(l_oF.m_u64Got, l_oF.m_u64Bytes) * 100 / l_oF.m_u64Bytes) : 0;
}

uint64_t toms::cTitleSong::f_Bytes() const { return f_File().m_u64Bytes; }

float toms::cTitleSong::f_Night() const { return m_fNight * m_fNight * (3.0f - 2.0f * m_fNight); }
