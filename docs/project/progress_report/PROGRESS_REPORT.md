# Progress Report — TOMS on Qt6 + bgfx

> **Purpose:** the living status board for TOMS on Qt6 + bgfx and its migration plan
> ([../03_MIGRATION_PLAN.md](../03_MIGRATION_PLAN.md)). Read the **Next Step** line first when
> resuming work: it says what to do next. Below it are the phase status table, the **Waiting to
> finish** list, a **Log** index (the dated entries live in `1_PROGRESS_REPORT.md`,
> `2_PROGRESS_REPORT.md`, …, oldest first), and **Open Questions**, meaning decisions that need
> the project owner before work continues.
>
> The game's code is `src/core` (compiled unmodified until phase 3) and its content is `assets/`.
> Until 2026-09-27 this project lived in a `toms_next/` subfolder; it is now the repository root
> and that folder no longer exists (older dated entries still mention it).

---

## ▶ Next Step

**Quickening combos, stricter dodges, quick kills on the map, one door to a passage, saves in Google Drive, performance recording** (2027-01-02; [DAILY_2027-01-02.md](DAILY_2027-01-02.md)):
- **Battle** (docs/gameplay/41 §3.1–3.2, 27 §2.9, 42, 54, 57): each step of a combo comes sooner; an ultimate has as many steps as the gauge has points; a sound with each prompt and an answer for each hit; harder dodge games; bosses that land hard.
- **Floors and town** (docs/gameplay/58, 02, 50 §2): far weaker monsters cut down on the map; 60 floors with single doors; mining that fades, hunting with a drawn bow.
- **Cloud saves** (docs/gameplay/59): built on Windows, hidden until the owner puts the Google client ID into `assets/data/cloud.json`; tried with a made-up Google only. **Performance recording** (docs/engine/35): a run's numbers, files and video on one page.
- Windows, changed-only: 32 of 661 passed; 571 more selected ones are switched off. Balance not simulated again. Not played by a person. **Not online**: the web is still version 55. Not committed.
- **Next:** the owner registers the game with Google (59 §4) and plays today's changes in a new game; then the balance is simulated again.

**The volcano in the realistic look, and a faster web build** (2027-01-01, night; [DAILY_2027-01-01.md](DAILY_2027-01-01.md)):
- **Volcano** (docs/engine/34 §9): the Dungeon Tower's first floor and its fight after the owner's two pictures; the hero in real cloth, leather and hair; the Mossling with real moss. Windows with a strong graphics card only.
- **Web build** (docs/project/17 §4): the game's own code compiles in 66 s instead of 120 s; models are packed once.
- Windows, changed-only: 23 of 653 passed; 530 more selected ones are switched off. Not played by a person. **Online**: web version 55, with everything below too, not tested on the web.
- **Next:** the owner judges the volcano beside the pictures, and what still waits below.

**A realistic look for two examples, boss ultimates with dodge games, a Defend that lasts, monsters with specials, save folders, memory rules** (2027-01-01; [DAILY_2027-01-01.md](DAILY_2027-01-01.md)):
- **Realistic look** (docs/engine/34 §8): F01 and every wooden floor, the burning village, the Thicketoad. Windows with a strong graphics card only. The rest (R7) waits for the owner's word.
- **Battle** (docs/gameplay/56, 57, 41 §3, 34 §2.4–2.5, 33 §4): an ultimate for every boss, three games to dodge it, Defend for 10–20 s, slow heavy monsters, fear of magic, five specials. Beginners find it harder in simulated climbs.
- **Saves** (docs/gameplay/55): a folder per slot, written in the background; old saves are lost until a converter is made before the release. **Memory** (docs/engine/33): unused things are let go by rules.
- Windows, changed-only: 23 of 651 passed; most of the others are switched off. Not played through by a person. **Online** since web version 54 (the realistic look is not on the web).
- **Next:** the owner judges the two examples and plays the ultimates, the dodge games and Defend, and decides about 3D monsters on the floors.

**The town's jobs each play differently, and hunting** (2026-12-31, late; [DAILY_2026-12-31.md](DAILY_2026-12-31.md)):
- **Jobs** (docs/gameplay/50 §2–2.4): digging ore is fast tapping on rocks that overheat, with powder kegs; carrying water is much easier; chopping's levels changed places; hunting is new, with six animals.
- Windows, changed-only: 90 of 628 passed; 315 more selected ones are switched off and were not run. Not played by a person. **Not online**: the web is still version 53.
- **Next:** the owner plays the five jobs and says whether the powder keg is what was meant.

**Special attacks for the wand, the twin daggers and the war hammer, the daggers' new attack, no more art styles** (2026-12-31, night; [DAILY_2026-12-31.md](DAILY_2026-12-31.md)):
- **Weapons** (docs/gameplay/22 §4.4–4.6, 54): Comet Drop, Shadow Dance, Mountain Breaker; the twin daggers follow a row of arrows and dots, each right one a harder cut.
- **Taken out:** the art style setting with its pictures and code. **For testing:** every town job at levels 1 to 3 from Visual Studio (docs/gameplay/50 §2.4).
- Windows, changed-only: 111 of 627 passed; the switched-off ones were not run. Not played by a person. **Online**: web version 53, not tested on the web.
- **Next:** the owner plays the three weapons, and what still waits below.

**Every rescue and ending as a cut scene, the town built again from ruins, shouts, the title song** (2026-12-31, evening; [DAILY_2026-12-31.md](DAILY_2026-12-31.md)):
- **Cut scenes** (docs/gameplay/48 §9): all rescues, the choice at the Star, eight endings. Not built: the big moments of §9.4, among them the night raid.
- **The town** (docs/gameplay/53, 50): ruins at first, 13 missions build it again; three levels for each job; digging ore.
- **Sound and climbs** (docs/gameplay/42 §9.3–9.4, 52, 27 §3.6): shouts, a sound for each special attack, one music through a row of fights, the title song; back to the town after giving up, a start at the highest floor.
- Windows, changed-only: 103 of 620 passed; about 420 more selected ones are switched off. Not played by a person. **Online**: web version 52, with the new models and music too, not tested on the web.
- **Next:** the owner plays the town from its ruins, some rescues and an ending. Q305–Q308 are open ([13](../13_OPEN_DECISIONS.md)).

**New models and music, work in the town, the villagers' affinity, human walking, lighter on phones** (2026-12-31; [DAILY_2026-12-31.md](DAILY_2026-12-31.md)):
- **Models** (docs/engine/28 §10): the hero, Leo at 22 and all 25 bosses made again with Direct3D-V3. **Music** (docs/engine/22 §9): all 17 pieces made again with ACE-Music-V1-Flash.
- **The town** (docs/gameplay/50, 51): a notice board, three jobs, 15 quests, 21 villagers' affinity with 105 scenes. Not played by a person.
- **Movement** (docs/engine/28 §9, 29 §3b–3c) and **phones** (docs/engine/27 §1.3–1.4; no real phone tried).
- Windows, changed-only, 72 of 588 tests: 57 passed; 15 ran out of their 90 seconds (Windows holds hidden windows back at 0.27 s a frame) and passed when run again without that limit. 463 more selected ones are switched off. **Online**: web version 51, without most of the new models and the new music, not tested on the web.
- **Next:** the owner compares old and new models and music, and plays the town.

**Ten Years Later, and the dungeon tower's ten themes and bosses** (2026-12-28, evening; [DAILY_2026-12-28.md](DAILY_2026-12-28.md)):
- **Ten Years Later** (docs/gameplay/49): the fourth story, 5 chapters (N01–N25), five new bosses and a last one, 4 endings, weapon levels 11–15 with an awakening, monsters that follow a strong hero, Leo at 22 and Nia in 3D. Measured with auto-play, not played by a person. Not built: new music, the town's changes.
- **The dungeon tower** (docs/gameplay/38 §8d–8f): a theme and a boss on each of its 10 floors; a boss opens the next floor as a start. The bosses' numbers are not measured.
- **Speed** (docs/engine/25 §4c): the effects file is read ahead and is 465 KB (it was 1,138).
- Windows, changed-only: changed-only, 55 of 578 tests: 49 passed; 6 ran out of their 90 seconds (Windows slows hidden windows in the evening) and passed when run again without that limit. 421 more selected ones are switched off. Committed and pushed. **Online** since 2026-12-28 20:56 as web version 49; version 48 (20:24) stopped at 100 % and never started.
- `Editor/bin` was not refreshed: the battle and particle editors there are the ones of the morning.
- **Next:** the owner plays the new story and the dungeon's bosses, and judges both.

**Graphics quality, monsters that wind up, attributes by weapon, no more 2D battle, the Actor Editor in Qt** (2026-12-28; [DAILY_2026-12-28.md](DAILY_2026-12-28.md)):
- **Graphics quality** (docs/engine/27 §1.2, 32 §7): High, Medium, Low or Auto sets every graphics option and the web's download; High on the web looks like the PC.
- **Fights** (docs/gameplay/27 §2.7–2.8): wind-up, varying tempo, 22 new mark pictures, bar weapons take a click anywhere. The 2D battle is removed (119 files, 23 MB).
- **Attributes** (docs/gameplay/03 §13): each says what a point does for the weapon in hand; wand and staff hit by INT alone, daggers by STR and AGI, bows by STR and DEX (Q310).
- **The Actor Editor** in Qt, Chinese and English (docs/engine/29 §4.3); `Editor/bin` refreshed.
- Windows, changed-only: 25 of 541 passed; 510 more selected ones are switched off. Committed and pushed. **Online** since 2026-12-28 12:33 as web version 46 (`c701339d`); version 47 (12:40) opens the town there, not tested on the web.
- **Next:** the owner judges the wind-ups and marks, and the town on the web.

**The first cinematic story scene, its editor, faster builds, a calmer close camera** (2026-12-27, late; [DAILY_2026-12-27.md](DAILY_2026-12-27.md)):
- **Cinematics** (docs/gameplay/48, C1–C3): a player of story scenes (camera shots, actors, subtitles, choices, a press in time, a fight inside the scene, hold to skip) and one scene, the baker's rescue on F03. Not built: starting from three tiles away, swipes, a camera that avoids walls, bubbles and title cards, opening a scene from the event editor; auto-play uses the old talk.
- **The Cinematic Editor** (`Editor/CinematicEditor.cmd`): the real game picture, a six-track time line, the camera by mouse, the scene's files listed by itself.
- **Faster builds** ([17](../17_BUILD_SPEED.md)): the common library `src/core/engine`, a precompiled header, and new names in small headers by area (`core/names/`): 11 s instead of about 60 s.
- **The close camera** (docs/gameplay/41 §5b) is farther and slower.
- Windows, changed-only: 19 of 553 passed (528 more selected ones are switched off); the close camera 10 of 548. Committed and pushed. **Online** since 2026-12-27 22:21 as web version 45 (`34e61894` and the web fixes made after it: the scene's files download with its floor); the scene was played in Chrome.
- **Next:** the owner judges the baker's scene; no other scene is made before that. On a yes: the rest of chapter 1. Q305–Q308 are open ([13](../13_OPEN_DECISIONS.md)).

**The new town (V4), close to the enemy, the map on half the screen, the Controls screen, a weapon's Info button, the magic knife** (2026-12-27; [DAILY_2026-12-27.md](DAILY_2026-12-27.md)):
- **Battle** (docs/gameplay/41 §5b): the camera goes close to the monster while the player picks whom to attack and while it attacks; a card for each monster.
- **Map** (docs/gameplay/29 §3b, 45 §1): on half the screen by a button or M, tapped to walk; the whole floor shows only once it is cleared (its boss beaten, or its stairs up reached where there is none).
- **Controls** (docs/gameplay/46): keyboard keys and gamepad buttons set by the player, the battle's plays by keys, the swipe direction (its default turned round). Not tried with a real gamepad.
- **A weapon's Info button** (docs/gameplay/30 §1c): what the next level needs, its ultimates, every level.
- **Qingxiao, the magic knife** (docs/gameplay/47): an easier bar that cuts at each point, a six-pointed star as its ultimate, its own model, icon and effects; every bar weapon has the same easy timing for now. The balance was not measured.
- **Web only, not tested there:** the download quality asked once.
- **The town's V4** (docs/gameplay/39 §9.10): a building for every place, a square, trees, woods and hills, all 21 people in 3D. 2.0 to 2.6 ms a frame on the RTX 4070; about 57 pictures a second in Chrome on the same PC, with the town at its smallest. The web download grows by about 9 MB (6 MB at small quality), so the owner has it locked on the web for now (`town.json` `"webLocked"`).
- **Before a sale:** the town's buildings and people are made from Qwen-Image pictures, which do not allow commercial use (Q99, [16](../16_DECISION_PLAN.md)).
- Windows, changed-only: 14 of 548 passed in the last run; about 425 more are switched off, the town's own test among them. A local web build works, the town checked in it. Committed and pushed. **Online** since 2026-12-27 evening as web version 44 (`3bd30e9`), the town locked there; checked in Chrome locally and online.
- **Next:** the owner looks at the new town, and tries a gamepad, the close camera and the magic knife.

**Camera levels, mini map icons, four reported faults fixed, the modern town's first corner, a new 3D hero** (2026-12-26; [DAILY_2026-12-26.md](DAILY_2026-12-26.md)):
- **Camera** (docs/gameplay/45): close, normal, far, whole floor or automatic; a new floor is shown whole first. The mini map has an icon for each kind of thing, also in the fog; stairs have a sign and a light.
- **Fixed:** a gate of two tiles takes one key and opens whole; web sound stops when the page is hidden or loses focus; Save/Load fits an upright phone; a used item shows the new value.
- **Built by other sessions, not judged by the owner:** the modern battle (docs/gameplay/42 §0; haze, some effects, the quick skill and the finishing strike are not built).
- **Modern town** (docs/gameplay/39 §9.7–9.9): V1 light, V2 shade and sharp shadows, V3 one finished corner (three buildings, blended ground, a meadow in the wind, lamps). V4, the rest of the town, followed on 2026-12-27. The hero has a new model (docs/engine/29 §3).
- **Music** (docs/engine/22 §8): all made again with two new models the owner chose, ACE-Step 1.5 XL SFT (places) and Stable Audio 3 Medium (bosses); the fights at 132–156 beats a minute, with drums. What each AI model is for: [DAILY_2026-12-26.md](DAILY_2026-12-26.md).
- **Built:** ComfyLive's Curves tab, volume and speed curves on a finished track, a row for each instrument (Q303: good enough), and its notes to drag; made faster the same day (a changed note is heard in 0.4 s, 2.1 s before). **Planned:** a richer sound by AI, and song mode ([plan](../../../AIGamestyle/Doc/Music_Curve_Editor_Plan.md)).
- **Skeletons** (docs/engine/28 §7.1): SkinTokens was tried on 8 models and bends the skin better than UniRig on most; only Vorkath uses it in the game. The other 24 boss models wait for the owner's yes.
- Windows, changed-only: 101 of 101 passed (of 533) for the camera and the faults; for V3 0 of 534 ran, as the 449 selected are switched off. **Online** since 2026-12-26 19:12 as web version 43 (`bd8341b`), without Vorkath's new skeleton (ComfyLive's changes are committed in AIGamestyle).
- **Next:** the owner looks at the town's corner, the camera and the modern battle, listens to the fast battle music, and says whether the other bosses get SkinTokens skeletons.

**All monsters in 3D, a smaller web download** (2026-12-25; [DAILY_2026-12-25.md](DAILY_2026-12-25.md)):
- **Monsters:** 117 of 117 fight in 3D: 77 low-poly models for 79 common ones (docs/engine/31), the Thicketoad and 37 bosses with many triangles.
- **Web download** (docs/engine/32): 37.5 MB in version 41, now 32.4 MB in high quality or 20.7 MB as small files. The player chooses before the first download and
  can change it in Settings. The program is built for size: 2.67 MB over the network, 3.33 MB before.
- **The 3D town is on the web** since version 41, downloaded when it is opened (docs/engine/26 §4.7).
- **Balance** (docs/gameplay/34 §2.3): the normal monsters above F20 have double HP, the vampire bat not. 36 of 42 auto-play climbs reach the end.
- **Online** since 2026-12-25 17:32 as web version 42 (`eddbe70`). Not tried on a real phone.

**One file an event, the 3D town plan, 3D models from a picture, the first fight in 3D** (2026-12-23 and 24; [DAILY_2026-12-23.md](DAILY_2026-12-23.md), [DAILY_2026-12-24.md](DAILY_2026-12-24.md)):
- **Events:** each is its own file; 89 dead or old-story events removed, 125 left; a Story flow tab and a category list in the event editor.
- **Mini map:** an on/off button; the web's dark map and pale monsters fixed, online since version 39.
- **3D town** (docs/gameplay/39, 40), in the game on Windows: a town to walk in, a button for the whole town or the hero's view, 21 rescued people who
  live there and can be talked to, two growths (4 and 10 rescued). 2026-12-24: a gift from each, 14 requests, the first two rescued (Tobi, the blacksmith) in 3D with one
  shared set of animations, a layout checked at many window sizes in both orientations;
  + and − buttons to zoom, an invisible wall that keeps the hero in the picture, the first opening 7 s -> 1 s in the debug build. Q251–Q256 and Q258 are answered: all the people become 3D.
- **3D models** (docs/engine/28): TRELLIS.2 chosen; `tools/model3d/make_model.py` makes a model and a light copy; bosses keep
  many triangles. The glTF viewer shows several models at once.
- **UniRig** gave the Thicketoad a skeleton. Painted again with its arms apart, its arms, legs and body bend well.
- **The first fight in 3D** (docs/engine/29): the hero (sword, bow, staff) and the Thicketoad, and the hero on the floors, in the
  game on Windows; the actor editor binds weapon, arrow, effects and times (`data/actors3d.json`).
- **The bosses in 3D** (docs/engine/29 §10, 2026-12-24): 25 looks for 37 bosses, one shared set of animations, four weapons apart; the nine
  that were small sprites were painted first, two designs each (Q257).
- 2026-12-24, over all changes since the last commit: changed-only 64 tests passed, 298 selected are switched off. 2026-12-23: 74 of 75 (of 485) passed, the new 3D fight test after a correction to the test; 404 selected tests are switched off. Android not built.
- **Web version with the 3D fighters** built, tested in Chrome and published as version 39: 5.3 MB more to download until the first fight, no
  visible cost while playing ([docs/engine/29](../../engine/29_3D_HERO.md) §8). Not measured on a phone.
- **Since version 40:** the first fight starts without its pause, and 1.5 MB less is downloaded until it.
- **The decision planner** (2026-12-24, [16](../16_DECISION_PLAN.md)): 99 open questions closed, 6 left; the order of work is town, clearer battle, balance, cards, dungeon.
- **After `ebb4a06`, committed as `f1e3fd6`** ([DAILY_2026-12-24.md](DAILY_2026-12-24.md)): the battle by commands (docs/gameplay/41, all four steps); a better low-poly look with a Smooth
  edges setting (docs/engine/30, L1 and L2); Capling, Mittenpip and Bonekit in 3D with 800 triangles (docs/engine/31). Changed-only 95 of 505 passed, 410 selected are switched off.
- **The web's black screen when a phone turns:** fixed. **Web version 40 is online** (2026-12-24, `8f98d2b`), with the 3D bosses and the three new monsters, without the 3D town.
- **Next:** the town with all people in 3D (Q258), and doc 16 §2. Colours of the three new monsters.

**The dungeon tower: a second tower with Diablo-like mazes, D1–D4** (2026-12-21; [DAILY_2026-12-21.md](DAILY_2026-12-21.md), docs/gameplay/38):
- Main screen > Challenge the tower > The Dungeon Tower: 10 generated floors (halls, catacombs, caves), bosses on floors 5
  and 10, a start on floor 6 after the first boss, a record, saves inside a climb, and the story map M01.
- Smooth walls, a 45° camera, 8 directions; packs that chase and join as a row of fights; elites, chests, a treasure room,
  random events. All numbers are in `data/dungeon.json`; sliders in System > Debug: gameplay > Random maze.
- Windows Release built. Changed-only: 41 of 478 passed (253 selected tests are switched off). Web published as version 38 (`ea17d90`), checked in
  Chrome: stairs, a reloaded save, a boss, the story's start. Android not built.
- **Next:** the owner plays it; then D5 (balance by auto-play) and D6 (loot that grows), each on the owner's word.

**The web's "Script error" fixed, weapons cost several items, staff and bow poses painted** (2026-12-21; [DAILY_2026-12-21.md](DAILY_2026-12-21.md)):
- **Web:** the page stopped as F02's event gave the key, on a high-density screen. The text textures were dropped while a
  two-line text was being built; now only between two frames. Both web builds rebuilt and checked in Chrome.
- **Web glyph atlas:** each character is drawn once per font and size and reused, one byte a pixel (docs/gameplay/01
  Fonts). The F02 talk takes 9.7 MB of text at 4.95x, before over 48 MB. Windows changed-only: 21 of 461 passed.
  Published as version 37 (`4fa8a42`).
- **Dialogs:** every popup is in the middle of the game, and a talk or mini-game that comes with a news dialog waits for
  its OK (docs/gameplay/12 §4.2). Windows changed-only: 24 of 462 passed. In the published page too.
- **Q221:** a store-built weapon costs gold, its hunted material and two kinds of ordinary drops (docs/gameplay/37 §1).
- The staff's and the bow's charge, attack, miss and big attack are painted for the one hero (docs/engine/20 §6).
- Windows, Q221 and the poses: changed-only, 32 of 460 passed; committed and pushed (`5474e88`).
- **Next:** Q222 after the owner's test.

**A GDD wiki, the trial's three weapons, weapons ×0.45, one hero with the weapons apart, smooth animation** (2026-12-20; [DAILY_2026-12-20.md](DAILY_2026-12-20.md)):
- `docs/gdd/` is a local HTML wiki (zh/en) built from the data by `tools/gdd/make_gdd.py` (`data.gdd_up_to_date`).
- The weapon trial offers the bow, the wand and the twin daggers only. Every weapon hit is ×0.45
  (`damageFormula.weaponScale`). Above F20, fights are still mostly one hit.
- One hero for every weapon. The weapon is its own file, and an `.animset` joins the hero and the weapon(s). The anim
  editor has File > Animation Set. All of it is made by `tools/art/make_hero_set.py`.
- A change of clip blends over 0.1 s. Four faults were fixed after checking every weapon's frames: the jump between
  clips, a staff spin, the sword's arm leaving its fist, and the near dagger floating off (also in battle).
- Windows Release built. Changed-only: 30 of 458 passed. Web and Android not built. Committed and pushed to `main`
  (2026-12-20).
- **Next:** the owner tries the weapons in battle, decides on the fights above F20 being one hit, and answers Q221.

**Game news at the bottom, a boss sequence pays once, weapons built from a material** (2026-12-19; [DAILY_2026-12-19.md](DAILY_2026-12-19.md)):
- The notice dialog sits at the bottom of the screen with no dark layer (doc 12 §4.2).
- A boss sequence pays its gold and EXP once, when the boss falls; a lost one pays nothing (Q124, doc 25).
- The store shows six weapons it builds only from a material; Buy says which monster on which floor gives it. Six new
  monsters in DQ3 boss roles (F09–F31) give the materials, with an unlock dialog; an owned weapon's monster gives its
  family's rare upgrade material ×2 (doc 37, Q217–Q220).
- A monster's own tint and size over borrowed art, in battle and on the 2D and 3D maps (a sprite's glow takes the tint).
- Windows Release built; changed-only: 33 of 447 passed. Web and Android not built. Committed and pushed to `main` (2026-12-19).
- **Next:** the owner plays the six material monsters and answers Q221 (buying uses the material).

**Monsters by strength, skill list, two-handed sword, locked chests, quick checks, dialogs** (2026-12-18; [DAILY_2026-12-18.md](DAILY_2026-12-18.md)):
- The owner's answers built:
  - monsters in DQ3's order by strength (HP first);
  - the battle's Skills list (Q37): monsters hold their attacks, their bars keep filling;
  - the two-handed sword's memory play (Q59–Q63).
- Locked chests (Q32): 14 chests, one each 5 floors. Beating the boss reveals one in a dialog. Five levels, each with its own key.
- Auto-play quick checks:
  - Pause and Continue (also the Pause key), speeds x0.25–x32, a target `until`, chest keys;
  - `tools\quick_check.cmd` and `sim.autoplay_target`;
  - in the battle editor: the same controls and a "Take turns" mode.
  - Fixed on the way: Stop left the keys on the button, and the test battle's auto restart replaced the game.
- Important news is a dialog with OK (`sAnnounce`, `announce.h`; doc 12 §4.2).
- Windows Release built; changed-only: 32 of 443 passed. Web and Android not built. Committed and pushed to `main` (2026-12-18).
- **Next:** the owner tests the chests above F40 (Q216) and Take turns. Story scenarios need `notice_ok` steps when they are
  switched on again.

**Files of about 650 lines, light headers** (2026-12-16; [DAILY_2026-12-16.md](DAILY_2026-12-16.md); rule: [project 15](../15_FILE_SIZE_AND_HEADERS.md)):
- Every file over the limit in `src/core`, `src/game` and `src/engine` split into a folder of smaller parts; the UI system
  is six screen objects. Headers name types (`game_fwd.h`, `json_fwd.h`); `game_types.h` is gone.
- Editing `game.h` rebuilds the game in 15 s (was 23 s); all core and game `.cpp` files in 42 s (was 38 s: more files).
- Fixed: the play time never counted at normal frame rates. Dead code copies removed.
- Release and Debug build. Against the version before: 72 scenes identical to the pixel, two seeded climbs to F12 the same.
  11 of the 72 fail their own check in both versions. Changed-only: 20 of 433 passed. Web and Android not built.
- The editors' four long files split too (`src/editor/src/`, the longest now 469 lines); both editors compared with the
  version before, tab by tab: the same. Their self-tests are switched off, so they did not run.
- `cGame` holds its ten systems by pointer: after editing a system's header everything rebuilds in 12–17 s (was 27–30 s).
  71 of 72 scenes and three seeded climbs the same as before.
- Fixed on the way: the floor view kept a reference to a constant that read 0 after the change, so the floor's monsters and
  items were not drawn. No test saw it; comparing pictures did.
- New scene check `"drawn"` in `walk_3d`, `walk_minimap` and `walk_fog` (switched on): they fail when a floor's monsters or
  items are not drawn, proved with the bug put back. Changed-only: 23 of 433 passed.
- Committed and pushed to `main` (2026-12-16).
- **Next:** the owner's answers in [13](../13_OPEN_DECISIONS.md). If `LNK1235` on `toms_core.lib` keeps coming back when linking (a
  second build passes), find its cause.

**Auto-play tab step by step, a Debug crash fixed** (2026-12-14 evening; [DAILY_2026-12-14.md](DAILY_2026-12-14.md); [gameplay 34](../../gameplay/34_AUTO_PLAY_AND_BALANCE.md) §6.6):
- The battle editor's Auto-play tab asks in 4 steps: what to do (watch one player here / many hidden runs / many runs in
  windows / every ready-made player), which player, how fast or how many, and a Start button that says what it does.
- Results: **Open folder**; runs that did not start or stopped are offered once (Run again / Delete / Keep).
- Shown runs (`--autoplay-quit`), the **? How to use** page (`docs/gameplay/balance/autoplay_help.html`), the tab in
  Chinese; a run's state is Done / Running / Did not start / Stopped.
- Fixed: `f_TuneFrame` looped over a destroyed json temporary (Debug crash); an MSVC 14.52 miscompile crashed Release at
  the first 3D fight; `crash_report.*` writes a crash's stack to `run.log` / `log/crash.log`.
- Changed-only: 12 of 431 passed. Not committed.
- **Done 2026-12-16 (W51–W53):** Replay selected says what is missing and uses the only ticked run, ticks and selection
  stay through a refill; **Report of ticked** makes and opens the analysis page of the ticked runs; with N runs, a player
  choice for each. New test `battle_editor.auto_tab`. Not committed.

**Replays: the browser, the battle-editor tools, quick jumps** (2026-12-14 afternoon; [DAILY_2026-12-14.md](DAILY_2026-12-14.md); [gameplay 34](../../gameplay/34_AUTO_PLAY_AND_BALANCE.md) §6.5–§6.7):
- The replay list (`tools\balance\replay.cmd`, `--replay`), a bar with a speed slider and a draggable timeline.
- The battle editor has Replay, Tuning (F9) and Auto-play (F7) tabs; in `toms_game` F7 and F9 are off in `debug.json`.
- Jumps run off screen behind a waiting circle. Q202 answered "B, then A, then C", all built: B, no sound or visuals in a
  jump (45 min in 0.66 s); A, a saved state every 5 game minutes in `run.sqlite` (that jump now 118 ms); C, states made
  while replaying an older record. `--replay-check` and the new `--replay-check-states`: 9 runs, 0 problems.
- Old runs in `log\autoplay` deleted (none could jump quickly). Changed-only: 18 of 431 passed. Not committed.
- **Next:** new runs (`tools/balance/run_profiles.py --seeds 1-3`) once Q195–Q197 and Q199–Q201 are answered; then tune.

**Auto-play doc 34 phases C–G** (2026-12-14; [DAILY_2026-12-14.md](DAILY_2026-12-14.md); [gameplay 34](../../gameplay/34_AUTO_PLAY_AND_BALANCE.md)):
- Q198 done: the 8 missing bosses are on the DQ3 boss curve; the pages were made again.
- C: a seeded `--sim` with no drawing, and `tools/balance/run_profiles.py` (a climb in 12–17 s).
- D: `run.sqlite`, `--replay` with its bar and jumps, `--replay-check`, F9 "Monster tuning" with Save.
- E: `make_autoplay_report.py` writes `log/autoplay/report.html`, against `balance_targets.json`.
- F: `"challenge": true`; quests with `startOnFloor` / `autoClaim`; the Treasure Imp on F12 with a "!" on the mini map.
- G: 21 runs; no number changed. Changed-only: 16 of 429 passed. Not committed.
- **Next:** the owner's answers to Q195–Q197 and Q199–Q201, then tune and run again.

**Auto-play and tuning, doc 34 phases A and B** (2026-12-13 afternoon; [DAILY_2026-12-13.md](DAILY_2026-12-13.md); [gameplay 34](../../gameplay/34_AUTO_PLAY_AND_BALANCE.md)):
- A: DQ3 HD-2D numbers on 90 monsters and the hero level table (`tools/balance/`), every change in `adjustableParameters.json`.
- B: `cAutoPilot` plays the game by a success rate; the F7 panel (settings, Start here, offscreen runs into `log/autoplay/`,
  results side by side); `docs/gameplay/balance/autoplay_results.html` reads the runs.
- 7 profiles: 70–100 % reach the F35 ending in 32–56 game minutes; 50 % and 60 % die on F07 and F15.
- Release builds; changed-only 11 of 424 passed. Committed and pushed.
- **Next:** Q195 (3-hour target) from the owner; then tune with the runs; phase C (seeded, no drawing), D (record + replay).

**Magic on the monster pages** (2026-12-13; [DAILY_2026-12-13.md](DAILY_2026-12-13.md)): `tools/make_monster_sheet.py` reads
`magic.json`: each monster's resistances, INT and spells in its record; INT and Magic columns, a 魔法 filter, CSV. Checked in
headless Edge. **Next:** as below (magic).

**Magic: four elements of five levels, MP** (2026-12-12; [DAILY_2026-12-12.md](DAILY_2026-12-12.md); [gameplay 33](../../gameplay/33_MAGIC.md)):
- Thunder, light, dark and poison, 5 spells each, learned by hero level; cast from the Magic button (element, spell, then the
  sign drawn); the hero's MP bar; monsters' resistances and INT; 31 monsters cast spells; poison on both sides.
- MP back (Q181): level-up, walking with a staff or wand, 魔力藥水 (shop, casters' drops), 魔力泉 tile, `"restoreMp"` event.
  Poison can knock out the hero (Q180).
- All generated by `tools/make_magic*.py`; `toms::cMagicBook` + `unit.magic_book_test`; 5 magic scenarios.
- Release builds; changed-only 9 of 422 passed.
- **Next:** place 魔力泉 on floors, play and tune the numbers (Q182); healing and support spells later (Q184).

**Five chapter bosses, monsters by floor, the DQ formula** (2026-12-09; [DAILY_2026-12-09.md](DAILY_2026-12-09.md); [gameplay 27](../../gameplay/27_ATTACK_MOMENT_AND_TOWER_RUN.md), [gameplay 32](../../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §9.5):
- New harder bosses on F05/F10/F15/F20/F25: Gearjaw Sentinel, Thornveil Knight, Hexwhisker, Cragmaul, Hoardmaw (in place of
  gravewarden, chronoknight, grimoox_warden, buried_colossus, grey_mask). About 30 % more HP, more ATK and DEF, an attack every 2.4 s; each has its own special
  (cells, name in the banner) and three attacks with their own animation (`enemies.json` `"attacks"` `"clip"` →
  `attack_<clip>_<id>` at the hit). Our own designs, painted from text; the owner's DQ pictures only set the kind.
- `tools/make_monster_sheet.py` → `docs/gameplay/monsters/stage_monsters.html` (+ `_sprites`): every floor's monsters
  with stats, attacks, specials, like `dq_monsters.html`. Local only.
- Committed 12-08 evening (`02c3c6c`): the Dragon Quest damage pipeline (`cDamageFormula`), the DQ reference dictionary.
- Release builds; changed-only 0 of 416 (all selected tests switched off); hidden scenario runs by hand: each boss's intro,
  special and own attack clip seen. **Not committed.**
- **Owner:** what happens to Bran (grey_mask) and `ev_c5_unmask` on F25; point the DQ page builder at `DQReference/`; the
  8 missing bosses of the no-map floors. **Next:** play the bosses; balance them for the new formula (doc 32 §9.2 C1).

**cGame made of systems** (2026-12-08; [DAILY_2026-12-08.md](DAILY_2026-12-08.md); [project 14](../14_GAME_NODES.md) §9.1):
- cGame's functions moved into ten systems in `src/core/game/systems/<area>/`: `cGameArt`, `cHeroProgress`, `cOverlays`,
  `cFileGate`, `cFloorRules`, `cBattleSystem`, `cWalkView3D`, `cStorySystem`, `cGameUi`, `cPreviews`. Each is made once with
  the game and handed its data (`sData`); a call upward is a signal on `cGame::m_oBus` that cGame answers. A new CLAUDE.md bullet.
- game.h 1,584 -> 822 lines; cGame's .cpp code ~13,000 -> 2,369 lines (48 functions); 15 files gone from `core/`.
- Release and Debug build; changed-only 2 of 415 passed; 120 walk/battle/menu/store/stage/stairs scenarios: 77 pass, the same 43 fail as at the last commit.
- **Next** ([project 14](../14_GAME_NODES.md) §9.2): the floor objects off cGame's friends (project 13 §1b); the battle and the UI
  into smaller objects; each state owned by one system; loading, saving, the scenario runner out of cGame.
- **Battle, the same day:** attacks take turns and the other side's bar fills on (the hero's attack bar now cools down and
  charges through a monster's attack); a monster's special warning waits for the hero's attack (its clock counts on to
  full, then warning, then the strike); the ultimate's button is gray when the hero may not attack. Not seen in a fight yet
  (the battle tests are switched off).

**Features as objects, not more `cGame`** (2026-12-07; [DAILY_2026-12-07.md](DAILY_2026-12-07.md); [project 12](../12_CPP_NAMING.md) §8):
- A new CLAUDE.md rule: a feature (own state, settings or drawing, or a function over ~80 lines) is its own class, made
  once, its data handed in as parameters, events out, a unit test.
- Moved out: the mini map (`cMiniMap`), Debug: gameplay (`cGameplayDebug`), the first-person arrows (`cFpPad`), the F4
  window (`cPerfWindow`), the attack beat (`cAttackMoment`), items / stats / weapon levels / gear (`cItemBook`,
  `cPlayerStats`, `cWeaponLevels`, `cOwnedGear`). `cGameSession::f_Frame` is update, then render.
- **The game as a tree of nodes** ([project 14](../14_GAME_NODES.md)): `cGameNode` / `cNodeTree` (Discard or Keep, held
  resources freed when nobody holds them); the main screen node (`cMainScreenNode`); step 1 of the battle and the stage
  (`cBattleNode` owns the fight's state, systems and art; `cStageNode` the floor, its monsters, fog, 3D view, mini map).
  `game.h` 2,250 -> 1,943 lines. Next, step 2: the battle's ~3,000 and the walking's ~1,700 lines of functions into
  their nodes; then title, overlays, the UI split.
- `cGame` now: ~470 functions, ~11,000 lines (was 504); 26 over 80 lines (the UI builders the biggest).
- `src/core/game/systems/` sorted by kind into `battle/`, `plays/`, `hero/`, `floor/`, `story/`, `tower/`, `ui/`
  ([project 12](../12_CPP_NAMING.md) §8).
- Walking into an NPC or a monster: the hero stays on his own tile (talk again by walking into it again; Enter talks
  beside it; every monster fought from beside it). `scenario.walk_bump_npc`, `scenario.walk_bump_monster`.
- **Later, not committed:** text keys in one namespace per group (`toms::BATTLE_TEXT::g_pszWordParry`; 44 groups,
  `ev_...` in `EV_TEXT`; [project 12](../12_CPP_NAMING.md) §7); `cGame`'s loose members grouped into 13 structs in
  `src/core/game/core/state/` (`m_oData`, `m_oTuning`, `m_oBView`, `m_oWalk`, `m_oTravel`, `m_oTower`, `m_oDlg`,
  `m_oShop`, `m_oMenuState`, `m_oSave`, `m_oScenario`, `m_oPreviews`, `m_oSprites`; [project 14](../14_GAME_NODES.md) §8);
  `game.h` 1,943 -> 1,579 lines. Release builds; **changed-only 0 of 413** (every selected test is switched off): run
  the scenarios before committing.
- **Later, not committed:** moving the hero is its own object, `cHeroMover`, talking on the game's own bus `cGame::m_oBus` (`sHeroStepAsked` out, `sFloorLeft` in; [project 14](../14_GAME_NODES.md) §3b); changed-only 1 of 414 passed.
- **Open job, the owner continues it next time: split game.h into objects** ([project 14](../14_GAME_NODES.md) §9). About 520 `cGame` functions (~13,000 lines) go into five areas: battle, walking, UI, events and story, systems. Each area becomes objects that talk on `m_oBus`. Order: walking first. Run the walk, battle, menu and store scenarios once before the next move.
- Committed. Changed-only 3 of 413 (the bump), 14 of 411 (the folders) and 16 of 411 (the nodes), all passed; Release and Debug build; 14 switched-off scenarios pass by hand.
- **Owner:** project 13 §1b (a render thread? the order of the node moves? release at once or by budget?); the two old scenarios `battle_enemy_attack`
  and `battle_parry`; the push of `3ef24db` + `20b70c1` (refused with 403, not pushed).

**Type names, the hero in first person, default vs player settings** (2026-12-05; [DAILY_2026-12-05.md](DAILY_2026-12-05.md); [project 12](../12_CPP_NAMING.md) §3b, [gameplay 29](../../gameplay/29_FIRST_PERSON_VIEW.md)):
- A new C++ rule: `c` class, `s` struct, `e` enum (nested too). 869 project types renamed by `tools/naming/rename_types.py`;
  third-party untouched; Release and Debug build. The stale log macros (`TOMS_LOG_WARN`, ...) fixed.
- First person: a wall right behind the hero no longer hides him (the camera keeps its place, the wall see-through).
  The default camera is 2.65 m up, 1.35 m back, 47° down.
- `stage3d.json` is the default file; `settings.json` `"gameplayDebug"` keeps only what the player changed. The owner's
  Debug save had an old camera overriding the defaults: removed.
- Phone UI bigger and held screen arrows (committed earlier as `3ef24db`). Changed-only 6 of 401, all passed.
- **Owner:** a new game in the Debug build; the slow phone's details; the 63 older variable names.

**The web build fast again** (2026-12-03, evening; [DAILY_2026-12-03.md](DAILY_2026-12-03.md) #25-27; [engine 01](../../engine/01_ARCHITECTURE.md) §6.1):
- It was not stuck at "Linking toms_game.html": Asyncify (on since WebGPU only) rewrote most of the game in a silent
  `wasm-opt` step. Now only WebGPU's start-up path (`src/game/web/asyncify_only.txt`), with native wasm exceptions:
  link ~18 s (was 55-68 s), wasm 7.1 MB (was 10-11 MB). Saves no longer `fsync` on the web (they paused the page).
- `web.smoke` and `web.smoke_mt` run on the real GPU (`--gpu`) and pass.
- Not committed. Changed-only 6 of 400, all passed. **Owner:** `web.page_coi` / `web.page_nothreads` also need `--gpu`?

**The beat felt, the hero's attack never cut off, a combat system** (2026-12-03, last; [DAILY_2026-12-03.md](DAILY_2026-12-03.md) #21-24; [gameplay 27](../../gameplay/27_ATTACK_MOMENT_AND_TOWER_RUN.md) §2.2-2.3):
- A tap or a swipe in the beat is answered at once: on time the perfect sound, a green ring and 完美！; too early the
  miss sound, a red ring and 太早. Swipes are judged mid-drag (Capling's dodge failed when let go late).
- A monster never cuts off the hero's attack: its bar fills on and waits full (`battle.json` `attack_holds_foe_fire`);
  the hero's own hit's pause lets the bars fill; one monster's attack at a time.
- `game_combat.cpp` split into six files by area; the timing rules in `toms::CombatSystem`
  (`src/core/game/systems/battle/combat_system.h/.cpp`, `unit.combat_system_test`).
- Committed with the whole day's work. Changed-only 6 of 400, all passed. **Owner:** try the staff and Capling in a fight.

**A run-away treasure carrier, the attack beat's tap fixed** (2026-12-03, later; [DAILY_2026-12-03.md](DAILY_2026-12-03.md); [gameplay 31](../../gameplay/31_MONSTER_BEHAVIOURS.md), [gameplay 27](../../gameplay/27_ATTACK_MOMENT_AND_TOWER_RUN.md) §2.3):
- Monsters take a floor behaviour by name (`"behavior"`; `assets/data/monster_behaviors.json`). `runAway`: wanders its area,
  runs from the hero within 4 steps (slower than his held step), tires, calms down far away; drawn eased with a hop.
- F02's loot runner (搬寶小鬼) carries a treasure box; its "?" shows on the mini map even on unseen tiles; rich drops.
- The tap: judged on the press, `tapWindowMs` either side of the ring closing; a tap on a monster in the beat no longer
  changes the target. The old combo bar no longer shows during the beat.
- Not committed. Changed-only 5 of 399, all passed. **Owner:** chase it on F02 (Debug rebuilt); which floors get one (W48).

**Culling, instanced walls compared, Settings > Graphics, the web on WebGPU only** (2026-12-03; [DAILY_2026-12-03.md](DAILY_2026-12-03.md); [gameplay 24](../../gameplay/24_STAGE_3D.md) §8, [engine 27](../../engine/27_GRAPHICS_OPTIONS.md)):
- Confirm boxes centred; a monster's attack beat slower (the instruction first, `readMs` 900; longer answer times).
- The 3D floor leaves out what is outside the view or past the fog (`view_cull.h`; the same pictures).
- Walls as instances, recalculated only when the hero moves: built, off. Merged stays (the same on F01; slower on a
  128 × 128 floor).
- Settings > Graphics (in game and on the title): 3D resolution, lighting, stair lights, frame rate, fog, shadows. Auto =
  the device's default. Phones: 720 3D (1280 × 720 / 720 × 1280), simple light and fog, one stair light; `--phone` on Windows.
- The web is WebGPU only (no WebGL2); its smoke test passed on WebGPU.
- Not committed. Changed-only 3 of 397, all passed. **Owner:** try the options on the slow phones (W47).

**The smith's upgrades, the blacksmith's cage, first person by default, walked tiles** (2026-12-02, later; [DAILY_2026-12-02.md](DAILY_2026-12-02.md); [gameplay 30](../../gameplay/30_WEAPON_UPGRADES.md), [gameplay 29](../../gameplay/29_FIRST_PERSON_VIEW.md) §3a, §3b):
- Weapon EXP only makes a weapon ready; the rescued smith raises it for 30 gold × the level and, at Lv 3/5/7/9/10, its
  family's materials. Monsters drop materials and junk by chance; the store's 賣出 tab. EXP past the next level thrown away.
- A chapter asks "挑戰？" first; System > 放棄挑戰 ends a climb, everything kept. The Equipment tab lists every level (scrolls).
- First person by default; key doors stand across their passage. The blacksmith's rescue is chapter 1's: F01's boss →
  Tobi's scene → Sir Wobbles (F02) gives the cage key → the 3 × 1 cage on F02 opens → the forge. The mini map greens the tiles walked.
- Not committed. Changed-only 22 of 394, all passed (15 new scenarios / tests). **Owner:** play chapter 1 to the cage;
  tune the costs and drops (W45); your F01 `ev_打到第一層Boss` and the stale floor index (W46).

**The mini map** (2026-12-02, later; [DAILY_2026-12-02.md](DAILY_2026-12-02.md); [gameplay 29](../../gameplay/29_FIRST_PERSON_VIEW.md) §3b):
- A mini map at the top left of the walking scene: the tiles seen in the fog, doors, stairs, the hero's arrow, and every
  monster, item, person and event as a question mark. Its range (1–15 tiles) by − / + under it (kept at once) or Debug: gameplay.
- Not committed. Changed-only 7 of 379, all passed (new: `walk_minimap`, `walk_minimap_zoom`). **Owner:** try it in the
  rebuilt Debug or Release build.

**See-through walls, the Debug build's frame rate, the numpad and a key map** (2026-12-02; [DAILY_2026-12-02.md](DAILY_2026-12-02.md); [engine 25](../../engine/25_PERFORMANCE.md) §4b, [gameplay 29](../../gameplay/29_FIRST_PERSON_VIEW.md)):
- A wall hiding the first-person hero is drawn at alpha 0.5 in a cone round him (2× the first size; a second, blended pass).
- The Debug build's low fps: shaders compiled `-O 3` in every configuration (`cmake/TomsShaders.cmake`), `stage3d.json`
  read once, the third-party libraries optimised in Debug, the Events news dot twice a second. Debug first person
  37.8 → 5.9 ms a frame; Debug main screen (the owner's save) 87 → 165 fps. Release first person 0.45 ms.
- Logs and dumps in `log/` (ignored); `**/save/cache/` ignored.
- Numpad 1–9 drive the walking buttons; every walking key comes from `assets/data/keymap.json`.
- Committed. Changed-only 7 of 377, all passed. **Owner:** judge speed in Release; numpad 1 / 3 / 5 and the menus' keys open.

**The floor in fog, a first-person view, the Debug: gameplay window** (2026-11-30, later; [DAILY_2026-11-30.md](DAILY_2026-11-30.md); [gameplay 28](../../gameplay/28_STAGE_FOG.md), [gameplay 29](../../gameplay/29_FIRST_PERSON_VIEW.md)):
- Every floor in fog: 4 tiles clear, gone by 6; tiles once seen remembered (greyed), their monsters and things shown only in
  sight; walls do not block; saved per floor. In the mesh shader (`fs_mesh.sc`).
- First person: walls 2 m, sprites upright; ↑ ↓ step, ← → step aside, Q / E and two screen buttons turn (six buttons); the
  camera near / far (default) / high with sliders, closer where a wall is behind him; the hero drawn in front of it (1.0 m).
- System > Debug: gameplay opens an ImGui window over the game: jump to any floor, perf, view, camera, fog, font size;
  Save, Set all to default.
- Not committed. Changed-only 6 of 376, all passed. **Owner:** play them and say what becomes everyone's start (W43, W44).

**The web downloads only what it needs, when it needs it; Save / Load Debug; Settings > Download format** (2026-11-30; [DAILY_2026-11-30.md](DAILY_2026-11-30.md); [engine 26](../../engine/26_WEB_DOWNLOAD_ON_DEMAND.md)):
- `toms_game.data` 17.6 → 2.88 MB: the core only. The other 160 files (14.7 MB) are on the server by themselves, with an md5
  list; IndexedDB keeps them; a changed md5 downloads again (`?h=<md5>`). The web title is the sea only.
- Every floor change: "讀取資料中…請稍候", then a box with the files, MB, the file now and %; the floor's battle files come with
  it; the next floor ahead. Tested on Windows by the stream tests (`--stream-test`).
- Save / Load has a Debug tab (Clear per slot); `data/debug.json` switches each debug tool.
- Settings > Download format: WebP / ASTC 8×8 / ASTC 6×6 (zlib-packed: 3.58 / 2.02 MB vs WebP 3.49 MB), then a relaunch.
  Formats the device cannot use are hidden (WebP alone: no section). On the title's Settings too.
- Later: the ASTC encoding prints a line per page with the time left, live in the build (`USES_TERMINAL`).
- Not committed. Changed-only 76 of 370, all passed. **Owner:** try the web version and ASTC on a phone (W41, W42).

**The attack beat, boss rounds, the main screen and climbs by chapter** (2026-11-28; [DAILY_2026-11-28.md](DAILY_2026-11-28.md); docs/gameplay/27):
- Every monster attack is a beat: the camera in, an answer read from its pose (guard, swipe, tap, taps, shape, waves), the
  result, about 1-1.3 s, with no attacking meanwhile. 96 monsters' attacks are data.
- Before a boss: rounds of 1, 2, 4 monsters (4 in a fight now); the boss opens with its special.
- The main screen (story, then chapter); one chapter a climb; a death loses half the climb's gold and crystals; a tally;
  stamina is 1 a fight and +1 every 5 min (stamina.json); Challenge Towers.
- Later: the tutorial (the weapon trial) moved from New Game into chapter 1's first climb, so New Game shows the main screen.
- Later: **WebGPU in the browser** (W37 done): the web build starts on WebGPU and falls back to WebGL2 by itself; web smoke 4/4 (real GPU: WebGPU, software GPU: WebGL2, single and threaded).
- Not committed. Changed-only 71 of 359, all passed. **Owner:** play the beat and the main screen; card fusion is next.

**The long bow, Taichi Spin, the trial's weapons from a file, the camera in a boss's special, the memory blade** (2026-11-27, later; [DAILY_2026-11-27.md](DAILY_2026-11-27.md)):
- The long bow: an aim line from the bow hand that grows to the target by level, stops there, is steered against its
  shake; damage by rings (DEX widens, STR adds). Its ultimate Taichi Spin: turn a Taichi for 5 s, 110 %-500 %.
- The weapon trial's weapons, labels, lines and how-tos from `data/weapon_trial.json`; the long bow in it.
- A monster's special: the camera close only at its attack, and the player cannot attack then.
- The memory blade: all its commands at once, hidden after the first (from memory); circles and squares by level, at most 5,
  harder shapes hit harder.
- Committed and pushed. Changed-only 62 of 350, all passed. **Owner:** play the long bow, the memory blade and a boss's special.

**The magic staff's circles: symbols from a data file, an editor, the slide** (2026-11-27; [DAILY_2026-11-27.md](DAILY_2026-11-27.md)):
- The circles in the screen's middle, apart; often laid out as a symbol (rings, rows, a star, letters A-V) in drawing
  order, each lit at its own time; chances by staff level; all in `data/circle_symbols.json`.
- The battle editor's Symbols tab: curves / points with a time each (as FM79979's PathEditor), Play, Try in the battle.
- The slide (touch the first, move through the rest); the tutorial explains the staff; the UI font rebuilt (375 missing).
- Committed with this report. Changed-only 58 of 346, all passed; name lint 0. **Owner:** try the Symbols tab.

**Every floor 3D, no hard-coded names, the performance checker (F4)** (2026-11-26; [DAILY_2026-11-26.md](DAILY_2026-11-26.md)):
- Every floor's battle 3D; Settings > Test: jump to any floor; the F30 / F25 bosses visible again (borrowed looks' clips).
- No name as a string in the game's C++: game_names.h, field_keys.h, text_keys.h (generated, tools/make_text_keys.py),
  ui_names.h, res_keys.h; `lint.game_names` checks it (doc project/12 §7).
- F4 on every screen (and Settings > Performance checker, for a phone): each update and render timed, draw calls, triangles, GPU per view; Ctrl + / Ctrl − text; a dump
  under 30 fps for a whole second (30 s quiet, not the same cause twice). The UI no longer re-checks hidden screens:
  F30's map Debug 48 -> 60 fps (doc engine/25).
- Not committed (after the owner's `c7bc57e`). Changed-only 57 of 344, all passed.
- **Owner:** the 13 ms UI was the Debug build; open the menus / store / battle once (hidden screens no longer refresh);
  look at `render.walk3d` next?; the fallback-numbers row in doc 13.

**Fights: monster MP and chances, bigger ultimates, the hero's shout** (2026-11-25; [DAILY_2026-11-25.md](DAILY_2026-11-25.md)):
- Each monster move has a chance, each monster its own MP (enemies.json "mp"); a special attack costs MP; the six cells
  show only while one is coming. Hivebear: 3 specials of 14 moves (was about 60 %); the trial toad fixed.
- The bow's and the staff's ultimates big in the middle of the screen with much stronger effects; no play before a boss's
  introduction; the staff's hint faster; the hero shouts when an ultimate ends; the battle editor can try the ultimates.
- Not committed (after the owner's `27819e6`). Changed-only 53 of 341, all passed; naming checker 0 edits.
- **Owner:** `castle/ground_n.jpg` missing from git; listen to the shouts; try the ultimates in the battle editor.

**The web build smaller: 43.5 MB -> 16.3 MB of data** (2026-11-23, later; [DAILY_2026-11-23.md](DAILY_2026-11-23.md)):
- The atlas pages are WebP on the web (quality 90; `tools/web/pack_webp.py` at build time, libwebp's decoder in the game,
  `x.png` read as `x.webp`); the repo keeps the PNGs. Earlier: normal maps JPG, LZ4, the brawler left out.
- The owner committed `1438147` (the staff); this is not committed. Changed-only 54 of 341, all passed; web smoke on the GPU passed.
- **Owner:** play the web build; quality 80 (-1 MB) or drop the web title scene (-3 MB)?

**The magic staff: 6 clicks, its plays round the monster** (2026-11-23, later; [DAILY_2026-11-23.md](DAILY_2026-11-23.md)):
- The staff's clicks 10 -> 6 (Lv 1-4, 10); its attack's circles and its Star Seal's shape now round the monster aimed at.
- A new data setting `"around"` (hero / between / monster) for a weapon's play and a special move's; the bow is "between".
- The owner committed `47cefe4` (chapters 6-7, S6, ...); this is not committed. Changed-only 53 of 340, all passed.

**The story revamp complete: chapters 6-7, four endings, every NPC following the story** (2026-11-23; [DAILY_2026-11-23.md](DAILY_2026-11-23.md)):
- Chapter 6 (the Sanctum: Liora's mirror, the children, the family scene) and chapter 7 (Kai, Vorkath's truth, the last
  temptation, the Star); the endings The God / Everyone Home / The Avenger / Home; S6: "How are things?" in all 16 village
  places by chapter, the floor NPCs rewritten, the old text-only events gone. Doc [gameplay/23](../../gameplay/23_STORY_REVAMP.md).
- Battle: the boss dark, then coloured, then its banner; the hero runs between a sequence's fights; the charge points kept;
  the bow's target in the middle. 3D floors: an animated sign over every stair.
- The owner: other 4 languages ignored until release; F36-F70 kept as an extended battle area.
- Not committed. Changed-only 53 of 340, all passed; naming checker 0 edits. **Owner:** play to an ending; the borrowed boss looks.

**A boss's fight as a sequence; the bow's ultimate camera** (2026-11-22, later; [DAILY_2026-11-22.md](DAILY_2026-11-22.md)):
- A boss's guards are fought one at a time; after each win the 3D stage travels on to the next monster (no result
  screen, the hero back to idle); the monsters still to come wait further on as dark shapes; a ladder of the fights
  down the left, black until reached; the boss last. Doc [gameplay/25](../../gameplay/25_BOSS_GAUNTLET.md) (+ zh_TW).
- The bow's ultimate: over the hero's shoulder toward the monster as it fires, then the camera cranes up for the
  meteor shower. The stairs' treads darker (owner's commit `d821674`).
- Changed-only 37 of 324, all passed; naming checker 0 edits. **Owner:** fight a floor boss; Q122-Q125.

**Every floor walks in 3D, no 2D map; view size, event swirls, 3D stairs** (2026-11-22; [DAILY_2026-11-22.md](DAILY_2026-11-22.md)):
- Each floor's walls and ground are made from its tile map when entered (`floor_mesh.cpp`), in 10 AI-painted looks; the
  browser is 3D too; the 2D map, its camera and Settings row are removed; a loading circle shows for a slow scene.
- Settings > View size x1-x3 (x1.5 default); events are a swirl of light; stairs are four steps (up, or down into a pit)
  with their own light. Doc [gameplay/24](../../gameplay/24_STAGE_3D.md) (+ zh_TW).
- The owner committed `6d89213`, `ed9ce58`, `909d5ac` (11-21); the 11-22 work is committed after this report.
  Changed-only 35 of 322, all passed; naming checker 0 edits; web smoke test passed.
  **Owner:** play a few floors; Q118-Q121. Next: doc 24 step 3 (painted monsters and people on the map) or chapters 6-7.

**The story's chapters 4–5 playable; F01 walks in real 3D** (2026-11-21; [DAILY_2026-11-21.md](DAILY_2026-11-21.md)):
- Chapters 4–5 (F16–F25) written in zh_TW + en: the buried ones and the vision of Leo's birth (Bran, Mom's brother), the
  Collectors' barracks, the cells, Mira, Grey Mask unmasked as Bran and the big choice (kill, spare, justice). 14 new scenarios.
- The owner: walking a floor "looks 80s". Doc [gameplay/24](../../gameplay/24_STAGE_3D.md) (+ zh_TW) plans real 3D floors;
  step 1 built: `tools/stage3d/make_floor3d.py` (tile map -> model, AI-painted looks), F01 in 3D with the sun's shadows, a
  tilted follow camera, the painted hero; `--walk-3d`; scenario `walk_3d`.
- **Not committed.** Changed-only 34 of 322, all passed (after `tools\build.cmd`); naming checker 0 edits; 182 tests switched off.
  **Owner:** play F01 and chapters 4–5; Q117–Q121; commit when you want. Next: 3D step 2 (every floor, Settings) or chapters 6–7.

**The story revamp: chapters 1–3 playable; one rundown for every special attack** (2026-11-20; [DAILY_2026-11-20.md](DAILY_2026-11-20.md)):
- The owner rated the story "1 of 10"; doc [gameplay/23](../../gameplay/23_STORY_REVAMP.md) (+ zh_TW) plans the revamp from the concept
  book (pitch B, the orphan, with Princess Liora; 7 chapters × ~5 floors). S1 tools built (rescue, scenes, village places, saved quests).
- Chapters 1–3 (F01–F15) written in zh_TW + en: the burning village, the forest path (Kai, Pip), the gate of lies (the ledger, Kai's sister);
  rescues grow the village (10 places), 5 quests, choices on mercy / vengeance / trust, comic side quests, Liora's letters.
- Every weapon's ultimate and every monster special attack: the play, a boss-style introduction, the attack (a `CLAUDE.md` rule);
  sword → Tiger Wind, staff → Star Seal.
- **Not committed.** Changed-only 19 of 307, all passed (after `tools\build.cmd`); naming checker 0 edits; 181 tests switched off by the owner.
  **Owner:** play chapters 1–3; Q108; commit when you want. Next: chapter 4 (F16–F20).

**The bow's new ultimate, the Cyclone Volley (旋風連矢)** (2026-11-19; [DAILY_2026-11-19.md](DAILY_2026-11-19.md)):
- A ring on the hero's head with sparks going round it: circle it 3 times clockwise, then 3 anticlockwise, in 6 s (a new
  play type, `spinCircle`). Then the hero's own introduction like a boss's (the camera on him, the banner "絕招發動！" with
  the move's name typed in; the fight waits), then 10 shots that fall on the monster as a meteor shower, each a hit.
- New in the move data: an `intro` beat, `hits` with `projectile` / `impact` / `extra` and the hero's clip `speed`, a camera
  pan (`value`), `"when": "landed"`; 7 new effects. It replaces the bow's free shot (Q108); its numbers are Q109.
- The owner committed `0c6c8c5` (the 11-18 afternoon). **11-19 not committed.** Changed-only 22 of 284, all passed (after
  `tools\build.cmd`); naming checker 0 edits; `particle.check_battle` switched off.
  **Owner:** play it (battle editor, filter `cyclone`); answer Q108, Q109 (and Q106, Q107).

**New weapon and skill play: the memory blade (憶刃) and its ultimate the Sigil Chain (千刃印)** (2026-11-18; [DAILY_2026-11-18.md](DAILY_2026-11-18.md)):
- The memory blade's play `swipeRecall`: the ways show one by one over the hero (0.5 s each), then "Go!", swiped back from
  memory in 1 s (1.5 s by Lv 5; red prompts, the other way, from Lv 6). Its ultimate `swipeChain`: ten commands on a top
  bar in 5 s; a full finish at 10, a partial one from 6, else it fizzles.
- Chosen in the new game's weapon trial ("Try the memory blade"; the owner, Q105). The battle editor: filters on the test
  setups and the Scenarios tab; the setups listed in the Scenarios tab to play freely (`slime Lv1 memory blade`, G).
- Doc [gameplay/22](../../gameplay/22_MEMORY_BLADE_AND_SIGIL_CHAIN.md) (+ zh_TW) with more weapon and skill ideas; Q100–Q107.
- The owner committed `306c097` (the memory blade work). Afternoon: the special attack needs **3 points, not 5**, now a number
  in the data, `battle.json` `"superPoints"` (saves follow it; a rebirth's halved value stays): **not committed**.
  Changed-only 20 of 282, all passed (after `tools\build.cmd`); naming checker 0 edits; `unit.run_state_test` and `unit.save_test` switched off.
  **Owner:** say whether 3 points is right; play the memory blade and tune the times; answer Q106 (next idea) and Q107 (keyboard); Q100–Q104 only to change them.

**Character animation from video: the plan, and videos of a character in ComfyLive** (2026-11-16; [DAILY_2026-11-16.md](DAILY_2026-11-16.md)):
- The plan ([engine/24](../../engine/24_VIDEO_TO_SKELETON.md), + zh_TW): a video of one character, its skeleton (DWPose), one part
  set, bone keys in a `.anim`, the anim editor playing the clip beside the video; the hero first. Only step 1 is built.
- ComfyLive makes the video in its window and headless (`"graph": "video"`): Wan 2.2 TI2V-5B (Apache 2.0), and for tests
  HyperFlow H3 Flash Q3_K_M (`"video-h3"`), whose licence limits where its outputs may be shown (Q98, open). The frames are
  numbered PNG files beside an MP4 and a settings file.
- A reference picture as the first frame keeps the game's character (tried with hero concept 606). Remove background is on by
  default: frames with only the character.
- On the RTX 4070: Wan 212 s for 3 s at 1280 × 704; HyperFlow 61 s for 3 s at 832 × 480, peak 10.5 GB.
- Afternoon: Qwen Image 2.1 in ComfyLive, a picture from a prompt and a picture edited from 1 to 4 reference pictures
  (`qwen`, `qwen-edit`), with three model files to choose: Turbo INT8 (18 s a picture), Turbo Q6_K (about 20 s), the full
  model Q4_K_M at 25 steps (60 s); all peak near 11.5 GB. The edit made the hero's side-on ready pose with a bow from concept
  606. The GGUF loader was replaced by leejet's fork. Its licence is research and evaluation only (Q99, open).
- Evening: HyperFlow **Reference pictures to video** (`video-h3-ref`, ref2va Q4_K_S): pictures as references, not the first
  frame; concept 606 alone gave the boy side-on drawing the bow, 73 frames at 832 × 480 in about 90 s. HyperFlow's other
  entries load Q4_K_M. In the window: off-grid sizes corrected before a run with the shape kept, full paths in the log, a
  size note from recorded peak GPU memory, and **Delete result...** (to the Recycle Bin). HyperFlow spoke a given line in one
  test through ComfyUI (not in ComfyLive).
- The owner committed `106f95d` and `8cb2902` (the morning's video work). **The afternoon's and evening's work is not
  committed** (AIGamestyle by hand). Changed-only 0 of 278 selected; ComfyLive's `--video-test` (40 checks) and `--song-test` pass.
  **Owner:** try the reference mode; say whether a Sound option is wanted; answer Q98 and Q99; judge the videos and the Qwen pictures; choose the skeleton route or the picture-sequence
  route; try the window's picture boxes and Remove background checkbox (not seen on screen).

**ComfyLive: speech and sound effects; recipes; headless; ComfyUI kept running** (2026-11-15; [DAILY_2026-11-15.md](DAILY_2026-11-15.md)):
- Sound effects (Stable Audio Open 1.0): all 14 examples made, 2–5 s each. Speech (Qwen3-TTS, 10 languages, 9 voices or one
  described in words) runs on a second ComfyUI (`.venv-speech`, transformers 4.57.3, port 8189), because in the main venv it
  talked nonsense. Whisper heard the right words in English, Chinese and the described voice.
- Recipes (a JSON file per sound, 22 examples) open in the window or run with `ComfyLive.exe --make=`; headless `make`,
  `comfyui-stop`, `shutdown`. ComfyUI is never stopped by itself: Stop ComfyUI / `--comfy-stop`.
- Doc [engine/23](../../engine/23_SPEECH_AND_SOUND_EFFECTS.md) (+ zh_TW), with the Hugging Face licence, download and rename.
- The owner committed `e8bbe4b` and `2c0e43b` (the 11-14 work). **11-15 not committed** (AIGamestyle by hand). Changed-only
  12 of 278 pass (picked by the other work's game files). **Owner:** listen to the sounds and speeches (the Japanese line;
  the quiet forest and birds).

**A boss's introduction; five BGM tracks; ten critters; Settings > 3D battle; the landscape layout** (2026-11-14; [DAILY_2026-11-14.md](DAILY_2026-11-14.md)):
- A boss (`"intro": true`) opens its fight 0.3 s after the first frame is on screen. The camera goes low and close, it poses, and the
  `boss_intro` effect and sting play. A banner "頭目登場！" slides in with its name typed in, and everything waits 3.4 s
  (`battle.json` `feelFx` `"bossIntro"`).
- Music: `stage_walk` when walking, `battle_normal`, and `boss_mini` / `boss_stage` / `boss_final` by `enemies.json` `"bossTier"`
  (`battle.json` `"music"`). Made with ACE-Step, shrunk to 24 kHz: 1.6 MB in all.
- Ten critters, one on each of F01–F10. Settings > 3D battle: full / light / off; a slow device keeps 3D. The hero's HP at the
  bottom left, the cells at the bottom middle. Q81, Q82, Q94–Q97 and the 3D fighter view (postponed) are written in their documents.
- The owner committed `0d2a6fe` and `ceee669` (the 11-13 work). **11-14 not committed.** Last changed-only run: 16 of 278, all
  pass (4 new scenarios). All tests, the switched-off tests, Debug, the 2D battle, web and Android not run; the music not heard.
  **Owner:** listen to the five tracks and a boss introduction; check the boss tiers (the tutorial toad plays `boss_mini`).

**A monster's special attack as a moment; the hero knocked down; prompts over the hero; MP3 to OGG** (2026-11-13; [DAILY_2026-11-13.md](DAILY_2026-11-13.md)):
- When its danger cells light, a monster powers up for 3.5 s (the `power` clip, the camera close, `monster_power`, a rumble). It then charges
  until the hit (`charge`, `monster_charge`), and the hit goes off with `monster_unleash`, its roar and a shake. A hit on the hero knocks him
  down: `hurt_big`, and no attack for 1.6 s. All in `battle.json` `feelFx` `"specialAttack"`.
- The attack's prompts sit over the hero's head. `enemies.json` `"scale3d"` (the toad: 2). `tools\convert_mp3_to_ogg.cmd`, with a frequency
  choice and a list of files that did not get smaller.
- The owner committed the 11-12 work as `05e12a6`. **11-13 not committed.** Last changed-only run: 10 of 272, all pass (new:
  `scenario.battle_special_down`). All tests, the switched-off tests, Debug, the 2D battle, web and Android not run; the sounds not heard.
  **Owner:** play the tutorial fight with sound and judge the power-up, the roar and the knock-down (numbers in `"specialAttack"`).

**The 2D fighters as objects of the 3D scene; a clearer battle screen** (2026-11-12; [DAILY_2026-11-12.md](DAILY_2026-11-12.md)):
- The fighters' and the fires' own sprites are placed in metres and drawn in the 3D scene (`IRenderer::f_BeginWorld`,
  `GltfRenderer::f_DrawSprites`): lit by the moon, the fires and the hit flashes, hidden by what stands in front, nothing cut. A first
  try through card pictures cut the raised hand and bow, and was replaced.
- Each monster's next move, name, HP and "!" sit on its head; the attack prompts are in a band at the top (`Game::f_TouchArea`); the
  target's name glows; the HP bars are short.
- **Nothing committed.** Last changed-only run: 10 of 271, all pass (the 3D reference picture refreshed). All tests, the switched-off
  tests, the 2D battle, web and Android not run.
  **Owner:** play a battle and judge the light, the head blocks and the top band; say whether to tidy the bottom of a cells battle next.

**The battle on a 3D stage: B1 and B2 of doc 21; living light; the danger close-up; ComfyLive** (2026-11-11; [DAILY_2026-11-11.md](DAILY_2026-11-11.md)):
- Floors 1–10 fight in moonlit ruins (Poly Haven CC0, `battle.json` `"stages3d"`, `battle_stage.*`): the 2D fighters on their marks, a moving camera,
  braziers, clouds and hit flashes, a low close-up on a monster's special attack. Loaded in the background on entering the floor.
- Fixed from the owner's play: the old pixel fighters' flash, the hero cut at the canvas's edge, the slow opening and the slowdown in Debug,
  going on after a win (any key or click, anywhere).
- Committed by the owner since 11-06: doc 20's effects, the sound in OGG, the C++ program rule. ComfyLive is in `AIGamestyle`, not committed.
- The stage is one `.glb` per model and 1.2 MB in all (was 16.9 MB; the owner's budget is 3 MB); the 3D reference picture was refreshed.
- The web has the 3D stage too (single- and multithreaded builds checked in headless Chrome); Android still off.
- Committed: `e1bc06f` (by the owner) and the commit with this report (the web). Not published.
- Last changed-only run: 9 of 271, all pass. All tests and Android not run; the web checked by `web_smoke_test.mjs --battle` only.
  **Owner:** judge the 3D look (all in `battle.json` `"stages3d"`); then doc 21's B3, 3D particles.

**The first danger's moment; the tutorial's HP** (2026-11-06; [DAILY_2026-11-06.md](DAILY_2026-11-06.md), rows 9 and 10):
- The first lit cells of a fight: 2.2 s frozen, focus on the monster, `danger_intro` particles, then the cells and the tutorial box pop up (`battle.json` `cells.intro`).
- `thicketoad` HP: tutorial 300, normal 150. No HP lock in the tutorial.
- **Not committed since `7a002ad`.** Last changed-only run: 27 of 263, all pass; 130 selected tests are switched off. All tests, web and Android not run. Sword and staff not run; not played by hand.
  **Owner:** play it with all three weapons (New Game): are 300 HP and 2.2 s right, and is the first red-cell attack the right moment? The trial-fight verdict, the two tutorial questions and Q73–Q81 are still open.

**The new game's tutorial with 苔蛙** (2026-11-06; [DAILY_2026-11-06.md](DAILY_2026-11-06.md), row 8):
- The weapon master's trial fight: attack, move out of the red, guard on the "!", finish. In data: `battle.json` `tutorial`.
- **Committed in `7a002ad`** (by the owner). Changed-only run then: 25 of 261, all pass; 128 selected tests were switched off. All tests, web and Android not run. Run by script with the bow only.

**The battle takes the shape of the owner's pictures; a plan in three parts; a trial of moving in battle** (2026-11-06; [DAILY_2026-11-06.md](DAILY_2026-11-06.md)):
- The layout (`battle.rcss`), an animated forest (`battle.json` `backdrops`), three painted monsters (`monster_moss.anim`), a hint star on the map for a monster with company.
- docs/gameplay/19: 1. a fun battle, 2. tower events bound to the story, 3. the main screen and growth. Decisions now use Question, Default, Yours, Answer.
- The trial (19 B2): six cells, attack shapes, `battle_cells.h`; only `thicketoad` turns it on.
- **Committed in `64a247e`** (by the owner). Changed-only run then: 23 of 259, all pass; 166 selected tests were switched off. All tests, web and Android not run.
  **Owner:** play the trial fight (battle editor: only `thicketoad`) and say if it is fun: that decides B3, the staff. Fill Answer: Q73–Q81.

**Gameplay: doc 17's W1, W2 and W3; combo and end animations; weapon levels from EXP** (2026-11-05; [DAILY_2026-11-05.md](DAILY_2026-11-05.md)):
- W1 the fixes, W2 play types and swipe tiers, W3 free-mode ultimates; details in docs/gameplay/17 §19.
- Combo levels (`comboTiers`), end clips (`win_big`, `win`, `win_par`, `lose`), monsters ×2, the bow lowered (2 arrows for a slime).
- Weapon EXP: `weaponExp` on monsters, `levelExp` 5 doubling, 10 levels; no limit in code on points; a Levels table on the battle editor's Weapon tab.
- Rules added: silence in the background; no commit or branch until the owner asks.
- **Nothing committed.** Last changed-only run: 17 of 253, all pass; 130 selected tests are switched off. All tests, web and Android not run.
  **Owner:** play it, look at `Build/art_out/combo/`, try **Save weapons**, fill My Answer. Next from doc 17: W4.

**A real-time ocean, on the desktop, the web and the title; a version number; the open decisions in one list** (2026-11-04; [DAILY_2026-11-04.md](DAILY_2026-11-04.md)):
- `ocean_viewer` (docs/engine/21): FFT waves, foam, Preetham sky, sliders, four quality levels; a web build (`tools\build_ocean_web.cmd`).
  Committed `efe0074`.
- The ocean in the engine; the title's background in turns (`background`: even the ocean, odd the glTF model; `localStorage` on the
  web); the version number (`assets/data/version.json`, `tools\bump_version.ps1`, docs/project/07 §3b). Committed `bbed8e9`; published, the site is at `v2`.
- **The glTF title on a tablet, confirmed by the owner on a Xiaomi Pad 6S Pro. Not committed:** the city's shader used 521 vertex uniform
  vectors, over the 256 of OpenGL ES 3.0; joints are now 48 on ES (docs/engine/08 §3). The web test fails any program over those limits;
  `index.html?gldebug` shows failures on the device.
- Open decisions: docs/project/13, with a My Answer column; the owner's idea list checked against docs 14, 16 and 17 (14 §6).
- Last changed-only run: 4 of 239, all pass. **Owner:** commit the 7 files and `version.json` (stage by name); fill My Answer (new: Q59–Q69).
  All tests and Android not run.

**The battle hero made like Spine; the C++ naming rule everywhere; no leaks** (2026-11-02; [DAILY_2026-11-02.md](DAILY_2026-11-02.md)):
- The hero's art: painted key poses (B) and 3D (C) tried and rejected by the owner; **Spine-style 2D** kept
  (`tools/art/make_hero_rig2d.py`, docs/engine/20 §5): bow, sword and staff in battle, the sword and staff as parts
  held in the painted fist. **Not committed** (19 files).
- `FighterView` (doc 18): 2D or 3D per fighter in the data (3D view not built). Captures record in a hidden window.
- The C++ naming rule (doc 12) applied to all 417 files (committed `989e868`); Release and Debug build. Leak check: 70
  scenarios on Debug, no leaks.
- Last changed-only run: 0 of 233 selected (switched off). **Owner:** look at the GIFs (`Build/art_out/hero_*/gif/`);
  commit; `test.cmd all` before it if wanted; web/Android not built since the rename. Next on the list: the monsters of
  floors 1–10 (Q58), doc 17 W1–W10.

**Skills and plays from reusable blocks; toms_editor removed; test switches; the design map** (2026-10-31, later; not
committed; [DAILY_2026-10-31.md](DAILY_2026-10-31.md) "Later on 2026-10-31"):
- Doc 16 written and built (S1–S7): cue track, gestures, special moves as data (`data/special_moves.json`), the sword /
  bow / staff plays reworked, monster rhythms, the "warn" guard (default), special guards, Star Seal / Tiger Wind / Falcon
  Rain, the training ground. Q39–Q46 unanswered (proposals used).
- toms_editor and the mpdi converter test removed; Visual Studio's run list trimmed; test switches apply to every
  `test.cmd` run, the switch window shows counts and "All off".
- Plays random every battle, on screen with three monsters. The design map (docs/engine/19 + design_map.html):
  extendable for content; a screen state machine and handler tables suggested.
- Last changed-only run: 0 of 233 selected (the owner switched the tests off). **Owner:** commit; try the plays; decide on
  the design-map cleanups.

**The battle revamp, R1–R5, built into the game** (2026-10-31; design + prototype committed `e07043a`, the game work
not committed; [DAILY_2026-10-31.md](DAILY_2026-10-31.md), [../../gameplay/15_BATTLE_REVAMP.md](../../gameplay/15_BATTLE_REVAMP.md) §10):
- R1 feel (hit stop, shake, tier sounds and words, slow last hit, "Reduce shaking and flashes"); R2 the result screen
  (grade S/A/B/C, the weapon's progress and next level); R3 one timed GUARD button, the attack panel only a status;
  R4 BREAK! banner, perfect chain, the ultimate (×2, ×4 in a break).
- R5 each weapon's own touch play (`touch_play.h`): bow slingshot, sword slices, staff circles; named moves per result.
- Q34–Q38 unanswered: the doc's proposals used. Scenarios keep the track unless `"play"`; scenario `"clicks"`.
- Changed-only 20 of 227 pass; 41 of 42 switched-off battle tests pass by name (`smoke.battle`: no reference).
  **Owner:** try the plays; Q34–Q38 if a default is wrong; commit; no keyboard way to play the touch plays yet.

**Node effects; the brawler showcase; clip export; faster clip drawing** (2026-10-30; not committed;
[DAILY_2026-10-30.md](DAILY_2026-10-30.md), [../../engine/18_NODE_EFFECTS.md](../../engine/18_NODE_EFFECTS.md)):
- `.anim` version 4: a node's `fx` draws its subtree into a picture of its own and through `fs_layer.sc` (motion blur,
  HDR glow, flash, outline; nested; keyed); `trail` afterimages. `IRenderer::beginLayer / endLayer`; linear atlases.
- The brawler: ComfyUI (OpenPose-controlled) art cut into 11 parts, skinned arms and legs, 23 clips with IK
  (`make_brawler_art.py`, `make_brawler_anim.py`); the anim editor's Effect box, Fx / Trail keys, View > Held Clip,
  `--render`. The verdict: enough without Spine for painted 2D fighters; it lacks editor IK, pose tools, order keys.
- File > Export Clips as Animation (GIF / APNG / PNG frames, `--export`); Bone / Lattice modes fast again.
- Batching, skin caches (shared per clip), layers sized to their content: 64 idle brawlers 705 → 129 draw calls;
  100 characters fit 60 fps except `run`. Further options kept in 18 §4.1.
- Changed-only 30 of 220 pass. **Owner:** commit; ComfyUI still running; the `smoke.anim` / `smoke.battle` references.

**The glTF viewer on the web; `KHR_materials_specular`; environment lighting** (2026-10-28; not committed;
[DAILY_2026-10-28.md](DAILY_2026-10-28.md), [../../engine/08_GLTF.md](../../engine/08_GLTF.md) §4, §8):
- `tools\build_gltf_web.cmd` + `serve_web.cmd gltf`: the viewer in the browser (WebGL2, single-threaded, the test
  models, URL options, open / drop files). Colours fixed (no sRGB back buffer on WebGL); no MSAA there;
  `toms_physics` `-fno-rtti` off MSVC. emsdk looked for at `D:\Work\emsdk` first; no popup with `TOMS_NO_POPUPS`.
- `KHR_materials_specular` + `KHR_materials_ior` in the loader and `fs_mesh.sc`.
- Image-based lighting: `assets/media/env/artist_workshop_1k.hdr` (CC0, key `env.default`), `gltf_environment.*`
  (CPU prefilter), `setEnvironment`, the sky shaders, the viewer's Environment section; on by default in the viewer,
  unused by the game. `SpecularTest` now matches its Khronos reference.
- Changed-only 23 of 212 pass; `unit.gltf_model_test` by name passes; checked on every backend and WebGL.
  **Owner:** commit; keep the HDRI out of the APK / package?; the glTF screenshot references (with the environment?).

**The battle editor built (steps 1–3); monsters keep charging during a combo; the UI editor's glow; the glTF
viewer's lights** (2026-10-25 late / 10-26; committed `be97906`; [DAILY_2026-10-26.md](DAILY_2026-10-26.md),
[../../gameplay/13_BATTLE_EDITOR.md](../../gameplay/13_BATTLE_EDITOR.md) §9):
- Battle: looks (`looks.json`), monster events, moves with intents (`moves.json`), parry / spell / guard breaks, the
  break gauge, results by points matched, the cooldown / stamina pace; monsters keep charging during a combo
  (`combo_holds_monsters`).
- `battle_editor.exe`: monsters (+ Battle), ▶ Battle, the tabs (Monster, Weapon, Player with the growth calculator,
  Events, Log), test setups; edits change the running battle; auto restart.
- UI editor: *In this preview* files, the glow under the text cursor, named previews (each player-menu tab).
- glTF viewer: light shapes, a hint per light, a spot light's aim, rotating lights. RmlUi list warnings fixed.
- Changed-only 14 of 211 pass; 32 switched-off scenarios, the font check and the glTF unit tests by name pass.
  **Owner:** commit; the four DLC decisions; the attack pause during a combo; step 4 (the art).

**The battle editor design; one to three monsters; the battle log** (2026-10-25; committed `a187299`;
[DAILY_2026-10-25.md](DAILY_2026-10-25.md) rows 10–13, [../../gameplay/13_BATTLE_EDITOR.md](../../gameplay/13_BATTLE_EDITOR.md)):
- Design: its own `battle_editor.exe`; intent, answers and break first; a switchable pace (cooldown / stamina); two
  offline HTML pages (`docs/gameplay/battle_editor/`).
- Built: 1–3 monsters per battle with targeting (tap, ←/→), `enemies.json` `"party"`, the layouts for one, two and
  three; the event log (`--battle-log`).
- Changed-only 12 of 199 pass; the 19 battle / arena / trial scenarios by name pass (one monster pixel-identical).
  Then: the status map and the monsters' HP events (13 §7 step 1, second half): done 10-25 late, see above.

**Landscape and portrait, live; the attack track's timing help; Android on the emulator** (2026-10-25; rows 2–9 committed
`e4c9b7d`; [DAILY_2026-10-25.md](DAILY_2026-10-25.md), [../../gameplay/12_UI_LAYOUT.md](../../gameplay/12_UI_LAYOUT.md)):
- Timing help (`4951cbd`): `hitWindowMs` 140 / `lateMs` 80, a "tap now" sound, particle and highlight; a sprite layer
  over the UI.
- The canvas follows the screen (`canvas.h`, `GameSession::fitCanvas`), switching live; the map shows more tiles, not
  bigger ones; battle, HUD, notices and the player menu have portrait layouts; dialogue text wraps (`word-break`).
- Android: the link error fixed; runs and rotates on the emulator; colours fixed (gamma space, `color_space.h`).
- Web: the rotate hint removed (not rebuilt).
- Changed-only 15 of 196 pass; 34 switched-off scenarios and `camera_test` by name pass.
  **Owner:** review the layouts; the other 8 screens; "build web" to try it in a browser.

**Battle particles, files by key, attribute points, the docs in three folders, the floor on render objects**
(2026-10-24; not committed; [DAILY_2026-10-24.md](DAILY_2026-10-24.md)):
- Battle: `media/fx/battle.particle` (22 effects), picked per weapon and level in `weapon_play.json` `"fx"`.
- Docs: `docs/gameplay/`, `docs/engine/`, `docs/project/`, renumbered from 01; [../../README.md](../../README.md) is the
  index with the old → new numbers.
- Files by key: `resources.json` (50 keys, 5 patterns), the generated `res_keys.h`, `unit.res_keys_test`
  ([../../engine/12_RESOURCE_MANAGER.md](../../engine/12_RESOURCE_MANAGER.md) §4.3b).
- Attribute points by level (Lv 99 cap); the Status tab's + / − draft, Confirm saves.
- Battle data design [../../gameplay/11_BATTLE_DATA.md](../../gameplay/11_BATTLE_DATA.md); docs/engine/12 §6 rewritten
  as a status list.
- The floor's looks are render objects (`RenderLook`); 9 scenes pixel-identical to the build before.
- Changed-only 18 of 195 pass; 7 switched-off tests by name pass.
  **Owner:** commit (one or five commits); decide `perLevel` with the points, the formula form, and the next step
  (battle events + status map, or floor batching).

**Weight painting, a skinning tutorial with its own files, the web version published** (2026-10-23; not committed;
[DAILY_2026-10-23.md](DAILY_2026-10-23.md), [../../engine/17_SKINNING_TUTORIAL.md](../../engine/17_SKINNING_TUTORIAL.md)):
- Mesh step 5 part 3: the anim editor's Weights mode (P), a heat map and a brush (add / subtract / smooth), Reset to
  Automatic Weights; `tools/anim/core/anim_weights.*`, test `anim.weights`.
- The tutorial (EN + zh_TW), `docs/examples/tutorial/golem_start.anim` / `golem_done.anim`, and Help > Skinning
  Tutorial (F1) / Open Tutorial Start File / Open Tutorial Finished File.
- `Editor/bin` refreshed (stage_event_editor added); web `5ec6566` live on GitHub Pages; `5ec6566` pushed.
- Changed-only 18 of 187 pass; `anim.editor_selftest`, `studio.i18n_complete` by name pass.
  **Owner:** commit (Editor/bin ~116 MB LFS); push AIGamestyle from an account with access; decide the old web saves
  without a weapon and the attack track's RmlUi warnings.

**Gameplay phases 1-6, the bow as the starting weapon, the web build fixed** (2026-10-22 evening;
[DAILY_2026-10-22.md](DAILY_2026-10-22.md) rows 21-28, [../../gameplay/07_GAMEPLAY_PLAN.md](../../gameplay/07_GAMEPLAY_PLAN.md) §13-16):
- Battle v3: the point play (charge, marker, points from the weapon level), weapon levels in `weapon_play.json`.
- Sword and staff (clips by status, generated clips and icons); the start story (try weapons with the weapon master).
- Reward events (`minigames.json`) and crystals; on stage 1 the peddler (gold) and the shrine (crystals, Chinese only).
- The bow is the starting weapon; Jolt builds for the web again; mesh weight painting waits for the owner.
- Changed-only 32 of 184 pass; battle / arena / trial / mini-game scenarios pass by name; 3 references refreshed.
  **Owner:** play the new start; tune the numbers. **Next:** the sword's and staff's own plays (§5.2, §5.3).

**Deform lattice, meshes owned by the anim tools, motion recipes** (2026-10-22 evening; not committed;
[DAILY_2026-10-22.md](DAILY_2026-10-22.md) rows 13–20, [../../engine/16_MESH_ANIMATION.md](../../engine/16_MESH_ANIMATION.md)):
- Mesh animation step 4 (deform lattice: `lattice` + `deform` keys, Lattice mode L, Properties Lattice, Deform column).
- Meshes: one binary file per atlas (`game.mesh.json` + `.bin`, version first), written only by the anim tools (editor on
  save, `anim_editor --headless meshes`); nodes pick a `meshGrid`; the atlas tool never touches them. Trimmed game atlas
  kept (trim on in `art_raw/atlas/game.atlasproj`).
- Step 5 parts 1 and 2: `tools/refresh_meshes.py` after any atlas rebuild / restyle (styles get their own mesh files);
  motion recipes (breathe, sway, squash, jelly; bone sway, nod, swing) in Key > Motion Recipe and
  `--headless recipe`; a skinned sprite without a mesh is an error of the check.
- Editors show a redrawn frame at once (a clicked key row no longer shows the previous time).
- Changed-only 23 of 170 pass; `anim.editor_selftest`, `studio.i18n_complete`, `atlas.assets_up_to_date` by name pass.
  **Owner:** commit (75 paths); rebuild the debug build. **Next: step 5 part 3, weight view and painting** (remind).

**Mesh animation replaces Spine; the bow in battle; editor fixes** (2026-10-21 / 22; committed `aeae0d0`; [DAILY_2026-10-22.md](DAILY_2026-10-22.md), [../../engine/16_MESH_ANIMATION.md](../../engine/16_MESH_ANIMATION.md)):
- Mesh animation steps 1-3: `drawMesh`, sprite meshes from alpha (`atlaspack meshes`, text or `.bin`), skinning (`.anim` v3).
- Anim editor: Show Skin, Object / Bones modes, mesh grid, copy / paste nodes, pause on edit, wheel only on a focused field.
- The bow: `weapon_bow.anim` and the character-only `archer_bow.anim`, bound in code (`CharacterRig`); any character fits
  (`fitCharacter`). In battle the bow follows the status (charge / attack / miss / idle); scenarios `battle_bow*`.
- Double-click `.cmd` fixed (Windows Terminal hung; Console Host is the default); `test_switches.cmd` never silent.
- Changed-only 16 of 163 pass; switched-off tests run by name pass. **Owner:** commit (87 files); rebuild the debug
  build; check `test_switches.json` (scenarios switched off 10-22 14:52); restore `tests/golden`, `tests/mpdi`,
  `tests/font` or switch those tests off. Next: lattice (step 4), weight painting, held-clip preview in the editor.

**Test scenarios, phase 0, cards, multi-event stair locks, leak check** (2026-10-20 / 21; [DAILY_2026-10-21.md](DAILY_2026-10-21.md)):
- Every scene can start alone from setting files (`tests/scenarios/`, 32 scenario tests; double-click in `toms_editor`).
- Gameplay phase 0 (safe timers, tweens, timed hits, `weapon_play.json`, attack pause, damage numbers, the weapon test arena), the card collection, W38 done.
- Windows Debug leak check in `toms_game` and `toms_editor`: both report no leaks; 3 real leaks and an editor crash fixed.
- **Owner:** describe the designer / artist workflow (Q26); Q22-Q25 (downloads) later; commit (about 90 files).

**Body swap stopped, reskins fixed, a gameplay plan waiting for decisions** (2026-10-19;
[DAILY_2026-10-19.md](DAILY_2026-10-19.md), [../../gameplay/07_GAMEPLAY_PLAN.md](../../gameplay/07_GAMEPLAY_PLAN.md)):
- Premultiplied Spine pages fixed in every reskin tool (no ghost skirt or glowing edges); Zeus and Christmas repaired.
- Woman → man swap stopped: a different body shape needs a Spine tool (AIGamestyle guide §11).
- Floors redesigned per chapter; raw art in `art_raw/`; logic graph in the native event editor; TortoiseGit SSH fix.
- **Owner:** every open question answered (Q3, Q5, Q8 on 2026-10-21; Q16–Q21 on 2026-10-20 / 21); restore or switch off the tests that need `tests/golden`,
  `tests/mpdi`, `tests/font`; commit `docs/gameplay/07`.

**AI restyles of 10085, 230 AI sprites, save-system guards, stable object ids** (2026-10-18; not committed in TOMS;
[DAILY_2026-10-18.md](DAILY_2026-10-18.md), [../../gameplay/05_SAVE_SYSTEM.md](../../gameplay/05_SAVE_SYSTEM.md),
[AIGamestyle/Doc/Reskin_Game_Art.md](../../../AIGamestyle/Doc/Reskin_Game_Art.md)):
- 10085 as Christmas and Zeus (drop-in, edges repaired); the reskin guide and a new-PC setup guide in AIGamestyle.
- 230 TOMS sprites made and reviewed; the game can draw any atlas sprite, gate door pictures, floor themes, a player
  look. **Not added to the game data yet** (`add_toms_types.py`, atlas, font; the flame door needs a recolour).
- Saves: flush on quit / background / page hide, fsync, `.bak` backup and fallback, "Damaged" slots, newer-version
  saves read-only, migration steps; floor objects saved by stable uid (all 71 stage files).
- Changed-only run: 70 of 112, all pass. **First:** `tools\test.cmd all` with the web build, then commit TOMS and the
  rest of AIGamestyle.
- **Owner:** go-ahead to add the sprites to the game.

**Resource manager, objects by class, the stage editor's palette and layout** (2026-10-17; not committed;
[DAILY_2026-10-17.md](DAILY_2026-10-17.md), [../../engine/12_RESOURCE_MANAGER.md](../../engine/12_RESOURCE_MANAGER.md)):
- The engine: a resource cache by path with a manifest (`assets/media/resources.json`), shared atlases, a memory budget,
  hot reload, a missing-file message; render objects made from JSON by `"type"`; UTF-8 paths on Windows.
- The game: a class per thing on a floor (`map_objects.h`), drawn by status; the map part of `Game::draw` is ~20 lines.
  Every game screenshot unchanged.
- The stage / event editor: one dockable window; the freezes fixed (floor switch 1.1–1.5 s → 0.15 s in Debug);
  palette click opens the details; + on every group, new doors with their keys, your own categories, Chinese ids;
  a key's tint shown; View → Default layout.
- Changed-only run: 75 of 112, all pass. **First:** `tools\test.cmd all` with the web build (four new `toms_core`
  files, `vfs.h`), then commit; refresh `Editor/bin`.
- **Owner:** next is batching (§4.11) or stage / event data on the resource manager?

**The stage and event editors as a Windows app, native** (2026-10-16 evening; committed `149856a`;
[DAILY_2026-10-16.md](DAILY_2026-10-16.md) rows 11–16, [../../gameplay/02_STAGE_EDITOR.md](../../gameplay/02_STAGE_EDITOR.md) section 6):
- `stage_event_editor.exe`: both editors on the game's stack (Qt / C++ / bgfx), tabs or separate windows; the stage map
  drawn by the game renderer (animations play); the event editor with the tree, inspector, condition rows, Problems,
  Floor map, Variables, Kinds, NPCs with the talk preview, Dialogues. Checked against the HTML editors.
- **Next:** refresh `Editor/bin` (`tools\package_editors.cmd`; it adds the app); `tools\test.cmd all` with the web
  build; then the event editor's drawn views (diagram, values map, node graph) and ▶ Play from here.

**Editor release folder; NPCs and their events; NPC / dialogue editors; fonts** (2026-10-16; committed `090736d`,
`4067852`; [DAILY_2026-10-16.md](DAILY_2026-10-16.md), [WORKING_LOG.md](WORKING_LOG.md)):
- NPCs and their events ([../../gameplay/event_editor/08_NPC_DIALOGUE.md](../../gameplay/event_editor/08_NPC_DIALOGUE.md)): NPC files, chat lines,
  topic menu, choices with results, after-dialogues, repeatable and `varChanged` events, one action list
  (`story_actions.h`); the village elder's seven events on F02 as the example.
- Event editor: NPCs tab with a talk preview, Dialogues tab (cards), condition rows everywhere, *Talked to on*; stage
  editor: an NPC's panel.
- Fonts: the subset rebuilt (30 missing characters), `data.ui_font_covers_text`, a system fallback font (Windows,
  Android; Android not seen running).
- Changed-only run: 69 of 107 tests, all pass. Committed, with the reference images. `tools\test.cmd all` with the web
  build is still to run (`toms_core` has two new files).
- **Owner:** read the elder's drafted text; names and topics for the other five NPCs when wanted.

**Font tool, editor languages, the bell event chain with key gates, glTF lights / cameras / Unicode paths**
(2026-10-14, later; not committed; [DAILY_2026-10-14.md](DAILY_2026-10-14.md) rows 12–20, [WORKING_LOG.md](WORKING_LOG.md)):
- Font tool (`fontpack`, `font_editor`; [../../engine/09_FONT_TOOL.md](../../engine/09_FONT_TOOL.md)): picture fonts from one picture per
  character; `FontText` in `toms_core` for the game (no screen uses it yet).
- Every Qt editor switches English / 中文 from its menu bar ([../../engine/11_EDITOR_LANGUAGE.md](../../engine/11_EDITOR_LANGUAGE.md)).
- "The Silent Bell": six chapter-1 events across F02–F06, a key gate (`gate:<item>`) and its room on F04, event
  `actions` in the game, finished event tiles no longer come back ([../../gameplay/event_editor/07_KEY_GATES.md](../../gameplay/event_editor/07_KEY_GATES.md)).
- glTF viewer: the file's lights light the scene (ambient 0.1), camera buttons, Unicode file names.
- Atlas: extrude ring dimmed in the page view; extrude defaults to 1.
- Changed-only run: 96 of 101 tests, all pass. **First:** `tools\test.cmd all` (with the web build) and commit,
  including the untracked reference images (now also `bell_gate`, `gltf_lights`, `gltf_camera_side`).
- **Owner decisions:** keep finished events gone from their floor (caches no longer pay out on every visit)? The bell
  chain's choices (key used up, F06 as the top, an event in the room, the reward, draft text).

**Editors: MPDI import, plist import, x, y, z anim data, the edit freeze fixed** (2026-10-14, not committed;
[DAILY_2026-10-14.md](DAILY_2026-10-14.md), [WORKING_LOG.md](WORKING_LOG.md)):
- Atlas tool: imports Cocos / TexturePacker `.plist`. Anim editor: Convert → MPDI Folder to .anim, covering the old
  engine's `.mpdi` and `.pi` (47 of 48 old files convert).
- Anim data: position, rotation and scale are x, y, z (file version 2; version 1 still loads). The rotation order is
  the old engine's (Rx · Ry · Rz). Drawing is still 2D through an orthographic flatten.
- The anim editor's stall on large files is fixed: undo compared JSON dumps of the whole file on every edit.
- Mouse position readout on the editor canvases; double-click plays a clip; Show Grid removed.
- New ctests: `anim.mpdi_convert`, `anim.editor_selftest` (now offscreen, with Qt's offscreen plugin copied),
  `studio.canvas_coordinates`. Changed-only run: 44 of 93 tests, all pass.
- **First:** commit the 9 untracked reference images in `tests/golden/`. Their tests are already committed, so a fresh
  clone fails them.
- **Next import:** `.prt` / `.prtg` particles (a Convert menu in the particle editor).

**glTF physics: KHR_physics_rigid_bodies on Jolt** (2026-10-12, committed 2026-10-14 in `83b1461`; [../../engine/08_GLTF.md](../../engine/08_GLTF.md) §7):
- `Model::physics` reads `KHR_implicit_shapes` + `KHR_physics_rigid_bodies`: shapes, materials, filters, joints, and
  motion / collider / trigger / joint on nodes. `gltf::PhysicsWorld` (Jolt Physics 5.6, MIT, deterministic)
  simulates them and writes the bodies back into the `Pose`. Compounds, kinematic and animated bodies, triggers with
  events, combine rules, filters and joints (limits, drives) are all supported; the approximations are listed in §7.2.
- `gltf_viewer`: simulates on open, with a Physics panel and collider boxes. The extension author's 7 sample files
  load and simulate.
- Tests: `unit.gltf_physics_test` (35 checks), `smoke.gltf_physics`. Changed-only run: 85 of 90 tests, all pass.
- `falling_cube.glb` (old engine) is not a physics file: it is 50 baked soft-body frames as separate meshes.
- Not yet: the game, web and Android builds (W36); no TOMS content uses physics.

**The owner's answers built: Q6, Q10 (a), English, locked stairs, the event index, the image-map design**
(2026-10-12, not committed; [6_PROGRESS_REPORT.md](6_PROGRESS_REPORT.md) §22):
- **Q6, then the generator removed.** First built: the floor generator, restored, asked before replacing hand-edited
  floors. Then the owner chose to edit floors only in the web stage editor, so the generator and its guard were removed
  again (they stay in git history). Nothing rewrites the floors any more ([../../gameplay/02_STAGE_EDITOR.md](../../gameplay/02_STAGE_EDITOR.md) §3).
- **Q10 (a), every `_v2`…`_v5` id is its own event:** 92 new events (the chapter 4–10 pools `pool_act04`…`pool_act10`,
  28 more in `pool_common`) with their own English title, description and text. No floor names an undefined id any
  more (W22 closed).
- **English is the default language.** Settings v2 moves an old saved Chinese setting to English; every text still goes
  through its key. The 197 "English" strings that were Chinese copies are English now. All screenshots refreshed.
- **Q7, locked stairs** ([../../gameplay/event_editor/05_FLOOR_LINKS.md](../../gameplay/event_editor/05_FLOOR_LINKS.md) §3.2, §5):
  - the game reads a floor's `stairs` list;
  - a locked stair is drawn with a padlock and says which event opens it;
  - finishing the event pops up *"Stairs unlocked — The stairs on floor 3 that lead to floor 4 are now open."*;
  - a **"Go to the stairs on floor 3"** event starts, and finishes when the player takes those stairs;
  - the unlocking event's description names the stairs.

  No shipped floor has a lock yet: the tests lock F01 with `--stair-lock=`.
- **Q10, the per-floor event index:** `assets/data/events/floor_index.json`. For each floor it lists the events (kind,
  title, tiles), the beats and the stair locks, plus event → floors. The HTML editors rebuild it when they open the
  project folder and after every Save (`tools/web_editors/floor_index.js`); no Python step.
- **Q9, the design for stage maps as images** (one integer id per pixel, a shared id table): [../../gameplay/04_IMAGE_STAGES.md](../../gameplay/04_IMAGE_STAGES.md),
  with three questions for the owner (§6).
- **Fixed on the way:** a new game now starts on F01's `@`, not on its stair. The ● / ◆ row icons of the event log were
  missing from the UI font.
- **Tests:** desktop 83 / 83 (unit 42 / 42 with the new `stair_links_test` and `floor_index_test`; smoke + glTF all
  pass, 2 new: `stairs_locked`, `stairs_unlock`). The event editor's Play demo passes 29 / 29 on its frozen tutorial data.

**Crowds: instanced skinning from an animation texture** (2026-10-12, not committed; [../../engine/08_GLTF.md](../../engine/08_GLTF.md) §6,
[6_PROGRESS_REPORT.md](6_PROGRESS_REPORT.md) §21):
- Many copies of an animated glTF model in one draw call per primitive; each copy has its own clip and time, and can
  **cross-fade or hold a blend of two clips**. The animation is baked once into a texture all copies share, as joint
  rotation (quaternion) + translation, so blends keep limb lengths. No CPU posing per copy.
- `gltf::AnimTexture` / `gltf::Crowd` (bake, save / load with a stale check, play / crossFade / setBlend),
  `GltfRenderer::uploadAnimTexture` / `drawCrowd`, shader `vs_mesh_animtex.sc`, viewer `gltf_viewer --crowd=<n>`.
- Checked: one copy is pixel-identical to the normal `Pose` path; D3D11 / D3D12 / Vulkan / OpenGL agree; the web build
  compiles it. Tests: unit 40 / 40 (new `gltf_anim_texture_test`), glTF screenshots 21 / 21 (4 new).
- Replaces the idea of the old engine's `cAnimTexture` (its problems are listed in 18 §6). Not used by the game yet
  (the game is 2D; the title scene has no characters).

**The player menu is built: P1, P2, P3 and Save / Load** (2026-10-10, not committed;
[../../gameplay/03_PLAYER_MENU.md](../../gameplay/03_PLAYER_MENU.md) §9–12, [6_PROGRESS_REPORT.md](6_PROGRESS_REPORT.md) §16–20):
- **One button while walking, ≡** (or Esc), with a dot when something is new. The HUD's store button, its clickable item
  line and the web page's fullscreen and 背包 buttons are gone.
- **Five tabs:**
  - **Status:** level, HP / EXP bars, ATK / DEF with bonuses, and the attributes STR, DEX, AGI, VIT, INT, LUK with what
    each point does;
  - **Equipment:** change weapon and armor, with a comparison;
  - **Items:** owned items as a 3-per-row grid; Use / Equip / Drop; keys and important items cannot be dropped;
  - **Events:** chapters, missions and story events, Unfinished / All, title, description, connected events;
  - **System:** Store, Skills, Forge, Village, **Save / Load**, Settings, Fullscreen, Back to title.
- **Save / Load:** a slot screen; every save and every load asks first (Cancel preselected for overwrite and load).
- **The attributes act:** STR ATK, DEX attack hit zone, AGI bar wait, VIT max HP, INT skill power, LUK battle gold, per
  point above 5, so Lv 1 plays as before. Optional hand-placed points (`levelUp.freePoints`).
- **Data:** one all-item file `items.json` (`equipment.json` merged in), new `stats.json`, titles and descriptions for
  chapters, missions and the 34 pool events; the game records every event as started / finished.
- **Tests:** 39 / 39 unit (new `player_menu_test`), 57 / 62 screenshot (the 5 failing are W16, W23, as before), five new
  `smoke.player_*` scenes; web build checked in headless Chrome (menu, Fullscreen, Save / Load).

**Owner, next (game):**
- **Try the player menu** (≡ or Esc while walking) and say what to change.
- **Play a few floors** (the key and door fixes too) and **tune** `assets/data/battle.json` and `assets/data/stats.json`:
  the attribute effect sizes are first guesses (W28).
- **Read the drafted event titles and descriptions** in the event editor and rewrite what does not fit (W29).
- **Commit** the 2026-10-08 and 2026-10-10 work.
- **W16 and W23 are closed** (2026-10-12): every desktop test passes (79 / 79).
- Later: upgrading gear (W26), the phone layout of the menu (W27), the rest of the event runtime
  ([../../gameplay/event_editor/06_EVENT_LOGIC.md](../../gameplay/event_editor/06_EVENT_LOGIC.md) §6: variables, talk triggers, the dispatcher).

**The game, 2026-10-08** ([6_PROGRESS_REPORT.md](6_PROGRESS_REPORT.md) §12–15):
- **Monsters animate on the map:** an idle per enemy, sillier with level
  (`assets/media/anim/monster_idle.anim`, editable in anim_editor).
- **Battle settings file** `assets/data/battle.json`: the bars' slow start, top speed and wait after
  a tap.
- **Fixed:**
  - keys on the generated floors were invisible and could not be picked up, so doors could be dead ends;
  - items were drawn as floor;
  - doors now open once, with an animation, and stay open.

**The event and stage editors work in HTML** (2026-10-05 → 10-08, [6_PROGRESS_REPORT.md](6_PROGRESS_REPORT.md)):
- **One folder:** [tools/web_editors/](../../../tools/web_editors/index.html). Run `serve.cmd`, then switch
  editors with **⇄**.
- **Event editor:**
  - events, floor links with locked stairs, event logic, a node graph, a values map;
  - event **kinds** (new `assets/data/events/kinds.json`);
  - a 29-step tutorial with Play demo.
- **Stage editor:** paints the floors, places events, and has a story check and safe auto-place.
- **Saving:** both editors save straight into `assets/data` with *Open project folder*, with backups.
  The stage editor can also download many floors as one zip.
- **Names:** ids, variables, kinds and floors can be named in Traditional Chinese.
- **Docs:** Traditional Chinese versions in each area's `zh_TW/` folder ([gameplay](../../gameplay/zh_TW/), [engine](../../engine/zh_TW/), [project](../zh_TW/)).

**Owner, next:**
- **Confirm the event editor** by trying it on `http://localhost:8000/tools/web_editors/index.html#event`.
  Confirming starts the Qt/C++ version on the game renderer ([../../gameplay/02_STAGE_EDITOR.md](../../gameplay/02_STAGE_EDITOR.md) §6).
- **Answer Q6–Q10** below (generated floors, stair locks, rebirth, the `@` start, event lists).

**3D is in the engine** (2026-10-05, [5_PROGRESS_REPORT.md](5_PROGRESS_REPORT.md), [../../engine/08_GLTF.md](../../engine/08_GLTF.md)):
- **glTF 2.0:** skins, morph targets, instancing, PBR, glTF cameras and lights, and shadow maps for
  directional, point and spot lights.
- **Viewer:** `gltf_viewer`, plus 17 screenshot tests.
- **In the game:** the title screen plays `VirtualCity.glb` behind its menu.

**Owner, first:**
- **Publish:** run `publish_web.bat nobuild` and answer **y** (W18). The web package is built and
  tested; only the push needs your GitHub sign-in.
- **Still due:** the **legacy import bridge** (`.prt`/`.prtg` → `.particle`, `.pi`/`.mpdi` →
  atlas/`.anim`).

**The content tools are in** (2026-10-03, [4_PROGRESS_REPORT.md](4_PROGRESS_REPORT.md)):
- **Three editors:** `atlas_editor`, `anim_editor` and `particle_editor`. All three preview with
  toms_game's own renderer.
- **Particles:** the new `.particle` JSON format. Particles simulate on the GPU when an emitter
  asks for it or is over the `particleGpuThreshold` setting (5000 desktop, 3000 phone).
- **Docs:** [../../engine/04_ATLAS_TOOL.md](../../engine/04_ATLAS_TOOL.md), [../../engine/05_ANIMATION.md](../../engine/05_ANIMATION.md),
  [../../engine/06_ANIMATION_RECIPES.md](../../engine/06_ANIMATION_RECIPES.md), [../../engine/07_PARTICLES.md](../../engine/07_PARTICLES.md).
- **Due now:** the **legacy import bridge** (`.prt`/`.prtg` → `.particle`, `.pi`/`.mpdi` →
  atlas/`.anim`).

**Phase 2 is done** (2026-09-30): `tools\test.cmd` runs 40 tests in ~80 s: 26 unit tests, 10 screenshot
smoke tests (7 scenes on D3D11, the map on D3D12/Vulkan/OpenGL), and 4 web tests (single- and multithreaded
builds, the published page with and without threads). Visual Studio's Test Explorer lists the same ones.
Guide: [../08_TESTS.md](../08_TESTS.md). Run it before committing.

**Threads are ready for heavier work** (2026-09-30, [../../engine/02_THREADS.md](../../engine/02_THREADS.md)): a job system
(8 workers here, 4 in the browser, none in the single-threaded web build) and two web builds; the page picks
the threaded one where the browser allows it, and on GitHub Pages a service worker makes that possible.

**Android runs on the emulator** (2026-09-30, [../06_BUILD_ANDROID.md](../06_BUILD_ANDROID.md)):
`tools\build_android.cmd` builds the APK, `tools\run_android.cmd` installs and starts it. Checked on the
Android Studio emulator (Pixel Tablet, API 35): title, new game, touch pad and tap-to-walk, a battle, saves
that survive a force-stop, loading, background → foreground, the Back key. The arm64 phone build compiles.

**Next, the owner picks one track:**

- **A. Android on a real phone**: install `tools\build_android.cmd debug` on an arm64 phone and check it
  as a player (button sizes, text). Also open: audio pause while in the background.
- **B. Phase 3, the rest** ([../03_MIGRATION_PLAN.md](../03_MIGRATION_PLAN.md)): drop
  `src/game/compat/renderer.h` (the core code creates the bgfx renderer directly) and split the
  `Game` class.

Before either, two quick owner checks: play the web build on a real phone (W9) and press F5 once in
the Visual Studio IDE (W1).

---

## Status

| Phase | What | Status |
|---|---|---|
| 0 | Decision: bgfx runtime, Qt6 editor, shipped builds contain bgfx only | ✅ 2026-09-25 |
| 0 | EngineBlueprint docs updated for the decision | ◐ 10 of 11 docs updated; `11_BGFX_QT_ARCHITECTURE.md` not written yet (already linked) |
| 1 | Existing game on bgfx through the compat `renderer.h` (no edits to `src/`) | ✅ verified on D3D11, D3D12, Vulkan, OpenGL |
| 1 | SDL3 game executable `toms_game.exe` (no Qt) | ✅ verified; imports no Qt DLLs |
| 1 | Qt editor `toms_editor.exe`: bgfx Play view, stage list, session panel, old stage editor tab | ✅ verified on D3D11 |
| 1 | Prerequisite checks with popups + links (`check_env`, CMake configure, runtime) | ✅ console output verified; popups not clicked through |
| 1 | Visual Studio presets, `launch.vs.json`, `build.cmd` | ◐ presets built from the command line; not yet pressed F5 in the IDE |
| 1 | Docs 01–05 | ✅ |
| 2 | Web build (bgfx WebGL2): presets, `build_web.cmd`, `serve_web.cmd`, IDBFS saves, page shell, doc 06 | ✅ 2026-09-26, verified in headless Chrome (release + debug) |
| 2 | Tests in CTest: 25 unit, 10 screenshot smoke (4 backends), web smoke; `tools\test.cmd`, doc 09 | ✅ 2026-09-30, 36/36 pass; a changed HP bar is caught |
| 2 | Mobile scaling on web (`setUiScale` / `setPadScale`, the owner's rule) | ◐ wired for small viewports; the RmlUi pad and dialogue scale, other screens do not yet |
| 3 | Edit `src/core` directly: drop `src/game/compat/`, split `Game`, game UI on RmlUi | ◐ all UI on RmlUi (desktop + web) 2026-09-27 ([01](../../gameplay/01_RMLUI.md)); compat shim and `Game` split still open |
| 2 | Job system + multithreaded web build (the page chooses; `coi-serviceworker` for GitHub Pages), doc 10 | ✅ 2026-09-30, verified in headless Chrome; not on a phone or Safari |
| A | Android (`06_BUILD_ANDROID.md`): file access through `vfs.h`, saves, logcat, audio, shaders, linking, the APK (`android/`, `tools\build_android.cmd` / `run_android.cmd`) | ◐ 2026-09-30 runs on the emulator (x86_64); arm64 compiles; not yet on a real phone; audio pause in the background open |
| 4 | Editor: data-driven stage editor on the bgfx viewport, docking, inspector, undo, event editor | ◐ 2026-10-08 HTML versions done ([tools/web_editors](../../../tools/web_editors/index.html), [02](../../gameplay/02_STAGE_EDITOR.md), [event_editor](../../gameplay/event_editor/README.md)); Qt/bgfx version waits for the owner to confirm the event editor |
| T | Atlas tool (`.atlasproj` → `.atlas`/`.plist`/XML; Qt + web), doc 14 | ✅ 2026-10-03 |
| T | Node animations (`.anim`, per-channel keys, `anim_editor`), docs 15–16 | ✅ 2026-10-03 |
| T | Particles (`.particle` JSON, `particle_editor`, GPU simulation, CPU/GPU threshold), doc 17 | ◐ 2026-10-03 editor + runtime done; legacy import, multiply/screen blend, effects on `.anim` nodes open |
| T | Editors preview with toms_game's `BgfxRenderer`; right-drag pans | ✅ 2026-10-03 on D3D11 |
| T | Anim editor: per-node playback (once / hide / loop), solo, clip switching with discard prompt; editors: History dock + automatic backups | ✅ 2026-10-05 |
| G | Locked stairs (Q7), the generator's hand-edit guard (Q6), the per-floor event index, English default | ✅ 2026-10-12 desktop; no floor has a lock yet (W34) |
| G | Player menu: one ≡ button; Status / Equipment / Items / Events / System; Save / Load; attributes in battle ([03](../../gameplay/03_PLAYER_MENU.md)) | ◐ 2026-10-10 P1, P2, P3 and Save / Load built, verified on desktop + web (headless); open: W26 upgrading gear, W27 phone layout, W28 tuning, W29 event text review |
| T | Monster idle animations on the map (`monster_idle.anim`), door-opening animation (`door_open.anim`) | ✅ 2026-10-08 desktop; web/Android not seen (W24) |
| 5 | glTF 2.0 on bgfx (`gltf_model`, `GltfRenderer`, `gltf_viewer`): skins, morphs, instancing, PBR, cameras, lights, shadow maps; the title's 3D background | ◐ 2026-10-05 desktop D3D11/Vulkan/OpenGL + web verified; not on a phone; no IBL / cascades yet |
| 5 | Crowds: instanced skinning from a baked animation texture, two-clip blends ([08](../../engine/08_GLTF.md) §6) | ✅ 2026-10-12 desktop D3D11/D3D12/Vulkan/OpenGL; web compiles it (not drawn there yet); not used by the game |
| 5 | 3D on bgfx (glTF, ozz skinning, instancing, shadows, Effekseer) | ⬜ researched only |

---

## Waiting to finish (known gaps and unverified items)

| # | Item | Why it is open | How to close it |
|---|---|---|---|
| W1 | **F5 inside the Visual Studio IDE** | builds used the same presets from `tools\build.cmd`; `launch.vs.json` startup items not tried in the IDE | open the `TOMS` root folder in VS, F5 `toms_game` and `toms_editor` |
| W2 | **Popups not clicked through** | they block unattended runs; only the console path and the logic were run | run `tools\check_env.cmd` on a machine missing Qt/font; configure once without Qt |
| W3 | **Fresh-machine test** | this machine already had everything (Qt 6.9.0, VS 2026, SDK); the font no longer needs installing | clone on a clean PC/VM, follow `01_INSTALL_WINDOWS.md` only |
| W4 | **Editor frame rate 26–37 fps** in the smoke test (1972×1634 viewport) | not investigated; may be startup frames, the `QTimer(0)` + vsync interplay, or HiDPI fill | measure with `--stats` over a longer run; compare with `toms_game` at the same size |
| W5 | **`11_BGFX_QT_ARCHITECTURE.md`** in EngineBlueprint + UI-tool rows in docs 02/04/07 | the UI-editor research agent stopped before finishing | redo the research: UI editors whose output bgfx can use (RmlUi, NoesisGUI, Rive, Lottie/ThorVG, …); add the glTF/skinning findings |
| ~~W6~~ | ~~"???????" label on stage 1~~ | closed 2026-09-27: it was an ImGui notification without CJK glyphs; notifications are RmlUi now and show their text | — |
| ~~W7~~ | ~~Vulkan ~1 % pixel difference~~ | closed 2026-09-30: with `--fixed-dt` the backends match the D3D11 reference (Vulkan/D3D12 0.000%, OpenGL 0.022%); smoke tests allow 0.5% | — |
| ~~W8~~ | ~~Commits~~ | closed: the root move, the RmlUi UI and the Android work are committed (up to `d7be854`) | — |
| W9 | **Web build on a real phone/tablet**, Firefox, Safari | only headless Chrome was run (incl. an 844×390 viewport) | open `serve_web.cmd`'s URL from a phone on the same network (serve with `--bind 0.0.0.0`) |
| W10 | **Linux/WSL web build in a browser** | builds and links on WSL (exit 0, 2026-09-26, `817627c`) but was never opened in a browser there, and not re-run since the move to the root | run `tools/web_smoke_test.mjs` against it on a machine with Chrome |
| W13 | **Web resize while the tab is throttled** | in a visible window at DPR 2.4, one resize (1600×800, wider than the screen) kept the old canvas size while Chrome drew ~9 frames; the next resize caught up | resize the real browser window by hand a few times; if it sticks, also react to the browser `resize` event in `shell.html` |
| ~~W14~~ | ~~CJK font `wqy-zenhei.ttc` lost~~ | closed 2026-09-27: the UI is RmlUi with a committed font (`NotoSansCJKtc-TOMS.otf`); no font download any more | — |
| W12 | **Headless tests miss display-scale bugs** | the black-canvas bug (2026-09-26) only showed in a visible window at DPR 2.4 | extend `web_smoke_test.mjs` with a visible-window / `--force-device-scale-factor=2.4` run and a canvas-size check |
| W15 | **Two docs numbered 07** | `06_BUILD_ANDROID.md` and `07_PUBLISH_GITHUB_PAGES.md` | renumber one (links in README / docs point at both) |
| ~~W16~~ | ~~`smoke.stage*` fail~~ | closed 2026-10-12: the reference still showed the on-screen pad, removed on purpose (commit `3df014b`, click-to-go replaced it), and items that used to be invisible; reference refreshed, all 4 backends pass | — |
| W17 | **GPU particles off D3D11** | measured and tested on D3D11 only; the web (GLES 3.0) has no compute and uses the CPU | run `toms_game --fx=docs/examples/fx_recipes.particle#… --fps` on D3D12/Vulkan/OpenGL and an Android phone |
| W18 | **Web build not published yet** | the push to `gh-pages` needs the owner's GitHub sign-in (Git Credential Manager), which a non-interactive session cannot do | run `publish_web.bat nobuild`, sign in once, answer **y**; check https://wslhermesai.github.io/TOMS/ after 1–2 min |
| W19 | **3D title on phones** | built for Android and checked in headless Chrome only; shadows are off there, the model adds 3 MB | run the APK / the web page on a real phone; watch the frame rate on the title |
| ~~W20~~ | ~~**Event editor cannot write files**~~ closed 2026-10-08: *Open project folder* + *Write to project*, with backups, merged with the stage editor's saves ([event_editor/README](../../gameplay/event_editor/README.md)) | *Save…* only shows the changes; the stage editor writes through *Open project folder* | give the event editor the same folder access, sharing files with the stage editor |
| W21 | **Event editor features not in the game yet** | the game ignores triggers / conditions / actions / `next` / `vars.json` / stair locks / `kind`; the "event finished" flag is set only for whispers and rescues | runtime work in [06](../../gameplay/event_editor/06_EVENT_LOGIC.md) §6 and [05](../../gameplay/event_editor/05_FLOOR_LINKS.md) |
| ~~W23~~ | ~~`smoke.battle` depends on `battle.json`~~ | closed 2026-10-12: the test runs with `--battle-tuning=default` (the built-in bar values), so tuning `battle.json` no longer breaks it; reference refreshed | — |
| W24 | **Idle and door animations not seen on web / Android** | checked on desktop D3D11 only; the `.anim` files are in `assets/media`, so they are packaged | play a floor in the web build and on the Android emulator |
| W25 | **Docs in two languages** | every `docs/<area>/*.md` (gameplay, engine, project; except `progress_report/`) has a copy in `docs/<area>/zh_TW/` that is not updated automatically | update the `zh_TW` copy with each English change; check links with the script used on 2026-10-08 |
| W27 | **The player menu on a phone** | P1 shows the menu as the 1024x768 screen scaled down, like every other screen; the list-then-detail phone layout of [03](../../gameplay/03_PLAYER_MENU.md) §2 is not built, and no phone has seen it | open it on a phone (web build); if too small, build the phone layout |
| W28 | **Attribute effects not play-tuned** | the sizes in `stats.json` (STR ATK +0.5, DEX hit zone +0.4, AGI −15 ms, VIT HP +3, INT skills +2 %, LUK gold +3 % a point) are first guesses, checked only with a scripted Lv 10 character | play several floors and adjust `per` in `assets/data/stats.json` ([03](../../gameplay/03_PLAYER_MENU.md) §12) |
| W29 | **Drafted event titles and descriptions** | the 34 pool events got titles and descriptions written from their one line of text (zh_TW + en; other languages show English); no event has `next` / `requires` links yet, so only chapters show connected events | read and rewrite them in the event editor; link events (`next`, `requires`) where the story connects them |
| W30 | **`web.page_coi` fails** | the packaged page (`Build/dist/TOMS-web`, built 2026-10-10) does not become threaded through its service worker in headless Chrome (`isolated=false, workers=0`); the other 4 web tests pass. Not investigated; unrelated to the 2026-10-12 renderer change (it tests a package made before it) | rebuild the package (`build_web.bat`), re-run `ctest -L web`; if it still fails, check the service worker registration on a served copy |
| W31 | **Crowds not seen on the web or a phone** | the shader compiles for WebGL2 and every desktop backend draws it the same, but no web or Android page draws a crowd yet | add a crowd to the web title scene or a test page and check RGBA32F vertex fetch there |
| W26 | **Upgrading gear** (player menu, later) | the owner chose change-only for now (Q15, 2026-10-10); upgrading (+1, +2… for gold or materials) is a later feature | design the steps and costs, add them to `items.json`, add an Upgrade button to the Equipment tab ([03](../../gameplay/03_PLAYER_MENU.md) §4) |
| ~~W22~~ | ~~**Event data gaps**~~ | closed 2026-10-12 (Q10 a): the 92 ids are real events with their own English text (`pool_act04`…`pool_act10`, `pool_common`); 4 orphan events remain (defined, placed nowhere) | — |
| W32 | **The 92 new events' text is a first draft** | written in English from each id's theme (and the Chinese line where one existed); effects still come from the id's words (trap, cache, relic, shard) | read them in the event editor (project folder) and rewrite what does not fit; add `next` / `requires` where the story links them |
| ~~W33~~ | ~~The generator re-rolls every floor's events~~ | closed 2026-10-12: the generator was removed; floors are edited by hand in the stage editor | — |
| W34 | **Locks are not in any floor yet** | the runtime is built and tested on F01 with `--stair-lock=`; no floor spec has a `stairs` list with `unlock`, and the generator does not place extra stair tiles ([05](../../gameplay/event_editor/05_FLOOR_LINKS.md) §5) | choose the floors and events (event editor, floor inspector), place the stair tiles (stage editor), or teach the generator |
| W35 | **Docs in two languages, new ones** | `04_IMAGE_STAGES.md` has its `zh_TW` copy; the event-editor UI's own Chinese strings were kept | as W25 |
| W36 | **Physics only on desktop tools** | `toms_physics` (Jolt) links into `gltf_viewer` and the tests; the game, the web and Android builds do not build it | when the game needs physics: link `toms_physics` into the game, build Jolt for wasm (WASM SIMD) and Android, check size and speed |
| W37 | ~~**WebGPU in the browser, WebGL2 as the fallback**~~ **Done 2026-11-28** ([engine 01](../../engine/01_ARCHITECTURE.md) §6.1) | the web starts on WebGPU (WGSL shaders, emdawnwebgpu, Asyncify) and bgfx falls back to WebGL2 by itself; tested on the real GPU (WebGPU) and the software one (WebGL2), single- and multithreaded | — |
| W38 | ~~**A stair waiting for several events**~~ Done 2026-10-21: `unlock.eventsDone` (all must be done) in the game, both editors and the floor index; progress notes, the unlock dialog says where, a gold arrow over the opened stair (an edge badge when off screen), the Events tab says the floor and spot ([event_editor/05](../../gameplay/event_editor/05_FLOOR_LINKS.md) §3) | — | — |
| W39 | **Downloads: shared test scenarios and DLC packs** (owner, 2026-10-21; plan [09](../../gameplay/09_DOWNLOADS_AND_DLC.md)) | planned only. Steps 1-2 (an owner-guarded `fetch`, F9 "save this moment as a scenario") need no decision; steps 3-5 wait for Q22-Q25 | after the card collection and W38, or when the owner asks |
| W40 | **Workflow for the game designer and the artist** (Q26) | not started: waits for the owner's description | a plan document in docs/, then the tool and data changes it needs |
| W41 | **The web's downloads in a browser** ([engine 26](../../engine/26_WEB_DOWNLOAD_ON_DEMAND.md)) | built and tested on Windows (stream tests); the web build compiles; not played in a browser: `web.smoke` is switched off | the owner tries `tools\serve_web.cmd release`, or switches `web.smoke` on; check a first visit (boxes) and a second (nothing downloaded) |
| W42 | **ASTC pages on a real GPU** ([engine 26](../../engine/26_WEB_DOWNLOAD_ON_DEMAND.md) §4.6) | tested only with bgfx unpacking ASTC on the CPU (Windows); WebGPU's ASTC is unknown | try Settings > Download format on a phone or an Apple Silicon Mac, in WebGPU and with `?webgl` |
| W43 | **The fog and first person beyond Windows** ([gameplay 28](../../gameplay/28_STAGE_FOG.md), [29](../../gameplay/29_FIRST_PERSON_VIEW.md)) | built and tested on the Windows desktop only; the Debug: gameplay window not tried on a touch screen | when the owner asks for the web or Android: build, look at the fog and first person, try the window by touch |
| W44 | **Everyone's start for the fog and the first-person camera** | the defaults are `stage3d.json`'s (4 / 6 tiles; the far camera); what the owner saves stays in their own settings | the owner plays them and says the numbers to put into `stage3d.json` |
| W45 | **The smith's numbers** ([gameplay 30](../../gameplay/30_WEAPON_UPGRADES.md)) | first guesses: 30 gold × the level, the material counts at Lv 3/5/7/9/10, the drop chances (0.35 / 0.12; bosses 1.0 / 0.5) | the owner plays chapter 1 and says the numbers (`weapon_upgrade.json`, `enemies.json` drops) |
| W46 | **F01's `ev_打到第一層Boss` and the floor index** | the owner's event on F01 (tile 5, 10) has no content; `events/floor_index.json` (the HTML editors') is out of date and lacks `ev_c1_smith_news` | the owner says what the event does; the index made again from the HTML editors |
| W48 | **Loot runners on more floors** ([gameplay 31](../../gameplay/31_MONSTER_BEHAVIOURS.md) §5) | only F02 has one; it borrows the sprout imp's sprite | the owner says which floors, and whether to make its own sprite |
| W47 | **Settings > Graphics on the slow phones** ([engine 27](../../engine/27_GRAPHICS_OPTIONS.md)) | built and tested on Windows only (`--phone` for the phone defaults); no phone measured; the web now needs WebGPU | the owner tries the options on the slow phones and says which defaults to keep |
| W49 | **Replay mouse actions not tried by a test** ([gameplay 34](../../gameplay/34_AUTO_PLAY_AND_BALANCE.md) §6.5–§6.6) | dragging the timeline, Runs... back to the list, the battle editor's Tuning Apply / Save in a live fight and its Auto-play Start here are mouse actions in the real window | try each by hand once in `toms_game --replay` and `battle_editor` |
| W50 | **No auto-play runs on disk** (2026-12-14) | the old runs were deleted (no saved states); `log/autoplay/report.html` still shows them | `tools/balance/run_profiles.py --seeds 1-3` before the next tuning |
| W11 | **Web presets inside the VS IDE** | built only through `build_web.cmd` (which loads emsdk first) | select `web-release-windows` in VS after running `emsdk_env` in a developer prompt, or keep using the script |

---

## Log

| Part | Dates | Contents |
|---|---|---|
| [1_PROGRESS_REPORT.md](1_PROGRESS_REPORT.md) | 2026-09-25 | Qt + bgfx decision; EngineBlueprint update; bgfx glTF / skinning / morph / instancing research; toms_next phase 1 built and verified; WSL web presets and the etcpak stop |
| [3_PROGRESS_REPORT.md](3_PROGRESS_REPORT.md) | 2026-09-27 | the project moved to the repository root; old code/content restored and organised as `assets/` (content) + `src/` (code); desktop, editor and web rebuilt and verified from there |
| [6_PROGRESS_REPORT.md](6_PROGRESS_REPORT.md) | 2026-10-05 evening – 2026-10-12 | HTML event editor (tutorial, floor links, event logic, node graph, values map, kinds, saving into assets/data) and stage editor (story check, auto-place, overlap rule, zip download); both in `tools/web_editors/`; docs in Traditional Chinese (`docs/zh_TW/`); the game: monster idle animations, `battle.json`, the key fix, doors opening; the player menu (P1–P3, Save / Load); crowds (instanced skinning) |
| [5_PROGRESS_REPORT.md](5_PROGRESS_REPORT.md) | 2026-10-03 evening, 2026-10-05 | editor coordinate hints; anim editor per-node playback, solo, clip switching; History + auto backups; glTF 2.0 loader, renderer, viewer, shadows, cameras; the 3D title; web build ready to publish |
| [4_PROGRESS_REPORT.md](4_PROGRESS_REPORT.md) | 2026-10-03 | atlas tool; `.anim` runtime + editor + recipes; `.particle` format, runtime, editor; GPU sprite paths and GPU particle simulation; the editors on the game renderer; merged test runner |
| [2_PROGRESS_REPORT.md](2_PROGRESS_REPORT.md) | 2026-09-26 | web build done on Windows (host shaderc, `bimg_encode` excluded, one entry point for desktop + web, IDBFS saves); five bugs fixed; doc 06; `web_smoke_test.mjs` |

Short dated bullets: [WORKING_LOG.md](WORKING_LOG.md). Daily reports: [DAILY_2026-10-12.md](DAILY_2026-10-12.md), [DAILY_2026-10-14.md](DAILY_2026-10-14.md),
[DAILY_2026-10-16.md](DAILY_2026-10-16.md), [DAILY_2026-10-17.md](DAILY_2026-10-17.md),
[DAILY_2026-10-18.md](DAILY_2026-10-18.md), [DAILY_2026-10-19.md](DAILY_2026-10-19.md),
[DAILY_2026-10-21.md](DAILY_2026-10-21.md), [DAILY_2026-10-22.md](DAILY_2026-10-22.md),
[DAILY_2026-10-23.md](DAILY_2026-10-23.md), [DAILY_2026-10-24.md](DAILY_2026-10-24.md),
[DAILY_2026-10-25.md](DAILY_2026-10-25.md), [DAILY_2026-10-26.md](DAILY_2026-10-26.md),
[DAILY_2026-10-28.md](DAILY_2026-10-28.md), [DAILY_2026-10-30.md](DAILY_2026-10-30.md),
[DAILY_2026-10-31.md](DAILY_2026-10-31.md), [DAILY_2026-11-02.md](DAILY_2026-11-02.md), [DAILY_2026-11-04.md](DAILY_2026-11-04.md), [DAILY_2026-11-05.md](DAILY_2026-11-05.md), [DAILY_2026-11-06.md](DAILY_2026-11-06.md).

---

## Open Questions (need the owner)

> **All the open decisions in one list, including Q34–Q46 and the unnumbered ones:** [../13_OPEN_DECISIONS.md](../13_OPEN_DECISIONS.md). The table below stops at Q33.

| # | Question | Default if no answer |
|---|---|---|
| Q1 | ~~Commit the 2026-09-27 move?~~ Answered: committed (`ea386d6` and later) | — |
| Q2 | ~~Keep the folder name `toms_next`?~~ Answered 2026-09-27: no folder, the project is the root | — |
| Q3 | ~~Browser WebGPU?~~ Answered 2026-10-21: **WebGPU by default, WebGL2 when WebGPU fails** (no adapter, no browser support). bgfx 1.161 has a WebGPU renderer (`renderer_webgpu.cpp`); not built or tested yet (W37) | — |
| Q4 | ~~Game UI library for phase 3?~~ Answered 2026-09-27: RmlUi, every screen, desktop and web ([01](../../gameplay/01_RMLUI.md)) | — |
| Q6 | ~~A generated floor edited by hand~~ Answered 2026-10-12: first a dialog before the generator replaced hand-edited floors; then the owner chose to **edit floors only in the stage editor**, and the generator was removed ([02](../../gameplay/02_STAGE_EDITOR.md) §3) | — |
| Q7 | ~~Locked stairs: invisible or visible?~~ Answered 2026-10-12: **visible, with a lock icon**. When the unlocking event finishes, a **dialog says which floor's stairs are now open**, and the event's description says it too; a **follow-up event "go to F<n>'s stairs"** is started so the player is led there (and finished on reaching them). **Built 2026-10-12** ([05](../../gameplay/event_editor/05_FLOOR_LINKS.md) §3.2, §5); no shipped floor has a lock yet (W34) | — |
| Q8 | ~~Rebirth and stair locks?~~ Answered 2026-10-21: finished events **reset on rebirth** (`run` scope); a stair can **wait for several events** (W38) | — |
| Q9 | ~~The `@` player start~~ Replaced 2026-10-12 by the owner's proposal: **stage maps as a 2D image** instead of characters -- each pixel an integer id (tile, monster, item, event, start, stairs ...), so there are far more ids than characters; a parser reads the pixels into the stage. **Design written 2026-10-12: [04_IMAGE_STAGES.md](../../gameplay/04_IMAGE_STAGES.md)**; three questions there (§6): ~~packed RGB ids or a palette PNG~~ (answered 2026-10-30: a binary format, an uncompressed 24-bit BMP); one id per event; convert all floors at once | keep the character maps until the owner confirms the design |
| Q10 | ~~Event lists, `_v2`.. ids, languages~~ Answered 2026-10-12: a **per-floor event index** (metadata built from the floor files, for quick search of what happens on a floor); `_v2`..`_v5` explained (variant ids the floor generator made so a floor never repeats an id; most have no pool record, W22) -- owner's call (2026-10-12): **(a) each becomes a real event**, built; **languages: English only for now**, every text still through its key and the language setting, translations when the owner asks -- English is the default since 2026-10-12. **The per-floor index is built** (`assets/data/events/floor_index.json`) | — |
| Q11 | ~~Player menu: STR / DEX / AGI?~~ Answered 2026-10-10: extend the status like a common RPG (STR, DEX, AGI, VIT, INT, LUK in a settings file `stats.json`); the gameplay that uses them comes later ([03](../../gameplay/03_PLAYER_MENU.md) §3) | — |
| Q12 | ~~Item prices and ids?~~ Answered 2026-10-10: one all-item file (`items.json`) with each item's id, type, stats, price and text keys; `equipment.json` merges in, the store lists ids only ([03](../../gameplay/03_PLAYER_MENU.md) §5) | — |
| Q13 | ~~Items tab: owned items or every item?~~ Answered 2026-10-10: owned items only | — |
| Q15 | ~~Equipment tab: change or upgrade?~~ Answered 2026-10-10: change only for now; upgrading is a later task (W26); no Talent slot ([03](../../gameplay/03_PLAYER_MENU.md) §4) | — |
| Q14 | ~~Chapter goals?~~ Answered 2026-10-10: every event (and mission, chapter) has a title and a description; the Events tab shows only those, plus the names of connected events ([03](../../gameplay/03_PLAYER_MENU.md) §6, [06](../../gameplay/event_editor/06_EVENT_LOGIC.md) §7) | — |
| Q5 | ~~Replace the old web output, and where is it published?~~ Answered 2026-10-21: **build the web only when the owner asks** (not as part of other work or `test all`) | — |
| Q16 | ~~Gameplay plan — cards?~~ Answered 2026-10-20: for now **a collection only** -- per monster, times defeated and times it defeated the player; first card 100 %, a second copy 50 %, set in each monster's data (`enemies.json`) ([07](../../gameplay/07_GAMEPLAY_PLAN.md) §3) | — |
| Q17 | ~~Gameplay plan — AGI?~~ Answered 2026-10-20: AGI **reduces the waiting time**, so higher AGI attacks more often in the same time ([07](../../gameplay/07_GAMEPLAY_PLAN.md) §4) | — |
| Q18 | ~~Gameplay plan — style choice?~~ Answered 2026-10-20 / 21: the battle's play **depends on the weapon**; the difficulty is not tied to the choice and **can be changed during the game**; the plan's proposals (three new weapons, the level curve, `card.chance` / `repeatChance`, `weapon_play.json`) are accepted ([07](../../gameplay/07_GAMEPLAY_PLAN.md) §7, §11) | — |
| Q19 | ~~Gameplay plan — misses?~~ Answered 2026-10-20: a miss sends the combo **back by weapon and level** (Lv 5 to the start, Lv 10 back 5, Lv 15 back 4 …), per weapon **in a settings file** ([07](../../gameplay/07_GAMEPLAY_PLAN.md) §5.6) | — |
| Q20 | ~~Gameplay plan — the enemy's turn?~~ Answered 2026-10-20: while the player **or** the enemy is attacking, **both** attack clocks pause until the attack finishes ([07](../../gameplay/07_GAMEPLAY_PLAN.md) §4) | — |
| Q21 | ~~Gameplay plan — other modes?~~ Answered 2026-10-20: **part of TOMS**, built as **independent modules** other games can reuse ([07](../../gameplay/07_GAMEPLAY_PLAN.md) §8) | — |
| Q22 | **Downloads** ([09](../../gameplay/09_DOWNLOADS_AND_DLC.md) §7): where do shared test scenarios live (a cloud bucket such as Cloudflare R2 / S3 / Azure Blob, Google Drive, or our own server)? | a cloud bucket (R2) |
| Q23 | **Downloads**: who can upload test scenarios -- each developer with their own key, or one shared developer key? | each developer their own key |
| Q24 | **DLC packs**: may a pack change existing content, or only add new things? | add only |
| Q25 | **DLC packs**: players get them in the game from our storage, or through the stores' DLC (Steam, Google Play asset packs)? Paid or free? | our storage, free packs first |
| Q26 | **Two new collaborators: a game designer and an artist** (owner, 2026-10-21; the owner is the programmer). *Undecided: the owner will describe it next time.* Topics named so far: how to **change the UI without a programmer**; how to **add or change events and stage data**; how **every developer gets the same data for testing** (the test scenarios, [08](../../gameplay/08_TEST_SCENARIOS.md), and their sharing, [09](../../gameplay/09_DOWNLOADS_AND_DLC.md) Q22-Q23). Likely also: who edits which files with which tool (the stage / event editors, the anim / particle / atlas / font editors, the AI art pipeline), getting the repository and the tools on their PCs ([09](../09_NEW_MACHINE_SETUP.md)), and how their changes are checked and merged | wait for the owner's description |
| Q27–Q33 | **Weapon plays v2 and the loot grind** ([14](../../gameplay/14_WEAPON_PLAY_AND_LOOT.md) §5, the owner's ideas 2026-10-30): replace or add to the point track; the bow's draw; the sword's memory combo; magic circles for the staff or the hammer; the loot grind as its own mode, idle or not; what opens chests; per-piece or set bonuses | the proposals in 14 §5 |
