> 英文原文：[27_GRAPHICS_OPTIONS.md](../27_GRAPHICS_OPTIONS.md)

# 27 — 畫面選項、手機預設值，以及 web 只用 WebGPU

擁有者，2026-12-03：「有些手機在 3D 視角下很慢」，接著「把所有效能選項加到畫面設定（標題畫面的設定也要），讓我可以測試；
手機預設解析度用 720x1280 / 1280x720；現在只考慮 WebGPU，不再用 WebGL」。擁有者並選擇：web 版只用 WebGPU，原生 Android
（Vulkan / GLES）與 Windows（D3D11）維持原本的渲染器。

## 1. 選項

設定 > **畫面細部設定**：遊戲內設定頁（系統 > 設定）與標題的設定頁各有十七列，都在 **畫面品質**（§1.2）的下面；畫面品質會一次設定好全部。
點一列會換到下一個選項並立即存檔（`settings.json` `"graphics"`）。選項輪流：**自動 → 第一個 → … → 最後一個 → 自動**。
「自動」是裝置的預設值，該列會顯示實際使用的值，例如「3D 解析度：自動（720）」。

| 選項（`settings.json` 鍵） | 選擇 | 桌機預設 | 手機預設 | 改變什麼 |
|---|---|---|---|---|
| 3D 解析度（`res3d`） | 螢幕、1080、720、540（短邊） | 螢幕 | **720** | 3D 畫面（行走樓層、戰鬥舞台）畫在同比例的較小畫面上，再平滑地拉伸到螢幕。2400 × 1080 選 720 → 1600 × 720；1920 × 1080 → 1280 × 720；直式 1080 × 1920 → 720 × 1280。螢幕不比選項大時維持原尺寸。UI 與 2D 圖仍然清晰。 |
| 光影（`lighting`） | 完整、簡單 | 完整 | **簡單** | 簡單：不用細節貼圖（金屬/粗糙、法線、遮蔽、反射），每個像素只讀底色與自發光。燈光、霧與環境光保留。3D 角色保留法線貼圖（2026-12-24）。 |
| 樓梯與路燈光源（`stairLights`） | 3、1、無 | 3 | **1** | 行走樓層上的樓梯、3D 城鎮裡的路燈和爐火的點光源，最近的優先。每一盞都要算每個受光像素。 |
| 幀率（`frameRate`） | 螢幕、60、30 | 螢幕 | 螢幕 | 螢幕：每次螢幕更新一幀（vsync）。60 / 30：最多這麼多。桌機在一幀後等待；web 跳過太早的瀏覽器呼叫（60 Hz 手機選 30 = 每隔一次）。腳本執行與 `--bench` 時不限制。 |
| 霧（`fog`） | 平滑、簡單 | 平滑 | **簡單** | 簡單：每格一個霧值（`stage3d.json` fog `"mode": "cheap"`），沒有平滑邊緣。平滑則使用 `stage3d.json` 自己的設定。 |
| 陰影（`shadows`） | 開、關 | 開；web 為**關** | **關** | 月光與陽光的陰影貼圖。web 從 2026-12-28 起也能畫（WebGPU）；原生 Android 仍然沒有（`battle_stage.cpp`）。 |
| 邊緣平滑（`smoothEdges`） | 4x、2x、關 | 4x | **2x** | 3D 畫面每個像素取 4 或 2 個樣本，邊緣沒有鋸齒（2026-12-24，[30](30_LOW_POLY_LOOK.md)）。關：和以前一樣直接畫到螢幕。 |
| 電影光線，HDR（`hdrLight`） | 開、關 | 開 | **關** | 只用在有 `"finish"` 的舞台（3D 城鎮，[gameplay/39](../../gameplay/zh_TW/39_TOWN_3D.md) §9.7；戰鬥場景，[gameplay/42](../../gameplay/zh_TW/42_MODERN_BATTLE.md) §3.1）。場景先畫成 HDR 光線（RGBA16F），最後才轉成螢幕顏色並調色。關：由 shader 直接轉換，沒有調色和光暈。 |
| 光暈（`glow`） | 完整、一半、關 | 完整；web 為**一半** | **關** | 明亮部分周圍柔和的光。需要開啟電影光線。 |
| 遠方薄霧（`haze`） | 開、關 | 開 | 開 | 有 `"haze"` 的舞台（3D 城鎮）的薄霧。 |
| 接觸陰影（`contactShade`） | 開、關 | 開；web 為**關** | **關** | 東西相接處柔和的陰影，只用在 `"finish"` 有 `contactShade` 的舞台（3D 城鎮，[gameplay/39](../../gameplay/zh_TW/39_TOWN_3D.md) §9.8）。需要開啟電影光線。 |
| 陽光影子（`sunShadows`） | 清晰、簡單 | 清晰；web 為**簡單** | **簡單** | 清晰：由近到遠 3 張陰影圖，用在有 `"shadowAreas": 3` 的舞台（3D 城鎮）。簡單：1 張。需要開啟陰影。 |
| 草地（`grass`） | 茂密、稀疏、少量、無 | 茂密；web 為**稀疏** | **少量** | 舞台的草地畫多少（`"terrain"` 的 `"meadow"`：3D 城鎮，[gameplay/39](../../gameplay/zh_TW/39_TOWN_3D.md) §9.9），以及樹林有多密（§9.10）。 |
| 寫實畫面（`realArt`）、水面與濕地倒影（`reflections`）、空氣光束（`lightShafts`） | 開、關 | 開；較弱的顯示卡（自己的記憶體少於 3.5 GB，或內建在處理器裡）和 web 為**關** | **關** | 有寫實版本的場地和角色、會映出場景的濕地和水面、葉影和光束（[34](34_REALISTIC_ART.md) §8）。後兩項需要開啟電影光線。web 和手機不管怎麼選都是關，因為沒有那些檔案。 |
| 文字大小（`textSize`） | 標準、大、特大（1、1.15、1.3 倍） | 標準；螢幕短邊小於 768 時為**大** | **特大** | 遊戲所有畫面的文字大小（2026-12-26，[gameplay/12](../../gameplay/zh_TW/12_UI_LAYOUT.md) §4.3）。3D 畫面不變。 |

這些和原有的列並存。「3D 戰鬥：完整 / 輕量」（輕量：沒有陰影也沒有點光源；「關」已在 2026-12-28 隨 2D 戰鬥移除）仍然疊加在上面。

### 1.2 畫面品質：高、中、低、自動（2026-12-28）

擁有者：「網頁版可以和電腦版一樣的畫質嗎？……高、中、低，每一種選擇都會改變相關的設定……同時控制下載哪一種畫質和繪圖品質，標題畫面也要有」。

選一次，就會設定 §1 的所有列（文字大小除外，那是為了好讀）、「3D 戰鬥」那一列，以及需要下載檔案的版本（web）要下載哪一種。標題的設定、遊戲中的設定都有，第一次下載前的問題也是它。

| | 高 | 中 | 低 | 自動 |
|---|---|---|---|---|
| 3D 解析度 | 螢幕 | 1080 | 720 | 依裝置（§1） |
| 光影、霧 | 完整、平滑 | 完整、平滑 | 簡單 | 同上 |
| 樓梯與路燈光源 | 3 | 3 | 1 | 同上 |
| 幀率 | 螢幕 | 60 | 60 | 同上 |
| 陰影；陽光影子 | 開；清晰 | 開；簡單 | 關 | 同上 |
| 邊緣平滑 | 4x | 2x | 2x | 同上 |
| 電影光線；光暈 | 開；完整 | 開；一半 | 關 | 同上 |
| 遠方薄霧 | 開 | 開 | 開 | 同上 |
| 接觸陰影 | 開 | 關 | 關 | 同上 |
| 草地 | 茂密 | 稀疏 | 少量 | 同上 |
| 寫實畫面、水面與濕地倒影、空氣光束 | 開（較弱的顯示卡為關） | 關 | 關 | 同上 |
| 3D 戰鬥 | 完整 | 完整 | 輕量 | 完整 |
| web 的下載（[32](32_SMALLER_DOWNLOADS.md) §7） | `full`：電腦版的模型 | `high` | `small` | 手機 `small`，其他 `high` |

- 同一個等級在 Windows 和 web 上看起來相同。web 即使選「高」，還有兩項比較小：天空的光線用一半大小計算（256，不是 512：瀏覽器每到一個地方都要重算），標題的海面是「中」而不是「高」（只有一個執行緒）。
- 單獨改了某一列細部設定：標題會寫「目前：自訂」。再選一次等級就全部重設。
- 在 Windows 上立刻生效。在 web 上，如果需要別的檔案會先詢問；遊戲會存檔、重新啟動，只下載缺少的檔案。
- 程式：`toms::gfx::eLevel`、`f_LevelChoice`、`f_LevelOf`（`graphics_options.h`）和 `cGraphicsLevel`（`systems/ui/graphics_level.h`）。測試場景用 `"graphicsLevel": 0` 到 `3` 指定等級。

### 1.3 手機自己的「高」與「中」（2026-12-30）

擁有者：「遊戲在手機上的效能不夠好」。以前手機的「高」就是電腦的「高」：螢幕的完整解析度、4x 邊緣平滑、三張陽光陰影圖。手機螢幕的短邊大約就是 1080，所以「中」的「1080」也沒有省到。現在手機（§1.1）用的是：

| | 高 | 中 |
|---|---|---|
| 3D 解析度；邊緣平滑 | 720；2x | 720；2x |
| 光影、霧 | 完整、平滑 | 完整、平滑 |
| 樓梯與路燈光源 | 1 | 1 |
| 幀率 | 螢幕 | 60 |
| 陰影；陽光影子 | **開**；簡單 | 關 |
| 電影光線；光暈 | 開；完整 | 開；一半 |
| 薄霧；接觸陰影；草地 | 開；關；少量 | 開；關；少量 |

「低」與「自動」和 §1.2 相同，每個選項仍可單獨設定。手機上已儲存的電腦版「高」或「中」會轉換一次，變成手機自己的（`settings.json` 的 `schemaVersion` 4，`f_PcLevelToPhone`）。

以 2400 × 1080 在這台電腦的小型 GPU（Ryzen 7900X 內建，Vulkan）量測，每幀的 GPU 時間。它不是手機：只用來比較各種設定。

| | 電腦的「高」 | 電腦的「中」 | 低 | 「高」最花時間的部分 |
|---|---|---|---|---|
| 城鎮 | 101 ms | 73 ms | 18.5 ms | 720 省 36，關陰影省 35，關邊緣平滑省 26 |
| 戰鬥 | 33 ms | 30 ms | 7.7 ms | 720 省 13，關陰影省 10 |
| 樓層（F01） | 26 ms | 26 ms | 7.7 ms | 720 省 13，關陰影省 9 |

城鎮用手機的「高」：42 ms；關掉陰影：27 ms。要在那顆 GPU 上執行：`VK_LOADER_DRIVERS_SELECT=*amd*` 加上 `--renderer=vulkan`。

**深度格式。** 3D 畫面所畫的圖以前只要求 `D24S8`。沒有這個格式的 GPU（AMD 的 Vulkan；web 一定有）就得不到這張圖，於是 3D 解析度、邊緣平滑與電影光線都沒有作用。現在 `f_DepthFormat`（`gltf_renderer.cpp`）會依序選用 `D24S8`、`D32F` 或 `D16`，都沒有時會寫在記錄裡。

### 1.4 手機實心景物用的輕量著色器（2026-12-30）

在手機上，以及「光影」設為「簡單」時，實心的景物（建築、地面、牆、道具）改用 `fs_mesh_lite.sc` 繪製，不用 `fs_mesh.sc`。兩者都是 `fs_mesh.sh`，差別是 `TOMS_LITE` 為 1 或 0。輕量版省略：

- 陰影：陰影圖讀 4 次，不是 9 次（每次本身已混合 2x2）；
- 第一盞以外的燈：只有光，沒有反光亮點；
- 粗糙表面（粗糙度大於 0.7）上的天空反射：改用天空的整體光；
- 這類景物用不到的東西：玻璃、樹葉的鏤空、人物的輪廓光、透視圓錐、多張陽光陰影圖、除錯畫面。

每次繪製由 `cGltfRenderer::sImpl::f_Lite`（`gltf_draw.cpp`）決定；需要上面任何一項的仍用完整的著色器：人物、怪物、樹葉、玻璃，以及第一人稱透視圓錐開啟時所有立著的東西，所以第一人稱省得很少。電腦的「高」與「中」維持完整的著色器。

每幀的 GPU 時間，量法同 §1.3，手機的「高」：全部改動之前 -> 近的先畫（docs/gameplay/24 §8.4）-> 輕量著色器 -> 遠的建築更輕（§8.5）：

| | 之前 | 近的先畫 | 輕量著色器 | 遠的建築更輕 | 手機「低」，之前 -> 現在 |
|---|---|---|---|---|---|
| 城鎮 | 41.6 ms | 34.8 | 17.3 | **15.4** | 18.4 -> 9.3 ms |
| 戰鬥 | 17.8 ms | 16.4 | 11.8 | **11.3** | 7.7 -> 5.9 ms |
| 樓層 F01 | 10.5 ms | 10.4 | 7.4 | **7.4** | 5.2 -> 4.3 ms |
| 樓層 F01 第一人稱 | 13.2 ms | 13.8 | 13.2 | **13.2** | 7.7 -> 7.5 ms |

手機的「中」現在：城鎮 12.5 ms、戰鬥 8.9、樓層 6.5。輕量著色器對畫面的改變平均小於 255 分之 1。沒有在真正的手機上量過。

### 1.1 哪些裝置算手機

- Android 與 iOS 版一律是手機。
- web 在小螢幕時算手機（`innerWidth < 900` 或 `innerHeight < 560`，與 UI 放大 1.5 倍的條件相同），主要指標是手指時也算
  （`matchMedia('(pointer: coarse)')`：手機與平板）。
- 桌機只有加 **`--phone`** 時算手機，用來在 Windows 上測試手機預設值。

## 2. 程式

- `src/core/game/save/graphics_options.h`：純函式的部分。內容有選項、各自的選擇、手機與桌機的預設值、`f_Resolve`
  （選擇或預設 → 代表什麼）、`f_Next`（經過「自動」輪流）與 `f_Target3D`（3D 畫面的尺寸）。由 `unit.graphics_options_test`
  測試。
- `GameSettings::m_arrGfx`（`game_settings.h/.cpp`）：每個選項一個索引，-1 = 自動。只寫入有選擇的選項，放在 `"graphics"` 下；
  不合法的值讀成自動。
- `Game::f_SetPhone` / `f_Gfx()` / `f_Gfx3DSize` / `f_CycleGfx` / `f_GfxRowText`（`game.h`、`game_walk3d.cpp`）。由主機告知是否為手機
  （`main_sdl.cpp` → `SessionOptions::m_bPhone` → `GameSession`）。
- `GameSession::f_Frame` → `f_ApplyGfx`：每個 3D 鏡頭（戰鬥與行走）取得畫面尺寸、簡單光影與陰影設定。行走樓層另外把樓梯燈光
  減到選項的數量，霧改成簡單。
- `GltfRenderer::Frame` `m_uTargetW/H`、`m_bSimpleLight`（`gltf_renderer.h/.cpp`）：
  - 較小的畫面：不透明與半透明 view 畫進離屏 frame buffer（RGBA8；桌機上 shader 輸出線性值，所以用 sRGB；加上 D24S8 深度）。
    新增的最後一個 view（`m_u16Views` 現在是陰影格 + 3）用 layer 程式（`vs_sprite` + `fs_layer`，mode 0：單純複製）以線性過濾
    拉伸到 backbuffer。原點在左下的後端會上下翻轉。回到完整尺寸時釋放緩衝。
  - 簡單光影：`f_SubmitPrimitive` 把細節貼圖的位置綁成「沒有」，shader 本身的分支就會跳過那些讀取，所以不需要新的 shader。
- 幀率：`main_sdl.cpp` 的 `f_CapFrameRate`（桌機：`SDL_DelayPrecise`）與 `f_WebFrame`（web：跳過太早的呼叫）。
- 設定列：
  - 遊戲內：`game_ui.cpp`，由 `game_store.cpp` 選列；下載格式的列往下移 6 列；
  - 標題：`TitleScreen::f_SetGraphicsRows`、`TitleAction::CycleGraphics`，在 `game_title_glue.cpp` 處理；
  - 文字：`settings.graphics_section`、`settings.gfx_*`（zh_TW、en）。
- 標題的設定清單現在可以捲動（`title.rcss` `#page.langs.compact`），選到的列會保持在畫面內（`game_ui.cpp`、
  `toms::ui::g_pszTitleRowSelected`）。
- 情境：`"menu": {"page": "settings", "row": "graphics"}` 把游標放在第一個畫面列；`"expect": {"graphics": {"res3d": 0, ...}}`
  檢查選擇的索引（`tests/scenarios/menu_settings_graphics`）。

## 3. 桌機上的量測（確認選項有效，不是手機的數字）

Release，`walk_first_person`，1600 × 900，桌機獨立顯卡。每張畫面都用眼睛檢查過：

- 540：3D 較柔和、方向正確、顏色相同；UI 清晰。
- 簡單光影、簡單霧、無樓梯燈、無陰影：木頭較平，沒有陰影的繪製（`[battle3d] a frame: 6 draw calls, 0 shadow draws`）。
- 拉伸多一次 draw call。

手機的提升主要來自 3D 解析度：2400 × 1080 的螢幕改成 720 只剩 44% 的像素。其次是簡單光影（每個像素少讀 4 張貼圖）和
1 盞樓梯燈（原本 3 盞）。實際數字由擁有者在手機上量。

## 4. 在 Windows 上測試

- `toms_game.exe --phone`：手機的預設值。
- 設定 > 畫面，或標題的設定：改任何一列，行走樓層立即反映。
- 測試：
  - `unit.graphics_options_test`：選擇、預設值、3D 尺寸、`settings.json`；
  - `scenario.menu_settings_graphics`：遊戲內的列；
  - `unit.title_screen_test`（在 `tests/test_switches.json` 中關閉）：標題的列。

## 5. Web：只用 WebGPU（2026-12-03）

以前 web 先用 WebGPU，不行時改用 WebGL2（docs/engine/01 §6.1）。現在：

- `cmake/TomsDependencies.cmake`：Emscripten 上 `TOMS_WEB_WEBGPU` 一律 ON；bgfx 只定義 `BGFX_CONFIG_RENDERER_WEBGPU=1`，
  所以沒有 GLES / WebGL 後端。
- `src/engine/CMakeLists.txt`：web 上沒有 bgfx 的 shader profile（`TOMS_SHADER_PROFILES ""`；`toms_compile_shaders` 這時什麼都不做），
  只有 WGSL（`toms_wgsl_shaders`）。web 上的 `embedded_shaders.cpp` 沒有 ESSL。
- `bgfx_host.cpp`：web 一律要求 WebGPU，不換其他渲染器。無法啟動時，錯誤訊息會列出支援 WebGPU 的瀏覽器。
- `src/game/CMakeLists.txt`：拿掉 `-sMIN_WEBGL_VERSION` / `-sMAX_WEBGL_VERSION`。
- `shell.html`：拿掉 `?webgl` 與 `?gldebug`（其 WebGL 掛鉤）。沒有 `navigator.gpu` 的瀏覽器會立即看到訊息：
  Chrome / Edge 113 以上、Safari 26 以上、Windows 上的 Firefox 141 以上；手機上是 Android 12 以上的 Chrome，或 iOS 26 以上的 Safari。
- 原生 Android 維持 Vulkan（GLES 3 備援），桌機維持 D3D11（以及測試用的其他後端）：擁有者選擇只改 web。
- `tools/web_smoke_test.mjs` 在沒有 WebGPU 的機器（軟體 GPU）上，現在會停在 WebGPU 訊息，而不是改用 WebGL2。
