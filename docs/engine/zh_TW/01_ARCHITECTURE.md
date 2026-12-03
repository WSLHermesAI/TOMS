# 01 — 架構：現有遊戲如何在 Qt + bgfx 上執行

> 英文原文：[01_ARCHITECTURE.md](../01_ARCHITECTURE.md)

## 1. 分工

兩個最上層的資料夾：**`assets/` 放所有遊戲內容，`src/` 放所有原始碼。**

```
TOMS/                     the repository root
  CMakeLists.txt  CMakePresets.json  launch.vs.json
  cmake/          prerequisite checks (popups + links), third-party downloads
  tools/          check_env, build.cmd, build_web.cmd, serve_web.cmd, web_smoke_test.mjs
  docs/           these documents
  assets/         ALL GAME CONTENT (no code)
    media/        sprites, sfx, fonts           (TOMS_ASSET_DIR; mounted at /assets on the web)
    data/         stages, story, dialogue, items (TOMS_DATA_DIR;  mounted at /data)
  src/            ALL SOURCE CODE
    engine/       toms_bgfx: BgfxRenderer, bgfx host, ImGui-on-bgfx, shaders (.sc)
    game/         GameSession, main_sdl.cpp (desktop + web), compat/ shims, web/shell.html
    editor/       ui_editor, battle_editor (Qt6 + the shared bgfx viewport, the game beside the panels)
    core/         the core game code (engine/ + game/), compiled unmodified (TOMS_CORE_SRC)
    third_party/  vendored headers: json, stb, miniaudio (TOMS_THIRD_PARTY_DIR)
```

`media/` 和 `data/` 必須是同層資料夾：遊戲程式碼以 `<media>/../data/...` 讀取資料
（configure 會檢查這點）。舊的 Vulkan 專案在 2026-09-27 移除（commit `979bcf3`）；
它的遊戲程式碼、內容、標頭和關卡編輯器已還原到上面的資料夾。建置時
**不修改** `src/core` 就直接編譯它；第 3 階段會就地重寫它，並在重寫 `src/engine` 時把 `src/game` 合併進去
（[03](../../project/zh_TW/03_MIGRATION_PLAN.md)）。舊專案的其他東西
（Vulkan/WebGPU 渲染器、舊的建置檔、`docs/EngineBlueprint`）只留在 git 歷史中
（`git show 979bcf3^:<path>`）。

## 2. 建置目標以及誰連結誰

```mermaid
flowchart BT
    subgraph third["third party (FetchContent)"]
        BGFX["bgfx + bx + bimg"]
        SDL["SDL3"]
        IMGUI["Dear ImGui 1.90.9"]
        GLM["glm"]
        QT["Qt 6 Widgets (installed)"]
    end
    ENG["toms_bgfx<br/>BgfxRenderer · bgfx host · ImGui renderer · embedded shaders"]
    LEG["toms_core<br/>src/core/game + src/core/engine (unmodified)"]
    HOST["toms_game_host<br/>GameSession (input + frame)"]
    GAME["toms_game.exe<br/>SDL3 window"]
    ED["ui_editor.exe · battle_editor.exe<br/>Qt editors beside the game"]
    BGFX --> ENG
    IMGUI --> ENG
    IMGUI --> LEG
    GLM --> LEG
    ENG --> HOST
    LEG --> HOST
    HOST --> GAME
    SDL --> GAME
    HOST --> ED
    QT --> ED
```

**發行規則：** 只發行 `toms_game.exe`。它連結 bgfx 和 SDL3，**不含 Qt**。
`windows-shipping` preset 會關掉編輯器，也完全不搜尋 Qt，所以沒有 Qt 的機器
也能建置要發行的遊戲。

## 3. 舊程式碼如何不修改就在 bgfx 上執行

舊遊戲自己建立它的渲染器：

```cpp
// src/game/core/game_assets.cpp (unchanged)
ren = new Renderer();          // was the Vulkan renderer
ren->init(1280, 720);
```

`toms_core` 編譯這些原始碼時，**include 路徑的第一順位是 `src/game/compat/`**。
那個資料夾有它自己的 `renderer.h`：

```cpp
// game/compat/renderer.h
#include "bgfx_renderer.h"
using Renderer = toms::next::BgfxRenderer;
```

所以 `#include "renderer.h"` 和 `new Renderer()` 會解析成同一個
`IRenderer` 介面（`src/core/engine/render_iface.h`）的 bgfx 實作，桌機和 web 都一樣。舊的 Vulkan、
WebGL 和 WebGPU 渲染器、它們的 ImGui 層，以及舊的 GLFW / Emscripten 進入點，
都在 2026-09-27 移除（留在 git 歷史中）。

`BgfxRenderer` 重現 Vulkan 渲染器的輸出：

| 行為 | 舊的 Vulkan `renderer.cpp`（已移除） | `BgfxRenderer` |
|---|---|---|
| 設計解析度 | 1024×768，加黑邊 | 相同（`computeAspectFitViewport`、`deviceToDesign`） |
| 繪製順序 | 先畫所有 sprite，再畫所有文字 | sprite 一個批次；所有文字和 UI 都用 RmlUi（[01](../../gameplay/zh_TW/01_RMLUI.md)） |
| Atlas | RGBA8 sRGB、nearest、clamp | `BGFX_TEXTURE_SRGB`、point、clamp |
| 混色 | src-alpha / inverse src-alpha | `BGFX_STATE_BLEND_ALPHA` |
| 純色方塊 | 只有色調 | 相同（`fs_sprite.sc`） |
| 背景 | sRGB swapchain 上的 `kBackgroundClearColor` | 相同顏色，`BGFX_RESET_SRGB_BACKBUFFER` |
| `savePNG` | 空實作 | 透過 bgfx 真正截圖 |

和 Vulkan 渲染器不同，`BgfxRenderer` 不擁有視窗。**宿主（host）**擁有視窗
和 bgfx；渲染器只建立貼圖並送出繪製。

## 4. 一個畫面

```mermaid
sequenceDiagram
    participant Host as Host (SDL3 loop or Qt timer)
    participant S as GameSession
    participant G as Game (src/core)
    participant R as BgfxRenderer
    participant B as bgfx
    Host->>S: frame(dt, InputState, backbuffer size)
    S->>G: update(dt), key/mouse actions (ported from old main.cpp)
    S->>S: ImGui new frame; F1/F2 developer windows
    S->>G: draw() (the world)
    G->>R: begin / drawSprite / end
    R->>B: view 0 clear, view 1 letterboxed sprites, view 3 sprites over the UI (setLayer 1)
    S->>G: buildUiState() -> RmlUi documents (game_ui.cpp)
    S->>B: view 2 RmlUi (all UI), view 4 ImGui
    Host->>B: bgfx::frame()
```

- **View：** 0 = 清除整個 backbuffer，1 = 設計空間中的遊戲，2 = ImGui。更多的 view
  （例如 3D pass）會插在遊戲 view 之前。
- **單執行緒 bgfx：** 在 `bgfx::init()` 之前先呼叫 `bgfx::renderFrame()`，所以渲染
  在呼叫端的執行緒進行。SDL 迴圈和 Qt timer 都是這樣預期的。
- **輸入：** `GameSession` 接受與工具包無關的 `InputState`（按鍵狀態、以 backbuffer
  像素表示的滑鼠）。SDL3（`main_sdl.cpp`）和 Qt（`bgfx_viewport.cpp`）各自從自己的事件填入它，
  所以兩者玩起來一樣。按鍵規則是舊的
  GLFW `main.cpp`（2026-09-27 移除）逐行移植過來的。

## 5. 編輯器中的 Qt + bgfx

`BgfxViewport`（一個 `QWidget`）是 bgfx 在 Qt 中繪製的地方：

1. 這個 widget 有自己的原生視窗：`Qt::WA_NativeWindow`，加上 `WA_PaintOnScreen` 和一個
   回傳 `nullptr` 的 `paintEngine()`，所以 Qt 永遠不會蓋過 bgfx 繪製。
2. 第一次 `showEvent` 時，widget 的 `winId()`（一個 `HWND`）會以
   `platformData.nwh` 傳給 `bgfx::init`。
3. 一個 `QTimer` 先呼叫 `GameSession::frame()`，再呼叫 `bgfx::frame()`。開啟 vsync 時，`bgfx::frame()`
   控制迴圈的節奏；Qt 事件在畫面之間處理。
4. `resizeEvent` 以**裝置像素**大小呼叫 `bgfx::reset`
   （`width() * devicePixelRatioF()`），所以 HiDPI 是正確的。
5. 鍵盤和滑鼠會對應到 `InputState`。`focusNextPrevChild` 回傳 `false`，所以 Tab
   會送到遊戲（關卡選擇），而不是移動 Qt 的焦點。

讓它保持穩定的規則：

- **每個行程只有一個 bgfx。** 第二個 viewport（例如 prefab 預覽）必須使用
  `bgfx::createFrameBuffer(nativeWindowHandle, w, h)` 和它自己的 view ID，而不是第二次
  `bgfx::init`。
- **不要改變 viewport 的父元件**（例如把它變成浮動的停駐面板）。改變父元件會
  重建 `HWND`，bgfx 就需要新的 handle。讓它保持為中央 widget 或固定的
  分頁；如果之後需要浮動的 viewport，就在 `QEvent::WinIdChange` 時重建它的 frame buffer。
- **依序關閉：** 先 `GameSession::stop()`（貼圖、程式），再 `bgfx::shutdown()`，
  而且要在 widget 的視窗還存在時。`~BgfxViewport` 會做這件事。

舊的關卡編輯器（`src/editor/stage`）原本是 `toms_editor` 的一個分頁；兩者都在 2026-10-31 移除了。
由 `stage_event_editor` 取代（[gameplay 02](../../gameplay/zh_TW/02_STAGE_EDITOR.md)）。

## 6. Shader

- 原始檔：`src/engine/shaders/*.sc`（bgfx 類似 GLSL 的方言）和一個 `varying.def.sc`。
- 建置時，**shaderc**（從 bgfx.cmake 建置）會把每一個編譯成 DXBC（Direct3D 11/12）、
  SPIR-V（Vulkan）、GLSL（OpenGL）和 ESSL（GLES / 未來的 WebGL2 版）。結果會變成
  C 標頭，嵌入執行檔中（`embedded_shaders.cpp`），所以執行時不需要複製或載入任何 shader 檔。
- sprite shader 的三份舊副本（SPIR-V、GLSL ES、WGSL）換成一對
  `vs_sprite.sc` / `fs_sprite.sc`。

### 6.1 瀏覽器中的 WebGPU（2026-11-28）

> **2026-12-03 起 web 只用 WebGPU**（擁有者）：web 上沒有 WebGL2 備援，也沒有 `?webgl` 與 `--renderer=webgl`。以下是歷史紀錄；
> 這次的改動見 [27_GRAPHICS_OPTIONS.md](27_GRAPHICS_OPTIONS.md) §5。

Web 版先用 **WebGPU**，瀏覽器或 GPU 不支援時改用 **WebGL2**（擁有者，Q3 2026-10-21）：
- `cmake/TomsDependencies.cmake`：Emscripten 上 `TOMS_WEB_WEBGPU`（ON）開啟 bgfx 的 WebGPU 渲染器（Dawn 的 `emdawnwebgpu`），
  與 GLES 並存（`BGFX_CONFIG_RENDERER_WEBGPU=1`、`BGFX_CONFIG_RENDERER_OPENGLES=30`）。修正 bgfx 1.161 兩處：`-Wno-c++11-narrowing`
  （64 位元常數放進 32 位元欄位），以及在 web 關閉 GPU 計時器（它的 timestamp pass 讓瀏覽器拒絕每一幀：黑畫面）。
- `src/engine/CMakeLists.txt` 的 `toms_wgsl_shaders`：每個程式也編成 WGSL（`wgsl/<名稱>.bin.h`，shaderc `--platform linux -p wgsl`）；
  `embedded_shaders.cpp` 在 `RendererType::WebGPU` 時使用。沒有 compute：那裡的 sprite batch 用 instancing。
- `bgfx_host.cpp`：web 上 "auto" 先要 WebGPU，並設 `Init::fallback`：無法啟動時 bgfx 換下一個（WebGL2）。`--renderer=webgl` / `webgpu` 可指定。
- 連結：`-sASYNCIFY`（WebGPU 啟動時要等瀏覽器的 adapter 與 device），只套用在這段等待路徑上的函式
  （`src/game/web/asyncify_only.txt`，2026-12-03）。沒有這份清單時 Asyncify 會改寫大半個遊戲：連結約 55 秒（原本約 17 秒），
  wasm 10-11 MB（原本 7.1 MB）。其他地方都不可以暫停頁面：SDL 自己的等待關掉（`SDL_HINT_EMSCRIPTEN_ASYNCIFY`），web 上存檔不呼叫
  `fsync`，C++ 例外改用 wasm 原生例外（`-fwasm-exceptions`，不再經 JavaScript 的 `invoke_*`）。清單上的函式若有 try/catch，連結會失敗。
- 頁面：`index.html?webgl` 強制使用 WebGL2。
- 主控台會顯示用哪一個：`[toms] bgfx 161 ready: renderer=WebGPU`（或 `OpenGL ES 3.0`）。
- **測試**（tools/web_smoke_test.mjs，現在也會在瀏覽器紀錄有 WebGPU 錯誤時失敗）：單執行緒與多執行緒版在真 GPU 上跑 WebGPU；
  在軟體 GPU（沒有 WebGPU）上兩者都改用 WebGL2；四種情況新遊戲、存檔、重新載入都通過。

## 7. 長期計畫在哪裡

這個專案要前往的引擎設計（SDL3 + bgfx 執行期、Qt 編輯器、資源系統、
2D/3D 渲染器、prefab）在 `TOMS/docs/EngineBlueprint/`。這個資料夾是它的第一步。
[../../project/zh_TW/03_MIGRATION_PLAN.md](../../project/zh_TW/03_MIGRATION_PLAN.md) 列出各個階段。
