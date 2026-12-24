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

### 3b. Signals on the game's bus

A system can also wait for a signal instead of being called (the owner, 2026-12-07: "some system just need to wait the
signal then process data, not put all the necessary target object as a friend class"). The game has its own bus,
`cGame::m_oBus` (a `toms::cEventBus`, `event_bus.h`), declared before the nodes so it outlives every system's
subscription. It is not `f_GlobalEventBus()`: the editors keep more than one game alive, and one game's signals must not
reach another game's systems. The game's own signals are in `src/core/game/core/game_events.h`; a system's own signals
are in its header.

The first system that works this way is `toms::cHeroMover` (`systems/floor/hero_mover.h`, owned by the stage node). It
moves the hero by held arrows and by click-to-move:

```cpp
m_oMover.f_Connect(m_oBus);   // it sends sHeroStepAsked and listens for sFloorLeft
m_oOnHeroStep = m_oBus.f_Listen<toms::sHeroStepAsked>([this](const toms::sHeroStepAsked& l_oE) {
    if (l_oE.m_bArrow) f_MoveByArrow(l_oE.m_iDx, l_oE.m_iDy); else f_MovePlayer(l_oE.m_iDx, l_oE.m_iDy);
});
m_oBus.f_Publish(toms::sFloorLeft{l_strFromStage});   // f_LoadStageNow: whatever belonged to the old floor ends
```

A listener keeps its `cSubscription`, which removes it from the bus when the listener is destroyed. The mover knows
nothing about cGame. Its unit test (`unit.hero_mover_test`) drives it with a bus of its own.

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
## 8. cGame's state, grouped (2026-12-07)

The owner (2026-12-07): "game.h is just too huge ... make same thing bind together". Before the functions move into the
nodes (§5), every loose member of cGame that belongs to one area is gathered into a struct of its own, one header each
in [src/core/game/core/state/](../../src/core/game/core/state/). cGame owns one of each; its code reaches them by the
group's name (`m_oShop.m_bStoreOpen`, `m_oData.m_mapEnemyTpl`, `m_oWalk.m_bFirstPerson`). game.h went from 1,928 to
about 1,580 lines.

| Member | Struct (header) | What it holds |
|---|---|---|
| `m_oData` | `sGameContent` (game_content.h) | the content tables read once: monsters, gear, skills, forge, village, actives, endings, rebirth, missions, behaviours, footprints, NPCs, events, stairs' locks, the tower's rules and chapters, stage3d / keymap / debug / character_fit |
| `m_oTuning` | `sBattleTuning` (battle_tuning.h) | data/battle.json's tuning and rules, looks, moves, weapon plays, circle symbols, the weapon trial |
| `m_oBView` | `sBattleViewState` (battle_view_state.h) | the battle screen: the 3D stage's view, the fighters' boxes, the hero's and the monsters' rigs, the backdrop, the battle's particles |
| `m_oWalk` | `sWalkState` (walk_state.h) | walking: held arrows, click-to-move, the 3D floor's view, the fog's easing, the painted hero, first person, the map's clips |
| `m_oTravel` | `sTravelState` (travel_state.h) | between floors: story lines, the act card, Stage Select, the stairs' confirm, notices |
| `m_oTower` | `sTowerState` (tower_state.h) | climbs: stamina, the climb, its tally, drops |
| `m_oDlg` | `sDialogueState` (dialogue_state.h) | the open dialogue (and `sDialogueChoice`) |
| `m_oShop` | `sShopState` (shop_state.h) | the store (and `sStoreItemDef`) |
| `m_oMenuState` | `sMenuState` (menu_state.h) | the player menu's tabs, Save / Load, the System tab's pages and dialogs, news dots, fullscreen |
| `m_oSave` | `sSaveState` (save_state.h) | the slot in use, the play time, the autosave |
| `m_oScenario` | `sScenarioState` (scenario_state.h) | a test scenario: what it expects, its overrides |
| `m_oPreviews` | `sPreviewState` (preview_state.h) | the developer previews (--anim, --fx, --mesh-test) |
| `m_oSprites` | `sSpriteSheet` (sprite_sheet.h) | the sprite layers, the prebuilt atlas, the art styles |

- **A new member goes into its group**, not loose into cGame. A new area gets a new struct here.
- The types these groups use keep their old names inside cGame (`using sFoeRig = toms::sFoeRig;`, `cGame::eMenuTab`).
- These are state only. Step 2 (§5) moves the functions: `m_oBView` then goes into `cBattleNode`, and `m_oWalk` into
  `cStageNode`.

## 9. Splitting game.h into objects (planned 2026-12-07, built 2026-12-08: §9.1)

The owner, 2026-12-07: "game.h still too big ... UI and battle and walking and event and system thing should not put
all in game.h". This is the job; it is **not finished**, and the owner continues it next time.

**Where it stands:** game.h is 1,584 lines, with about 645 function declarations. Its state is grouped (§8), the mover is
its own object on the game's bus (§3b), and the nodes exist (§4). What is left is the functions: about 520 `cGame::f_...`
in 24 .cpp files (about 13,000 lines).

**The goal:** game.h keeps only what makes the objects, feeds them and answers their signals: the nodes, the bus, the
host's entry points (`f_Update`, `f_Draw`, `f_HandleKey`, `f_UiEvent`, ...), and the state groups until each moves into
its object. Every area below is its own object (12 §8): made once, data in, signals out on `m_oBus`
(`game_events.h`), and a unit test.

| Area | The objects it becomes | Moves out of cGame (the .cpp files) | Size today |
|---|---|---|---|
| **Battle** | `cBattleNode` owns the fight: `cBattleFx` (effects and sounds bound to a foe), `cFoeRigs` (the monsters' rigs), `cBattle3D` (the stage, camera and flashes), `cHeroAttack` (the plays, skills and ultimates), `cGauntlet` (a boss's guards in turn) | game_combat.cpp, _foes, _hero, _fx, _rig, _3d, game_skills, game_moment, game_gauntlet; state `m_oBView`, `m_oTuning` | ~3,600 lines, ~160 functions |
| **Walking** | `cStageNode` owns the floor: `cHeroMover` (built), `cWalkView2D` and `cWalkView3D` (drawing a floor), `cFog`, `cFloorBehaviors` (roamers, runners); the floor objects get the stage's data and send signals instead of being friends of cGame | game_input, game_walk3d, game_scene_draw, game_behaviors, map_objects.cpp; state `m_oWalk`, `m_oTravel` | ~2,700 lines, ~100 functions |
| **UI** | each node builds its own part of `sUiState`; `cPlayerMenu`, `cStore`, `cDialogueBox` as overlay nodes under the stage; `cTitleNode`; `cDevWindows` (the ImGui windows) | game_ui (`f_BuildUiState`, 677 lines), game_player_menu, game_store, game_title_glue; state `m_oMenuState`, `m_oShop`, `m_oDlg`, `m_oPreviews` | ~3,100 lines, ~70 functions |
| **Events and story** | `cStoryEvents` (a floor's events, flags, quests, endings), `cInventory` (items, cards, rewards), `cTowerClimbs` (climbs, stamina, the main screen's data); they listen for floor signals (`sFloorLeft`, a monster beaten, an item taken) | game_story, game_inventory, game_tower; state `m_oData` (events), `m_oTower` | ~1,600 lines, ~105 functions |
| **Systems** | `cGameAssets` (loading data and art), `cSaveSystem` (save and load), `cDownloads` (the web's on-demand files), `cScenarioRunner` (test scenarios) | game_assets, game_downloads, game_scenario, the save part of game.cpp; state `m_oSave`, `m_oScenario`, `m_oSprites` | ~1,700 lines, ~50 functions |

**How each area moves (the same steps every time):**

1. Give the area its signals in `game_events.h` (what it tells the game, what it waits for).
2. Make the object in its folder (`systems/<area>/` or `nodes/`), with the area's state group as its member.
3. Move the functions in, with their names minus `cGame::`; whatever they read from another area comes in as data or
   through a signal, never through `cGame`.
4. Leave in cGame only the line that makes the object and the handlers that answer its signals.
5. A unit test for the object and a rule in `tools/test_select.py`; build; run that area's scenarios.

**The order:** walking first (the mover started it, and the floor objects' 176 uses of cGame are the largest friend
problem), then battle, events and story, UI, systems. The order and the friend question are open in
[13](13_OPEN_DECISIONS.md) §1b.

**Before moving more:** the scenarios have not run since the state grouping (§8) and the mover (§3b), because they are
switched off. Run walk, battle, menu and store scenarios once, so each later step is compared with a game that is known
to play the same.

### 9.1 Built (2026-12-08)

The owner, 2026-12-08: "please implement the plan you made for game.h, make it has system not put all in one file".
cGame's functions moved into ten systems. Each is its own class in `src/core/game/systems/<area>/`, made once with the
game (a member at the end of cGame), and handed its data when it is made: `toms::cX::sData` lists references to the state
it works on (the state groups of §8, the player, the run, the nodes' state, the systems below it). The function bodies
kept their member names, so they read the same as before. No system includes game.h or knows cGame: they include
the headers of the types they use (since 2026-12-16; before that one `core/game_types.h` brought everything;
[15_FILE_SIZE_AND_HEADERS.md](15_FILE_SIZE_AND_HEADERS.md)).

| Layer | System | Files | What it does |
|---|---|---|---|
| 1 | `cGameArt` | art/game_art.* | sprite layers and quads, each kind's look and sprite, clips fitted to a sprite, fighter views, a file's path by key |
| 1 | `cHeroProgress` | hero/hero_progress.* | EXP and levels, weapon EXP, attributes with gear, effective HP / ATK / DEF, the attack bar's numbers, gear owned and worn |
| 1 | `cOverlays` | ui/overlays.h | what is open over the world (`f_ModalActive`, `f_EndingActive`, `f_MainOpen`, ...) |
| 1 | `cFileGate` | ui/file_gate.* | the web's downloads: the floor's and battle's file gate, the download box, Download format, debug.json switches |
| 2 | `cFloorRules` | floor/floor_rules*.cpp | a step onto a tile, doors, stairs and their locks, gates, roamers, monster behaviours, a monster from its data |
| 3 | `cBattleSystem` | battle/battle_system*.cpp | the whole fight: start, clock, bars, the hero's plays and skills, the monsters' moves, the attack beat, boss sequences, rigs, effects, the 3D stage |
| 4 | `cWalkView3D` | floor/walk_view3d*.cpp | the 3D floor: its stage for the host, the camera, things standing in it, stair signs, fog, first person, the mini map's frame |
| 5 | `cStorySystem` | story/story_system*.cpp | events and chains, dialogues, NPCs, quests, missions, endings, rebirth, items used and received, mini games, climbs and stamina |
| 6 | `cGameUi` | ui/game_ui_system*.cpp | every RmlUi screen: `f_BuildUiState`, `f_UiEvent`, the player menu, the store, Stage Select, the title's pages, the main screen's rows |
| - | `cPreviews` | art/previews.* | `--anim`, `--fx`, `--mesh-test`, the styling spike |

A system may hold the systems in the layers below it (the battle is handed the floor rules, the progress and the art).
What it needs from a layer above, or from cGame, is a **signal on `cGame::m_oBus`**: it publishes, and cGame answers.
The shared signals are in `core/game_events.h` (`sProgressChanged`, `sNotify`, `sSaveAsked`, `sFlushSaveAsked`,
`sTitleAsked`, `sStagePathAsked`, `sFloorLeft`); a system's own are in its header (floor_rules.h: `sFightAsked`,
`sGauntletAsked`, `sStairsAsked`, `sLinkedEventsAsked`, `sDialogueAsked`, ...; battle_system.h: `sFilesNeeded`,
`sClimbFightOver`, `sEndingAsked`, `sFloorAsked`, ...; story_system.h: `sStoreAsked`, `sMainScreenAsked`, ...;
game_ui_system.h: `sArtStyleAsked`, `sStairsAnswered`). A signal that needs an answer carries a pointer for it
(`sFightPayAsked{&l_bPaid}`, `sStagePathAsked{id, &l_strPath}`). cGame's answers are made with the game
(`f_AnswerGame`, `f_AnswerFloor`, `f_AnswerBattle`, `f_AnswerStory` in game_input.cpp), so they are heard from the
first frame.

A big system keeps one class, its code split into a file per area it came from (battle_system.cpp, _foes, _hero, _fx,
_rig, _3d, _skills, _moment, _gauntlet; game_ui_system.cpp, _menu, _store, _title, _tower; ...).

**What cGame keeps:** the host's entry points (`f_Update`, `f_Draw`, `f_HandleTouch`, the forwarders the hosts and
editors call: `f_BuildUiState`, `f_Battle3DCamera`, ...), loading (game_assets.cpp), test scenarios and the arena
(game_scenario.cpp), the frame and the stairs' transition (game.cpp), the node tree and the main screen's opening, the
signals' answers, the debug overlay. game.h: 1,584 lines at the last commit, now 822; cGame's .cpp code from about
13,000 lines to 2,369 (48 functions).

**How to add code now:**
- New code of an area goes into its system (its header and the area's .cpp), never into cGame.
- It needs state the system does not have: add a reference to its `sData` (and the line in game.h that makes it).
- It needs something from a system above, or from cGame: add a signal (in the system's header, or game_events.h when
  several send it) and its answer in cGame's `f_Answer...`.
- A new area: a new system made the same way (the layer it sits in decides what it may hold).

### 9.2 Left to do

- **The floor objects are still friends of cGame** (`cMapObject` and its kinds reach into it; [13](13_OPEN_DECISIONS.md) §1b).
- **The battle and the UI are one class each** (spread over files): their parts (`cBattleFx`, `cFoeRigs`, `cBattle3D`,
  `cHeroAttack`, `cGauntlet`; the menu, the store, the title) can become objects of their own inside them.
- **The systems are handed references to shared state**, not their own copies: two systems can still change the same
  state (the battle and the story both write the player). Owning each state in one system is the next step.
- **Only `cOverlays` has a unit test** (`unit.overlays_test`): the others need most of the game's state to be made. They are tested by the
  scenarios.
- **Loading, saving and the scenario runner are still cGame** (`cGameAssets`, `cSaveSystem`, `cScenarioRunner` in the plan).

Tests: Release and Debug build; changed-only 2 of 415, both passed (one is `unit.overlays_test`; the other 267 selected tests are switched off in `tests/test_switches.json`). The walk, battle, menu, store, stage and stairs scenarios (120, run by hand) give the same result before and after the move: 77 pass, and the same 43 fail by name (40 battle, `stage_from_save`, `stairs_multi_arrow`, `stairs_multi_open`; they failed at the last commit too). `check_names.py` 0, `rename_types.py` 0.

## Decided on 2026-12-24

From the decision planner ([project 16](16_DECISION_PLAN.md)).

| Question | Answer | Decided by |
|---|---|---|
| **The nodes' order:** move battle first, then the stage (with its 2D and 3D views), then title, the overlays, the UI? | Battle, stage, title, overlays, UI. Battle, stage and the main screen have their nodes; the title is next | Claude |
| **A left node's resources:** freed as soon as a Discard node is left (now), or left to the cache's budget (64 MB)? | Freed at once, except the battle's and the stage's, so a fight never loads again | Claude |
| **The floor objects as friends of cGame:** `cMapObject` and its kinds reach into cGame 176 times. Make them send signals on `m_oBus` (a monster engaged, an item received, stairs stepped on) and take the stage's data instead? | Yes, one kind at a time: items and stairs, doors, people, monsters; the walking tests after each | Claude |
