# 27 — Graphics options, phone defaults, and the web on WebGPU only

The owner, 2026-12-03: "some mobile phones are very slow in 3D view" and then "add all performance options in [the] graphics
options (the title scene's Settings also), so I can test [them]; make [the] phone's default resolution 720x1280 / 1280x720;
now only consider WebGPU, no more WebGL". The owner also chose: the web build uses WebGPU only, and native Android
(Vulkan / GLES) and Windows (D3D11) keep their renderers.

## 1. The options

Settings > **Graphics details**: seventeen rows on the in-game Settings page (System > Settings) and on the title's Settings
page, both under the **Graphics quality** rows (§1.2), which set them all at once. Activating a row moves to the next
choice and saves it at once (`settings.json` `"graphics"`). The choices go round: **Auto → the first → … → the last → Auto**.
"Auto" is the device's default. Its row shows the value in use, for example "3D resolution: Auto (720)".

| Option (`settings.json` key) | Choices | Desktop default | Phone default | What it changes |
|---|---|---|---|---|
| 3D resolution (`res3d`) | Screen, 1080, 720, 540 (the short side) | Screen | **720** | The 3D views (the walking floor, the battle's stage) are drawn into a smaller picture of the screen's shape, then stretched onto the screen smoothly. 2400 × 1080 at 720 → 1600 × 720; 1920 × 1080 → 1280 × 720; portrait 1080 × 1920 → 720 × 1280. A screen no bigger than the choice keeps its own size. The UI and the 2D sprites stay sharp. |
| Lighting (`lighting`) | Full, Simple | Full | **Simple** | Simple: no detail textures (metal/rough, normal map, occlusion, specular): each pixel reads the base colour and the emissive only. The lights, the fog and the environment stay. A 3D fighter keeps its normal map (2026-12-24). |
| Stair and lamp lights (`stairLights`) | 3, 1, None | 3 | **1** | The point lights of the stairs on the walking floor, and of the lamps and fires in the 3D town, the nearest first. Each costs every lit pixel. |
| Frame rate (`frameRate`) | Screen, 60, 30 | Screen | Screen | Screen: one frame per screen refresh (vsync). 60 / 30: at most that many. The desktop waits after a frame; the web skips the browser's calls that come too soon (30 on a 60 Hz phone = every other one). Never in a scripted run or `--bench`. |
| Fog (`fog`) | Smooth, Simple | Smooth | **Simple** | Simple: one fog value per tile (`stage3d.json` fog `"mode": "cheap"`), no smooth edge. Smooth keeps `stage3d.json`'s own mode. |
| Shadows (`shadows`) | On, Off | On; **Off** on the web | **Off** | The shadow maps of the moon and the sun. The web can draw them since 2026-12-28 (WebGPU); native Android still cannot (`battle_stage.cpp`). |
| Smooth edges (`smoothEdges`) | 4x, 2x, Off | 4x | **2x** | The 3D views are drawn with 4 or 2 samples a pixel, so edges have no steps (2026-12-24, [30](30_LOW_POLY_LOOK.md)). Off: straight to the screen, as before. |
| Film light, HDR (`hdrLight`) | On, Off | On | **Off** | Only where the stage has a `"finish"` (the 3D town, [gameplay/39](../gameplay/39_TOWN_3D.md) §9.7, and the battle places, [gameplay/42](../gameplay/42_MODERN_BATTLE.md) §3.1). The scene is drawn as HDR light (RGBA16F) and turned into screen colours at the end, with the colour grading. Off: the shader does it at once, without grading or glow. |
| Glow (`glow`) | Full, Half, Off | Full; **Half** on the web | **Off** | The soft light round bright parts. Needs film light. |
| Distant haze (`haze`) | On, Off | On | On | The haze of a stage with a `"haze"` (the 3D town). |
| Contact shading (`contactShade`) | On, Off | On; **Off** on the web | **Off** | Soft shade where things meet, only where the stage's `"finish"` has `contactShade` (the 3D town, [gameplay/39](../gameplay/39_TOWN_3D.md) §9.8). Needs film light. |
| Sun shadows (`sunShadows`) | Sharp, Simple | Sharp; **Simple** on the web | **Simple** | Sharp: 3 shadow pictures, near to far, where the stage has `"shadowAreas": 3` (the 3D town). Simple: one. Needs Shadows on. |
| Grass (`grass`) | Thick, Thin, Few, None | Thick; **Thin** on the web | **Few** | How much of a stage's meadow is drawn (its prop `"terrain"` `"meadow"`: the 3D town, [gameplay/39](../gameplay/39_TOWN_3D.md) §9.9), and how thick its woods are (§9.10). |
| Realistic look (`realArt`), Reflections (`reflections`), Light in the air (`lightShafts`) | On, Off | On; **Off** on a weak card (under 3.5 GB of its own memory, or built into the processor) and on the web | **Off** | The places and figures that have a realistic version, wet ground and water that mirror the scene, leaf shade and light shafts ([34](34_REALISTIC_ART.md) §8). The last two need film light. On the web and a phone they stay off whatever is chosen: the files are not there. |
| Text size (`textSize`) | Normal, Large, Extra large (x1, x1.15, x1.3) | Normal; **Large** when the screen's short side is under 768 | **Extra large** | The size of the text on every game screen (2026-12-26, [gameplay/12](../gameplay/12_UI_LAYOUT.md) §4.3). The 3D views do not change. |

These sit beside the older rows. "3D battle: full / light" (light: no shadows and no point lights; "off" went with the 2D battle, 2026-12-28) still applies on
top of them.

### 1.2 Graphics quality: High, Medium, Low, Auto (2026-12-28)

The owner: "is it possible [to] set [the] web version [to the] same quality like PC? [...] high, medium, low, each selection will change related settings [...] it will
control what quality will download and the rendering quality, in [the] title phase should have this too".

One choice sets every row of §1 except the text size (it is for reading), the "3D battle" row, and, where the game downloads its files (the web), which download comes.
It stands on the title's Settings, in the game's Settings, and is the question before the first download.

| | High | Medium | Low | Auto |
|---|---|---|---|---|
| 3D resolution | screen | 1080 | 720 | the device's (§1) |
| Lighting, fog | full, smooth | full, smooth | simple | " |
| Stair and lamp lights | 3 | 3 | 1 | " |
| Frame rate | screen | 60 | 60 | " |
| Shadows; sun shadows | on; sharp | on; simple | off | " |
| Smooth edges | 4x | 2x | 2x | " |
| Film light; glow | on; full | on; half | off | " |
| Haze | on | on | on | " |
| Contact shading | on | off | off | " |
| Grass | thick | thin | few | " |
| Realistic look, reflections, light in the air | on (off on a weak card) | off | off | " |
| 3D battle | full | full | light | full |
| The web's download ([32](32_SMALLER_DOWNLOADS.md) §7) | `full`: the PC's models | `high` | `small` | `small` on a phone, else `high` |

- A level looks the same on Windows and on the web. Two things on the web stay smaller even at High: the light of the sky is worked out at half its size (256, not 512: the browser
  works it out again for every place), and the title's sea is "medium", not "high" (one thread).
- A row of the details changed by itself: the heading says "now: custom". Choosing a level sets them all again.
- On Windows a level counts at once. On the web, one that needs other files asks first; the game saves and starts again, and only the missing files come.
- The code: `toms::gfx::eLevel`, `f_LevelChoice`, `f_LevelOf` (`graphics_options.h`) and `cGraphicsLevel` (`systems/ui/graphics_level.h`). A scenario starts at a level with
  `"graphicsLevel": 0` to `3`.

### 1.3 A phone's own High and Medium (2026-12-30)

The owner: "[the] game run on phone performance is not good enough". On a phone High was the PC's: the screen's full resolution, 4x edges, three sun shadow pictures. A phone's screen is
about 1080 on its short side, so Medium's "1080" saved nothing either. Now, on a phone (§1.1):

| | High | Medium |
|---|---|---|
| 3D resolution; smooth edges | 720; 2x | 720; 2x |
| Lighting, fog | full, smooth | full, smooth |
| Stair and lamp lights | 1 | 1 |
| Frame rate | screen | 60 |
| Shadows; sun shadows | **on**; simple | off |
| Film light; glow | on; full | on; half |
| Haze; contact shading; grass | on; off; few | on; off; few |

Low and Auto are as in §1.2. Every option can still be set by itself. A phone's saved PC High or Medium becomes its own once (`settings.json` `schemaVersion` 4, `f_PcLevelToPhone`).

Measured at 2400 × 1080 on this PC's small GPU (the Ryzen 7900X's own, Vulkan), GPU time a frame. It is not a phone: compare the settings with each other.

| | PC's High | PC's Medium | Low | What costs most of High |
|---|---|---|---|---|
| Town | 101 ms | 73 ms | 18.5 ms | 720 saves 36, no shadows 35, no smooth edges 26 |
| Fight | 33 ms | 30 ms | 7.7 ms | 720 saves 13, no shadows 10 |
| Floor (F01) | 26 ms | 26 ms | 7.7 ms | 720 saves 13, no shadows 9 |

The town with the phone's High: 42 ms; without shadows: 27 ms. To run on that GPU: `VK_LOADER_DRIVERS_SELECT=*amd*` and `--renderer=vulkan`.

**The depth format.** The picture the 3D views are drawn into asked for `D24S8` only. A GPU without it (AMD's with Vulkan; the web always has it) got no picture, so the 3D resolution, smooth
edges and film light did nothing. `f_DepthFormat` (`gltf_renderer.cpp`) now takes `D24S8`, `D32F` or `D16`, and the log says when there is none.

### 1.4 A light shader for a phone's solid scenery (2026-12-30)

On a phone, and wherever Lighting is "simple", the solid scenery (buildings, ground, walls, props) is drawn by `fs_mesh_lite.sc` in place of `fs_mesh.sc`. Both are `fs_mesh.sh`, with `TOMS_LITE`
1 or 0. The light one leaves out:

- shadows: 4 reads of the shadow picture, not 9 (each already blends 2x2);
- lamps after the first light: no shine, only their light;
- the sky's reflection on dull surfaces (roughness over 0.7): the sky's light all round instead;
- what such scenery does not use: glass, leaves' holes, figures' outlines, the see-through cone, several sun shadow pictures, debug views.

`cGltfRenderer::sImpl::f_Lite` (`gltf_draw.cpp`) decides for each draw; what needs something from that list keeps the full shader: people, monsters, leaves, glass, and in first person whatever
stands up while the see-through cone is on. So first person gains little. The PC's High and Medium keep the full shader.

GPU time a frame, as in §1.3, phone High: before anything here -> near things first (docs/gameplay/24 §8.4) -> light shader -> lighter far buildings (§8.5):

| | Before | Near first | Light shader | Far buildings lighter | Phone Low, before -> now |
|---|---|---|---|---|---|
| Town | 41.6 ms | 34.8 | 17.3 | **15.4** | 18.4 -> 9.3 ms |
| Fight | 17.8 ms | 16.4 | 11.8 | **11.3** | 7.7 -> 5.9 ms |
| Floor F01 | 10.5 ms | 10.4 | 7.4 | **7.4** | 5.2 -> 4.3 ms |
| Floor F01, first person | 13.2 ms | 13.8 | 13.2 | **13.2** | 7.7 -> 7.5 ms |

Phone Medium now: town 12.5 ms, fight 8.9, floor 6.5. The light shader changes the picture by less than 1 of 255 on average. Not measured on a real phone.

### 1.1 Which devices are phones

- Android and iOS builds are always phones.
- The web counts as a phone on a small screen (`innerWidth < 900` or `innerHeight < 560`, the same test as the UI's 1.5
  scale), or when the main pointer is a finger (`matchMedia('(pointer: coarse)')`: phones and tablets).
- The desktop is a phone only with **`--phone`**, which is for testing the phone's defaults on Windows.

## 2. The code

- `src/core/game/save/graphics_options.h`: the pure part. It holds the options, their choices, the phone and desktop
  defaults, `f_Resolve` (chosen or default → what it means), `f_Next` (round through Auto) and `f_Target3D` (the 3D
  picture's size). It is tested by `unit.graphics_options_test`.
- `GameSettings::m_arrGfx` (`game_settings.h/.cpp`): one index per option, -1 = Auto. Only chosen options are written, under
  `"graphics"`. A bad value reads as Auto.
- `Game::f_SetPhone` / `f_Gfx()` / `f_Gfx3DSize` / `f_CycleGfx` / `f_GfxRowText` (`game.h`, `game_walk3d.cpp`). The host
  (`main_sdl.cpp` → `SessionOptions::m_bPhone` → `GameSession`) says whether this is a phone.
- `GameSession::f_Frame` → `f_ApplyGfx`: each 3D camera (battle and walk) gets the picture's size, the simple light and
  the shadows. The walking floor also gets its stair lights cut to the option's count and the fog made simple.
- `GltfRenderer::Frame` `m_uTargetW/H`, `m_bSimpleLight` (`gltf_renderer.h/.cpp`):
  - A smaller target: the opaque and blended views draw into an offscreen frame buffer (RGBA8, sRGB on the desktop where
    the shader writes linear, plus D24S8 depth). A new last view (`m_u16Views` is now the shadow tiles + 3) stretches it
    onto the backbuffer with the layer program (`vs_sprite` + `fs_layer`, mode 0: a plain copy) and linear filtering.
    The picture is flipped where the backend's origin is bottom-left. The buffer is freed when the full size comes back.
  - Simple light: the detail texture slots are bound as "none" in `f_SubmitPrimitive`. The shader's own branches then
    skip those reads, so no new shader was needed.
- Frame rate: `main_sdl.cpp` `f_CapFrameRate` (desktop: `SDL_DelayPrecise`) and `f_WebFrame` (the web: skip early
  calls).
- The Settings rows:
  - in-game: `game_ui.cpp`, with `game_store.cpp` choosing the row; the download format rows move down by 6;
  - title: `TitleScreen::f_SetGraphicsRows`, `TitleAction::CycleGraphics`, handled in `game_title_glue.cpp`;
  - text: `settings.graphics_section`, `settings.gfx_*` (zh_TW, en).
- The title's Settings list now scrolls (`title.rcss` `#page.langs.compact`), and the selected row is kept in view
  (`game_ui.cpp`, `toms::ui::g_pszTitleRowSelected`).
- Scenario: `"menu": {"page": "settings", "row": "graphics"}` puts the cursor on the first Graphics row, and `"expect":
  {"graphics": {"res3d": 0, ...}}` checks the chosen indices (`tests/scenarios/menu_settings_graphics`).

## 3. Measured on the desktop (to check the options work, not phone numbers)

Release, `walk_first_person`, 1600 × 900, an RTX-class desktop GPU. Every picture was checked by eye:

- 540: softer 3D, right way up, the same colours; the UI is sharp.
- Simple light, simple fog, no stair lights, no shadows: flatter wood, no shadow draws (`[battle3d] a frame: 6 draw
  calls, 0 shadow draws`).
- The stretch adds one draw call.

A phone's gain comes mostly from the 3D resolution: 720 instead of a 2400 × 1080 screen is 44% of the pixels. Next come
simple light (4 fewer texture reads a pixel) and one stair light instead of 3. The owner will measure on the phones.

## 4. Testing on Windows

- `toms_game.exe --phone`: the phone's defaults.
- Settings > Graphics, or the title's Settings: change any row; the walking floor shows it at once.
- Tests:
  - `scenario.menu_settings_quality`: Low chosen, every option as it says;
  - `unit.graphics_options_test`: the choices, the defaults, the 3D size, `settings.json`;
  - `scenario.menu_settings_graphics`: the in-game rows;
  - `unit.title_screen_test` (switched off in `tests/test_switches.json`): the title's rows.

## 5. The web: WebGPU only (2026-12-03)

Before, the web started on WebGPU and fell back to WebGL2 (docs/engine/01 §6.1). Now:

- `cmake/TomsDependencies.cmake`: on Emscripten `TOMS_WEB_WEBGPU` is always ON, and bgfx is built with
  `BGFX_CONFIG_RENDERER_WEBGPU=1` alone, so it has no GLES / WebGL backend.
- `src/engine/CMakeLists.txt`: no bgfx shader profile on the web (`TOMS_SHADER_PROFILES ""`; `toms_compile_shaders` makes
  nothing then), only the WGSL set (`toms_wgsl_shaders`). `embedded_shaders.cpp` has no ESSL blobs on the web.
- `bgfx_host.cpp`: the web always asks for WebGPU, with no fallback. When it cannot start, the error says which browsers
  have WebGPU.
- `src/game/CMakeLists.txt`: no `-sMIN_WEBGL_VERSION` / `-sMAX_WEBGL_VERSION`.
- `shell.html`: no `?webgl` and no `?gldebug` (its WebGL hooks). A browser without `navigator.gpu` gets a message at once:
  Chrome / Edge 113+, Safari 26+, Firefox 141+ on Windows; on a phone, Chrome on Android 12+ or Safari on iOS 26+.
- Native Android keeps Vulkan with a GLES 3 fallback, and the desktop keeps D3D11 (and its other backends for the tests):
  the owner chose to change only the web.
- `tools/web_smoke_test.mjs` on a machine without WebGPU (the software GPU) now stops at the WebGPU message instead of
  falling back.
