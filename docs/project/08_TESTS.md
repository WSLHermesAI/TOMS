# 08 — Tests (CTest)

By default, `tools\test.cmd` runs only the tests that the current changes can break. `all` runs every check: the game
logic, the screens and the web build.

```bat
tools\build.cmd windows-release          :: build first: the tests are programs in the build folder
tools\test.cmd                           :: only the tests for the uncommitted changes (the project rule, CLAUDE.md)
tools\test.cmd all                       :: everything, windows-release, web included (about 45 seconds)
tools\test.cmd --since main              :: the tests for what changed since a commit or branch
tools\test.cmd --list                    :: print which tests would run, and why; run nothing
tools\test.cmd windows-debug -L unit     :: a ctest filter runs as given (only the unit tests of another preset)
```

**How the selection works** (`tools/test_select.py`). It reads the changed files (`git diff HEAD` plus untracked
files). **Every area has its own tests, and an area that did not change is not tested.** A glTF change runs no game
test, and a game change runs no glTF test:

| Area | Its files | Its tests |
|---|---|---|
| Game | `src/core/game`, `src/game`, `assets/` (data, UI, fonts, sprites) | the game's unit tests (`src/core/game/**_test`) and the game screenshots on D3D11, narrowed by the file name: `player` / `saveload` → the menu scenes, `battle` / `combat` → battle, `store`, `dialog`, `title`, `stair` / `floor` / `stage` → the map scenes; any other name → all game scenes |
| glTF | glTF code, `gltf_viewer`, the mesh shaders, `tests/gltf/` | `unit.gltf_*` and the glTF screenshots |
| Particles | `particle_fx`, the particle editor, fx files and shaders | the particle checks, its unit test, `smoke.fx*` |
| Node animations | `anim_clip`, the anim editor, `.anim` files | the anim checks, its unit test, `smoke.anim` (`.anim` files also the game scenes) |
| Atlases | the atlas tool, atlas files | the atlas checks (atlas files also the game scenes) |
| Picture fonts | `tools/font`, `tests/font`, `src/core/engine/bitmap_font*` | `font.tool`, `font.editor_selftest` |
| Stage / event editor app | `tools/stage_event_editor` (and any `assets/data` file: `unit.stage_core_test`) | `unit.stage_core_test`, `stage_editor.app_selftest` |
| Qt editors' shared code | `tools/studio_common` (with the `i18n/` Chinese dictionaries) | the atlas / anim / particle / font editors' checks and `studio.*` |
| Qt editors beside the game (ui_editor, battle_editor) | `src/editor` | `ui_editor.selftest`, `smoke.ui_editor`, `battle_editor.selftest`, `smoke.battle_editor` |
| Resources | `src/core/engine/resource*`, `render_object*` (docs/engine/12) | the engine's unit tests, the anim and particle checks, and the game area |
| Engine core | the rest of `src/core/engine` (conditions, nodes, events, …) | the engine's unit tests, and the game area |
| Renderer | `src/engine`: the shared files (`bgfx_*`, embedded shaders) | every screenshot on every backend |
| | `src/engine`: sprite, UI and ImGui files and shaders | the game screenshots on every backend |
| Web | `web/`, the web test | the web tests |
| Tests | a `*_test.cpp`; a `tests/golden/x.png`; a changed line of `tests/CMakeLists.txt` | exactly those tests (for a variable such as `_pm_give`, the tests that use it) |
| Global | the root `CMakeLists.txt`, presets, `cmake/`, `external/` | every desktop test |
| Nothing | docs, `*.md`, the HTML editors, `android/`, the test runner | none |

**Folders under `tests/`** are decided by [tests/test_folders.json](../../tests/test_folders.json): it lists the folders that
are test data (`golden`, `smoke`, `tools`, `gltf`, `mpdi`, `stage`, `font`) and the tests each one feeds (ctest names,
`label:<label>`, or `@golden`). Any other folder under `tests/` is not test data and runs nothing (another project's
files, tool output); the run names it once as "not test data". Add a folder there when a new test reads it.

**Switching tests off:** `tools/test_switches.cmd` opens a window with every test as a tree (group > area > test) and a
checkbox each; Save writes the unticked ones to [tests/test_switches.json](../../tests/test_switches.json), and
`test.cmd` never runs them: changed-only, `all`, a group (`-L scenario`, `-E ...`), and without Python too. Only tests
asked for by name (`-R`) run as asked, switched off or not. A new test is on until it is unticked. `test_switches.cmd
--list` prints the same tree as text. The run names the selected tests it skipped. Double-clicked, it shows a
"Loading the test list" box at once, and a message box when it cannot open the list (no build yet, Visual Studio not
found). If a double-clicked `.cmd` shows nothing at all, the console never opened: see [04](04_TROUBLESHOOTING.md),
"A double-clicked .cmd does nothing".

A file that no rule knows runs nothing, and is listed as **NOT MAPPED**: add a rule for it in `RULES`. The backend
variants (`stage_d3d12/vulkan/opengl`, `fx_cpu/compute/gpu`) run only when the renderer, their reference image or
the global setup changed. Without Python, `test.cmd` runs every test.

Visual Studio lists the same tests in **Test → Test Explorer** (from the CMake presets): run or debug one with a
click. Underneath is `ctest`, CMake's test runner (Visual Studio ships it; `tools\test.cmd` finds it), so
`ctest --preset windows-release` works too in a prompt that has it on `PATH`.

**All the unit tests are one program,** `bin\tests\toms_tests.exe`, so Visual Studio's target
list has one entry for them instead of thirty. Each test file keeps its own `main()`; the build
renames it to `toms_test_<name>`, and a generated driver runs the one named on the command line.
CTest still runs and reports every test on its own. Run it in `assets\`:

```
toms_tests save_test      one test (the names are the file names: save_test, particle_fx_test, ...)
toms_tests --list         every name
toms_tests --all          all of them in one go
```

**Editors on the game renderer** (not in CTest: they open a window). `atlas_editor`, `anim_editor`
and `particle_editor` each have `--selftest-gpu <file> <outdir>`. It checks the viewport runs on
toms_game's renderer, draws and edits there, and saves bgfx screenshots to compare. The offscreen
`--selftest` checks the QPainter fallback.

To debug one in Visual Studio, pick **toms_tests.exe** in the target list and give it the test's name as its
argument (and `assets` as its working folder). Because every test is linked into the same program, a type or
helper a test defines for itself goes in an anonymous namespace. Two tests each had a different
`struct MockContext`, and linked together one silently replaced the other.

## What runs

| Label | Tests | What they check | Needs |
|---|---|---|---|
| `unit` | 44 | the game's own `*_test.cpp` programs next to the code in `src/core` (saves, title flow, conditions, battle bars, camera, equipment, skills, forge, hub, endings, cycles, floors, footprints, missions, node animations, particle effects, glTF models, which triangle meshes the renderer accepts, sprite meshes and skinning ([16](../engine/16_MESH_ANIMATION.md)), …), including checks on the shipped `assets/data` | nothing |
| `atlas` | 3 | `atlas.core`: the atlas tool's packer, child sprites, every export format read back, and old `.pi` files rebuilt pixel for pixel; `atlas_sprites_test`: every sprite name the code, data and UI use is in the game's atlases; `atlas.assets_up_to_date`: `art_raw/atlas/game.atlasproj` opens from its packed atlas alone and its other files are current ([04](../engine/04_ATLAS_TOOL.md)); `atlas.fx_up_to_date`: the same for the particle sprites `fx.atlasproj` ([07](../engine/07_PARTICLES.md)) | nothing (all are also in `unit`; `atlas_sprites_test` only there) |
| `particle` | 1 | `particle.check_recipes`: `particle_editor --headless check` on `docs/examples/fx_recipes.particle` (it parses, every sprite is in its atlases, curves / pools / bursts are sane; [07](../engine/07_PARTICLES.md)) | the Qt editor build (also in `unit`) |
| `anim` | 19 | `anim.check_*` (12): `anim_editor --headless check` on `tests/smoke/anim_preview.anim`, the skinned `tests/smoke/anim_skin.anim`, the deformed `tests/smoke/anim_deform.anim`, the recipe examples `docs/examples/anim_recipes.anim` and the game's `monster_idle` / `npc_idle` / `door_open` and weapon and character clips (bow, archer, sword, fighter, staff, caster) (they parse, every sprite is in the game atlas, no overlapping keys; [05](../engine/05_ANIMATION.md), [06](../engine/06_ANIMATION_RECIPES.md)); `anim.check_skin_meshes`: `--headless check` of `anim_skin.anim` against a copy of `game.atlas` without its mesh file is an error, with `game.mesh.*` beside it none; `anim.meshes_up_to_date`: `python tools/refresh_meshes.py --check` (only when Python 3 is found): every atlas's mesh file, the art styles' included, has exactly the meshes the clips need, freshly cut ([16](../engine/16_MESH_ANIMATION.md)); `anim.recipes`: the motion recipes' keys and shapes, the refusals, the written file read back; `anim.weights`: weight painting's add, subtract and smooth keep every point at 1 with at most 4 bones ([16](../engine/16_MESH_ANIMATION.md)); `anim.recipe_headless`: `--headless recipe` (`--list`, breathe and nod on a copy of the skinned golem, a refused bone recipe) passes `--headless check` ([06](../engine/06_ANIMATION_RECIPES.md) §7); `anim.editor_selftest`: the editor offscreen (`-platform offscreen`, no window) -- selection, Properties and key list edits, viewport drags, undo, save, mesh grid, motion recipes, weight painting | the Qt editor build (also in `unit`) |
| `font` | 2 | `font.tool`: the picture font runtime (`.fnt` parsing, layout) and the font tool: `tests/font/connect_score_pictures` (single pictures) rebuild the old project's `connect_score.fnt` byte for byte, and the test text drawn with it must match `tests/font/preview.png`; `font.editor_selftest`: `font_editor` offscreen ([09](../engine/09_FONT_TOOL.md)) | nothing (both also in `unit`; the selftest needs the Qt build) |
| `stage_editor` | 2 | `unit.stage_core_test`: the native stage editor's rules on the real floors (every floor written back byte for byte, painting / undo, the checks and story check, auto-place with the HTML editor's random numbers, the floor index byte for byte with `floor_index.json`); `stage_editor.app_selftest`: `stage_event_editor` offscreen, docked tabs ↔ floating ↔ split ([02](../gameplay/02_STAGE_EDITOR.md) section 6) | the Qt build for the selftest (both also in `unit`) |
| `studio` | 3 | `studio.canvas_coordinates`: the editors' canvas base (coordinate readout); `studio.language`: the editors' English / 中文 switch on a small window, offscreen ([11](../engine/11_EDITOR_LANGUAGE.md)); `studio.i18n_complete`: every `tr()` text of the Qt editors has its Chinese in `tools/studio_common/i18n/zh_TW` | the Qt build; `i18n_complete` needs Python (also in `unit`) |
| `smoke` | 24 | the real `toms_game` plays a scripted scene; its screenshot must match the reference image in `tests/golden/` (including `smoke.anim` and `smoke.fx`: an `.anim` clip and a particle effect over the map; `smoke.mesh` / `mesh_cpu`: a sprite drawn as a waving triangle mesh between quads, on the default and the CPU sprite path, and `smoke.anim_skin`: a clip bending the golem's mesh with three bones ([16](../engine/16_MESH_ANIMATION.md)); `smoke.fx_cpu` / `fx_compute`: the same through the sprite batch's other paths, and `smoke.fx_gpu`: with every emitter simulated on the GPU -- all against the same image) | a GPU; each test opens a window for about 2 s |
| `smoke` + `gltf` | 24 | `gltf_viewer` renders a test model of `tests/gltf/` at a frozen time; the screenshot must match `tests/golden/gltf_*.png`: skinning (linear, cubic spline), morph targets (linear, step), `EXT_mesh_gpu_instancing`, PBR materials, the normals view, shadows (directional, point, spot, all); skin, PBR and shadows also on Vulkan and OpenGL ([08](../engine/08_GLTF.md)). `crowds (instanced skinning, [08](../engine/08_GLTF.md) §6) on D3D11, Vulkan and OpenGL, one of them against the `gltf_skin` image; physics (KHR_physics_rigid_bodies on Jolt, [08](../engine/08_GLTF.md) §7) at 2.5 s; the file's own lights (KHR_lights_punctual) through its cameras, `gltf_lights` (perspective) and `gltf_camera_side` (orthographic). `ctest -L gltf` runs only these | a GPU; about 1 s each |
| `scenario` | 32 | one per folder of `tests/scenarios/`: `toms_game --scenario=<folder> --scenario-test` starts straight in one scene from its setting files (a save, the player, events; a battle, a dialogue, the store, a menu tab ...), runs its frames and keys, and checks the scene is showing plus its `expect` values. No reference image; the last frame is kept in `test-run/scenario/<name>/` ([08](../gameplay/08_TEST_SCENARIOS.md)) | a GPU; about 1 s each |
| `stream` | 8 | the web's downloads on Windows ([engine 26](../engine/26_WEB_DOWNLOAD_ON_DEMAND.md) §6.2): `toms_game --stream-test` plays a scenario (a 3D floor, a 3D battle, a boss's intro) from the core only, "downloading" the other files from a folder `tools/web/file_plan.py` lays out; a file read before the file list asked for it fails. `stream.download_box` keeps a picture of the box. With them: `tools.file_plan` (the tool on a made-up game), `unit.md5_test`, `unit.downloads_test` | a GPU; about 4 s each |
| `sim` | 1 | `sim.autoplay_repeat`: auto-play's offscreen run ([34](../gameplay/34_AUTO_PLAY_AND_BALANCE.md) §4, §6.4): a short climb (average 70 %, seed 3, to F06) twice with `--sim` (nothing drawn) and once drawn must give the same fights and floors, another seed another run, and the first run's record (`run.sqlite`) played back with `--replay-check` must go the same way to the end, its saved states included (§6.7: it must have some), and with `--replay-check-states` from each saved state too. With it: `tools.autoplay_report` (the analysis page from made-up runs) and the unit tests `auto_pilot_test`, `run_record_test` (with the saved states and the jumps from them), `run_states_test` (when a state is due, its order, the differences between two), `monster_tuner_test`, `replay_browser_test` (the replay list read from made-up run folders) | a GPU (a hidden window); about 1 min |
| `web` | 5 | `tools/web_smoke_test.mjs` in headless Chrome: title → new game → save → reload → the save is still there, no page errors. Against the single-threaded build and the threaded build (served with the isolation headers), both on the real GPU (`--gpu`, since 2026-12-03: the web is WebGPU only, and the SwiftShader software GPU has no WebGPU), and the packaged page twice: on a server without the headers (it must become threaded through its service worker) and with `?nothreads` ([02](../engine/02_THREADS.md)), and once more on the **real GPU** (`web.page_gpu`, `--gpu`: ANGLE on Direct3D 11, stricter about shaders than the SwiftShader software GPU the others use). Every WebGL shader that fails to compile or link is logged and fails the test | the web builds / package (`tools\release_web.cmd`), Node 22+, Chrome or Edge; a missing one is **skipped**, not failed |

The smoke scenes are title, map (HUD + pad), the player menu's five tabs (`player_status`, `player_gear`, `player_items`,
`player_events`, `player_system`; [03](../gameplay/03_PLAYER_MENU.md)), dialogue, battle (after one attack), store, and a node animation
over the map (`--anim`, [05](../engine/05_ANIMATION.md)). The player-menu scenes start with `--give=<item ids>,gold:<n>`: the
player gets those items and gear when the title closes, so the grids, the gear comparison and the scrolling have
something to show. `unit.player_menu_test` checks the menu's rules and the item, store, stats and title data, and that every
event a floor lists has a pool record with English text. Two scenes show locked stairs ([05](../gameplay/event_editor/05_FLOOR_LINKS.md)
section 3.2): `stairs_locked` walks to F01's stair, locked by `--stair-lock=F01:ev_common_whisper_old_song` (the padlock and the
hint), and `stairs_unlock` finishes the event with `--events-done=` (the "Stairs unlocked" dialog). `bell_gate` starts a new
game on F04 (`--goto=F04`) with the bell-carved key, opens the key gate and fires the event in the room behind it
([event_editor/07](../gameplay/event_editor/07_KEY_GATES.md)); `unit.event_chain_test` checks event actions, gates and the bell chain in the data.
NPCs and their events ([event_editor/08](../gameplay/event_editor/08_NPC_DIALOGUE.md)): `talk_menu` steps onto the village elder on F02
(his topic menu), `talk_chain` plays *The Well at Night* and talks again (the ledger woken, the well listed as done), and
`talk_trusted` shows a `varChanged` event's notice, `talk_repeat` buys the repeatable potion three times, and
`unit.talk_system_test` checks the talk logic, saves and every NPC file, dialogue and action in the data.
`unit.stair_links_test` checks the stair list itself, and `unit.floor_index_test` that `assets/data/events/floor_index.json`
still matches the floors (when it fails: open the project folder in the stage or event editor, which rebuilds it).
They run on Direct3D 11, and the map scene also runs on Direct3D 12, Vulkan and OpenGL. The scene list is in
`tests/CMakeLists.txt`, one line per test.

## How the screenshot tests work

- `toms_game --fixed-dt=16 --frames=N --keys=… --clicks=… --drag=… --wheel=… --screenshot=…`: every frame advances exactly 16 ms and
  real mouse/keyboard input is ignored, so a scene is the same pixels on every run.
- Each test runs in a fresh folder under `Build\<preset>\test-run\<name>\`, so no earlier save changes the
  title screen.
- `image_diff` (`tests/tools/image_diff.cpp`) counts pixels that differ by more than a small amount per colour
  channel. Limits: 0.1% of the screen on Direct3D 11, which matches exactly in practice, and 0.5% on the other
  backends (OpenGL differs on about 0.02% at edges). A changed HP bar is 0.3% of the screen and fails.
- On a HiDPI display the window is larger; the screenshot is scaled to the reference size before comparing.

**When a smoke test fails**, the test output names two files in its `test-run` folder: the screenshot and
`<name>.diff.png` (differing pixels in red over a dimmed reference). If the change was a mistake, fix it. If it was
intended (a new layout, a new colour), update the references and **look at them** before committing:

```bat
set TOMS_UPDATE_GOLDEN=1
tools\test.cmd windows-release -L smoke
set TOMS_UPDATE_GOLDEN=
```

Only a test named after its reference image writes it (`smoke.stage` writes `stage.png`; `smoke.stage_vulkan`
compares with it but never replaces it).

## Adding tests

- **A unit test:** write `src/core/…/xxx_test.cpp` with a `main()` that returns 0 on success, and add its path to
  `TOMS_UNIT_TESTS` in `tests/CMakeLists.txt`. It links the core library, and runs in `assets/`, so it reads data as
  `data/…`.
- **A scene to test alone:** add a folder with a `scenario.json` to `tests/scenarios/` ([08](../gameplay/08_TEST_SCENARIOS.md)); it is
  `scenario.<folder>` after the next configure, and `tools/test_select.py` already maps the folder to it.
- **A screen:** add a `toms_smoke_test(name reference backend limit scene…)` line, run it once with
  `TOMS_UPDATE_GOLDEN=1`, check the new `tests/golden/<name>.png`, and commit it.

The shipping preset builds no tests (`TOMS_BUILD_TESTS=OFF`). Web and Android builds never do.
