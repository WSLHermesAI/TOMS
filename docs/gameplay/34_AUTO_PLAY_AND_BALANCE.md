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

This document is the plan and its record. **Phases A–F are built** (A and B 2026-12-13: §2.1, §3; C–F 2026-12-14:
§4, §6.4, §7, §8). **Phase G has its first runs (§12)** and changes no number until the owner decides. The owner's
answers are in §10 and §11; the newest runs are in §13.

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
   - DQ3's 142 monsters by strength: HP^0.5 × ATK^0.3 × DEF^0.1 × AGI^0.1, HP first (the owner, 2026-12-18; by EXP
     before, §2.2);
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
- **The mapping:** HD-2D's 165 rows: 140 normal monsters and 20 bosses by strength (§2.2; until 2026-12-18 by EXP and by ATK), 5 left off (the metal family, a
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
- **The smooth run** (1,151 fights since Q198 (2026-12-14), before it 1,144, every monster on the maps once; 45 s of walking a floor; 20 min of story):

  | Profile | Total | Per fight | End Lv |
  |---|---|---|---|
  | beginner 50 % | 4.5 h | 10.4 s | 49 |
  | average 70 % | 4.2 h | 9.4 s | 49 |
  | master 100 % | 3.9 h | 8.4 s | 49 |

  Before Q198 (8 floor bosses with no numbers, so left out) it was 5.2 h, 4.8 h and 4.4 h at Lv 48: the 8 bosses give
  much EXP, so the hero's table was refit and the fights got shorter.

  **Over the 3 hours asked (Q187):** 1,151 fights at about 9.4 s are 3.0 h alone. See Q195 (§11).

### 2.2 Ranked by strength (2026-12-18)

The owner (Q64, 13_OPEN_DECISIONS): the curve follows Dragon Quest III, at its own scale, and **monsters are ordered by
how strong they are: HP first, the other stats add to it.**

- **Strength** = HP^0.5 × ATK^0.3 × DEF^0.1 × AGI^0.1 (`model.json` `mapping.strength`, `balance_lib.f_Strength`).
  Of the mixes tried, it matches DQ3's own EXP order best (Spearman 0.963 on HD-2D's normal monsters; HP alone 0.951,
  ATK alone 0.945). MP has no weight: every weight on it made the match worse.
- Both DQ3 lists (normal, bosses) are in this order. A boss is still placed on our floor where the normal monsters reach
  its ATK: placed by strength, its high HP would put it where the normal monsters are as strong as it.
- `apply_dq3_curve.py` run again: 96 monsters changed, a little on each floor (F43 demon HP 194 → 232, F66 minotaur
  952 → 1184); 11 bosses capped for one hero (the log says why). The hero's level table was refit: each level now
  comes on a later floor, so a level's ATK is higher (Lv 30: 277 → 636), the hero on each floor much the same.
- **Smooth run:** 50 % 4.1 h, 70 % 3.8 h, 100 % 3.6 h, all ending at Lv 47 (were 4.5 / 4.2 / 3.9 h, Lv 49). Doc 35
  lists DQ3's monsters in this order; `DQReference/dq3_by_strength.md` has the original DQ3 too, each with the floor
  (Lv 1–70) a monster that strong fits.
- **Data gaps found:** floors F43–F56 bring no new monster (their random mixes reuse old ones), so the monsters' needs
  stand still there and then jump with DQ3's last monsters; the smoothing hides it in the hero's table, but those floors
  want monsters of their own.

### 2.3 Double HP above F20 (Q222, 2026-12-25)

The owner: "double HP and try it, if still too easy let me know". The 45 normal monsters first met above F20 have twice the curve's HP (`model.json` `"hpAbove"`; `apply_dq3_curve.py --only-hp-above`
writes only that). Bosses keep theirs: none died in one attack. The hero's level table is not refit.

Tried with 42 auto-play climbs to F35 (7 profiles, 6 seeds) on the old HP and 42 on the new:

| Normal fights on F21–F35 | Old HP | Double HP |
|---|---|---|
| End with one hero attack | 67 % | 29 % |
| Hero attacks a fight | 2.0 | 2.8 |
| HP lost a fight | 2 % | 3 % |
| Climbs that reach the end | 37 of 42 | 31 of 42 |
| of them the 50 % beginner | 4 of 6 | 0 of 6 |
| Time of a whole climb, 70 % player | 62 min | 69 min |

- **No longer one-hit fights, and not too easy:** the four best profiles still reach the end in 20 of 24 climbs, the beginner never does.
- **The vampire bat has its old HP again, 141** (the owner, Q274, 2026-12-25; `model.json` `"hpAbove"` `"except"`): doubled, it ended 4 of the 11 lost climbs. The same 42 climbs again: 36 reach the end
  (2 of 6 beginners) and it ends 1 of the 6 lost ones. The rock crab on F15 now ends the most, 3.
- **Not covered:** F36–F70 (auto-play ends at F35), and low-floor monsters met again higher up: a bat on F22 still falls in one attack. On F16–F20 76 % of the fights end in one attack.

### 2.4 Early blows, slow giants, and who fears magic (2027-01-01)

The owner: Defend felt useless and the first monsters hit too softly; some monsters should wait longer but hit harder, and some should have high DEF but fear magic.

| Change | Which | Values |
|---|---|---|
| Hit harder | the 19 monsters first met on F01–F06 | ATK in `model.json` `"variety"` `"earlyAtk"` (bat 9 → 31, pixie 45 → 59) |
| Slow but heavy | bear_cub, mole_miner, cave_troll, lava_golem, cinder_beetle, yeti, mammoth, minotaur, armored_ogre | `"slow"`: `atk_interval_ms` 5500 (bear_cub 6500) in place of 4000, each blow ×1.5, and, except bear_cub, HP for about 5 attacks |
| Fears magic | 19 monsters with high DEF | INT below 10 ([33](33_MAGIC.md) §4) |
| Defend | the command | 10–20 s, no gauge point ([41](41_BATTLE_COMMANDS.md) §3) |

- **The HP is part of it:** with only a longer wait, the slow ones from F16 on fell in one or two attacks and never struck.
- **Marks:** while the hero chooses, a monster's name and card say "Slow, heavy blows" and "Fears magic".
- **Tools:** `tools/balance/apply_variety.py` writes the ATK, HP and intervals and logs them. `apply_dq3_curve.py` keeps them.

**Simulated climbs of F01–F35** (climbs that reached an ending; seeds 1–10 and 1–24):

| Profile | Before | After | After, with Defend |
|---|---|---|---|
| average_70 | 8 of 10 | 9 of 10 | not run |
| beginner_50 | 11 of 24 | 5 of 24 | 7 of 24 |

- expert_90 reached an ending in 4 of 4 climbs with a harder version of these numbers (blows ×1.8).
- The beginner profile is clearly harder now: 5 of its 24 climbs end on F04–F08.
- The simulation plays floors up to F35. The slow monsters above it (lava_golem and later) are set from the level table and not simulated.
- Tried and dropped: blows ×1.8, and zombie and skull_knight as slow ones (met too often). Beginners finished 3 of 24 then.

### 2.5 The monsters' specials (2027-01-01)

The owner: "make monsters have some special so user has to make different strategy to defeat the monster". Before, 67 of the 122 monsters only struck, and from F16 on most fell in about two attacks, before they ever acted.

| Special | What it does | How to beat it | Who |
|---|---|---|---|
| **Thorns** `thorns` | Each attack with a close weapon hurts the hero too: 40 % of the monster's plain blow. It never takes his last HP | A spell, a bow, a staff or wand, an ultimate; or Defend first (half) | thorn_boar, crystal_spider, flame_spirit, crystal_serpent |
| **Regenerates** `regen` | Heals 12 % of its HP after each of its turns | Poison stops it; or finish it fast | gem_slime, magma_slime, ice_slime, chimera |
| **Rages when hurt** `rage` | From half its HP on, its ATK ×1.5 | Defend then, or keep an ultimate for the last half | horn_beetle, ember_wolf, frost_wolf, hellhound |
| **Hard shell** `shell` | A weapon's hits do half until the shell cracks | A spell, an ultimate, a perfect guard or a break cracks it for the rest of the fight | rock_crab, stone_lizard, skull_knight, ore_golem, ice_golem, demon_guard |
| **Drains life** `drain` | Heals by the damage it does | Guard: less damage, less healing; a dodge gives it nothing | vampire_bat, ghoul, ice_wraith, dark_knight |

- **What the player sees:** the special's name under the monster's name and on its card while he chooses; the first time a kind is met (each time the game is started), a line under the title says how to beat it; words and numbers as each special acts.
- **HP:** the ones from F17 on that fell too fast have HP for about 4 or 5 attacks (gem_slime 85 → 260). The vampire bat keeps its 141 (Q274), and rock_crab, skull_knight and demon_guard keep theirs: the shell makes them last.
- **Data:** the numbers in `battle.json` `"traits"`; who has one in `enemies.json` `"traits"`, written by `apply_variety.py` from `model.json` `"variety"` `"traits"`. A battle setup may give its own `"traits"`.
- **Code:** `cFoeTraits` (`systems/battle/foe_traits.h`) works out the numbers; `battle_system_traits.cpp` says when each acts.

**Simulated climbs of F01–F35:**

| Profile | Before | With the specials |
|---|---|---|
| average_70 | 20 of 24 reach an ending | 20 of 24 |
| beginner_50 | 7 of 36, half get to about F22 | 3 of 36, half get to about F25 |

- The simulated player does not know the answers (it never picks a spell to crack a shell), so a player who reads the tip does better than this.
- It climbs with the bow, so these runs do not show what thorns do to a sword.
- The specials above F35 are set from the level table and not simulated.
- Tried and dropped: more HP for thorn_boar, horn_beetle and stone_lizard, and a shell that lets 40 % through. Beginners reached an ending in 2 of 24 then.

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
| `itemUse` | `never`; `lowHp` (a potion under `hpBelow`, in a fight too, and one before a fight it makes safe, Q196); `always` (the same) | lowHp |
| `hpBelow` | `lowHp`'s line, a share of max HP | 0.35 |
| `defendAt` | Defend when a blow would take this share of max HP; 0 never (§3.3) | 0 |
| `useUltimate` | the ultimate, whenever its gauge is full (Q197) | true |
| `useSpells` | a spell on a monster weak to it, or when HP is low, if it does more than an attack (Q197) | true |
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
| The command menu opens | after `thinkMs`, one command, the first that fits: a potion under `hpBelow`; the ultimate with a full gauge; a spell; Attack |
| The attack is ready | after `playMs`, the attack: the weapon's play with **all its points hit** (right), or **a third** (wrong). The play's own hits, combo and damage follow (`cTouchPlay::f_AutoPlay`); a track weapon gets the same as a combo result |
| A monster's attack beat | answered at once: right = a block (a dodge when it cannot be guarded), wrong = the try spent (`cAttackMoment::f_AutoAnswer`) |
| A "!" over a monster | the guard, when the roll says it saw it in time |
| Lit danger cells under the hero | a step to the nearest safe cell, when the roll says so |
| A move's play (a monster's special guard) | all its steps, or a third |
| The victory screen | Enter |

It chooses Defend only when the profile's `defendAt` is set (0, the default: never): a monster's blow would take that share of his max HP, no guard lasts, and the monsters will stand more than two attacks. It never uses a card's power.

### 3.4 Stopping

The run stops, and says why, on:

| Reason | When |
|---|---|
| stopped by hand | the panel's Stop |
| dead: <monsters> on <floor> | a fight lost (`stopOnDeath`) |
| an ending | an ending screen came (the story's end, or a death ending) |
| reached <floor> | `stopAt` |
| target reached: <flag> | `until`: the game set that run flag (§3.7) |
| time limit | `maxMinutes` of game time |
| no way on from <floor>: <why> | §3.2's tries used up |
| stuck: nothing new for 10 minutes | no new tile, won fight or floor never seen before for 10 minutes of game time (going back and forth between floors is not progress) |
| stuck in a dialogue / on <screen> | a screen it cannot leave for 60 s |

On every screen it answers as a player: a dialogue with Enter (after 20 s its last choice, often "leave"); a notice
with Enter; the stairs' confirm with Enter when it wants that direction, else Esc; the store, the menu and a mini game
with Esc.

**Its log (run.txt)** has a line for each floor entered, each goal, each fight (result, time, attacks and answers done
right, HP lost, EXP), each item, each screen and the stop. At the stop it adds the floor as it last saw it, a line a
row: `#` wall, `@` the hero, `M` monster, `i` item, `k` key, `e` event, `n` NPC, `g` gate, `d` door, `C` chest, `U`/`D` stairs
(lower case: locked), `x` a refused tile, `*` its goal.

### 3.5 The Auto-play panel (F7)

F7 opens it (`toms::cAutoPanel`, `systems/auto/auto_panel.h`; ImGui, English only; debug.json `"f7AutoPlay"`). It has
four parts:

- **Settings:** a ready-made profile, then every field of §3.1, with a tooltip on each.
- **Here (on screen):**
  - **Start here** plays this game from where it is (a new game first, from the title); then **Pause** / **Continue**
    and **Stop**;
  - the speed x0.25, x0.5, x1, x2, x4, x8, x16 or x32 (picked before the start too);
  - the target, when the settings have one (§3.7);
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

### 3.7 Quick checks: pause, speeds, a target (built 2026-12-18)

The owner, 2026-12-18: "is it possible add a auto testing script and a speed change for quick check? and it can be
stop/pause any time then continue until the target testing is finish?" They chose to extend auto-play rather than write
a separate script player.

- **Pause / Continue:** the panel's button, or the **Pause** key (the game's window). The whole game waits where it is,
  then the run goes on from there, as if nothing had happened. The player's keys are not read while it waits.
  (`cGame::f_AutoSetPaused`.)
- **Speed x0.25 to x32:** above x1, more updates a frame (as before); below x1, a shorter update each frame.
- **A target, `until`:** a run flag. The run stops, done, with "target reached: <flag>" once the game sets it. The
  panel's **until (target)** field takes any flag; its **pick** list has each chest's two flags:
  - `chest.revealed.<id>`: the chest has appeared (its boss beaten);
  - `chest.opened.<id>`: the chest was opened (set by `cFloorRules::f_BumpChest`).

  Event flags (`event_<id>`) and every other run flag work too. `stopAt` (a floor) still works beside it.
- **Chests:** auto-play now sees a revealed chest (`eAutoThing::Chest`, `C` in the map of its log) and its keys. It goes
  for the chest when it holds one of them, and bumps it, so the chest opens. Without a key it passes it by. **chest keys**
  (`"chestKeys": true`) gives each chest's key (the first of its keys) at the start, one a chest. It does not buy keys
  in the store.

**In the battle editor** (its Auto-play tab, §6.6), the same:

- step 2 has **Stop when:** (the target, with each chest's flags in its list) and **give chest keys**, for watching
  here and for hidden or shown runs;
- watching here has **❚❚ Pause** / **▶ Continue** beside Stop (the Pause key works in the game view too);
- the speeds are x0.25 to x32.
- **Take turns** (step 1; the owner, 2026-12-18: "a mode for quick auto play then I stop the auto play then I wanna
  control by myself for testing then maybe do auto play later, and this is not for recording"):
  - **Start** lets auto-play play the game in the game view: a new game the first time, or after a test battle or a
    scenario took the view;
  - **■ Stop: I play now** stops it at once and gives the keys back to the game view: the hero is yours;
  - **▶ Auto-play from here** goes on from where you are, with everything you did kept;
  - nothing is recorded or saved.
- Every start in the game view turns the test battle's **auto restart** off, so it cannot replace that game when a
  fight ends. Before this fix, a stop in "watch here" left the keys on the Stop button, and the next fight's end
  brought the test battle back: it looked as if auto-play had not stopped.

**A quick check from the command line** (`tools\quick_check.cmd`, double-click or with arguments): a new game plays by
itself, offscreen and silent, until each check's target is reached.

- The checks are profiles in `tests/sim/quick_checks/*.json` (today: `chest_f05.json`, chest_f05 opened, from a new game).
- `quick_check.cmd` runs every check; `quick_check.cmd tests\sim\quick_checks\chest_f05.json` runs one.
- `--watch` plays it on screen instead, at the check's `speed`, with Pause and the F7 panel.
- Each check writes `log\quick_check\<name>\` (`result.json`, `run.txt`, `run.log`, `save\`).
- It prints `ok` or `FAIL` and where each stopped.
- A new check is a new `.json` with an `until`.
- The test `sim.autoplay_target` runs them all (`tests/sim/autoplay_target.py`).

The first check, chest_f05 at 90 %, from a new game: F01 to F05 and 31 fights, the boss beaten, the chest walked to
and opened. It took 8.9 minutes of game time and about 1 second of real time offscreen.

## 4. Simulation with no drawing (phase C, built 2026-12-14)

- **`toms_game --autoplay=<profile.json> --autoplay-out=<folder> --sim [--sim-seed=N] [--sim-draw]`** (the plan's
  `--sim=` and `--sim-out=` became these; with `--scenario=<file>` it plays on from that scene instead of a new game, 2026-12-28):
  - a hidden window: the resources and the UI load as usual, and the UI is laid out each frame (the battle reads its
    boxes from it), but nothing is drawn; `--sim-draw` draws, to check that drawing changes nothing;
  - a fixed step of 33 ms, as many updates a frame as fit in 30 ms of real time, no vsync;
  - **silent** (CLAUDE.md: a run in the background has every sound at 0).
- **Repeatable:** the profile's `seed` (or `--sim-seed`) seeds every random source: each fight's plays and damage
  rolls (the seed and the fight's number), the drops, the cards, the talk lines, the monsters' moves and the pilot. The
  same profile and seed give the same run, drawn or not: `sim.autoplay_repeat` checks it (two runs, a drawn one,
  another seed, and the record played back, §6.4).
- **Several runs:** `tools/balance/run_profiles.py` (`run_profiles.cmd` to double-click): `--profiles`, `--seeds 1-5`,
  `--jobs`, `--stop-at`, `--max-minutes`, `--grant-flags`, `--grant-items`. The runs go side by side, then the analysis
  page is made (§7). Each run has its folder `log/autoplay/<time>_<n>_<profile>_s<seed>/`.
- **Floors that need an event:** a profile's `"grant": { "flags": [...], "items": [...] }` is given at the start. The
  required-NPC effect (§5) is still not built.
- **Speed (measured):** the 70 % profile climbs to F35 (50–65 game minutes) in 12–17 s of real time, about 250 times
  real time. All 7 profiles with 3 seeds take 21 s, 12 at a time.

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
  - speed ×0.25–×32 (a slider and its steps);
  - a timeline with marks for floors, fights, talks and stops;
  - a click on the timeline, or dragging its playhead, jumps there (§6.5) (load the snapshot before it, then run fast with no drawing up to that moment).
- **Changed data:** if the data changed since the run (a monster tuned), the replay says so. From the changed point the
  run goes its own way, which is how a tuning is tried.

### 6.3 Pause and tune in battle

- **Pause** (in a replay, in auto-play and in a normal battle with the debug menu on) opens the **monster panel** for
  each monster in the fight:
  - its numbers: HP, ATK, DEF, AGI, EXP, gold, attack speed, resistances, INT;
  - sliders and boxes to change them, applied to the fight at once;
  - **Save** writes them to `enemies.json` (only those fields; the file's layout kept), with a line in a tuning log.
- The pause works on the game's own clocks (doc 22's wait), so nothing moves while paused.
### 6.4 Built (2026-12-14)

- **The record:** `run.sqlite` (the SQLite amalgamation, built in as `toms_sqlite`) has the tables `run` (the game's
  version, the format version 1, the profile, the seed, and the MD5 of enemies, stats, battle, items and magic),
  `inputs` (each pilot command by update), `events` (`floor`, `fight`, `hit`, `battle`, `fightEnd`, `levelUp`, `item`,
  `talk`, `stop`), `snapshots` (every 30 s and each floor: the hero's state, for looking at) and `summary` (per floor).
  `result.json` and `run.txt` are written beside it.
- **Replay:** `toms_game --replay=<folder>`, or **Replay** on a result in the F7 panel (its own window). It starts a new
  game with the run's seed and grants and feeds the recorded commands update by update. It starts paused, with its
  warnings first (another game version, changed data). The bar has play / pause, ×0.5–×16, the timeline with its marks,
  and a click to jump:
  - forward: fast updates with nothing drawn;
  - back: the run starts again and runs fast to there. The snapshots are for looking: the game's state is the whole
    game, so a jump plays it again rather than loading one.
- **When the game goes another way** (a fight the record won and the game did not, because data changed), the bar says
  where and offers "The pilot plays on from here" or going on with the record anyway.
- **`--replay-check`:** hidden, the whole record at once. It exits 0 when the game went the same way to the end, 4 when
  it did not. `sim.autoplay_repeat` uses it.
- **Pause and tune:** F9 (debug.json `"f9TunePause"`) pauses any battle; the replay's own pause shows the same panel.
  "Monster tuning" has, for each monster in the fight: hp, atk, def, exp, gold, atk_interval_ms, eva, dex, magic.int
  and magic.resist.<element>, a "why" line, **Apply** (this fight), **Save** and **Reset**. Save writes those fields
  into `enemies.json` (its layout kept) and a line into `adjustableParameters.json` (Q193).

### 6.5 The replay browser (built 2026-12-14)

The owner asked for a UI to pick a run and play it: choose a folder, double-click a run, play it at a chosen speed, with
a timeline you can drag.

- **Open it:**
  - `tools\balance\replay.cmd` (double-click): the runs in `log\autoplay`;
  - `replay.cmd <folder>`: the runs in another folder; `replay.cmd <run folder>`: that run at once;
  - `toms_game --replay` (no folder), or `--replay=<a folder of runs>`;
  - **Replays...** in the F7 panel's results (its own window).
  - Its saves go to `log\autoplay\replay_save`, never the player's.
- **The list** (`cReplayBrowser`, `systems/auto/replay_browser.h`):
  - **Folder:** type a folder and press Enter, or **Choose folder...** (the Windows folder dialog); **Read again**.
  - **Filter:** by profile, how it stopped, or folder name.
  - **Game speed:** a slider from ×0.25 to ×32, plus ×1 / ×4 / ×16.
  - One row a run, newest first: when, profile, seed, game time, highest floor, level, how it stopped. A run with no
    record (no `run.sqlite`) is grey and cannot be played.
  - **Double-click** a row (or select it and press **Play**) and the run plays at once, at the speed chosen.
- **The bar** (`cRunReplay`):
  - Play / Pause; a speed slider (×0.25–×32) and ×0.5 / 1 / 2 / 4 / 8 / 16.
  - The timeline has the floors named above it (blue), the fights (red), the talks (green) and the stop (white).
  - **Drag** the yellow playhead (or anywhere on the timeline). A tooltip shows the time, the update and the mark under
    the pointer, and the head snaps to a mark when it is close. The jump happens when you let go. A click jumps too.
  - Keys: **Space** play / pause, **Left / Right** the floor before / after, **+ / −** the speed doubled / halved.
  - **Runs...** (in place of Close when it came from the list) goes back to the list.
- **Size:** the owner found the text and buttons too small, so both windows draw at **×2**: text, padding, scroll
  bars, the timeline and the tooltips (`replay_ui_scale.h`; `f_SetUiScale` on each). At ×2 the bar has two rows:
  Play, the clock and Close; then the speed.

### 6.6 In the battle editor (built 2026-12-14)

The owner's decisions (2026-12-14):
- The replay controls go into the battle editor (Qt).
- The game keeps its own replay list and bar too, because a replay may later become a tutorial or a game feature.
- F9 (monster tuning) and F7 (auto-play) move into the battle editor.
- In replay mode the battle editor runs the game at the same resolution the run was made at.

**`battle_editor.exe`** now has three more tabs on the right (`src/editor/src/bed_play_tools/`):

- **Replay**
  - The list of runs, as in §6.5: Folder (typed, or **Choose folder...**), Filter, Start speed (×0.25–×32). Double-click
    a run, or **▶ Play**.
  - The game view starts again in **replay mode**: the design canvas is fixed at **1280 × 720**, with no 3D battle stage
    and no opening story, the way `toms_game --replay` and the offscreen runs make it. The view's shape becomes 16:9, and
    goes back when the replay stops. Auto restart of battles is off during it.
  - **The bar under the game view:**
    - Play / Pause, the clock, a speed slider and ×0.5–×16, and **Stop replay**;
    - the timeline with the floors named. Drag the yellow playhead: a tooltip shows the moment and the mark, it snaps
      to a near mark, and it jumps when you let go. A click jumps too;
    - warnings (another game version, changed data);
    - where the game went another way, with "The pilot plays on from here" and "Go on with the record anyway".
  - Keys during a replay: Space, Left / Right (floors), + / −.
- **Tuning (F9)**
  - The current fight's monsters, in an editor battle, auto-play or a replay. **Pause the fight** (in a replay: its own
    pause).
  - For the chosen monster, each number in the fight, in `enemies.json`, and a **New** column to type in.
  - **Apply to this fight**, **Save to enemies.json** (with the tuning log line and a "why"), **Reset**.
  - After a Save the Monster tab reads `enemies.json` again, unless it has unsaved changes of its own.
- **Auto-play (F7)**
  - **Step by step** (the owner, 2026-12-14: the old buttons were confusing; "Start here" did not say it is one game):
    1. **What do you want to do?** Watch one player play, here (one game in the game view, not saved) / Measure: many
       runs, hidden (the default, `toms_game --sim`) / Watch many runs, each in its own window (drawn, silent, closes at
       its end: `toms_game --autoplay-quit`) / Compare every ready-made player, once each. Each has a grey note.
    2. **How fast?** (watch here: x1–x16, also while it plays) / **How many runs?** (with the seeds it will use) /
       **Which players?** (every ready-made: nothing to choose).
    3. **Which player?** a ready-made one from `autoplay.json` with a line on what it means; **Change this player's
       settings...** shows the form (used for the next start only, the file is not changed). With 2 or more runs, **Which
       player for each run?** (the owner, 2026-12-14): a list for each run (`bed::cRunPlayers`); run 2, 3, ... are "the same
       as run 1" (the form's changes too) until another player is picked. The seeds stay in a row.
    4. **Start**: the button says what it does ("▶ Start 3 hidden run(s) of average_70 (seeds 1-3)", "▶ Start: watch
       average_70 play here"), and **■ Stop watching** / **■ Stop all runs**; under it, how many runs are going.
  - **? How to use** opens `docs/gameplay/balance/autoplay_help.html` (EN / 中文) in the browser: how to use auto-play, the
    runs, replays, tuning, the analysis page, the command lines, and what to do when something is wrong.
  - The battle editor builds `toms_game` with it (CMake `add_dependencies`), so F5 on `battle_editor` alone in Visual
    Studio has the game beside it. When it is missing, a run says "the game program is not there … (build toms_game)"
    and makes no folder (2026-12-14: a Debug editor without it made empty run folders).
  - **Record performance** (the owner, 2027-01-02; `bed::cPerfRuns`): a tick box in step 2 for every choice that starts runs. The
    ticked runs play shown, one after another, at ×1 and for 10 minutes unless set otherwise; when one ends its page opens: FPS,
    RAM, video memory, draws, triangles, every file over 100 KB loaded or let go, and its video on the same timeline.
    **Performance page** in the results makes it again. [docs/engine/35](../engine/35_PERF_RECORDING.md).
  - **Results (saved runs)**: tick and **Compare ticked** (what differs in yellow); **Replay selected**, or a double-click,
    plays a run on the Replay tab (none selected: the only ticked one; else the line above the table says what is missing);
    **Report of ticked** makes the analysis page of the ticked runs (`make_autoplay_report.py --runs`, `bed::cRunReport`,
    `log/autoplay/report_ticked.html`) and opens it; **Open folder** opens the selected run's folder (else the folder of all runs).
    The ticks and the selected run stay when the table is read again. A run's
    state is Done, Running (its game is ours and going, or its files changed in the last 30 s), Did not start, or Stopped
    (`cAutoPanel::f_State`).
  - **Runs of the last start** (the owner, 2026-12-16: a hidden run left the person with no idea what happens): between the
    steps and the results, a line a run (player, floor, monsters cleared, running or how it ended) and the chosen run's
    simple log: only floor changes, monsters cleared and the stop (`bed::cRunLogs`). Each run writes these at once into
    `progress.txt` in its folder (`run_progress.h`: `cRunProgressWriter` in the game, `cRunProgressReader` in the editor);
    `run.txt` stays the full log, written each game minute.
  - A `result.json` is written each game minute too: only one with its `stop` is a finished run (`cAutoPanel::f_ReadRun`).
  - The mouse wheel never changes a list, a number box or a slider on the Replay, Tuning and Auto-play tabs; it scrolls
    the tab (`bed::cNoWheel`).
  - **Unfinished runs** (the owner, 2026-12-14): when the tab is shown, each run that did not start or stopped is offered
    once a session: **Run again** (hidden, with its own `profile.json` and seed, so the same game to its end; the old
    folder is removed), **Delete**, or **Keep**.
  - The tab is in Chinese when the editor is (`tools/studio_common/i18n/zh_TW/battle_editor.json`).
  - `battle_editor -platform offscreen --auto-tab-shot=[<mode>:]<png>` saves a picture of the tab (mode 0–3 = step 1);
    `--auto-tab-test` (`battle_editor.auto_tab`) tries its buttons with clicks on made-up runs.

**In the game:** in the editor the game draws none of its own tools (`cGame::f_SetHostTools(false)`). In `toms_game`,
F7 and F9 are switched off in `debug.json` (`f7AutoPlay`, `f9TunePause`: false). The code stays, so they can be switched
back on. `toms_game --replay` and `replay.cmd` keep their own list and bar.

**Checks:** `battle_editor --selftest` covers the speed slider, the clock, the list of a folder, a run with no record,
the timeline's mapping, the Tuning tab with no fight, and the Auto-play tab's settings.
`battle_editor --replay-check=<run folder>` plays a run to its end in the editor's game view (exit 0: the same way; 4:
another way).

### 6.7 Jumps are made off screen (2026-12-14)

The owner: a click or drag on the timeline should not play the run fast on screen up to that point.
- **During a jump** the game draws nothing and starts no sound. The screen shows a waiting circle with "Jumping to
  <time>" and how far it has come, and the bar shows "(jumping...)". Each frame runs as many game updates as fit in about
  100 ms. The same applies in `toms_game` and in the battle editor. Speed (the owner chose "B, then A, then C"; B built
  the same day): **45 minutes of game in 0.66 s** (81,818 updates; it was 2.77 s), about 70 minutes of game per second.
  `[replay] jumped N updates in X ms` in the log says each one.
- **What a jump skips (B)**, nothing that decides the game: no sound is started (`sAudio::f_SetSkipSounds`; starting one
  cost about 0.2 ms even muted, a third of the jump), the music is only noted (read and started when the jump ends), and
  the battle's backdrop, its effects, the braziers and the camera's breathing are not kept up
  (`cBattleSystem::f_SetNoVisuals`). The fighters' clips still run: their ends decide when a fight is over. The
  offscreen auto-play runs and `--replay-check` skip the same. Outside battle each update also copied battle.json's
  "music" to read one name (a fifth of the jump); it is read in place now, in every game.
- **Checked:** `--replay-check` on 3 runs recorded before these changes (with sound and visuals) still goes the same way
  to the end; it checks a 1:30:48 run in about 1 s now. `toms_game --replay-check=<run>` is the same as
  `--replay=<run> --replay-check`.
- **Back** (for example from 4:16 to 0:10): the run starts again (a new game with the same seed and starting items) and
  runs off screen to the target. A jump back costs as much as a jump from the start to the target, so back to 0:10 is
  instant. It stays exact: `--replay-check` goes the same way through the same restart.
- **Saved states (A, then C; Q202 answered 2026-12-14: "B then A then C").** A save slot is not the whole game: it has
  no fight in progress, no random-number state, no monster timers, not even the hero's tile, so a replay loaded from one
  would drift. A: every 5 minutes of game time, outside a fight, the auto-play run writes a full state into its record; a
  jump starts from the last one before its target and runs at most 5 minutes off screen. C: the same states, made while
  a replay plays, kept in memory. **Both built 2026-12-14** (below). The owner chose A over a faster B alone because a
  jump from a state needs little work, which suits a slow computer.
- **A: saved states in the record (built 2026-12-14).** The auto-play run makes one every 5 game minutes
  (`cRunStates::g_iEveryMs`), at the first quiet moment after that: no fight (nor one starting or ending), no dialogue,
  menu, notice, mini-game, gate, gauntlet, arena or ending, no timer waiting, the hero not walking, and the floor already
  logged. It goes into the record's new `states` table (update, game time, floor, the state as JSON, about 53–88 KB
  each; a 91-minute run has 17). The format stays 1: an older record has no table and jumps the old way.
  - **A state** (`core/game_states.cpp`, `f_StateCapture` / `f_StateRestore`) is the save slot's run and progress, plus
    what a save slot leaves out: the hero's tile, the floor's tiles and objects (taken, moved), the roamers and the
    run-away brains, the 7 random-number generators, the fight roll's seed and count, the MP steps, the bow's combo count
    (it carries over between fights and changes how long a killing hit stops the fight), the travel, tower, menu, arena
    and tutorial fields, and the record's own tracking. A restore takes 2–3 ms.
  - **A jump** (`cRunReplay::f_SeekTo`) restores the last state at or before its target when it goes back, or forward
    past a state, and runs the rest off screen. 45:00 in a 1:30:48 run: the state at 43:29 restored in 3 ms, then 2,745
    updates in 118 ms (the whole 45 minutes from the start took 643 ms).
  - **Checks:** `--replay-check` also compares each stored state with the game's own at that update.
    `--replay-check-states[=<run>]` restores each state in turn and plays to the end from it, comparing all later states
    and events. 9 runs (all 8 profiles, 2–17 states each): 0 problems both ways. `sim.autoplay_repeat` runs both on its
    runs (to F06), and `unit.run_states_test` and `unit.run_record_test` cover the schedule, the table and the jumps.
- **C: states made in the replay (built 2026-12-14).** Replaying a record that has no states (one made before A), the
  game makes them itself, by the same rule, as it plays and as it jumps, and keeps them in memory for the rest of the
  session (`cGame::f_StateMaybeKeep`). The first long jump costs what it did; later ones start from a state. In a 1:30:48
  record without states: 45:00 took 580 ms, then back to 20:00 26 ms (from 16:44), then 44:00 7 ms (from 43:29). The
  picture after them is the same, pixel for pixel, as one direct jump to 44:00. A record with states keeps only its own,
  and the checks never make any.
- `toms_game --replay=<run> --replay-at=<m:ss | h:mm:ss>[,...]` starts a replay with a jump to that moment; with more,
  each jump starts when the one before has ended (to try a series of jumps).

## 7. The analysis page (phase E, built 2026-12-14)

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

**Built (2026-12-14):** `python tools/balance/make_autoplay_report.py [--batch <time> | all]` writes
`log/autoplay/report.html`, with an English / 中文 button. It reads the latest batch by default.

- **What the page has:**
  - the profiles compared (the mean over the seeds, and the lowest–highest);
  - charts over game time of the level, the highest floor and the HP lost a fight (each profile's first seed);
  - per floor: a value to pick, and a click opens the floor's lines from `run.txt`;
  - per monster, or the kinds met together in one fight;
  - the challenges, apart;
  - `run.txt` with a filter.
- **Findings** are printed as text too.
- **Targets** (`assets/data/balance_targets.json`), for the 70 % profile:
  - the story in 3 h, scaled by the floors the story has today;
  - model.json's level line, ±2 levels;
  - a fight at most 8 attacks (a boss 30), and at most 60 % of the hero's HP (a boss 85 %);
  - no deaths at 70 % and above.
- **Not on the page yet:** points spent and upgrades (the pilot spends none yet), and each fight's hits (they are in
  `run.sqlite`'s events).

## 8. Content (phase F, built 2026-12-14)

- **Challenge monsters and events:** a monster or event marked `"challenge": true` is placed to be beaten only at a
  higher level or with every command right. The pilot skips one when its expected loss is over its HP, and the report
  lists them apart.
- **The defeat-a-monster quest:** a new mission kind, `"defeat"`, where beating a named monster (or one of a group)
  gives items and gold. The first use is a **treasure monster** that runs about at random on its floor and drops a
  rich reward; it uses the runAway behaviour (doc 31) and the F02 loot runner as its start.
  - Shown in the quest list, with a "!" on its floor in the map.

**Built (2026-12-14):**

- **Challenges:** `"challenge": true` on a stage object (`objects."x,y"`) or on an `enemies.json` record.
  - The pilot fights a challenge monster only when it is safe and within the detour; otherwise it leaves it.
  - It always leaves a challenge event (its cost cannot be told beforehand).
  - Each challenge is written once in `result.json` `"challenges"`, and its fight is marked. The report lists
    challenges apart and keeps them out of the monster table.
  - None is placed in the data yet.
- **The defeat quest:** the `"defeat"` objective already existed (`missions.json`; each monster beaten counts). New is a
  quest with no giver: `"startOnFloor"` starts it when the player enters that floor, and `"autoClaim"` gives its reward
  the moment it is done.
- **The Treasure Imp** (`treasure_imp`, F12 at 6,16):
  - its behaviour `treasureRun`: runAway over the whole floor (`areaRadius` 12), quicker, always on the mini map;
  - HP 90, 150 EXP, 300 gold; drops gem_atk, gem_def, a blue potion and star dust;
  - its quest `m_treasure_imp` gives 200 gold and a blue potion more;
  - the quest list shows the quest;
  - the mini map shows a taken quest's monster as a red "!", even on a tile not seen yet;
  - the scenario `walk_treasure_quest` checks it.
- **Not built:** the "!" is on the mini map, the floor's own map. The tower's floor list has no marks yet.

## 9. Order of work

| Phase | What | Gives |
|---|---|---|
| **A** | DQ3 curve onto the monsters, the hero's level table, the smooth-run calculator page | numbers to start from, checked by formula |
| **B** | `cAutoPilot`: walking, fighting by success rate, Stop, stop reasons; required-NPC effect | auto-play in the game. **Built 2026-12-13** with the F7 panel and offscreen runs (§3), except the required-NPC effect (§5) |
| **C** | `--sim`: no drawing, seeded, fast; profiles; `run_profiles.cmd` | data from many runs. **Built 2026-12-14** (§4) |
| **D** | records, `--replay` with its bar and seeking, the battle pause panel with Save | watch and tune. **Built 2026-12-14** (§6.4) |
| **E** | the analysis page | compare profiles, find the outliers. **Built 2026-12-14** (§7) |
| **F** | challenge monsters, the defeat quest, the treasure monster | the content side. **Built 2026-12-14** (§8) |
| **G** | tuning: run, look, change, run again; the success ramp profiles | the game's balance. **First runs 2026-12-14 (§12)**; no number changed: Q195–Q197 and Q199–Q201 wait for the owner |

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
- **Q198 (2026-12-14):** the 8 monsters on the floors with no numbers are now in `enemies.json` as stage bosses, their
  numbers set by `tools/balance/apply_dq3_curve.py` (the DQ3 boss curve, Q190) and logged in `adjustableParameters.json`:
  slime_king F07, bat_matron F14, skeleton_scholar_boss F28, wraith_choir F35, twin_golem F42, traitor_captain F49,
  bell_warden F56, inner_qingxiao F63. Each borrows a monster's sprite for now (as grey_mask does) with the common boss
  attacks and moves. Adding them moved the boss ranks (sanctum_warden, vorkath_king, demon_general, salamander changed)
  and refit the hero's level table; the monster pages, the calculator page and doc 35 were made again.

## 11. Open questions

| # | Question | Default | Yours | Answer |
|---|---|---|---|---|
| Q195 | **The 3-hour story (Q187) against the tower as it is.** The tower has 1,151 fights on its maps; a smooth run of the 70 % player is 4.2 h (fights 3.0 h, walking 0.9 h, story 0.3 h); 50 % 4.5 h, 100 % 3.9 h (since Q198; the estimates below were made before it, at 4.8 h). What gives? (a) **quick battles**: a monster much weaker than the hero (it dies in one attack) is won at once on the map, with no battle scene, as in a classic magic tower; (b) **fewer monsters** on the maps, about 600; (c) **faster fights**: the attack cycle 2.4 s → 1.5 s, the opening and end 3 s → 1.5 s; (d) **accept 4.5–5 h**. By the model: (a) alone 4.5 h, (c) alone 3.3 h, (a) + (c) 3.2 h. | (d) nothing changes: about 4.2 h | (c) + (a): 3.2 h with the tower and its monsters kept; (c) does most of it, (a) takes away the fights that no longer matter | **No faster fights and no quick battles for now. The runs are shorter than the 3 hours, not longer (0.94 h to the story's end), so speeding up would make it worse. Measure again after Q196, Q197 and Q199** (Claude, at the owner's word, 2026-12-24) |
| Q196 | **The auto-player before a fight it cannot take safely** (a boss): today only item use `always` drinks a potion first. A 60 % run stopped at F33 with HP 172 / 391 in front of Vorkath King (about 139 HP lost), because `lowHp` drinks only under 35 %. Should `lowHp` also drink first when a potion makes that fight safe? | only `always` drinks first | yes: `lowHp` drinks first too; `never` never does | **Yes: `lowHp` drinks before such a fight too; `never` never does** (Claude, at the owner's word, 2026-12-24) |
| Q197 | **The auto-player's attacks:** it makes only normal attacks. Should it use the ultimate when charged and spells (MP, a monster's weakness), rolled with `success` like the rest, so the runs and the new attack counts show them? | normal attacks only | yes: the ultimate when charged; a spell when a monster is weak to it or the hero is low on HP and has MP; a profile switch to turn each off | **Yes: the ultimate when charged, a spell on a weakness or when HP is low, a switch for each** (Claude, at the owner's word, 2026-12-24) |
| Q199 | **Which play time Q195 is read against.** The runs (§12) are much faster than the model: the 70 % player reaches F35 in 0.94 h (1.9 h pro rata for 70 floors) where the model says 4.2 h. A fight is 8.2 s and 2.1 attacks in the game, 10.2 s and 3 attacks in the model, and the pilot reads no dialogue. | Q195 stays on the model's 4.2 h | read Q195 against the runs: fit model.json's fight time and story time to them (the calculator page then shows both), and add the dialogue's reading time to the runs' time before choosing (a)–(d) | **Against the runs: fit the model to them and add the time to read the dialogue** (Claude, at the owner's word, 2026-12-24) |
| Q200 | **The learning player (50 → 60 → 70 %)** dies in 2 runs of 3 (a slime on F08, a vampire bat on F33). The 50 % player dying on F07 is as meant. Should the ramp player get through? | nothing changes | yes, but measure again first with Q196 (a potion before a hard fight) and Q197 (the ultimate and spells); if it still dies before F10, soften F07–F09 for it (bat, slime, thorn boar ATK about −15 %) | **Yes, but measure first with Q196 and Q197; only then soften F07–F09 (attack about −15 %)** (Claude, at the owner's word, 2026-12-24) |
| Q201 | **The 70 % hero's level** is on the line up to F13, then 1–3 levels under it (F35: Lv 27 against 28–32). Raise the EXP, or let the line come down? | nothing changes | neither yet: the pilot skips fights (detour 0.6); run with detour 1.0, and with Q197, before touching EXP | **No change yet: first a run that skips no fights, with Q197** (Claude, at the owner's word, 2026-12-24) |

## 12. First tuning runs (phase G, 2026-12-14)

All 7 profiles with seeds 1–3, the whole climb (`run_profiles.py --seeds 1-3`, 21 runs in 21 s), after Q198 and the
Treasure Imp. **No number was changed:** Q195–Q197 are open, and the findings below raise Q199–Q201 (§11).

| Profile | Game time | Highest floor | Lv | Fights | A fight | How the 3 runs stopped |
|---|---|---|---|---|---|---|
| `beginner_50` | 0:23 | F05–F07 | 7–9 | 37 | 24.5 s, 3.9 attacks | dead: bat on F07 ×2; no way on from F05 (a gate needs key_orchard; gearjaw too strong) ×1 |
| `novice_60` | 1:04 | F09–F35 | 11–28 | 235 | 9.7 s, 2.2 | an ending; stuck on F33 (nothing new for 10 minutes); dead: thorn_boar on F09 |
| `average_70` | 0:56 | F35 | 27–28 | 265 | 8.2 s, 2.1 | an ending ×3 |
| `skilled_80` | 0:40 | F35 | 27 | 196 | 7.9 s, 2.2 | an ending ×3 |
| `expert_90` | 0:34 | F35 | 27 | 177 | 7.1 s, 2.0 | an ending ×3 |
| `master_100` | 0:30 | F35 | 26 | 146 | 6.9 s, 2.0 | an ending ×3 |
| `ramp_50_70` | 0:44 | F08–F35 | 9–27 | 177 | 10.2 s, 2.5 | an ending; dead: slime on F08; dead: vampire_bat on F33 |

(Game time, fights and a fight: the mean of the 3 runs; F35 is the story's last floor in the data today.)

- **Time:** the 70 % player reaches the story's end (F35) in 0.94 h: 36 min of fights and 20 min of walking. Pro rata
  that is 1.9 h for 70 floors, against the 3 h target (Q187) and the model's 4.2 h (Q195).
  - A fight takes 8.2 s and 2.1 attacks; the model counts 3 attacks of 2.4 s plus 3 s (10.2 s).
  - The pilot reads no dialogue (the model's 0.3 h of story) and plays at its own `thinkMs` and `playMs`.
- **Level:** the 70 % hero is on the level line (±2) up to F13, then 1–3 levels under it:
  - F20: Lv 17.3 (the line 18–22);
  - F25: Lv 20.7 (22–26);
  - F35: Lv 27.3 (28–32).

  The pilot skips some fights (detour 0.6), and the master skips more (Lv 26).
- **Low success:**
  - 50 % dies on F07 (a bat) in 2 runs of 3. "A 50 % player must not pass easily" holds.
  - The learning player (50 → 60 → 70 %) dies in 2 of 3: a slime on F08 and a vampire bat on F33.
  - 60 % dies on F09 in 1 of 3.
- **Monsters:** only one is off its target for the 70 % player: capling on F01 takes 9 attacks (the target is 8). No
  monster takes over 60 % of the hero's HP, and none was lost at 70 %.
- **The Treasure Imp:** caught in 9 of the 13 runs that reached F12, always in one attack (it is weak on purpose); the
  others gave up after it ran away 3 times.
- **A pilot issue (not balance):** one 60 % run stopped on F33 with "nothing new for 10 minutes".

## 13. The runs with the command menu (2026-12-24)

All 7 profiles, seeds 1–8, with Q196 and Q197 built and the battle by commands ([41](41_BATTLE_COMMANDS.md)).

| Profile | Reached the ending | Lv at the end | Game time | Potions used | Monster attacks for each of the hero's, F01–F08 |
|---|---|---|---|---|---|
| `beginner_50` | 5 of 8 (dead on F10, F15, F33) | 12–26 | 1:33 | 71 | 0.51 |
| `novice_60` | 7 of 8 (dead on F30) | 21–26 | 1:22 | 66 | 0.45 |
| `average_70` | 7 of 8 (dead on F15) | 15–26 | 0:58 | 48 | 0.35 |
| `skilled_80` | 8 of 8 | 25 | 0:51 | 47 | 0.29 |
| `expert_90` | 8 of 8 | 24–26 | 0:44 | 43 | 0.23 |
| `master_100` | 8 of 8 | 23–25 | 0:39 | 43 | 0.19 |
| `ramp_50_70` | 7 of 8 (dead on F15) | 15–26 | 1:07 | 52 | 0.45 |

- **The gap between monster attacks is 1.5** (`attackGapScale`, it was 2.0). Compared with other gaps (seeds 5–12):

| Gap | 50 % | 60 % | 70 % | 80 % | 50 → 70 % |
|---|---|---|---|---|---|
| 2.0 | 7 of 8 | 6 | 8 | 8 | 8 |
| **1.5** | **4 of 8** | **8** | **8** | **8** | **8** |
| 1.25 | 3 of 8 | 5 | 7 | 8 | 7 |
| 1.0 | 4 of 8 | 7 | 8 | 8 | 5 |

  Eight runs leave some chance in these numbers: a difference of one or two is not a real one. At 1.5 the 70 % player is under the same pressure as in the old battle (0.35 against 0.34).
- **Potions carry the weak player.** The 50 % player used to die on F07–F09 every time. Most of the change is the pilot's: it now drinks, 71 potions a run, and the tower gives enough of them. **Q265 (the owner, 2026-12-24: Claude's recommendation):** no change until the owner has played it. If it is too easy: after one potion, none for 3 turns.
- **Q200:** the learning player gets through (7 of 8), so F07–F09 stay as they are.
- **Q201:** even with no fight skipped (detour 1.0, 6 runs) the 70 % hero ends at Lv 27, where the line is 28–32. **Q266 (the owner, 2026-12-24: Claude's recommendation):** the line comes down, the EXP stays. `balance_targets.json` `"level"` is now end 43, power 0.68 (was 50, 0.75): F13 Lv 12–16, F35 Lv 25–29. Only the report reads it.

## 14. After the weapons' own attributes (2026-12-28)

Q310: wand and staff hit by INT alone, daggers by STR and AGI, bows by STR and DEX ([03](03_PLAYER_MENU.md) §13). Seeds 1–6, before and after:

| Profile | Reached the ending before | After |
|---|---|---|
| `beginner_50` | 2 of 6 (dead on F22, F25, F27, F31) | 3 of 6 (dead on F25, F30, F32) |
| `average_70` | 4 of 6 (dead on F08, F35) | 6 of 6 |
| `master_100` | 6 of 6, 44–47 min | 6 of 6, 44–47 min |

- **No number was changed.** A difference of one or two runs in six is chance; nothing got clearly harder or easier.
- **Not measured:** auto-play places no attribute points and does not pick a staff or daggers, so a hero built for one weapon still has to be tried by hand.
