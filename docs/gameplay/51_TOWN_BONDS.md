# 51. The villagers' affinity (built 2026-12-30)

中文：[zh_TW/51_TOWN_BONDS.md](zh_TW/51_TOWN_BONDS.md).

**Status: built on Windows, not on the web version. Waiting for the owner to play it.**

The owner (2026-12-30): "now each town mission will increase affinity to specific villager, while it reaches 10, 30, 50, 70, 100 all can get
a reward with a cinematic scene."

## 1. What raises it

Each of the 21 villagers has an affinity from 0 to 100. It is counted from what the player has done, so an older save has it at once.

| What | Points |
|---|---|
| A quest that builds something in the town | 10 |
| A quest that helps a villager, or brings a weapon's material | 20 |
| A request made by talking in the town ([40](40_TOWN_PEOPLE.md)) | 10 |
| An errand on the Villagers tab, as often as you like | 10 |

There are only 15 quests, not enough to bring 21 villagers to 100. That is why the errands exist.

| Villager | Quests that raise it |
|---|---|
| Village Elder | The benches, firewood for the elder |
| Healer | The flower beds |
| Pip | The market stall |
| Dad | The orchard |
| Mom | The staff's material |
| Cartographer | The lamps |
| Baker, Innkeeper | Water for the baker, fruit for the inn |
| Blacksmith | Ore for the smith, the war hammer's material |
| Bran, Scholar, Archer Scout, Dwarf | The materials of the sword, the memory blade, the long bow and the greatsword |

## 2. The Villagers tab

The last tab of the notice board ([50](50_TOWN_WORK.md) §1) has a row for each villager who is home: their picture, a bar with a mark at
each step, what the next step brings, and their errand.

- **An errand is one of the three jobs, done well once.** Accept it, press the same button to start the job, and hand it in.
- **One errand at a time.** Taking another drops the first.
- **It pays no gold of its own.** The job still pays as usual ([50](50_TOWN_WORK.md) §2).
- Each villager has two errands that take turns. At 100 there are no more.

## 3. The steps: a scene, then a reward

At 10, 30, 50, 70 and 100 a scene plays by itself in the 3D town, as soon as the main screen, the town or the board is showing. There are 105 scenes, each
with its own story, in Traditional Chinese and English. At 50 the player gives one of two answers, each with its own reply. At 100 friends
often join in.

| Step | Reward |
|---|---|
| 10 | 2 potions |
| 30 | 2 materials |
| 50 | 3 potions and 80 gold |
| 70 | A rare material (steel ingot, star dust or eagle feather) |
| 100 | Another rare material, and for good: attack +2, defence +2, or maximum HP +15 or +20 |

- A scene can be skipped like any other ([48](48_CINEMATIC_STORY.md)); the reward still comes.
- A scene left in the middle comes again, because nothing is given before its end.
- A villager still in the tower keeps the points; the scene waits until they are home.
- With 3D switched off the reward comes without the scene.

## 4. Where a scene stands

Scenes play in the town as it is now, beside the villager's own house when that house stands, else on the square. The scene file lists its
spots, and the first that stands is used. The camera looks from the south, where nothing is in the way.

## 5. The files

| File | What |
|---|---|
| `assets/data/town_work.json` | Each quest's `friend` and `affinity` |
| `assets/data/town_bonds.json` | The steps, the points, each villager's errands and rewards (made by the tool below) |
| `assets/data/cinematics/bonds/<villager>_<step>.json` | The scenes, which the Cinematic Editor opens |
| `tools/town/bond_scenes_1.txt`, `_2`, `_3` | All the words, errands and rewards, one line each |
| `tools/town/make_bond_scenes.py` | Makes the two above. It keeps scenes that exist, so edits by hand are safe; `--force baker` makes the baker's again |
| `src/core/game/systems/town/town_bonds.*` | The rules |
| `src/core/game/core/game_bonds.cpp` | A step's scene and reward in the game |

After new words, run `python tools/make_ui_font.py`, or a new character is missing from the game's font.

A scene in the town says `"place": "town"` and `"spots": [{"at": [x, z], "people": n}, ...]`; its marks are measured from the spot.

## 6. Tests

`unit.town_bonds_test` (the rules, every reward, every scene, and free ground at every spot in the town's three sizes),
`unit.scene_player_test` (every scene file), `scenario.town_bond_errand`, `scenario.town_bond_scene`.
