// title_song.h -- the title's "play the song" (docs/gameplay/52_TITLE_SONG.md), as one object: asked for, downloaded when its file is
// not here (the web), played once, stopped; and how far the sea behind the title has gone from day to night meanwhile. Its files
// and its sound are the game's, through hooks, so it runs without the game (title_song_test).
#pragma once

#include "json_fwd.h"

#include <cstdint>
#include <functional>
#include <string>

namespace toms {

struct sSongFile {   // where its file is
    bool m_bHere = true, m_bFailed = false;
    uint64_t m_u64Bytes = 0, m_u64Got = 0;
};

struct sTitleSongHooks {
    std::function<sSongFile()> m_fnFile;
    std::function<void(bool)> m_fnFetch;                               // download it (true: after a failure, again)
    std::function<void(const std::string&, float)> m_fnPlay;           // its key, its volume
    std::function<void()> m_fnStop;
    std::function<bool()> m_fnOver;                                    // it was heard to its end (never without a sound device)
};

enum class eSongState { Idle, Loading, Failed, Playing };

class cTitleSong {
public:
    void f_Load(const nlohmann::json& l_jSong);   // data/title_song.json
    void f_SetHooks(sTitleSongHooks l_oHooks) { m_oHooks = std::move(l_oHooks); }

    bool f_On() const { return !m_strKey.empty(); }   // there is one: the title has its row
    // The title's row. True: its file is not here, ask the player whether to download it (then f_Download).
    bool f_Press();
    void f_Download();                            // yes: it plays as soon as it is here
    void f_Stop();                                // stopped, or no longer waited for (the title gone)
    void f_Update(int l_iDtMs, bool l_bTitle);

    eSongState f_State() const { return m_eState; }
    const char* f_StateName() const;
    int f_Percent() const;                        // of the download
    uint64_t f_Bytes() const;                     // of its file
    float f_Night() const;                        // the sea: 0 day .. 1 night, soft at both ends

private:
    void f_Play();
    sSongFile f_File() const { return m_oHooks.m_fnFile ? m_oHooks.m_fnFile() : sSongFile{}; }

    sTitleSongHooks m_oHooks;
    std::string m_strKey;
    float m_fVolume = 0.7f, m_fSeconds = 180.0f, m_fNightSeconds = 60.0f, m_fDawnSeconds = 10.0f;
    eSongState m_eState = eSongState::Idle;
    float m_fPlayed = 0.0f, m_fNight = 0.0f;
};

}  // namespace toms
