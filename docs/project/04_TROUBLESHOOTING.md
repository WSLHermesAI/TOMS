# 04 — Troubleshooting

Start with `tools\check_env.cmd`: most problems are a missing prerequisite, and the checker names
it and links the download. Web-build problems are in [06 §7](05_BUILD_WEB.md#7-troubleshooting).

## Configure (CMake) problems

| Symptom | Cause | Fix |
|---|---|---|
| Popup "required tools are missing" | an item from [02 §1](01_INSTALL_WINDOWS.md#1-required) is missing | install it, then *Project → Delete Cache and Reconfigure* |
| `The C++ compiler is not MSVC` | the folder was configured outside a VS developer environment | open it in Visual Studio, or use `tools\build.cmd` |
| `Could not find git` / clone fails | Git missing or no network on the first configure | install Git; check proxy settings; retry the configure |
| `Filename too long` while cloning bgfx | deep third-party paths on a long checkout path | enable long paths (see check_env's advice) and `git config --global core.longpaths true`, or move TOMS nearer the drive root |
| Popup "optional tools are missing: Qt" | no Qt 6 MSVC kit found | install it ([02 §2](01_INSTALL_WINDOWS.md#qt-step-by-step)) or set `QTDIR`; the game still builds |
| `Qt kit ... is not an MSVC build` | only a MinGW kit is installed | add the *MSVC 2022 64-bit* kit in the Qt Maintenance Tool |
| The popup does not come back after I fixed nothing | it shows once per distinct problem list | the text is always in *Output → CMake*; delete the cache to see the popup again |
| Popups on a build server | — | use the `ci-windows` preset (`TOMS_POPUP_WARNINGS=OFF`) |

## Build problems

| Symptom | Cause | Fix |
|---|---|---|
| shaderc error in `*.sc` | shader syntax | the message shows the file and line; bgfx shader rules: https://bkaradzic.github.io/bgfx/tools.html#shader-compiler-shaderc |
| `d3dcompiler_47.dll` not found while compiling shaders | Windows SDK missing | install the Windows 11 SDK |
| C4819 / garbled CJK strings | a target compiled without `/utf-8` | every toms target calls `toms_target_defaults()`; add it to new targets |
| `renderer.h: vulkan/vulkan.h not found` | `src/game/compat` is not first on the include path of a new target that includes the core game headers | link `toms_core` (it carries the include order) instead of adding `src/core` include paths by hand |
| `windeployqt not found` warning | Qt `bin` folder not found | add `<Qt kit>\bin` to `PATH`, or copy the Qt DLLs next to the editor's exe (e.g. `ui_editor.exe`) |

## Runtime problems

| Symptom | Cause | Fix |
|---|---|---|
| Popup "graphics could not start" | the chosen bgfx backend failed | update the GPU driver; try `--renderer=d3d11` or `--renderer=opengl` |
| Popup "Game assets were not found" | the exe cannot find `assets\media` | restore it (`git checkout -- assets`), or pass `--assets=<path>` / set `ASSET_DIR` |
| Popup "The UI files were not found" | `assets\media\ui` or `assets\media\fonts\NotoSansCJKtc-TOMS.otf` missing | restore them: `git checkout -- assets` |
| Popup "The game UI could not start" + an `.rml` name | an RML/RCSS file has an error | the console / `log/toms.log` has RmlUi's message; fix the file and restart (or press F5 in a running game) |
| A character shows as nothing (a gap) in the UI | the character is not in the cut-down UI font | `python tools/make_ui_font.py` ([01](../gameplay/01_RMLUI.md#editing-the-ui)) |
| Yellow "!" at the top right of the game | RmlUi logged a warning | press F8 (RmlUi debugger) to read it |
| Editor starts, then "ui_editor.exe - Qt6Core.dll was not found" | Qt DLLs not next to the exe | rebuild (windeployqt runs after every link), or add `<Qt kit>\bin` to `PATH` |
| Editor: keys do nothing | the game view has no keyboard focus | click the game view |
| Editor: black view after undocking or moving the view | the native window was recreated | keep the viewport as the central widget/tab ([01 §5](../engine/01_ARCHITECTURE.md#5-qt--bgfx-in-the-editor)) |
| Saves are not where the old build put them | the working directory differs | saves go to `save\` in the working directory (`Build\<preset>\bin` under F5) |
| Screenshot or screen-recording tool shows the editor's game view as white or black | tools that capture a window through GDI cannot read a DXGI flip-model swap chain | capture the screen or desktop region instead (the editor's own `--screenshot` does this), or use `toms_game --screenshot` / RenderDoc |
| Text edges look one pixel different between `--renderer=vulkan` and Direct3D | backend rasterisation rules | expected; compare golden images per backend |

## A double-clicked .cmd does nothing

Double-clicking a tool such as `tools\test_switches.cmd` shows no window at all, and nothing runs. In Task Manager a
`WindowsTerminal` (and an `OpenConsole`) process is running with no window.

**Cause:** Windows 11 hands every console program to its *default terminal*. When that is Windows Terminal and Windows
Terminal hangs without drawing its window, every `.cmd` waits for it: the script never reaches its first line, so it
cannot show a message either. (Seen 2026-10-22: `test_switches.cmd` and every other `.cmd` stayed silent.)

**Fix:**

1. End the stuck `WindowsTerminal`, `OpenConsole` and `cmd` processes in Task Manager (or sign out and in).
2. To stop it happening again, make the classic console the default: **Settings > System > For developers >
   Terminal > Windows Console Host**. (The same as setting `DelegationConsole` and `DelegationTerminal` under
   `HKCU\Console\%%Startup` to `{B23D10C0-E52E-411E-9D5B-C09FDF709C7D}`.) Choose Windows Terminal there again to undo it.
