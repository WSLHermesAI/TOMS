> 英文原文：[52_TITLE_SONG.md](../52_TITLE_SONG.md)

# 52. 標題畫面的主題曲：「帶你回家」

業主，2026-12-31：為這個遊戲做一首歌；標題畫面加一個播放按鈕，先問要不要下載；標題後面的海從太陽變成夜晚。**2026-12-31 已在 Windows 版完成。** 網頁版還沒有。

## 1. 玩家看到什麼

1. 標題選單多了第四列**播放主題曲**，下面是歌名。滑鼠、觸控、鍵盤和手把的操作和其他列一樣。
2. **需要下載檔案的版本（網頁版）**，歌還沒下載時會跳出「要下載主題曲嗎？」和檔案大小。選「是」：這一列顯示下載百分比，下載完自動播放。選「否」：什麼都不做。
   下載過一次就會保留，之後按下去直接播放。**電腦版**的檔案本來就在遊戲裡，沒有東西要下載，所以不會問。
3. 播放時，標題後面的太陽落下、晚霞淡去、星星和月亮出現，大約一分鐘（第一次副歌）。這一列變成**停止播放**。
4. 停止或播完：10 秒內回到白天。開始遊戲也會停止播放。

標題後面是城市而不是海的時候（電腦版兩個輪流），播放歌曲會換成海。

## 2. 這首歌

國語，3 分鐘，內容是 [23](23_STORY_REVAMP.md) 的故事：男孩登上高塔，帶家人回家。從海邊的夕陽開始，在星空下結束。
歌詞、兩種歌聲和設定在 `tools/audio/song.json`；製作方法見 [engine 22 §10](../../engine/zh_TW/22_AUDIO_GENERATION.md)。遊戲裡用的是 `girl_13`（專案負責人 2026-12-31 選定）。

## 3. 組成

| 內容 | 位置 |
|---|---|
| 設定：哪首歌、音量、夜晚來去要多久 | `assets/data/title_song.json` |
| 詢問、下載、播放、結束；夜晚到了幾分 | `toms::cTitleSong`（`systems/ui/title_song.*`），獨立物件；由 `core/game_song.cpp` 回應 |
| 選單列和詢問視窗 | `cTitleScreen`（`f_SetSongRow`、`f_AskSong`）、`title_ui.cpp`，六種語言的 `song.*` 文字 |
| 只播一次，不重複 | `sAudio::f_PlaySong` |
| 下載 | 網頁檔案清單的 `song` 部分（[engine 26](../../engine/zh_TW/26_WEB_DOWNLOAD_ON_DEMAND.md) §3）；`cDownloads::f_RequestNow`：還沒選畫質、其他檔案都在等的時候也能下載 |
| 夜晚 | `cTitleScene::f_SetNight` 和海的著色器（`ocean_common.sh`：`u_oceanNight`、`u_oceanMoon`） |

## 4. 測試

`unit.title_song_test`（物件本身）、`unit.title_screen_test`（選單列和詢問）、`scenario.title_song`（電腦版播放）、`stream.title_song`（在 Windows 上模擬網頁版的詢問、下載、播放）。
