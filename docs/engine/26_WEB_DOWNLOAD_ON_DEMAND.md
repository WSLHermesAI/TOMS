# 26 — Web: download only what the game needs, when it needs it

中文：[zh_TW/26_WEB_DOWNLOAD_ON_DEMAND.md](zh_TW/26_WEB_DOWNLOAD_ON_DEMAND.md).

The owner, 2026-11-30: the web build packs every asset into one `toms_game.data`, and it is too large. Only the title
scene and what the game needs to start (shaders, settings) should be in it. Everything else is downloaded when the
game first needs it:
- **on entering a floor:** what is new there (its monsters, its look) and not yet downloaded. The game shows how many
  files and how many MB it is downloading.
- **on entering a battle:** the monster's animation, sounds and particles, if they are not there yet.

**Status: built 2026-11-30** (D1–D6, §5), tested on Windows with the stream tests (§6.2). The owner's answers are in §7
and §8. **Web only:** the desktop and Android read their files as before; `--stream-test` plays the web's way on Windows.

## 1. Before and after

| | Before | Now |
|---|---|---|
| `toms_game.data` (downloaded before `main()`) | **17.6 MB** (LZ4): everything | **2.87 MB**: the core (2.5 MB of media + 1.5 MB of data before LZ4; `file_plan.py` prints it) |
| Downloaded when needed | — | **160 files, 14.7 MB**, each on the server as itself (`bin/assets/`) |
| The web title | the sea and `VirtualCity.glb` (2.9 MB) in turns | the sea only; the city is not in the web package (Q151b) |
| `toms_game.wasm` | 10.9 MB (3.3 MB gzipped) | the same: a task of its own (D7, Q157b) |

What a first visit downloads after the title, in the web build's sizes: the first floor with its look, its music, its
monsters' battle files, the battle's sounds and effects and the 3D battle stage, and the hero's weapon: about 6 MB;
each later floor only what it adds (a new look ~0.5 MB, a new monster 0.1–0.9 MB). The next floor's files download
while the player is on the current one.

**How the game reads files:** synchronously, on the main thread. `ResourceManager::f_Get<T>(key)` loads on first use,
and almost every other read (the data loaders, `Audio`, RmlUi's file interface) goes through `vfs.h`. A file is named by
the data, not by the code: `enemies.json` → `looks.json` (the fighter's `.anim`) → the `.anim`'s atlases → their pages;
a floor names its look; `battle.json` names the battle's sounds, music and 3D stage. So a tool works out what each part
of the game needs.

## 2. The idea in one picture

```
build time (src/game/CMakeLists.txt)        run time (browser)
────────────────────────────────────        ──────────────────
tools/web/file_plan.py (web_parts.json)     toms_game.data = the core, with web_files.json in it
  follows every file each part names         │
  ⇒ web_pack/core/{media,data}: the core     ├─ the title (the sea) shows at once
  ⇒ bin/web_files.json:                      │
     files {path → md5, bytes}               ├─ every floor change: "讀取資料中…請稍候"
     needs {walk, fight, look/<name>,        │     each file: in IndexedDB with the list's md5? used from there
            foe/<enemy>, gear/<item>         │     else downloaded as assets/<path>?h=<md5>, checked, kept
            → files}                         │     the box: N files (X MB), the file now, MB done, %
  ⇒ bin/assets/...: every other file,        ├─ f_StartCombat: its files (normally there already)
    on the server as itself                  └─ the next floor's files download ahead
```

## 3. The core and the file list

**`tools/web/file_plan.py`** sorts the files, following `tools/web/web_parts.json`:
- **never on the web** (`exclude`): the fonts (the browser draws the text), `env/`, the brawler showcase, `VirtualCity.glb`;
- **may be downloaded** (`downloadable`): `actors3d/` (with smaller pictures: `pack_glb.py`, [29](29_3D_HERO.md) §8), `anim/`, `atlas/`, `battle3d/`, `fx/`, `models/`, `music/`, `sfx/`, `stage3d/`;
- **always in the core** (`core`): the map's atlas (`atlas/game`, every map icon, Q149), `atlas/fx`, the clips the
  game loads at start;
- everything else is in the core: the data, `resources.json`, the UI documents and their pictures, the art styles.

**The parts** (`needs` in the list; `toms::download_part` in `game_names.h`):

| Part | Its files | Asked for by the game |
|---|---|---|
| `walk` | `stage3d.json` without its looks, the stage music | every floor |
| `fight` | what `battle.json`, `special_moves.json`, `moves.json`, `weapon_play.json`, `combat.json` and the `monster` look name; `fx/battle.particle`; the sounds the battle code names (`fightSources`) | every floor (Q150) and every battle |
| `look/<name>` | `stage3d/looks/<name>/` and its row in `stage3d.json` | the floor whose look it is |
| `foe/<enemy>` | its entry in `enemies.json`, its look in `looks.json` (following `base`), its 3D fighter in `actors3d.json` ([29](29_3D_HERO.md) §8) | a floor with that monster on it, its battle |
| `gear/<item>` | its entry in `items.json` (a weapon's battle clips), the 3D hero who holds it (`actors3d.json`: battle and walking) | the weapon the hero wears; another one put on is asked for at once, in the background |
| `song` | the title's song (`title_song.json`, [gameplay 52](../gameplay/52_TITLE_SONG.md)), 2.6 MB | the player says yes on the title; it does not wait for the quality question (`f_RequestNow`) |
| `scene/<id>` | a story scene (`cinematics/<id>.json`, [gameplay 48](../gameplay/48_CINEMATIC_STORY.md)): its people in 3D and what they carry, its music, whom it fights | a floor with that scene on it |
| `story/<id>` | a story with its own figure of the hero (`actors3d.json` `"heroOfStory"`) or somebody who climbs along (`tower_run.json` `"friends"`): their 3D figures | the floors of that story |
| `town` | `town.json` (its models, its sky, the looks of its ground), its 3D people (`town_people.json`, `actors3d.json`) | the 3D town is opened (§4.7) |

A part is followed through what its files name: a `resources.json` key or a path, an `.anim`'s or `.particle`'s
`atlases`, an `.atlas`'s pages (served as `.webp`), a `.glb`'s images. **A downloadable file no part reaches stays in the
core**, and so does whatever a core file names: nothing the game reads is ever missing for good.

**`web_files.json`** (in the core as `/assets/web_files.json`, and beside the page):

```json
{
 "version": 26,
 "files": { "anim/monster_moss.anim": { "md5": "3fa9c1d0…", "bytes": 140211 }, "…": {} },
 "needs": { "walk": ["battle3d/moonlit_ruins/blob.glb", "music/stage_walk.ogg"],
            "foe/mossbun": ["anim/monster_moss.anim", "atlas/monster_moss.atlas", "atlas/monster_moss.webp"], "…": [] }
}
```

The text files (`.anim`, `.particle`) are served as they are; a server that compresses them by type sends them smaller.

## 4. At run time

### 4.1 The download layer and the md5 check

`toms::dl::Downloads` (`src/core/engine/downloads.h`), started by the host (`GameSession::f_StartDownloads`): on the
web always, with the package's list; on the desktop only with `--stream-test`. For each file (the owner's design, Q155d):
1. **IndexedDB has it with the md5 the list gives:** it is used from there; nothing is downloaded.
2. **Not there, or another md5** (the file changed in a new release): downloaded as `assets/<path>?h=<md5>`, so the
   browser's cache can never hand back an old copy. Then its size and md5 are checked (`toms::f_Md5Hex`, md5.h: the
   browser has no MD5 of its own); kept in IndexedDB with its md5 (`/dlcache`, mounted beside the saves' `/save`);
   and linked at its own path under `/assets`, so **every loader reads it unchanged**.
3. **At start**, the kept files the list no longer names, or names with another md5, are deleted.

Also:
- `emscripten_fetch`, 4 files at a time, in the background: the game loop keeps running and drawing.
- A failed file is tried 3 times (1 s, then 2 s apart), then the box shows why, with **Retry** and **Back to the title**.
- `vfs.h` asks the layer before every read (`g_pfnVfsAllow`): a listed file not here yet reads as missing.

### 4.2 Every floor change

`Game::f_LoadStage` (a stair, a debug jump, a loaded save: every time, Q153) loads the floor as before, then
`f_GateOn` asks for its parts: `walk`, `fight`, `look/<its look>`, `foe/<each monster on it>`, `gear/<the weapon>`.
Until they are all here, and for at least `stage3d.json` `fileCheckMs` (300 ms), **the game is frozen** (no update, no
keys, nothing of the world drawn, no 3D stage asked of the host) and only the box shows (`overlay.rml`):

> 讀取資料中…請稍候 &nbsp;&nbsp;(checking; nothing to download)
>
> 下載 70 個檔案（12.7 MB）<br>
> 目前：ground.glb（63 KB）<br>
> ━━░░░░░░░░ &nbsp;已下載 1.1 MB / 12.7 MB 8 %

No question is asked (Q152). A floor loaded under the title or the main screen downloads in the background, and the
box shows only if the floor is shown before its files are here.

### 4.3 Entering a battle, and downloading ahead

The floor's check already has its monsters' battle files (Q150), so a battle normally finds them. `Game::f_StartCombat`
checks again (`fight`, each foe, the weapon); anything missing shows the same box ("準備戰鬥…"), the fight's clocks
stopped. When the box closes, what failed without its files is loaded again: `ResourceManager::f_RetryFailed()`, the
hero's and the monsters' battle views, the battle's music and 3D stage. **Once a floor's files are here, the
next floor's (its first stair up) download in the background** (Q153).

### 4.4 A file nobody listed (the safety net)

A read of a listed file before any part asked for it: it is logged (`[download] … was read before it was asked for`),
downloaded, and the resource that failed is loaded again in place when it arrives (`f_RetryFailed`; the 3D fighters' too). A file on its way is not told to the player as missing. A sound is
silent that one time. The stream test fails on it (exit 4). Nothing ever makes the frame wait for the network (Q148).

### 4.5 The debug switches and the save Debug tab

**`assets/data/debug.json`** (key `data.debug`) switches each debug tool, in every build; all on for now (Q155e). A
switch missing there is on.

```json
{ "saveDebugTab": true, "systemDebugPage": true, "f1DebugWindow": true, "f2StylingSpike": true, "f3Hud": true,
  "f4Perf": true, "f5UiReload": true, "f8UiInspector": true }
```

**The System tab has "Debug: gameplay"** (`systemDebugPage`, 2026-11-30): a window over the game (ImGui) with the
gameplay test switches, moved out of Settings: jump to any floor, the performance checker, the view, the first-person
camera and the fog ([gameplay 29](../gameplay/29_FIRST_PERSON_VIEW.md) §2).

**Save / Load has a third tab, Debug** (`saveDebugTab`): each slot that holds a save (or a damaged one) has a
**Clear** button; "清除存檔 1 的資料？" asks with **No** chosen; **Yes** deletes the slot and its backup ("已清除存檔 1").
For saves an old version left broken (Q155c). Q / E or Tab move between the three tabs.

### 4.6 Settings > Download quality (2026-12-25; before: Download format, 2026-11-30)

The web asks for a quality before the first download, and Settings (in the game and on the title) changes it: **High quality** or **Small files**. The device's own formats, WebP or ASTC, are chosen by the
game. How the files are packed, what each quality holds and how the cache keeps both: [32](32_SMALLER_DOWNLOADS.md) §6–7. In short: `web_files.json` `"variants"` names each file's copy,
`cDownloads::f_SetQuality` swaps it into what a part needs, and `vfs.h`'s redirect reads the copy where the game asks for the file. The core's pages (the map's atlas, `fx`) stay as they are.

**Since 2026-12-28** the row is **Graphics quality**: High (new, the PC's models), Medium (was "High quality"), Low (was "Small files"); it sets the drawing too: [27](27_GRAPHICS_OPTIONS.md) §1.2.

### 4.7 The 3D town (the owner, 2026-12-24)

- **Open on the web** since version 47 (the owner, 2026-12-28); it was locked on 2026-12-27 because of its download. `town.json` `"webLocked": true` locks it
  again: the Town button is grey, says "coming soon", and nothing of the town is downloaded. Windows is never locked.
- The Town button shows on the web too. **Nothing of the town is downloaded before it is first pressed**: then the download box shows (25 files, 6.8 MB
  for a new player), and the town opens. The browser keeps the files for the next time.
- Its wait is its own (`cFileGate::f_GateTown`): a floor still on its way does not hold the town up. "Back" returns to the main screen.
- `cTownView` asks for its stage only when every file is here, because the host does not try a stage again that failed.

## 5. What was built

| Step | What | Where |
|---|---|---|
| **D1** ✓ | the file plan: the parts, the core, the md5 list, the server folder, a size report | `tools/web/file_plan.py`, `tools/web/web_parts.json` |
| **D2** ✓ | the web build packs only the core (`web_pack/core`), copies the rest to `bin/assets/`, links `-sFETCH=1`; the web title is the sea only; `tools/package.ps1` copies `assets/` and `web_files.json` (and checks both builds have the same list) | `src/game/CMakeLists.txt`, `main_sdl.cpp`, `tools/package.ps1` |
| **D3** ✓ | `toms::dl::Downloads` (web: `WebSource`; Windows: `FolderSource`), `toms::f_Md5Hex`, the vfs hook, IndexedDB at `/dlcache`, `ResourceManager::f_RetryFailed` | `src/core/engine/downloads.*`, `md5.*`, `vfs.h`, `resource.*` |
| **D4** ✓ | the gate on every floor change and battle, the frozen game, the next floor ahead, the reload after | `src/core/game/core/game_downloads.cpp`, `game_assets.cpp` (`f_LoadStage` → `f_LoadStageNow` + `f_GateOn`), `game_combat.cpp` |
| **D5** ✓ | the box (`overlay.rml`), `debug.json`, the F-keys behind its switches, the Save / Load Debug tab; their text in 6 languages | `assets/media/ui/`, `assets/data/`, `game_player_menu.cpp`, `game_session.cpp` |
| **D6** ✓ | the tests (§6) and this document | |
| **D8** ✓ | Settings > Download format, since 2026-12-25 Download quality (§4.6) | `file_plan.py --texturec`, `downloads.*`, `resource_types.cpp`, `bgfx_renderer.cpp`, `game_downloads.cpp`, `game_store.cpp`, `game_ui.cpp`, `main_sdl.cpp` |
| **D7** | later, a task of its own: the `.wasm` smaller, and a progress bar in the page while it loads (Q157b) | |

**A new monster, weapon or floor look needs nothing:** the tool finds its files through the data. A new kind of file,
or a file the code names by itself, may need a line in `web_parts.json` (`fight`, `core`); the stream test says so.

## 6. Tests

### 6.1 Unit tests

- `unit.md5_test`: RFC 1321's values and a block's edges.
- `unit.downloads_test`: the list, a download into the media root and the cache, the vfs hook and a read nothing asked
  for, a wrong md5 tried 3 times then Retry, the next release dropping a changed file from the cache.
- `tools.file_plan` (`tools/web/file_plan_test.py`): each part's files on a made-up game, `.webp` pages, the core rules,
  the server and core folders, a second run removing what the list dropped.
- `scenario.save_debug_clear`: the Debug tab clears slot 1 and leaves slot 2.

### 6.2 On Windows: the stream tests

`toms_game --stream-test=<folder> [--stream-speed=<MB/s>]`: the desktop game from the core only, the other files
"downloaded" from a folder `file_plan.py` laid out (`tests/stream/run_stream.cmake` makes it; the pages as PNG, as the
desktop reads them). A file read before it was asked for fails the run (exit 4).

| Test | Plays |
|---|---|
| `stream.walk_3d` | floor F01 in 3D: its look, the walk, its monsters, the weapon; the next floor ahead |
| `stream.battle_3d` | a battle on the 3D stage |
| `stream.battle_boss` | a boss's introduction: its sounds and effects |
| `stream.cinematic` | the baker's rescue on F03: its people, their things, its music and its fight |
| `stream.town` | the main screen, the town opened, its files downloaded, the walk to the village house (§4.7) |
| `stream.download_box` | stops while the floor's files are on their way: `test-run/stream/download_box/download_box.png` shows the box |
| `stream.format_switch` | Settings > Download quality: Down to the small files, Yes: saved and a relaunch asked (§4.6) |
| `stream.astc_battle` | a battle in the small files with ASTC, unpacked and drawn (bgfx unpacks ASTC on Windows) |
| `stream.small_battle` | the same battle, its pictures as WebP |
| `stream.format_hidden` | a device without ASTC (`--stream-astc=off`): the same two qualities |
| `stream.title_format` | the title's Settings: Down to the small files, Yes: saved and a relaunch asked |
| `stream.first_quality` | New Game with no quality chosen: the question, then the game starts in the small files |
| `stream.late_quality` | the saved quality read only after the title is up (`--stream-late=<frames>`), as on the web: New Game, into the tower, the story begins |

### 6.3 Web

The web build compiles and links (2026-11-30: `toms_game.data` 2.87 MB, `bin/assets/` 160 files). Not yet played in a
browser: `web.smoke` is switched off in `tests/test_switches.json`, so it runs when the owner asks. To try it by hand:
`tools\build_web.cmd release`, `tools\serve_web.cmd`, then the browser's network panel shows each file as it is fetched.

## 7. Questions for the owner

Nothing here is impossible. These are the hard parts, and the choices that change what gets built.

| # | Question | Default | Yours | Answer |
|---|---|---|---|---|
| Q148 | **A file cannot be downloaded at the moment the game reads it** without making the frame wait for the network. The browser forbids that wait, except with Asyncify (a bigger, slower program) or by moving the game to a worker thread. So the plan finds every file **ahead of time** (the tool), downloads before the floor or battle, and keeps a safety net that reloads a late file (§4.4). OK? | not built | **yes**: ahead of time + safety net; no Asyncify for this | **Yours** (2026-11-30) |
| Q149 | **Monster icons on the floor:** every map icon is on one shared atlas page (`game.atlas`, 132 KB as WebP). Downloading each monster's icon on its own means splitting that page. Keep all icons in core? | not built | **keep them in core**: 132 KB for every icon. The floor download is the look, the music and the battle files | **Yours** (2026-11-30) |
| Q150 | **When the battle files download:** only when the battle starts (each new monster's first battle waits 1–3 s), or in the background from the moment the floor is shown (the battle rarely waits)? | not built | **in the background from the floor**, and the battle waits only if it has not finished | **Yours** (2026-11-30) |
| Q151 | **The title scene on the web:** it takes turns between the sea (no file) and `VirtualCity.glb` (2.9 MB). With the city in core, core is ~6.5 MB; without, ~3.5 MB | not built | **the sea on a first visit**; the city downloads in the background and is shown from the next visit on | remove `VirtualCity.glb`; the title shows only the ocean now (asked back: §8) |
| Q152 | **Ask before downloading?** Show a box "Download 3 files (1.2 MB)? OK / Cancel", or just the bar? | not built | **just the bar**; a box only above 10 MB (none is that big now) | no question: show "downloading N files (X MB)" and a progress for each file: its name and size, MB downloaded, percent |
| Q153 | **Download ahead while playing:** nothing, the next floor's packs, or everything in the background little by little? | not built | **the next floor's packs** once the current ones are done | download ahead; but every floor change still checks its files (a debug jump can land on a floor with nothing downloaded): "讀取資料中…請稍候", then the Q152 download if needed |
| Q154 | **Packs or single files:** one pack per group (§3, fewer requests, LZ4 inside) or each file on its own (simpler, ~300 requests)? | not built | **packs** | "the needed files separately on the web server, so a user can download them (and for testing)" (asked back: §8) |
| Q155 | **A "Clear downloaded data" button** in the settings, with the MB used? | not built | **yes**, under settings; saves are not touched | every file has a version query (`?v=<number>`), so a new version downloads everything again; plus a test button that clears the save data (old-version save problems) (asked back: §8) |
| Q156 | **Android too?** The APK has the same 17.6 MB in it. The same packs could make the APK smaller | not built | **web only now**; Android later, when you ask | no: Android keeps every file on the phone |
| Q157 | **The program (`.wasm`, 10.9 MB) is downloaded before anything too.** It is outside this plan. Look at its size as a separate task (build flags, what is linked in)? | not looked at | **yes, later**, as its own task after D1–D6 | asked: "the wasm must download first, nothing can come before it?" (answered: §8) |

## 8. The owner's answers (2026-11-30) and what they change

**Decided** (Q148, Q149, Q150 as proposed; Q152, Q153, Q156 the owner's own):
- **Q152, the download box:** no question is asked. The box shows the whole download and the file being downloaded now:
  > 下載 12 個檔案（3.4 MB）
  > 目前：monster_moss.webp（320 KB）
  > 已下載 1.8 / 3.4 MB　━━━━━░░░░ 53 %
- **Q153, every floor change checks again:** the next floor downloads ahead, but a floor change never trusts that.
  Every `f_LoadStage` (a stair, a debug jump, a loaded save) shows **"讀取資料中…請稍候"** while it checks the floor's
  files against the list, then the Q152 box if anything is missing, then the floor.
- **Q156:** Android keeps every file in the APK. Nothing changes there.

**Q157, the owner asked: "the wasm must download first, nothing can come before it?"** Yes. The `.wasm` is the game's
program, so nothing of the game runs until it has arrived. But it is not "the wasm, then the files": the browser
downloads the wasm and the core data **at the same time**, and the page (`shell.html`) can show a progress bar from
the first byte. Over the network the wasm is smaller than on disk: **10.9 MB → 3.3 MB** with gzip (measured), when the
server compresses it (GitHub Pages is to be checked at the next publish). The core data is already compressed (LZ4,
WebP, OGG): 17.6 MB gzips only to 15.9 MB, which is why this plan splits it instead.

**Asked back** (the work waits for these):

| # | Question | Default | Yours | Answer |
|---|---|---|---|---|
| Q151b | **Remove the city:** only from the web build (the desktop title keeps it), or everywhere: the ocean is the title on every platform and `VirtualCity.glb` is deleted from the repository (git history keeps it)? `--title-scene=<file.glb>` stays for trying a model | the web title takes turns, ocean and city | **everywhere**, file deleted, `--title-scene` kept | **only from the web build**: the web package leaves `VirtualCity.glb` out and its title is the ocean only; the desktop is unchanged (2026-11-30) |
| Q154b | **"Separately on the web server":** (A) packs, each pack a file of its own with its own URL, or (B) no packs: every file on the server as itself (`assets/anim/monster_moss.anim?v=12`), about 300 small downloads? B fits the per-file progress of Q152 and lets anyone open one file in the browser to test it; A is fewer requests | §3 packs (A) | **B, single files**: the sizes are almost the same (most are WebP and OGG) | **B, single files** (2026-11-30). The owner asked why A: fewer requests, and packs can compress the text files themselves. In B the text files (`.anim`, `.particle`, `.json`) are served so the server compresses them, or compressed at build time |
| Q155b | **The version query (`?v=12`) and the stored copies:** keep the downloaded files in IndexedDB for that version (a returning player on the same version downloads nothing; a new version clears the old and downloads again), or keep nothing and rely on the browser's cache (about 10 minutes on GitHub Pages)? | §4.1 IndexedDB, packs named by hash | **IndexedDB for the version**, cleared when the version changes | the owner asked what IndexedDB is and whether there is a better way than a version query on every file: see Q155d |
| Q155c | **The clear-save test button:** where, and who sees it? Does it clear the downloaded files too? | not built | **on the title screen, only with `?debug=1` in the URL**; a confirm box; clears the saves and the downloaded files | **a third tab in Save/Load: Save / Load / Debug.** Debug lists the save slots, each with a "Clear" button, then a box "Are you sure? Yes / No" (2026-11-30) |
| Q157b | **Make the wasm smaller** as its own task later (build flags, leaving out code the web game does not use), and a progress bar in the page while it loads? | not looked at | **yes, after D1–D6** | **yes**, after D1–D6 (2026-11-30) |

**IndexedDB** is the browser's own storage for a website (the saves already live there, at `/save`). It keeps files
until the player clears the site's data, and works offline. A version query on every file (`?v=12`, the owner's
idea) works, but each update downloads every file again, the unchanged ones too. **A file's own hash in its URL**
(`monster_moss.anim?h=3fa9c1`) does better: a changed file gets a new URL, so an old copy can never be used; an
unchanged file keeps its URL and stays in the browser's cache across updates. With that, the browser's cache is
enough, and IndexedDB is not needed.

| # | Question | Default | Yours | Answer |
|---|---|---|---|---|
| Q155d | **How files avoid the old-copy problem:** (1) the game version on every file (`?v=12`): every update downloads everything again; or (2) each file's own hash (`?h=3fa9c1`): only changed files download again. Either way, kept by the browser's cache, no IndexedDB | not built | **(2) the file's hash**, the browser's cache only | **a file list with each file's md5; IndexedDB keeps the files with their md5; a different md5 downloads the file again, with the md5 in its URL** (the owner, 2026-11-30): §4.1 |
| Q155e | **The Debug tab in Save/Load:** in every build (players of the published web game see it too), or only with `?debug=1` in the URL and in desktop debug builds? | not built | **only with `?debug=1`** and in debug builds | **in every build for now**, each debug tool switched on/off in a settings file (`assets/data/debug.json`, §4.5) (2026-11-30) |

Sections 1 to 6 describe what was built from these answers (2026-11-30).
