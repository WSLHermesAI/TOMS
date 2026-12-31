# 52. The title's song: "帶你回家 / Bring You Home"

中文：[zh_TW/52_TITLE_SONG.md](zh_TW/52_TITLE_SONG.md).

The owner, 2026-12-31: a song for this game; a button on the title that plays it, after a question whether to download it; and the sea behind the title goes from
sun to night. **Built 2026-12-31, on Windows.** Not on the web yet.

## 1. What the player sees

1. The title's menu has a fourth row, **播放主題曲 / Play the theme song**, with the song's name under it. Mouse, touch, keys and gamepad work as on the other rows.
2. **Where files are downloaded (the web)** and the song is not there yet, a box asks "Download the song?" with its size. Yes: the row shows the per cent, and the song plays
   as soon as it is there. No: nothing happens. Once downloaded it is kept, and the row plays it at once.
   **On the desktop** the file came with the game, so there is nothing to download and nothing is asked.
3. While it plays, the sun behind the title sets, the afterglow fades, and the stars and the moon come out, in about a minute (the first chorus). The row says **停止播放 / Stop the song**.
4. Stopped, or heard to its end: day again in 10 seconds. A game begun stops it too.

When the title shows the city instead of the sea (on the desktop they take turns), the song brings the sea.

## 2. The song

In Mandarin, 3 minutes, about the story of [23](23_STORY_REVAMP.md): the boy climbs the tower to bring his family home. It begins at sunset by the sea and ends under the stars.
The words, the two voices and the settings are in `tools/audio/song.json`; how it is made: [engine 22 §10](../engine/22_AUDIO_GENERATION.md). In the game: `girl_13`, chosen by the owner (2026-12-31).

## 3. The parts

| What | Where |
|---|---|
| The settings: which song, its volume, how long the night takes to come and go | `assets/data/title_song.json` |
| Asked, downloading, playing, over; how far the night has come | `toms::cTitleSong` (`systems/ui/title_song.*`), its own object; `core/game_song.cpp` answers it |
| The row and the question | `cTitleScreen` (`f_SetSongRow`, `f_AskSong`), `title_ui.cpp`, texts `song.*` in six languages |
| Played once, not repeated | `sAudio::f_PlaySong` |
| The download | the part `song` of the web's file list ([engine 26](../engine/26_WEB_DOWNLOAD_ON_DEMAND.md) §3); `cDownloads::f_RequestNow`: it comes even before the graphics quality is chosen, when everything else waits |
| The night | `cTitleScene::f_SetNight` and the sea's shaders (`ocean_common.sh`: `u_oceanNight`, `u_oceanMoon`) |

## 4. Tests

`unit.title_song_test` (the object alone), `unit.title_screen_test` (the row, the question), `scenario.title_song` (played on the desktop), `stream.title_song` (asked, downloaded and
played as on the web, on Windows).
