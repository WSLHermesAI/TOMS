// title_song_test.cpp -- title_song.h: here: played at once; not here: asked, downloaded, played; a failure tried again; the
// night comes while it plays and goes after it; a game begun stops it. No audio, no network. Exits 0 on success.
#include "title_song.h"

#include <json.hpp>

#include <cmath>
#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    using toms::eSongState;
    toms::sSongFile l_oFile;
    int l_iFetched = 0, l_iAgain = 0, l_iPlayed = 0, l_iStopped = 0;
    bool l_bOver = false;
    std::string l_strPlayed;
    toms::cTitleSong l_oS;
    CHECK(!l_oS.f_On() && !l_oS.f_Press() && l_oS.f_State() == eSongState::Idle, "no song: no row, nothing happens");
    l_oS.f_Load(nlohmann::json{{"music", "music.x"}, {"volume", 0.5}, {"seconds", 100}, {"nightSeconds", 10}, {"dawnSeconds", 5}});
    toms::sTitleSongHooks l_oH;
    l_oH.m_fnFile = [&] { return l_oFile; };
    l_oH.m_fnFetch = [&](bool l_bAgain) { l_iFetched++; l_iAgain += l_bAgain; };
    l_oH.m_fnPlay = [&](const std::string& l_strKey, float) { l_iPlayed++; l_strPlayed = l_strKey; };
    l_oH.m_fnStop = [&] { l_iStopped++; };
    l_oH.m_fnOver = [&] { return l_bOver; };
    l_oS.f_SetHooks(l_oH);

    CHECK(l_oS.f_On() && !l_oS.f_Press() && l_oS.f_State() == eSongState::Playing && l_strPlayed == "music.x", "its file is here: it plays, nothing asked");
    CHECK(l_oS.f_Night() == 0.0f, "it begins by day");
    l_oS.f_Update(5000, true);
    CHECK(std::fabs(l_oS.f_Night() - 0.5f) < 0.01f, "half way to the night");
    l_oS.f_Update(6000, true);
    CHECK(l_oS.f_Night() == 1.0f, "night, and it stays");
    l_bOver = true;
    l_oS.f_Update(16, true);
    CHECK(l_oS.f_State() == eSongState::Idle && l_iStopped == 1, "heard to its end: over");
    l_oS.f_Update(5000, true);
    CHECK(l_oS.f_Night() == 0.0f, "and it is day again");
    l_bOver = false;
    l_oS.f_Press();
    l_oS.f_Update(103000, true);
    CHECK(l_oS.f_State() == eSongState::Idle, "no sound device: over by its length");
    l_oS.f_Press();
    l_oS.f_Press();
    CHECK(l_oS.f_State() == eSongState::Idle, "pressed while it plays: stopped");

    l_oFile = {false, false, 200, 50};
    const int l_iBefore = l_iPlayed;
    CHECK(l_oS.f_Press() && l_oS.f_State() == eSongState::Idle && l_iFetched == 0, "not here: the player is asked, nothing downloaded yet");
    l_oS.f_Download();
    CHECK(l_oS.f_State() == eSongState::Loading && l_iFetched == 1 && l_oS.f_Percent() == 25 && !l_oS.f_Press(), "yes: it downloads, a press changes nothing");
    l_oFile.m_bFailed = true;
    l_oS.f_Update(16, true);
    CHECK(l_oS.f_State() == eSongState::Failed, "the download failed");
    l_oFile.m_bFailed = false;
    CHECK(!l_oS.f_Press() && l_oS.f_State() == eSongState::Loading && l_iAgain == 1, "pressed: tried again");
    l_oFile.m_bHere = true;
    l_oS.f_Update(16, true);
    CHECK(l_oS.f_State() == eSongState::Playing && l_iPlayed == l_iBefore + 1, "here: it plays by itself");
    l_oS.f_Update(5000, true);
    l_oS.f_Update(16, false);
    CHECK(l_oS.f_State() == eSongState::Idle && l_oS.f_Night() == 0.0f, "a game began: quiet, day");

    if (g_iFail == 0) std::printf("title_song_test: ALL PASS\n");
    return g_iFail ? 1 : 0;
}
