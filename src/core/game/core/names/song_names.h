// song_names.h -- the names of the title's song (data/title_song.json; docs/gameplay/52_TITLE_SONG.md). Small headers by area: docs/project/17.
#pragma once

namespace toms {

namespace field {   // title_song.json (with field_keys.h's), and a scenario's "expect"
inline constexpr const char g_pszNightSeconds[] = "nightSeconds";   // from day to night, once it plays
inline constexpr const char g_pszDawnSeconds[]  = "dawnSeconds";    // and back, when it is over or stopped
inline constexpr const char g_pszTitleSong[]    = "titleSong";      // "expect": what the song does (song_state)
}  // namespace field

namespace download_part {
inline constexpr const char g_pszSong[] = "song";   // the title's song (title_song.json), downloaded when it is asked for
}  // namespace download_part

namespace song_state {   // cTitleSong::f_StateName
inline constexpr const char g_pszIdle[]    = "idle";
inline constexpr const char g_pszLoading[] = "loading";
inline constexpr const char g_pszFailed[]  = "failed";
inline constexpr const char g_pszPlaying[] = "playing";
}  // namespace song_state

}  // namespace toms
