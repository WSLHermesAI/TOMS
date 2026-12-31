// game_song.cpp -- the game answers the title's song (systems/ui/title_song.h, docs/gameplay/52): its file, its sound.
#include "game.h"

#include "Audio.h"
#include "downloads.h"
#include "game_art.h"
#include "game_helpers.h"
#include "song_names.h"
#include "res_keys.h"
#include "title_screen.h"
#include "title_song.h"

#include <json.hpp>

void cGame::f_SetUpSong() {
    const nlohmann::json l_jSong = toms::game_detail::f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataTitleSong));
    m_oSong.f_Load(l_jSong);
    m_oTitle.f_SetSongRow(m_oSong.f_On());
    toms::sTitleSongHooks l_oH;
    l_oH.m_fnFile = [this] {
        toms::sSongFile l_oF;
        if (!m_pDownloads || !m_pDownloads->f_Active()) return l_oF;   // the desktop has every file
        const toms::dl::sProgress l_oP = m_pDownloads->f_ProgressOf(m_pDownloads->f_Need({toms::download_part::g_pszSong}));
        l_oF.m_bHere = l_oP.m_iFilesDone == l_oP.m_iFiles;
        l_oF.m_bFailed = l_oP.m_bFailed;
        l_oF.m_u64Bytes = l_oP.m_u64Bytes;
        l_oF.m_u64Got = l_oP.m_u64BytesDone;
        return l_oF;
    };
    l_oH.m_fnFetch = [this](bool l_bAgain) {
        if (!m_pDownloads) return;
        if (l_bAgain) m_pDownloads->f_Retry();
        m_pDownloads->f_RequestNow(m_pDownloads->f_Need({toms::download_part::g_pszSong}));   // before the graphics question is answered too
    };
    l_oH.m_fnPlay = [this](const std::string& l_strKey, float l_fVolume) { m_oAudio.f_PlaySong(l_strKey, l_fVolume); };
    l_oH.m_fnStop = [this] { if (m_oAudio.f_SongOn()) m_oAudio.f_StopMusic(1500); };   // (the floor's music may play already)
    l_oH.m_fnOver = [this] { return m_oAudio.f_Available() && m_oAudio.f_SongOn() && !m_oAudio.f_MusicPlaying(); };
    m_oSong.f_SetHooks(std::move(l_oH));
}

float cGame::f_SongNight() const { return m_oSong.f_Night(); }
