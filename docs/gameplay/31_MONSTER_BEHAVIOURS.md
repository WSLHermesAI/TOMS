# 31 — Monster behaviours on the floor: the run-away treasure carrier

The owner, 2026-12-03: "make a run away behavior for monster's AI behavior (now only idle) on stage, I wanna make a
monster carry a treasure box, and this monster is going to some where away from the player, so player is possible to
see a ? icon on the mini map, and the monster is going from A to B randomly sometimes, once player close monster is going
away from the player, this make player wanna chase this monster, make randomly walking around a area and run away speed
and timing as adjust able parameters in monster behavior file data, and if monster has this behavior just field
Behavior to the name".

Built the same day, on Windows.

## 1. What the player sees

- **The loot runner** (`loot_runner`, 搬寶小鬼) stands in F02's open hall with a **treasure box held over its head**.
- **It wanders.** Now and then it walks from where it is to a random tile of its area (3 tiles each way round its home),
  waits, and walks again.
- **It runs.** Once the hero is 4 steps away or nearer (steps round the walls, not a straight line), it runs from him,
  faster than it wanders. It always takes the free tile beside it that is farthest from him. It never steps toward him.
  Among equal tiles, it picks the one with more ways on, so it is less likely to run into a dead end.
- **It can be caught.** The hero's held step (110 ms) is faster than its run (190 ms). It also tires: after 5 s of
  running it stops for 1.4 s to catch its breath. Cornered in a dead end, it stays where it is. Bumping into it starts
  the fight as with any monster.
- **It calms down.** Once the hero is more than 7 steps away, and it has run for at least 1.5 s, it stops running. Its
  area is then round the place where it stopped (`newHome`).
- **The mini map shows it.** It has two crossed swords like every monster. Its behaviour has `"miniMap": "always"`, so its
  mark shows in the mini map's range even on tiles the hero has not seen yet. That is the hint to go after it.
- **Its treasure.** It is weak (HP 30) and its drops are generous: an attack gem and a red potion (chance 1.0), star dust
  (0.5), and 40 gold.
- **In 3D it moves smoothly.** It is drawn eased from tile to tile with a small hop at each step, and its shadow goes
  with it. The box sways as it steps.
- **Everything waits while a battle, a talk or a menu is open.**

## 2. The data

### 2.1 A monster takes a behaviour by name

- In its `enemies.json` record: `"behavior": "runAway"`.
- On one placed monster, in the stage file's object: `objects."x,y".behavior`. This wins over the record.
- A monster with neither stands still, as before.
- A name the behaviour file does not have is logged, and the monster stands still.

### 2.2 `assets/data/monster_behaviors.json`

It has the resource key `data.monster_behaviors`. Each entry under `"behaviors"` is a name with its numbers. Its
`"type"` says which brain it uses; `"runAway"` (the table below) or `"chase"` (§2.3). Several names can share a type with different
numbers (for example a faster `"runAwayQuick"`).

| Field | In the file | What it does |
|---|---|---|
| `areaRadius` | 3 | how many tiles each way round its home it wanders; 0: it only waits |
| `wanderStepMs` | 650 | a tile's time while wandering |
| `pauseMs` | [1200, 3500] | how long it waits between two walks, picked at random between the two; one number = always that |
| `fleeWithin` | 4 | the hero this many steps away or nearer: it runs |
| `fleeStepMs` | 190 | a tile's time while running (the hero's held step is 110) |
| `fleeAtLeastMs` | 1500 | once it runs, it runs at least this long |
| `calmBeyond` | 7 | then it calms down once the hero is more steps away than this (never less than `fleeWithin`) |
| `tiredAfterMs` | 5000 | after running this long without a stop it rests; 0: it never tires |
| `restMs` | 1400 | how long it rests (it stands still: the moment to catch it) |
| `newHome` | true | after running, its area is round where it stopped; false: it walks back to its old area |
| `miniMap` | `"always"` | `"always"`: its mark shows bright in the mini map's range even unseen; `"seen"`: as any monster |
| `carry` | `"chest"` | `"chest"`: a treasure box over its head, drawn in flat colours; `""`: nothing |
| `hop` | 0.12 | how high it bounces at each step, in tiles |

### 2.3 The type `"chase"` (2026-12-21)

The packs of the dungeon tower's mazes ([38](38_DUNGEON_TOWER.md) §4). It wanders as above (`areaRadius`, `wanderStepMs`,
`pauseMs`, `miniMap`, `hop`), and comes for the hero:

| Field | `packChase` | What it does |
|---|---|---|
| `chaseWithin` | 5 | the hero this many steps away or nearer: it comes; when it reaches him the fight starts |
| `chaseStepMs` | 280 | a tile's time while it comes |
| `giveUpBeyond` | 9 | he is more steps away than this: it gives up |
| `restMs` | 1500 | how long it then leaves him alone |

### 2.4 What it gives

What it gives when caught is its `enemies.json` record's `drops` and `gold`, as for any monster.

## 3. The code

- `src/core/game/systems/floor/run_away.h/.cpp`: the brain, pure logic.
  - `RunAwayParams` holds the numbers, and `f_RunAwayBehaviorsFromJson` reads the file.
  - `RunAway` is the brain: its modes are pause, wander, flee and rest. `f_Update(dt, grid, player)` runs it on the
    clock.
  - The floor comes in through `BehaviorGrid`: `f_Open` says where the hero can walk (the steps between them) and
    `f_Free` says where the monster may step. A tile is not free if it is the hero's tile, a stair, or a door, or if
    something else stands on it.
  - It is seeded from the floor id and the entity, so the same floor plays out the same way in tests and replays.
  - Tested by `unit.run_away_test`.
- `src/core/game/core/game_behaviors.cpp`: the game side.
  - `Game::f_LoadBehaviors` reads the file when the assets load, and `f_StartBehaviors` makes one brain per monster
    when a floor loads.
  - `f_UpdateBehaviors` runs every frame unless something modal is open, and moves each entity with its brain.
  - The drawing helpers are `f_BehaviorDrawOffset`, `f_BehaviorHop` and `f_DrawCarried` (the box).
- Drawing:
  - `MonsterObject::f_Rect` / `f_Render` (`map_objects.cpp`) draw the eased place, the hop and the box.
  - `Game::f_Walk3DShadows` moves the shadow with it.
  - `Game::f_DrawMiniMap` handles `"miniMap": "always"`.
- **Untextured quads in 3D:** `GltfRenderer` now draws a flat-colour quad with no texture **unlit**, in its own
  colours. Lit, the sprites' glow (an emissive with no texture to shape it) washed every flat colour to one grey.
- **Its saved status:** a monster that moved keeps its home tile's status key (`Entity::m_iHomeX/Y`,
  `Game::f_StatusKeyAt`), so one beaten after running away stays beaten. The loot runner also has a stage-editor uid
  (`o19`).
- **Its place is not saved.** A saved game or a floor entered again starts it at its home tile, as the turn-based
  roamers (`roamer.h`) are.
- Big monsters (2 × 2) are left out: they have the roamer.
- Names: the fields are in `field_keys.h`. `game_names.h` has `toms::behavior`, `behavior_mode`, `mini_map_show`,
  `carry` and `key_prefix::g_pszMonster`. The code's old `"monster:"` strings now use the constant.

## 4. Tests

- `unit.run_away_test`:
  - the file is read (defaults, an unknown type skipped);
  - wandering: it stays in its area, never stands on a wall, and steps at `wanderStepMs`;
  - the drawing is eased between tiles;
  - fleeing: it runs at `fleeStepMs` and calms down far away;
  - a corridor chase: it never steps toward the hero, and he catches it at the dead end;
  - resting: it does not move while it rests, for `restMs`;
  - the same seed gives the same walk.
- `scenario.walk_run_away`: F02, the hero three steps from the loot runner. After 70 frames it is running, has taken
  3 or more steps, and is more than 3 steps away (`"expect": {"runAway": {"mode", "minSteps", "fartherThan"}}`).
- `tools/test_select.py` picks both for `run_away*`, `game_behaviors.cpp`, `monster_behaviors.json` and the scenario.

## 5. Open

- Only F02 has a loot runner. Say which floors should have one (or a stage file's object can give any monster
  `"behavior": "runAway"`).
- Its picture is the sprout imp's for now. A sprite of its own (a little thief with a sack) is not made.
