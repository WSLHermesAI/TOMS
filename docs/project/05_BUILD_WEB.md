# 05 — Build the web (browser) version

The web version is the same `toms_game` as the desktop game: SDL3 + bgfx + the unchanged TOMS game
code, compiled to WebAssembly with Emscripten. In the browser, bgfx draws with **WebGL2**. No
plugin or install is needed; it runs in current Chrome, Edge, Firefox and Safari.

## Release package

Double-click **`TOMS_Launcher.bat`** in the repository root and pick Web > "Build the web game" (or run
**`tools\release_web.cmd`**). It runs `tools\build_web.cmd release` and
`tools\build_web.cmd mt` (the multithreaded variant, [02](../engine/02_THREADS.md)), then `tools\package.ps1 -Target web`,
which writes **`Build\dist\TOMS-web\`** (and `Build\dist\TOMS-web.zip`):
`index.html` (the page; it loads the threaded build where the browser allows threads and the single-threaded
one otherwise), `toms_game.<stamp>.js/.wasm/.data` and `toms_game_mt.<stamp>.js/.wasm/.data` (version-stamped so
caches never mix releases; the stamp is in `version.txt`), `coi-serviceworker.js` (gives hosts like GitHub Pages
the headers threads need), plus `.htaccess`
(Apache) and `web.config` (IIS) that serve `.wasm` as `application/wasm`. Upload those files to one
folder of any static web server and open the folder's URL. For GitHub Pages use `tools\publish_web.cmd`
([07](07_PUBLISH_GITHUB_PAGES.md)). Verified 2026-09-27 by serving a copy of
the folder with a plain static server and running `tools/web_smoke_test.mjs` against `/`.

## Quick start (Windows)

```bat
cd TOMS
tools\build_web.cmd            :: builds Build\web-release-windows\bin\toms_game.html
tools\serve_web.cmd            :: serves it and opens http://localhost:8099/toms_game.html
```

Run both from **cmd, PowerShell or Explorer** (double-click). Not from Git Bash: launched from
there, the emsdk setup does not take effect and the script stops with "emsdk not found".

The first `build_web.cmd` can take a while (see §2, step 3). Later builds are incremental.

## 1. What you need

| What | Why | Get it | Checked by |
|---|---|---|---|
| Everything for the desktop build ([01](01_INSTALL_WINDOWS.md) §1) | Visual Studio's CMake + Ninja; a desktop build supplies the host `shaderc.exe` | see 02 | `tools\check_env.cmd` |
| **Emscripten SDK (emsdk)** | the C++ → WebAssembly compiler | https://emscripten.org/docs/getting_started/downloads.html | `check_env.cmd` ("Emscripten SDK"), `build_web.cmd` |
| A browser | to play it | Chrome / Edge / Firefox | — |

**Installing emsdk** (once):

```bat
cd D:\Work
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk
emsdk install latest
emsdk activate latest
```

`build_web.cmd` and `check_env.cmd` look for emsdk in this order: the `EMSDK` environment
variable, `..\..\emsdk` next to the TOMS checkout (on this machine `D:\Work\emsdk`),
`%USERPROFILE%\emsdk`, `C:\emsdk`, `D:\emsdk`. If yours is elsewhere, set `EMSDK` to its folder.
If none is found, a popup explains how to install it and links to the download page.

Tested with **Emscripten 6.0.9**. The configure warns if Emscripten is older than 3.1.60.

You do **not** need Node.js or Python separately: emsdk contains both, and `serve_web.cmd` uses
emsdk's Python for the local web server.

## 2. What `build_web.cmd` does

1. **Finds and loads emsdk** (`emsdk_env.bat`), so `emcc` and emsdk's `node` are on PATH.
2. **Finds CMake and Ninja**: Visual Studio's copies (through `vswhere`), otherwise PATH.
3. **Finds a host `shaderc.exe`** in `Build\*\bin\`. Shaders are compiled on *this* machine
   at build time, so the web build needs a Windows `shaderc.exe`, the same one the desktop build
   uses. **If none exists yet, it first builds the `windows-shipping` desktop preset** to get one.
   That is the slow part of a first run.
4. **Configures and builds** the preset `web-release-windows` (or `web-debug-windows`), passing
   the shaderc path.

Build options:

| Command | Preset | Output folder | Use |
|---|---|---|---|
| `tools\build_web.cmd` or `tools\build_web.cmd release` | `web-release-windows` (Release) | `Build\web-release-windows\bin\` | what you publish (~5.3 MB, about 1.7 MB downloaded with gzip) |
| `tools\build_web.cmd debug` | `web-debug-windows` (Debug, DWARF) | `Build\web-debug-windows\bin\` | stepping through C++ in Chrome DevTools |

Set `TOMS_NO_POPUPS=1` before running it to suppress the prerequisite popups (build servers).

### Output

| File | Size (release) | What |
|---|---|---|
| `toms_game.html` | 3 KB | the page (from `src/game/web/shell.html`) |
| `toms_game.js` | 0.25 MB | Emscripten's loader |
| `toms_game.wasm` | 7.0 MB | the game, including RmlUi and the WebP decoder |
| `toms_game.data` | 16.3 MB (2026-11-23) | `assets/media` (sprites, sfx, UI documents; no fonts) + `assets/data`, mounted at `/assets` and `/data` |

These four files are the whole game. Copy them to any static web host.

**Keeping `.data` small** (the owner, 2026-11-23: "the data file is too large", 43.5 MB → 16.3 MB):

- **The atlas pages are WebP** (quality 90, alpha kept: 17.5 MB of PNG → 3.8 MB). The build converts
  `assets/media/atlas/*.png` with `tools/web/pack_webp.py` into `Build/<preset>/web_pack/atlas/` (only pages whose PNG
  changed) and packs them at the PNGs' place; the PNGs are left out. The `.atlas` files still name `x.png`: the game
  reads `x.webp` when `x.png` is missing (`src/core/engine/vfs.h` `f_VfsWebpTwin`) and tells the format by its bytes
  (`image_decode.cpp`, libwebp's decoder). The repo keeps only the PNGs; the desktop and the tools never see WebP.
  By hand: `python tools/web/pack_webp.py <png folder> <out folder> [--quality 90] [--skip "brawler*"]`.
- The 3D floors' normal maps are JPG (`stage3d/looks/*/<part>_n.jpg`).
- The package is LZ4-compressed (`-sLZ4=1`): the clips' and data's text shrink a lot.
- Left out: the fonts (the browser draws text), `env/`, the brawler showcase (`atlas/brawler*`, `anim/brawler*`).

## 3. Play it

```bat
tools\serve_web.cmd              :: release build, port 8099
tools\serve_web.cmd debug 8100   :: debug build on another port
tools\serve_web.cmd mt           :: the multithreaded build (tools\build_web.cmd mt)
tools\serve_web.cmd dist         :: the package of tools\release_web.cmd, as a player gets it
```

The server (`tools\serve_web.py`) sends the two cross-origin-isolation headers, so threads work locally.

Browsers refuse to run WebAssembly from `file://`, so opening `toms_game.html` by double-click
does not work. Use the server. Stop it with Ctrl+C.

URL options (the web equivalent of the desktop command line):

| URL | Effect |
|---|---|
| `toms_game.html?stage=stage03` | start on another stage |
| `toms_game.html?stats` | bgfx on-screen stats |
| `toms_game.html?keys=enter@60` | press Enter at frame 60 (automated tests) |

Controls are the same as desktop (arrows/WASD, Enter, Esc / ≡ for the player menu, C, I, B, Q / E, Tab, F1). Touch and
mouse work through the on-screen pad; holding an arrow plate keeps walking. The page has no buttons of its own (since
2026-10-10): Fullscreen is a row on the player menu's System tab, the backpack is its Items tab
([../gameplay/03_PLAYER_MENU.md](../gameplay/03_PLAYER_MENU.md) §2, §7). The game asks the page (`tomsToggleFullscreen` in `shell.html`) a frame
after the click, while the click's user activation still holds; if a browser refuses anyway, the next tap or key does it.

## 4. How the web build works

| Topic | Web behaviour | Where |
|---|---|---|
| Entry point | the same `main_sdl.cpp`; the browser calls one frame per display refresh (`emscripten_set_main_loop_arg`) instead of a while-loop | `src/game/src/main_sdl.cpp` |
| Window | `shell.html` sizes the canvas with CSS (full viewport); SDL follows it and sets the drawing buffer to CSS size × `devicePixelRatio`; the game checks the size every frame and resets bgfx when it changes; the game letterboxes 1024×768 inside. (Not `SDL_WINDOW_FILL_DOCUMENT`: at fractional display scaling its probe failed and the canvas stayed 1×1.) | `src/game/web/shell.html`, `main_sdl.cpp` |
| Renderer | bgfx `OpenGL ES 3.0` = WebGL2; the canvas selector (`#canvas`) is passed as the window handle | `main_sdl.cpp`, `src/engine/src/bgfx_host.cpp` |
| Shaders | only the ESSL (WebGL2) profile is compiled, by the host `shaderc.exe`, and embedded | `src/engine/CMakeLists.txt`, `cmake/TomsDependencies.cmake` |
| Colours | no sRGB (WebGL has no sRGB backbuffer); same look as the old WebGL build, darker than desktop | `bgfx_renderer.cpp`, `bgfx_host.cpp` |
| Text and UI | RmlUi, same documents as desktop (`assets/media/ui`); the browser draws the text with the device's fonts (per-language `web_font` in `text.json`), so no font file ships | `src/engine/src/rml_canvas_font.*`, [01](../gameplay/01_RMLUI.md#fonts) |
| Renderer object | the core code's `new Renderer()` builds the bgfx renderer on web too (`compat/renderer.h`) | `src/game/compat/` |
| Saves | IndexedDB mounted at `/save` (IDBFS); the core save code syncs after each write; slots re-read when the initial load finishes | `main_sdl.cpp` (`jsRefreshSlots`) |
| Files | `toms_game.data` holds only the core; every other file is in `bin/assets/`, listed with its md5 in `bin/web_files.json`, downloaded when a floor or battle first needs it (`assets/<path>?h=<md5>`) and kept in IndexedDB at `/dlcache`; the title is the sea only ([engine 26](../engine/26_WEB_DOWNLOAD_ON_DEMAND.md)) | `tools/web/file_plan.py`, `src/core/engine/downloads.*`, `game_downloads.cpp` |
| Phones | viewport < 900×560 css px: pad plates ×1.2, UI ×1.5 (game resolution unchanged); portrait shows "rotate your device" | `main_sdl.cpp`, `src/game/web/shell.html` |
| JS hooks | `jsRefreshSlots`, `jsInventory` (the player menu's Items tab), `jsFrameCount`, `jsTitleOpen` (callable with `Module.ccall`) | `main_sdl.cpp` |

Why the build uses a host `shaderc.exe`: otherwise bgfx.cmake compiles glslang, tint,
spirv-cross and shaderc themselves to WebAssembly and runs them under node. That is roughly three
times as much to compile, it ran out of memory at full parallelism (WSL, 2026-09-25), and it pulls
in `bimg_encode`, whose etcpak code does not compile for wasm. With a host shaderc the web build
has 348 steps. `bimg_encode` is also excluded from the default build, since nothing we ship
encodes textures.

## 5. Testing and debugging

**Automated smoke test** (headless Chrome or Edge, no clicking): start the server, then

```bat
tools\serve_web.cmd
D:\Work\emsdk\node\24.19.0_64bit\node.exe tools\web_smoke_test.mjs http://127.0.0.1:8099/toms_game.html out\web_smoke
```

It loads the page, presses Enter (new game), opens the in-game menu and saves, reloads the page,
and checks that the save came back from IndexedDB. It prints the game state after each step and
writes screenshots to the given folder. Exit code 1 if the game never started. An optional third
argument sets the window size, e.g. `844,390` for a phone in landscape. Page code and tests must
wait for `window.tomsReady` before calling `Module.ccall`: debug builds abort if C++ is called
before the runtime is initialised.

- **C++ breakpoints in the browser:** build `tools\build_web.cmd debug`, serve it with
  `tools\serve_web.cmd debug`, and install the Chrome extension *C/C++ DevTools Support (DWARF)*.
  The C++ sources then appear under DevTools → Sources.
- **Console output** (`printf`, the game log, bgfx messages) goes to the browser console (F12).
  A fatal error is also shown on the page.
- **Harmless console noise:** `WebGL: INVALID_ENUM: getInternalformatParameter` (bgfx probing
  texture formats at startup), `ScriptProcessorNode is deprecated` and "AudioContext was not
  allowed to start" (audio starts after the first click or key, as browsers require).
- Almost everything can be debugged in the desktop build in Visual Studio instead. Only
  browser-specific issues (IndexedDB, touch, canvas size) need DevTools.

## 6. Linux / WSL

The presets `web-debug` / `web-release` are the Linux twins (`tools/check_env.sh` checks the
prerequisites). On Linux there is usually no host `shaderc`, so the build falls back to compiling
shaderc to wasm and running it with node: build with few jobs (`--parallel 2`) on a 16 GB machine.
Pass `-DTOMS_HOST_SHADERC=<path>` to use a native Linux shaderc instead. **This path has not been
re-run since the `bimg_encode` fix**; the Windows path is the tested one.

## 7. Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| Popup / console "Emscripten SDK (emsdk) not found" | emsdk not installed, not in a searched folder, or the script was started from Git Bash | install emsdk (§1); set `EMSDK`; run from cmd/PowerShell/Explorer |
| `build_web.cmd` jumps to a wrong label or error | the `.cmd` file lost its CRLF line endings (cmd.exe misparses LF-only batch files after a `call`) | the root `.gitattributes` keeps `*.cmd` as CRLF; re-checkout the file |
| First build takes long | no host `shaderc.exe` yet, so the desktop shipping preset is built first | expected once |
| Configure warning "No host shaderc found" | building without a desktop build | run `tools\build.cmd windows-shipping` once, or pass `-DTOMS_HOST_SHADERC=` |
| Page stays on "Loading…" or is black | opened from `file://`, or the `.data` file is stale in the browser cache | use `serve_web.cmd`; hard-reload (Ctrl+F5) |
| Page black but the console shows `TOMS on bgfx (OpenGL ES 3.0)` | the canvas has no size (check in the console: `canvas.width, canvas.height`). Fixed 2026-09-26: builds before that used SDL's fill-document mode, which left a 1×1 canvas at fractional display scaling (e.g. 240%) | rebuild with the current `shell.html`; hard-reload |
| Continue shows no saves after reload | private browsing (no IndexedDB): saves last for the session only | use a normal window |
| No sound | browsers block audio until the first user input | click or press a key |
| The sound stops when the page is left | on purpose (2026-12-26): another tab, window or app, or the phone's home screen, stops the sound device; it goes on from there when the player is back | none |
| `This version of cmake does not support emscripten shared libraries` warnings | Emscripten's toolchain file talking about shared libs, which we do not use | ignore |
