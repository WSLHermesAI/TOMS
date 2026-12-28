# 38. A second tower with Diablo-like mazes (2026-12-21)

中文：[zh_TW/38_DUNGEON_TOWER.md](zh_TW/38_DUNGEON_TOWER.md).

The owner, 2026-12-21: "now I would like to have a new magic tower but I donnt want it make a square maze, I want it to
have diablo like maze for new magic tower, can you make a plan for this".

**Status: D1 to D4 built on 2026-12-21** (the mazes, smooth walls, the turned camera, 8 directions; packs that chase, rows of
fights, elites, chests, the treasure room; then the tower itself, on the main screen: §8c). D5 (balance) and D6 (loot) are a
plan: each starts on the owner's word. The owner answered every question the same day (§9). The story tower and its floors do not change.

## 1. The idea in short

- **The mazes are made by the game,** not by hand: halls, catacombs and caves, shaped by parameters in a file.
- **Two kinds of map:** a tower with a **new maze every climb**, and **story maps**: a maze kept as a file, always the same,
  with story events placed in it (§5b).
- **Nothing looks square:** walls curve and run at an angle, and the camera is turned 45° as in Diablo.
- **Underneath, the floor stays a grid of tiles.** Only its shape, its walls' look and the camera change. The fog, the
  mini map, the saves, the click-to-walk, auto-play and the battles all work on tiles, so they can be kept.
- **It is a place to fight and find loot:** packs of monsters, elites, chests, a boss every few floors. This fits your
  answer to Q31 (a mode with no story, many monsters, stronger higher up).

![Today's floor and three generated shapes](dungeon/maze_shapes_2026-12-21.png)

The first picture is today's F30. The other three were made by a small trial program with real mazes of 64 × 64 tiles,
drawn simply, not with the game's art. Blue: the start. Gold: the way up. Red: monsters. Yellow: chests.

## 2. Why today's floors look square

| Cause | Today | In the new tower |
|---|---|---|
| The map | drawn by hand on a grid; straight walls, one or two tiles wide passages | generated; rooms of any shape, passages that wander |
| The outline | the whole rectangle is filled with maze | the maze has its own outline; the rest is darkness |
| The walls' model | every wall tile is a cube (`floor_mesh.cpp`) | one smooth wall along the edge of the open ground |
| The camera | north is straight up, so every wall is level or upright on the screen | turned 45° |
| Steps | 4 directions | 8 directions |

## 3. Three shapes

| Shape | How it is made | How it plays |
|---|---|---|
| **A. Halls** | 12–16 big rooms (round, cut corners, crosses), joined by wide passages, plus some extra ones that make loops | big fights in the open, several ways round |
| **B. Catacombs** | 25–30 small rooms, narrow crooked tunnels, more loops | tight, easy to get lost, chests in dead ends |
| **C. Caves** | no rooms: random rock, smoothed until it becomes caves | open and winding, monsters from every side |

Each shape uses looks the game already has (castle and wood for halls; crypt and shadow for catacombs; cave, ice, lava
and crystal for caves), so no new art is needed to start.

### 3b. The parameters (`data/dungeon.json`)

A shape is a named list of parameters, so a new kind of maze needs no code. The first set, to be tuned in D1:

| Parameter | Halls | Catacombs | Caves | What it does |
|---|---|---|---|---|
| `type` | rooms | rooms | cave | which of the two ways of making it |
| `size` | 64 × 64 | 64 × 64 | 64 × 64 | the map's tiles |
| `rooms` | 12–16 | 25–30 | – | how many rooms |
| `roomSize` | 8–15 | 5–8 | – | a room's width and depth in tiles |
| `roomShapes` | cut, round, cross | round, cut, diamond | – | the shapes it may pick |
| `passageWidth` | 3 | 2 | 2 | how wide the passages are |
| `wander` | 0.5 | 1.5 | 0.8 | 0: straight passages; higher: more crooked |
| `loops` | 5 | 8 | – | extra passages: 0 is a pure maze with one way through |
| `rock` | – | – | 0.47 | how much rock a cave starts with: more is narrower |
| `smooth` | – | – | 6 | how many times a cave is smoothed |
| `look` | castle | crypt | cave | the floor's textures and light |
| `seed` | new each time | new each time | new each time | a fixed number always gives the same maze |

- **A floor names its shape** and can change any parameter, e.g. floor 7: caves with `size` 80 × 80.
- **The debug page has them as sliders** with a "make again" button and the seed, to try a maze and keep a good one.

- **What stands on a floor** has its own blocks in the same file: `packs`, `join`, `elites`, `chests`, `treasureRoom`,
  `spring`, `runner`. The file's `_doc` explains every number.

**Rules every maze must pass,** or it is made again:

- every open tile can be reached from the start;
- the way up is far from the start (at least 40 steps on a 64 × 64 floor);
- the open ground is between 25 % and 50 % of the map, so it is neither empty nor all corridor;
- the hero fits everywhere the grid says he can walk: a smoothed wall never covers a tile's middle.

## 4. What is on a floor

Built in D3; the event and the boss in D4.

| Thing | How many (to be tuned in data) | Where |
|---|---|---|
| **Packs** | 8–14, each one monster on the map and up to 4 in the fight | rooms; 3–5 are on the shortest way up |
| **Elites** | 1–2: a stronger pack with a named leader and a sure drop | far from the shortest way |
| **Chests** | 3–5 | dead ends and side rooms |
| **A locked treasure room** | 0–1; its key is on the same floor | never on the way up, so the hero cannot be stuck |
| **Spring, event, loot runner** | 0–1 of each | anywhere |
| **The boss** | one on every floor (§8f), in its own round hall | in front of the way up |

- **Monsters:** the ones the game already has, chosen by strength for the floor's depth. Deeper floors multiply HP, attack and gold,
  as the challenge chapters do (`hpX`, `atkX`, `goldX`).
- **Packs move:** they wander near their room, and come for the hero when he is close. The loot runner's logic
  (doc 31) already walks a monster by tiles. "Chase" is a new behaviour type beside it.
- **A fight stays the game's own battle:** touching a pack starts it, as today.

### 4b. Monsters too close: a sequence battle (Q228)

- When a fight starts, every other pack **near the hero** joins as the next fight, one after another, without going back
  to the map between them.
- **Near:** within 4 steps on foot, counted from the hero, so a pack behind a wall does not join. At most 4 fights in all,
  the nearest first. Both are in `data/dungeon.json`, `"join"` (`steps`, `max`).
- **It reuses the boss's sequence** (doc 25): the ladder on the left, the run to the next monster, HP kept, gold and EXP
  paid once at the end, with what the packs drop.
- **Before the fight** the packs that would join show a red "!" (when two or more are near), so the player can pull one away first. Since
  packs chase (above), standing still is a risk.
- **A loss** puts every pack of the row back, also those already beaten; in the tower it will end the climb as any death
  (D4). Winning clears every pack that joined.

### 4c. Equipment that grows with the monsters (Q231)

- **Item level:** a dropped weapon or armour takes the level of the monster that dropped it; its attributes grow with it.
- **Rarity:** normal, magic (1–2 bonuses), rare (3–4). Elites and bosses drop better ones.
- **Bonuses** are drawn from a list in data: attack, defence, HP, the six stats, resistances, magic. Each has a range that
  grows with the item level.
- **Each piece is its own thing:** the bag today keeps only an item's id, so two swords are the same. Every found piece
  needs its own level and bonuses in the bag and in the save. That is the largest part of D6.
- The game has 10 weapons and 3 armours; they are the base pieces, so more armour is worth adding in D6.

## 5. A climb

1. On the main screen the player picks **the new tower** and a starting floor (1, or any floor whose boss below is beaten: §8f).
   It has **10 floors** for now; the number is in data, and no end later when there are more monsters (Q227).
2. Each floor is made when he enters it. Inside one climb a floor stays the same, also after saving and loading.
3. A boss keeps the way up locked until it is beaten. After it he can go home with everything (menu > give up the climb), or
   go on.
4. Dying ends the climb by today's rules (half of the climb's gold and crystals lost). Giving up keeps all of it.
5. The next climb has new mazes. The deepest floor reached is kept as a record.

## 5b. The story maps (Q223, Q224)

- **Made by the same maker, then kept:** choose a good maze in the debug page, press "save as a stage", and it becomes a
  normal stage file (`<id>.stage.json`) with its wall style and camera in it.
- **Then edited by hand** in the stage editor: story events, people, doors, chests, the monsters' places. It never changes
  between climbs.
- **For now it is a test of what is possible:** one short story map, **M01, The Lost Lantern** (`data/stages/M01.json`): a girl
  by the stairs, a note at a cold campfire, a boss that hears footsteps, and her brother behind it. The real story comes later.

## 6. The camera and the controls

- **Camera:** the walking camera of today, turned 45°. Its tilt, distance and View size stay.
- **Arrow keys / WASD:** go the way they point on the screen. Two keys together go along the tiles' rows. When a wall blocks
  a slanted step, the hero slides along it instead of stopping.
- **No cutting corners:** a slanted step needs both tiles beside it to be open.
- **Click or tap to walk** works as today, with paths in 8 directions.
- **First person** is off in this tower at first: it turns by 90°, which does not suit curved walls.
- **The mini map** turns 45° too, so it matches the screen.

## 7. How it is built

| Part | What | New or changed |
|---|---|---|
| `cMazeMaker` | makes a maze from a shape, a size and a seed; the same seed gives the same maze on every platform | new object, `src/core/game/systems/dungeon/` |
| `cMazeFiller` | puts packs, chests, keys, stairs and the boss on it | new object |
| `cDungeonRun` | the climb: its seed, floor, record, and the numbers for each depth | new object |
| `data/dungeon.json` | shapes, sizes, counts, monsters by depth, multipliers, looks | new file |
| The stage loader | reads a stage from a file; also from memory, as the maker gives it in the same form | small change (`f_ParseStage`) |
| `floor_mesh.cpp` | a second wall style, `smooth`: a wall that follows the open ground's edge | new style; today's stays the default |
| The walking camera, the mover, the path finder, auto-play | a camera angle; 8 directions, only where the floor asks for it | changed |
| The save | the made floor itself (its tiles and things), not only the seed, so an update of the maker cannot change a saved climb | new part |
| The stage editor | opens a made maze, to look at one from any seed | later |

**Size and speed:** a 128 × 128 test floor drew in about 0.5 ms on this PC (doc 24 §8.2), so 64 × 64 is no problem
there. The smooth walls have more triangles, and phones and the web are not measured. Both are checked in step 2.

## 8. The steps

Each step ends with something you can try.

| Step | What | You can try |
|---|---|---|
| **D1. The mazes** | `cMazeMaker` with the three shapes, their parameters (§3b) and the rules of §3; the debug page's sliders; its unit test makes 1,000 mazes of each shape and checks every rule | walk a generated floor from the debug page, still with cube walls |
| **D2. Not square** | smooth walls, the camera at 45°, 8 directions, the mini map turned | the new look: the moment to judge whether it feels like Diablo |
| **D3. Alive** | `cMazeFiller`: packs that wander and chase, elites, chests, the treasure room; the sequence battle (§4b) | a full floor to clear |
| **D4. The tower** | the main screen entry, floor after floor, 10 floors with 2 bosses, the record, saving inside a climb; one story map (§5b) | the whole loop |
| **D5. Balance** | auto-play climbs it many times; its results set the counts and multipliers | tuned difficulty |
| **D6. Loot** | equipment with an item level and random bonuses (§4c) | a reason to go again |

**I suggest stopping after D2 to look at it together,** before the content is made on top.

### 8b. Trying D1, D2 and D3

1. In a game, on any floor: ≡ > System > **Debug: gameplay**, part **Random maze**.
2. Choose halls, catacombs or caves, then **Make a new one and walk it**. The sliders are the parameters of §3b; **This seed
   again** makes the same maze with them; **Numbers back to dungeon.json** undoes them.
3. Walk with the arrows (two together: a slanted step) or a click. An arrow goes that way on the **screen**, so one arrow is
   a slanted step on the map. He never cuts a wall's corner.
4. **Back to the tower**, or either stair, returns to the floor you came from.
5. **Packs:** 8–14, each one monster on the map with up to 2 more in its fight. They wander near their place, come for the hero
   once he is within 5 steps, start the fight when they reach him, and give up when he is more than 9 steps away. He walks
   faster than they do, so he can get away.
6. **A row of fights** (§4b): two or more packs within 4 steps of him show a **red "!"** (red on the mini map too). A fight that
   starts then takes them all, one after another. The pay comes once, after the last. If he loses, all of them are back.
7. **Elites** (1–2): a head taller, with a **gold crown** and a name ("Ironjaw the Shadow Bat"); 2.5 times the HP, 3 times the
   gold and EXP, and one good item for sure.
8. **Chests** (3–5, off the way) open without a key. **The treasure room** (in about half the mazes) is behind a locked door: its
   Vault Key lies on the same floor, off the way. Some mazes have a mana spring, or a loot runner to catch.
9. **The sliders** set all of these, and **Monsters of floor** whose monsters come (0: the floor you came from; 1–70: any floor
   of the tower, for harder ones).
10. **Nothing in there counts:** each maze starts at full HP and its fights cost no stamina; a loss starts the same maze again (half HP). On
   leaving, the hero is as he was before: HP, gold, EXP, items, quests, cards, the climb.

The page also has sliders for a random event and for a boss's hall, and **Save as a stage** (§5b): the maze as it stands goes to
`assets/data/stages/maze_<shape>_<seed>.json`. The first-person view is off in a maze. A maze's numbers are kept by writing them in `data/dungeon.json`.

| What | Where |
|---|---|
| The mazes: `cMazeMaker` | `src/core/game/systems/dungeon/maze_maker.*` |
| The walls' line: `f_WallOutline` | `systems/dungeon/wall_outline.*`, drawn by `src/game/src/floor_mesh.cpp` |
| What stands on a maze: `cMazeFiller`; `dungeon.json` `"packs"`, `"join"`, `"elites"`, `"chests"`, `"treasureRoom"`, `"spring"`, `"runner"` | `systems/dungeon/maze_filler.*`, `maze_filler/maze_places.*` (off the way or on it; the treasure room cut into the rock) |
| Chasing: the behaviour type `"chase"` (`packChase`; `packWander` never chases) | `systems/floor/run_away.*`, `monster_behaviors.json` |
| Rows of fights: a stage's `"join"`, `cFloorRules::f_PacksNear`, `cBattleSystem::f_StartPacks` | `floor_rules_behaviors.cpp`, `battle_system_gauntlet.cpp` |
| Elites: a stage object's `"elite"`, `cFloorRules::f_FoeOf` | `floor_rules.cpp`; the crown and the red "!": `map_kinds.cpp` |
| A floor's own chests: a stage's `"chests"`, `cChestBook::f_SetFloor` | `chest_book.*`, `floor_rules_chests.cpp` |
| The run kept and put back: `sMazeVisit` | `core/state/maze_visit.h`, `game_dungeon.cpp` |
| The debug rows: `cMazeLab` | `systems/dungeon/maze_lab.*` |
| A stage's `"view"`: `cameraYaw`, `wallStyle` | `stage.h`; a floor without it is as before |
| Tests | `maze_maker_test`, `maze_filler_test`, `wall_outline_test`, scenarios `walk_maze_halls`, `walk_maze_caves`, `walk_maze_fight` (an elite comes for him), `walk_maze_join`, `walk_maze_join_lost`, `walk_maze_vault`, `walk_maze_leave` (field `"maze"`: shape, seed) |

### 8c. Playing the tower (D4)

1. Main screen > **Challenge the tower** > **The Dungeon Tower**. Its starts: **from floor 1**, **from floors 2 to 10** (each after
   the boss of the floor below: §8f) and **the story, The Lost Lantern**. The first row shows the record, the deepest floor reached.
2. 10 floors: halls, catacombs and caves in turn. The monsters are those of the story tower's floors 1 to 18, rising floor by
   floor; no extra HP or attack yet (D5 sets those numbers).
3. **Every floor** ends in a round hall with its boss (§8f). The stair behind it is locked while it stands.
   Its fight is the boss's sequence of the story tower.
4. **0–1 random event** a floor: a blood altar (HP for a gem, or a prayer for HP), a wounded traveller (a potion or some HP for a
   reward), an old pack (gold or a potion).
5. **Saving:** a save inside a climb keeps the floors made so far, what was beaten and opened, the tile and the climb's numbers.
   Loading it goes on from there. A new climb makes every maze new.
6. A fight costs 1 stamina; a row of fights costs it once.

| To change | Where in `data/dungeon.json` |
|---|---|
| How many floors; each one's shape, monsters, boss, `bossNumbers`, guards, `hpX`, `atkX`, `goldX` | `"tower"` `"floors"` (one entry a floor) |
| A fight's stamina, the size of the boss's hall, the floors' names | `"tower"` `"stamina"`, `"hall"`, `"floorName"` |
| The random events | `"events"`; the events are in `data/events/dungeon/`, their words in `data/dialogue/d_*.json` |
| The tower's starts on the main screen | `data/tower_run.json`, story `dungeon` (`"fromFloor"`, `"list"`) |

| What | Where |
|---|---|
| The climb: `cDungeonRun` (floors, seed, record, its part of the save) | `systems/dungeon/dungeon_run.*` |
| The game's side: a made floor as a file, the numbers on arrival | `core/game_dungeon.cpp` |
| A climb begun, a boss beaten | `story_system_tower.cpp` (`f_BeginDungeon`, `f_DungeonBossBeaten`) |
| The locked way up: a stage's `"boss"` | `cFloorRules::f_StairGuard` |
| Tests | `dungeon_run_test` (40 climbs, every floor), scenarios `walk_dungeon_floor`, `walk_dungeon_boss`, `walk_dungeon_first_boss`, `walk_dungeon_saved`, `walk_dungeon_story`, `main_dungeon` (fields of `"climb"`: `seed`, `floor`, `at`; acts `takeStairs:1`, `reloadRun`) |

**Not there yet:** the numbers are not balanced (D5), and equipment does not grow with the floors (D6).

**Risks:**

- **Getting lost.** Curved mazes are harder to read. The mini map, the green walked tiles and the badge to an opened stair
  help; if not enough, the way up can be marked once seen.
- **The battle breaks the flow.** In Diablo the fight is on the map; here it changes to the battle scene. With 8–14 packs a
  floor, a fight must be short. D5 measures it.
- **Stamina.** A fight costs 1 and the maximum is 60, so clearing five floors fully would use nearly all of it. The cost is in
  `data/dungeon.json` (`"tower"` `"stamina"`, 1). A row of fights costs it once, as a boss's sequence does.

### 8d. Five themes: the first five floors (2026-12-28)

The owner: "I would like to have different theme for the dungeon tower: volcano, ocean, river side, cave, sky high".

| Floor | Theme (`look`) | What it looks like | Its fights' place and music |
|---|---|---|---|
| 1 | Volcano (`volcano`) | black rock in a sea of lava, basalt columns, small volcanoes | the lava place; the desert music |
| 2 | Ocean (`ocean`) | a sand beach in a blue sea, corals, shells, palm isles, boats, whales | its own: a beach with palms, corals and an old boat; the village music |
| 3 | Riverside (`river`) | a meadow between river arms, reeds, lilies, isles with trees | the forest's |
| 4 | Cave (`cavern`) | blue rock walls, glowing mushrooms, crystals, stalagmites (now a cave's shape, it was halls) | the cave's |
| 5 | Sky High (`sky`) | white marble above the clouds, floating isles, balloons; the boss's hall too | its own: a marble terrace above the clouds; the crystal music |

- **No walls on 1, 2, 3 and 5.** The ground ends in a cliff down to the lava, the water or the clouds, along the same line a
  smooth wall would stand on (`wall_outline.h`); he walks exactly the same tiles. There are no pools on these floors: lava, water and
  clouds are never walked on. The cave keeps its walls.
- **Only the picture changes**, but for floor 4's shape. Monsters, chests, bosses and saves are as before; a climb already
  saved keeps its old floors, and a new climb has the themes.
- **The fog still hides what he has not come near**, so the far isles are seen a few at a time.

| What | Where |
|---|---|
| A floor's theme and name | `data/dungeon.json` `"tower"` `"floors"`: `look`, `name` (left out: its shape's) |
| A theme's light, fog colour and `groundRepeat` | `data/stage3d.json` `"looks"` |
| Its sea, cliff and small things | `data/stage3d.json` `"scenery"` `"looks"`: `sea`, `shoreDrop` (metres; none: walls), `mazeThings`, `shoreThings`, `farThings`, `openThings` and their shares |
| Its pictures | `python tools/stage3d/paint_looks.py volcano` (ComfyUI) |
| Its small models, the clouds' picture | `python tools/stage3d/make_scenery.py` |
| The ground's edge and the sea between | `src/game/src/floor_shore.*` |

The small things outside the camera's view are not drawn (`cBattleStage::f_ChoosePlaces`): floor 2 went from 2.2 to 0.44 million
triangles a frame.

### 8e. Five more themes: floors 6 to 10 (2026-12-28)

| Floor | Theme (`look`) | What it looks like | Its fights' place and music |
|---|---|---|---|
| 6 | Snowfield (`snow`) | snow and ice floes in a cold sea, snowy firs, snowmen, igloos | the ice place |
| 7 | Desert (`desert`) | sandstone halls in a sea of dunes, cactuses, palms, ruins | the sand place |
| 8 | Maple Wood (`maple`) | red and golden trees, fallen leaves, water around (now a cave's shape, it was catacombs) | the forest's |
| 9 | Moonlit Graveyard (`grave`) | graves, lanterns and bare trees in blue mist (now catacombs, it was a cave) | the crypt's |
| 10 | Sea of Stars (`starsea`) | a floor among the stars, planets, crystals; the boss's hall too | the crystal place |

- Made as §8d's: 22 more small models and the seas of dunes, mist and stars by `make_scenery.py`, five painted looks by `paint_looks.py`.
- The fights use places that were there already; these five have none of their own.
- **Test:** `scenario.walk_dungeon_themes` starts a climb on floor 10.

### 8f. A boss for every theme (2026-12-28)

The owner: "each theme please add a boss for unlock next stage". The way up of every floor is shut until its boss is beaten; beaten once, a climb
may also start on the next floor.

| Floor | Theme | Boss | HP / ATK / DEF here |
|---|---|---|---|
| 1 | Volcano | Hearthound | 22 / 14 / 19 |
| 2 | Ocean | Cragtortle | 52 / 24 / 41 |
| 3 | Riverside | Fungolem | 90 / 41 / 64 |
| 4 | Cave | The Bat Matron | 110 / 46 / 66 |
| 5 | Sky High | Astrowl | 182 / 60 / 82 |
| 6 | Snowfield | Glacibear | 300 / 70 / 90 |
| 7 | Desert | Sphinxie | 340 / 76 / 103 |
| 8 | Maple Wood | Hivebear | 400 / 90 / 125 |
| 9 | Moonlit Graveyard | Gravewarden | 460 / 104 / 146 |
| 10 | Sea of Stars | Chronoknight | 560 / 114 / 190 |

- The bosses are ones the game had, in 3D, chosen for the theme. **Their numbers are this tower's own** (`bossNumbers`), so that they rise floor by
  floor; in the story tower they keep theirs (`data/enemies.json`). The numbers follow the monsters of each floor; they are not measured yet (D5).
- The fight is the boss's sequence: three fights with the floor's monsters, then the boss.
- A climb saved before this keeps its old floors, so its floors without a boss stay open.
- A record made before this opens nothing by itself: floors 2 to 5 open as their bosses are beaten; floor 6 stays open for who had beaten floor 5's.
- On the main screen the list of starts scrolls, and a story with more than 8 rows shows only their names on the tower.

| To change | Where |
|---|---|
| A floor's boss and its numbers | `data/dungeon.json` `"tower"` `"floors"`: `boss`, `bossNumbers` (`hp`, `atk`, `def`, `exp`, `gold`; one left out is `enemies.json`'s) |
| Which floors a climb may start on | `data/tower_run.json`, story `dungeon`: `"fromFloor"`, `"after"`: `d_boss_NN` |

**Test:** `scenario.walk_dungeon_first_boss` (locked, beaten, up to floor 2).

## 9. The questions, answered (2026-12-21)

| Question | Default | Yours | Answer |
|---|---|---|---|
| **Q223 What is this tower for?** The no-story mode of your Q31 answer (opens after the story tower), or a second story tower? | Not built; waits for you | the Q31 mode; while it is being made, open from the debug page | **both**; for now only to test what is possible |
| **Q224 A new maze each climb, or fixed mazes made once?** | Not built; waits for you | new each climb, unchanged inside one climb | **both are required**: a map new every time, and a fixed map with story content (§5b) |
| **Q225 The camera:** turned 45° as in Diablo with 8 directions, or north up as today? | north up, 4 directions | turned 45°, 8 directions, only in this tower | **45°, 8 directions** |
| **Q226 Which shapes:** halls, catacombs, caves, or all three? | Not built; waits for you | all three, changing every 5 floors | **parameters** to generate the map from (§3b) |
| **Q227 How high?** A fixed number of floors, or no end? | Not built; waits for you | no end, a boss every 5 floors, home possible after each boss | **10 floors** for now, for lack of monsters; maybe no end later |
| **Q228 The fights:** touching a pack opens the battle scene as today, or real-time fighting on the map as in Diablo? | the battle scene | the battle scene: real-time fighting would be a second battle system | **the battle scene**; monsters too close to the player join as a **sequence battle**, not one by one (§4b) |
| **Q229 Stamina here:** 1 a fight as in the story tower, less, or none? | 1 a fight | 1 a fight, only for packs; tune it in D5 | **1 for now, adjustable in the file** |
| **Q230 Keys and doors:** only for side treasure rooms, or also on the way up, as in a classic magic tower? | Not built; waits for you | only side rooms, so a random maze can never lock the hero in | **never blocking the way** |
| **Q231 Random gear:** should found gear have random bonuses, as in Diablo? It touches Q33 (set bonuses). | items as today | yes, but as the last step (D6) | **yes, like Diablo**: as the monsters' level rises, the equipment's attributes rise too (§4c) |
