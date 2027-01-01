# 17. A faster build: the common library and the small name headers (2026-12-27)

中文：[zh_TW/17_BUILD_SPEED.md](zh_TW/17_BUILD_SPEED.md).

The owner asked for the code that hardly changes any more to go into a library of its own, so that a build does not take so long.
It is done, and it shows what really costs the time.

## 1. What was measured

On this PC, `windows-release`, everything built (game, editors, tests):

| Change | Before | After |
|---|---|---|
| nothing | 7 s | 7 s |
| one small `.cpp` of the game | 10 s | 10 s |
| `field_keys.h`, which nearly every file reads | 66 s | 58 s |
| a new name for one area, now in its own header (`names/cinema_names.h`), the game only | about 60 s, as `field_keys.h` | **11 s** |

**The library alone saves little.** Its files were already compiled once and then left alone. What made builds slow was adding a name to a
header that nearly every file includes, and almost every feature does that. The small headers of §3 are the real gain.

## 2. The common library: `src/core/engine/`

| Library | Holds |
|---|---|
| `toms_anim` | node animation |
| `toms_fx` | particles |
| `toms_engine` | the rest: glTF, pictures, resources, jobs, timers, fonts, downloads |
| `toms_physics` | glTF physics; the game does not link it |

- The list of files is in [src/core/engine/CMakeLists.txt](../../src/core/engine/CMakeLists.txt). It replaces `engine_sources.cmake`.
- **Nothing in it includes a header of the game**, so a change in the game never compiles it again. The tools link the same libraries instead
  of compiling copies of their own.
- **`toms_pch.h`** holds the large headers that never change (json, glm, the standard library), read once for all files. Windows and the web. Never put a
  header of the project in it. `-DTOMS_PCH=OFF` turns it off.

## 3. A new name goes into its area's own header

`src/core/game/core/names/<area>_names.h`, for example `cinema_names.h`. It can hold that area's data fields (`toms::field`), UI names
(`toms::ui`) and other names. Only that area's files include it.

- **Leave `field_keys.h`, `game_names.h` and `ui_names.h` alone** for new names. What they hold stays.
- A name that is already in one of them is used from there. The checker reports a name defined twice.
- `tools/naming/check_names.py` reads the small headers too. The plain words in one (`"low"`, a camera shot) count only in files that include
  it.
- `res_keys.h` and `text_keys.h` are still made by their scripts, so a new file or line of text still compiles much.

## 4. The web build (2027-01-01)

The owner found the web build too slow and asked whether an independent library (a `.so`) would help. It would not: on the web it saves only
part of the link (about 20 s), and it makes the download larger and the threads and WebGPU's start harder. The time goes into compiling the
game and packing its models.

| On this PC | Before | After |
|---|---|---|
| the game's own code compiled again (308 files, one version) | 120 s | **66 s** |
| models and atlas pages packed for the second version | 35 s + 9 s | **under 1 s** |
| nothing changed | 7 s | 7 s |

- **Precompiled headers on the web too:** `toms_pch.h` (§2), one for each version. The `.wasm` stays the same size. `-DTOMS_PCH=OFF` turns it
  off.
- **Packed once:** the single-threaded and the multithreaded build keep the packed models, the atlas pages and the encoded pictures in
  `Build/web-shared/`. Each build keeps its own stamps (`Build/<preset>/web_pack/`), so one never makes the other link again. Both can be built at
  the same time: `tools/web/shared_folder.py` lets one pack while the other waits.
- **Build one version while working:** `tools\build_web.cmd` is the single-threaded one; `tools\build_web.cmd mt` is needed only to publish.
- **Always use `tools\build_web.cmd`, never `emcc` with another `EM_CONFIG`.** Emscripten compares the spelling of its folder (`D:/Work` and
  `D:\Work` differ) and clears its system libraries when it changes. The next build then compiles everything again.

## 5. What could come next

| Idea | Gain | Cost |
|---|---|---|
| Split `field_keys.h` by area when that area is next changed | those areas become as quick as §3 | small, a step at a time |
| Split `text_keys.h` by its groups in the script that makes it | a new line of text: from about a minute to seconds | one change of the script, and the includes |
