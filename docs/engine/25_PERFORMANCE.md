# 25 — The performance checker: what each frame costs, on screen and in a file

中文：[zh_TW/25_PERFORMANCE.md](zh_TW/25_PERFORMANCE.md).

The owner, 2026-11-26: the game should say where a frame's time goes, per major update and render, with the draw calls
and triangles, live on screen; and when it runs slower than 30 fps for a whole second, write down what took the time
(2026-11-26: 30 fps, then 30 s quiet, and not the same cause twice).

## 1. Using it

| | |
|---|---|
| **F4** | on every screen, the title too: the **Performance** window (ImGui): fps and frame time over the last second (red under 30 fps), the GPU's time, draw calls, triangles, compute calls, the **VRAM used / total** (§2), the **RAM** the same way ([33](33_MEMORY.md)), the last 300 frames as a graph, each section's average and worst (Update, Render, Frame), the counters, the GPU's time per view, **Dump now**, and the switch for the automatic dump |
| **The automatic dump** | when fewer than 30 frames ended in a whole second (or one frame took more than a second), after the first 3 s: `log/perf_dumps/perf_<date>_<time>_<n>.txt` beside `log/toms.log` (in `log/`, which git ignores), and a line on the console naming the cause (the two costliest sections, `frame.present` left out: "render.game + render.walk3d"). Then none for 30 s, and none until the game runs at speed again; a slowdown with a cause already dumped this run is not dumped again (the console says so) |
| **Settings > Performance checker: on / off** | the same window without a keyboard (a phone, the web on a phone): the in-game menu, System, Settings, its last row; the window's ✕ closes it too |
| **Ctrl +** / **Ctrl −** | the F4 window's text a step (10%) larger / smaller, 50% to 300% (the `=`/`+` and `-` keys, or the keypad's); the window grows with it; also its **A−** / **A+** buttons |
| `--perf-dump=on` / `off` | the automatic dump; default **on**, **off** in scripted runs (`--frames`, `--fixed-dt`): a test's slowness is not a dump |
| `--perf-dump=exit` | a dump of the last 2 s when the run ends: to measure a scene, e.g. a scenario run |

A dump holds: why and where (the renderer, the game's state, the stage), the frame rate, each section's average and
worst, the counters, the GPU's time per view, and every frame of the last 2 s with its time, GPU time, draws, triangles
and its three costliest sections.

## 2. What is measured

**Sections** (CPU time, ms, summed over a frame; they nest: `render.particles` is also inside `render.battle` and
`render.game`):

| Section | Where |
|---|---|
| `update.game` | `Game::f_Update`, all of it |
| `update.map_objects`, `update.battle_rig`, `update.monster_rig`, `update.battle_fx`, `update.backdrop`, `update.battle_logic`, `update.event_log` (the Events tab's news dot) | its parts |
| `update.particles` | **every** particle effect's update (`EffectInstance::f_Update`, the engine: battle, backdrop, the stage's fires, previews) |
| `update.anim` | every clip player (`AnimPlayer::f_Update`) |
| `update.stage3d` | the 3D stages' requests and loading (`BattleStage::f_Request` / `f_Poll`) |
| `update.ui` | the UI, all of it: `update.ui_build` the game makes the UI's state (`Game::f_BuildUiState`), `update.ui_sync` it into the data model, `update.ui_rml` RmlUi's update (the bindings that changed, styles, layout) |
| `render.game` | `Game::f_Draw`, all of it; `render.walk3d`, `render.battle` its parts; `render.sprite_submit` the sprite batches to bgfx |
| `render.particles` | **every** particle effect's draw (`EffectInstance::f_Draw`) |
| `render.stage3d_battle`, `render.stage3d_walk`, `render.stage3d_sprites`, `render.title_scene` | the 3D scenes (glTF) and the sprites standing in them |
| `render.ui`, `render.imgui` | RmlUi's documents, the debug windows |
| `frame.present` | `bgfx::frame()`: the wait for the GPU and the screen (with vsync on, the time left over in a 60 Hz frame shows here) |

**Counters** (a frame): `particles.live` (particles alive in the effects drawn), `particles.effects`,
`particles.gpu_emitters`, `anim.players`, `sprites.quads`.

**The GPU** (bgfx's statistics, the last frame it finished): draw calls, triangles (lists and strips), compute calls,
the frame's GPU time, and each view's GPU and CPU time (bgfx's profiler, on while the F4 window shows or the automatic
dump is armed). The views are named: `clear`, `game`, `ui`, `top`, `imgui`, `3d shadow` / `3d opaque` / `3d blended`
(the title's, the battle's or the floor's 3D scene), `capture`, `layer`. The frame's GPU time includes the wait for
vsync; the views' times are the work itself.

**The graphics card's memory** (2027-01-01; `cVideoMemory`, `src/engine/src/video_memory.h`, read twice a second): what this
game uses of it, the card's total, and bgfx's own count of its textures and the pictures it draws into. The line is red
above 85% of what Windows lets the game use at that moment (other programs make that smaller than the total). On Windows
the numbers are the system's (DXGI), for every maker's card; a card built into the processor shows the RAM it may share
as its total. Elsewhere bgfx gives them with Vulkan only; the web says "not known here" and shows the textures. Also in a dump.

## 3. Adding a measurement

```cpp
#include "perf.h"
{ toms::perf::Scope l_oPerf(toms::perf::section::g_pszRenderParticles); ... }   // a block's time into its section
toms::perf::f_Count(toms::perf::counter::g_pszParticlesLive, l_iN);             // added to a counter this frame
```

A new section or counter: a line in `src/core/engine/perf.h` (`section` / `counter`; no names as strings, docs/project/12
§7), then a `Scope` or `f_Count` where it runs. Its name's start (`update.`, `render.`, `frame.`) puts it in the F4
window's table. `perf.h` is a header only: the particle and anim tools, which build `particle_fx.cpp` and
`anim_player.cpp` without the game, need nothing more. Main thread only. A scope costs two clock reads.

The host (`main_sdl.cpp`) ends each frame with `GameSession::f_EndPerfFrame()` after `bgfx::frame()`.

## 4. The first reading (2026-11-26)

The F30 boss fight, Direct3D 11, vsync on: 57 fps over 2 s, 102 draw calls, about 80 000 triangles; the game's own CPU
work under 1 ms a frame (the UI 0.4 ms the most), the GPU about 0.9 ms (the 3D stage's opaque view 0.5 ms). One frame
of 43 ms: `render.ui` 39 ms, RmlUi drawing the boss's name banner the first time (its glyphs). The time in
`frame.present` (15 ms) is vsync's wait. 

**The UI (the owner's reading, F30's map: `update.ui` 13 ms, 32 fps).** That was the **Debug** build (Visual Studio's F5):
every section was 15 to 40 times its Release time (`render.walk3d` 9.9 ms against 0.25, `update.ui` 6.1 ms against 0.42 on
this machine). Most of the UI's time was RmlUi re-checking every binding of every document each frame, the hidden screens
too (`GameUi::f_Sync` called `DirtyAllVariables`). Now only the screens on show are re-checked, and a screen once more the
frame it closes: F30's map, `update.ui` 0.42 → 0.21 ms in Release, 6.1 → 1.6 ms in Debug (48 → 60 fps). In Debug the
largest left is `render.walk3d` (10 ms). Judge the speed in Release (`tools\build.cmd`, or Visual Studio's
`windows-release` configuration); Debug is for stepping through the code.

## 4b. The Debug build at 22 fps (2026-12-02)

The owner's F4 showed the first-person floor at 22.6 fps: `render.walk3d` 24.5 ms (CPU) and the 3D view ~35 ms on the GPU.
It was the **Debug build** (`Build/windows-debug`); Release ran the same scene uncapped at ~1.2 ms a frame. Two causes:

| Cause | Fix | Debug, first person (uncapped) |
|---|---|---|
| bgfx's `bgfx_compile_shaders` compiles every shader with `-O 0` in Debug: the floor's shader (4 lights, 3×3 shadow taps, fog) ~35× slower on the GPU | `toms_compile_shaders` (`cmake/TomsShaders.cmake`): the same, `-O 3` in every configuration (bgfx's file not edited) | 37.8 → **5.9 ms** a frame |
| the walking scene looked into `stage3d.json`'s json every frame, for every sprite (`value()` copies whole objects); the floor's stage row was made and turned to text 3 times a frame | `Game::Stage3DView` (`f_LoadStage3DView`): its values read once; the row and its key kept until the floor changes (`f_Walk3DStage`, `f_Walk3DStageKey`, `BattleStage::f_Request` with the key) | `render.walk3d` 24.5 → **1.8 ms** |

Release, first person, uncapped: 1.2 → 0.45 ms a frame. **Judge speed in Release** (`Build/windows-release`); Debug is for
stepping through code.

**The main screen at 54 fps (Debug, the same day).** Its "GPU 17.8 ms" was the wait for the screen (with vsync the GPU
figure grows to fill the frame); the frame was CPU: `update.ui` 7.3 ms and `update.game` 5.6 ms.

| Cause | Fix | Debug, main screen, the owner's save (2670×1956, uncapped) |
|---|---|---|
| every third-party library unoptimised in Debug (RmlUi most: `update.ui`) | `cmake/TomsDependencies.cmake`: in Debug (MSVC) the fetched libraries are compiled `/O2 /Ob2` (no `/Od`, `/Ob0`, `/RTC1`); the runtime `/MDd` and `_DEBUG` stay, so they share the game's STL. The game's own code stays `/Od`. `TOMS_DEBUG_OPTIMIZE_DEPS=OFF` turns it off | `update.ui` 7.3 → 4.5 ms |
| the Events tab's news dot made the whole event log every frame (every chapter and event, with its texts): 5.6 ms with a save well into the story | looked at twice a second (`m_iEventLogCheckEveryMs`); measured as `update.event_log` | `update.game` 5.75 → 0.3 ms |
| together | | **87 → 165 fps** (Release: ~2400 fps) |

**Where it writes** (the owner: dumps, logs and test data in a folder git does not take): `log/toms.log` and
`log/perf_dumps/` beside the game, `**/save/cache/` (the sky cache) and `perf_dumps/` (the old place) ignored too.

## 4c. The game stops as a fight begins (2026-12-28)

The owner: "while shooting the whole game is stuck" (bow, floor N01, Debug build). The dump of that run shows one frame of 1298 ms in
`update.backdrop` as the fight began. A long freeze during the shot itself was not found: pulls, hits and misses run at 20–48 ms a frame.

| Cause | Fix | Debug |
|---|---|---|
| the first fight read and parsed `battle.particle` (1.1 MB) on the game's thread | `cParticleRes::f_ReadAhead`: read and parsed on another thread when the game starts; the first `f_Get` takes it (`cResourceManager::f_ParkAhead` / `f_TakeAhead`) | worst frame at the fight's start about 1300 → 184 ms |
| a finger held and moved during a monster's attack drew its line point by point: one more UI element every frame, without a limit (about 0.8 ms each) | a point only every 3 pixels, the line drawn in at most 24 pieces (`toms::f_ThinStroke`) | climbing for as long as it is held → stays at about 27 ms |

What is left of the 184 ms is the 3D figures going to the GPU for the first time (about 110 ms in Debug).

**Freezes in the log.** After a dump the checker is quiet for 30 s, so a second freeze soon after was not recorded. Every frame longer than
250 ms (`m_dFreezeMs`) now writes a line to `log/toms.log`: `freeze: 1298 ms: update.game 1279.0, ... (battle, stage N01)`.

## 5. Files

| What | Where |
|---|---|
| The checker (sections, counters, history, the dump) | `src/core/engine/perf.h` |
| The window (F4) | `src/core/engine/perf_window.h` (`toms::perf::cPerfWindow`, its own object: `f_Draw`, `f_StepFont`, `f_Summarize`; docs/project/12 §8) |
| The view names, the frame's GPU numbers; the window made and drawn | `src/game/src/game_session.cpp` (`f_NameViews`, `f_EndPerfFrame`, `m_oPerfWindow`) |
| bgfx's statistics | `src/engine/src/bgfx_host.cpp` (`f_BgfxHostFrameStats`, `f_BgfxHostSetProfiler`, `f_BgfxHostSetViewName`) |
| The options, `frame.present`, the dump at exit | `src/game/src/main_sdl.cpp` |

## Decided on 2026-12-24

From the decision planner ([project 16](../project/16_DECISION_PLAN.md)).

| Question | Answer | Decided by |
|---|---|---|
| **A render thread (desktop):** bgfx already records every draw call into its own command buffer, and `bgfx::frame()` hands it to the GPU; today it does that on the game's thread (`bgfx_host.cpp` calls `bgfx::renderFrame()` before `init`). Give bgfx its own render thread, so the GPU work of frame N overlaps the update of frame N+1? | Not now. Only if F4 shows that handing the picture to the graphics card takes a real share of a frame | Claude |
