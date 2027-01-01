> 英文原文：[25_PERFORMANCE.md](../25_PERFORMANCE.md)

# 25 — 效能檢查：每一格畫面花在哪裡，顯示在畫面上，也寫進檔案

擁有者，2026-11-26：遊戲要能說明每一格畫面的時間花在哪裡，依主要的更新與繪製分開，並列出 draw call 與三角形數量，
即時顯示在畫面上；持續一整秒低於 30 fps 時，把花時間的地方寫成紀錄檔（2026-11-26：30 fps，之後 30 秒不再寫，同一原因不寫第二次）。

## 1. 使用方式

| | |
|---|---|
| **F4** | 任何畫面皆可，包括標題：**Performance** 視窗（ImGui）：最近一秒的 fps 與每格時間（低於 30 fps 顯示紅色）、GPU 時間、draw call、三角形、compute 呼叫、**VRAM 已用 / 總量**（§2）、**RAM** 同樣顯示（[33](33_MEMORY.md)）、最近 300 格的時間圖、每個區段的平均與最大值（Update、Render、Frame）、計數器、各 view 的 GPU 時間、**Dump now** 按鈕，以及自動紀錄的開關 |
| **自動紀錄** | 一整秒內結束的畫面少於 30 格（或單一格超過一秒）時，在開始 3 秒後：寫出 `log/perf_dumps/perf_<日期>_<時間>_<n>.txt`（與 `log/toms.log` 同在 git 忽略的 `log/` 資料夾），並在主控台印一行說明原因（最花時間的兩個區段，不算 `frame.present`：「render.game + render.walk3d」）。之後 30 秒內不再寫，且要等遊戲恢復速度；本次執行已寫過同一原因的變慢不再寫（主控台會說明） |
| **設定 > 效能檢查：開 / 關** | 沒有鍵盤時開同一個視窗（手機、手機上的網頁）：遊戲選單、系統、設定的最後一行；視窗的 ✕ 也能關閉 |
| **Ctrl +** / **Ctrl −** | F4 視窗的文字放大 / 縮小一級（10%），50% 到 300%（`=`/`+` 與 `-` 鍵，或數字鍵盤的）；視窗隨之變大；也可按視窗裡的 **A−** / **A+** |
| `--perf-dump=on` / `off` | 自動紀錄；預設 **開**，腳本執行（`--frames`、`--fixed-dt`）時 **關**：測試慢不算 |
| `--perf-dump=exit` | 結束時寫出最後 2 秒：用來量測一個場景，例如情境測試 |

紀錄內容：原因與位置（繪圖後端、遊戲狀態、樓層）、fps、每個區段的平均與最大值、計數器、各 view 的 GPU 時間，以及最後 2 秒
每一格的時間、GPU 時間、draw call、三角形與最花時間的三個區段。

## 2. 量測內容

**區段**（CPU 時間，毫秒，每格加總；會巢狀：`render.particles` 也包含在 `render.battle` 與 `render.game` 裡）：

| 區段 | 位置 |
|---|---|
| `update.game` | `Game::f_Update` 全部 |
| `update.map_objects`、`update.battle_rig`、`update.monster_rig`、`update.battle_fx`、`update.backdrop`、`update.battle_logic`、`update.event_log`（事件分頁的新消息點） | 它的各部分 |
| `update.particles` | **所有**粒子特效的更新（引擎的 `EffectInstance::f_Update`：戰鬥、背景、舞台火焰、預覽） |
| `update.anim` | 所有動畫播放器（`AnimPlayer::f_Update`） |
| `update.stage3d` | 3D 舞台的請求與載入（`BattleStage::f_Request` / `f_Poll`） |
| `update.ui` | UI 全部：`update.ui_build` 遊戲產生 UI 狀態（`Game::f_BuildUiState`）、`update.ui_sync` 放入資料模型、`update.ui_rml` RmlUi 的更新（有變的綁定、樣式、版面） |
| `render.game` | `Game::f_Draw` 全部；`render.walk3d`、`render.battle` 是它的部分；`render.sprite_submit` 是把 sprite 批次交給 bgfx |
| `render.particles` | **所有**粒子特效的繪製（`EffectInstance::f_Draw`） |
| `render.stage3d_battle`、`render.stage3d_walk`、`render.stage3d_sprites`、`render.title_scene` | 3D 場景（glTF）與站在其中的 sprite |
| `render.ui`、`render.imgui` | RmlUi 文件、除錯視窗 |
| `frame.present` | `bgfx::frame()`：等待 GPU 與螢幕（開啟 vsync 時，60 Hz 一格剩下的時間會出現在這裡） |

**計數器**（每格）：`particles.live`（繪製的特效中存活的粒子）、`particles.effects`、`particles.gpu_emitters`、
`anim.players`、`sprites.quads`。

**GPU**（bgfx 統計，最近完成的一格）：draw call、三角形（list 與 strip）、compute 呼叫、整格的 GPU 時間，以及各 view 的
GPU 與 CPU 時間（bgfx profiler，在 F4 視窗開啟或自動紀錄啟用時開啟）。view 有名稱：`clear`、`game`、`ui`、`top`、`imgui`、
`3d shadow` / `3d opaque` / `3d blended`（標題、戰鬥或樓層的 3D 場景）、`capture`、`layer`。整格的 GPU 時間包含等待 vsync；
各 view 的時間才是實際工作。

**顯示卡記憶體**（2027-01-01；`cVideoMemory`，`src/engine/src/video_memory.h`，每秒讀兩次）：本遊戲用了多少、顯示卡的總量，以及 bgfx 自己統計的貼圖與繪製目標大小。
超過 Windows 當下允許遊戲使用量的 85% 時，這一行變紅（其他程式也在用時，可用量會小於總量）。在 Windows 上，數字來自系統（DXGI），各廠牌都適用；
內建於處理器的顯示晶片，總量是它可共用的 RAM。其他平台只有 Vulkan 有這些數字；網頁版顯示 "not known here" 與貼圖大小。自動紀錄檔裡也有這一行。

## 3. 加入量測

```cpp
#include "perf.h"
{ toms::perf::Scope l_oPerf(toms::perf::section::g_pszRenderParticles); ... }   // 區塊的時間計入區段
toms::perf::f_Count(toms::perf::counter::g_pszParticlesLive, l_iN);             // 本格計數器加上
```

新的區段或計數器：在 `src/core/engine/perf.h`（`section` / `counter`）加一行（名稱不寫死字串，docs/project/12 §7），
再在執行處加 `Scope` 或 `f_Count`。名稱開頭（`update.`、`render.`、`frame.`）決定它在 F4 視窗的哪個表格。`perf.h`
只有標頭：不含遊戲而建置 `particle_fx.cpp`、`anim_player.cpp` 的粒子與動畫工具不需改動。只用於主執行緒。一個 scope
花費兩次讀取時鐘。

主程式（`main_sdl.cpp`）在 `bgfx::frame()` 之後以 `GameSession::f_EndPerfFrame()` 結束每一格。

## 4. 第一次量測（2026-11-26）

F30 頭目戰，Direct3D 11，vsync 開：2 秒內 57 fps，102 個 draw call，約 80 000 個三角形；遊戲本身的 CPU 工作每格不到 1 ms
（UI 0.4 ms 最多），GPU 約 0.9 ms（3D 舞台的 opaque view 0.5 ms）。有一格 43 ms：`render.ui` 39 ms，是 RmlUi 第一次繪製
頭目名稱橫幅（它的字形）。`frame.present` 的時間（15 ms）是 vsync 的等待。

**UI（擁有者的量測，F30 地圖：`update.ui` 13 ms，32 fps）。** 那是 **Debug** 建置（Visual Studio 的 F5）：每個區段都是 Release
的 15 到 40 倍（本機 `render.walk3d` 9.9 ms 對 0.25，`update.ui` 6.1 ms 對 0.42）。UI 大部分時間花在 RmlUi 每格重新檢查所有文件的
每個綁定，連隱藏的畫面也算（`GameUi::f_Sync` 呼叫 `DirtyAllVariables`）。現在只重新檢查顯示中的畫面，畫面關閉那一格再檢查一次：
F30 地圖 `update.ui` 在 Release 0.42 → 0.21 ms，Debug 6.1 → 1.6 ms（48 → 60 fps）。Debug 下剩下最大的是 `render.walk3d`（10 ms）。
請以 Release 判斷速度（`tools\build.cmd`，或 Visual Studio 的 `windows-release` 設定）；Debug 是用來逐步除錯的。

## 4b. Debug 版只有 22 fps（2026-12-02）

擁有者的 F4 顯示第一人稱樓層 22.6 fps：`render.walk3d` 24.5 ms（CPU），3D 畫面在 GPU 上約 35 ms。這是 **Debug 版**
（`Build/windows-debug`）；Release 版同一場景不限幀時約 1.2 ms 一格。兩個原因：

| 原因 | 修正 | Debug，第一人稱（不限幀） |
|---|---|---|
| bgfx 的 `bgfx_compile_shaders` 在 Debug 下以 `-O 0` 編譯所有 shader：樓層的 shader（4 盞燈、3×3 陰影取樣、迷霧）在 GPU 上慢約 35 倍 | `toms_compile_shaders`（`cmake/TomsShaders.cmake`）：同樣的編譯，所有組態都用 `-O 3`（不修改 bgfx 的檔案） | 37.8 → **5.9 ms** 一格 |
| 走樓層的畫面每格、每個精靈都去查 `stage3d.json` 的 json（`value()` 會複製整個物件）；樓層的 stage 資料每格做出並轉成文字 3 次 | `Game::Stage3DView`（`f_LoadStage3DView`）：數值只讀一次；樓層資料與其 key 保留到樓層改變（`f_Walk3DStage`、`f_Walk3DStageKey`、帶 key 的 `BattleStage::f_Request`） | `render.walk3d` 24.5 → **1.8 ms** |

Release，第一人稱，不限幀：1.2 → 0.45 ms 一格。**請用 Release 判斷速度**（`Build/windows-release`）；Debug 用來逐步除錯。

**主畫面只有 54 fps（Debug，同一天）。** 它的「GPU 17.8 ms」是在等螢幕（開垂直同步時，GPU 數字會撐滿整格）；真正的瓶頸是 CPU：
`update.ui` 7.3 ms、`update.game` 5.6 ms。

| 原因 | 修正 | Debug，主畫面，擁有者的存檔（2670×1956，不限幀） |
|---|---|---|
| Debug 下所有第三方函式庫都沒有最佳化（RmlUi 最多：`update.ui`） | `cmake/TomsDependencies.cmake`：Debug（MSVC）下抓取的函式庫以 `/O2 /Ob2` 編譯（去掉 `/Od`、`/Ob0`、`/RTC1`）；執行階段 `/MDd` 與 `_DEBUG` 不變，所以和遊戲共用同一套 STL。遊戲自己的程式維持 `/Od`。`TOMS_DEBUG_OPTIMIZE_DEPS=OFF` 可關閉 | `update.ui` 7.3 → 4.5 ms |
| 事件分頁的新消息點每格都把整個事件紀錄做出來（每個章節和事件，連同文字）：存檔進度多時 5.6 ms | 每秒看兩次（`m_iEventLogCheckEveryMs`）；以 `update.event_log` 量測 | `update.game` 5.75 → 0.3 ms |
| 合計 | | **87 → 165 fps**（Release：約 2400 fps） |

**寫入位置**（擁有者：紀錄、log 和測試資料要放在 git 不收的資料夾）：遊戲旁的 `log/toms.log` 與 `log/perf_dumps/`；`**/save/cache/`
（天空快取）和 `perf_dumps/`（舊位置）也被忽略。

## 4c. 開打時整個遊戲停住（2026-12-28）

擁有者：「射箭時整個遊戲卡住」（弓，N01 樓，Debug 版）。那次執行的紀錄檔顯示，開打時有一格花了 1298 ms，在 `update.backdrop`。
射箭過程本身沒有找到長時間停頓：拉弓、命中、射偏都在每格 20–48 ms。

| 原因 | 修正 | Debug |
|---|---|---|
| 第一場戰鬥在遊戲的執行緒上讀取並解析 `battle.particle`（1.1 MB） | `cParticleRes::f_ReadAhead`：遊戲啟動時在另一條執行緒讀取並解析，第一次 `f_Get` 直接取用（`cResourceManager::f_ParkAhead`／`f_TakeAhead`） | 開打時最長的一格約 1300 → 184 ms |
| 怪物攻擊時按住並拖動，軌跡逐點繪製：每格多一個 UI 元素，沒有上限（每個約 0.8 ms） | 每移動 3 像素才記一點，線最多畫 24 段（`toms::f_ThinStroke`） | 按多久就升多久 → 停在約 27 ms |

剩下的 184 ms 主要是 3D 人物第一次送進 GPU（Debug 約 110 ms）。

**停頓寫進 log。** 檢查器寫出一份紀錄後會安靜 30 秒，緊接著的第二次停頓就沒有記錄。現在任何超過 250 ms 的一格（`m_dFreezeMs`）都會在
`log/toms.log` 寫一行：`freeze: 1298 ms: update.game 1279.0, ... (battle, stage N01)`。

## 5. 檔案

| 內容 | 位置 |
|---|---|
| 檢查器（區段、計數器、歷史、紀錄檔） | `src/core/engine/perf.h` |
| 視窗（F4） | `src/core/engine/perf_window.h`（`toms::perf::cPerfWindow`，獨立的物件：`f_Draw`、`f_StepFont`、`f_Summarize`；docs/project/12 §8） |
| view 名稱、每格的 GPU 數字；建立與繪製視窗 | `src/game/src/game_session.cpp`（`f_NameViews`、`f_EndPerfFrame`、`m_oPerfWindow`） |
| bgfx 統計 | `src/engine/src/bgfx_host.cpp`（`f_BgfxHostFrameStats`、`f_BgfxHostSetProfiler`、`f_BgfxHostSetViewName`） |
| 選項、`frame.present`、結束時的紀錄 | `src/game/src/main_sdl.cpp` |

## 2026-12-24 的決定

來自決定規劃（[project 16](../../project/zh_TW/16_DECISION_PLAN.md)）。

| 問題 | 答案 | 決定者 |
|---|---|---|
| **渲染執行緒（桌面版）：** bgfx 已經把每個繪製呼叫記錄在它自己的命令緩衝區，由 `bgfx::frame()` 交給 GPU；目前這在遊戲的執行緒上完成（`bgfx_host.cpp` 在 `init` 之前呼叫 `bgfx::renderFrame()`）。要讓 bgfx 有自己的渲染執行緒，讓第 N 幀的 GPU 工作與第 N+1 幀的更新同時進行嗎？ | 現在不做。只有 F4 顯示「把畫面交給顯示卡」佔了一幀相當的時間才做 | Claude |
