# 02 — Build, run and debug in Visual Studio

TOMS is a CMake project. Visual Studio opens it directly with **Open Folder**; there is no
`.sln` to generate or commit.

## 1. Open the project

1. Run `tools\check_env.cmd` once (see [01](01_INSTALL_WINDOWS.md)).
2. Visual Studio → **File → Open → Folder…** → select the **`TOMS`** folder (the repository root,
   the one with `CMakeLists.txt` and `CMakePresets.json`).
3. Visual Studio reads `CMakePresets.json` and starts configuring. Watch **View → Output →
   CMake**.
   - The **first configure downloads bgfx, SDL3, Dear ImGui, glm, FreeType and RmlUi** (a few
     minutes; they are compiled by the first build). Later configures are fast. The sources are
     downloaded once into `Build\_deps-src` and shared by every preset; each preset keeps only its
     own compiled copy in `Build\<preset>\_deps`.
   - If a prerequisite is missing, a popup explains what and where to get it
     ([01](01_INSTALL_WINDOWS.md)). The same text is in the CMake output.

## 2. Pick a configuration

The toolbar's configuration dropdown lists the presets:

| Preset | Builds | Use it for |
|---|---|---|
| **Windows x64 Debug (game + editor)** | `toms_game` and the Qt editors | stepping through code |
| **Windows x64 Release (game + editor)** | same, optimized with debug info | normal play testing |
| **Windows x64 Shipping (game only, no Qt)** | `toms_game` only; Qt is not searched for | what ships; works on machines without Qt |
| CI (no popups) | like Release, never shows popups | build servers |

Build outputs go to `Build\<preset>\bin\`.

## 3. Run and debug (F5)

Choose the startup item in the **Select Startup Item** dropdown (next to the green ▶):

| Startup item | What it runs |
|---|---|
| **toms_game.exe** | the game; bgfx picks the backend (Direct3D 11 on Windows). Another backend: add `--renderer=d3d12`, `vulkan` or `opengl` to its arguments |
| **battle_editor (monsters, weapons, test battles)** | the battle editor; the real game runs in the middle ([13](../gameplay/13_BATTLE_EDITOR.md)) |
| **atlas_editor (game atlas)** | the sprite atlas editor with `art_raw\atlas\game.atlasproj` open ([04](../engine/04_ATLAS_TOOL.md)) |
| **atlaspack (rebuild game atlas)** | `atlaspack build art_raw\atlas\game.atlasproj --all-variants`, no window |
| **anim_editor (preview clip)** | the animation editor with `tests\smoke\anim_preview.anim` open |
| **gltf_viewer (skinned test model)** / **(Fox sample)** | the glTF viewer on a test model; the Fox needs `tools/gltf_viewer/fetch_samples.py` first |

The named items come from `launch.vs.json`; each `name.exe (bin\name.exe)` item is added by Visual Studio for
every program the build makes and runs it with no arguments.

Breakpoints in the old game code (`src\core\game\...`) hit in **both** executables, because both
link the same `toms_core` library.

### Game controls

Arrows/WASD move · click/tap a map tile to walk there (a monster, door or item: walk up and step in) · Enter/Space interact/attack · F defend · G super · H active · I inventory ·
B store · Tab stage select · F1 debug overlay · F2 styling spike · Esc menu/back.
UI ([01](../gameplay/01_RMLUI.md)): F5 reload `assets\media\ui` · F8 RmlUi debugger.

### Editor

- **Play (bgfx)** tab: click the view to give it the keyboard, then play as in the game.
- **Stages** dock: double-click a stage to load it into the running game.
- **Session** dock: renderer name, fps, quad/draw-call counts, *Restart game*, the debug overlay
  and bgfx stats toggles.
- **Stage editor** tab: the existing Qt stage editor (`src\editor\stage`), embedded unchanged.

## 4. Command-line options (Debug → *Debug and Launch Settings*, or a terminal)

| Option | Meaning |
|---|---|
| `--renderer=auto\|d3d11\|d3d12\|vulkan\|opengl` | bgfx backend (editor: environment variable `TOMS_RENDERER`) |
| `--assets=<dir>` | the media folder, with `assets\data` next to it (default: environment `ASSET_DIR`, else `assets\media` next to the exe, else the checkout's `assets\media`) |
| `--stage=<id>` | first stage, e.g. `stage03` |
| `--no-vsync` | uncapped frame rate |
| `--stats` | bgfx on-screen stats |
| `--fps` | start with the performance line on (F3 toggles it): FPS, frame time, backend, sprite path, compute support, quads, draw calls |
| `--fx-gpu-threshold=N` | particle emitters above N particles are simulated on the GPU (0 = never); this run only. The saved setting is `particleGpuThreshold` (desktop 5000, phones 3000) |
| `--sprite-path=auto\|instancing\|compute\|cpu` | how the sprite batch makes its vertices; auto = instancing (fastest measured), else compute, else CPU. `--no-instancing` = `cpu` |
| `--frames=<n> --screenshot=<file.png>` | run n frames, save a PNG, quit (smoke tests) |
| `--keys=enter@30,enter@60` | press keys at given frames (smoke tests) |
| `--clicks=222:140@130` | left-click at a design-space point (1024×768) at a frame (smoke tests) |

Environment variables (debugging, from the old build): `TOMS_HIDE`, `TOMS_SPLIT_NODE`, `TOMS_RENDER_DEBUG`.

The startup items run in `Build\<preset>\bin`, so `log\toms.log` and the `save\` folder are
written there.

## 5. Build without opening Visual Studio

```bat
tools\build.cmd                 :: windows-release
tools\build.cmd windows-debug
tools\build.cmd windows-shipping
```

The script finds Visual Studio with `vswhere`, loads the MSVC x64 environment, and uses Visual
Studio's bundled CMake and Ninja.

Tests: `tools\test.cmd` runs all of them (unit, screenshot smoke tests, web), and Visual Studio's
**Test → Test Explorer** lists the same ones. The unit tests are one program, `toms_tests`
(debug one with **toms_tests.exe** and the test's name as its argument). See [08_TESTS.md](08_TESTS.md).

**Particle effects:** **particle_editor.exe** opens the particle editor (open a `.particle` file with File >
Open, e.g. `assets/media/fx/battle.particle`). `toms_game --fx=<file>#<effect>` plays one effect over the
game, e.g. `--fx=docs\examples\fx_recipes.particle#heal` ([07](../engine/07_PARTICLES.md)).

Quick manual screenshots (render the title screen, then stage 1, and write PNGs; the editor also writes
`<name>_window.png` with the whole window):

```bat
cd Build\windows-release\bin
toms_game.exe --frames=60 --screenshot=title.png
toms_game.exe --frames=120 --keys=enter@30 --screenshot=stage.png
ui_editor.exe --smoke=editor.png
```

## 6. Debugging tips

- **GPU capture:** start RenderDoc, *Launch Application* → `toms_game.exe`. With `--renderer=d3d11`
  captures are the most reliable.
- **Which backend is running?** The console prints `bgfx ... ready: renderer=Direct3D 11`; the
  editor shows it in the *Session* dock.
- **Shaders:** edit `src\engine\shaders\*.sc` and build. shaderc recompiles them into headers that are
  embedded in the exe, so there are no shader files to copy.
- **UI screens (RmlUi):** edit `assets\media\ui\*.rml` / `.rcss` while the game runs and press F5;
  F8 shows the element tree and computed styles. No rebuild needed.
- **Hot keys in the editor do nothing?** Click the game view first; it needs keyboard focus.
- Problems: [04_TROUBLESHOOTING.md](04_TROUBLESHOOTING.md).

## 7. Every C++ program: Visual Studio, and no missing-DLL popup

The owner's rule (2026-11-09). It applies to every C++ program in TOMS and in `AIGamestyle`: the game, the editors,
the tools, the tests and the stand-alone apps.

1. **It builds, runs and debugs in Visual Studio with F5.**
   - **TOMS:** the program is a target of the root `CMakeLists.txt`, so Open Folder lists it. If it needs arguments
     or a working folder, it gets a named item in `launch.vs.json`.
   - **A stand-alone app** (its own CMake project, like `AIGamestyle/ComfyLive`): a `make_vs_solution.bat` writes a
     solution that has the program as its startup project, a debugger working folder, and Qt's `bin` on the
     debugger's PATH.
2. **A `.bat` or `.cmd` builds it, and the built program starts from a double-click with no "missing DLL" popup.**
   - **TOMS:** `tools\build.cmd`. A stand-alone app has its own `build.cmd`.
   - **Qt programs:** run windeployqt after the build, and copy the `offscreen` platform plugin if it has
     `--selftest` or `--screenshot` modes.
   - **Other libraries:** link them statically (as SDL3 is), or copy their DLLs next to the exe after the build.
   - **Never rely on PATH:** a double-click and F5 do not use your terminal's PATH.
3. **Check it:** `python tools/check_exe_dlls.py` reads every built exe's import table and follows each DLL the way
   Windows does (the exe's folder, System32, the Windows folder), recursively, plus Qt's platform plugin. It covers
   every `Build\windows-*\bin` and the AIGamestyle apps' build folders, or the folders and exes you give it. Exit 0
   means no program would stop with a missing-DLL popup. Run it after adding a program or a DLL dependency.
   Measured 2026-11-09: 46 of 46.

The Visual C++ runtime (`vcruntime140.dll`, `msvcp140.dll`) is installed in System32 with Visual Studio. A PC
without it needs `vc_redist.x64.exe`, which windeployqt copies next to the Qt programs.
