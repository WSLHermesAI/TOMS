# TOMS — project rules

## MUST FOLLOW

### Testing: only what changed, unless asked for everything

- **After a change, run only the tests the change can break:** `tools\test.cmd` (it reads `git diff HEAD` plus
  untracked files and picks the tests through `tools/test_select.py`). Use `tools\test.cmd --list` to see which
  tests and why.
- **Run every test only when asked to:** `tools\test.cmd all` (desktop and web). Do it when the owner says "test all",
  and before a release or a publish, or when they ask for it before a commit.
- Don't run the full suite or the individual test commands by habit (`-L smoke`, each screenshot test, every
  backend). If one specific test needs a rerun (for example a reference image refreshed with `TOMS_UPDATE_GOLDEN=1`),
  run just that test.
- **An area that did not change is not tested.** Game changes never run glTF tests; glTF changes never run game
  tests; the same goes for particles, animations, atlases, the renderer and web (the areas are listed in
  `tools/test_select.py` and docs/project/08_TESTS.md). Don't add tests from an unchanged area to a run.
- **When the run reports a file as "NOT MAPPED"** (no test ran for it), add a rule for it in `tools/test_select.py`
  (RULES), so the next change to that file selects its area's tests.
- **When a new test is added,** make sure a rule in `tools/test_select.py` selects it for the files it covers.
- **Report what was run:** say "changed-only: N of M tests" or "all tests", with the result, never just "tests pass".

### Platforms: Windows first

- **New code or new data is built and tested on the Windows desktop version only** (the owner, 2026-10-30). Web,
  Android and other versions are tested and updated only when the owner asks for that version. `tools\test.cmd` picks
  desktop tests only, so don't add web tests to a run. The exception is "test all", which the owner asks for directly.

- **Publishing the web version: no testing until the owner asks for it** (the owner, 2026-12-28). When asked to publish, build it, publish
  it and check only that the build and the push succeeded and the new version number is online. No browser run, smoke test, scenario or
  screenshot of the web build, before or after publishing. Say in the reply that it was not tested.

### C++ programs: Visual Studio F5, and a script that runs with no missing-DLL popup

- **Every C++ program (TOMS and AIGamestyle) builds, runs and debugs in Visual Studio with F5** (the owner,
  2026-11-09; docs/project/02_VISUAL_STUDIO.md §7). In TOMS it is a target of the root CMake project, with a
  `launch.vs.json` item if it needs arguments. A stand-alone app has a `make_vs_solution.bat` that sets it as the
  startup project.
- **A `.bat`/`.cmd` builds it, and the built exe starts from a double-click with no "missing DLL" popup.** Use
  windeployqt for Qt (plus the offscreen plugin for self-tests), and static linking or a post-build copy for other
  DLLs. Never rely on PATH.
- **After adding a program or a DLL dependency, run `python tools/check_exe_dlls.py`.** Exit 0 means nothing is
  missing.

### Sound: nothing is heard from a run in the background

- **Anything running offscreen or in the background has every sound and BGM at volume 0** (the owner, 2026-11-05): a
  hidden window (`--screenshot`, `--record`), a minimized or covered one, a window without focus, an app in the
  background on a phone or a hidden browser tab, a scripted run (tests, `--frames`, `--fixed-dt`, `--scenario-test`,
  `--bench`), and an editor's self-test or an editor that is not the active app.
- `sAudio::f_SetBackgroundMuted` does it, called every frame by each host (`src/game/src/main_sdl.cpp`,
  `src/editor/src/bgfx_viewport.cpp`). **A new host of the game calls it too, and new sound or BGM plays through the
  `Audio` engine** so the mute covers it.

### Battle effects belong to their monster

- **Every particle effect, animation and sound a monster starts is bound to that monster** (the owner, 2026-11-13): its
  emitters and sounds live in its own record (`sCombatState::sFoe::m_vFx`, `m_vSounds`), its animation in its rig
  (`sFoeRig`, which plays "die").
- **When the monster dies, each one is checked, not left running:** `battle.json` `"onFoeDeath"` (`fxRules`,
  `soundRules`, by effect name or sound key, with a `default`) says `stop` (destroyed at once), `fade` (no more
  particles, those already out finish; the sound fades out) or `keep` (plays to its end, no longer the monster's).
  `cGame::f_FoeEffectsOnDeath` does it.
- **A new monster effect or sound goes through `f_PlayBattleFx(name, foe)` or `f_PlayFoeSound(foe, key)`**, never the
  battle's shared list or a bare `sAudio::f_Play`. When the default rule is wrong for it, give it its own line in
  `"onFoeDeath"`.

### Special attacks: one rundown, the hero's and the monsters'

- **Every special attack plays the same rundown** (the owner, 2026-11-20; docs/gameplay/22 §4.2): a weapon's ultimate, any
  skill of the player's, a monster's special attack and its special guard move (`special_moves.json` `"use": "guard"`).
  1. **The play:** the player's input (the hero's move), or a monster's power-up while the player dodges (its danger
     cells) or the player's guard play.
  2. **The introduction (1.7 s):** the whole fight waits (every clock, bar and cooldown); the camera comes low and close
     on whoever makes the attack and brings it to the middle of the screen; the boss banner slides in with the label
     ("絕招發動！" for the hero, from the right; "必殺技！" for a monster, from the left) and the attack's name typed in;
     its power pose, effects and sound.
  3. **The attack:** its animation, effects and hits, with the maker in view.
- **A new move gets it from its data:** an `"intro"` beat with its `camera` (`"value"`: the pan to the middle), `clip`,
  `fx` and `sound` beats at 0–1.7 s (the hero's with `"when": "landed"`, so a fizzle shows only its miss word), and its
  attack after. A monster's powered attack gets it from `cGame::f_StartFoeIntro` (`battle.json` `feelFx` `specialAttack`
  `"intro"`). A monster's sounds and effects in it stay bound to that monster (the rule above).

### Git: no commit and no new branch until the owner asks

- **Don't commit and don't create a branch until the owner asks for that** (the owner, 2026-11-05). Finished work stays
  uncommitted in the working files. Don't offer to commit as a next step, and don't treat earlier approval as lasting:
  each commit or branch needs its own request.

### Git: never commit the AIGamestyle submodule

- **Don't commit anything in `AIGamestyle`**: no commits inside the submodule, and no staging of its pointer in TOMS
  (`git add AIGamestyle`, `git add -A`, `git commit -a`). Stage TOMS files by name. The owner commits it by hand
  (2026-10-30) until they ask me to.

### C++ naming: scope and type in every variable, `f_` on every function, `c`/`s`/`e` on every type

- **Every C++ variable is `<scope>_<type><Name>`** (the owner, 2026-11-02; docs/project/12_CPP_NAMING.md): `m_` member,
  `l_` local (parameters, lambdas, loops), `g_` global; then the type prefix (`str`, `i`, `b`, `f`, `v`, `map`, `p`,
  `sp`, `up`, `o`, ... the table in §2), e.g. `m_strName`, `l_iCount`, `g_bQuit`.
- **Every function is `f_<Name>`** (free, member, static): `f_LoadBattleRig`. Not constructors, destructors,
  operators, entry points, third-party virtual overrides, or names found by lookup (`to_json`, `begin`, `swap`; §3).
- **Every type starts with its kind** (the owner, 2026-12-05; §3b): `c` a class (`cGame`, `cCueTrack`), `s` a struct
  (`sLook`, `sCueTiming`), `e` an enum or enum class (`eKey`), then UpperCamelCase; nested types too
  (`cGame::sLogEntry`). Not type aliases, unions, template parameters, enum values, or library types.
- **All the project's C++ follows it** (converted 2026-11-02 with `tools/naming/rename_cpp.py`, types 2026-12-05 with
  `tools/naming/rename_types.py`); write new code the same way: `python tools/naming/rename_cpp.py plan` and
  `python tools/naming/rename_types.py plan` report names that do not. Never touch third-party code
  (`src/third_party/`, the libraries CMake downloads, `AIGamestyle`).

### C++: a feature is its own object, not more `cGame`

- **A feature with its own state, settings or drawing, and any function over about 80 lines, is its own class**
  (the owner, 2026-12-07; docs/project/12_CPP_NAMING.md §8), in its area's folder (`src/core/game/systems/`, ...), not
  member functions of `cGame`. Example: `toms::cMiniMap` (`systems/ui/mini_map.h`).
- **Made once, its data handed in:** the game makes it one time and keeps it; each frame or change it is given its data
  (a frame struct, settings, setters) and works at its own times (`f_Update`, `f_Build`, `f_Draw`).
- **It never reaches into `cGame`:** it tells the game what happened through an event (a callback it is given, or
  `cEventBus`); the game answers (saves, plays the sound). `cGame` only makes the objects, feeds them and answers.
- **It gets a unit test** when it runs without the game, with its rule in `tools/test_select.py`.
- **cGame is made of systems** (the owner, 2026-12-08; docs/project/14 §9): `cBattleSystem`, `cFloorRules`, `cWalkView3D`,
  `cStorySystem`, `cGameUi`, `cHeroProgress`, `cGameArt`, ... in `systems/<area>/`, each handed its data (`sData`) and
  asking the game or a system above it by a signal on `cGame::m_oBus`. New code of an area goes into its system, never
  back into cGame.

### C++: files of about 650 lines, headers that only name types

- **A source file or header stays at about 650 lines or fewer** (the owner, 2026-12-16; docs/project/15_FILE_SIZE_AND_HEADERS.md).
  A bigger one is split into objects, in a new folder named after it: the public header and main `.cpp` stay beside the
  folder, the other `.cpp` files and private headers go inside (`systems/story/story_system/story_talk.cpp`). Lists of
  names (`text_keys.h`, `field_keys.h`) and third-party code are exempt.
- **A header says `class cX;` / `struct sY;` and does not include what it only names**; the `.cpp` includes the real
  header (`core/game_fwd.h`, `engine/json_fwd.h`).

### C++: no hard-coded name, a constant or the data

- **The game's code never writes a name as a bare string** (the owner, 2026-11-26; docs/project/12_CPP_NAMING.md §7).
  Each is a constant from `src/core/game/core/`: a file `toms::key` (res_keys.h) and a line of text `toms::<GROUP>_TEXT`
  (text_keys.h), both **generated** (`tools/make_res_keys.py`, `tools/make_text_keys.py`: run after changing
  resources.json or text.json); a data field `toms::field` (field_keys.h); a UI name `toms::ui` (ui_names.h: bindings,
  `act('...')` events, ids, RCSS classes); every other name `toms::<kind>` (game_names.h: `toms::state::g_pszIdle`, ...).
- **A new name goes into its header first**, then the code uses its constant. Only log text and shown text stay strings.
- **`lint.game_names`** (`tools/naming/check_names.py`) fails on a name written as a string; `data.text_keys_up_to_date`
  on a stale text_keys.h. A line the checker cannot tell apart carries `// name-ok`.

### C++: no design resolution in the code

- **The design canvas's size is never written as a number** (1024, 768, 1365, 1280 x 720; the owner, 2027-01-01;
  docs/gameplay/12_UI_LAYOUT.md §2.1): it follows the screen's shape. The numbers stand only in `src/core/engine/canvas.h`.
- **Ask for it:** `toms::f_ScreenSize(renderer)` (the size now), `toms::sCanvas{}` (the default), `toms::g_oReplayCanvas` (a replay's),
  `--design=default` in a test's script. Measure a scenario's clicks in a `--scenario-test` run, which is always on the default canvas.
- **`lint.design_size`** fails on such a number; one that is something else (a window's first size) carries `// size-ok`.

### Files: by key, never a path in code

- **Game code names a file by its key** in `assets/media/resources.json` (`toms::key::k…` / `toms::pattern::k…` from
  `src/core/game/core/res_keys.h`), never by a path string (the owner, 2026-10-24; docs/engine/12_RESOURCE_MANAGER.md
  §4.3b). A new file: add it to the manifest (a pattern for a family), run `python tools/make_res_keys.py`.
- **Prefer data naming data:** a file a data file can point to (a weapon's clips, its particles) stays in that data,
  with no key and no code.

### Saves: a file per category, a new file renamed into place

- **A slot is a folder with one file per category** (the owner, 2027-01-01; docs/gameplay/55_SAVE_FOLDERS.md). A new system's
  saved data is its own object in the save with its own read and write functions (like `missions`, `dungeon`), never loose fields,
  and a row in `save_parts.cpp`'s table gives it its own file.
- **A change never writes to the disk by itself:** it changes the state in memory and publishes `sProgressChanged`; the autosave
  writes after 30 quiet seconds (`assets/data/save.json`). A reward also publishes `sSaveAsked` (saved at once, in the background).
- **Only `cSaveStore` writes a slot's files, never in place:** it writes `X.tmp.json`, flushes and checks it, renames the good
  `X.json` to `X.backup.json`, then `X.tmp.json` to `X.json`. Any other small file the game keeps uses `f_WriteJsonAtomic`.
- **Before a slot is read or the game ends, `cGameUi::f_WaitSaved()`:** the last save may still be on its way.
- **Several files are one save only through `SlotIndex.json`,** written last (doc 55 §3). A category file stays under about 200 KB.
- **Each tower and each town has its own files** (the owner, 2027-01-01): floors and events by the story's id in `tower_run.json`; a new
  story names its `"eventFolders"` and `"dataNames"` there. The hero, NPC talk and missions are shared by all.
- **Until the release an old save is not converted:** a dialog says the saves are lost, and they are deleted on OK. Raise
  `saveVersion` only when an old save can no longer be read correctly (a new field with a default does not need it). From the
  release on, every change comes with a converter.

### Open decisions: one list, with the owner's answers in it

- **Every question that stays undecided goes in `docs/project/13_OPEN_DECISIONS.md`** (EN + zh_TW), as a row with an empty
  **Answer** column (the owner, 2026-11-04). That includes a question a design document asks. A question needed
  only to finish the current task can stay in the chat.
- **When the owner asks to check the decisions:** read Answer in both copies, and My Answer in any design document whose questions have that column (doc 14 §5). If an answer is unclear, incomplete or
  conflicts with another, ask about it. If all the filled answers are clear, ask whether to do the work, and start only
  after a yes.
- **An empty Answer is not a decision:** don't act on the row or apply its proposal. Once work is decided, write the
  answer in the document the row links to and remove the row.
- **The decision planner** (the owner, 2026-12-24; docs/project/16_DECISION_PLAN.md): when the owner asks for it, Claude decides
  the small open questions for them and asks about those that make a big difference. Only then may Claude fill an empty
  Answer, marked as Claude's; nothing is built before the owner's yes.
- **A decision for the owner is a table with at least these 4 columns, in this order** (the owner, 2026-11-06), in the chat
  and in new decision lists: **Question | Default | Yours | Answer**. Default: what happens or stays if nobody decides.
  Yours: Claude's recommendation. Answer: left empty for the owner. More columns may follow them (`13_OPEN_DECISIONS.md` uses these).

### Replies: say it when a job is still running

- **While a job runs in the background and the work waits for it, the last sentence of the reply says so** (the owner,
  2026-12-25): "Still have the changed-only tests running, please wait for it." Name the job, or how many and which;
  add the time left only when it is known.
- When nothing is running any more, don't write it.

### Test and temporary files: inside the project only

- **Never make a test or temporary file outside this project** (the owner, 2026-12-26): not in `C:\`, another folder of `D:\`,
  `/tmp`, the user's temp folder or the session's scratchpad. This covers pictures, recordings, logs, saves, trial models and
  throw-away scripts.
- **They go into `Build/tmp/<job>/`** (git-ignored), or `log/` and `save/cache/` for what the game itself writes. A hand run of the
  game sets `TOMS_SAVE_DIR` to a folder in there.
- **Give programs an absolute output path** (Blender writes a relative one to the drive's root), and delete the files when the job is done.
- A tool that must be installed elsewhere (WSL, `D:\Work\AI`) is not a test file, but say where it is; its inputs and results stay in
  `Build/tmp/`.

### Documents: local files only, nothing online

- **Never upload project data or documents to an online service for viewing or sharing** (Claude Docs, published
  Artifacts, pastebins, gists, or anything else that gives a URL). The owner, 2026-10-14: "do not upload any data
  online for open preview".
- **A document goes into the repo as a local Markdown file, in its area's folder** (the owner, 2026-10-24):
  - `docs/gameplay/`: the game and its content: battle, stages, events, UI (RmlUi), saves, the stage/event and UI
    editors;
  - `docs/engine/`: the core engine and its tools: rendering, resources, animation, atlas, particles, fonts, glTF;
  - `docs/project/`: setup, building, tests, the team, progress reports.
- English in `docs/<area>/NN_NAME.md` (NN: the next number in that folder), Traditional Chinese in
  `docs/<area>/zh_TW/NN_NAME.md` (starting with `> 英文原文：[NN_NAME.md](../NN_NAME.md)`). Add it to
  [docs/README.md](docs/README.md).
- Publish online only when the owner explicitly asks for that specific document.
