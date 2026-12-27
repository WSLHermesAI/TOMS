# C++ rule: files of about 650 lines, headers that only name types

**The owner, 2026-12-16:** "line limit is around 650, if the file is too big please create a new folder make the object
split and make header simpler to improve compile speed (hide the thing other header not required, only expose as class
something or struct something, then include in cpp)"; and "too much things in one file is not allowed, it should make
something reusable".

This is a rule for all new and changed C++ of the project (short form in `CLAUDE.md`). It goes with
[12_CPP_NAMING.md](12_CPP_NAMING.md) §8: a feature is its own object.

## 1. The limit

- **A `.h` or `.cpp` has about 650 lines or fewer.** A few lines over is fine; a new job in a file at the limit is not.
- **Look before adding.** If the change would push a file past the limit, split the file first, then add.
- **Exempt:** lists of names (`text_keys.h`, `field_keys.h`) and third-party code (`src/third_party/`, downloaded
  libraries, `AIGamestyle`).

## 2. How to split a file that is too big

1. **Find its jobs.** A part with its own state or drawing becomes its own class, made once, its data handed in (12 §8).
   Only what is left is cut into files by subject.
2. **Make a folder named after the object**, beside its public header:

   ```
   systems/story/story_system.h            the public header: stays, so no #include elsewhere changes
   systems/story/story_system.cpp          the main part
   systems/story/story_system/             the rest
       story_talk.cpp  story_trial.cpp  story_village.cpp  ...
   ```

3. **Private headers go inside the folder** and only its own files include them (`core/map_objects/map_looks.h`,
   `core/game_scenario/scenario_parts.h`).
4. **Name a file by what it does** (`story_talk.cpp`), never `part2.cpp`.
5. **A function over about 80 lines is cut too**, into functions or an object.

## 3. Headers: name the type, include it in the `.cpp`

| The header uses the type as | Write in the header |
|---|---|
| a parameter or return value, a reference, a pointer, a `std::unique_ptr` / `std::shared_ptr` | `class cX;` or `struct sY;` |
| a member held by value, a base class, a default argument, an inline function that looks inside | `#include` its header |

- **Shared lists of names:** `core/game_fwd.h` (the game's types) and `engine/json_fwd.h` (json without its 24,000 lines).
  A type missing from `game_fwd.h` is added there, as `class` or `struct` just as it is declared.
- **A class holding a `std::unique_ptr` to a named type** declares its destructor in the header and writes it in the `.cpp`.
- **`cGame`'s systems are held this way** (the owner, 2026-12-16): `game_parts.h` has the `std::unique_ptr` and, beside it, a
  reference under the system's name, so calls stay `m_oBattleSys.f_X()`. `game_parts.cpp` makes them; `game_calls.cpp` has
  the calls `cGame` hands to them for the hosts. A new system is added the same way, never by value.
- **Never keep a reference to a constant** (`static constexpr`) in a system's `sData`: keep the number. The compiler may
  hand over a temporary copy, and the reference then points at dead memory.
- **Each `.cpp` includes what it uses itself**, and does not count on another header bringing it.
- **No header that includes everything.** `game_types.h` was one; it is gone and must not come back.

```cpp
// battle_ui.h
#include "game_fwd.h"
class cBattleUi {
public:
    void f_Build(toms::sUiState& l_oUi);   // only named here
};

// battle_ui.cpp
#include "battle_ui.h"
#include "ui_state.h"                      // what is inside sUiState
```

## 4. After a split

1. Add the new files to their CMake list (`src/game/CMakeLists.txt`, `src/core/engine/CMakeLists.txt`,
   `src/engine/CMakeLists.txt`).
2. Run `tools\build.cmd`, then `tools\test.cmd`. A file reported as "NOT MAPPED" gets a rule in `tools/test_select.py`.
   Its patterns must match the folder too: `story_system*`, not `story_system.*`.
3. Run `python tools/naming/check_names.py`.
4. Correct the comments and documents that name the old file.
5. **A pure move changes no behaviour.** For a big one, build the version before it as well and compare: the same
   scenarios' screenshots, and the same seeded `--sim` climbs.

## 5. Where the code is (2026-12-16)

`src/core`, `src/game`, `src/engine` and `src/editor` follow the rule. The longest code file is `touch_play.cpp` (663 lines).

| Split | Into |
|---|---|
| `gltf_model`, `gltf_physics` | `engine/gltf/` |
| `anim_clip`, `anim_player` | `engine/anim/` |
| `particle_fx` | `engine/particle/` |
| `bgfx_renderer`, `gltf_renderer` | a folder of the same name in `src/engine/src/` |
| `main_sdl`, `game_session`, `game_ui` | a folder of the same name in `src/game/src/` |
| `game_ui_system` | `game_ui_system/`: `cBattleUi`, `cTouchPlayUi`, `cTitleUi`, `cScreensUi`, `cSystemPageUi`, `cPlayerMenuUi` |
| `battle_system`, `story_system`, `walk_view3d`, `auto_pilot`, `map_objects`, `game_scenario` | a folder of the same name |
| `bed_window` (battle editor) | `src/editor/src/bed_window/`: `cBattleData`, `cMonsterList`, `cBattleBar`, `cSetupsBar`, `cGrowthCalculator`, and an object for each tab |
| `bed_play_tools` | `bed_play_tools/`: the replay bar, and the Replay, Tuning and Auto-play tabs |
| `bed_symbols`, `uied_window` | a folder of the same name in `src/editor/src/` |

Rebuild of `toms_game`, measured once each:

| After | Before | Now |
|---|---|---|
| editing `game.h` | 23 s | 15 s |
| editing `menu_state.h` | 23 s | 20 s |
| editing `battle_system.h` | 23 s | 21 s |
| touching every core and game `.cpp` | 38 s | 42 s (more files) |

The same day, `cGame`'s ten systems held by pointer. Rebuild of everything, editors included (two or three runs each):

| After editing | By value | By pointer | Files compiled |
|---|---|---|---|
| `battle_system.h` | 30 s | 17 s | 63 → 35 |
| `game_ui_system.h` | 29 s | 15 s | 56 → 28 |
| `story_system.h` | 28 s | 15 s | 56 → 26 |
| `floor_rules.h` | 28 s | 15 s | 55 → 26 |
| `game_art.h` | 30 s | 15 s | 60 → 24 |
| `walk_view3d.h` | 27 s | 12 s | 52 → 19 |
| `game.h` | 24 s | 25 s | 41 → 42 |
