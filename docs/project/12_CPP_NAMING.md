# 12 — C++ naming: scope and type in every variable's name, `f_` on every function, `c`/`s`/`e` on every type

中文：[zh_TW/12_CPP_NAMING.md](zh_TW/12_CPP_NAMING.md).

The owner (2026-11-02): every variable's name says where it lives and what type it is.

```
<scope>_<type><Name>
```

- **scope:** `m_` a member, `l_` a local, `g_` a global (§1);
- **type:** a short lowercase prefix for its type (§2);
- **Name:** the name itself, starting with a capital letter (UpperCamelCase).

```cpp
struct sLook {                              // a struct: s (§3b)
    std::string m_strBase;                  // member, string
    std::map<std::string, sLookState> m_mapStates;
    const LookState* f_Find(const std::string& l_strState) const;   // a function: f_
};
int g_iFrameNo = 0;                         // global, int
void cGame::f_PopDamage(int l_iDmg, int l_iWho) {
    const bool l_bBig = l_iDmg > 100;       // local, bool
    auto l_fnShow = [this, l_iDmg](float l_fDelay) { /* ... */ };
}
```

Functions (§3) start with `f_`, then the name with a capital letter: `f_PopDamage`, `f_LoadBattleRig`. Types (§3b) start
with `c` (a class), `s` (a struct) or `e` (an enum): `cGame`, `sLook`, `eKey`.

## 1. Scope

| Prefix | Where the variable lives |
|---|---|
| `m_` | a data member of a class or a struct, public or private, static or not, including plain data structs |
| `l_` | inside a function or a lambda: function parameters, local variables, lambda parameters, loop variables, structured bindings, static locals |
| `g_` | outside any function or class: namespace scope, file scope (an anonymous namespace or `static`), `extern` |

Constants take the prefix of where they live: a `static constexpr` member is `m_` (`kBarCooldownMs` becomes
`m_iBarCooldownMs`); a constant at namespace scope is `g_`.

## 2. Type

| Prefix | Type |
|---|---|
| `b` | `bool` |
| `i` | `int`, `short`, `long` |
| `i8` `i16` `i64` | `int8_t`, `int16_t`, `int64_t` (and `long long`) |
| `u` | `unsigned`, `uint32_t` |
| `u8` `u16` `u64` | `uint8_t`, `uint16_t`, `uint64_t` |
| `n` | `size_t` (sizes, counts, indexes into containers) |
| `f` | `float` |
| `d` | `double` |
| `c` | `char` |
| `str` | `std::string` |
| `sv` | `std::string_view` |
| `psz` | a C string: `const char*`, `char*`, a `char` array holding text (`const char g_pszName[] = "..."`) |
| `v` | `std::vector` |
| `arr` | `std::array`, a C array |
| `map` | `std::map`, `std::unordered_map` |
| `set` | `std::set`, `std::unordered_set` |
| `list` | `std::list` |
| `dq` | `std::deque` |
| `pair` | `std::pair` |
| `tup` | `std::tuple` |
| `opt` | `std::optional` |
| `p` | a raw pointer (any type it points to) |
| `sp` | `std::shared_ptr` |
| `up` | `std::unique_ptr` |
| `wp` | `std::weak_ptr` |
| `fn` | `std::function`, a lambda kept in a variable, a function pointer |
| `it` | an iterator |
| `e` | an enum value or an `enum class` value |
| `j` | `nlohmann::json` |
| `v2` `v3` `v4` | `glm::vec2`, `glm::vec3`, `glm::vec4` (and the `ivec` / `uvec` ones) |
| `mat3` `mat4` | `glm::mat3`, `glm::mat4` |
| `q` | `glm::quat` |
| `o` | an object of any other class or struct (`Clip`, `Player`, `Quad`, ...) |

- A **reference** takes the prefix of the type it refers to (`const std::string& l_strName`).
- **`auto`** takes the prefix of the type it stands for.
- A type not in the table: choose a short lowercase prefix, add it to this table, then use it.

## 3. Functions: `f_`

The owner (2026-11-02, a second rule): every function's name starts with `f_`, then the name with a capital letter.

| Kind | Example |
|---|---|
| a free function | `toms::anim::f_Placement(...)` |
| a member function, static or not, virtual or not | `cGame::f_LoadBattleRig()`, `cFighterView::f_Play(...)` |
| a function in an anonymous namespace or `static` | `f_DropCrumbs(...)` |

No type prefix: `f_` already says it is a function (a variable that *holds* a function is `l_fn...` / `m_fn...`).

These keep their names, because the language or a library calls them by name:
- constructors, destructors, operators (`operator==`, conversion operators);
- `main` and the platform's entry points (`SDL_AppInit`, `android_main`, JNI `Java_...` functions);
- overrides of a third-party class's virtual functions (`bgfx::CallbackI::screenShot`, RmlUi's interfaces): the base
  decides the name;
- functions found by name: `to_json` / `from_json` (nlohmann::json), `begin` / `end` / `size` (range-for and the
  standard library), `swap`, `hash` specializations.

## 3b. Types: `c`, `s`, `e`

The owner (2026-12-05, a third rule): every type's name starts with a lowercase letter for its kind, then the name with
a capital letter.

| Kind | Prefix | Example |
|---|---|---|
| `class` (and a class template) | `c` | `class CueTrack` → `cCueTrack`, `cGame`, `cFighterView` |
| `struct` (and a struct template) | `s` | `struct CueTiming` → `sCueTiming`, `sLook`, `sCombatState` |
| `enum` / `enum class` | `e` | `enum class Key` → `eKey`, `enum MyEnum` → `eMyEnum` |

- **The keyword decides,** not what the type holds: a `struct` with member functions is still `s`.
- **Nested types too:** `cGame::sLogEntry`, `sCombatState::sFoe`, `sCombatState::sSkillRun::ePhase`.
- **A snake_case name becomes UpperCamelCase** after the prefix: `struct ma_engine_wrapper` → `sMaEngineWrapper`.
- **A name that already fits keeps it** (`c`/`s`/`e` and then a capital letter or a digit).
- **These keep their names:**
  - type aliases (`using Json = ...;`, `typedef`), unions, template parameters (`template <class T>`), namespaces;
  - enum values (`eKey::Up`), which follow the enum's own style;
  - third-party types and what a library looks up by name: `std::hash<...>` specializations, Qt's base classes
    (`QWidget`), a forward declaration of a library type (`namespace Rml { class Context; }`).
- **Strings that name a type change with it:** a Qt style sheet selects a class by its C++ name
  (`"cFloatTitle, QWidget { ... }"`). Object names (`setObjectName("AnimProblemsDock")`) are not type names and stay,
  because saved window layouts use them.
- **Variables do not take the type's prefix:** an object is still `o` (`sLook l_oLook`), an enum value `e`
  (`eKey l_eKey`), §2.

## 4. What the rules do not change

- **Third-party code is never touched:**
  - `src/third_party/` (json, miniaudio, stb, tweeny);
  - the libraries CMake downloads (`cmake/TomsDependencies.cmake`: bgfx, SDL3, glm, imgui, RmlUi, cgltf, freetype,
    JoltPhysics);
  - the `AIGamestyle` submodule.
- **Names that are not variables, functions or types:** enum values, namespaces, macros, type aliases and template
  parameters keep their current style.
- **Names fixed from outside:** the keys in JSON files and the names the data uses stay as they are (only the C++
  variable that holds them is renamed). Members of a third-party type (for example `bgfx::Init`) keep their names.
- **Other languages:** Python scripts and shaders keep their own style. Code a tool generates (for example
  `res_keys.h` from `tools/make_res_keys.py`) follows the rule, and the generator is changed to write it.

## 5. Status

- 2026-11-02: the rules are written (variables, then functions).
- 2026-11-02: **all of the project's C++ is converted** (the owner: "make this project's c++ files to match my rule"):
  417 files, about 191,000 renamed names (42,400 declarations), by the tool of §6. Third-party code is untouched.
  The Windows build (game, engine, editors, tools, tests) builds with no errors; 20 game scenarios and the anim
  editor's headless check run as before. The web and Android code (inside `#ifdef __EMSCRIPTEN__` / `__ANDROID__`)
  was renamed from their own parses but not built (web and Android are built only when the owner asks).
- **Kept names** (367 declarations): overrides of third-party virtual functions (Qt's `paintEvent`, RmlUi's
  `LoadTexture`, Jolt's `OnContactAdded`, bgfx's callbacks), names found by lookup (`begin`, `end`, `size`, `swap`,
  `to_json`, operators, `main`), `extern "C"` functions JavaScript calls (`jsFlushSave`, ...), and what macros declare
  (the unit tests' `TOMS_TEST` functions, Qt's moc code). The renamer's report lists them all
  (`Build/naming/report.txt`).
- **Not renamed:** the comments and the documents that name old identifiers (`loadBattleRig` in a comment means
  `f_LoadBattleRig` now).
- 2026-12-05: **every project type is renamed** (§3b; the owner: "apply to game/editor generated code nothing about
  third party"): 869 types (205 classes, 568 structs, 96 enums) in about 450 files, by `tools/naming/rename_types.py`, Qt
  editor classes included. Kept: 45 names the project only declares (Qt's classes, `Rml::Context`, ...). Fixed by hand
  after the tool, because libclang gives them no type reference: destructor names (`~cNode`), `using` declarations
  (`using toms::anim::sNode;`), a member pointer's class (`std::string sUiBattle::*`), a template's forward declaration
  (`sConv`), a constructor template and `alignas(...)` in Debug-only `leak_check.cpp`, and a Qt style sheet selector.
  Release and Debug build with no errors. Comments and documents keep the old type names.

## 6. The tool: tools/naming/rename_cpp.py

```
pip install libclang                                   (once; the Python bindings)
python tools/naming/rename_cpp.py plan                 Build/naming/plan.json + report.txt (about 1 minute)
python tools/naming/rename_cpp.py apply                applies the plan
```

- It reads every C++ file with libclang (Visual Studio's, clang 22; the NDK's clang 18 for Android), each with its
  own compile flags from `Build/windows-release`, `Build/web-release-windows`, `Build/android-debug` and
  `Build/atlas-web` (`ninja -C Build/atlas-web -t compdb`).
- Each declaration and every reference to it is found by its clang USR (an instantiation of a template by the
  template's place in the source); the new name comes from its scope and its real type. A name inside a template that
  clang cannot resolve is matched by its name, and only when that is safe.
- **As a checker:** on code that follows the rules, `plan` finds next to nothing to rename (after the conversion: 9,
  all false, in a web-only file whose parse misses one header). Run it after writing a lot of new code.
- **Debug-only code:** `assert(...)` bodies and `#ifdef _DEBUG` / `#ifndef NDEBUG` blocks exist only with the Debug
  flags. Run it with `TOMS_NAMING_WIN_DB=windows-debug` for such files (`--only <file>`); after the conversion
  `leak_check.cpp` (Debug only) was renamed that way, and the Debug build checked (`tools\build.cmd windows-debug`).
- An STL allocator's `allocate` / `deallocate` (members) keep their names: the containers call them by name.
- **Web and Android code:** the web and Android passes parse every file (platform code is also chosen by the
  project's own macros, `TOMS_GAMMA_SPACE`), with emscripten's clang headers (`wasm_simd128.h`). Code only Linux or
  macOS would compile is parsed by no build: after the conversion its old names were found by a scan of the
  non-Windows branches (`#else` of `#ifdef _WIN32`, `__linux__`) and fixed by hand (2026-11-02, the owner's web build:
  `rml_ui.cpp`, `bgfx_renderer.cpp`, `bgfx_host.cpp`, `save_system.cpp`, `game_skills.cpp`, `job_system.cpp`,
  `stage_save.cpp`, `gltf_viewer`, `anim/qt/Main.cpp`).
- What it cannot do, and was done by hand (`Build/naming/postfix.py`, local): a name inside a macro's body used by many
  classes (`TOMS_OBJECT`'s `f_Type`, `f_StaticType`), and a few members reached through generic lambdas.
- **Two names that differ only in case** become one (`setName` and `SetName` both `f_SetName`). `Node`'s
  `name()`/`setName()`, which only called `Object`'s `Name()`/`SetName()`, would have called themselves; they were
  removed. The report's collisions section checks one scope; check a class and its base by hand.

### 6b. Types: tools/naming/rename_types.py

```
python tools/naming/rename_types.py plan [--only <part of a path>]   Build/naming/types_plan.json + types_report.txt
python tools/naming/rename_types.py apply                            applies the plan
```

- The same libclang setup as `rename_cpp.py` (its compile databases, its project/third-party split). A type the
  project **defines** is renamed by §3b, with every reference (type references, template references, constructor and
  destructor names); a type only declared (a forward declaration of a library type) is kept.
- The report lists the renames, what was kept and why, collisions (two types becoming one name in one scope: none),
  and project files no build parses.
- **As a checker:** on code that follows §3b, `plan` renames nothing. Run it after adding types; with
  `TOMS_NAMING_WIN_DB=windows-debug` for Debug-only code.
- **Check the build after `apply`:** the cases of §5 (destructors, `using` declarations, member pointers, forward
  declarations of templates, strings) are not covered; the compiler finds them.

## 7. No hard-coded names: a constant, or the data

The owner, 2026-11-26: the game's code never writes a name as a bare string. Every name it shares with data or with the UI
is a constant, from one of four headers in `src/core/game/core/`:

| Header | Holds | Made | Example |
|---|---|---|---|
| [res_keys.h](../../src/core/game/core/res_keys.h) | a file, by its key in `assets/media/resources.json` | generated: `python tools/make_res_keys.py` | `toms::key::g_pszSfxBossIntro`, not `"sfx.boss_intro"` |
| [text_keys.h](../../src/core/game/core/text_keys.h) | a line of text, by its key in `assets/data/text.json` `"strings"` | generated: `python tools/make_text_keys.py` | `f_Tr(toms::BATTLE_TEXT::g_pszWordParry)`, not `f_Tr("battle.word_parry")` |
| [field_keys.h](../../src/core/game/core/field_keys.h) | a data file's field (battle.json, a save, a scenario, the glTF the game writes, a text's `{placeholder}`) | by hand, sorted | `l_jJ.value(toms::field::g_pszDark, 0.85f)`, not `value("dark", 0.85f)` |
| [ui_names.h](../../src/core/game/core/ui_names.h) | a name the UI files use: the data model and its bindings, the events the .rml sends with `act('...')`, element ids and selectors, the RCSS classes the code puts on what it draws | by hand, sorted | `toms::ui::g_pszStagePick`, not `"stage_pick"` |
| [game_names.h](../../src/core/game/core/game_names.h) | every other name the code says, one namespace per kind: `toms::state` (statuses and clips), `battle_event`, `moment`, `pop_style`, `story_action`, `gesture`, `key_prefix` (`"story."` + an id), ... | by hand | `toms::state::g_pszPower`, not `"power"` |

**A new name goes into its area's own small header** (2026-12-27; [17_BUILD_SPEED.md](17_BUILD_SPEED.md) §3): `src/core/game/core/names/<area>_names.h`,
for data fields, UI names and other names alike. The three headers made by hand above keep what they have; a change in one of them
compiles nearly everything again.

The two generated headers follow their files: after adding, renaming or removing a key in resources.json or text.json,
run its script (`unit.res_keys_test` and `data.text_keys_up_to_date` fail while one is out of date). A key that is gone
then no longer compiles where the code used it. The same text in two kinds is two constants (a pop-up's `"hit"` style
is not the battle event `"hit"`). A name that only data uses needs none (a clip a weapon names in its data).

text_keys.h groups its lines by the key's first part, one namespace each, so the IDE lists a group together:
`battle.word_parry` is `toms::BATTLE_TEXT::g_pszWordParry`, `item.potion_blue.name` is `toms::ITEM_TEXT::g_pszPotionBlueName`, and every
`ev_...` key (the events' texts) is in `toms::EV_TEXT`.

```cpp
f_FoeLook(l_iFoe, toms::state::g_pszPower);                  // not f_FoeLook(l_iFoe, "power")
f_PopWord(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszWordParry), -1, toms::pop_style::g_pszParry);
if (l_strName == toms::ui::g_pszStagePick) { ... }           // the .rml keeps act('stage_pick')
```

A new name: add its line to the right header first (or run the generator), then use it.

**What stays a string:** log and error text, and shown text (`"x3"`). A line the checker cannot tell from a name carries
the comment `// name-ok`.

**The check:** `python tools/naming/check_names.py` (the test `lint.game_names`, picked by `tools\test.cmd` for any game
C++ change) reports, outside comments: a field written as a string where a field is read or written (`.value("k"`,
`["k"]`, `->contains("k")`, `f_Str(l_jA, "k")`, a `{"k", v}` pair, `f_TrParam(text, "k", v)`); a string handed to RmlUi
(`RegisterMember`, `Bind`, `GetElementById`, `IsClassSet`, ...); any literal equal to a name in game_names.h, text_keys.h
or res_keys.h (its `key` namespace); and, in the UI code (`game_ui.cpp`, `game_ui/ui_model_*.cpp`), one equal to a name in
ui_names.h. A name in none of the headers is not caught: add it when the code first needs it.

**Done (2026-11-26):** the battle, the map objects, missions, events, stairs, story actions, gestures; every data field
(about 770), every text key the code names (about 320), the UI's names (about 350), the sound keys written as strings.
**Not yet:** a few names data and code share that are still compared as strings (scene names in `game_scenario.cpp`
besides "talk", condition types such as `"runFlagSet"`, the `".title"` / `".desc"` ends of built text keys), and the
fallback numbers of a field (`0.85f` above): docs/project/13 asks about the numbers; the names move to `game_names.h`
as each area is next changed.

## 8. A feature is its own object, not more `cGame`

The owner (2026-12-07): "make [the] mini map [have] its own object (class), not implement[ed] in cGame; make a rule:
if [a] function is too big, make it an object, and most functions should [be] separate from cGame. It should be an
independent object, but [it] can get/set data from [an] event or [at the] new object's timing (the object may only
[be made] once, but [its data can be] dynamically assigned)."

- **A feature gets its own class,** not member functions of `cGame`: anything with its own state, settings or drawing
  (a panel, a map, a system, a brain), and **any function longer than about 80 lines**. It lives in its area's folder
  (`src/core/game/systems/<kind>/`, `.../ui/`, ...), named by §3b (`cMiniMap`), with its own `.h` / `.cpp`.
- **`systems/` is sorted by kind** (the owner, 2026-12-07): `battle/` (a fight's rules and state), `plays/` (how an attack
  is played: combos, touches, cues, shapes, weapon plays), `hero/` (the player's stats, items, gear, weapons, skills,
  cards), `floor/` (walking a floor: wanderers, run-aways, stairs, footprints, reward games), `story/` (story, talk,
  missions, endings, the run's state), `tower/` (climbs, chapters, the village), `ui/` (on-screen tools: the mini map,
  the first-person arrows, Debug: gameplay, the player menu's rules). A file and its `_test.cpp` go in the same folder;
  a new folder is added to `toms_core`'s include folders in `src/game/CMakeLists.txt`.
- **Made once, its data handed in.** The game makes it one time (a `cGame` member, or one it owns) and never makes it
  again per frame or per floor. What changes is assigned to it: a frame's data (`sMiniMapFrame`), its settings
  (`f_LoadLook`, `f_ApplySaved`), setters. It does its work at its own times (`f_Update`, `f_Build`, `f_Draw`).
- **It does not reach into `cGame`.** It reads only what it is handed, and tells the game what happened through an
  event: a callback it is given (`f_SetOnRangeChanged`) or the event bus (`cEventBus`). The game answers (it saves,
  plays a sound) unless that is the object's own job.
- **`cGame` only glues:** it makes the objects, hands each one its data, and answers their events. Its functions that
  remain stay short.
- **A test without the game:** an object that runs without `cGame` gets a unit test (`unit.mini_map_test`) and a rule
  in `tools/test_select.py`.
- **The existing code:** `cGame` has 473 functions in its `.cpp` files (about 11,000 lines; 504 before the objects
  below), 26 of them over 80 lines (the longest `f_BuildUiState`, 677 lines).
  **They move out now, as nodes** (the owner, 2026-12-07: "game.h is too long ... make each object control its own
  thing"): each part of play (title, main, stage, battle, the overlays) becomes a node that owns its systems, state and
  resources ([14_GAME_NODES.md](14_GAME_NODES.md)); the main screen was the first.
- **The first one:** the mini map, `toms::cMiniMap` (`src/core/game/systems/ui/mini_map.h`, 2026-12-07; docs/gameplay/29
  §3b). `cGame` keeps `m_oMiniMap`, `f_MiniMapFrame` (the floor it is handed) and `f_SaveMiniMapNow` (its range
  event's answer).
- **The second:** System > Debug: gameplay, `toms::cGameplayDebug` (`src/core/game/systems/ui/gameplay_debug.h`,
  2026-12-07): the view's settings (the first-person camera, the hero, the see-through walls, the fog), their
  defaults from `stage3d.json`, Save (only the changes) and Set all to default, and its window. `cGame` reads the
  settings from it, tells it when it switches the view (`f_NoteView`), and answers its events (the view chosen, jump to
  a floor, reveal / forget the floor) in `f_SetUpGameplayDebug`. About 300 lines left `cGame`.
- **The third:** the first-person view's arrows on the screen, `toms::cFpPad` (`src/core/game/systems/ui/fp_pad.h`,
  2026-12-07; docs/gameplay/29 §1): the six buttons, their light, the step arrow held down, and their drawing. `cGame`
  hands it the screen (`f_FpPadScreen`) and answers its step and turn events (set in `f_LoadStage3D`); the host still
  calls `f_FpPadAction` (a key lights its button) and `f_FpPadHeldDir`, now a few lines each.
- **The fourth:** the performance checker's window (F4), `toms::perf::cPerfWindow` (`src/core/engine/perf_window.h`,
  2026-12-07; docs/engine/25): its text size, its numbers and its drawing, out of `cGameSession`. The host hands it the
  profiler each frame; its close button turns the game's setting off through its event (`f_SetOnClose`).
- **The fifth:** a monster attack's beat, `toms::cAttackMoment` (`src/core/game/systems/battle/attack_moment.h`, 2026-12-07;
  docs/gameplay/27 §2): its state (out of `sCombatState`), its rules from `battle.json` `"attackMoment"`, its phases on
  its own clock, the guard and the dodge swipe, the monster's pose, the hero's step and the marks on the screen. The
  game hands it what it needs as parameters (`f_Start(foe, its attacks, rng, reduce effects)`, `f_Step(dt, the foe
  gone, the foe down)`, `f_Guard(parry ms)`, `f_BuildUi(frame, ui)`) and answers its events (`f_SetOnEvent`: a sound,
  a feel, the impact, the end) in `f_OnAttackMomentEvent`. game_moment.cpp went from 368 to 89 lines.
- **The sixth:** the player's numbers, four objects (2026-12-07): `toms::cItemBook` (`item_book.h`, data/items.json:
  an item's type, price, stats, name; what its stats change), `toms::cPlayerStats` (`player_stats.h`, data/stats.json:
  the attributes, the level-ups, the Status tab's draft), `toms::cWeaponLevels` (`weapon_levels.h`: each weapon's level
  and EXP) and `toms::cOwnedGear` (`owned_gear.h`: the gear owned and worn). Each is handed the player's numbers and
  the definitions it works on (`m_oStats.f_GainExp(exp, m_iExp, m_iLv, attrs)`, `m_oGear.f_Equip(id, defs)`) and
  returns what changed; `cGame` applies it, plays the sound and saves. game_inventory.cpp went from 250 to 134 lines,
  one test for all four (`unit.inventory_objects_test`).

## 9. File size and headers

Files of about 650 lines, and headers that only name types: the rule is in
[15_FILE_SIZE_AND_HEADERS.md](15_FILE_SIZE_AND_HEADERS.md).

## Decided on 2026-12-24

From the decision planner ([project 16](16_DECISION_PLAN.md)).

| Question | Answer | Decided by |
|---|---|---|
| **Hard-coded names: fallback numbers.** A field's fallback in code (`value(toms::field::g_pszDark, 0.85f)`: `0.85f` is used when battle.json has no `dark`). Make each one a named constant too, or put every default in the data file so the code has none? | The numbers go into the data files; the code keeps one safe fallback for each field. Done as files are touched | Claude |
