# 01 — Architecture: how the current game runs on Qt + bgfx

## 1. The split

Two top-level folders: **`assets/` is all game content, `src/` is all source code.**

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

`media/` and `data/` must stay siblings: the game code reads its data as `<media>/../data/...`
(the configure checks this). The old Vulkan project was removed on 2026-09-27 (commit `979bcf3`);
its game code, content, headers and stage editor were restored into the folders above. The build
compiles `src/core` **without editing** it; phase 3 rewrites it in place and merges `src/game` into it
`src/engine` as it gets rewritten ([03](../project/03_MIGRATION_PLAN.md)). Everything else from the old project
(Vulkan/WebGPU renderers, old build files, `docs/EngineBlueprint`) is only in git history
(`git show 979bcf3^:<path>`).

## 2. Targets and what links what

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

**Shipping rule:** only `toms_game.exe` ships. It links bgfx and SDL3 and **no Qt**. The
`windows-shipping` preset turns the editor off and never searches for Qt, so a machine without Qt
can build the shipped game.

## 3. How the old code runs on bgfx without edits

The old game creates its renderer itself:

```cpp
// src/game/core/game_assets.cpp (unchanged)
ren = new Renderer();          // was the Vulkan renderer
ren->init(1280, 720);
```

`toms_core` compiles those sources with **`src/game/compat/` first on the include path**.
That folder has its own `renderer.h`:

```cpp
// game/compat/renderer.h
#include "bgfx_renderer.h"
using Renderer = toms::next::BgfxRenderer;
```

So `#include "renderer.h"` and `new Renderer()` resolve to the bgfx implementation of the same
`IRenderer` interface (`src/core/engine/render_iface.h`), on desktop and web. The old Vulkan,
WebGL and WebGPU renderers, their ImGui layers and the old GLFW / Emscripten entry points were
removed on 2026-09-27 (they are in the git history).

`BgfxRenderer` reproduces the Vulkan renderer's output:

| Behaviour | old Vulkan `renderer.cpp` (removed) | `BgfxRenderer` |
|---|---|---|
| Design resolution | 1024×768, letterboxed | same (`computeAspectFitViewport`, `deviceToDesign`) |
| Draw order | all sprites, then all text | sprites in one batch; all text and UI is RmlUi ([01](../gameplay/01_RMLUI.md)) |
| Atlases | RGBA8 sRGB, nearest, clamp | `BGFX_TEXTURE_SRGB`, point, clamp |
| Blending | src-alpha / inverse src-alpha | `BGFX_STATE_BLEND_ALPHA` |
| Solid quads | tint only | same (`fs_sprite.sc`) |
| Background | `kBackgroundClearColor` on an sRGB swapchain | same colour, `BGFX_RESET_SRGB_BACKBUFFER` |
| `savePNG` | stub | real screenshot via bgfx |

Unlike the Vulkan renderer, `BgfxRenderer` does not own a window. The **host** owns the window
and bgfx; the renderer only creates textures and submits draws.

## 4. One frame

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

- **Views:** 0 = clear the whole backbuffer, 1 = the game in design space, 2 = ImGui. More views
  (for example a 3D pass) slot in before the game view.
- **Single-threaded bgfx:** `bgfx::renderFrame()` is called before `bgfx::init()`, so rendering
  happens on the calling thread. That is what both the SDL loop and the Qt timer expect.
- **Input:** `GameSession` takes a toolkit-neutral `InputState` (key levels, mouse in backbuffer
  pixels). SDL3 (`main_sdl.cpp`) and Qt (`bgfx_viewport.cpp`) each fill it from their own events,
  so the game plays the same in both. The key rules are a line-by-line port of the old
  GLFW `main.cpp` (removed 2026-09-27).

## 5. Qt + bgfx in the editor

`BgfxViewport` (a `QWidget`) is where bgfx draws inside Qt:

1. The widget gets its own native window: `Qt::WA_NativeWindow`, plus `WA_PaintOnScreen` and a
   `paintEngine()` that returns `nullptr`, so Qt never paints over bgfx.
2. On the first `showEvent`, the widget's `winId()` (an `HWND`) is passed to `bgfx::init` as
   `platformData.nwh`.
3. A `QTimer` calls `GameSession::frame()` and then `bgfx::frame()`. With vsync on, `bgfx::frame()`
   paces the loop; Qt events are handled between frames.
4. `resizeEvent` calls `bgfx::reset` with the size in **device pixels**
   (`width() * devicePixelRatioF()`), so HiDPI is correct.
5. Keys and the mouse are mapped to `InputState`. `focusNextPrevChild` returns `false`, so Tab
   reaches the game (stage select) instead of moving Qt's focus.

Rules that keep this stable:

- **bgfx is one per process.** A second viewport (a prefab preview, say) must use
  `bgfx::createFrameBuffer(nativeWindowHandle, w, h)` and its own view ids, not a second
  `bgfx::init`.
- **Do not re-parent the viewport** (for example by making it a floating dock). Re-parenting
  recreates the `HWND`, and bgfx would need the new handle. Keep it the central widget or a fixed
  tab; if a floating viewport is needed later, re-create its frame buffer on `QEvent::WinIdChange`.
- **Shut down in order:** `GameSession::stop()` (textures, programs), then `bgfx::shutdown()`,
  while the widget's window still exists. `~BgfxViewport` does this.

The old stage editor (`src/editor/stage`) was a tab of `toms_editor`; both were removed on 2026-10-31.
`stage_event_editor` replaces it ([gameplay 02](../gameplay/02_STAGE_EDITOR.md)).

## 6. Shaders

- Sources: `src/engine/shaders/*.sc` (bgfx's GLSL-like dialect) and one `varying.def.sc`.
- At build time **shaderc** (built from bgfx.cmake) compiles each one for DXBC (Direct3D 11/12),
  SPIR-V (Vulkan), GLSL (OpenGL) and ESSL (GLES / the future WebGL2 build). The results become
  C headers that are embedded in the executable (`embedded_shaders.cpp`), so no shader files are
  copied or loaded at runtime.
- The three old copies of the sprite shader (SPIR-V, GLSL ES, WGSL) are replaced by one
  `vs_sprite.sc` / `fs_sprite.sc` pair.

### 6.1 WebGPU in the browser (2026-11-28)

> **Since 2026-12-03 the web is WebGPU only** (the owner): no WebGL2 fallback, no `?webgl`, no `--renderer=webgl` on the
> web. What follows is the history; the change is in [27_GRAPHICS_OPTIONS.md](27_GRAPHICS_OPTIONS.md) §5.

The web build starts on **WebGPU** and falls back to **WebGL2** when the browser or GPU cannot (the owner, Q3 2026-10-21):
- `cmake/TomsDependencies.cmake`: on Emscripten `TOMS_WEB_WEBGPU` (ON) turns on bgfx's WebGPU renderer (Dawn's `emdawnwebgpu`
  port) next to its GLES one (`BGFX_CONFIG_RENDERER_WEBGPU=1`, `BGFX_CONFIG_RENDERER_OPENGLES=30`). Two fixes to bgfx 1.161:
  `-Wno-c++11-narrowing` (a 64-bit constant in a 32-bit field), and the GPU frame timer off on the web (its timestamp pass
  made the browser reject every frame: a black screen).
- `src/engine/CMakeLists.txt` `toms_wgsl_shaders`: every program also in WGSL (`wgsl/<name>.bin.h`, shaderc `--platform
  linux -p wgsl`); `embedded_shaders.cpp` picks them for `RendererType::WebGPU`. No compute set: the sprite batch uses
  instancing there.
- `bgfx_host.cpp`: on the web "auto" asks for WebGPU, with `Init::fallback`: when it cannot start, bgfx starts the next
  renderer (WebGL2). `--renderer=webgl` / `webgpu` choose one.
- The link: `-sASYNCIFY` (WebGPU's start waits for the browser's adapter and device), only for the functions on that
  wait's path (`src/game/web/asyncify_only.txt`, 2026-12-03). Without the list Asyncify rewrote most of the game: a
  ~55 s link instead of ~17 s, a 10-11 MB wasm instead of 7.1 MB. Nothing else may pause the page: SDL's own sleeping is
  off (`SDL_HINT_EMSCRIPTEN_ASYNCIFY`), saves skip `fsync` on the web, and C++ exceptions are native wasm ones
  (`-fwasm-exceptions`, no `invoke_*` calls through JavaScript). A function on the list with a try/catch fails the link.
- The page: `index.html?webgl` forces WebGL2.
- The console says which one runs: `[toms] bgfx 161 ready: renderer=WebGPU` (or `OpenGL ES 3.0`).
- **Tested** (tools/web_smoke_test.mjs, which now also fails on WebGPU errors in the browser's log): the single-threaded
  and threaded builds on the real GPU run WebGPU; on the software GPU (no WebGPU) both fall back to WebGL2; New Game,
  save, reload pass on all four.

## 7. Where the long-term plan is

The engine design this is heading towards (SDL3 + bgfx runtime, Qt editor, resource system,
2D/3D renderer, prefabs) is in `TOMS/docs/EngineBlueprint/`. This folder is its first step.
[../project/03_MIGRATION_PLAN.md](../project/03_MIGRATION_PLAN.md) lists the phases.
