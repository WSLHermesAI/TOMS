# Working Log — TOMS on Qt6 + bgfx

Track what was done, by date. Details: the numbered `*_PROGRESS_REPORT.md` parts. Entries before
2026-09-27 say `toms_next/`: the project's folder then, now the repository root.

- **2026-09-25** — **Decision:** game runtime on bgfx, editor on Qt6, shipped builds contain bgfx
  only (no Qt). Recorded as decided in `docs/EngineBlueprint/` (README, 01, 02, 04–10); Diligent
  demoted, the in-game web editor replaced by the Qt editor, the old Qt stage editor kept.
  `11_BGFX_QT_ARCHITECTURE.md` still to write.
- **2026-09-25** — **Research:** bgfx has no glTF loader (`geometryc` keeps geometry only);
  skinning / morph / instancing patterns on bgfx; no reliable drop-in library, so the plan is
  fastgltf + ozz-animation CPU `SkinningJob` first.
- **2026-09-25** — **toms_next created** (new folder; nothing in `TOMS/src` edited): `BgfxRenderer`
  behind the existing `IRenderer` via a compat `renderer.h`, SDL3 `toms_game.exe`, Qt6
  `toms_editor.exe` with a `BgfxViewport` and the old stage editor as a tab, embedded shaders,
  prerequisite checks with popups + download links, VS presets, `build.cmd`, docs 01–05.
- **2026-09-25** — **Build fixes:** bx needs C++20 (isolated to `toms_bgfx`), the new bgfx
  `SwapChain` init/reset API, `SDL_MAIN_HANDLED`, `QT_NO_EMIT` vs `Logger::emit`, glm fetched
  instead of `GLM_DIR`.
- **2026-09-25** — **Verified:** game on D3D11/D3D12/Vulkan/OpenGL (title + stage 1 screenshots),
  editor on D3D11 at HiDPI, msjh font fallback, no leaks, no Qt DLLs in `toms_game.exe`, shipping
  preset builds without Qt. Not yet: F5 in the IDE, clicking the popups, a fresh machine.
- **2026-09-25** — **Next:** web build in toms_next (bgfx WebGL2 + SDL3 on Emscripten).
- **2026-09-26** — **Web build done (Windows):** `tools\build_web.cmd [release|debug]` +
  `tools\serve_web.cmd`; guide `docs/project/05_BUILD_WEB.md`. The web build uses the desktop build's
  `shaderc.exe` (1083 → 348 build steps) and excludes `bimg_encode` (the etcpak blocker). One entry
  point (`main_sdl.cpp`) for desktop and web; IDBFS saves, phone scaling, hold-to-repeat taps,
  `game/web/shell.html`. Release `.wasm` 2.8 MB.
- **2026-09-26** — **Fixed:** LF-only `.cmd` files (cmd.exe `call` bug; now CRLF + `.gitattributes`),
  an `EM_ASM` regex that lost its backslash, `bgfx::renderFrame()` asserting on single-threaded
  (web debug) bgfx, `ccall` before runtime init aborting debug builds (`window.tomsReady`), the 33 MB
  RelWithDebInfo web "release".
- **2026-09-26** — **Verified** in headless Chrome, release and debug: title → new game → save →
  reload restores the save; phone-size viewport runs. `tools/web_smoke_test.mjs` kept as the test.
  Desktop build + smoke test still pass. Not yet: a real phone, Firefox/Safari, WSL web presets.
- **2026-09-26** — **Next:** Phase 2 step 2, the old unit tests + golden-image smoke tests in CTest.
- **2026-09-26** — **Fixed the black web page** the owner saw: at fractional display scaling (240%)
  SDL's fill-document probe failed and the canvas stayed 1×1. `shell.html` now sizes the canvas
  with CSS, fill-document is gone, and the game resets bgfx whenever the drawable size changes.
  Verified in a visible Chrome window at DPR 2.4 plus the headless and desktop smoke tests.
- **2026-09-27** — **Project moved to the repository root** (`git mv`; no `toms_next/` folder). The old
  project's game code and content restored from `979bcf3^` into `legacy/` (`TOMS_LEGACY_ROOT`). Fresh builds
  from the root: desktop game + editor and web release all pass their smoke tests. `wqy-zenhei.ttc` is
  lost (never committed); desktop uses the JhengHei fallback.
- **2026-09-27** — **Layout:** `assets/` = all content (`media/`, `data/`), `src/` = all code (`engine`, `game`,
  `editor` + `editor/stage`, `legacy`, `third_party`). Fixed a `.gitignore` rule (`save/`) that hid 7 save-system
  source files. Desktop, editor and web rebuilt and smoke-tested.
- **2026-09-27** — **Renamed `src/legacy` → `src/core`** (target `toms_core`, `TOMS_CORE_SRC`): it is the game's
  own code and stays. Desktop, editor and web rebuilt and smoke-tested.
- **2026-09-27** — **Release scripts:** `build_windows.bat` → `dist/TOMS-windows/` (exe + `assets/` + MSVC runtime DLLs;
  no console window; finds `assets/media` next to itself) and `build_web.bat` → `dist/TOMS-web/` (`index.html` + js/wasm/data +
  `.htaccess`/`web.config`), both via `tools/package.ps1`. Verified from copies outside the repo: the exe runs
  and uses its own assets; the web folder served by a static server passes the smoke test.
- **2026-09-27** — **GitHub Pages:** `publish_web.bat` + `tools/publish_pages.ps1` (temporary gh-pages worktree,
  keeps the previous version, asks before pushing; `dryrun` / `nobuild`); web package files
  version-stamped (`toms_game.<commit>-<time>.*`); doc `docs/project/07_PUBLISH_GITHUB_PAGES.md`. Dry run
  against the real gh-pages OK; not pushed.
- **2026-09-27** — **RmlUi store (test):** RmlUi 6.3 + FreeType on bgfx (`src/engine/src/rml_ui.*`, view 2) and the
  store rewritten as `assets/media/ui/store.rml`/`.rcss` + a data model (`src/game/src/store_screen.*`);
  `Game` keeps the rules (one small external-UI API in `game.h`). F4 old/new store, F5 reload UI, F8 RmlUi
  debugger; `--clicks=x:y@f` for scripted mouse tests. Verified on D3D11/D3D12/Vulkan/OpenGL: open, arrow
  select, buy → toast, tab click, hover select, close; web build still passes (RmlUi off there, old store).
  Doc `docs/gameplay/01_RMLUI.md`.
- **2026-09-27** — **Removed the dead old-renderer code** (19 files, ~3,550 lines): the Vulkan/WebGL/WebGPU renderers,
  `texture.*`, `vk_util.h`, `batch_renderer.h`, both old ImGui layers, the old GLFW and Emscripten entry points,
  `texture_test.cpp`, and the `compat/vk_util.h` / `compat/renderer_webgl.h` shims. The core code now includes one
  `renderer.h` (= `BgfxRenderer`) and does `new Renderer()` on every platform; comments and docs 01/04/06 updated.
  Desktop game + editor and web release rebuilt; game, RmlUi store, editor and the web smoke test pass.
- **2026-09-27** — **Click-to-move:** a click/tap on a map tile walks the player there (BFS shortest path over plain floor;
  the clicked tile itself may be a monster/door/item/NPC/stairs and the last step goes into it like an arrow step),
  one step per 110 ms, gold marker on the destination; keys/d-pad, a new click, any modal or a stage change cancel it.
  Also fixed: a hidden virtual pad still caught taps where its buttons had been. Verified with scripted clicks:
  short walk, long walk around walls into a slime fight.
- **2026-09-27** — **All UI on RmlUi** (owner: "make all UI with RmlUi"; decisions: ship a cut-down font, keep the F1/F2
  ImGui dev tools, delete the old UI). 12 documents in `assets/media/ui` (title, HUD, pad, battle, dialogue, inventory,
  store, menu, dialogs, stage select, ending, overlay) bound to one data model: `Game::buildUiState()` fills
  `toms::UiState` (`src/core/game/ui/ui_state.h`), buttons call `Game::uiEvent()` (`game_ui.cpp`), `GameUi` binds/shows
  (`src/game/src/game_ui.*`). Font: Noto Sans CJK TC cut to the game's 2152 characters (793 KB,
  `tools/make_ui_font.py`). Removed: every hand-drawn UI function and hit-test rect, `font.cpp`/`font.h`,
  `game_text_draw.cpp`, `stb_truetype.h`, `ui_root`/`ui_layout`/`dialogue_layout` (+ tests), the renderer's text path,
  the JP/KR font subsets, the wqy-zenhei/msjh font prerequisite, the F4 old-store toggle. RmlUi now also runs on the
  web build (wasm 5.0 MB, data 1.6 MB). Verified: desktop screenshots of every screen reachable by keys/clicks (title
  pages + confirm, HUD, pad show/hide, battle incl. attack + cooldown, dialogue, inventory, store, menu + settings +
  village, stage select, save toast), editor, web smoke test. Not verified: the ending screen and the stairs dialog
  (not reachable by scripted input), a real phone.
- **2026-09-27** — **Web text from the browser; per-language fonts.** New RmlUi font engine for the web build
  (`src/engine/src/rml_canvas_font.*`): measureText() for widths, each distinct string drawn whole with fillText() into
  a cached texture at the screen's pixel density, so the browser does shaping/bidi/fallback for every script. The web
  build has no FreeType and no font file any more: download about 2.6 MB -> 1.7 MB gzip (.data 0.84 -> 0.18 MB,
  .wasm 1.72 -> 1.45 MB). text.json languages gained `web_font` (CSS font list; set for all 6 languages) and `font`
  (desktop font file, used when it exists; the bundled font stays the fallback). Verified: web smoke test + the canvas
  resolves the zh_TW list to Microsoft JhengHei in Chrome; desktop switch to 日本語 with a test `font` entry loads
  Yu Gothic, without it the default. **Also fixed:** on Windows every save and settings write after the first one failed
  (`std::rename` does not overwrite there) -- now `std::filesystem::rename`; saves and the language setting persist.
- **2026-09-30** — **Phase 2 step 2 done: tests in CTest** (`tests/CMakeLists.txt`, doc 09, `tools\test.cmd`, test
  presets; Visual Studio Test Explorer). 25 unit tests (the core's `*_test.cpp`, linked against `toms_core`, run in
  `assets/`), 10 screenshot smoke tests (`toms_game --fixed-dt=16` + scripted keys/clicks + `tests/tools/image_diff`
  against `tests/golden/*.png`: title, map, menu, inventory, dialogue, battle, store on D3D11, the map on D3D12/Vulkan/
  OpenGL), and the web smoke test (`web_smoke_test.mjs` now serves a folder itself, asserts, exits 77 = skipped). New
  `--fixed-dt` makes a run deterministic and ignores real input. Result: 36/36 pass in ~45 s; D3D11/D3D12/Vulkan match
  the references exactly, OpenGL 0.022%; a deliberately changed HP bar colour fails with a diff image. Shipping preset
  builds no tests. Also: board refreshed (W6/W7/W8/Q1 closed, Android track added, two docs numbered 07 noted).
- **2026-09-30** — **Threads: job system + multithreaded web build** (doc 10). `toms::JobSystem` (`src/core/engine`):
  `parallelFor` over hardware-1 workers (8 here), inline with zero workers; used for the sprite PNG decode; unit
  test (fixed two bugs it found: a nested call re-locking with zero workers, and the pool's threads aborting the
  process at exit). Web: a second build `web-release-mt-windows` (`-pthread`, 5 pre-started workers, 4 for jobs);
  `build_web.bat` builds both; the packaged `index.html` loads the threaded one when `crossOriginIsolated`, else the
  single-threaded one; `coi-serviceworker.js` (v0.1.7, MIT) adds the headers on GitHub Pages; `?nothreads` opts out.
  `serve_web.cmd mt|dist` + `tools/serve_web.py` (sends COOP/COEP). Verified in headless Chrome: threaded build with
  headers -> 4 workers; the package on a server without headers -> threaded after the service worker's reload; with
  `?nothreads` -> 0 workers; the threaded build without isolation does not start (why the fallback exists). 40/40
  tests pass (`tools\test.cmd`). Not tried: a real phone, Safari, the live GitHub Pages site (not published).
- **2026-09-30** — **Android: first build, runs on the emulator** (doc 07 appendix). `android/` Gradle project from
  SDL3's template (`TomsActivity` loads `libmain.so`; the repo's `assets/` are the APK's assets); `toms_game` is a shared
  `libmain.so` on Android; preset `android-x86_64-debug` for the emulator; `tools\build_android.cmd` / `run_android.cmd`.
  Fixes the first run needed: the host shaderc for Android (bgfx tried to build an Android shaderc); no `100_es` profile
  in this shaderc (Android: `300_es` + `spirv`) and no D3D/GL headers in `embedded_shaders.cpp`; link `EGL`; the
  ANativeWindow for bgfx; the `getAssets` JNI signature (`android/content/res/AssetManager`); `vfsListDir` + `..`
  resolution, and every remaining `std::filesystem` / `stbi_load` / `ifstream` read moved to vfs; stderr piped to
  logcat; quick taps/keys latched for a frame and a touch hovers one frame before it presses; resume after background
  (bgfx's `GlContext::resize` reused the old window: patched at configure time in `TomsDependencies.cmake`, plus
  `bgfxHostSetWindow`); Back = Esc. Verified on the Pixel Tablet API 35 emulator: title, new game, pad + tap-to-walk,
  battle, save survives force-stop, load, 3x background/foreground, Back. arm64 compiles. Desktop 36/36 and web 4/4
  tests still pass. Not tried: a real phone.
- **2026-10-03** — **Atlas tool** (doc 14, commit `c8b9b38`).
  - `tools/atlas`: a `.atlasproj` project, a packer, `.atlas`/`.plist`/XML export.
  - `atlas_editor` (Qt) and a web build of the same core; a command line and tests.
  - The game loads several atlases.
- **2026-10-03** — **Node animations** (docs 15–16, commit `904cdaa`).
  - `.anim` + `AnimPlayer`. A `PoseCache` updates only animated channels; keys hold only their own
    channels.
  - `anim_editor`: Add Atlas takes several files; dropping several sprites on the timeline inserts
    sprite keys with a time gap.
  - Doc 16 is a recipe book for hand- or AI-written clips (fade, move, the battle attack example).
- **2026-10-03** — **Particles** (doc 17, commit `b8cf970` and later).
  - A `.particle` JSON format with every src/dst blend factor; the `toms::fx` runtime: deterministic
    1/60 s steps, a seeded RNG, seek.
  - `particle_editor` with presets and headless check/render; 11 example effects; an `fx` atlas.
  - `toms_game --fx=` preview and an F3 HUD.
- **2026-10-03** — **GPU** (not committed).
  - The sprite batch has instancing, compute and CPU paths on persistent buffers.
  - GPU particle simulation in compute shaders, with no readback: 300 000 particles at 78–85 FPS
    against 33–35 on the CPU.
  - Game setting `particleGpuThreshold` (5000 desktop / 3000 phone) and a per-emitter
    Auto/CPU/GPU flag in the editor; the GPU is used only where compute is supported.
- **2026-10-03** — **Editors on the game renderer** (not committed).
  - `GameCanvasView`: the atlas, anim and particle views draw with toms_game's `BgfxRenderer`, with
    a QPainter overlay and a QPainter fallback.
  - Right-drag pans every editor view.
  - Each editor has `--selftest-gpu`, and all three pass on D3D11.
  - The unit tests are merged into `toms_tests`; `launch.vs.json` was trimmed.
  - CTest: 46/50; the 4 `smoke.stage*` failures already failed before (W16).
- **2026-10-03** — **Editor coordinate hints** (evening, `0115a6a`): x/y values along the canvas edges, with
  a step that follows the zoom (1/2/5 × 10ⁿ); View > Show Coordinates.
- **2026-10-05** — **Anim editor** (`fedbd88`).
  - **Per-node playback:** once and stay / once then hide / loop (`loop`, `stayAtLastFrame`).
    Looping nodes keep playing after the clip ends.
  - **Clips dock:** double-click opens a clip and asks before discarding changes.
  - **Nodes tree:** Playback and Solo columns.
  - Test file `docs/examples/anim_child_timing.anim`.
- **2026-10-05** — **Editors: History dock and automatic backups.**
  - **Backups:** every 5 min if changed and every 20 edits, keeping 20, in `%LOCALAPPDATA%`.
  - **Atlas backups:** a project + packed atlas folder.
- **2026-10-05** — **glTF 2.0** (`306fb0f`, doc 18).
  - **Loader:** cgltf; skins, morphs, animations, cameras, lights, instancing, PBR extensions.
  - **Renderer:** PBR, GPU skinning, CPU morph, instanced draws, glass, up to 4 lights, a shadow
    atlas (directional / spot 1 tile, point 6).
  - **Viewer:** `gltf_viewer` (donmccurdy-style panel, keyboard camera, file cameras with
    look-around while riding).
  - **Bug:** D3D lit every model from below (`gl_FrontFacing`); fixed.
  - **Tests:** 52 unit checks, 17 `smoke.gltf_*` (incl. Vulkan / OpenGL); 12 Khronos samples render.
- **2026-10-05** — **3D title** (`8f26862`).
  - `VirtualCity.glb` behind the title menu (`TitleScene`, `BgfxRenderer::setSceneViews`).
  - Same on D3D11 / Vulkan / OpenGL, and in the web build.
  - `smoke.title` reference updated.
  - **Web package built and tested; publishing waits for the owner's GitHub sign-in (W18).**

- **2026-10-05** — **Event editor: design and tutorial** (`6f24ba6`, part 6).
  - **Docs:** `docs/gameplay/event_editor/` 01–04.
  - **Tutorial:** an interactive tutorial on a copy of the real event data, with Play demo, a console
    and a spotlight, in English and 繁體中文.
  - **Found:** 92 undefined event ids on F22–F70; 4 orphan events.
- **2026-10-07** — **Event logic and the HTML stage editor** (`f7c8b8e`, `cf2a771`).
  - **Event editor:**
    - multi-stair floors with event locks (doc 05);
    - triggers / conditions / actions / `next` and `vars.json` (doc 06);
    - a node-graph editor, a values map, variable categories.
  - **Stage editor:**
    - grid painting and event placing;
    - live save;
    - story check (exact key simulation) and safe auto-place;
    - the overlap rule, wheel zoom, right-drag pan, UI size (doc 19).
- **2026-10-08** — **Editors folder, kinds, cleanup** (not committed).
  - **Folder:** both editors in `tools/web_editors/`, switched by **⇄** in `index.html`.
  - **Tutorial:** shows only on the first visit, then opens from 📘 Tutorial.
  - **Top menu:** the fake one is removed.
  - **Kinds tab:** `assets/data/events/kinds.json` (add, rename, colour, names; move the ticked events
    to another kind; delete when unused).
  - **Mockups:** `docs/gameplay/event_editor/mockups/` deleted.
  - **Verified:** Play demo 29/29 in both languages.
  - **Event editor saves:** *Open project folder* + *Write to project* write the changed pools, floors,
    strings, vars, kinds, flags and counters into `assets/data`, merged with what is on disk, with a backup
    of each file in `Build/editor_backups/`; the stage editor backs up and merges too, and opening the
    folder in one editor opens it in both. `serve.cmd` refreshes the data on every start; `data_snapshot/` removed.
- **2026-10-08** — **Monster idle animations** (not committed).
  - `assets/media/anim/monster_idle.anim` (anim_editor format): one looping `idle_<enemy id>` clip per enemy, sillier
    with level (slime breathes … Vorkath laughs with dizzy stars); fx sprites for dust, glow, sparks, stars.
  - The game draws every map monster with its clip (`Game::drawIdleAnim`), stretched over its footprint, each at its own
    phase; static sprite as fallback. CTest `anim.check_monster_idle`; doc 15.
  - Tests: 69/74; `smoke.stage*` (W16, the pad is missing from the screenshot; the slime now moves too) and
    `web.page_coi` fail, as before this change.
- **2026-10-08** — **Battle settings file** `assets/data/battle.json` (not committed): `bar_slow_speed_scale` (the bars'
  slow start, 1), `bar_fast_speed_scale` (the top speed they ramp up to, 10) and `bar_cooldown_ms` (the wait after a tap,
  1000; was 1500). Read at start-up; without the file the old values apply. `smoke.battle` depends on these values.
- **2026-10-08** — **Fixed: keys and items on the generated floors were invisible, and keys could not be picked up**
  (not committed). The floors write keys as `key:yellow`, which the game neither drew nor collected (it only knew
  `item:key_yellow`), so every floor's door could become a dead end (reported on F03); and `entSprite()` drew every item
  as floor. `parseStage` now loads `key:<colour>` as the item `key_<colour>`, and items draw with their own sprites.
  `footprint_test` checks every key/item on all 71 stage files loads as something the game picks up (3427 checks).
  References refreshed for menu/anim/fx (F01's items now visible); `smoke.stage*` (W16) and `smoke.battle` (battle.json)
  still fail.
- **2026-10-08** — **Doors open properly** (not committed). Walking into a door with its key used the key but left the door,
  so each later step onto it cost another key. Now `Game::openDoor` uses the key once, plays `door_open_<colour>` from the new
  `assets/media/anim/door_open.anim` (key turns, door sinks into the floor with a flash and sparkles), clears the tile and
  records it as opened (`EntityStatus::Opened`, kept on revisits); the player stays put that turn. Doors and stairs no longer
  get a floor-coloured square drawn over them. CTest `anim.check_door_open`; menu/anim/fx references refreshed.
- **2026-10-08** — **Editors and docs, later the same day** (not committed; part 6 §7–11).
  - **Event editor:** saves into `assets/data` (*Open project folder*, merged with disk, backups in
    `Build/editor_backups/`); names in any characters (Chinese too).
  - **Variables tab:** create / rename / delete categories (with a dialog), multi-select to change
    category.
  - **Stage editor:** many changed floors download as one zip; more than 3 files lists them only;
    the Story panel marks the changed floors.
  - **Data and docs:** `serve.cmd` refreshes the data on every start (`data_snapshot/` removed);
    Traditional Chinese versions of every doc in `docs/zh_TW/`, English versions of the 5
    Chinese-only docs.
- **2026-10-08** — **Fixed: the dialogue box ran off both screen edges on small web windows** (not committed). Below
  900x560 css px the web build scales the UI x1.5, and the full-width dialogue box (scaled about its bottom centre) became
  1.5 screens wide. It is now narrowed by the same factor first (`UiDialogue::side`), so it keeps its width on screen.
  New desktop option `--ui-scale=<x>` to test the small-screen layout; `smoke.dialogue` unchanged.
- **2026-10-10** — **Planned the player menu** (docs only, not built): [../../gameplay/03_PLAYER_MENU.md](../../gameplay/03_PLAYER_MENU.md) (Status,
  Items with list + detail + price, Events with next steps; phases P1–P3; tests), the event log rules in
  [06_EVENT_LOGIC.md](../../gameplay/event_editor/06_EVENT_LOGIC.md) §7, the `log` field in 01, a pointer in 08; zh_TW versions.
  Open questions Q11–Q14.
- **2026-10-10** — **Player menu plan revised** per the owner: a fourth tab **Equipment** (change weapon / armor with a
  stat and battle-bar comparison); Items as a scrollable 3-per-row grid with Use / Equip / Drop and an `important` flag
  that blocks dropping; Events laid out like Items, listing only started and finished entries, with an Unfinished / All
  switch and a detail panel. Q13 answered, Q15 added. Docs: 20, 06 §7, 08 (+ zh_TW).
- **2026-10-10** — **Player menu: one button.** Per the owner, every button (HUD store, the clickable item line, the web
  page's fullscreen and backpack buttons, the old ≡ list) moves into the player menu; a fifth tab **System** holds
  them, and the walking screen keeps only ≡ with a news dot. Fullscreen from inside the game uses a press-then-release
  hand-off to the page, since browsers only allow it in a gesture. Docs: 20, 08, 06_BUILD_WEB (+ zh_TW).
- **2026-10-10** — **Player menu: the owner's answers written in.** Q11: attributes STR, DEX, AGI, VIT, INT, LUK from a
  new settings file `stats.json` (with the level-up numbers moved out of code); they do nothing until later gameplay.
  Q12: one all-item file `items.json` (id, type, stats, price, important, text keys; `equipment.json` merges in, the
  store lists ids). Q14: every event, mission and chapter has a title and description; the Events tab shows only those
  and the connected events' names (？？？ when unmet). Q15 explained, still open. Docs: 20, 06 §7, 01 (+ zh_TW).
- **2026-10-10** — **Q15 answered:** the Equipment tab only changes worn gear for now; upgrading gear is parked as W26
  (later). All player-menu questions are answered; P1 can start. Docs: 20 (+ zh_TW), progress report.
- **2026-10-10** — **Player menu P1 built** (not committed). One ≡ button on the walking screen; five tabs (Status with
  STR/DEX/AGI/VIT/INT/LUK, Equipment with a comparison, Items as a 3-per-row grid with Use/Equip/Drop and undroppable
  important items, Events with chapters and missions, System with the old ≡ list + Store + Fullscreen). Data: the
  all-item `items.json` (`equipment.json` merged), `store.json` by item id, new `stats.json`, chapter / mission titles;
  saves keep attributes and gear. Store button, item-line click and the web page's buttons removed. New
  `player_menu_test`, `smoke.player_*` (5), `--give=` test hook; UI font rebuilt. 39/39 unit, 57/62 smoke (W16, W23 as
  before); web checked in headless Chrome incl. Fullscreen. Docs: 20 §9, 06_BUILD_WEB, 08, 09, 13 (+ zh_TW).
- **2026-10-10** — **Save / Load screen** (not committed): the System tab's Save row opens `saveload.rml` (Save and Load
  tabs, one card per slot); every save and load asks first (Cancel preselected for overwrite and load); saving into a slot
  makes it the run's slot. Checked on desktop and web; `smoke.player_system` reference refreshed; 57/62 tests (W16, W23 as
  before). Docs: 20 §10 (+ zh_TW).
- **2026-10-10** — **Player menu P2** (not committed): story events in the Events tab with title, description and
  connected events (？？？ until met); run state tracks every event as started / finished (saved); every fired event sets
  `event_<id>`; `requires` not met = started; `next` starts the linked events. Drafted titles / descriptions for the 34
  pool events; event editor: Title / Description fields, in-log switches (event, kind), "No title / description" warning.
  Toasts hidden while the menu is open. Tests: player_menu_test extended, 4 references refreshed; 57/62 (W16, W23).
- **2026-10-10** — **Player menu P3** (not committed): attribute effects from `stats.json`, per point above base (STR ATK,
  DEX hit zone, AGI bar wait, VIT max HP, INT skill power, LUK battle gold); Status tab shows per point / now; HUD shows
  total ATK / DEF; optional hand-placed points (`levelUp.freePoints`, saved). `--give=exp:/points:` test hooks;
  player_menu_test checks effect stats; `smoke.player_status` refreshed; 57/62 (W16, W23). Docs: 20 §12 (+ zh_TW).
- **2026-10-12** — **Crowds: instanced skinning** (not committed). A skin's clips baked into one RGBA32F texture
  (rotation quaternion + translation/scale per joint, one row per frame) shared by every copy; `gltf::Crowd` gives each
  copy its own clip and time, cross-fades and held two-clip blends; `GltfRenderer::drawCrowd` draws them all in one
  instanced draw per primitive (`vs_mesh_animtex.sc`, shadows included); `.animtex` save / load with a stale check;
  `gltf_viewer --crowd=<n>`. One copy = the `Pose` path pixel for pixel; 4 desktop backends agree. New
  `gltf_anim_texture_test` (35 checks), 4 new glTF screenshot tests. Web builds; `web.page_coi` fails (W30, older package).
  Docs: 18 §6, 09 (+ zh_TW).
- **2026-10-12** — **W16 and W23 closed; Q7, Q9, Q10 answered.** `smoke.stage` (4 backends): the reference still had the
  on-screen pad (removed on purpose in `3df014b`) -- refreshed. `smoke.battle`: new option `--battle-tuning=default`
  (built-in bar values), so `battle.json` no longer breaks it -- refreshed. Desktop tests 79 / 79. Owner's answers: Q7
  locked stairs visible with a lock icon, an unlock dialog naming the floor, and a "go to the stairs" follow-up event;
  Q8 later; Q9 becomes a proposal: stage maps as images (one integer id per pixel); Q10 a per-floor event index, English
  only for now (text still through keys). Q6 explained, waiting.
- **2026-10-12** — **Q6, Q10 (a), English, Q7, the event index, Q9 design.**
  - Generator restored with a hand-edit guard: dialog, `--yes` / `--keep-edits` / `--dry-run`, manifest.
  - 92 new events (pools act04–act10 + common variants), so W22 is closed.
  - English is the default (settings v2), and 197 Chinese "English" strings were translated.
  - Locked stairs (`stair_links.h`):
    - padlock, hint, unlock dialog;
    - a "Go to the stairs on floor N" event, plus the arrival rule.
  - The `@` start is fixed.
  - `floor_index.json` and its test; [04_IMAGE_STAGES.md](../../gameplay/04_IMAGE_STAGES.md).
  - The event-editor tutorial is on frozen data. ● / ◆ were added to the font.
  - Desktop 83 / 83.
- **2026-10-12** — **Changed-only testing (project rule).** `tools\test.cmd` now runs only the tests the uncommitted
  changes can break (`tools/test_select.py`: file → test rules, `--since`, `--list`); `tools\test.cmd all` runs every
  test. The rule is in `CLAUDE.md` (must follow); docs 09 (+ zh_TW). Checked: 83 of 88 tests selected for today's diff, all pass.
- **2026-10-12** — **Testing by area.** `test_select.py` rewritten: game / glTF / particles / anims / atlas / engine core /
  renderer / web each run only their own tests (a game change runs no glTF test and the reverse); `tests/CMakeLists.txt`
  runs only the tests on its changed lines; unmapped files run nothing and are listed. Docs 09 (+ zh), CLAUDE.md.
- **2026-10-12** — **Generator removed; the index moved into the editors.** The owner edits floors only in the web stage
  editor, so `gen_floors.py`, `gen_stairs.py`, `maze_lib.py`, `floor_guard.py`, the manifest and `make_event_index.py`
  are deleted (git history keeps them). `tools/web_editors/floor_index.js` builds the same index (byte-identical output,
  checked with Node) and both editors write it on opening the project folder and after each Save. W33 closed.
- **2026-10-12** — **glTF physics (KHR_physics_rigid_bodies) on Jolt.**
  - Jolt Physics v5.6.0 via FetchContent, built deterministic, SSE4.2 only.
  - `Model::physics` reader; `gltf::PhysicsWorld` in the new `toms_physics` library.
  - Viewer: Physics panel and collider boxes.
  - Test scene in `make_test_models.py`; `gltf_physics_test` (35 checks); `smoke.gltf_physics`.
  - Docs: 18 §7 and 09 (+ zh). Changed-only run: 85 of 90 tests, all pass.
  - The author's 7 samples load and simulate.
- **2026-10-14** — **gltf_viewer: node tree and editing.**
  - Scene tree with tags; click-to-pick in the view (a second click picks the node behind).
  - Node inspector: translation, rotation, scale, uniform scale, reset.
  - Handles in the view: move (T), rotate (E), scale (S).
  - Edits apply after the animations and restart the physics.
  - Test options `--select`, `--tool`, `--pick`, `--drag`; checked by pick and drag runs.
  - Docs: 18 §4 (+ zh). Changed-only run: 85 of 90 tests, all pass.
- **2026-10-14** — **Atlas tool: import `.plist`.**
  - `atlas::importPlist` (Cocos / TexturePacker formats 0–3) reads:
    - rotated frames, turned back upright;
    - `sourceColorRect` / offset trims;
    - aliases;
    - frame names, with `.png` dropped;
    - our `x_` fields.
  - Wired into `importAtlasFile`, so the Qt editor, the web editor (wasm rebuilt) and `atlaspack import` all take it.
  - Tests: our own `.plist` round trip, plus a hand-made Cocos format-2 sheet (rotated, trimmed, aliased).
    `atlas_core_test`: 25725 checks, all pass.
  - Real TexturePacker sheets (13 and 19 sprites) import correctly; a particle plist is refused with a clear message.
  - Changed-only run: 15 of 90 tests, all pass.
- **2026-10-14** — **Anim editor: Convert → MPDI Folder to .anim.**
  - `tools/anim/core/mpdi_convert.*`: `.mpdi` (all formats: old lists, the `<Version>` header, 1.0–1.3) → `.anim`.
    Each `.pi` → `.atlasproj` + `.atlas` + `.png` + `.plist`, once.
  - It follows the engine's own rules: centre vs top-left positions, Chaikin LOD, trimmed scale, mirroring, start
    gates, additive blending, anchors and rotation offsets, hint events.
  - Also `anim_editor --headless convert-mpdi`.
  - Old engine data: 47 of 48 converted (312 clips, 3,220 paths, 76 atlases); 44 pass `--headless check`, the other
    3 have images missing in their old `.pi`.
  - New test `anim.mpdi_convert` (23 checks) on hand-made files in `tests/mpdi/`. Changed-only run: 22 of 91 tests,
    all pass.
  - Found: `anim_editor --selftest` crashes at start-up here with or without this change (an existing problem).
- **2026-10-14** — **Anim and atlas editors: the mouse position on the canvas.**
  - `CanvasView` (studio_common): with View > Show Coordinates on, "x, y" next to the cursor, guide lines through
    it and its x / y tagged on the bottom and left edges. The top strip is kept free of y values (the clip label
    overlapped them).
  - Double-clicking a clip plays it (Clips dock).
  - New test `studio.canvas_coordinates` (offscreen, 6 checks). Its target copies Qt's `qoffscreen.dll` into
    `bin/platforms` (windeployqt copies only `qwindows`).
  - That missing plugin was why `anim_editor --selftest` crashed (0xC0000409).
  - Changed-only run: 24 of 92 tests, all pass.
- **2026-10-14** — **Anim editor: View > Show Grid removed** (the 16 px grid, its G shortcut and saved setting); View > Show Coordinates covers it. The origin cross stays. Changed-only run: 24 of 92 tests, all pass.
- **2026-10-14** — **Anim: position, rotation and scale are x, y, z; editing no longer stalls.**
  - **Runtime** (`anim_clip.*`): `Node::pos` / `rot` / `scale` and their keys are `vec3`, and `NodePose::world`
    is a 4×4 matrix, ready for a 3D camera.
    - Rotation order is Rx · Ry · Rz (z first), the old engine's `cMatrix44::RotationMatrix`.
    - The game and editor draw through `flatten()` (orthographic): z does not move a sprite, an x / y tilt
      foreshortens it. Z-only clips draw exactly as before (the screenshots match).
  - **Files:** version 2 writes `[x, y, z]`. Version 1 (`[x, y]`, a single rot number = z) still loads; a
    newer version is refused.
  - **Editor:**
    - Properties shows Pos / Rot / Scale as x, y, z.
    - Key list cells read and write "x, y, z" (one rot number = z, one scale number = uniform).
    - The rotate handle turns z.
  - **MPDI:** `Angles` x / y are now converted (they were dropped with a warning).
  - **The freeze:** every edit serialized the whole file to JSON about six times to compare undo states. It was
    not specific to rotation: on a 1.3 MB converted file each spin-box step took ~200 ms, so a held arrow
    queued up. The comparison is now `operator==` on the data: ~25 ms per step on that file.
  - **Tests:**
    - `anim_clip_test` gains `testXyz` (165 checks): the rotation order against the old engine's matrix,
      tilts, z depth, version 1 reading, ==.
    - `mpdi_convert` 24 checks (Angles).
    - New ctest `anim.editor_selftest` (offscreen, 122 checks, 0.8 s). Its "24 failures" earlier came from
      giving it the wrong file; its fixture is `tests/smoke/anim_preview.anim`.
- **2026-10-14** — **Font tool** (`tools/font`, docs 22 / 23, not committed):
  - `fontpack` and `font_editor`: picture fonts (BMFont text `.fnt` + one `.png` page) from one picture per
    character. The editor adds pictures and takes each one's character (a name such as `dot` or `U+00D7` works too),
    shows a test text drawn by the game's own layout, and the combined picture with the selected glyph highlighted.
  - Page layouts: one row (the old convert2fnt-web layout; rebuilds `connect_score.fnt` byte for byte), tight and
    tight power of 2 (`atlas::packPages`). Space width defaults to the `1` picture (else 5), line height to the
    tallest picture; both can be set.
  - Runtime: `BitmapFont` / `FontText` in `src/core/engine/bitmap_font.*`, now in `toms_core`.
  - Tests: `font.tool`, `font.editor_selftest`; fixtures in `tests/font` (the old 10085 fonts moved there).
- **2026-10-14** — **Editors in English / 中文** (`tools/studio_common/Language.*`, docs 24):
  - A corner button in every Qt editor's menu bar; the window re-translates in place; QSettings TOMS/studio keeps the
    choice. 1,097 `tr()` texts in `i18n/zh_TW/*.json`, built in as a Qt resource; `i18n_check.py` lists missing ones.
  - Selftests, headless and screenshot runs start in English; `TOMS_LANGUAGE` forces a language without saving it.
  - The toggle was first invisible (a child added to a shown window stays hidden): fixed, and the test checks it.
  - `toms_editor` now builds `studio_common` before testing was enabled, which dropped the studio tests: the root
    CMakeLists enables testing first.
  - Tests: `studio.language`, `studio.i18n_complete`; the atlas selftest switches the real window and back.
- **2026-10-14** — **Atlas editor:** the page view dims each sprite's extruded ring (the copies outside the frame);
  new projects default to extrude 1 (0–16).
- **2026-10-14** — **Docs are local files only** (the owner): never upload project data online; English in `docs/`,
  Traditional Chinese in `docs/zh_TW/` (rule in `CLAUDE.md`). The two documents published earlier were deleted.
- **2026-10-14** — **Event chain "The Silent Bell" and key gates** (docs event_editor/07, not committed):
  - Six events in `pool_act01` across F03 → F05 → F04 → F06 + F02 → F03, linked by `requires` (event done) and
    `next`; the last one needs two. F05 gives `key_bellward` (a `story` item); F04's bell-ringer's room is behind a
    `gate:key_bellward`.
  - Runtime: gates (open only for their item, which they take; stay open; drawn as a door washed in the item's
    `tint`), event `actions` (give / addCounter / setFlag), finished event tiles stay gone after a reload, story
    items cannot be used up.
  - Editors: Gates / Gate keys in the stage editor; the event editor reads the item list from `items.json`;
    `tools/web_editors/sync_floor_index.mjs` rebuilds `floor_index.json` with Node; `toms_game --goto=<floor>`.
  - Played in the game (scripted): the key given on F05, the gate refusing and then opening on F04, the room's event.
  - Tests: `unit.event_chain_test` (36 checks: actions, gates, the chain, F04's room reached only through the gate),
    `smoke.bell_gate`.
- **2026-10-14** — **glTF viewer: lights, cameras, Unicode paths:**
  - With the file's `KHR_lights_punctual` the hemisphere ambient drops 0.7 → 0.1, so the file's lights light the
    scene. Camera buttons (free, each file camera, ◀ / ▶) next to the drop-down.
  - `tests/gltf/lights_cameras.gltf` (point, spot, sun; front / top perspective, side orthographic); tests
    `smoke.gltf_lights`, `smoke.gltf_camera_side`.
  - `Unicode❤♻Test` failed to open: argv was ANSI and the loader opened files with `std::ifstream(string)` and
    cgltf's `fopen`. Now the command line is read wide and every read (incl. cgltf's buffers) goes through
    `std::filesystem::u8path`. `gltf_model_test` checks a non-ASCII `.gltf` + `.bin`.
  - Changed-only run: 96 of 101 tests, all pass. Full suite and web not run.
- **2026-10-16** — **Editor release folder** (committed `090736d`, without its `.gitattributes` LFS rule):
  - `Editor/`: 6 editors + `atlaspack` + `fontpack` with Qt, dxcompiler and the VC145 runtime (33 files, 101.6 MB,
    Git LFS), launchers, README (en, zh_TW), `AI_GUIDE.md` (formats, templates, check commands tried with the packaged
    tools), `BUILD_INFO.md`. `tools/package_editors.py`: build, copy, `--check`.
  - The particle editor finds `assets/media/atlas/fx.atlas` relative to `Editor/bin`.
  - All tests: 101 of 101, desktop and web.
- **2026-10-16** — **NPCs and their events** ([../../gameplay/event_editor/08_NPC_DIALOGUE.md](../../gameplay/event_editor/08_NPC_DIALOGUE.md)):
  - Design and 11 owner decisions, then built: `talk_system.h` (NPC files, chat rotation, topics, menu rule,
    conditional start), `story_actions.h` (one action list; `checkActions` for data checks), conditions
    `varAtLeast` / `varEquals` / `talkCountAtLeast` / `onStage`, run state `vars` / `npcTalk` / `eventCounts`.
  - `Game::talkTo` replaces the NPC → dialogue table in `game_input.cpp`; dialogue choices take `actions`,
    `finish`, `fire`, `id`; the dialogue box shows the speaker's name.
  - Repeatable events (`once: false`, `maxTimes`), `varChanged` events, a title notice for events with no tile / NPC,
    an NPC file's `sprite`.
  - The village elder on F02: seven talk events, 12 dialogues, `story/vars.json`.
  - Tests: `unit.talk_system_test` (154), `smoke.talk_menu`, `smoke.talk_chain`, `smoke.talk_trusted`,
    `smoke.talk_repeat`; `event_chain_test` uses `checkActions`.
- **2026-10-16** — **Web editors for NPCs and dialogues:**
  - Event editor: talk fields (Dialogue, After finishing, Talked to on, Menu order), Repeat; NPCs tab with a talk
    preview (the game's rules); Dialogues tab (node cards); one condition-row editor for events, chat lines, choices and
    start rows (ten kinds, all / any, not, JSON fallback; the tutorial's condition step still works); new fields kept
    by both save paths; NPC and dialogue files saved.
  - Stage editor: an NPC's panel (topics, "only on F07", a jump to the NPCs tab); events / NPCs reloaded live; the
    story check counts dialogue actions.
  - Checked headless in Chrome; no automated tests.
- **2026-10-16** — **Fonts:**
  - `NotoSansCJKtc-TOMS.otf` rebuilt (30 missing characters); test `data.ui_font_covers_text`
    (`make_ui_font.py --check`, 77 = no fontTools).
  - `rml_ui.cpp` loads a system CJK font as the last fallback face (Windows `msjh.ttc` …, Android
    `NotoSansCJK-Regular.ttc` face 3; `TOMS_SYSTEM_FONT`). Proved on Windows with the old subset; the Android APK builds.
  - Changed-only run: 69 of 107 tests, all pass. Full suite and web build not run after the NPC work.
- **2026-10-16** — **HTML editors** (committed `4067852` / `149856a`): resizable panels (`splitter.js`), the event
  editor's text size; stage editor palette types with detail windows, ✎ Edit (an object's own look and linked events,
  the stage file's `objects`), 🎮 game view; the game draws object looks and fires linked events (`smoke.stage_objects`).
- **2026-10-16** — **Windows app `stage_event_editor.exe`** (committed `149856a`; [../../gameplay/02_STAGE_EDITOR.md](../../gameplay/02_STAGE_EDITOR.md) section 6):
  - The owner chose the game's own stack (Qt / C++ / bgfx, no other library); a WebView2 host was started and dropped.
  - `tools/stage_event_editor/core`: the rules without Qt (`stage_project`, `stage_checks`, `stage_save`,
    `event_project`), read and written with `ordered_json` (untouched files byte for byte).
  - `app`: `AppShell` (tabs or separate windows, View menu), `StageEditor` + `StageCanvas` (the game renderer through
    `GameCanvasView`: `.anim` clips play), `ObjectWindow`, `EventEditor` (+ forms, tabs, NPCs / talk preview,
    dialogues). The editors call each other directly; after a save the other rereads what it has not changed.
  - Shared code: `GameCanvasView` follows a canvas to a new native window; the language toggle is not added to a
    `QMainWindow` hosted in a tab (also fixes `toms_editor`'s duplicate).
  - Checked against the HTML editors in headless Chrome (stage checks, story, safe cells, auto-place; 166 event
    problems; Save bytes); the check found a read of a destroyed temporary in the pool merge, fixed.
  - Tests: `unit.stage_core_test` (192), `stage_editor.app_selftest`; 401 + 237 new zh_TW strings. Changed-only:
    23 of 110, all pass.
- **2026-10-17** — **Editors, resource manager, objects by class** (not committed; [DAILY_2026-10-17.md](DAILY_2026-10-17.md)):
  - `AppShell`: one `QMainWindow`, two `QDockWidget`s (stage / events) tabbed on top; float (□, ⧉), dock back, split;
    layout saved with a version. View: Default layout, Dock both as tabs, Stage panels, Reset stage layout.
  - Stage editor speed: `StageDoc::ver` + cached `isDirty`, `Project::dataVer` + cached `dataDirty`, `placedEvents`
    (one legend look-up per char), the Story table built only when shown and only when its key changes, the story
    check deferred 30 ms after an edit, per-frame `Looks` in `StageCanvas`; the move ghost drawn on the GPU with
    `lookAt(moveFrom)`.
  - `src/core/engine/resource*`: `ResourceManager` (cache by type + absolute folded path, `provide`, path mapper,
    budget / LRU, stamps, `checkFiles` / `refresh`, `report`, root + manifest + missing handler + `preload`),
    `TextureRes` / `AtlasRes` / `AnimRes` / `ParticleRes` / `FontRes` / `JsonRes`, `AtlasList`. `render_object.*`:
    `RenderObject` (a `GameObject`), the factory, six types, `lookToRenderJson`. `vfs.h`: `vfsOpen` / `vfsPath` /
    `vfsUtf8`.
  - Game: `res_` with `@sprite-atlas` provided from the loaded atlas; previews, idle / door / object clips through it;
    `resources.json`; `res.missing` message held until the map shows; `SessionOptions::hotReload`, `--hot-reload`.
  - `map_objects.*`: `MapObject` + kinds, `MapFloor` (built in `loadStage`), looks per status as `LookChain`s
    (`SpriteLook`, `PlateLook`, `ClipLook`); `Game::draw` → `drawTileLayer` + `floor_.render`; `movePlayer` /
    `interact` / `openDoor` / `bumpGate` dispatch to the objects.
  - Palette: click → brush + non-modal type window that follows; + on every group (story items for doors / keys,
    brush and scroll after Create, Data tab first); categories (`group` field, `editor_palette.json`); Chinese ids
    (`\p{Ll}\p{Lo}\p{Nd}_`); `typeRec("key:<c>")` → `item:key_<c>`; screenshot mode `--create=<cat>:<id>`, shows
    every panel and does not save the layout.
  - Tests: `unit.resource_test`, `unit.render_object_test`, `test_select.py` rules `ENGINE_RES` and the manifest;
    new self-test checks. Changed-only: 75 of 112, all pass. Full suite / web build not run.
- **2026-10-18** — **AI restyles and sprites, save-system guards, stable object ids** (not committed in TOMS;
  [DAILY_2026-10-18.md](DAILY_2026-10-18.md)):
  - 10085 restyled as Christmas (`tests/10085_christmas`, 2026-10-17 evening) and Zeus (`tests/10085_zeus`): 63 of 69
    pictures each, Spine part by part, `check_restyle.py` passes. Zeus: objects at 0.8, a `badge` kind for the
    ×-badges, plain Spine discs described alone.
  - `fix_edges` (restyle_pilot `finish`): soft edges from the nearest solid pixel with the original's rim; wheel-rim
    near-white edge pixels 30 % → 0 %; `repair_edges.py` repaired both outputs.
  - Docs moved to `AIGamestyle/Doc/Reskin_Game_Art(.zh-TW).md` and `Reskin_Setup_New_PC(.zh-TW).md`;
    `check_reskin_setup.py`; `docs/engine/13` a pointer. The plan's `"also"` is not read (documented).
  - `make_sprites.py` / `sprite_sheet.py` / `make_toms_sprites_plan.py` / `add_toms_types.py` (not run): 230 TOMS
    sprites made and reviewed, about 50 redone; `--only` takes a list. Game: every atlas page-0 region gets a layer,
    gate `"door"` picture, stage `"theme"`, `playerLook`; editor Floor theme combo, gate keys by `"opens"`.
  - Save: `writeJsonAtomic` fsync + `.bak`, `readSlotJson` backup fallback, `SlotSummary::damaged / fromBackup /
    newer`, `SlotLoadInfo`, `slotIsNewer` write guard, `slotReadOnly_`, `Game::flushSave` on quit / background /
    `pagehide` (`jsFlushSave`), migration tables `kMetaMigrations` / `kRunMigrations`; text keys `continue.damaged`,
    `continue.from_backup`, `continue.newer`, `save.restored`, `save.newer`; UI font rebuilt.
  - Object ids: `Entity::uid`, `entityStatusKey(..., uid)`, `Game::statusKeyAt`, `Game::migrateStatusKeys` (also
    fixes `curStage` vs `st.id` keys); `Project::ensureUids` in `commitEdit`; ObjectWindow and the HTML editor keep the
    uid; `tools/add_stage_uids.py` (71 stage files; mapped in `test_select.py`). Doc `docs/gameplay/05_SAVE_SYSTEM.md`.
  - `AIGamestyle/App/make_vs_solution.bat` (vswhere, VS's CMake 4.3, VS 2026 `.slnx`; builds).
  - Tests: `save_test` and `stage_core_test` extended. Changed-only: 70 of 112, all pass. Full suite / web not run.
- **2026-10-19** — **Floors per chapter, raw art split, logic graph, reskin PMA fix, body swap stopped, gameplay plan**
  ([DAILY_2026-10-19.md](DAILY_2026-10-19.md)):
  - Tests: 10085 out of the TOMS tests; `tests/test_folders.json`; `tools/test_switches.cmd/.ps1` tree tool and
    `tests/test_switches.json` (all off, the owner's choice); `test_select.py` rules for `art_raw`, `tools/art`,
    `redesign_floors.py`, `make_idle_clips.py`, the test folders and switches.
  - Sprites in `assets` via the atlas, `tools/make_idle_clips.py`; `tools/redesign_floors.py` and `docs/gameplay/06`.
  - `art_raw/` (sprites, `styles/dark16/sprites`, `atlas/*.atlasproj` writing `assets/media/atlas`); `game_assets.cpp`
    atlas only; `game_session.cpp` and `cmake/TomsPrerequisites.cmake` check the atlas (owner commit `4e44076`).
  - Native event editor: `EventGraph.h/.cpp`, the "logic" tab (owner commit `4f338cb`).
  - AIGamestyle: `restyle_pilot.keep_skin`, `is_premultiplied / premultiply / unpremultiply`; PMA-aware
    `restyle_game.py`, `repair_edges.py`; new `spine_render.py` (`--pma`), `spine_project.py`, `character_swap.py`
    (guide, concept, projection with outline and trust masks, `cloth_parts`, `restyle_parts`, knee breeches,
    `still_animations`, `rebind_breeches`), plan `man_10085.json`. Swap stopped by the owner; conclusion in
    `Reskin_Game_Art(.zh-TW).md` §11.
  - `docs/project/10` §1 hint and §4.5 TortoiseGit → OpenSSH (owner confirmed; commit `f04809c`).
  - `docs/gameplay/07_GAMEPLAY_PLAN.md` (+ zh_TW) from `docs/魔塔.txt`; open questions Q16–Q21.
  - Tests: changed-only selections 0–1 of 113 per change; full suite / web not run; the smoke screenshot, `mpdi_convert`
    and font tests need the folders removed in `795385a`.
- **2026-10-20 / 21** -- **Test scenarios, phase 0, cards, W38, editor scenarios, event bus fix, leak check**
  ([DAILY_2026-10-21.md](DAILY_2026-10-21.md)):
  - Scenarios: `game_scenario.cpp` (`Game::startScenario(Json)`, `scenarioCheck`), `--scenario` / `--scenario-test` /
    `--arena`, `toms::readSaveFile`, `newGame(-1)` (no slot), `tests/scenarios/` (32) + `run_scenario.cmake`,
    `test_select.py` scenario rules, `docs/gameplay/08`.
  - Phase 0: `safe_timer`, `tween`, `timed_hits` (+ tests), `weapon_play` + `assets/data/weapon_play.json` (+ test),
    `attack_pause_ms` / `hit_number_delay_ms`, `CombatState::popups` + `battle.rml`, the arena (`Game::Arena`).
  - Cards: `card_collection` (+ test), `MetaSaveData::cards`, `MenuTab::Cards` (System is tab 5), `enemies.json` "card".
  - W38: `StairLink::unlockEvents`, `unlock.eventsDone`, progress notes, `stairJustOpened` arrow / edge badge,
    `stairSpots_`, Events-tab location; `stage::stairUnlockEvents` in the native editor, `unlockList` in the web one,
    `unlockAll` in the floor index.
  - Editor: Scenarios dock, `BgfxViewport::startScenario`, `--scenario`; i18n strings.
  - Event bus: `listen()` / `Subscription`, `Game::busSubs_` (crash at `game_story.cpp:685`).
  - Leak check: `src/game/src/leak_check.*` (operator new / delete map, free hook on a private heap, report at exit),
    `singletons.*` (`releaseSingletons`), `Language::shutdown`, `RmlUi::shutdown` clears virtual files, job system
    registers its release; `StageScene` destructor, the stage editor's status label; `docs/engine/15`.
  - Docs: 30 (decisions, phase 0), 32 (downloads, DLC, file lists), 12 (TortoiseGit hint). Status board: Q3, Q5, Q8,
    Q16-Q21 answered; Q22-Q26, W37-W40 added.
  - Tests: changed-only 38 of 150, all pass; affected switched-off tests run by name, pass. Full suite / web not run.

- **2026-10-21 / 22** — **Mesh animation (Spine replacement), the bow, editor fixes** ([DAILY_2026-10-22.md](DAILY_2026-10-22.md)):
  - AIGamestyle reskin guide §2.1: the ComfyUI models per script (names, folders, sizes, links).
  - docs/engine/16: steps 1-3 built. `IRenderer::drawMesh` (bgfx mesh markers between quads; `--mesh-test`); `sprite_mesh.h`
    (alpha meshes, grid meshes, `visibleBox`, text / `.bin` file), `atlaspack meshes`; skinning (`.anim` v3 `skin`, auto
    weights, `appendDraws`, `skinView`); shipped `game.mesh.json` for the original art and dark16.
  - Anim editor: Properties Skin + note, View > Show Skin, Object / Bones modes, Move Bones Under This Sprite, Mesh grid,
    cut / copy / paste / paste as sibling (unique names, skins remapped), Preview as Character, pause on edit.
  - Every Qt editor: wheel only on a focused field, panels scroll over fields (`Theme.cpp`); AutoBackup same-millisecond
    names fixed.
  - Bow and characters: `weapon_bow.anim` / `archer_bow.anim` (generated), `fitCharacter`, `character_fit.json`,
    `CharacterRig` (`--held`), the `bow` item with `battleAnim`, `Game::updateBattleRig`, scenarios `battle_bow*`,
    scenario check `battleAnim`; UI font regenerated.
  - PC: hung Windows Terminal closed, default terminal = Console Host (docs/project/04); `test_switches.cmd` loading window and
    error dialog.
  - Tests: changed-only 16 of 163 pass; switched-off tests run by name pass (49 unit, anim, studio, battle scenarios).
    Full suite / web not run.

- **2026-10-22 (evening)** — **Deform lattice, meshes owned by the anim tools, motion recipes** ([DAILY_2026-10-22.md](DAILY_2026-10-22.md) rows 13–20; not committed):
  - Committed by the owner before this: `aeae0d0` "anim editor add skinning" (16:49, 91 files).
  - docs/engine/16 step 4: `Node::lattice`, `deformKeys`, `deformAt`, `latticeOffset`, `latticeView`, `NodePose::time`; editor
    Lattice mode, Properties Lattice, key list Deform; `anim_lattice_test`, `smoke.anim_deform`.
  - Editor frames: `BgfxHostConfig::flipAfterRender` for the studio canvases (a single repaint showed the frame before);
    `AnimDocument::setTime` ends a run-on preview; self-test reads the presented window (`PrintWindow` +
    `GameCanvasView::holdFrames`).
  - Meshes (redesigned twice; final): per atlas `<atlas>.mesh.json` (+ `.bin`, binary by default, `"version"` first and
    required), keys `sprite[@CxR]` from `Node::meshGrid`; `AtlasSet::Entry::meshes`, `meshKey`, `meshesNeeded`,
    `cutMesh`, UVs clamped to the region; `tools/anim/core/anim_meshes.*` (`addAnimMeshes`, `headlessMeshes` with
    `--atlas`, `--default-atlas`, `--map`, `--prune`, `--check`); the editor merges its clips' meshes on save. Removed:
    `atlaspack meshes`, the atlas-write hook, the atlas mesh tests. `skinnedWithoutMesh`: check error, `[res]` warning.
  - Trimmed game atlas kept: `"trim": true` in `art_raw/atlas/game.atlasproj`, dark16 rebuilt; `--mesh-test` and three
    self-test checks trim-aware; stray `assets/media/atlas/game.atlasproj` / `game.plist` deleted.
  - Step 5 part 1: `tools/refresh_meshes.py` (+ `--check` = `anim.meshes_up_to_date`); dark16 `game.mesh.*`; docs 13 / 27
    steps and project path fixed; `add_toms_types.py` docstring.
  - Step 5 part 2: `tools/anim/core/anim_recipes.*` (7 recipes), Key > Motion Recipe…, `--headless recipe`;
    `anim.recipes`, `anim.recipe_headless`; docs/engine/06 §7; zh_TW strings.
  - Docs: 34, 16, 15, 14, 13, 27, 09 (EN and zh_TW).
  - Tests: changed-only 23 of 170 pass; `anim.editor_selftest`, `studio.i18n_complete`, `atlas.assets_up_to_date` by
    name pass. Full suite / web not run.

- **2026-10-22 (night)** — **Gameplay phases 1-6, the bow as the starting weapon, the web fix** ([DAILY_2026-10-22.md](DAILY_2026-10-22.md) rows 21-28):
  - Owner commits before this: `5da31ba` (meshes), `7613ced` (bow default), `cc164e4` (Jolt for the web).
  - Bow default: `Game::kStartingWeapon`; scenario `player.unarmed`; `--arena` without a weapon is unarmed.
  - Web: Jolt `USE_WASM_SIMD` ON under Emscripten (`-msimd128` everywhere needed Jolt's `-msse4.2`).
  - Phase 1: `systems/plays/combo_play.*` (+ test), `weapon_play.json` levels / usesToLevel / play settings, `Game::resolveCombo`,
    weapon uses saved (`player.weaponUses`), level stats in `attrValue`, `UiCombo` + battle.rml track; scenarios fixed for
    the new attack (`battle_bow`, `battle_bow_idle`, `arena_restart`), `battle_weapon_level`.
  - Phases 2 + 4: items `sword`, `staff`; `battleAnim.clips`; `tools/make_weapon_anims.py` (4 .anim), `tools/make_weapon_icons.py`
    (icons into art_raw + both atlases); `anim.check_*` for the clips; scenarios `battle_sword`, `battle_staff` (`battleClip`).
  - Phase 3: `dialogue/weapon_master.json`, `tryWeapon` / `chooseWeapon`, `Arena::trial`, title New Game hook,
    `--skip-start-story` in every screenshot test; scenarios `trial_*`.
  - Phase 6: `Player::crystals` (save, HUD), `systems/floor/mini_game.*` (+ test), `minigames.json`, `minigame.rml/.rcss`,
    NPCs `chest_peddler`, `crystal_oracle` on stage01 (zh_TW-only shrine); scenarios `minigame_*`.
  - UI font regenerated (2483 characters). Docs 30 §13-16, 15, 31 (EN + zh_TW); mesh docs 34 part 3 "waits".
  - Tests: changed-only 32 of 184 pass; the affected switched-off scenarios by name pass; references `mesh`, `anim_skin`,
    `anim_deform` refreshed. Full suite / web in a browser not run.

- **2026-10-23** — **Weight painting, the skinning tutorial, the web publish** ([DAILY_2026-10-23.md](DAILY_2026-10-23.md)):
  - 10-22 night: committed and pushed `5ec6566`; AIGamestyle's `add_toms_types.py` commit is local only (push 403).
  - Web: no code change for "no bow" (old IndexedDB saves keep their gear); rebuilt + published `5ec6566-20261022220534`
    with `tools/publish_pages.ps1 -Yes` (gh-pages `17677eb`); "all tests" before it: 37 of 37 (147 switched off).
  - Vulkan run: clean exit; RmlUi `battle.combo.points[N]` warnings and missing `data/events/kinds.json` noted, not fixed.
  - Weights: `tools/anim/core/anim_weights.h/.cpp` + `tools/anim/tests/anim_weights_test.cpp` (`anim.weights`);
    `AnimViewport` `EditMode::Weights`, `paintWeightsAt`, `weightColor`, `drawBrush`, `weightsUnderCursor`, `boneAt(w, jointsOnly)`;
    `AnimEditor` Weights mode (P), Brush Smaller / Larger (`[` `]`), toolbar Brush / Strength, Reset to Automatic Weights;
    icon `Icons::Id::Brush`; selftest weights part (`skin_weights.png`).
  - Tutorial: `docs/engine/17_SKINNING_TUTORIAL.md` + zh_TW; `docs/examples/tutorial/golem_start.anim`, `golem_done.anim` (painted
    weights for the golem's 23-point default mesh); Help items + `AnimEditor::repoFile`; tests `anim.check_tutorial_*`;
    selftest tutorial part; `test_select.py` rule.
  - `Editor/bin` repackaged twice (`tools/package_editors.py`; `save/` and `toms.log` moved aside and back).
  - i18n: 26 strings in `tools/studio_common/i18n/zh_TW/anim.json`. Docs 34 (part 3), 09 (`anim.weights`, anim count 20).
  - Tests: changed-only 18 of 187 pass; `anim.editor_selftest`, `studio.i18n_complete` by name pass.

- **2026-10-24** — **Battle particles, files by key, attribute points, docs in three folders, the floor on render
  objects** ([DAILY_2026-10-24.md](DAILY_2026-10-24.md)):
  - Particles: `assets/media/fx/battle.particle` (generated once by a scratch script, edit it in particle_editor);
    `WeaponFx` / `weaponFxEntry` (weapon_play.h); `Game::playBattleFx` / `updateBattleFx` / `battleWeaponFx`
    (game_combat.cpp); test `particle.check_battle`; `weapon_play_test` checks every `"fx"` name.
  - Docs: `docs/{gameplay,engine,project}/` + each `zh_TW/`; one script moved 121 files and rewrote links, paths and
    `docs/NN` references; AIGamestyle links fixed by hand; `docs/README.md`; CLAUDE.md rule; `test_select.py` rule for
    the setup / build / Android scripts.
  - Keys: `ResourceManager::pathFor`, `patternNames`, `ManifestEntry::optional`, `resolve` folds `../`;
    `tools/make_res_keys.py` → `src/core/game/core/res_keys.h`; `Game::pathOf` / `pathFor`; `toms::settingsPath()`;
    test `unit.res_keys_test` (+ `resource_test` takes `file` / `folder`).
  - Points: `LevelPoints`, `pointsForLevel`, `levelUps(..., maxLevel)` (player_menu_rules.h); `attrDraft_`,
    `unspendAttrPoint`, `confirmAttrPoints`, `resetAttrDraft`; `UiRow::extra`, `UiPlayer::attr_draft` / `_confirm` /
    `_reset` / `_sel`; player.rml / .rcss; 5 texts in 6 languages; UI font regenerated; scenario `"attrPoints"`.
  - Render objects: `RenderObject::setView`, `ParticleObject` under the view, `ClipObject::setTime` / `duration`,
    `SpriteObject::solid`, `AnimPlayer::seek`; `map_detail::RenderLook` (map_objects.cpp), `Game::renderFactory_`;
    `MapLook::draw` takes the `MapView`; `render_object_test` checks.
  - Docs: gameplay/11 (new), gameplay/03, gameplay/08, engine/12 §4.3b, §6, §9.1 (EN + zh_TW).
  - Tests: changed-only 18 of 195 pass; by name `unit.render_object_test`, `unit.resource_test`, `unit.anim_clip_test`,
    `unit.player_menu_test`, `unit.save_test`, `data.ui_font_covers_text`, `anim.editor_selftest` pass; 9 floor scenes
    compared with the build before (`image_diff` 0 %), all identical. All tests / web not run.

- **2026-10-24 evening / 2026-10-25** — **Timing help, landscape and portrait, Android** ([DAILY_2026-10-25.md](DAILY_2026-10-25.md)):
  - Timing (`4951cbd`): `ComboSettings::hitWindowMs` / `lateMs`, `ComboPlay::window` / `nearPoint` / `takeEntered`;
    `WeaponPlay` defaults 140 / 80; `Game::comboHint`, `playBattleFxAt`, `BattleFx::overUi`; `IRenderer::setLayer`,
    `BgfxRenderer::kViewTop` (3) + `submitTop` (transient buffers), `kViewOverlay` 4; `GameUi::sync` reads `.track .pt`;
    `.pt.near`; `combo_ready` / `combo_point_hit` effects; `tools/make_combo_sfx.py`; `arena_restart` taps earlier.
  - Canvas: `src/core/engine/canvas.h` + `canvas_test`; `GameSession::fitCanvas`, `SessionOptions::designW/H`;
    `RmlUi::setDesignSize`; `Game::canvasChanged`; `main_sdl` `--design`, `--window`, `--resize`; tests pin
    `--design=1024x768` (`tests/CMakeLists.txt`, `run_scenario.cmake`); Android `fullSensor`.
  - Map: `Camera::kZoomWidth`, fractional visible width in `retarget`; `camera_test` cases.
  - Layout: `battle.rcss` (centre-anchored landscape, two portrait blocks), `.fighter` boxes in `battle.rml`,
    `Game::setBattleBoxes` (rigs, particles, popups); `battleFxSeed_`; `hud.rcss`, `overlay.rcss`, `player.rcss` /
    `.rml` (flex lists, stacked portrait, centred confirms); `common.rcss` `word-break: break-word`.
  - Android: `leak_check.cpp` in the Android library; `color_space.h` (`TOMS_GAMMA_SPACE` for the web and Android) in
    `bgfx_host.cpp`, `bgfx_renderer.cpp` (2), `rml_ui.cpp` (2), `title_scene.cpp`. Emulator: Pixel Tablet API 35.
  - Web: `shell.html` rotate hint removed.
  - Docs: gameplay/12 (new), gameplay/07 §17 (EN + zh_TW), engine/01 (views).
  - Tests: changed-only 15 of 196 pass; by name `unit.camera_test` and 34 scenarios pass. All tests / web not run.

- **2026-10-25 (later)** — **The battle editor design, one to three monsters, the battle log** ([DAILY_2026-10-25.md](DAILY_2026-10-25.md) rows 10–13; not committed):
  - Design: `docs/gameplay/13_BATTLE_EDITOR.md` (+ zh_TW), `docs/gameplay/battle_editor/editor_mockup.html`,
    `battle_demo.html`; the owner's B1–B5 in §8.
  - Foes: `systems/battle/battle_party.h/.cpp` (`kMaxFoes` 3, `nextStanding`, `allDown`, `BattleEvent`, `battleEventLine`)
    + `battle_party_test`; `CombatState::Foe` / `foes` / `target` / `events` / `clockMs` (removed `enemy`, `enemyHP`,
    `enemyClockMs`); `Game::startCombat(e, party)`, `partyOf` (`enemies.json` `"party"`), `afterPlayerHit`, `foeDown`,
    `battleSetTarget`, `battleCycleTarget`, `battleEvent`; `FoeRig` / `foeRigs_` (replaced `monsterRig_*`),
    `setFoeRigState`, `monsterSprite(foe)`; `playerBox_` / `foeBox_[3]` / `fighterBox(who)` (replaced `battleBox_`);
    `playBattleFx(effect, who)`, `popDamage(dmg, who, kind)`, `Popup::who`; a clock per foe in `Game::update`.
  - UI: `UiFoe` (sprite, anim, hp_pct, hp_text, name, hp_line, target, down) in `UiBattle::foes`; `battle.rml` `.foe`
    (`.fbox`, `.mark`, `.fhp`, `.ftext.one` / `.two`), `battle.rcss` `.n1`–`.n3` / `.f1` `.f2` in three layouts;
    `GameUi::sync` reads `.foe .fbox`; `act('battle_target', i)`; ←/→ in `GameSession`; `text.json` `battle.foe_down`.
  - Scenarios: `"party"`, `expect` `"foesDown"` / `"target"`; `enemyAnim` / `enemyClip` read `foeRigs_[0]`; new
    `battle_party`, `battle_party_target`. `toms_game --battle-log`.
  - Tests: changed-only 12 of 199 pass; 19 switched-off battle / arena / trial / card scenarios by name pass. All tests,
    web and Android not run.
- **2026-10-25 (late) / 2026-10-26** — **The battle editor built, monsters charging during a combo, the UI editor's glow, the glTF viewer's lights** ([DAILY_2026-10-26.md](DAILY_2026-10-26.md); not committed):
  - Rules: `systems/battle/battle_rules.h/.cpp` (+ `battle_rules_test`): `LooksTable` (`data/looks.json`), `MonsterEvent` /
    `fireMonsterEvents`, `MovesTable` / `pickMove` (`data/moves.json`), `PaceSettings`, `BreakSettings` / `addBreak`;
    `resources.json` `data.looks`, `data.moves`. `weapon_play.h` `WeaponResult` / `weaponResultFor`, `"pace"`.
  - Game: `EnemyInst` look / moves / breakPoints / events / mapId; `CombatState::Foe` move, moveMs, stagger, break
    gauge, muls, attacks, fled, events; `cs.pace`, `cs.stamina`; `Game::stepFoes`, `chooseFoeMove`, `damageFoe`,
    `runFoeEvents`, `runFoeActions`, `stunFoe`, `foeLook`, `playerLook`, `interruptCombo`, `setBattlePace`,
    `debugForceWin`, `debugFireFoeEvent`, `debugUpdateMonster`; `comboHoldsMonsters_` (`battle.json`). Scenario
    `"rules"`, `"moves"`/`"events"`/`"look"`/`"break"`/`"pace"` overrides, `expect` `battleEvents` / `pace`; keys
    `f` `g` `h`. UI: `UiFoe` intent / break, `UiBattle` stamina; `battle.rml` `.intent`, `.fbreak`, the mark in
    `.fbox`. `text.json` 21 battle keys; the UI font rebuilt.
  - Editor: `src/editor/src/bed_logic.*` (levelPoints, pointsRows, setupToScenario, dumpCompact, replaceLevelPoints),
    `bed_window.*`, `bed_main.cpp`; `BgfxViewport::setTimeScale`; windeployqt + the offscreen plugin per Qt editor;
    `tools/battle_editor/setups/`; `launch.vs.json`; `package_editors.py`.
  - RmlUi lists: the wrapper rule in `battle.rml` (popups, foes, points), `minigame.rml`, `overlay.rml`.
  - UI editor: `updateRelated` (*In this preview*), `uied::selectorsAtRml` / `selectorsAtRcss` + `updateHint` (a
    document of its own, `pointer-events: none`), `uied::readScenario` / `previewLabel`.
  - glTF viewer: `makeGizmos` / `drawLightGizmos`, `RigLight::hint` / `aimAtModel` / `spin`, `fileLightHint`,
    `spinLights`; `--light-hints`, `--spot-aim`, `--light-spin`.
  - Tests: changed-only 14 of 211 pass; by name 32 scenarios, `data.ui_font_covers_text`, 3 glTF unit tests pass;
    the 24 glTF screenshot tests have no references. All tests, web and Android not run.
- **2026-10-28** — **The glTF viewer on the web, `KHR_materials_specular`, environment lighting** ([DAILY_2026-10-28.md](DAILY_2026-10-28.md); not committed; the 10-26 work is committed as `be97906`):
  - Web viewer: `tools/gltf_viewer/web/shell.html` (picker + drop into `/upload/<n>/`, `jsOpenFile`), `main.cpp`
    `__EMSCRIPTEN__` parts (URL options, `webFrame`, canvas handle, `/models` list, `msaa = 0`, `TOMS_GAMMA_SPACE`
    output + clear colour), `tools/gltf_viewer/CMakeLists.txt` (web link options, preloads, `EXCLUDE_FROM_ALL`),
    root `CMakeLists.txt` (`add_subdirectory` on Emscripten), `tools/build_gltf_web.cmd`, `build_web.cmd [kind]
    [target]`, `serve_web.cmd gltf|gltf-debug`; `toms_physics` `-fno-rtti` off MSVC (`typeinfo for JPH::GroupFilter`).
  - emsdk: `D:\Work\emsdk` first in `build_web.cmd`, `build_atlas_web.cmd`, `serve_web.cmd`, `check_env.ps1`;
    `:noemsdk` skips the popup with `TOMS_NO_POPUPS=1`.
  - `KHR_materials_specular` / `_ior`: `gltf::Material` `specular`, `specularColor`, `ior`, `specularTex`,
    `specularColorTex` (sRGB); `fs_mesh.sc` F0 / F90, `F_Schlick` and `envBRDF` with F90, diffuse × (1 − max F);
    samplers 7, 8; `u_specular`, `u_matParams.zw`.
  - IBL: `assets/media/env/artist_workshop_1k.hdr` (Poly Haven CC0), `resources.json` `env.default`
    (`make_res_keys.py`); `src/core/engine/gltf_environment.*` (`loadEquirect`, `prefilterEnvironment`: 256 px
    cube, GGX filtered importance sampling, SH9; the Khronos orientation); `GltfRenderer::setEnvironment` /
    `clearEnvironment` / `Frame::environment*`, `background*`; `env_common.sh`, `vs_sky.sc`, `fs_sky.sc`
    (`ShaderProgram::Sky`); viewer Environment section, `openFile` (.hdr), `--env*`, `--background*`, `assetDir()`;
    the game's web preload excludes `env/`; `.gitattributes` `*.hdr binary`.
  - Tests: changed-only 23 of 212 pass; new `unit.gltf_environment_test`; `unit.gltf_model_test` by name passes;
    headless Chrome (SwiftShader + GPU) and D3D11 / D3D12 / Vulkan / OpenGL by hand. All tests, Android, the
    game's web rebuild not run; the 24 glTF screenshot tests have no references.
- **2026-10-30** — **Node effects, the brawler showcase, clip export, faster clip drawing** ([DAILY_2026-10-30.md](DAILY_2026-10-30.md); not committed):
  - Effects: `anim_clip.*` `NodeFx` / `FxShader` / `NodeTrail`, `fxKeys`, `trailKeys`, `fxParamsAt`, `trailAt`,
    `hasEffects`, `NodePose::first / end / clipTime`, version 4; `anim_player.*` `EffectWalk`, `nodeLayerEffect`,
    `appendTrail`, `DrawList` begin / end layer items; `render_iface.h` `LayerEffect`, `beginLayer / endLayer`,
    `setTextureFilter`; `bgfx_renderer.*` layers (RGBA16F frame buffers, views 200+, `applyViewOrder`,
    `submitLayer`, `submitComposite`, `layerBlendState`), `fs_layer.sc` (`ShaderProgram::Layer`); linear atlas pages
    (`resource_types.cpp`, `GameCanvasView`).
  - Showcase: `tools/art/make_brawler_art.py` (`pose`, `concept`, `parts`; OpenPose skeleton, Juggernaut XL +
    ControlNet union, Inspyrenet; nearest-bone cut, capsules, parent-only overlap, Telea fill under the sash, edge
    colour fix; arms and legs merged), `tools/art/brawler_rig.json`, `assets/media/atlas/brawler.*` (11 parts, linear,
    6 meshes), `tools/make_brawler_anim.py` (two-bone IK, `MIN_REACH`), `assets/media/anim/brawler*.anim`.
  - Editor: `AnimPropertiesDock` Effect box, `AnimKeyListDock` Fx / Trail columns, `anim_keys` `Channel::Fx / Trail`;
    `AnimDocument::setHeldFile`, View > Held Clip; `--render`, `--export`; `AnimExport.*` (median-cut GIF + LZW,
    APNG, PNG frames, the dialog), `BgfxRenderer::setCapture`, `GameCanvasView::renderOffscreen`,
    `bgfxHostFrame()` returns the frame number; the skin overlay batched (`vertexDot`); zh_TW strings.
  - Speed: `DrawList::submit` batches mesh runs (`Mesh::colors`), `BgfxRenderer::drawMesh` merges consecutive meshes,
    `SkinRigCache` (shared per clip + atlas set), `cachedAutoWeights`, layer bounds, reused pose buffers, `walk`
    without allocation; `toms_game --anim-crowd=N --bench`, `bgfxHostGpuMs`.
  - Docs: `docs/engine/18_NODE_EFFECTS.md` (+ zh_TW), 05 "Exporting clips" and the version 4 pointer (+ zh_TW),
    `docs/README.md`.
  - Tests: changed-only 30 of 220 pass; new `unit.anim_fx_test`, `anim.check_brawler*`, `anim.export_gif`,
    `smoke.anim_fx`; by name `unit.anim_clip_test`, `smoke.anim_skin / anim_deform / mesh / mesh_cpu` pass;
    `anim.editor_selftest` fails two checks on HEAD too; `smoke.anim`, `smoke.battle` have no references. All tests,
    web and Android not run.
- **2026-10-31** — **The battle revamp: design, prototype, R1–R5 in the game** ([DAILY_2026-10-31.md](DAILY_2026-10-31.md); design committed `e07043a`, game work not committed):
  - Design `docs/gameplay/15_BATTLE_REVAMP.md` (+ zh_TW) and `battle_editor/revamp_prototype.html`; the owner: the
    attack is the play (no Attack button, the panel a status).
  - Rules: `battle_rules.h` FeelSettings / GradeSettings / GuardSettings (`battle.json` `"feel"`, `"grade"`,
    `"guard"`); `touch_play.h` (bow, slice, circles) on combo_play's ComboResult; `weapon_play.json` `"play"` and
    `"move"`. Game: `battleFrame` (hit stop, slow motion), `feelMoment`, banners, the result, the timed guard, the
    chain, the ultimate, `battlePointer` from the session (not on `.btn`), `armTouchPlay`, `touchPlayUi`.
  - Screen: battle.rml / .rcss rewritten (guard + attack panels, banner, result, `.tp` play pieces); 38 text keys;
    the UI font rebuilt; `tools/make_battle_sfx.py` (10 wavs); settings "Reduce shaking and flashes".
  - Tests: changed-only 20 of 227 pass; new `unit.touch_play_test` and 6 scenarios pass; 41 of 42 switched-off
    battle tests by name pass (`smoke.battle` has no reference). All tests, web and Android not run.
- **2026-10-31 (later)** — **Skills and plays (doc 16) built; toms_editor removed; test switches; the design map** ([DAILY_2026-10-31.md](DAILY_2026-10-31.md); not committed):
  - docs/gameplay/16_SKILLS_AND_PLAYS.md (+ zh_TW): five reusable blocks; built: `cue_track.h`, `gesture.h`, `special_moves.h`
    (`data/special_moves.json`, key `data.special_moves`), `touch_play.h` rebuilt (Bow / Slice / Circles / Shape / Mash),
    `game_skills.cpp` (plays, moves, training). moves.json rhythm fields + `guardPlay`; battle.json `guard.mode "warn"`,
    `"plays"`, `"training"`; weapon_play.json `shapeCues`; 6 new battle effects; tests `play_blocks_test`, 9 scenarios.
  - Removed: toms_editor (src/editor/src main/editor_window/event_*, src/editor/stage, Editor/TomsEditor.cmd, the exe),
    `mpdi_convert_test`, 7 launch.vs.json shortcuts. Docs updated (EN + zh_TW).
  - Test runner: switches applied to `-L/-E` filters and the no-Python path; test_switches window: counts, All off, unsaved note.
  - Plays: per-battle random seed (`playRng_`), area kept on screen, armed after the layout is known.
  - docs/engine/19_DESIGN_MAP.md (+ zh_TW) and docs/engine/design_map/design_map.html.
  - Tests: changed-only 0 of 233 selected at the end (owner's switches); earlier 39 of 234 pass. All tests, web, Android not run.
- 2026-11-04: the ocean, the title's background, the version number (DAILY_2026-11-04.md).
  - docs/project/13_OPEN_DECISIONS.md (+ zh_TW), My Answer columns, the rule in CLAUDE.md; doc 14 §2.5, §6; Q59-Q69.
  - tools/ocean_viewer, then src/core/engine/ocean_sim.*, src/engine/src/ocean_renderer.*, src/engine/shaders/*ocean*; unit.ocean_sim_test,
    smoke.ocean_viewer, smoke.title_ocean, web.ocean_viewer; tools/build_ocean_web.cmd, serve_web.cmd ocean.
  - The title: game_session.cpp f_NextTitleBackground (localStorage `background`; save/title_background.txt), title_scene.* f_LoadOcean.
  - Version: tools/bump_version.ps1 (+ test), publish_web.cmd, publish_pages.ps1 published.flag, package.ps1, version_label.h, title.rml #version.
  - Tests: changed-only 5 of 239 pass. All tests, a full publish, the multithreaded web game, Android, a real phone not run.
- 2026-11-04, later: the glTF title on a Xiaomi Pad 6S Pro drew nothing; fixed, confirmed by the owner.
  - u_joints[128] = 512 vertex uniform vectors, over ES 3.0's 256. mesh_common.sh: 48 under BGFX_SHADER_LANGUAGE_ESSL; gltf_model.h g_iMaxJoints: 48 on web, Android.
  - web_smoke_test.mjs: fails a program over the ES 3.0 limits. shell.html: ?gldebug. src/engine/CMakeLists.txt: mesh shaders follow mesh_common.sh, env_common.sh.
  - Tests: changed-only 4 of 239 pass; web_smoke_test --gpu fails before, passes after.
- 2026-11-05: doc 17 W1-W3, combo and end animations, weapon EXP (DAILY_2026-11-05.md; docs/gameplay/17 §19).
  - play_type.h (new); touch_play.*, gesture.* f_MatchGesture, cue_track.* per-cue extra time, special_moves.*, game_skills.cpp f_FreeHit, f_PlayAnswerClip, f_ComboTier.
  - game_combat.cpp f_StartLoseMoment, f_EndClip, f_BattleSpeed; game_session.cpp list drag; main_sdl.cpp --drag, --wheel; Audio f_SetBackgroundMuted.
  - weapon_play.* comboTiers, comboKeep, ultimate, swipeCues, levelExp (f_ExpToNextLevel, f_WeaponExpForLevel); g_iMaxComboPoints removed; save "weaponExp" (reads old "weaponUses").
  - tools/art/make_hero_rig2d.py: attack_2-4, win, win_big, win_par, lose. Data: enemies.json, weapon_play.json, battle.json, items.json, special_moves.json, text.json.
  - bed_window.cpp: Levels table, weapon level, weapon EXP; bed_main.cpp --grab-weapon.
  - Tests: changed-only 17 of 253 pass. Not committed. All tests, the switched-off tests, web, Android not run.
- 2026-11-06: the battle's layout and background, painted monsters, doc 19, the trial fight (DAILY_2026-11-06.md).
  - battle.rcss, battle.rml #cells; tools/art/make_battle_backdrop.py, make_monster_rig.py; anim/battle_forest, monster_moss, map_hint; atlas/battle_forest, monster_moss; battle.particle forest_*.
  - game_combat.cpp f_UpdateBattleBackdrop, f_DrawBattleBackdrop, f_LoadBattleFxFile, f_BattleMoveToCell, f_BattleStepCell; battle_cells.h; moves.json "shape"; battle.json backdrops, cells.
  - stage.h objects."x,y".party, game_input.cpp f_PartyOf, map_objects.cpp MonsterObject::f_Render; looks.json moss; enemies.json sproutle, mossbun, thicketoad.
  - docs/gameplay/19 (+ zh_TW), docs/project/13 converted to Question, Default, Yours, Answer; the rule in CLAUDE.md.
  - Tests: changed-only 23 of 259 pass. Not committed. All tests, the switched-off tests, web, Android not run; the trial fight not yet played by hand.
- 2026-11-06: the new game's tutorial with thicketoad (DAILY_2026-11-06.md row 8).
  - battle.json tutorial; moves.json toad_lesson_line, toad_lesson_crush; text.json tutorial.*, battle.intent.toad_crush; dialogue/weapon_master.json.
  - battle_rules.* TutorialStep, BattleTutorial, f_TutorialFromJson; game_combat.cpp f_TutorialStepNow, f_TutorialGoTo, f_TutorialEvent; game_story.cpp f_TryWeapon; game_ui.cpp; battle.rml, battle.rcss #tutorial.
  - tests/scenarios/battle_tutorial_hold, battle_tutorial_steps; expect tutorialStep. docs/gameplay/19 (+ zh_TW).
  - Tests: changed-only 25 of 261 pass. Not committed. All tests, the switched-off tests, web, Android not run; sword and staff not run; not played by hand.
- 2026-11-06: the first danger's moment; the tutorial's HP lock removed; thicketoad HP (DAILY_2026-11-06.md rows 8-10).
  - battle.json cells.intro, tutorial.overrides hp 300; enemies.json thicketoad hp 150; battle.particle danger_intro; text.json battle.cell_intro.
  - battle_cells.h intro fields; game_combat.cpp f_StartCellIntro, f_BattleFrame; game.cpp the monster's rig in the moment; game_ui.cpp the pop; battle.rml, battle.rcss body.focus; game_scenario.cpp battle.hp for the tutorial.
  - tests/scenarios/battle_cell_intro, battle_tutorial_no_lock; timings in battle_cell_dodge, hit, escape, battle_tutorial_steps. docs/gameplay/19 (+ zh_TW).
  - Tests: changed-only 27 of 263 pass. Not committed. All tests, the switched-off tests, web, Android not run; sword and staff not run; not played by hand; sound not heard.
- 2026-11-07 to 11-11: the battle on a 3D stage, doc 21 B1-B2; living light; the danger close-up; fixes from the owner's play; ComfyLive (DAILY_2026-11-11.md).
  - Committed by the owner: f559ecb, fbb5cad, 3dfc13d (doc 20 effects, OGG sound), 6b4b04f (CLAUDE.md C++ program rule, tools/check_exe_dlls.py, docs/project/02 §7).
  - tools/battle3d/make_moonlit_ruins.py, simplify_gltf.py, make_stage_fx.py; assets/media/battle3d/moonlit_ruins (16.9 MB, Poly Haven CC0); battle.particle stage_fire.
  - battle.json stages3d (sky, light, ground, shadow, props with node, fires, clouds, flash, camera with danger, marks, heights); special_moves.json camera move orbit, deg.
  - src/game/src/battle_stage.* (worker-thread load, sky cache in <save>/cache, fade in, point lights); game_session.cpp (preload by floor, --battle-3d, --battle-3d-wait, win continue on any key / button, band clicks).
  - game_combat.cpp f_Battle3D* (stage row, camera: breathe, push-in, orbit, low danger shot, slow drift, shake, dim, canvas fit; marks to boxes; lights, flashes, stage fx); game_ui.cpp fallback pictures only after a failed load.
  - gltf_environment.* f_PackHalf; gltf_renderer.cpp half faces upload, no draws for zero-scaled nodes; text.json battle.continue_hint (6 languages).
  - tests: scenario battle_3d (expect stage3d, key battle3d), smoke.battle_3d + tests/golden/battle_3d.png; test_select.py tools/battle3d. docs/gameplay/21 (+ zh_TW); doc 13 Q88-Q93 answered and moved.
  - AIGamestyle/ComfyLive (not committed): Qt app, headless, language toggle, ACE-Step songs, song helpers, settings json, parameter help.
  - Tests: changed-only 10 of 271 pass; 223 selected switched off. Not committed. All tests, web, Android not run; sound not heard.
- 2026-11-11, later: the 3D stage as one .glb per model, and under 3 MB (DAILY_2026-11-11.md rows 13, 14).
  - tools/battle3d/pack_glb.py (new); make_moonlit_ruins.py pack_all, --loose, sky_jpg (SKY_WIDTH 1536), shrink_textures (TEXTURES by kind, JPG_QUALITY 80), SIMPLIFY about 3,000, FORT_TRIANGLES 5,000.
  - battle.json stages3d: .glb paths, sky.jpg. assets/media/battle3d/moonlit_ruins 16.9 -> 1.2 MB, 10 files.
  - tests/golden/battle_3d.png refreshed (1.2 % of pixels differed). Tests: changed-only 10 of 271 pass. Not committed.
- 2026-11-11, last: the 3D stage on the web (DAILY_2026-11-11.md row 15). The owner committed e1bc06f "add 3D scene" (rows 5-14).
  - main_sdl.cpp: the stage on by default in the browser (Android still off). battle_stage.cpp: std::launch::deferred without pthreads (made at the poll), the browser's sky 256 px / 16 samples, no sky cache.
  - game_session.cpp/.h: the slow-device fall-back (frames over 45 ms for most of 3 s -> the painted backdrop for the session). tools/web_smoke_test.mjs --battle.
  - Tests: web_smoke_test --battle --gpu passes on web-release-windows and web-release-mt-windows (--isolate --expect-threads=yes); the plain run passes; desktop changed-only 9 of 271 pass.
  - Committed with this report (asked by the owner); pushed.
- 2026-11-12: the 2D fighters as objects of the 3D scene; the battle screen's head blocks and top band (DAILY_2026-11-12.md).
  - render_iface.h f_SupportsWorld, f_BeginWorld, f_EndWorld (the card API of the first try removed). bgfx_renderer.* WorldGroup, f_WorldGroups, f_WorldTriangles; layers straight through and no GPU particles inside a group.
  - gltf_renderer.* f_DrawSprites (Sprites, the sprite sampler), additive SRC_ALPHA + ONE, a sort distance; f_BorrowTexture removed. gltf_model.h Material::m_bAdditive.
  - battle_stage.* f_DrawSprites (glow / exposure, runs sorted by distance); game_session.cpp calls it after the game's draw. battle.json stage "sprites" { glow }.
  - game.h / game_combat.cpp f_Battle3DSpritesOn, f_Battle3DSpriteMatrix, f_DrawBattle3DFighter, the fires in world groups; f_Battle3DHeroFeet's step away from the camera.
  - battle.rml / battle.rcss: .fhead (warn, intent, name with HP, short bar) by head_x / head_y; the target's name glows; .ftarget gone. ui_state.h UiFoe m_fHeadX/Y; game_ui.cpp (both) head positions, the bow hint under the band; text.json battle.target_now removed.
  - game_skills.cpp f_TouchArea: one band at the top. docs/gameplay/21 §4.3, Q90, §8 (+ zh_TW); docs/gameplay/battle3d/how_2d_meets_3d.html.
  - tests/golden/battle_3d.png refreshed. Tests: changed-only 10 of 271 pass; Debug built and run (after the sprites). Not committed. All tests, switched-off tests, the 2D battle, web, Android not run.
- 2026-11-13: MP3 to OGG; the 3D body scale; prompts over the hero; a special attack's power-up, charge and release; the hero knocked down (DAILY_2026-11-13.md). The owner committed 05e12a6 (the 11-12 work).
  - tools/convert_mp3_to_ogg.cmd, tools/audio/mp3_to_ogg.py (folder walk, frequency, sfx, force, no-gui, a window of choices, a list of files not smaller); ogg.py convert(), sample_rate(), MUSIC_QUALITY; test_select.py maps the .cmd (no test). docs/engine/22 §3 (+ zh_TW).
  - enemies.json thicketoad scale3d 2; game_combat.cpp f_Battle3DHeight x scale3d.
  - game_skills.cpp f_TouchArea over the hero (420 x 120, a quarter of his height over his box); game_ui.cpp the bow hint along its top, the monsters' head blocks under the title.
  - game.h Foe m_iPowerMs, m_bPowered, m_iChargeFxMs; CombatState m_iHeroDownMs; game_combat.cpp f_StartFoePower, f_UnleashFoePower, f_FoeCharging, f_KnockDownHero, the power wait in f_StepFoes, the rig's charge and fallbacks, hurt_big; inputs blocked while down (game.cpp, game_combat.cpp, game_skills.cpp); game_ui.cpp the panel "battle.attack_down".
  - battle.json feelFx specialAttack; text.json battle.attack_down (6 languages); resources.json sfx.monster_power, sfx.monster_roar; res_keys.h.
  - tools: make_monster_battle_anims.py and art/make_monster_rig.py power, charge; art/make_hero_rig2d.py hurt_big; make_battle_fx.py monster_power, monster_charge, monster_unleash; audio/sfx_recipes.json monster_power, monster_roar. Regenerated files compared: only the new clips and effects added.
  - tests/scenarios/battle_special_down (new). docs/gameplay/21 §8 (+ zh_TW).
  - Tests: changed-only 10 of 272 pass. Not committed. All tests, switched-off tests, Debug, the 2D battle, web, Android not run; sounds not heard.
- 2026-11-14: a boss's introduction; five BGM tracks, shrunk; ten critters; Settings > 3D battle; the landscape layout; Q81, Q82, Q94-Q97 and the 3D fighter view answered (DAILY_2026-11-14.md). The owner committed 0d2a6fe and ceee669 (the 11-13 work).
  - game.h CombatState m_iBossIntroMs/Max, m_iBossIntroFoe, m_iBossIntroWaitMs, m_iBossIntroFrames; f_CellIntroOn covers it; game_combat.cpp f_StartBossIntro (arms), f_BeginBossIntro (plays), the wait in f_BattleFrame (first drawn frame + startDelayMs, steps of at most 34 ms); foe fx follow the foe box (f_UpdateBattleFx). ui_state.h / game_ui.cpp (both) boss_intro, label, typed name, slide; battle.rml #boss-intro; battle.rcss the band, body.focus hides more. battle.json feelFx bossIntro; enemies.json intro + big on the 10 bosses, Vorkath intro; text.json battle.boss_label; make_battle_fx.py boss_intro; sfx_recipes.json boss_intro, sfx/boss_intro.ogg, resources.json, res_keys.h.
  - Music: game_combat.cpp f_UpdateBattleBackdrop (bossTier > the floor row > "normal"; stage_walk with no battle on a stage). battle.json music stage / normal / boss; enemies.json bossTier (mini: golem, thicketoad; stage: the 10 guards; final: demonlord_vorkath); media/music stage_walk, battle_normal, boss_mini, boss_stage, boss_final (takes 1, 4, 3, 1, 1), all six tracks re-encoded 24 kHz q1; resources.json; res_keys.h. test_select.py: audio files select scenario.battle_music*.
  - Critters: make_monster_rig.py group monster_critters (atlas, anim); enemies.json 10 critters (look critters); one per floor in F01-F06, F08-F10 and stages/stage01.json (F07).
  - Q94/Q95: game_session.cpp slow fallback removed, m_bLight; battle_stage.* Camera::m_bLight; game_settings.* m_iBattle3D (battle3d); f_CycleBattle3DMode; the settings row (game_ui.cpp, game_store.cpp); text.json settings.battle3d_*. Q96: battle.rcss landscape block; tests/golden/battle_3d.png refreshed.
  - Docs: 18 (3D fighter view postponed), 19 §4 (Q81), 20 §5 (Q82), 21 §8 (intro, Q94-Q97), engine/22 §3 (the music table, the size), all + zh_TW; 13_OPEN_DECISIONS rows removed (EN + zh).
  - Tests: new battle_boss_intro, battle_critters, battle_music_boss, battle_music_stage; battle_floor_boss 720 frames, step at 260; battle_music, battle_music_stops, battle_tutorial_no_lock expectations. Changed-only 16 of 278 pass. Not committed. All tests, switched-off tests, Debug, the 2D battle, web, Android not run.
- 2026-11-15: ComfyLive sound effects (Stable Audio Open), speech (Qwen3-TTS on a second ComfyUI), recipes and 22 examples, headless make/comfyui-stop/shutdown, ComfyUI never auto-stopped; doc engine/23 (DAILY_2026-11-15.md). The owner committed e8bbe4b and 2c0e43b (the 11-14 work).
  - AIGamestyle/ComfyLive: Workflow textToSoundEffect/textToSpeech/textToSpeechDesigned, builtIn ids, recipes (isRecipe, fromRecipe, aliases), needsSpeechServer, the seconds_total tie, fixMissingChoices by family; ComfyClient freeMemory (/free); ComfyProcess setLaunch (venv, whitelist, log), stopLocal (port -> python pid, launcher), std handles not inherited, UTF-8 env, detached early-exit watch; HeadlessServer speechServer/speechProcess_, routeForGraph, make, comfyui-stop, shutdown, which; main --make, --comfy-stop, --speech-server, --stop-comfy-on-exit (keep is the default); MainWindow speech server field, Stop ComfyUI, routing, generateWhenConnected_; ParamHelp and Translator for the new inputs; CMake iphlpapi ws2_32; README; examples/ 22 recipes.
  - Outside the repo: _comfyui custom_nodes/ComfyUI-Qwen-TTS; .venv-speech (torch 2.14.1 cu130, transformers 4.57.3, torchsde, onnxruntime); main venv + accelerate librosa soundfile sox soxr tiktoken; models/qwen-tts junction -> D:\Work\AI\models\qwen-tts (3 models); checkpoints/stable-audio-open-1.0.safetensors; text_encoders/t5-base.safetensors.
  - Docs: engine/23 (+ zh_TW), engine/22 pointer (+ zh_TW), docs/README.md row.
  - Tests: changed-only 12 of 278 pass (selected by the other work's battle.rcss and game_combat.cpp). ComfyLive --song-test pass; check_exe_dlls 46 of 46. By hand: 14 sfx, 3 speeches (Whisper), settings remake identical, --comfy-stop. Not committed. Sounds not listened to by a person.
- 2026-11-16: plan for character animation from video (doc engine/24, + zh_TW); step 1 built in ComfyLive: video graphs Wan 2.2 TI2V-5B and HyperFlow H3 Flash Q3_K_M (tests only, licence Q98), window and headless, a reference picture as the first frame, Remove background on by default, --video-test (DAILY_2026-11-16.md). The owner committed 106f95d.
- 2026-11-16 (afternoon): Qwen Image 2.1 in ComfyLive: text to image and edit from 1-4 reference pictures, six graphs (qwen, qwen-gguf, qwen-full and their -edit), models Turbo INT8, Turbo Q6_K, full Q4_K_M; GGUF loader replaced by leejet/ComfyUI-GGUF; licence research-only (Q99). The owner committed 8cb2902 (the morning's video work).
- 2026-11-16 (evening): ComfyLive: HyperFlow reference pictures to video (video-h3-ref, ref2va Q4_K_S), Q4_K_M default, First frame to video renamed; sizes snapped to the model's grid with the shape kept; full paths in logs; VramLog (peak GPU memory per run) and the size note; Delete result button (Recycle Bin); one talking-clip test through ComfyUI. Not committed.
- 2026-11-18: new battle plays: the memory blade (swipeRecall: ways shown one by one, swiped back from memory; levels in weapon_play.json recall rows) and its ultimate the Sigil Chain (swipeChain: 10 commands in 5 s; beats "when" full/partial, play "minHits"); chosen in the weapon trial (weapon_master.json, Q105); battle editor filters for setups and scenarios, setups in the Scenarios tab; doc gameplay/22 (+ zh_TW), Q100-Q107 (DAILY_2026-11-18.md). Not committed.
- 2026-11-18 (afternoon): the special attack needs 3 points, not 5, from battle.json "superPoints" (RunStoryState base super max, set in f_LoadAssets; a first-life loaded run follows it; save superMax 0 = not saved; a rebirth's halved value kept, capped). The owner committed 306c097 (the memory blade). Not committed.
- 2026-11-19: the bow's ultimate Cyclone Volley (special_moves.json cyclone_volley, replaces free_shot): play type spinCircle (TouchPlay spin, ring on the hero's head by ringY, guideFx sparks), the hero's boss-style intro beat (feelFx heroIntro, battle.rml hero class, camera pan value), a meteor shower (hits projectile/impact/flightMs/extra, f_LaunchRain, rig clip speed), "when" landed (partial needs a landed move), guard cooldown paused in a move; 7 particle effects; test drag round a circle; doc 22 §4, Q108-Q109 (DAILY_2026-11-19.md). The owner committed 0c6c8c5. Not committed.
- 2026-11-20: one rundown for every special attack (rule; sword tiger_wind, staff star_seal, monster foe intro); story revamp doc 23 (concept B + Liora, 7 ch x ~5 floors), S1 tools (rescue/startDialogue/openStore/heal actions, flag quests saved with the run, village places by home.<npc>), chapters 1-3 on F01-F15 (pool_ch01-03, 47 dialogues, 5 quests, grimoox_warden); git remote URL fixed (DAILY_2026-11-20.md). Not committed.
- 2026-11-21: story chapters 4-5 on F16-F25 (pool_ch04-05, 18 dialogues, m_c4_wyrm, buried_colossus, grey_mask, key_cells, village dwarf/archer/mira/square, notFlags in scenarios, 14 scenarios); 3D floors doc 24 + step 1: tools/stage3d/make_floor3d.py (wood look painted with ComfyUI SDXL), data/stage3d.json, game_walk3d.cpp, GameSession m_upWalkStage, painted hero on the map, --walk-3d, scenario walk_3d, Q117-Q121 (DAILY_2026-11-21.md). Not committed.
- 2026-11-21/22: 3D floors past the prototype: web 3D by default; no 2D map (floor_mesh.cpp makes each floor at runtime from its wall cells, 10 looks painted with paint_looks.py, 2D tiles/tint/toms::Camera/Settings camera row/--walk-3d removed, loading circle); Settings > View size x1-x3 (x1.5 default, walk_3d_far); event SwirlLook; 3D stairs (steps, pit, stairLights, standing signs) (DAILY_2026-11-22.md).
- 2026-11-22 (later): boss sequence (game_gauntlet.cpp: guards one at a time, 3D travel between fights, ladder #gauntlet, waiting dark shapes, no result screen between guards, hero back to idle; doc 25, Q122-Q126, scenarios boss_gauntlet_start/next); bow ultimate camera moves "behind" / "rain"; darker stair treads (stairShade).
- 2026-11-23: story chapters 6-7 (pool_ch06/07, sanctum_warden, vorkath_king, hollow_god, m_c6_mirrors, hub_home/hub_children) and the endings (e_god, e_secret, e_avenger, e_home; action "ending"; scenario counters / expect ending); S6 (news_* in 16 village dialogues, old_woman, crystal_oracle, F07 cleanup, pickup lore); boss dark reveal (f_SetWorldTint), run between fights, charge kept, bow target centred; stair signs (DAILY_2026-11-23.md). Not committed.
- 2026-11-23 (later): staff clicks 10 -> 6; "around" (hero / between / monster) for a weapon's play (weapon_play.json) and a special move's (special_moves.json): the staff round the monster, the bow between; the owner committed 47cefe4.
- 2026-11-23 (later): the web data 43.5 -> 16.3 MB: atlas pages WebP q90 on the web only (tools/web/pack_webp.py at build time, libwebp decoder, image_decode.cpp, vfs.h f_VfsWebpTwin, unit.image_decode_test), normal maps JPG, LZ4, brawler excluded; the owner committed 1438147. Not committed.
- 2026-11-25: cells only while a special comes (hideAfterMs); move "chance" + monster MP (battle.json monsterMp, enemies.json "mp", moves.json "mp"; 18 monsters with their own); the toad fixed; bow + staff ultimates "around": "center", bigger, volley_* / seal_* effects; no play before a boss intro (f_CellIntroOn); staff circleCountMs/HideMs 300; hero shout (heroVoice, sfx.voice_*, ComfyLive speech); battle editor ultimate (tick + Ultimate button). Not committed.
- 2026-11-26: battle.json stages3d to 9999 (every floor 3D); Settings test row "jump to any floor" (f_OpenStageSelectTest, no locks); borrowed looks play <clip>_<look> (scenario battle_borrowed_look); no hard-coded names: game_names.h, field_keys.h, text_keys.h (tools/make_text_keys.py, data.text_keys_up_to_date), ui_names.h, lint.game_names (tools/naming/check_names.py), doc project/12 §7; the performance checker: src/core/engine/perf.h, F4 window (every screen, Ctrl +/-), bgfx stats per view, perf_dumps/ under 30 fps for 1 s (30 s cooldown, cause dedupe), --perf-dump, doc engine/25; GameUi::f_Sync dirties only shown screens (F30 map Debug 48 -> 60 fps).
- 2026-11-27: staff circles "around": "center" + apart; data/circle_symbols.json (symbols with times, level rows; CircleSymbolTable; 24 symbols incl. letters A-V); battle editor Symbols tab (bed_symbols, curve math in bed_logic after FM79979 cCurveWithTime); the slide (circleSlide); A B C labels removed; tutorial.play_<play> + scenario tryWeapon / tutorialTextHas (tutorial_staff); UI font rebuilt (2883 chars). Committed with the report.
- 2026-11-27 (later): the long bow (long_bow: aimGrow, grow-mode aim, rings with DEX/STR, docs/gameplay/26); Taichi Spin (taichi_spin: spin anyWay/turnDamage/picture, taichi.png); data/weapon_trial.json (weaponTrial choices, {weapons}, howTo in the tutorial); boss special: no close-up at danger/power-up, the attack intro cancels the player's hold. Not committed.
- 2026-11-27 (later): the memory blade as a swipeChain (all commands at once, swipeCues circle/square by level, at most 5, cueDamage, chainMemory hides the rest after the first); committed and pushed with the long bow work.
- 2026-11-28: docs/gameplay/27 planned (Q127-Q147) and built: attack beat (game_moment.cpp, attackMoment, enemies.json attacks via tools/make_monster_attacks.py), boss rounds [1,2,4] + g_iMaxFoes 4 + boss opener, main screen (ui/main.rml, game_tower.cpp, tools/art/make_main_tower.py), climbs (data/tower_run.json, tally, half lost on death), stamina (tower_run.{h,cpp}, stamina.json). Not committed.
- 2026-11-28 (later): New Game stops at the main screen; f_StartWeaponTrial on chapter 1's first climb (run flag tower.prologue, real slots only). Not committed.
- 2026-11-28 (later): WebGPU on the web (TOMS_WEB_WEBGPU, WGSL via toms_wgsl_shaders, -sASYNCIFY, Init::fallback, bgfx patches: narrowing + GPU timer off); web_smoke_test checks WebGPU errors. Not committed.
- 2026-11-30: docs/engine/26 planned (Q148-Q157) and built: the web's core-only .data (2.88 MB), tools/web/file_plan.py + web_parts.json, web_files.json md5 list, toms::dl::Downloads (emscripten_fetch, IndexedDB /dlcache, vfs hook), md5.{h,cpp}, ResourceManager::f_RetryFailed, game_downloads.cpp (floor/battle gate, box in overlay.rml, next floor ahead), debug.json + Save/Load Debug tab, --stream-test and the stream tests. Not committed.
- 2026-11-30 (later): Settings > Download format (WebP / ASTC 8x8 / ASTC 6x6): texturec built on desktop, file_plan --texturec makes zlib-packed .ktxz copies (variants), Downloads::f_SetFormat + vfs redirect, TextureRes KTX path (IRenderer::f_LoadTextureFile), relaunch (web reload after syncfs). Not committed.
- 2026-11-30 (later): unusable download formats hidden (f_DownloadRows; none but WebP: no section), --stream-astc=off + stream.format_hidden; file_plan.py prints the ASTC encoding per page, the web build runs it USES_TERMINAL. Not committed.
- 2026-11-30 (later): the Download format on the title's Settings too (TitleScreen format rows + AskFormatChange/SetDownloadFormat/DismissFormatConfirm, Game::f_RefreshTitleFormats), stream.title_format. Not committed.
- 2026-11-30 (later): docs/gameplay/28 built: fog on every floor (fs_mesh.sc fog + seen map, IRenderer::f_SetWorldFog kinds, stage3d.json "fog", fog_seen.h, saved "fogSeen", F1 > Fog), unit.fog_seen_test, scenario.walk_fog. Not committed.
- 2026-11-30 (later): docs/gameplay/29 built: the first-person view (camera at the hero, 2 m walls, upright sprites, near/far/high cameras with sliders and the wall behind, ↑↓ step, ←→ step aside, Q/E + screen buttons turn, six screen buttons), scenario.walk_first_person. Not committed.
- 2026-11-30 (later): System > Debug: gameplay: an ImGui window over the game (jump, perf, view, camera, fog, font size), Save / Set all to default into settings.json "gameplayDebug" + "uiFontScale", debug.json systemDebugPage; scenario.menu_debug_gameplay, scenario.walk_saved_debug. Line endings put back to Git's after Python's CRLF. Not committed.
- 2026-11-30 (later): the hero drawn in first person (in front of the camera, heroHeight 1.0 / heroAhead 0.25, fades when the camera is closer than 0.8 m; Show hero / Hero height / Hero ahead saved). Progress report; committed and pushed.
- 2026-12-02: see-through walls in first person (a blended pass at alpha 0.5, a cone 2x; GltfRenderer::f_DrawSeeThrough, seeThroughAlpha / seeThroughSize); the Debug build's fps: toms_compile_shaders (-O 3 always), Game::Stage3DView (stage3d.json read once, the floor row cached), third-party /O2 in Debug (TOMS_DEBUG_OPTIMIZE_DEPS), the Events news dot twice a second (update.event_log); log/ for toms.log and perf_dumps; numpad Kp1-Kp9; assets/data/keymap.json (walk actions, f_KeyFromName shared); scenario.walk_numpad. Committed and pushed.
- 2026-12-02 (later): the mini map (docs/gameplay/29 §3b): Game::f_DrawMiniMap (seen tiles, doors, stairs, the hero, every monster / item / person / event a question mark), stage3d.json "miniMap", range in Debug: gameplay and by its - / + buttons (kept at once, f_MiniMapPress); scenario.walk_minimap, scenario.walk_minimap_zoom. Not committed.
- 2026-12-02 (later): docs/gameplay/30 built: weapon levels stored (EXP makes a weapon ready, the smith raises it: weapon_upgrade.h/.json, 30 gold x level, materials at Lv 3/5/7/9/10, keepExtraExp false), monster drops (96 monsters, 10 items), the store's Sell tab, the chapter confirm, System > give up (tally marked, all kept), the Equipment tab's every-level list (scrolls); scenario acts / battle.at; unit.weapon_upgrade_test + 14 scenarios. Not committed.
- 2026-12-02 (later): first person by default (stage3d.json firstPerson default), key doors standing (f_DrawWalk3DDoors), the blacksmith's cage on F02 (cage:<npc> tiles, CageObject, f_DrawWalk3DCages, F01 boss -> c1_smith_news, Sir Wobbles -> key_cage, c2_blacksmith with the key), the mini map's walked tiles green (m_mapWalked, saved "walked", walkedColor); scenario.walk_minimap_walked. Progress report. Not committed.
- 2026-12-03: confirm boxes centred (dialogs / main / saveload / title .rcss); the attack beat slower (battle.json attackMoment readMs 900, answer times longer; game_moment.cpp); culling of the 3D floor's objects by view and fog (view_cull.h, stage3d.json "cull", walk3d.drawn / culled; unit.view_cull_test); the floor model in pieces explained (gameplay 24 §8.1); instanced walls (f_MakeFloorGlb instanced, BattleStage::f_CullWalls on pose-key change), benchmarked, off (merged stays; §8.2). Not committed.
- 2026-12-03 (later): Settings > Graphics (docs/engine/27): graphics_options.h, GameSettings m_arrGfx ("graphics"), in-game and title rows (TitleAction::CycleGraphics; the title list scrolls), GltfRenderer offscreen target + stretch view (m_u16Views +1), simple light (no detail textures), stair-light limit, simple fog, shadows off, frame-rate cap (desktop and web), phone detection (Android/iOS, web small or coarse pointer, --phone); unit.graphics_options_test, scenario.menu_settings_graphics. The web WebGPU only (no GLES backend, WGSL only, no fallback, shell.html message); web smoke test passed on WebGPU. Progress report. Not committed.
- 2026-12-03 (later): docs/gameplay/31 built: monster behaviours by name (enemies.json / stage object "behavior", assets/data/monster_behaviors.json), the runAway brain (run_away.h/.cpp, BehaviorGrid, game_behaviors.cpp), F02's loot_runner with a treasure box, mini map "always", eased moves with a hop, home-tile status keys; untextured 3D quads unlit; unit.run_away_test, scenario.walk_run_away. The attack beat's tap judged on the press with the late half of tapWindowMs, no target change during a beat, the old combo bar hidden in the beat; Debug rebuilt. Progress report. Not committed.
- 2026-12-03 (last): the attack beat's feedback (tap on the press: perfect feel, green ring, 完美！ / miss, red ring, 太早; the dodge arrow white on a dark disc); swipes judged mid-drag, a drag leaving the picture ends at its last point; attack_holds_foe_fire (a full monster waits for the hero's attack, its hit's pause included; f_FoeReadyToFire holds the next attack; one monster's attack at a time); game_combat.cpp split into game_combat / _foes / _hero / _fx / _rig / _3d, the timing rules in toms::CombatSystem (systems/battle/combat_system.h/.cpp, unit.combat_system_test). Progress report. Committed and pushed.
- 2026-12-03 (evening): the web link fast again: -sASYNCIFY_ONLY=@src/game/web/asyncify_only.txt (WebGPU's wait path: main, f_WebFrame, Context::frame/swap/rendererExecCommands, wgpu::rendererCreate, WaitAny; wildcards), -fwasm-exceptions (root CMakeLists), SDL_HINT_EMSCRIPTEN_ASYNCIFY 0, no fsync on the web (save_system.cpp); link 55-68 s -> 18 s, wasm 10-11 -> 7.1 MB; web.smoke / smoke_mt --gpu (pass). Not committed.
- 2026-12-05: phone UI (body.phone, rcss) and held screen arrows (m_iFpPadHeld, walk_pad_hold), the event-log signature (committed 3ef24db). C++ type prefixes c/s/e: tools/naming/rename_types.py, 869 types, hand fixes (destructors, using, member pointer, sConv, leak_check, cFloatTitle style sheet), log.h macros; CLAUDE.md, project 12 §3b/§6b, memory. First person: no wall-behind clamp with showHero + seeThrough; far camera 2.65/1.35/47; f_FpCameraOfPreset (data only), f_SaveGameplayDebug saves only changes; the owner's Debug settings.json camera removed. Progress report. Committed (3ef24db, 20b70c1); the push was refused (403), not pushed.
- 2026-12-07: features as objects (CLAUDE.md rule; project 12 §8): toms::cMiniMap (systems/ui/mini_map), toms::cGameplayDebug (systems/ui/gameplay_debug), toms::cFpPad (systems/ui/fp_pad), toms::perf::cPerfWindow (engine/perf_window), toms::cAttackMoment (systems/battle/attack_moment; sCombatState::sMoment removed; events Sound/Feel/Impact/End), cItemBook / cPlayerStats / cWeaponLevels / cOwnedGear (systems/hero/item_book, player_stats, weapon_levels, owned_gear); cGameSession::f_Frame = update then render (f_ReadKeys/f_Keys*, f_ReadPointer, f_Render*); key_prefix::g_pszKeyItem (stage.h); unit tests mini_map, gameplay_debug, fp_pad, perf_window, attack_moment, inventory_objects; project 13 §1b two rows. cGame 504 -> 473 functions. Progress report. Not committed.
- 2026-12-07 (later): the game as a tree of nodes (docs/project/14): nodes/game_node (cGameNode, cNodeTree: Discard/Keep, f_Hold, switch/open/close, release unused), nodes/main_screen_node (cMainScreenNode; main screen members out of cGame), nodes/battle_node + battle_state.h (cBattleNode owns sCombatState, combat system, attack beat, special moves, cell rules, touch settings, particle file, backdrop), nodes/stage_node (cStageNode owns the floor, map objects, roamers, run-aways, fog/walked tiles, sStage3DView, mini map, fp pad); cGame keeps references with the old names, f_SyncNodes each frame; toms::node / scene / boss_tier names; unit tests game_node, main_screen_node, battle_node, stage_node; game.h 2,250 -> 1,943 lines; project 13 §1b rows. Progress report. Committed.
- 2026-12-07 (last): src/core/game/systems/ sorted by kind (battle, plays, hero, floor, story, tower, ui; 113 files by git mv); include folders per kind in src/game/CMakeLists.txt; paths updated in tests/CMakeLists.txt, test_select.py, CLAUDE.md, data notes, docs; project 12 §8, project 14 §7.3. Progress report. Committed.
- 2026-12-07 (bump): walking into an NPC talks and the hero stays put (cNpcObject::f_BumpBeforeStep, f_Talk, f_Caged; Enter talks beside it); every monster fought from beside it (cMonsterObject::f_BumpBig without the big-only check, no second fight after a roamer's turn); scenario.walk_bump_npc, scenario.walk_bump_monster + test_select rule. Progress report. Committed.
- 2026-12-07 (state groups): text_keys.h one namespace per key group (toms::BATTLE_TEXT::g_pszWordParry; 44 groups, ev_* in EV_TEXT; tools/make_text_keys.py; 565 uses in 25 files; project 12 §7). cGame's loose members grouped into 13 structs in src/core/game/core/state/ (m_oData, m_oTuning, m_oBView, m_oWalk, m_oTravel, m_oTower, m_oDlg, m_oShop, m_oMenuState, m_oSave, m_oScenario, m_oPreviews, m_oSprites; ~2,450 uses rewritten by script; using aliases for the moved types); game.h 1,943 -> 1,579 lines; project 14 §8. Release builds; changed-only 0 of 413 (all 259 selected tests switched off): the game has not been run since. Progress report. Not committed.
- 2026-12-07 (mover + bus): toms::cHeroMover (systems/floor/hero_mover.h/.cpp) owns held arrows, click-to-move route and its target plate; talks on cGame::m_oBus (new, per game, before the nodes): sends sHeroStepAsked, listens for sFloorLeft (core/game_events.h, published by f_LoadStageNow); unit.hero_mover_test + test_select rule; project 14 §3b. Release builds; changed-only 1 of 414 passed (walk scenarios switched off). Not committed.
- 2026-12-07 (split plan): game.h split written down as an open job (project 14 §9, EN + zh_TW): ~520 cGame functions in 24 .cpp into five areas (battle, walking, UI, events and story, systems), the objects each becomes, five steps per move; project 13 §1b two rows (order: walking first; floor objects as friends). No code changed. Progress report. Not committed.
- 2026-12-08: game.h split into systems (project 14 §9.1): core/game_types.h (pre-class content + cGame's nested types in toms); systems cGameArt (art/game_art), cHeroProgress (hero/hero_progress), cOverlays (ui/overlays.h), cFileGate (ui/file_gate), cFloorRules (floor/floor_rules*), cBattleSystem (battle/battle_system* 9 files), cWalkView3D (floor/walk_view3d*), cStorySystem (story/story_system*), cGameUi (ui/game_ui_system* 6 files), cPreviews (art/previews); each sData of references, made in game.h; signals on m_oBus answered by f_AnswerGame/Floor/Battle/Story (game_input.cpp); shared signals sProgressChanged, sNotify, sSaveAsked, sFlushSaveAsked, sTitleAsked, sStagePathAsked; 15 core/game_*.cpp deleted; game.h 1,584 -> 822; cGame .cpp ~13,000 -> 2,369 lines; unit.overlays_test + test_select rules; CLAUDE.md bullet; project 13 §1b row removed. Progress report. Not committed.
- 2026-12-08 (battle turns): the hero's attack bar (cooldown, charge, stamina) fills on through a monster's attack (cCombatSystem::f_HeroFillsInPause + sCombatTiming::m_bFoePause; cBattleSystem::f_StepHeroBarInFoeAttack in a monster's hit pause, and in its attack beat via sCombatState::m_iFoeAttackDt; no arming in a beat); a monster's special warning (danger cells, cell intro banner, power-up) does not start in the hero's attack: its clock counts on to full, then warning, then it strikes after the power-up (f_StepFoes); ultimate button gray + tap refused when the hero may not attack (cBattleSystem::f_SuperUsable, ui super_off, #super-btn.off). Release builds; changed-only 2 of 415 passed (combat_system_test and battle scenarios switched off). Progress report. Committed with the systems split.
- 2026-12-08 (evening, commit 02c3c6c): the Dragon Quest damage pipeline built (toms::cDamageFormula, battle.json damageFormula, unit.damage_formula_test; doc 32 §9.5, Q176); the DQ monster dictionary (tools/reference/fetch_dq_monsters.py, make_dq_monster_html.py: dq_monsters.html table + dq_monster_sprites.html grid, 中文/English; sprites as links only). Committed.
- 2026-12-09 (bosses): five chapter bosses on F05/F10/F15/F20/F25 (gearjaw, thornveil, hexwhisker, cragmaul, hoardmaw) in place of gravewarden, chronoknight, grimoox_warden, buried_colossus, grey_mask: enemies.json (attacks with "clip"), moves.json specials, looks.json, text.json, stage X tiles, story.json + ch_05.json; art by tools/art/make_boss_concept.py (ComfyUI, picks, 32 px map sprites) + make_monster_rig.py (BOSS_ATTACKS, 11 clips each); atlases repacked. An attack's own clip: sAttackMomentState::m_strClip -> sCombatState::m_strMomentClip -> f_FoeLook/f_SetFoeRigState (falls back to attack); unit.attack_moment_test checks; make_monster_attacks.py keeps attacks with a clip; test_select rule for DQReference. Release builds; changed-only 0 of 416 (switched off); hidden scenario runs by hand pass. Not committed.
- 2026-12-09 (monster pages): tools/make_monster_sheet.py -> docs/gameplay/monsters/stage_monsters.html + stage_monster_sprites.html (70 floors, 99 monsters, 343 rows; categories, filters, record with stats/MP/special/attacks/moves/drops/floors; sprites embedded; 中文/English); docs/README.md row; test_select rule (no test). Checked in headless Edge, both languages. Progress report DAILY_2026-12-09. Not committed.
- 2026-12-12 (magic): docs/gameplay/33: 4 elements x 5 spells (magic.json by tools/make_magic.py; text 6 languages; enemies.json "magic" resist/int/spells for 74 monsters), toms::cMagicBook (magic_book.h, unit.magic_book_test), battle_system_magic.cpp (spellbook, spell hits, monster spells via f_PlayBattleFx/f_PlayFoeSound, poison both sides), game_ui_system_magic.cpp + battle.rml/rcss (#magic-btn, #magic-book, MP bar), 116 effects (make_magic_fx.py), 8 OGG (make_magic_sfx.py), hero MP in cHeroProgress + saves. Owner answers Q178-Q184 -> doc 33 §9: poison can knock out the hero (f_StepPoison lose moment); MP back by walking only with staff/wand (walkRegen.weapons), potion_mp 30 MP (items/store/casters' drops 15 %), mana_spring item type "spring" (cItemObject::f_OnTouch, never used up; stage editor lists it), "restoreMp" story action; 2 sprites, atlases repacked (290). Release builds; changed-only 9 of 422 passed (scenarios magic_cast_thunder, magic_foe_poison, magic_mana_spring, magic_walk_mp_staff/_bow). Progress report DAILY_2026-12-12. Committed and pushed.
- 2026-12-13 (monster pages + magic): tools/make_monster_sheet.py reads magic.json (f_Magic: resist by element, INT and its cut, spells with share/power/poison); moves' shares scaled by the spells' share; table INT + Magic columns, 魔法 side group + select (weak/resist/immune/casts), INT range, search spell names, CSV int/resist/spells; drops show potion_mp. Both pages rebuilt; checked in headless Edge (no errors). docs/README.md row. No test (test_select: no test). Progress report DAILY_2026-12-13. Committed and pushed.
- 2026-12-13 (auto-play, doc 34 A + B): DQ3 HD-2D monster numbers and hero level table; `cAutoPilot`, the F7 Auto-play panel, offscreen `--sim` runs into `log/autoplay/`, `autoplay_results.html`; 7 profiles run (70–100 % finish in 32–56 game min). changed-only 11 of 424 passed. Committed and pushed.
- 2026-12-14 (auto-play, doc 34 C-G + Q198): 8 bosses on the DQ3 boss curve, pages again; --sim no-draw seeded (f_AutoSeed, cBattleSystem::f_SetRollSeed), grant, --sim-seed/--sim-draw, tools/balance/run_profiles.py; cRunRecord (run.sqlite, toms_sqlite), cRunReplay (--replay bar, jump = restart + fast-forward, divergence, --replay-check), cMonsterTuner (F9, Save to enemies.json + adjustableParameters.json), F7 Replay button; make_autoplay_report.py + balance_targets.json; challenges (sAutoThing/sEntity m_bChallenge, result "challenges"), missions startOnFloor/autoClaim, treasure_imp F12 (treasureRun), mini map quest "!"; tests sim.autoplay_repeat (+replay), tools.autoplay_report, scenario.walk_treasure_quest; 21 runs (doc 34 §12), Q199-Q201 added; changed-only 16 of 429 passed. Not committed.
- 2026-12-14 (replay browser, doc 34 §6.5): cReplayBrowser (systems/auto/replay_browser.*: folder typed or Windows dialog, filter, speed x0.25-x32, double-click plays), --replay alone / folder of runs opens it, tools/balance/replay.cmd, F7 Replays...; cRunReplay speed slider, floor labels, draggable playhead (snaps to marks, jumps on release), Space/Left/Right/+/-, Runs... back to the list; unit.replay_browser_test; changed-only 17 of 430 passed. Not committed.
- 2026-12-14 (replay UI x2): replay list and bar drawn at x2 (replay_ui_scale.h: font, padding, scroll bars, tooltips; f_SetUiScale); bar in two rows; changed-only 17 of 430 passed. Not committed.
- 2026-12-14 (battle editor tools, doc 34 §6.6): bed_play_tools.* (Replay tab + bar + draggable timeline, Tuning F9, Auto-play F7), viewport replay mode (1280x720, no 3D, no story), cGame::f_SetHostTools/f_TuneFrame/f_AutoPanelFrame/f_ReplayCtl, cAutoLaunch::f_SetGameExe, debug.json f7/f9 off, battle_editor --replay/--replay-check/--replay-shot/--muted; MSVC 14.52 update: cache linker entries, cmake/msvc_has_include_next.h for bimg_decode; editor replay-check same way; changed-only 17 of 430 passed. Not committed.
- 2026-12-14 (replay jumps off screen, doc 34 §6.7): cRunReplay::f_DrawJumping (waiting circle + progress), cGameSession::f_RenderJumping (no game drawn, muted, 100 ms of updates a frame), --replay-at=, in-game tuner follows f9TunePause; Q202 (saved states) added; changed-only 17 of 430 passed. Not committed.
- 2026-12-14 (faster replay jumps, B of Q202 "B then A then C"): sAudio::f_SetSkipSounds (no sound started in a jump / offscreen run; music started when it ends), battle.json "music" read in place each update, cBattleSystem::f_SetNoVisuals (backdrop, fx, braziers); main_sdl: --sim / --replay-check count as background, --replay-check=<run> short form; 45 min jump 2.77 s -> 0.66 s; replay-check of 3 older runs same way. Not committed.
- 2026-12-14 (saved states, A and C of Q202): run_states.h/.cpp (cRunStates, f_Diff), core/game_states.cpp (f_StateQuiet/Capture/Restore/MaybeMake/MaybeKeep, replay checks), run.sqlite `states` table, cRunReplay::f_SeekTo from a state + f_RestoredTo, roamer/run-away f_StateJson/f_SetState, state_key names; bow combo count in the state; --replay-check compares states, --replay-check-states, --replay-at list; f_Load keeps the bar's callbacks; 45:00 jump 643 -> 118 ms (A), 580 -> 26/7 ms later jumps (C); 9 runs 0 problems both checks; changed-only 18 of 431 passed. Not committed.
- 2026-12-14 (auto-play shown/hidden, help, Release crash): battle editor Auto-play "Show the runs" (cAutoLaunch::f_Launch l_bShow -> toms_game --autoplay-quit, silent, closes at its end) and "?" -> docs/gameplay/balance/autoplay_help.html (EN/中文); battle_editor add_dependencies(toms_game) + no folder when the game exe is missing (the owner's Debug editor had none); MSVC 14.52 miscompiled std::min(std::max(..)) in f_DrawBattle3DFighter (crash at the first 3D fight's monster) -> plain values, 4 other nested min/max by value; crash_report.* (call stack to run.log / log/crash.log, quiet asserts in scripted runs); changed-only 12 of 431 passed. Not committed.
- 2026-12-14 (results "(running)"): cAutoPanel::f_State (Running: ours not ended or files written < 30 s; else NotStarted / Stopped) in the battle editor's and the game's results, why in "How it stopped", rescan every 5 s while one runs; unit.auto_pilot_test checks it; changed-only 12 of 431 passed. Not committed.
- 2026-12-14 (Auto-play tab steps): f_TuneFrame range-for over a destroyed json temporary (Debug crash, monsters with resists) -> local; cAutoPlayTab rewritten as 4 steps (what / which player / how fast or how many / Start with a button that says what it does), Open folder, unfinished-runs prompt (Run again / Delete / Keep, once a session), zh_TW translations (78), --auto-tab-shot; help page + doc 34 6.6 updated; changed-only 12 of 431 passed. Not committed.
- 2026-12-14 (progress report): owner's not-done list W51 Replay selected does nothing, W52 report html from ticked runs, W53 one player choice per run (step 2 grows with Runs); DAILY EN/zh Not done yet + PROGRESS_REPORT Next Step.
- 2026-12-16 (W51-W53): Auto-play results: f_PickedRow (selected, else only ticked), ticks + selection kept by folder in f_FillResults, "Report of ticked" (cRunReport -> make_autoplay_report.py --runs -> report_ticked.html), cRunPlayers (a player a run), steps 2/3 swapped, bed_auto_parts.*, test battle_editor.auto_tab.
- 2026-12-16 (live run logs): run_progress.* (progress.txt: floor / clear / stop, written at once), bed::cRunLogs under the steps, f_ReadRun finished only with a stop, bed::cNoWheel on the three play tabs, --auto-tab-go; unit.run_progress_test; changed-only 20 of 433 passed.
- 2026-12-16 (650-line files, light headers; rule doc project 15, CLAUDE.md): engine/{gltf,anim,particle}/, bgfx_renderer/, gltf_renderer/, main_sdl/, game_session/, game_ui/, game_ui_system/ (cBattleUi, cTouchPlayUi, cTitleUi, cScreensUi, cSystemPageUi, cPlayerMenuUi), battle_system/, story_system/, walk_view3d/, auto_pilot/, map_objects/, game_scenario/; game_types.h gone, core/game_fwd.h + engine/json_fwd.h; play time counts (ms carried over); old/new exe compared: 72 scenes pixel-identical, 2 seeded climbs the same; changed-only 20 of 433 passed. Web/Android not built.
- 2026-12-16 (editor files split): src/editor/src/{bed_window,bed_play_tools,bed_symbols,uied_window}/, bed_text.*; old/new editors compared on every tab (data, widgets, pictures the same); release + debug build; changed-only 20 of 433 passed, editor self-tests switched off.
- 2026-12-16 (cGame by pointer): game_parts.h unique_ptr + reference per system, game_parts.cpp makes them, game_calls.cpp the hosts' calls; sWalkView3DData::m_fWalk3DTile by value (was a reference to a constexpr: dangling, floor sprites vanished); 71/72 scenes, 3 seeded climbs the same; changed-only 20 of 433 passed.
- 2026-12-16 ("drawn" scene check): cMapObject::f_Drawn, cMapFloor::f_DrawnCount, expect "drawn" in scenario_check.cpp; walk_3d / walk_minimap / walk_fog use it and are switched on; FLOOR_DRAWING in test_select.py; fails with the bug put back. Changed-only 23 of 433 passed.
- 2026-12-18: DQ3 strength order (model.json mapping.strength), skill picker Q37 (skill_picker.*), greatsword Q59-Q63 (weapon_play.json recall), locked chests Q32 (chest_book.*, floor_rules_chests.cpp, chests.json, pool_chests.json, make_chests.py), auto-play quick checks (until, chestKeys, pause, x0.25-x32, quick_check.cmd, sim.autoplay_target, editor Take turns), important news as dialogs (announce.*, sAnnounce); changed-only 32 of 443 passed; committed and pushed.
- 2026-12-19: notice dialog at the bottom (dialogs.rcss), gauntlet pays once at the boss (sGauntletState m_iGold/m_iExp, Q124), weapons built from a material (store_build.*, unlockWeapon, sWeaponBuildAsked, make_weapon_unlocks.py, pool_weapon_unlocks.json, 6 monsters F09-F31, ownedGives), enemy tint/scale3d (cFighterView::f_SetTint, map_builder, fs_mesh.sc sprite emissive); changed-only 33 of 447 passed; committed and pushed.
- 2026-12-20: GDD wiki (tools/gdd/make_gdd.py, docs/gdd, data.gdd_up_to_date); trial offers bow/wand/twin daggers ("offered": false); damageFormula.weaponScale 0.45 (f_WeaponHit); animation sets (anim_set.*, .animset, cCharacterRig heldFar/hand_far, AnimSetView/AnimSetMenu, make_hero_set.py, 9 weapons + sets, old hero_<weapon> removed); clip blend 0.1 s (cPoseCache::f_BlendFrom, screen-turn short way), TURN/SWAP_TURN, f_PosesNow keeps changes for the draw; --anim=<set>#a,b,c; changed-only 30 of 458 passed; committed and pushed.
- 2026-12-21: Q221 store builds need several items (store.json "needs", make_weapon_unlocks.py, sStoreBuildNeed, store_build_short/_buy); staff + bow poses painted (make_hero_poses.py --empty-hands/EMPTY_WORDS, make_hero_set.py PAINTED), changed-only 32 of 460 passed, committed 5474e88; web "Script error" on F02: cCanvasFontEngine dropped its text textures mid-text, now in f_BeginFrame between frames, both web builds checked in Chrome; then the web's glyph atlas (cGlyphAtlas, R8 pages, fs_rml.sc u_rmlParams.z), changed-only 21 of 461 passed ; every popup centered, talk / mini-game / boxes wait for a news dialog's OK (cOverlays f_NewsOpen, f_TalkShown; notice_then_talk), changed-only 24 of 462 passed; web page published, version 37 (4fa8a42); the knife waiting after the tutorial not reproduced, closed by the owner.
- 2026-12-21: dungeon tower D1-D4 (docs/gameplay/38): cMazeMaker, cMazeFiller, cDungeonRun, cMazeLab (systems/dungeon), smooth walls (wall_outline, floor_mesh), cameraYaw 45 + 8 directions (hero_mover), packChase, rows of fights (f_PacksNear, f_StartPacks), elites, treasure room; the tower on the main screen (tower_run.json "dungeon", fromFloor/list), 10 floors, bosses 5 and 10, saves (run save "dungeon"), pool_dungeon events, story map M01; dungeon_run_test, walk_maze_* and walk_dungeon_* scenarios; changed-only 41 of 478 passed; web page published, version 38 (ea17d90); D5/D6 on the owner's word.
- 2026-12-23: mini map on/off (settings "miniMap" "on", walk_minimap_toggle), web colours (f_SolidForScreen, fs_mesh.sc u_uvRotation.y), changed-only 5 of 479 passed; one file per event (event_files.*, assets/data/events/<folder>/, "pickup", categories.json), 89 events removed, story_flow.* + StoryGraph/EventStory tab, orphan check (event_places.*), HTML event editor retired, changed-only 53 of 480 passed; 3D town plan docs/gameplay/39 (Q240-Q245); tools/model3d (make_model.py, lighten.py: building 6000, creature 3000), docs/engine/28, glTF viewer with several models (extra_models.*, gltf_pick.*; gltf_pick_test, gltf_side_by_side passed); UniRig in D:\Work\AI\UniRig (local/rig.py; flash_attn replaced by local/flash_attn): Thicketoad 14 bones, body bends, hands joined to the belly; repainted with its arms apart: 53 bones, tools/model3d/arm_weights.py frees the collar and back; category list in the event editor (core/event_categories.*, CategoryPanel, EventCategories.cpp, --cats=), changed-only 55 of 482 passed; 3D hero trial (make_hero_3d.py, hero_blender.py, hero_poses.py, lighten.py --detail --face; hero_3d.glb 14,000 triangles, 28 bones, 27 clips, docs/engine/29), not in the game; not committed.
- 2026-12-23 (later): Q246-Q248 answered; 3D fighters: tools/model3d/make_actors_3d.py -> assets/media/actors3d (models and clips apart), data/actors3d.json, systems/actors (cActorBook, cActorModels, cActor3D, cActorCast, fx_place), battle_system_actors.cpp, cWalkHero3D, tools/actor_editor + Editor/ActorEditor.cmd; actor3d_test, actor_editor_selftest, battle_actors_3d; a 3D fighter's clip runs on through a beat and an introduction (m_iActorDt); Changed-only: 74 of 75 (of 485) passed, the new 3D fight test after a correction to the test; 404 selected tests are switched off.
- 2026-12-23 (web): 3D fighters on in the web build (app_start.cpp), actors3d/** downloadable, file_plan.py reads actors3d.json into gear/<weapon> and foe/<monster>, cActorModels::f_RetryFailed, cFileGate::f_AskWornWeapon, f_ResourceMissing silent for a file on its way; both web builds pass web_smoke_test, published as version 39; +5.3 MB until the first fight, no fps cost on an RTX 4070; changed-only 37 of 38 (of 485), walk_dungeon_boss timed out and passed alone; not committed.
- 2026-12-23 (after v39): Q211 cancelled, Q212-Q214, Q249, Q250 answered; fight files read ahead (cActorCast::f_Ahead/f_StepAhead, sFightSoon, cFileGate::f_AskAhead), 2D views and painted backdrop only when shown (f_ActorSoon, f_LoadPaintedBackdrop), tools/web/pack_glb.py (web_parts.json "pictures"): first-fight pause 397+164+94 ms -> none over 40, 12.5 -> 11.0 MB until it; changed-only 39 of 485 passed; not committed, not published.
- 2026-12-23 (town): systems/town: cTownPlan, cTownCamera, cTownView (data/town.json, main_town, view button), then the people (docs/gameplay/40): cRescueBook + sTownPeople (data/town_people.json), cTownWalkMap (half-metre cells, roads cheaper), cTownFolk, cTownCrowd; "people": N in town.json = the town grows at 4 and 10; town.met.<id> flags; battle_stage.cpp: two floor pieces alike share one model (a crash); town_test, town_folk_test, main_town, main_town_people; changed-only 59 of 489 passed (270 selected are switched off); not committed.
- 2026-12-24: town: gifts, 14 requests, three 3D people (folk_clips.glb), cTownLabels, seven window sizes; bosses in 3D (docs/engine/29 §10): paint_bosses.py, make_bosses.py, boss_poses.py, person_blender.py (missing bones, solid heads), 16 models for 28 bosses, four weapons apart, battle_boss_3d; Q251-Q255 answered, Q256 and Q257 open; changed-only 62 of 492: 61 passed, the new battle_boss_3d looked too early (frame 90, now 200) and passed alone after that (270 selected are switched off); not committed, not published.
- 2026-12-24: Q256: Tobi and the blacksmith (folk_blacksmith.glb, new) in 3D, baker and Mira painted again, to compare (Q258 open); Q257: two designs of each of nine bosses painted (make_boss_concept.py, paint_bosses.py), picks open; changed-only 62 of 492: 61 passed, main_town_gift still expected the three old 3D people, corrected and passed alone (270 selected are switched off); not committed.
- 2026-12-24: Q257 decided by Claude at the owner's word and built: nine more boss models (golem, slime_king, bat_matron, skeleton_scholar_boss, wraith_choir, twin_golem, traitor_captain, bell_warden, inner_qingxiao), all nine fights checked; person_blender.py: small bones beside the spine (wings); changed-only 62 of 492 passed (270 selected are switched off); not committed.
- 2026-12-24: town: + and - buttons (main_town_zoom, both views), walk limits drawn in and the whole-town view framed on them (the hero never off the picture), loading: gltf_environment / stb_image optimised in Debug (src/game/pictures), six sky faces in parallel, the town's own stage loaded ahead on the main screen; debug first opening 7.2 -> 1.0 s, release 0.9 -> 0.4 s; changed-only 64 tests passed (298 selected are switched off); not committed.
- 2026-12-24: daily report; everything since 5eae4ff committed and pushed (AIGamestyle and DQReference left out); web still version 39.
- 2026-12-24: decision planner: docs/project/16 (EN + zh_TW), 99 questions closed (the owner 8 through 8 questions, Claude 61, 30 kept as built), 6 left in doc 13, answers written in the linked docs; local skill .claude/skills/decision-planner; not committed.
- 2026-12-24: plan for a battle by commands (Attack, Defend, Magic, Item): docs/gameplay/41 (EN + zh_TW), Q259–Q264 in doc 13; docs only, nothing built, not committed.
- 2026-12-24: battle commands step 1 (docs/gameplay/41; Q259–Q264 answered): the menu (Attack, Defend, Magic, Item), choosing a monster, potions and Defend in the fight, monsters wait for the command; the old Magic, Skills, ultimate and gear buttons removed; changed-only: 66 of 495 tests passed (257 more selected ones are switched off); not committed.
- 2026-12-24: 3D bow turned the right way in the hand (actors3d.json hero_bow "turn"), its pull plays once and holds, only after Attack is chosen; unit.actor3d_test checks both; changed-only 66 of 495 passed; not committed.
- 2026-12-24: doc 41 step 2: the camera behind the hero for bow, staff and spells (battle_shots.*, battle_system_shots.cpp, battle.json "commands" "shoot", weapon_play.json "approach"); the play waits until the camera is still; hero box follows his feet; tests battle_shot_bow/_back/_group; not committed.
- 2026-12-24: doc 41 step 3: close weapons jump to the monster and back (hero_approach.*, battle_system_approach.cpp, the view beside them, battle.json "commands" "jump", sword clips jump_in, land, jump_back); no monster attacks until he is back; scenarios battle_jump_sword/_back/_ultimate/_2d; changed-only 75 of 504 passed (260 more selected ones are switched off); not committed.
- 2026-12-24: doc 41 step 4: the lesson follows the command menu (battle.json tutorial "menuText"), auto-play picks commands, potions, ultimates and spells (auto_pilot_command.cpp; recorded and replayed), attackGapScale 2.0 -> 1.5 after the balance runs (doc 34 section 13); scripted runs of the game have no visible window (--show-window shows it); changed-only 75 of 504 passed (260 more selected ones are switched off); plan engine/30 for the low-poly look; Q265-Q269 open; not committed.
- 2026-12-24: low-poly look L1 + L2 (doc engine/30 section 8; Windows): Smooth edges option (4x/2x/off), fighters keep normal maps with simple lighting, cMeshRefine rounds the Thicketoad at load, painted look (rim, soft) on the Thicketoad and the bow hero; smoothing the 14,000-triangle hero shows nothing, so it is off; level line lowered (Q266); tools/build.cmd now reports a failed link; not committed.
- 2026-12-24: web: black screen after a phone turned, fixed (app_input.cpp): on a CSS size that is no whole number SDL left the canvas a pixel off the depth buffer and WebGPU refused every frame; reproduced in Chrome with a 0.4 px smaller canvas; tools/web_smoke_test.mjs now turns the page. Built and tested locally, not published; not committed.
- 2026-12-24: Capling, Mittenpip and Bonekit fight in 3D with 800 triangles, rounded to 12,800 at load (doc engine/31; tools/model3d/make_low_poly.py, mon_*.glb, actors3d.json); cost measured on the RTX 4070; 300 triangles break Bonekit; Windows only; not committed.
- 2026-12-24: Bonekit's mouth repaired (`chin` in make_actors_3d.py, person_blender.py `solid`: the chin and collar follow the head, not an arm); unit.actor3d_test and tools.actor_editor_selftest passed; daily report extended (EN + zh_TW); not committed.
- 2026-12-24: committed f1e3fd6, pushed; web_parts.json leaves the town's people (actors3d/folk_*) out of the web (8f98d2b); web version 40 published and checked online; Chrome: 3D fights with Capling, Bonekit, Gearjaw without errors.
- 2026-12-24: painted light (rim 0.6, soft 0.7) on every 3D fighter: set at "hero" and "boss" in actors3d.json, inherited by the rest; before/after pictures of all 25 boss models and the sword and staff hero looked at; not committed, not in web version 40.
- 2026-12-24: web "2D by default" looked into: a new game is 3D with bow, wand, sword at any line speed; 2D were the painted main screen, the twin daggers and the war hammer. Twin daggers now 3D; the 3D town on the web as a part of its own, downloaded when opened (stream.town, docs/engine/26 §4.7); a 3D file asked for before it arrived is never read (actor_models.cpp); colours of the three low-poly monsters matched to their paintings (match_colours.py). Web built and looked at in Chrome; published as version 41 (gh-pages 7066521); the source is not committed.
- 2026-12-25: 77 low-poly models for the 79 common monsters, 117 of 117 monsters in 3D (docs/engine/31 §5); packed models, two download qualities asked before the first download, ASTC where smaller (docs/engine/32); double HP for the normal monsters above F20 (docs/gameplay/34 §2.3, Q274 open); title holds its downloads until the quality is chosen (cDownloads::f_Hold), late music retried (sAudio::f_RetryMusic); web built and looked at in Chrome; not committed, not published.
- 2026-12-25: Q272 yes: web release presets built with -Os; Q274 yes: vampire bat back to 141 HP (model.json hpAbove except), 36 of 42 auto-play climbs reach the end; not committed.
- 2026-12-25: floors that differ (doc gameplay/44): a sea round each floor, pools, raised tiles, palettes, small things, items in closed boxes that open, seven figures that answer, monster moods; all from stage3d.json "scenery" (only the picture, no rule); cFloorScenery, cFloorProps, floor_relief, stage_scenery; unit.floor_scenery_test, scenario.floor_boxes; Windows only; not committed.
- **2026-12-26** — **Camera levels, map icons, stairs** (docs/gameplay/45): the walking camera close / normal / far /
  whole floor or automatic (button, wheel, G), a new floor shown whole first; the mini map draws each thing by its kind,
  dimmer while in the fog; stairs with a board, a light and a mark at the map's edge. Windows only.
- **2026-12-26** — **A gate of two tiles is one gate**: one key opens it whole, it is drawn as one door (door_gate.h).
  **Web:** the sound device stops while the page is hidden or has no focus (built, not published).
- **2026-12-26** — **Save / load in portrait**: the panel fits a phone held upright (it ran off the right edge).
- **2026-12-26** — **A used item says the new numbers** in a green toast, from the bag and in a fight (item_said.h).
- **2026-12-26** — **glTF viewer: animations from another file** (docs/engine/08 §4, gltf_clip_import.h): the bosses, monsters
  and the hero move in it; Import animations... for any other file. Editor/GltfViewer.cmd starts the newest build.
- **2026-12-26** — **A material for each part, a trial on the Gearjaw and Vorkath** (docs/gameplay/42 §5.1; metal_parts.py, `"shine"`): brass, enamel, gold,
  glass eyes, baked shade, a lamp for metal to reflect.
- **2026-12-26** — **All 25 bosses have a material for each part, and battles glow** (docs/gameplay/42 §3.1, §5.1; `"finish"` in battle.json, `glow` in metal_parts.py);
  a fighter with glowing parts keeps its basic light; one bright spot's glow has a limit.
- **2026-12-26** — **Text that can be read** (docs/gameplay/12 §4.3): nothing under 17 units, sharp on big screens, a text size in Settings,
  the debug windows follow it.
- **2026-12-26** — **Modern town V1–V3** (docs/gameplay/39 §9.7–9.9): late sun, glow, haze; contact shading, sun shadows in 3 areas; one finished
  corner (ground_mesh.h, grass_field.h, tools/town/make_ground.py, make_buildings.py). Settings > Graphics: a row for each. V3: 0 of 534 tests ran (switched off).
- **2026-12-26** — **The hero's 3D model made again** (docs/engine/29 §3; tools/model3d/make_hero.py); metal models no longer nearly black with simple lighting.
- **2026-12-27** — **Close camera and target cards** (docs/gameplay/41 §5b; foe_closeup.h); **the map on half the screen** (29 §3b; mini_map.h);
  **the whole floor only once cleared** (45 §1; cFloorRules::f_FloorCleared).
- **2026-12-27** — **Controls screen** (docs/gameplay/46; controls.h, controls_screen.h, key_finger.h, app_gamepad.cpp): keys, gamepad, touch, swipe
  direction. The web's quality question once (not built for the web). Changed-only: 8 of 542 passed.
- **2026-12-27** — **The town's V4** (docs/gameplay/39 §9.10; tree_field.h, make_trees.py, paint_buildings.py): 16 new buildings and things, woods, mountains,
  17 more people in 3D; texture copies made while loading (gltf::f_MakeMips), lighten.py --thin. Changed-only: 8 of 542 passed.
- **2026-12-27** — **A weapon's Info button** (docs/gameplay/30 §1c; weapon_info.h): next level's needs, ultimates, every level, group magic; F / gamepad X.
  Changed-only: 10 of 544 passed.
- **2026-12-27** — **A floor without a boss is cleared at its stairs up** (45 §1; f_NoteStairReached); **the town locked on the web** for its download
  (town.json webLocked; engine 26 §4.7). New scenario.walk_minimap_stairs. Changed-only: 11 of 547 passed.
- **2026-12-27** — **Qingxiao, the magic knife** (docs/gameplay/47): an easier bar that cuts at each point, a six-pointed star as its ultimate,
  its own model, icon and effects (make_magic_knife.py, make_qingxiao_fx.py); the same easy bar for every bar weapon. Changed-only: 14 of 548 passed.
- **2026-12-27** — **Web version 44 published** (`3bd30e9`, gh-pages `766443b`): web_smoke_test passed on the package (threads, no threads) and online;
  scenarios driven in the packaged page (knife bar, hexagram shown, controls, split map, weapon info). `--fixed-dt` freezes the web page: a test mode only. The smoke test's `--battle` stops at the main screen: it no longer enters a fight.
- **2026-12-27** — **The close camera farther and slower** (41 §5b; the owner found it too near and too fast): `closest` 0.6, `fill` 0.34, about 1 s,
  cFoeCloseup glides (critically damped); a tall screen's lower half no longer black. Changed-only: 10 of 548 passed. Windows only.
- **2026-12-27** — **Faster builds** (17_BUILD_SPEED): the common library `src/core/engine` (toms_anim, toms_fx, toms_engine, toms_physics), a precompiled header,
  new names in `core/names/<area>_names.h` (11 s, not about 60 s). check_names.py, rename_cpp.py and test_select.py follow it.
- **2026-12-27** — **Cinematic story C1–C3** (docs/gameplay/48): the scene player, the Cinematic Editor and one scene, the baker's rescue on F03; seven faults
  fixed after the owner's first pictures. The style waits for the owner's word. Changed-only: 19 of 553 passed. Windows only.
- **2026-12-27** — **Web version 45 published** (gh-pages `10b3901f`): the baker's scene is a download part, `scene/<id>` (engine 26 §3), checked again as the scene starts;
  its place is not asked for while files are on their way (it stayed black). New stream.cinematic; run_stream.cmake fails on a 3D place read too early. Changed-only: 15 of 554 passed (318 more switched off).
  web_smoke_test passed on the package (threads, no threads) and online; the scene played to its end in Chrome from the package.
- **2026-12-28** — **The actor editor remade in Qt**, 中文 / English (engine 29 §4.3): cActorWindow, cActorView, cActorLine, cActorForm in tools/actor_editor, the scene class without words;
  names of monsters and weapons in the language chosen, type to find. Its self-test also checks the form, the time line, undo and the change of language: 161 fighters, 2570 clips, ok (10 s). The glTF and ocean viewers stay ImGui. Windows only.
- **2026-12-28** — **Graphics quality: High, Medium, Low, Auto** (engine 27 §1.2, 32 §7): one choice sets every graphics option and the web's download; on the title, in the game and before the first download.
  The web draws sun shadows now and has the PC's models at High. In Chrome on the owner's PC 60 fps at High (tower floor, town, boss fight). Uncommitted, not published; not tried on a phone.
- **2026-12-28** — **The 2D battle removed** (engine 29 §1): its code, data, 119 files (23 MB), 11 tools and tests; `--actors-3d` and "3D battle: off" gone. The war hammer and
  the bare hands got 3D looks. Kept: `brawler*` (the animation editor's example). Replays recorded before today no longer match.
- **2026-12-28** — **A monster's wind-up, tempo and new marks** (gameplay 27 §2.7, §2.8): cAttackTempo, foe_wind_up.h, `monster_tell`, 22 pictures (make_cue_icons.py), the bow's too;
  the bar weapons take a click anywhere (scenario.battle_tap_anywhere).
- **2026-12-28** — **What each attribute does, and for which weapon** (gameplay 03 §13): cAttributeGuide, stats.json `guide`; the Status tab and a weapon's Info. New question Q310.
  Changed-only: 25 of 541 passed. Windows only, uncommitted.
- **2026-12-28** — **Each weapon hits by its own attributes** (Q310 answered; gameplay 03 §13, 34 §14): wand and staff INT only, daggers STR + AGI, bows STR + DEX;
  stats.json `weaponAtk`, cPlayerStats::f_ForWeapon, cHeroProgress::f_AtkWith. Auto-play before and after: no clear change. Windows only, uncommitted.
- **2026-12-28** — **Weapons say which attributes raise their damage** (the owner's yes; gameplay 03 §13): a "Damage from" line in the bag, the Equipment tab and the store, made
  from `weaponAtk`, 6 languages; the comparison table's columns no longer overlap. Windows only, uncommitted.
- **2026-12-28** — **Web version 46 published** (`c701339d`): all of today's entries above, committed and pushed; tried in Chrome on this PC before publishing. The UI font was missing 訂
  (and characters of languages not offered yet), rebuilt. The town stays locked on the web.
- **2026-12-28** — **Web version 47 published: the town is open on the web** (the owner's yes; town.json `webLocked` false; engine 26 §4.7). Not tested on the web: the owner's new rule,
  no testing of a publish until asked (CLAUDE.md).
- **2026-12-28** — **The web stayed at "Loading data" after another quality was chosen: fixed** (reported by the owner on web 47; engine 32 §7). The floor waited for the files of the quality
  before; cFileGate::f_UseQuality, f_AskAgain. The rows show no sizes any more; the box counts only what is really downloaded, and a wait always moves. New test stream.late_quality
  (`--stream-late`). Windows only, not published, uncommitted.
- **2026-12-28** — **Plan: Ten Years Later, a new story after the last boss** (docs/gameplay/49, EN + zh_TW; nothing built): the same hero with everything
  he has, the Hollow God back in the shape of twelve-year-old Leo, 5 chapters of 5 floors, monsters that follow 70 % of his extra levels, weapon levels
  11–15, steps T1–T6. The owner took every recommendation of Q311–Q321; Q313 with
  an addition: a run from Visual Studio or a local web page may play it at once.
- **2026-12-28** — **Ten Years Later, step T1** (docs/gameplay/49 §11): the fourth story with a trial floor (N00), open after The Orphan's Story, or at once from Visual Studio
  or a local web page; monsters that follow a strong hero (70 %, `monster_level.*`); fixed: an ending never marked chapter 7 as cleared. New tests: `unit.monster_level_test`,
  9 scenarios `later_*`. Windows only, uncommitted.
- **2026-12-28** — **Ten Years Later: cells of 3 x 3 tiles** (the owner; the old story's are 2 x 2): the trial floor N00 made again, 29 x 25; the rule for N01–N25 is in
  docs/gameplay/49 §5.
- **2026-12-28** — **Ten Years Later, step T2: chapter 1, "The Tenth Festival"** (docs/gameplay/49 §12): N01–N05 in place of the trial floor; remembered monsters that see
  through a command used four times in a row (`memory_echo.*`); events on arriving (`floorEntered`); 21 talks in two languages; `tools/make_later_floors.py`; auto-play from a
  scenario. Measured with auto-play: 8 of 8 runs finish it at Lv 30–31. Windows only, uncommitted, not yet played by a person.
- **2026-12-28** — **The game stopped as a fight began** (the owner, with the bow; docs/engine/25 §4c): the effects file is read on another thread at the start (worst frame
  about 1300 → 184 ms in Debug), a dragged finger's line has at most 24 pieces, every frame over 250 ms is a line in `log/toms.log`. A freeze in the shot itself was not
  reproduced. Changed-only: 36 of 560 tests passed. Uncommitted.
- **2026-12-28** — **`battle.particle` 1,138 → 465 KB** (the owner: "it seems too much"): one emitter a line, the contents unchanged; the particle editor and the six
  effect tools save it that way (`tools/particle/particle_file.py`; docs/engine/07 §3). Uncommitted, not on the web.
- **2026-12-28** — **The dungeon tower's first five floors have themes** (the owner; docs/gameplay/38 §8d): volcano, ocean, riverside, cave, sky high; on four of them the
  ground drops into lava, water or clouds instead of walls (`floor_shore.*`), 18 new small models, 5 painted looks; small things out of view are not drawn. Their fights use
  places that were there already. Windows only, uncommitted, not yet judged.
- **2026-12-28** — **The ocean and sky floors fight in places of their own** (the owner's yes; docs/gameplay/42 §4): a beach (0.8 MB) and a marble terrace above the clouds
  (0.6 MB), made by `paint_places.py`, `make_places.py`, `make_place_fx.py`; `battle.json` `stages3d` `ocean`, `sky`. Windows only, uncommitted, not yet judged.
- **2026-12-28** — **Ten Years Later, chapters 2 to 5** (the owner: build first, check later; docs/gameplay/49 §13): N06–N25, 44 events, 46 talks, five new bosses, the last boss (the Boy with
  the hero's own weapon, the Hollow God, the last door), four endings, weapon levels 11–15 with star shards and the awakening, the first story's Hollow God stronger (Q321). Measured with
  auto-play. Windows only, uncommitted, not yet played by a person.
- **2026-12-28** — **The dungeon tower's floors 6 to 10 have themes too** (docs/gameplay/38 §8e): snowfield, desert, maple wood, moonlit graveyard, sea of stars; 22 small models, five
  painted looks; their fights use places that were there. Windows only, uncommitted, not yet judged.
- **2026-12-28** — **Leo at 22 and Nia in 3D, and her help in a fight** (docs/gameplay/49 §14): his own figure in the new story with every weapon; Nia walks behind him from N16 if she climbs
  along, and once a fight a special attack lands 2 seconds later. The floor number of a later chapter now reads 1/5, it was 16/5. Windows only, uncommitted, not yet played by a person.
- **2026-12-28** — **A boss on every floor of the dungeon tower** (the owner; docs/gameplay/38 §8f): ten bosses by theme with numbers of their own (`bossNumbers`), each shuts the way up and
  opens the next floor as a start; the list of starts scrolls. The numbers are not measured yet. Windows only, uncommitted, not yet played by a person.
- **2026-12-28** — **Web: Leo at 22 and Nia download with their story** (docs/engine/26 §3): a new part `story/<id>` in `file_plan.py` and the floor's gate, 8 MB; without it they
  were in everybody's first download.
- **2026-12-28** — **Web version 48**: all of the entries above since version 47. **online** since 2026-12-28 20:24 (built from `cff4f6db` plus these changes). Not tested on the web.
- **2026-12-28** — **Web version 49: the game starts again** (the owner: "web version stuck after loading 100%"): `f_StarRulesFromJson` (weapon_upgrade.h) looped over `.items()` of a
  temporary json, freed before the loop; on the web it threw at the start. The only such loop in the code. Tried in Chrome on this PC before publishing.
- **2026-12-30** — **Kimodo tried on the hero** (motions from text; docs/engine/28 §9): a walk, a sword swing and being hit, next to the present clips. Tool in
  `D:\Work\AI\kimodo.cpp`. Then, on the owner's yes, the swing and the hit became the hero's
  sword clips (docs/engine/29 §3c), and a blow on the standing hero plays "hurt" for the first time, with every weapon. The owner: "new one is better". Windows only, uncommitted.
- **2026-12-30** — **The town's jobs: fast, with effects** (docs/gameplay/50 §2.1, §7): a job is drawn by the game (`cJobView`, one page of pictures), and the town and main screen are not drawn
  behind it: 4 ms a frame in Debug, it was about 20. An effect and a sound for every tap, swing, hit, step, spill, fall and catch. Windows only, uncommitted, not yet played by a person.
- **2026-12-30** — **The villagers' affinity** (docs/gameplay/51): every town quest, request and errand raises one villager's affinity; at 10, 30, 50, 70 and 100 a scene plays in the 3D
  town (105 scenes, zh_TW and en, made by `tools/town/make_bond_scenes.py`) and a reward follows. A Villagers tab on the board, with a portrait of each. Windows only, uncommitted, not yet
  played by a person.

- **2026-12-30** — **Two AI models tried, nothing in the game changed:** Direct3D-V3 1.1 (finer 3D models; hero and Cragmaul, `docs/engine/28` §10)
  and ACE-Music-V1-Flash (eight tracks, `docs/engine/22` §9). Both run in a second ComfyUI, `D:\Work\AI\ComfyUI-d3d`. The owner is to judge.
- **2026-12-30** — **Web version 51 published** (`682ed4ea` on gh-pages, from uncommitted sources): the day's work since version 50 (town work and
  its pictures, the villagers' affinity) and the new Cragmaul. The other new models and the new music are not in it. Not tested on the web.
- **2026-12-31** — **The hero, Leo at 22 and all 25 bosses made again, finer, with Direct3D-V3** (the owner: "yes use Direct3D-V3 for model"; docs/engine/28 §10): same skeletons, clips and
  settings; 20,000 triangles for a boss (it was 14,000). Seven bosses first got wrong colours on the back and were made once more. Windows only; the owner is to compare old and new.
- **2026-12-31** — **All 17 pieces of music made again with ACE-Music-V1-Flash** (docs/engine/22 §9): same loudness and transitions, 20 files, 10.9 MB. Chosen by measurement, not yet judged by ear.
- **2026-12-31** — **Metal on the new bosses put right** (the owner: "Thornveil Knight's face not okay ... pbr get wrong?"): 18 of the 25 had the metal map of their old skin layout, so faces and
  armour had metal patches. Baked again, Thornveil's painted face shadow softened, and `make_metal.py` now notices an old bake (docs/engine/28 §10). Windows only, uncommitted.
- **2026-12-31** — **Three levels for the town's jobs** (the owner; docs/gameplay/50 §2.2, §2.3): level 2 wants more taps, level 3 holding and letting go in time; the next one opens
  after 3 goes over 80 points or 30 goes; more gold and items each level. Carrying water is also steered by tilting a phone (not tried on a real one).
  **The hero turns the way he walks** in the first-person view too (docs/gameplay/29 §1): stepping back or aside he always showed his back. Windows only, uncommitted, not yet played by a person.
- **2026-12-31** — **Four cheerful victory pieces** (the owner chose A1, B1, C1, D2 of eight): each win plays another one; the setting takes a list (docs/engine/22 §9). Windows only, uncommitted.
- **2026-12-31** — **A debug button on the town's board** (the owner; docs/gameplay/50 §2.4): run from Visual Studio, it opens every job level, quest and villager, with pay that does not run out. Windows only, uncommitted.
- **2026-12-31** — **The game's song "帶你回家" and the title's fourth row** (the owner; docs/gameplay/52): asked before a download (web), played once; the sea behind the title goes from sunset to stars and a moon meanwhile. Six takes to choose from. Windows only, uncommitted.
- **2026-12-31** — **The town starts in ruins** (the owner; docs/gameplay/53): 13 missions build it again, each brought by a rescued villager; a new job (dig ore), 24 goods in the shop wait for a house, a debug tab chooses who is home and what stands. Windows only, uncommitted, not yet played by a person.
- **2026-12-31** — **The hero's shouts, music through a row of fights, the blacksmith's scene, back to town, start at the highest floor** (the owner; docs/gameplay/42 §9.3–9.4, 48 §9, 30 §5, 27 §3.6): 18 attack shouts and a sound and a call for each of the 11 special attacks; the win or lose piece only after the last fight; the cage on F02 opens in a cut scene; giving up a climb leads to the town; the map maker's cottage opens the choice of floor. Windows only, uncommitted, not yet played or heard by a person.
- **2026-12-31** — **Every rescue and every ending is a cut scene** (the owner: "all and make ending a cut scene too"; docs/gameplay/48 §9): 19 new scenes in 3D: ten rescues (fourteen villagers and the children), the choice at the Star, four endings of the story and four of Ten Years Later. New 3D: Liora, Kai and eleven things. Windows only, uncommitted, not yet played by a person.
- **2026-12-31** — **Web version 52 published** (the owner): everything of the day, the new models and music too. The scenes were tried on Windows with their files "downloaded" (`--stream-test`): five played through. Not tested on the web.
- **2026-12-31** — **The Apprentice's Wand has a special attack of its own, Comet Drop 彗星墜落** (the owner; docs/gameplay/22 §4.4): tap 12 times to feed a comet; eight small ones fall, then a huge one. Before, a full charge only made its bar harder. Windows only, uncommitted, not yet played by a person.
- **2026-12-31** — **The art style setting (畫面風格) is taken out** (the owner: "remove related resources and code now all use 3D models"): the row in both Settings pages, its question, its texts, the "Dark fantasy 16-bit" pictures and atlas (34 files), `art_styles.h`, `make_variant.py` and document engine/03 (its number stays free). A settings file that still names a style loads as before. The original sprites stay: the map, the icons and the menus use them. Windows only, uncommitted.
- **2026-12-31** — **The twin daggers and the war hammer have special attacks of their own** (the owner: "yes add"; docs/gameplay/22 §4.5, §4.6): Shadow Dance 雙影亂舞 (six swipes; twelve cuts and a giant X) and Mountain Breaker 崩山重錘 (four turns of the ring; three quakes and a huge slam), each with its effects, sound and shout. Windows only, uncommitted, not yet played by a person.
- **2026-12-31** — **The twin daggers attack in a new way** (the owner; docs/gameplay/54): a marker runs along 4 to 6 hints, each at random an arrow to swipe or a dot to click. Each right answer is a cut at once, with its own clip, harder than the one before; the first miss stops the attack; a full row gets a closing blow. Windows only, uncommitted, not yet played by a person.
- **2026-12-31** — **Debug: every job at levels 1 to 3** (the owner; docs/gameplay/50 §2.4): run from Visual Studio, a job and its result have "除錯：試玩等級" with a button for each level (also when started at a sign in the town), and the board's debug tab has the row "打工等級". The corner button "全部開放" stays. Scenario `town_work_try_level`. Windows only, uncommitted.
- **2026-12-31** — **Fixed: "Syntax error parsing inline property declaration 'width: ;'"** in the output with the notice board open: a row with no affinity bar gave RmlUi an empty width; now `0%` (`work.rml`).
- **2026-12-31** — **Web version 53 published** (the owner): the three new special attacks, the twin daggers' new attack, no art styles, the debug levels of the jobs. Not tested on the web.
- **2026-12-31** — **The town's jobs no longer feel the same, and hunting** (the owner; docs/gameplay/50 §2): chopping's level 3 is level 1 and the others moved up; digging ore is fast tapping on rocks that heat up and blow, with powder kegs; carrying water is much easier (green part 40/30/20 %, a wind arrow at level 1 only, a quicker wind at level 3, no stones); new job hunting with six animals. Windows only, not played by a person yet.
- **2027-01-01** — **The realistic look built for two examples** (the owner, Q311–Q315; docs/engine/34 §8): F01 and the village fight with the Thicketoad, after two target pictures; the boards made again after "too plain" (§8.6). Off by itself on weak cards, never on the web or a phone.
- **2027-01-01** — **Boss ultimates, dodge games, Defend for 10–20 s, slow and magic-fearing monsters, five monster specials** (docs/gameplay/56, 57, 41 §3, 34 §2.4–2.5, 33 §4). Windows only, not played through by a person yet.
- **2027-01-01** — **Save folders and memory rules** (docs/gameplay/55, docs/engine/33); ruined houses closed (docs/gameplay/53); no design size written in the code (docs/gameplay/12 §2.1, `lint.design_size`).
- **2027-01-01** — **The volcano in the realistic look** (the owner's two pictures; docs/engine/34 §9): flowing lava that lights its shore (`floor_heat.h`), embers and smoke (`floor_air.h`), the lava fight's place, the hero's real cloth and hair, the Mossling's moss. Windows only, not judged yet.
- **2027-01-01** — **A faster web build** (docs/project/17 §4): precompiled headers and models packed once. Web versions 54 and 55 published, not tested on the web.
- **2027-01-02** — **The owner's list of twelve** (docs/gameplay/41 §3.1–3.2, 27 §2.9, 42, 50 §2, 54, 57, 58): quickening combos, ultimates by charge, a prompt sound and an answer for each hit, harder dodge games, bosses landing, the hero running between fights, quick kills on the map, mining that fades, hunting with a drawn bow, arrival at the right stairs, the bell rope's purpose. Windows only, not played by a person yet.
- **2027-01-02** — **One door to a passage** (the owner, Q331; docs/gameplay/02): 60 floor files; the other tile is a wall.
- **2027-01-02** — **Saves in the player's Google Drive** (the owner, Q327–Q330; docs/gameplay/59): 5 minutes after the first change, at once by hand, the player chooses when two devices differ. Windows only; waits for the Google client ID.
- **2027-01-02** — **Recording a run's performance** (docs/engine/35): `--perf-record`, the tick box in the battle editor's Auto-play, a page with charts and the video on one timeline.
