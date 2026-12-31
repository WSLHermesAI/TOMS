> 英文原文：[26_WEB_DOWNLOAD_ON_DEMAND.md](../26_WEB_DOWNLOAD_ON_DEMAND.md)

# 26 — 網頁版：只下載遊戲需要的，在需要的時候才下載

擁有者，2026-11-30：網頁版把所有資源包進同一個 `toms_game.data`，檔案太大。裡面應該只放標題畫面，以及遊戲啟動
需要的東西（shader、設定）。其他的都在遊戲第一次需要時才下載：
- **進入樓層時：** 下載這一層新出現、還沒下載過的東西（它的怪物、它的外觀），並顯示正在下載幾個檔案、多少 MB。
- **進入戰鬥時：** 如果怪物的動畫、音效、粒子還不在，就先下載。

**狀態：2026-11-30 已完成**（D1–D6，§5），在 Windows 上用串流測試驗證（§6.2）。擁有者的回答在 §7 和 §8。
**只有網頁版：** 桌面版和 Android 照舊讀檔；`--stream-test` 讓 Windows 照網頁的方式玩。

## 1. 之前與現在

| | 之前 | 現在 |
|---|---|---|
| `toms_game.data`（在 `main()` 之前下載） | **17.6 MB**（LZ4）：全部 | **2.87 MB**：核心（媒體 2.5 MB + 資料 1.5 MB，LZ4 之前；`file_plan.py` 會印出來） |
| 需要時才下載 | — | **160 個檔案，14.7 MB**，每個檔案原樣放在伺服器上（`bin/assets/`） |
| 網頁標題 | 海和 `VirtualCity.glb`（2.9 MB）輪流 | 只有海；城市不在網頁包裡（Q151b） |
| `toms_game.wasm` | 10.9 MB（gzip 後 3.3 MB） | 不變：另外的工作（D7，Q157b） |

第一次來訪在標題之後下載的（以網頁版的大小計）：第一層和它的外觀、音樂、怪物的戰鬥檔案、戰鬥的音效與特效、3D 戰鬥場景，
以及英雄的武器：約 6 MB；之後每一層只下載它新增的（新外觀約 0.5 MB，新怪物 0.1–0.9 MB）。玩家在目前這層時，下一層的檔案
會先下載。

**遊戲怎麼讀檔：** 同步，在主執行緒上。`ResourceManager::f_Get<T>(key)` 第一次用到才載入，其他幾乎所有的讀檔（資料載入、
`Audio`、RmlUi 的檔案介面）都經過 `vfs.h`。檔案是由資料指名，不是由程式：`enemies.json` → `looks.json`（戰鬥者的 `.anim`）
→ `.anim` 的圖集 → 圖集頁；樓層指名它的外觀；`battle.json` 指名戰鬥的音效、音樂和 3D 場景。所以工具能算出遊戲每個部分需要什麼。

## 2. 一張圖看懂

```
建置時（src/game/CMakeLists.txt）             執行時（瀏覽器）
─────────────────────────────────             ────────────────
tools/web/file_plan.py（web_parts.json）     toms_game.data = 核心，內含 web_files.json
  追蹤每個部分指名的每個檔案                    │
  ⇒ web_pack/core/{media,data}：核心           ├─ 標題（海）立刻出現
  ⇒ bin/web_files.json：                       │
     files {路徑 → md5, 大小}                   ├─ 每次換樓層：「讀取資料中…請稍候」
     needs {walk, fight, look/<名稱>,           │     每個檔案：IndexedDB 有、md5 和清單相同？直接用
            foe/<怪物>, gear/<物品>             │     否則下載 assets/<路徑>?h=<md5>、檢查、保存
            → 檔案}                             │     下載框：N 個檔案（X MB）、目前的檔案、已下載 MB、%
  ⇒ bin/assets/...：其他每個檔案，              ├─ f_StartCombat：它的檔案（通常已經在了）
    原樣放在伺服器上                            └─ 預先下載下一層的檔案
```

## 3. 核心和檔案清單

**`tools/web/file_plan.py`** 依照 `tools/web/web_parts.json` 分類檔案：
- **永遠不上網頁**（`exclude`）：字型（文字由瀏覽器畫）、`env/`、brawler 展示、`VirtualCity.glb`；
- **可以下載**（`downloadable`）：`actors3d/`（圖片縮小過：`pack_glb.py`，[29](29_3D_HERO.md) §8）、`anim/`、`atlas/`、`battle3d/`、`fx/`、`models/`、`music/`、`sfx/`、`stage3d/`；
- **永遠在核心**（`core`）：地圖的圖集（`atlas/game`，所有地圖圖示，Q149）、`atlas/fx`、遊戲啟動時載入的動畫；
- 其他都在核心：資料、`resources.json`、UI 文件和它們的圖、美術風格。

**部分**（清單裡的 `needs`；`game_names.h` 的 `toms::download_part`）：

| 部分 | 它的檔案 | 遊戲何時要求 |
|---|---|---|
| `walk` | `stage3d.json`（不含 looks）、樓層音樂 | 每一層 |
| `fight` | `battle.json`、`special_moves.json`、`moves.json`、`weapon_play.json`、`combat.json` 和 `monster` 外觀所指名的；`fx/battle.particle`；戰鬥程式自己指名的音效（`fightSources`） | 每一層（Q150）和每場戰鬥 |
| `look/<名稱>` | `stage3d/looks/<名稱>/` 和它在 `stage3d.json` 的那一列 | 用到這個外觀的樓層 |
| `foe/<怪物>` | 它在 `enemies.json` 的項目、它在 `looks.json` 的外觀（沿著 `base`）、它在 `actors3d.json` 的 3D 角色（[29](29_3D_HERO.md) §8） | 有這隻怪物的樓層、它的戰鬥 |
| `gear/<物品>` | 它在 `items.json` 的項目、拿著它的 3D 英雄（`actors3d.json`：戰鬥和行走） | 英雄裝備的武器；換上另一把時立刻在背景要求 |
| `song` | 標題的主題曲（`title_song.json`，[gameplay 52](../../gameplay/zh_TW/52_TITLE_SONG.md)），2.6 MB | 玩家在標題選「是」；不必等畫質問題（`f_RequestNow`） |
| `scene/<id>` | 一段劇情動畫（`cinematics/<id>.json`，[gameplay 48](../../gameplay/zh_TW/48_CINEMATIC_STORY.md)）：3D 人物和他們拿的東西、音樂、要打的怪物 | 有這段動畫的樓層 |
| `story/<id>` | 有自己主角外觀的故事（`actors3d.json` 的 `"heroOfStory"`）或有人同行的故事（`tower_run.json` 的 `"friends"`）：他們的 3D 角色 | 那個故事的樓層 |
| `town` | `town.json`（模型、天空、地面外觀）、3D 居民（`town_people.json`、`actors3d.json`） | 打開 3D 城鎮時（§4.7） |

每個部分會沿著它的檔案所指名的東西追下去：`resources.json` 的 key 或路徑、`.anim` 或 `.particle` 的 `atlases`、`.atlas` 的圖頁
（以 `.webp` 提供）、`.glb` 的圖片。**沒有任何部分追到的可下載檔案留在核心**，核心檔案指名的也一樣：遊戲讀的檔案永遠不會一直缺。

**`web_files.json`**（在核心裡是 `/assets/web_files.json`，伺服器上在網頁旁邊）：

```json
{
 "version": 26,
 "files": { "anim/monster_moss.anim": { "md5": "3fa9c1d0…", "bytes": 140211 }, "…": {} },
 "needs": { "walk": ["battle3d/moonlit_ruins/blob.glb", "music/stage_walk.ogg"],
            "foe/mossbun": ["anim/monster_moss.anim", "atlas/monster_moss.atlas", "atlas/monster_moss.webp"], "…": [] }
}
```

文字檔（`.anim`、`.particle`）原樣提供；會依類型壓縮的伺服器會送得更小。

## 4. 執行時

### 4.1 下載層和 md5 檢查

`toms::dl::Downloads`（`src/core/engine/downloads.h`），由主程式啟動（`GameSession::f_StartDownloads`）：網頁版一定啟動，
用包裡的清單；桌面版只有 `--stream-test` 時啟動。每個檔案（擁有者的設計，Q155d）：
1. **IndexedDB 裡有它，而且 md5 和清單一樣：** 直接從那裡用，不下載。
2. **沒有，或 md5 不同**（新版本改了這個檔案）：下載 `assets/<路徑>?h=<md5>`，所以瀏覽器快取永遠不會給回舊的副本。然後檢查
   大小和 md5（`toms::f_Md5Hex`，md5.h：瀏覽器沒有內建 MD5）；連同 md5 保存在 IndexedDB（`/dlcache`，掛在存檔的 `/save`
   旁邊）；並連結到它在 `/assets` 下自己的路徑，所以**每個載入程式都不用改**。
3. **啟動時**，清單已不列、或 md5 不同的保存檔案會被刪除。

另外：
- `emscripten_fetch`，同時 4 個檔案，在背景下載：遊戲迴圈繼續跑、繼續畫。
- 失敗的檔案會重試 3 次（間隔 1 秒、2 秒），之後下載框顯示原因，並有**重試**和**回到標題**。
- `vfs.h` 每次讀檔前先問下載層（`g_pfnVfsAllow`）：清單裡、還沒到的檔案就當作不存在。

### 4.2 每次換樓層

`Game::f_LoadStage`（樓梯、除錯跳樓層、讀取存檔：每一次，Q153）照舊載入樓層，然後 `f_GateOn` 要求它的部分：`walk`、
`fight`、`look/<它的外觀>`、`foe/<上面每隻怪物>`、`gear/<武器>`。在全部到齊之前，而且至少 `stage3d.json` 的 `fileCheckMs`
（300 毫秒），**遊戲是凍結的**（不更新、不收按鍵、不畫任何場景、不向主程式要 3D 場景），只顯示下載框（`overlay.rml`）：

> 讀取資料中…請稍候 &nbsp;&nbsp;（檢查中，不需要下載）
>
> 下載 70 個檔案（12.7 MB）<br>
> 目前：ground.glb（63 KB）<br>
> ━━░░░░░░░░ &nbsp;已下載 1.1 MB / 12.7 MB 8 %

不詢問（Q152）。在標題或主畫面底下載入的樓層會在背景下載，只有樓層在檔案到齊前就要顯示時，才會出現下載框。

### 4.3 進入戰鬥，以及預先下載

樓層的檢查已經包含怪物的戰鬥檔案（Q150），所以戰鬥通常都已經有了。`Game::f_StartCombat` 會再檢查一次（`fight`、每隻
怪物、武器）；有缺的就顯示同樣的框（「準備戰鬥…」），戰鬥計時停住。框關閉時，缺檔時載入失敗的會重新載入：
`ResourceManager::f_RetryFailed()`、英雄和怪物的戰鬥外觀、戰鬥的音樂和 3D 場景。**一層的檔案到齊後，下一層（第一個
往上的樓梯）的檔案會在背景下載**（Q153）。

### 4.4 沒被列出的檔案（安全網）

在任何部分要求之前就讀到清單裡的檔案：記錄下來（`[download] … was read before it was asked for`）、下載，檔案到了之後，
失敗的資源原地重新載入（`f_RetryFailed`；3D 角色也是）。還在下載的檔案不會對玩家說成找不到。音效那一次沒有聲音。串流測試遇到就失敗（結束碼 4）。畫面永遠不會停下來等網路（Q148）。

### 4.5 除錯開關和存檔的除錯分頁

**`assets/data/debug.json`**（key `data.debug`）開關每一個除錯工具，每個版本都有；目前全部開著（Q155e）。沒列出的開關視為開著。

```json
{ "saveDebugTab": true, "systemDebugPage": true, "f1DebugWindow": true, "f2StylingSpike": true, "f3Hud": true,
  "f4Perf": true, "f5UiReload": true, "f8UiInspector": true }
```

**系統分頁有「除錯：遊戲」**（`systemDebugPage`，2026-11-30）：遊戲畫面上的視窗（ImGui），收納從設定移出的遊戲測試開關：跳到任一樓層、
效能檢查、視角、第一人稱鏡頭與迷霧
（[gameplay 29](../../gameplay/zh_TW/29_FIRST_PERSON_VIEW.md) §2）。

**存讀檔有第三個分頁：除錯**（`saveDebugTab`）：每個有存檔（或損壞存檔）的欄位都有**清除**按鈕；「清除存檔 1 的資料？」詢問時
預選**否**；**是**會刪除該欄位和它的備份（「已清除存檔 1」）。用來處理舊版本留下的壞存檔（Q155c）。Q / E 或 Tab 在三個分頁間切換。

### 4.6 設定 > 下載畫質（2026-12-25；以前是下載格式，2026-11-30）

網頁版在第一次下載前會問畫質，設定頁（遊戲中和標題都有）可以更改：**高畫質**或**小檔案**。裝置用 WebP 還是 ASTC 由遊戲自己決定。檔案怎麼打包、兩種畫質各有什麼、快取怎麼保留兩種：[32](32_SMALLER_DOWNLOADS.md) §6–7。
簡單說：`web_files.json` 的 `"variants"` 列出每個檔案的副本，`cDownloads::f_SetQuality` 把副本換進各部分需要的檔案，`vfs.h` 的轉向讓遊戲讀到副本。核心的圖頁（地圖圖集、`fx`）不變。

**2026-12-28 起**這一列叫**畫面品質**：高（新增，電腦版的模型）、中（以前的「高畫質」）、低（以前的「小檔案」），同時設定繪圖：[27](27_GRAPHICS_OPTIONS.md) §1.2。

### 4.7 3D 城鎮（負責人，2026-12-24）

- **網頁版從第 47 版起開放**（負責人，2026-12-28）；2026-12-27 曾因下載量太大而鎖住。把 `town.json` 的 `"webLocked"` 改成 `true` 會再鎖住：
  「城鎮」按鈕變成灰色，按下會顯示「即將推出」，不會下載城鎮的任何檔案。Windows 版不會鎖。
- 網頁版也會出現「城鎮」按鈕。**第一次按下之前，不會下載城鎮的任何檔案**；按下後顯示下載框（新玩家是 25 個檔案、6.8 MB），
  完成後城鎮就打開。瀏覽器會保留檔案，下次不用再下載。
- 城鎮的等待是獨立的（`cFileGate::f_GateTown`）：還在下載的樓層不會拖住城鎮。「返回」會回到主畫面。
- 所有檔案到齊後，`cTownView` 才要求場景，因為失敗過的場景不會再試一次。

## 5. 完成的內容

| 步驟 | 內容 | 位置 |
|---|---|---|
| **D1** ✓ | 檔案規劃：各部分、核心、md5 清單、伺服器資料夾、大小報告 | `tools/web/file_plan.py`、`tools/web/web_parts.json` |
| **D2** ✓ | 網頁建置只打包核心（`web_pack/core`），其他複製到 `bin/assets/`，連結 `-sFETCH=1`；網頁標題只有海；`tools/package.ps1` 複製 `assets/` 和 `web_files.json`（並檢查兩個建置的清單相同） | `src/game/CMakeLists.txt`、`main_sdl.cpp`、`tools/package.ps1` |
| **D3** ✓ | `toms::dl::Downloads`（網頁：`WebSource`；Windows：`FolderSource`）、`toms::f_Md5Hex`、vfs 掛鉤、IndexedDB 的 `/dlcache`、`ResourceManager::f_RetryFailed` | `src/core/engine/downloads.*`、`md5.*`、`vfs.h`、`resource.*` |
| **D4** ✓ | 每次換樓層和戰鬥的檢查、凍結遊戲、預先下載下一層、之後重新載入 | `src/core/game/core/game_downloads.cpp`、`game_assets.cpp`（`f_LoadStage` → `f_LoadStageNow` + `f_GateOn`）、`game_combat.cpp` |
| **D5** ✓ | 下載框（`overlay.rml`）、`debug.json`、F 鍵依開關、存讀檔的除錯分頁；文字 6 種語言 | `assets/media/ui/`、`assets/data/`、`game_player_menu.cpp`、`game_session.cpp` |
| **D6** ✓ | 測試（§6）和這份文件 | |
| **D8** ✓ | 設定 > 下載格式，2026-12-25 起為下載畫質（§4.6） | `file_plan.py --texturec`、`downloads.*`、`resource_types.cpp`、`bgfx_renderer.cpp`、`game_downloads.cpp`、`game_store.cpp`、`game_ui.cpp`、`main_sdl.cpp` |
| **D7** | 之後另外做：縮小 `.wasm`，並在載入時於頁面顯示進度條（Q157b） | |

**新的怪物、武器或樓層外觀都不用做任何事：** 工具會從資料找到它的檔案。新種類的檔案，或程式自己指名的檔案，可能要在
`web_parts.json` 加一行（`fight`、`core`）；串流測試會告訴你。

## 6. 測試

### 6.1 單元測試

- `unit.md5_test`：RFC 1321 的值和區塊邊界。
- `unit.downloads_test`：清單、下載到媒體根目錄和快取、vfs 掛鉤和沒人要求的讀取、錯誤的 md5 重試 3 次後再按重試、下一個版本
  從快取刪掉改過的檔案。
- `tools.file_plan`（`tools/web/file_plan_test.py`）：用假遊戲檢查每個部分的檔案、`.webp` 圖頁、核心規則、伺服器和核心資料夾、
  第二次執行會移除清單不再列的檔案。
- `scenario.save_debug_clear`：除錯分頁清除欄位 1，欄位 2 不動。

### 6.2 在 Windows 上：串流測試

`toms_game --stream-test=<資料夾> [--stream-speed=<MB/s>]`：桌面版遊戲只從核心開始，其他檔案從 `file_plan.py` 排好的資料夾
「下載」（由 `tests/stream/run_stream.cmake` 產生；圖頁是 PNG，和桌面版讀的一樣）。在要求之前就讀到檔案，執行就失敗（結束碼 4）。

| 測試 | 內容 |
|---|---|
| `stream.walk_3d` | 3D 的 F01：外觀、walk、上面的怪物、武器；預先下載下一層 |
| `stream.battle_3d` | 3D 場景上的戰鬥 |
| `stream.battle_boss` | 頭目的登場：它的音效和特效 |
| `stream.cinematic` | F03 救麵包師的動畫：人物、道具、音樂和戰鬥 |
| `stream.town` | 主畫面、打開城鎮、下載它的檔案、走到村莊的房子（§4.7） |
| `stream.download_box` | 在樓層檔案下載途中停下：`test-run/stream/download_box/download_box.png` 顯示下載框 |
| `stream.format_switch` | 設定 > 下載畫質：往下到小檔案、按是：已存檔並要求重新啟動（§4.6） |
| `stream.astc_battle` | 用小檔案和 ASTC 的戰鬥，解壓並畫出（Windows 上由 bgfx 解開 ASTC） |
| `stream.small_battle` | 同一場戰鬥，圖片用 WebP |
| `stream.format_hidden` | 不支援 ASTC 的裝置（`--stream-astc=off`）：同樣有兩種畫質 |
| `stream.title_format` | 標題的設定頁：往下到小檔案、按是：存檔並要求重新啟動 |
| `stream.first_quality` | 還沒選過畫質時按新遊戲：先詢問，再以小檔案開始 |
| `stream.late_quality` | 像網頁一樣，標題出現後才讀到存下的品質（`--stream-late=<幀數>`）：新遊戲、進塔、故事開始 |

### 6.3 網頁

網頁版可以編譯和連結（2026-11-30：`toms_game.data` 2.87 MB，`bin/assets/` 160 個檔案）。還沒在瀏覽器裡玩過：`web.smoke` 在
`tests/test_switches.json` 裡是關閉的，擁有者要求時再跑。手動試的方法：`tools\build_web.cmd release`、
`tools\serve_web.cmd`，然後瀏覽器的網路面板會顯示每個檔案被下載的時候。

## 7. 給擁有者的問題

這裡沒有做不到的事。下面是困難的部分，以及會改變做法的選擇。

| # | 問題 | 預設 | 建議 (Yours) | 回答 (Answer) |
|---|---|---|---|---|
| Q148 | **遊戲讀檔的那一刻沒辦法才去下載**，除非讓畫面停下來等網路。瀏覽器不允許這樣等，除非用 Asyncify（程式更大、更慢）或把遊戲移到 worker 執行緒。所以計畫是**事先**找出每個檔案（工具），在樓層或戰鬥之前下載，再加一個安全網把晚到的檔案重新載入（§4.4）。可以嗎？ | 未動工 | **可以**：事先找出 + 安全網；不為此用 Asyncify | **照建議**（2026-11-30） |
| Q149 | **樓層上的怪物圖示：** 地圖上所有圖示都在同一張共用圖集頁（`game.atlas`，WebP 132 KB）。每隻怪物的圖示分開下載，就得把這一頁拆開。圖示全部留在核心？ | 未動工 | **留在核心**：132 KB 包含所有圖示。樓層的下載是外觀、音樂和戰鬥檔案 | **照建議**（2026-11-30） |
| Q150 | **戰鬥檔案什麼時候下載：** 戰鬥開始時才下載（每隻新怪物的第一場戰鬥要等 1–3 秒），還是樓層一顯示就在背景下載（戰鬥很少要等）？ | 未動工 | **從樓層開始在背景下載**，還沒下載完戰鬥才等 | **照建議**（2026-11-30） |
| Q151 | **網頁版的標題場景：** 它在海（不需要檔案）和 `VirtualCity.glb`（2.9 MB）之間輪流。城市放進核心，核心約 6.5 MB；不放，約 3.5 MB | 未動工 | **第一次來訪顯示海**；城市在背景下載，下次來訪才顯示 | 移除 `VirtualCity.glb`；標題現在只顯示海（回問：§8） |
| Q152 | **下載前先問？** 顯示「下載 3 個檔案（1.2 MB）？確定 / 取消」，還是只顯示下載條？ | 未動工 | **只顯示下載條**；超過 10 MB 才問（現在沒有那麼大的） | 不問：顯示「下載 N 個檔案（X MB）」，以及每個檔案的進度：檔名和大小、已下載 MB、百分比 |
| Q153 | **遊玩時預先下載：** 不預先、下一層的包，還是在背景一點一點下載全部？ | 未動工 | **下一層的包**，在目前這層的下載完之後 | 預先下載；但每次換樓層仍要檢查檔案（除錯工具跳樓層可能跳到沒有資料的樓層）：「讀取資料中…請稍候」，需要下載就照 Q152 |
| Q154 | **包還是單一檔案：** 每組一個包（§3，請求較少，裡面用 LZ4），還是每個檔案各自下載（較簡單，約 300 個請求）？ | 未動工 | **包** | 「需要的檔案分開放在網頁伺服器上，讓使用者可以下載（也可以測試）」（回問：§8） |
| Q155 | **設定裡加「清除已下載的資料」按鈕**，並顯示用了多少 MB？ | 未動工 | **要**，放在設定裡；不動存檔 | 每個檔案加版本參數（`?v=<版本號>`），新版本全部重新下載；另加一個清除存檔的測試按鈕（解決舊版存檔問題）（回問：§8） |
| Q156 | **Android 也要嗎？** APK 裡也是同樣的 17.6 MB。同樣的包可以讓 APK 變小 | 未動工 | **現在只做網頁**；Android 等您要求再做 | 不用：Android 把所有檔案放在手機裡 |
| Q157 | **程式本身（`.wasm`，10.9 MB）也是一開始就要下載。** 它不在這份計畫內。另外當成一個工作來看它的大小（建置參數、連結了什麼）？ | 沒看過 | **要，之後再做**，在 D1–D6 之後當成獨立的工作 | 問：「wasm 一定要先下載，什麼都不能排在它前面？」（回答：§8） |

## 8. 擁有者的回答（2026-11-30）和它們改變了什麼

**已決定**（Q148、Q149、Q150 照建議；Q152、Q153、Q156 是擁有者自己的回答）：
- **Q152，下載框：** 不詢問。框裡顯示整個下載和目前正在下載的檔案：
  > 下載 12 個檔案（3.4 MB）
  > 目前：monster_moss.webp（320 KB）
  > 已下載 1.8 / 3.4 MB　━━━━━░░░░ 53 %
- **Q153，每次換樓層都重新檢查：** 下一層會預先下載，但換樓層時不依賴它。每次 `f_LoadStage`（樓梯、除錯跳樓層、讀取存檔）
  在對照清單檢查這層的檔案時顯示 **「讀取資料中…請稍候」**，有缺的就顯示 Q152 的下載框，然後才顯示樓層。
- **Q156：** Android 的所有檔案都在 APK 裡，不用改。

**Q157，擁有者問：「wasm 一定要先下載，什麼都不能排在它前面？」** 是的。`.wasm` 是遊戲的程式，它到之前遊戲的任何部分都
不能執行。但不是「先 wasm、再檔案」：瀏覽器是**同時**下載 wasm 和核心資料，而且頁面（`shell.html`）可以從第一個位元組就
顯示進度條。在網路上 wasm 比在磁碟上小：用 gzip **10.9 MB → 3.3 MB**（實測），前提是伺服器有壓縮（GitHub Pages 下次發佈時
確認）。核心資料本來就壓縮過了（LZ4、WebP、OGG）：17.6 MB 用 gzip 只到 15.9 MB，所以這份計畫是把它拆開，而不是壓縮。

**回問**（工作要等這些回答）：

| # | 問題 | 預設 | 建議 (Yours) | 回答 (Answer) |
|---|---|---|---|---|
| Q151b | **移除城市：** 只從網頁版移除（桌面版標題保留），還是全部移除：每個平台的標題都是海，並從版本庫刪除 `VirtualCity.glb`（git 歷史仍保有它）？`--title-scene=<file.glb>` 保留，用來試模型 | 網頁標題輪流顯示海和城市 | **全部移除**，刪除檔案，保留 `--title-scene` | **只從網頁版移除**：網頁包不放 `VirtualCity.glb`，標題只有海；桌面版不變（2026-11-30） |
| Q154b | **「分開放在網頁伺服器上」：** (A) 包，每個包是一個有自己網址的檔案；還是 (B) 不用包：每個檔案原樣放在伺服器上（`assets/anim/monster_moss.anim?v=12`），約 300 個小下載？B 符合 Q152 每個檔案的進度，也讓任何人能在瀏覽器打開單一檔案測試；A 的請求較少 | §3 的包（A） | **B，單一檔案**：大小幾乎一樣（大部分是 WebP 和 OGG） | **B，單一檔案**（2026-11-30）。擁有者問為什麼有 A：請求較少，而且包可以自己壓縮文字檔。B 的文字檔（`.anim`、`.particle`、`.json`）用伺服器會壓縮的方式提供，或在建置時壓縮 |
| Q155b | **版本參數（`?v=12`）和儲存的副本：** 把下載的檔案依版本存在 IndexedDB（同版本回來的玩家什麼都不用下載；新版本清掉舊的、重新下載），還是什麼都不存、靠瀏覽器快取（GitHub Pages 約 10 分鐘）？ | §4.1 IndexedDB、依 hash 命名的包 | **依版本存在 IndexedDB**，版本改變時清除 | 擁有者問 IndexedDB 是什麼，以及有沒有比每個檔案加版本參數更好的方法：見 Q155d |
| Q155c | **清除存檔的測試按鈕：** 放在哪裡、誰看得到？也清除已下載的檔案嗎？ | 未動工 | **標題畫面，只有網址帶 `?debug=1` 時出現**；有確認框；清除存檔和已下載的檔案 | **存讀檔加第三個分頁：存檔 / 讀檔 / 除錯。** 除錯分頁列出存檔欄位，每個有「清除」按鈕，再跳出「確定嗎？是 / 否」（2026-11-30） |
| Q157b | **之後另外做一個縮小 wasm 的工作**（建置參數、拿掉網頁遊戲用不到的程式），並在載入時於頁面顯示進度條？ | 沒看過 | **要，在 D1–D6 之後** | **要**，在 D1–D6 之後（2026-11-30） |

**IndexedDB** 是瀏覽器給每個網站的儲存空間（存檔已經放在那裡，`/save`）。檔案會一直保留到玩家清除網站資料，離線也能用。
每個檔案加版本參數（`?v=12`，擁有者的想法）可行，但每次更新所有檔案都會重新下載，連沒改的也是。**網址裡放檔案自己的 hash**
（`monster_moss.anim?h=3fa9c1`）更好：改過的檔案網址就變了，永遠不會用到舊的副本；沒改的檔案網址不變，更新後仍留在瀏覽器快取裡。
這樣瀏覽器快取就夠了，不需要 IndexedDB。

| # | 問題 | 預設 | 建議 (Yours) | 回答 (Answer) |
|---|---|---|---|---|
| Q155d | **檔案怎麼避免用到舊副本：** (1) 每個檔案加遊戲版本（`?v=12`）：每次更新全部重新下載；或 (2) 每個檔案自己的 hash（`?h=3fa9c1`）：只有改過的檔案重新下載。兩種都靠瀏覽器快取，不用 IndexedDB | 未動工 | **(2) 檔案的 hash**，只用瀏覽器快取 | **檔案清單列出每個檔案的 md5；IndexedDB 連同 md5 保存檔案；md5 不同就重新下載，網址帶 md5**（擁有者，2026-11-30）：§4.1 |
| Q155e | **存讀檔的除錯分頁：** 每個版本都有（發佈的網頁版玩家也看得到），還是只有網址帶 `?debug=1` 時和桌面除錯版才有？ | 未動工 | **只有 `?debug=1`** 和除錯版 | **目前每個版本都有**，每個除錯工具在設定檔裡開關（`assets/data/debug.json`，§4.5）（2026-11-30） |

第 1 到 6 節描述依這些回答完成的內容（2026-11-30）。
