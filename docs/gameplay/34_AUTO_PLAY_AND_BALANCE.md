# 34 — Auto-play, simulation, replay and balance

> 中文：[zh_TW/34_AUTO_PLAY_AND_BALANCE.md](zh_TW/34_AUTO_PLAY_AND_BALANCE.md)

The owner's request (2026-12-13), in short:

- **Monster numbers:** put Dragon Quest III's monster numbers on the tower, weakest to strongest. Work out, for a smooth
  run, how long each monster takes, how much EXP it gives, what level the hero reaches and how long that takes.
- **Auto-play:** an AI that finds paths, walks and fights by itself, at an adjustable speed. A button stops it at any
  time. Its settings:
  - how often it thinks;
  - how often its battle commands succeed;
  - whether it hurries on, or how likely it is to go for every monster and chest it sees.

  When it gets stuck it stops and says why: no key, dead, or no way on from this floor.
- **Simulation:** auto-play also runs with no drawing, only updates at a fixed delta time, so a run quickly becomes
  data. Monsters are tuned from these runs.
  - A floor that needs a special event to pass gets that condition first, so the climb does not stop there.
  - An NPC the climb needs has an effect over them, so players go and talk to them.
- **Records and replay:** a run records the order of fights and of moves, and each fight's hits and damage taken.
  - Walking, talking and fighting all replay, at a speed the developer picks, to tune monsters.
  - In a fight the developer can pause, see the monster's numbers, change them and save.
- **Analysis tool:** player profiles by command success:

  | Success | Player |
  |---|---|
  | 50 % | beginner (菜鳥) |
  | 60 % | novice (新手) |
  | 70 % | average (普通) |
  | 80 % | skilled (熟手) |
  | 90 % | expert (高手) |
  | 100 % | master (強者) |

  - Each profile uses items and upgrades weapons as set, which shows what attribute points and items change.
  - **Summaries:** per floor, the monsters fought, EXP, level-ups, items and upgrades. A floor opens to its details:
    where the hero walked, which tile's monster it fought, HP lost, attacks used, time.
  - **Challenges:** some monsters and events are placed on purpose to be unbeatable for now, or beatable only with
    every command right and many items.
  - **Fixed-route profiles:** the same route and monsters at different success rates. A 50 % player must not pass
    easily; success should climb (50 → 60 → 70) as the game teaches, so the player feels stronger.
  - **Storage:** results go to a chosen folder. A tool replays them and jumps to any moment, the game state switching at
    once.
  - **A web page compares profiles:**
    - play time;
    - the first stop and why;
    - stats and levels;
    - monsters killed;
    - EXP;
    - the run as plain text, to read or reproduce a run quickly.
- **A new quest:** defeat a named monster for items and gold, for example a treasure monster that runs about at random.

This document is the plan. **Phases A and B are built (2026-12-13: §2.1, §3); C onwards are not.** The owner's answers are in §10;
one question is still open (Q195, §11).

## 1. What is there today

| Need | Today |
|---|---|
| Monster numbers | `enemies.json`, 102 monsters on 70 floors. The damage pipeline is already Dragon Quest's (doc 32 §9.5): dodge, crit, `ATK / 2 − DEF / 4`, spread |
| Hero growth | `stats.json` `levelUp`: **30 EXP every level, flat**; +2 ATK, +1 DEF, +10 max HP a level; points from level 2 |
| DQ3 numbers | `DQReference/` (the owner's submodule): **142 DQ3 monsters with HP, ATK, DEF, AGI, EXP and gold**; for reference only |
| Scripted runs | `--scenario-test --fixed-dt=16 --frames=N`, hidden window, `--battle-log`, `--record`: the game in a fixed-step loop, still drawing every frame |
| Randomness | `m_oMoveRng` (monster moves, seeded each fight), `m_oPlayRng` and `m_oDamageRng` (seeded from `random_device`, fixed in scenario tests) |
| Update / draw | separate: `cGame::f_Update(dt)` and `f_Draw()` |
| Monster behaviour | `monster_behaviors.json` (doc 31): the F02 treasure-box runner already runs about |

## 2. Monster numbers from DQ3 (phase A)

**The rule stays:** our monsters, names and art are our own. Only the **shape of DQ3's numbers** is used: how HP, ATK,
DEF, AGI, EXP and gold grow from the first area to the last (the `DQReference` README says the same).

1. **Rank both lists:**
   - DQ3's 142 monsters by strength (by EXP, which DQ3 itself sets by strength);
   - our 102 by the first floor they appear on (bosses by their floor).
2. **Map rank to rank:** monster *k* of ours takes the numbers at the same place in DQ3's order, between the two DQ3
   monsters around it.
   - Bosses take DQ3's boss rows (Q190).
   - Gold and EXP come over as they are; the hero's level table must then match (step 3).
3. **The hero's growth.** With DQ3's EXP and our flat 30 EXP a level, the hero would reach Lv 99 in a few floors. The
   hero needs a DQ3-like level table: EXP to the next level growing each level, and stats from a table. **One hero
   stands in for DQ3's party of four,** so the monsters' ATK and HP are scaled for one fighter (Q186).
4. **The smooth-run calculator** (`tools/balance/expected_run.py` → `docs/gameplay/balance/expected_run.html`) works this
   out per monster, per floor and in total, with the game's own formula:
   - hits to kill;
   - damage taken;
   - time;
   - EXP;
   - the level reached after each floor.

   It checks the numbers before any simulation, and it is fast to change and run again.
5. Written by a tool, like the magic: `tools/balance/apply_dq3_curve.py` changes `enemies.json` and `stats.json` and can
   be run again; it never edits names, looks, attacks or moves.

### 2.1 Built (2026-12-13)

- **Tools** (`tools/balance/`, all run again with the same result):
  - `balance_lib.py`: the DQ3 HD-2D rows, our tower in order, the mapping, the level table, the outlier caps, the
    smooth-run model; its numbers and assumptions are in `model.json`, each with where it comes from.
  - `apply_dq3_curve.py`: writes `enemies.json` (`hp`, `atk`, `def`, `exp`, `gold` only) and `stats.json`
    `levelUp.table`; every changed value goes to `docs/gameplay/balance/adjustableParameters.json` (Q193).
  - `expected_run.py` → `docs/gameplay/balance/expected_run.html`: profiles, floors (click to open), monsters, the
    level table. A local page.
  - `make_dq3_doc.py` → [doc 35](35_DQ3_HD2D_MONSTERS.md): DQ3 HD-2D's monsters weakest to strongest, and ours in order.
- **The mapping:** HD-2D's 165 rows: 140 normal monsters by EXP, 20 bosses by ATK, 5 left off (the metal family, a
  boss with no EXP). Our 74 normal monsters (in order of first floor) take the numbers at the same place in the 140.
  Each DQ3 boss belongs at the floor where the normal monsters reach its ATK; our 16 bosses take the boss numbers
  around their floor. Gold × 0.149 keeps our economy. The loot runner and the 8 monsters with no entry yet are left as
  they are.
- **The hero's level table** (`stats.json` `levelUp.table`, read by `cHeroProgress`; past its end the flat rule):
  - EXP to the next level: so a smooth run reaches the target level by each floor (Lv 50 at F70, faster early);
  - ATK: 3 attacks of the 70 % player kill the 90th-percentile monster met then (12 for a boss); DEF: 0.9 × their ATK;
    HP: one hit takes 5 %. Never down, smoothed over ±6 levels, so each level gives something.

  | Lv | Next | ATK | DEF | Max HP |
  |---|---|---|---|---|
  | 1 | 87 | 44 | 24 | 136 |
  | 10 | 2,735 | 83 | 55 | 170 |
  | 20 | 6,697 | 143 | 99 | 225 |
  | 30 | 53,158 | 277 | 171 | 378 |
  | 40 | 83,632 | 470 | 247 | 556 |
  | 48 | 218,586 | 987 | 349 | 794 |

  Attribute points add to these (STR → ATK, VIT → HP).
- **Outliers** (one hero against numbers made for a party of four): a monster that needs more than 8 attacks (30 for a
  boss) when first met loses DEF, then HP; one that takes more than 60 % of the hero's HP in a fight (85 % for a boss)
  loses ATK. 8 monsters were capped (tartling, salamander, demon_general; the bosses sanctum_warden, vorkath_king,
  cragmaul, hexwhisker, hoardmaw); the reason is in the change log.
- **The smooth run** (1,144 fights, every monster on the maps once; 45 s of walking a floor; 20 min of story):

  | Profile | Total | Per fight | End Lv |
  |---|---|---|---|
  | beginner 50 % | 5.2 h | 12.6 s | 48 |
  | average 70 % | 4.8 h | 11.2 s | 48 |
  | master 100 % | 4.4 h | 9.9 s | 48 |

  **Over the 3 hours asked (Q187):** 1,144 fights at about 11 s are 3.6 h alone. See Q195 (§11).
- **Data gaps found:** floors F43–F56 bring no new monster (their random mixes reuse old ones), so the monsters' needs
  stand still there and then jump with DQ3's last monsters; the smoothing hides it in the hero's table, but those floors
  want monsters of their own.

## 3. Auto-play in the game (phase B, built 2026-12-13)

`toms::cAutoPilot` (`src/core/game/systems/auto/auto_pilot.h`) is its own object: no drawing, no game inside it. The game
makes it once.

- **Each update** the game shows it what a player would see (`sAutoView`: the screen, the floor, the hero, the battle).
- **It answers with one command** (`sAutoCmd`): a step, Enter, Esc, a dialogue choice, an item, or a battle command.
- **The game carries the command out** by its own rules, as a player's input (`cGame::f_AutoUpdate`,
  `core/game_auto.cpp`). A step goes through `cFloorRules::f_MovePlayer`, as an arrow key does, so doors, bumps, events
  and fights behave as they do for a player.

Its unit test is `unit.auto_pilot_test`.

### 3.1 Its settings: an auto-play profile

`assets/data/autoplay.json` holds `"defaults"` and the ready-made `"profiles"`; the Auto-play panel (§3.5) edits the
same fields. A run writes the settings it used into its result.

| Field | Meaning | Default |
|---|---|---|
| `name` | the run's name | — |
| `success` | the chance each battle command is done right: an attack's play, the answer to a monster's beat, a guard on a "!", a step off lit danger cells, a move's play (Q191) | 0.7 |
| `successRamp` | `[{ "floor": 8, "success": 0.6 }, ...]`: the success from that floor on (a player getting better) | — |
| `thinkMs` | its reaction: before each decision, each answer on a screen, each attack | 400 |
| `playMs` | an attack's play: how long a person takes over it (a bow's pull, the sword's cuts), after the reaction. The monsters' clocks run on meanwhile | 1000 |
| `stepMs` | its walking pace (a held arrow's is 110) | 110 |
| `detour` | the chance it goes for a monster it can reach safely (0 = only those in its way) | 0.6 |
| `loot` | the same for an item | 0.9 |
| `detourSteps` | the detour limit, then its larger tries (Q188, Q189) | 12, 20, 50 |
| `retries` | failed tries at each limit before the next | 5 |
| `itemUse` | `never`; `lowHp` (a potion under `hpBelow`); `always` (also a potion before a fight that looks too hard) | lowHp |
| `hpBelow` | `lowHp`'s line, a share of max HP | 0.35 |
| `openGates` | gates an event opens count as open: their key is given when it steps into one (Q188) | false |
| `stopOnDeath` | a lost fight ends the run | true |
| `maxMinutes` | the most game time | 600 |
| `stopAt` | a floor id: stop on reaching it | — |
| `seed` | its rolls' seed | 1 |
| `speed` | game updates a frame (1 = real time; the panel's x1 to x16; offscreen runs use `offscreenSpeed`, 8) | 1 |

**The ready-made profiles:** `beginner_50`, `novice_60`, `average_70`, `skilled_80`, `expert_90` and `master_100` differ
in `success`, `detour`, `loot`, `thinkMs` and `playMs` (slower players take longer). `ramp_50_70` starts at 50 % and
reaches 70 % by F16.

### 3.2 Walking

- **Each decision** (every `thinkMs`) it works out every tile's cost from the hero (Dijkstra). Walls, monsters, NPCs,
  gates, cages, doors and stairs block the route; items, keys and events are walked over (an event already stepped on
  costs 4, so it goes round it when it can).
- **Its goal, nearest first:**
  1. keys (always);
  2. events not yet stepped on, NPCs not yet talked to;
  3. items, with chance `loot`, at most the detour limit away;
  4. monsters, with chance `detour`, at most the detour limit away, and only when the fight looks safe: its expected HP
     loss (from the hero's and the monster's numbers and `success`) under 80 % of the hero's HP. When it does not
     look safe and `itemUse` is `always`, it drinks a potion first if that makes it safe;
  5. a door only with a spare key of its colour (keys are few);
  6. **then the stairs up.**
- **With no stairs up to reach**, what it left must be done: the nearest monster it skipped, a door, a gate.
- **Each thing is rolled once a floor**, so a floor it comes back to is not rolled again; on a retry every roll counts
  as "go".
- **Items:** a stat item (ATK, DEF, max HP, EXP) is used at once; a potion when HP falls under `hpBelow`, the smallest
  that fills the need.
- **No way on (Q188, Q189):**
  - each time, a try is counted, and the detour limit grows: 12 → 20 after the first, → 50 after 5 failed tries;
    after 5 more it stops and lists what blocked it ("a door needs key_red; the stairs up are locked");
  - it forgets which NPCs it talked to and which events it stepped on, on every floor: a talk may need saying more
    than once (the shepherd girl's key needs 4 talks), an event may wait for something done since;
  - it goes back down, floor after floor, while a floor below has something left, takes it, and climbs again.
- **Going back down** happens only when it can change something below: a floor left with goals at a smaller detour
  limit than now, or whose talks and events a stuck try cleared. (Before 2026-12-13 evening, two floors could send it to
  and fro: F06 sent it down for goals on F05 that the same limit never reached, and F05 sent it up again.)
- **A step the game refuses** three times in a row (nothing moved, no screen opened): that tile is blocked from now on,
  with a line in the log.
- **A monster that runs away every time** (such as the loot runner): after 3 fights in a row where it ran, that tile
  is given up, with a line in the log.

### 3.3 Fighting

Every command is rolled with `success` at the floor's value. The battle system carries it out by its own rules
(`battle_system_auto.cpp`), so damage, the beat, the guard and the cells all work as for a player:

| Moment | What it does |
|---|---|
| The attack is ready | after `thinkMs` + `playMs`, the attack: the weapon's play with **all its points hit** (right), or **a third** (wrong). The play's own hits, combo and damage follow (`cTouchPlay::f_AutoPlay`); a track weapon gets the same as a combo result |
| A monster's attack beat | answered at once: right = a block (a dodge when it cannot be guarded), wrong = the try spent (`cAttackMoment::f_AutoAnswer`) |
| A "!" over a monster | the guard, when the roll says it saw it in time |
| Lit danger cells under the hero | a step to the nearest safe cell, when the roll says so |
| A move's play (a monster's special guard) | all its steps, or a third |
| The victory screen | Enter |

It does not use the ultimate, magic or skills yet.

### 3.4 Stopping

The run stops, and says why, on:

| Reason | When |
|---|---|
| stopped by hand | the panel's Stop |
| dead: <monsters> on <floor> | a fight lost (`stopOnDeath`) |
| an ending | an ending screen came (the story's end, or a death ending) |
| reached <floor> | `stopAt` |
| time limit | `maxMinutes` of game time |
| no way on from <floor>: <why> | §3.2's tries used up |
| stuck: nothing new for 10 minutes | no new tile, won fight or floor never seen before for 10 minutes of game time (going back and forth between floors is not progress) |
| stuck in a dialogue / on <screen> | a screen it cannot leave for 60 s |

On every screen it answers as a player: a dialogue with Enter (after 20 s its last choice, often "leave"); a notice
with Enter; the stairs' confirm with Enter when it wants that direction, else Esc; the store, the menu and a mini game
with Esc.

**Its log (run.txt)** has a line for each floor entered, each goal, each fight (result, time, attacks and answers done
right, HP lost, EXP), each item, each screen and the stop. At the stop it adds the floor as it last saw it, a line a
row: `#` wall, `@` the hero, `M` monster, `i` item, `k` key, `e` event, `n` NPC, `g` gate, `d` door, `U`/`D` stairs
(lower case: locked), `x` a refused tile, `*` its goal.

### 3.5 The Auto-play panel (F7)

F7 opens it (`toms::cAutoPanel`, `systems/auto/auto_panel.h`; ImGui, English only; debug.json `"f7AutoPlay"`). It has
four parts:

- **Settings:** a ready-made profile, then every field of §3.1, with a tooltip on each.
- **Here (on screen):**
  - **Start here** plays this game from where it is (a new game first, from the title); **Stop**;
  - the speed x1, x2, x4, x8 or x16;
  - what it is going for, the floor, the fights, the detour limit, its last log lines.
- **Offscreen runs:**
  - **Run offscreen** starts the game again, hidden and silent, with these settings, N times with seeds in a row;
  - **Run every ready-made** runs each profile of `autoplay.json` at once;
  - each run has its own folder `log/autoplay/<time>_<n>_<name>/`: `profile.json`, `result.json`, `run.txt`,
    `run.log` (its console), and `save/`, its own save folder (`TOMS_SAVE_DIR`), so the player's saves are never
    touched;
  - the command is `toms_game --sim --autoplay=<profile.json> --autoplay-out=<folder>` (`auto_launch.h`);
  - `--sim` is a hidden window, a fixed 33 ms step, no 3D battle stage and no opening story; it ends when the run stops.
- **Results:** every run in `log/autoplay/`, in one table, newest first. Each row shows:
  - its settings: success, ramp, detour, loot, think, detour steps, items;
  - what happened: game time, highest floor, Lv, fights, deaths, answers done right, why it stopped.

  Click a run to see its floors: time, fights, EXP, gold, Lv, HP lost, items, deaths. **Tick two or more runs to
  compare them side by side:** a line for each setting and each result, and what differs in yellow.

**To read the results outside the game**, open `docs/gameplay/balance/autoplay_results.html` in a browser (local, nothing
uploaded) and pick the `log/autoplay` folder, or drop it on the page. It shows every run's settings beside its results, the
ticked runs on 6 charts (level and highest floor over game time, minutes, HP lost and fights on each floor, gold) with a
table of what differs, and for one run its floors, its fights summed by monster, every fight, the floor's map at the stop
and the log with a filter. The 中文 / English button switches its language (remembered in the browser).

`result.json` is `{ "version", "game", "params", "result", "floors", "fights" }`:

- `params`: the settings;
- `result`: the totals, the stop and its reason; `heroOut`, the hero at the stop; `hero` and `foes`, every fight's attacks by
  kind added up;
- `floors`: one row a floor visit, with **the hero's status on entering and on leaving it** (`heroIn`, `heroOut`: Lv, EXP, HP
  and max HP, MP and max MP, ATK, DEF, gold, crystals, the weapon, armor and talent worn, every item carried by count,
  the door keys too);
- `fights`: one row a fight: its monsters, time, Lv, HP lost, EXP, the pilot's attack tries (`attacks`) and those done
  right (`hits`), its answers, and **the attacks made by kind**, as the battle counts them: `hero` and `foes`, each
  `{ "normal", "special", "magic" }`. The hero: a weapon attack, an ultimate, a spell. A monster: a plain move, a special
  (powered up, or with a guard play), a spell. A try is not always an attack: a failed bow pull shoots nothing, and the
  pilot tries again.

While a run goes, its `result.json` and `run.txt` are written again every game minute (an empty `stop`), so a run that
hangs still shows where.

### 3.6 First runs (2026-12-13)

These are the 7 ready-made profiles, run offscreen side by side in 40 seconds of real time. They used the phase A numbers, with
`playMs` 700–1400 ms and each profile's `thinkMs`.

| Profile | Game time | Highest floor | Lv | Fights | Deaths | HP lost | Stop |
|---|---|---|---|---|---|---|---|
| `beginner_50` | 0:25:04 | F07 | 10 | 39 | 1 | 226 | dead: bat on F07 |
| `novice_60` | 0:31:00 | F15 | 15 | 83 | 1 | 314 | dead: rock_crab on F15 |
| `average_70` | 0:50:32 | F35 | 27 | 221 | 0 | 291 | an ending |
| `skilled_80` | 0:41:54 | F35 | 27 | 200 | 0 | 132 | an ending |
| `expert_90` | 0:34:05 | F35 | 27 | 163 | 0 | 51 | an ending |
| `master_100` | 0:31:34 | F35 | 27 | 165 | 0 | 29 | an ending |
| `ramp_50_70` | 0:56:18 | F35 | 28 | 250 | 0 | 232 | an ending |

- The runs that live end on F35 at an ending: the story's last floor in the data today.
- At 50 % and 60 % the hero dies early (F07, F15): at those floors the curve is too hard for a weak player. Players who
  climb steadily from 50 % to 70 % (`ramp_50_70`) get through.
- The game's own dice are not seeded yet, so runs of the same profile differ: in later runs average_70 died once on
  F15 (rock crab), and a 60 % run reached F33.
- Game time is the pilot's. It reads no dialogue and walks at the held-arrow pace, so a person takes longer. Q195 (the
  3-hour target) should be read against these numbers with that in mind.

## 4. Simulation with no drawing (phase C)

- **`toms_game --sim=<profile> --sim-out=<folder> [--sim-floors=1-25] [--sim-seed=N]`:**
  - a hidden window, as `--screenshot` already uses: the resources and UI still load;
  - **`f_Update` only, never `f_Draw`**;
  - a fixed step of 16 ms, as fast as the CPU allows;
  - **silent** (CLAUDE.md: a run in the background has every sound at 0).
- **Repeatable:** the run's `seed` seeds every random source: the monsters' moves, the plays, the damage rolls, the
  pilot's choices. The same profile and seed give the same run (the wall clock is not read in a sim).
- **Several runs:** `tools/balance/run_profiles.cmd` runs every profile (and several seeds) one after another, then
  makes the analysis page (§7).
- **Floors that need an event:** the profile can list conditions to grant at the start (`"grant": { "flags": [...],
  "items": [...] }`), so a sim that is not about the story is not stopped by it. Without them, the pilot tries the
  required NPC itself (§5).
- **Speed:** in a hidden fixed-step run a scenario takes about 12 frames a second; with no drawing the target is over
  1,000, so a whole 25-floor climb takes about a minute (to be measured in phase C).

## 5. Required NPCs and events (phase B, not built yet)

The pilot does without it for now: when stuck it talks to every NPC again (§3.2).

- An event that the way on needs (a gate's key, a stairs lock) marks the NPC or event that gives it as **required**.
  This comes from the data's links (`requires`, gate keys, stair locks), not typed in.
- **On the map, a required NPC** has a particle effect over them: a slow gold "!" glow. It goes away once talked to.
- The pilot treats a required NPC as a goal before the stairs.

## 6. Records and replay (phase D)

### 6.1 What a run writes

A run writes to `log/autoplay/<date>_<profile>_<seed>/`, a git-ignored folder (the owner's rule: output in ignored
folders). The record itself is **one SQLite file, `run.sqlite`** (Q192): a table for each kind below (`run`, `inputs`,
`events`, `snapshots`, `summary`), with **the game's version and the record's format version** in `run`; the game
reading a record of another version says so before it plays. The `.jsonl` names below are its tables; `run.txt` is
still written beside it as text:

| File | What |
|---|---|
| `run.json` | the profile, seed, game version, data hashes, start and end, why it stopped |
| `inputs.jsonl` | every action the pilot gave, by frame: a step, a talk, an answer and its outcome, an item, Stop |
| `events.jsonl` | what happened, by frame and game time: floor entered, walk start and end tiles, a fight (monster, tile), each hit (who, damage, HP after), a level-up, an item used or found, gold, a talk, a stop |
| `snapshots/NNNNN.json` | the whole game state every 30 s of game time and at each floor (a save, plus the battle's state) |
| `summary.json` | per floor: monsters fought, EXP, gold, levels, items used, HP lost, attacks, time |
| `run.txt` | the run as readable lines: `F03 00:41 walk (4,9)→(7,9) · fight slime@(7,9): 3 attacks, −12 HP, +4 EXP` |

### 6.2 Replay

- **`toms_game --replay=<run folder>`** plays a run back in the real game, drawn:
  - it loads the nearest snapshot, then feeds `inputs.jsonl` from there;
  - since the run is repeatable (§4), it goes exactly the same way.
- **A replay bar** at the bottom has:
  - play / pause;
  - speed ×0.5 / 1 / 2 / 4 / 8 / 16;
  - a timeline with marks for floors, fights, talks and stops;
  - a click on the timeline jumps there (load the snapshot before it, then run fast with no drawing up to that moment).
- **Changed data:** if the data changed since the run (a monster tuned), the replay says so. From the changed point the
  run goes its own way, which is how a tuning is tried.

### 6.3 Pause and tune in battle

- **Pause** (in a replay, in auto-play and in a normal battle with the debug menu on) opens the **monster panel** for
  each monster in the fight:
  - its numbers: HP, ATK, DEF, AGI, EXP, gold, attack speed, resistances, INT;
  - sliders and boxes to change them, applied to the fight at once;
  - **Save** writes them to `enemies.json` (only those fields; the file's layout kept), with a line in a tuning log.
- The pause works on the game's own clocks (doc 22's wait), so nothing moves while paused.

## 7. The analysis page (phase E)

`tools/balance/make_autoplay_report.py` reads every run in `log/autoplay/` and writes one local page,
`log/autoplay/report.html`, like the monster pages: one file, opened from disk, never uploaded.

- **Profiles compared:**
  - play time, floors reached, level per floor, monsters killed, EXP, gold;
  - items used, points spent, upgrades;
  - deaths, the first stop and its reason;
  - charts of level and HP over time, one line a profile.
- **Per floor:** a row per profile with monsters, EXP, level change, items, HP lost and time. A click opens the floor's
  steps (from `events.jsonl`): every walk and fight in order, each fight's hits.
- **Per monster:** across all runs, its average fight time, attacks needed and HP taken, by profile. This is the table
  for tuning; a monster far from its target is flagged.
- **The text view:** `run.txt` with a filter, to read a run quickly.
- **Targets:** each floor can have a target (for example "an average 70 % player clears F05 at Lv 6–8 in 8–12
  minutes"), and the page marks each profile against it. Targets live in `assets/data/balance_targets.json` (Q187).

## 8. Content (phase F)

- **Challenge monsters and events:** a monster or event marked `"challenge": true` is placed to be beaten only at a
  higher level or with every command right. The pilot skips one when its expected loss is over its HP, and the report
  lists them apart.
- **The defeat-a-monster quest:** a new mission kind, `"defeat"`, where beating a named monster (or one of a group)
  gives items and gold. The first use is a **treasure monster** that runs about at random on its floor and drops a
  rich reward; it uses the runAway behaviour (doc 31) and the F02 loot runner as its start.
  - Shown in the quest list, with a "!" on its floor in the map.

## 9. Order of work

| Phase | What | Gives |
|---|---|---|
| **A** | DQ3 curve onto the monsters, the hero's level table, the smooth-run calculator page | numbers to start from, checked by formula |
| **B** | `cAutoPilot`: walking, fighting by success rate, Stop, stop reasons; required-NPC effect | auto-play in the game. **Built 2026-12-13** with the F7 panel and offscreen runs (§3), except the required-NPC effect (§5) |
| **C** | `--sim`: no drawing, seeded, fast; profiles; `run_profiles.cmd` | data from many runs. Part of it is built with B: `--sim` (hidden, fixed step, x8), the profiles, the panel's "Run every ready-made". It still draws each frame; the hero's own rolls are not yet seeded |
| **D** | records, `--replay` with its bar and seeking, the battle pause panel with Save | watch and tune |
| **E** | the analysis page | compare profiles, find the outliers |
| **F** | challenge monsters, the defeat quest, the treasure monster | the content side |
| **G** | tuning: run, look, change, run again; the success ramp profiles | the game's balance |

Each phase is tested on Windows desktop only, with a unit test for each new object and a scenario where it shows in
play (for example, the pilot clears a small test floor; a stop reason shows on a floor with no key).

## 10. The owner's answers (2026-12-13)

- **Q185:** the **HD-2D remake's** numbers (165 rows, all complete). Also a document of those monsters in order of
  strength: [35_DQ3_HD2D_MONSTERS.md](35_DQ3_HD2D_MONSTERS.md).
- **Q186:** **the hero is made stronger;** the monsters keep DQ3's numbers.
- **Q187:** **the whole current story (70 floors) takes about 3 hours** for a smooth run.
- **Q188:** a detour is at most **12 extra steps, adjustable.** The pilot **remembers the tiles it has walked;** when
  there is no further way it **goes back and tries again.** Gates that an event opens can be **switched off** for a
  sim (a profile's `"openGates"`), since some block the way until their event.
- **Q189:** when it cannot get on, the detour limit grows: **12 → 20; after 5 failed retries, 50; after 5 more, it
  stops** and says why.
- **Q190:** bosses take **DQ3's boss rows.**
- **Q191:** command success is **a probability** applied to the outcome.
- **Q192:** the replay is **the game itself**, reading a **SQLite play record** (one file a run). The file holds **the
  game's version and its own format version**; a record that does not match the game says so before it plays.
- **Q193:** tuned numbers are saved straight into `enemies.json`, **and every change also goes into
  `adjustableParameters.json`** (what, old → new, when, by which tool), for the progress reports.
- **Q194:** the order is **A → B → C**.

## 11. Open question

| # | Question | Default | Yours | Answer |
|---|---|---|---|---|
| Q195 | **The 3-hour story (Q187) against the tower as it is.** The tower has 1,144 fights on its maps; a smooth run of the 70 % player is 4.8 h (fights 3.6 h, walking 0.9 h, story 0.3 h); 50 % 5.2 h, 100 % 4.4 h. What gives? (a) **quick battles**: a monster much weaker than the hero (it dies in one attack) is won at once on the map, with no battle scene, as in a classic magic tower; (b) **fewer monsters** on the maps, about 600; (c) **faster fights**: the attack cycle 2.4 s → 1.5 s, the opening and end 3 s → 1.5 s; (d) **accept 4.5–5 h**. By the model: (a) alone 4.5 h, (c) alone 3.3 h, (a) + (c) 3.2 h. | (d) nothing changes: about 4.8 h | (c) + (a): 3.2 h with the tower and its monsters kept; (c) does most of it, (a) takes away the fights that no longer matter | |
