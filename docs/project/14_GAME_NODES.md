# 14. The game as a tree of nodes

> 中文版：[zh_TW/14_GAME_NODES.md](zh_TW/14_GAME_NODES.md)

The owner (2026-12-07): "game.h is too long ... make each object control its own thing, e.g. a battle manager has the
combat system inside and the resources shown on the screen ... in the main UI it's a node, and this node has to load
all the necessary resources, and after changing the node this node should know to discard all resources, or keep them if
this node is switched often; the stage walking should be a node too, and this node has 2D and 3D behaviour and shares
the player and monsters for the 2D and 3D views ... battle system and UI system all should have their own node, and a
node can be parent or sibling depending on the game play."

This document is the plan and the record of that move. It extends [12_CPP_NAMING.md](12_CPP_NAMING.md) §8 (a feature
is its own object): a part of play is a **node** that owns its systems, its state and its resources.

## 1. The tree

```
game                    cGame: the root. The player, the run, the save, the data tables every node reads.
  title                 the title screen
  main                  the main screen outside the tower                         cMainScreenNode (built)
  stage                 walking a floor: the floor, the hero, its monsters,
                        shared by its 2D view and its 3D view                     cStageNode (its state; its code still in cGame)
    battle              a fight on that floor: the combat system, the fighters,
                        the attack beat, the battle UI and art                     cBattleNode (its state and art; its code still in cGame)
    (menu, dialogue, store: overlays, siblings of battle)                       (to come)
```

- **Parent or sibling:** the battle is a **child** of the stage: the floor stays loaded under a fight, and a fight ends
  back on it. The title, the main screen and the stage are **siblings**: switching to one closes the others. An overlay
  (the player menu, a dialogue, the store) is a sibling of the battle under the stage: both can be open.
- **The root is cGame:** what every node needs (the player's numbers, the run's flags, the audio, the text, the item and
  monster tables) stays there and is handed in. When all the nodes are built, cGame only makes them, feeds them and
  answers them.

## 2. A node's life

`toms::cGameNode` (`src/core/game/nodes/game_node.h`); `toms::cNodeTree` opens and closes them.

| Step | What happens |
|---|---|
| made | once, with the game, by its parent; never made again per floor or per fight |
| enter | the first time (or after it let its resources go): `f_OnLoad` takes its resources and holds each one (`f_Hold`); then `f_OnEnter` |
| update | `f_OnUpdate` each frame, then each active child |
| leave | its active children leave first; `f_OnLeave`; a **Discard** node then lets its resources go, a **Keep** node keeps them |
| unload | on request (a new floor, low memory), even a Keep node lets them go |

- **Discard or keep:** each node says which (`eNodeKeep`). The main screen discards (it is left for a whole climb);
  the stage and the battle keep (a battle comes and goes many times on a floor).
- **Resources are held, not copied:** a node holds the resource manager's `shared_ptr`s
  ([engine 12](../engine/12_RESOURCE_MANAGER.md)). When a node lets them go, the tree calls the game's release
  (`cResourceManager::f_ReleaseUnused`): what no node (and no other holder) keeps is freed at once. A resource two
  nodes use (the hero's atlas, in the stage and the battle) stays while either holds it.
- **Switch, open, close:** `f_Switch(node)` keeps only the node's line from the root open (title → main → stage);
  `f_Open(node)` opens it and its parents and leaves its siblings as they are (an overlay, a battle);
  `f_Close(node)` closes it and the nodes below it.

## 3. Data in, events out

A node never reaches into cGame (12 §8). What it shows and decides with comes in as a parameter, and what the player
asked for goes out as an event the game answers:

```cpp
m_oMain.f_Event(l_strName, l_iArg, f_MainFrame());   // a button, with what the screen shows now
m_oMain.f_BuildUi(f_MainFrame(), l_oUi.m_oMain);
// its actions: StartClimb(chapter), OpenBag, OpenQuests, OpenShop, Village(row), Upgrade(row), Notice, Sound
m_oMain.f_SetOnAction([this](const toms::sMainAction& l_oA) { f_OnMainAction(l_oA); });
```

## 4. Built (2026-12-07)

| Part | Where | What moved |
|---|---|---|
| The node and the tree | `nodes/game_node.h/.cpp`, `unit.game_node_test` | enter / leave / update, Discard or Keep, what it holds, switch / open / close, the active paths |
| The main screen | `nodes/main_screen_node.h/.cpp`, `unit.main_screen_node_test` | its panels (stories, chapters, village, smith), the story shown, "challenge it?", its buttons, its UI; out of cGame: `m_bMainOpen`, `m_iMainPanel`, `m_strMainConfirm`, `m_strMainStory`, `f_MainStory` and most of `f_MainEvent` / `f_FillMainUi` |
| The battle, step 1: its state and art | `nodes/battle_node.h/.cpp`, `nodes/battle_state.h`, `unit.battle_node_test` | the node owns `sCombatState` (and `sEnemyInst`, cut from game.h into battle_state.h), the combat system, the attack beat, the special moves, the cell rules, the touch settings; it holds its art: the battle's particle file (`f_LoadFx`: asked for once, again after a download, `f_RetryFx`) and the backdrop (`f_SetBackdrop`), let go when it is unloaded |
| The stage, step 1: its state | `nodes/stage_node.h/.cpp`, `unit.stage_node_test` | the node owns the floor (`sStage`), its map objects (`cMapFloor`), the roamers and run-aways, the fog and walked tiles of every floor of the run, the 3D view's settings (`sStage3DView`, was `cGame::sStage3DView`), the mini map and the first-person pad |
| The tree in cGame | `game.h` (`m_oNodes`, `m_oTitleNode`, `m_oMain`, `m_oStage`, `m_oBattle`), `game_tower.cpp` | made with the game, first among cGame's members; `f_OpenMainScreen` switches to the main screen; title, stage and battle follow the game's state each frame (`f_SyncNodes`) |

The climb's tally and the no-stamina box stay with the climb (they show over the floor too). The village's and the
smith's rows are built by the game (`f_VillageRows`, `f_SmithRows`) and handed in; the smith becomes its own object
when it is next changed.

**Step 1 and step 2.** In step 1 (built) a node owns the state, the systems and the art; cGame keeps a reference with
the old name to each (`sCombatState& m_oCs = m_oBattle.f_State();`), so the battle's and the floor's functions still
work unchanged in game_combat*.cpp and game_walk3d.cpp. game.h went from 2,250 to 1,943 lines. In step 2 (§5) those
functions move into the node, and the references go.

## 5. Next, in order

Steps 1 and 2 have done their step 1 (§4: the state); what is left is their functions. Each step moves one node's state and functions out of cGame, with its unit test and its scenarios run, and builds
before the next.

| # | Node | What moves into it | Size in cGame today |
|---|---|---|---|
| 1 | **battle** (`cBattleNode`) | `sCombatState`, the combat system, the attack beat, the fighters (2D / 3D), the battle's rules and art (its backdrop, the monsters' rigs: held, kept between fights), the touch plays, skills, the battle UI (`f_TouchPlayUi`, the battle part of `f_BuildUiState`) | game_combat*.cpp, game_skills, game_moment, game_gauntlet: ~3,000 lines |
| 2 | **stage** (`cStageNode`) | the floor (`m_oSt`, its map objects), the hero's place and its monsters shared by a 2D view and a 3D view (`cWalkView2D`, `cWalkView3D`), fog, mini map, behaviours, the floor's resources | game_walk3d, game_scene_draw, game_behaviors, map_objects: ~1,700 lines |
| 3 | **title** (`cTitleNode`) | `cTitleScreen` and its glue | game_title_glue: ~220 lines |
| 4 | **overlays** | the player menu, the store, a dialogue: each a node under the stage | game_player_menu, game_store, game_story: ~2,200 lines |
| 5 | **the UI** | `f_BuildUiState` (677 lines) split: each node builds its own part of `sUiState` | game_ui |

The floor's objects (`cMapObject` and its kinds) are friends of cGame today and reach into it; in step 2 they get the
stage node's data instead.

## 6. Questions

| Question | Default | Yours | Answer |
|---|---|---|---|
| **The order of the moves (§5):** battle first, then the stage? | battle, stage, title, overlays, UI | battle first: it is the largest and the one you named; the stage second, with its 2D and 3D views |  |
| **Release at once or by budget:** a Discard node's resources freed as soon as it is left (now), or left to the cache's budget (64 MB, freed when it fills)? | at once | at once for Discard nodes; the battle and stage keep theirs, so a fight never reloads |  |

## 7. Every node and system today (2026-12-07)

### 7.1 The tree

```
game   (cGame: the root, src/core/game/core/game.h)
├── title    the title screen: New Game / Continue / Settings     [named only]
├── main     the main screen outside the tower                    [a real node: cMainScreenNode]
└── stage    walking a floor, 2D or 3D                            [cStageNode: owns its state]
    └── battle   a fight on that floor                            [cBattleNode: owns its state and art]
```

| Node | What it is for | Where its code is | When left |
|---|---|---|---|
| **game** (root) | what every node needs: the player, the run, the save, the data tables, audio, text; it makes the nodes, feeds them, answers them | [game.h](../../src/core/game/core/game.h) | always open |
| **title** | the first screen | named in game.h; its code in `game_title_glue.cpp` | Discard |
| **main** | the hero, the money, the stamina, the tower of chapters, the panels (stories, chapters, village, smith) | [main_screen_node.h](../../src/core/game/nodes/main_screen_node.h) | Discard (a climb is long) |
| **stage** | one floor, its hero and monsters, shared by the 2D and the 3D view | [stage_node.h](../../src/core/game/nodes/stage_node.h) (its state); its functions still in `game_walk3d.cpp`, `game_scene_draw.cpp`, `map_objects.cpp` | Keep |
| **battle** | a fight; a child of the stage, so the floor stays loaded under it | [battle_node.h](../../src/core/game/nodes/battle_node.h), [battle_state.h](../../src/core/game/nodes/battle_state.h) (its state and art); its functions still in `game_combat*.cpp` | Keep (fights come often) |

The machinery: `cGameNode` and `cNodeTree` in [game_node.h](../../src/core/game/nodes/game_node.h).

### 7.2 How they work together

1. **Made once:** `cGame` makes the tree when the game starts; a node is never made again.
2. **Switch / open / close:** `f_Switch(main)` closes its siblings (title, stage and the battle under it) and opens
   main; `f_Open(battle)` opens the battle and keeps the stage open under it; `f_Close` closes a node and the nodes
   below it, children first.
3. **Resources:** a node loads and holds what it needs when it is entered. When it is left, a Discard node lets them go
   and the game frees what nobody holds; a Keep node has them ready for the next time. Two nodes can share one resource
   (the hero's art in the stage and the battle): it stays while either holds it.
4. **Data in, events out:** the game hands a node its data as a parameter (`m_oMain.f_Event(button, arg,
   f_MainFrame())`); the node answers with an action ("start the climb ch1", "open the shop", "play this sound"); the
   game does it (loads the floor, plays the sound). A node never reaches into cGame.

### 7.3 The systems (42 in `src/core/game/systems/`), by the node each will belong to

On disk they are sorted by kind: `battle/`, `plays/`, `hero/`, `floor/`, `story/`, `tower/`, `ui/` ([project 12](12_CPP_NAMING.md) §8).

Today every system is still owned by cGame. As each node is built (§5), its systems move into it.

**Objects of their own (2026-12-07):** made once, data in, events out, each with a unit test.

| System | File | What it does |
|---|---|---|
| `cAttackMoment` | attack_moment.h | a monster attack's beat: the camera in, guard or dodge, the hit lands |
| `cMiniMap` | mini_map.h | the 3D floor's mini map |
| `cFpPad` | fp_pad.h | the first-person arrows on the screen |
| `cGameplayDebug` | gameplay_debug.h | System > Debug: gameplay's settings window |
| `cItemBook` | item_book.h | items: type, price, stats, name |
| `cPlayerStats` | player_stats.h | attributes, level-ups, the Status tab's points |
| `cWeaponLevels` | weapon_levels.h | each weapon's level and EXP |
| `cOwnedGear` | owned_gear.h | the gear owned and worn |
| `cPerfWindow` | `src/core/engine/perf_window.h` | the F4 performance window (an engine object; not one of the 42) |

**battle:** a fight's rules and plays

| System | File | What it does |
|---|---|---|
| combat system | combat_system.h | when each monster may attack; the attack pauses |
| battle rules | battle_rules.h | looks, moves, pace, break (battle.json) |
| battle party | battle_party.h | 1 to 3 monsters, the target, the battle log |
| battle cells | battle_cells.h | the hero's grid cells; dodging a special |
| combo play | combo_play.h | the point-based combo play |
| touch play | touch_play.h | each weapon's own play (bow, slice, circles) |
| cues, gestures | cue_track.h, gesture.h | the blocks a play is made of: cues, drawn shapes |
| special moves | special_moves.h | special attacks and special guards as data |
| circle symbols | circle_symbols.h | the staff's circles as symbols |
| play types, weapon plays | play_type.h, weapon_play.h | the kinds of play; each weapon's play settings |
| skills, gear actives | skill_system.h, equipment_actives.h | the skill tree; the gear's active skills |
| mini games | mini_game.h | short timing games that give rewards |

**stage:** the floor

| System | File | What it does |
|---|---|---|
| floor table | floor_table.h | the 70 floors in order |
| stairs | stair_links.h | a floor's stairs, some locked by an event |
| footprint | footprint.h | monsters that take 2 or 4 tiles |
| roamer, run away | roamer.h, run_away.h | monsters' behaviour on the floor (chase, run away) |
| talk, story actions | talk_system.h, story_actions.h | an NPC's talk and what it starts |

**main:** outside the tower

| System | File | What it does |
|---|---|---|
| tower run | tower_run.h | climbs, chapters, stamina, score and rank |
| weapon upgrades | weapon_upgrade.h | the smith's upgrades, the monsters' drops |
| village | hub_system.h | the village's places |
| forge | forge_system.h | forging recipes |

**game (the root):** the whole run

| System | File | What it does |
|---|---|---|
| run state, story | run_state.h, story_controller.h | the run's flags, the story's beats and choices |
| missions | mission_system.h | side, daily and one-time missions |
| cards | card_collection.h | the monster cards |
| endings, rebirth | ending_system.h, cycle_system.h | the endings; New Game+ |
| equipment | equipment_system.h | the gear's definitions and what they add to the stats |
| player menu rules | player_menu_rules.h | the player menu's small rules |

### 7.4 Done and not done

- **Done:** the node machinery, the main screen node, the 8 objects above (and the F4 window).
- **Done, step 1 of the battle and the stage (§4):** `cBattleNode` owns the fight's state and systems (the combat
  system, the attack beat, the special moves, the cell rules, the touch settings) and holds its particle file and
  backdrop between fights; `cStageNode` owns the floor, its objects and monsters, the run's fog and walked tiles, the 3D
  view's settings, the mini map and the first-person pad. cGame reaches them through references with the old names.
- **Not done:**
  - step 2: the battle's functions (game_combat*.cpp, game_skills, game_moment, game_gauntlet: ~3,000 lines) into
    `cBattleNode`, the walking functions (game_walk3d, game_scene_draw, game_behaviors, map_objects: ~1,700 lines) into
    `cStageNode`, with a 2D and a 3D view over the one floor; the monsters' rigs held by the battle node;
  - the title node (`cTitleNode`, still named only);
  - the overlays (menu, store, dialogue) as nodes under the stage;
  - `f_BuildUiState` split, each node building its own part (§5; the order is in doc 13 §1b).
