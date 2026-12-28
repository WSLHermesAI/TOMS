# 44 — Floors that differ: water, heights, colours, boxes and funny figures

2026-12-25. Built on Windows desktop; not on the web version. Asked for by the owner: the floors looked "too plain", "all
same block", the background "boring", and an item was "just a raw item icon there".

This is only the picture. **No rule reads any of it**: the same tiles can be walked, the same items give the same things,
and the balance is untouched. Everything is chosen by a hash of the floor's id and the tile, so a floor always looks the same.

## 1. What a floor has now

| Part | What it is |
|---|---|
| Sea round the floor | the floor stands in a liquid that reaches the horizon, with foam at its edge: water, clouds, violet mist, lava, sand or ice, and boats, whales, rocks and ice floes on it |
| Pools in the ground | some open tiles lie lower and hold a moving liquid; the hero and the monsters wade in it |
| Heights | some floor tiles are raised, some walls are taller |
| Colours | each floor takes one of its look's palettes (ground and walls), and some tiles are coloured on their own |
| Small things | mushrooms, flowers, crystals, barrels, books, candles, bones, cacti, ... on the ground and on the walls |
| Boxes | every item lies in a closed box (§4) |
| Figures | up to 3 on a floor, on low walls or as on a balcony in the north wall; they answer when bumped into (§5) |
| Monsters | each common monster its own size, shade and mood (§6) |

## 2. The looks

| Look | Pools | Round the floor | Fog |
|---|---|---|---|
| wood, forest | water | sea | dark blue, dark green |
| castle | water | clouds | dark blue |
| cave | slime | sea | near black |
| crypt | slime | violet | dark teal |
| crystal | ice water | violet | dark violet |
| shadow | violet | violet | dark violet |
| ice | ice water | sea | blue |
| lava | lava | lava | dark red |
| sand | water | sand | dark brown |

The generated floors of the Dungeon Tower (38) have the pools, heights, colours, things and boxes, but no sea and no figures.

## 3. Where it is set

`assets/data/stage3d.json`, `"scenery"`; its `_comment` explains every field.

| To do | Set |
|---|---|
| turn all of it off | `"on": false` |
| items as icons again | `"boxOpenMs": 0` |
| a closed box shows its item when the hero stands by it | `"boxPeek": true` |
| monsters all alike again | `"monsterMoods": false` |
| more or fewer pools, raised tiles, things | `"pools"`, `"raised"`, `"thingShare"` of a look |
| another liquid | `"liquid"` (pools), `"sea"` (round the floor) of a look |
| the unexplored part's colour | `"fogColor"` of a look, in `"looks"` |

The small things, the boxes and the figures are one model, `assets/media/stage3d/scenery/things.glb`, made by
`python tools/stage3d/make_scenery.py` (about 1 second, nothing downloaded).

## 4. Boxes

- An item on a floor lies in a closed box. When the hero is close, the lid rattles.
- He steps on it: the lid springs open, the item rises over his head, and the box is gone after 1.1 s. The item is his at
  once; he never waits for the lid.
- **The colour of its bands says what is inside**, so routes can still be planned: red the attack gem, blue the defence gem,
  pink and light blue the two potions, gold coins, green experience; a key's box has the key's colour (`"boxColors"`).
- A treasure chest with a key of its own (14) is the same box, bigger, in its level's colour.
- Items with a look of their own, and springs, stand as before.

## 5. Figures

Seven: a rubber duck, a frog king with a paper crown, a chicken, a snowman, a gnome, a pudding, a shy skeleton. Each look
has its own list. One turns its head after the hero; walking into its wall (or clicking on it, once to go there and once to bump) makes it hop, spin, wiggle,
squash or hide, with a sound and one of its two lines (`scenery.*` in `text.json`, 6 languages). It gives nothing and
takes no step. The game prints where they stand (`[scenery] F01: duck at (11, 0), met from (11, 1)`).

## 6. Monsters

A common monster of one tile has its own size and shade, breathes and hops in its own time, and shows a sign over its head
now and then: asleep, singing, in love, angry. One the hero comes near is startled. Elites and bosses stay as they were.

## 7. The code

| What | Where |
|---|---|
| which tile is what | `cFloorScenery` (`systems/floor/floor_scenery.*`) |
| boxes and figures, drawn and moving | `cFloorProps` (`systems/floor/floor_props.*`) |
| the walking view's part | `systems/floor/walk_view3d/walk_view3d_scenery.cpp` |
| a monster's mood | `core/map_objects/monster_mood.*` |
| pools, raised tiles and the sea in the floor's mesh | `src/game/src/floor_relief.*`, `floor_mesh.cpp` |
| moving liquids, things on the floor | `src/game/src/battle_stage/stage_scenery.cpp` |

Tests: `unit.floor_scenery_test` (the same floor twice, no pool under a door or stairs, figures reachable),
`scenario.floor_boxes` (a box opened, its gold taken).

## 8. Not done

- The web version: not built or measured with this. It adds about 0.7 MB of models, plus the liquid's two pictures.
- In the first-person view, a wall behind the hero still covers much of the screen on some tiles. It did before too; the
  see-through round is the owner's setting (29).
- The 3D town (39) has its own scenes and is not changed by this.

**The dungeon tower's five themes** (volcano, ocean, river, cavern, sky) use this too, with a sea in place of the walls:
[38 §8d](38_DUNGEON_TOWER.md).
