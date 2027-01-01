# 53. The village built again (built 2026-12-31)

中文：[zh_TW/53_TOWN_REBUILD.md](zh_TW/53_TOWN_REBUILD.md).

**Status: built on Windows, not on the web version. Waiting for the owner to play it.**

The owner (2026-12-31): at the story's start the town is destroyed. Each villager rescued brings a new mission (beat monsters, chop wood,
dig ore) that builds a house again. The more people are home, the more houses, missions and goods in the shop. A debug screen chooses who
is rescued, to try the missions and see the town.

## 1. The town in ruins

- Of the houses only **the castle and the tower** stand. The other 13 are burnt ruins; rubble lies about, and lamps, benches and stalls are missing.
- The town has its full size from the start. (Before, it grew at 4 and at 10 people rescued.)
- **A house not built yet is closed** (the owner, 2027-01-01): the shop, the smithy and the village house open nothing until their mission is
  done. Their signs say "(ruined)", and trying one shows a dialog with the mission, and who must be rescued first. This holds everywhere:
  in the town, on the main screen, in the menu, by the B key, and in Pip's and the blacksmith's talks. The castle (the notice board), the
  tower and the jobs are always open, so every house can be built. The rest of what is rescued is not touched: people still talk in the town.
- A rescued person whose house is not built yet lives in the castle.

## 2. The missions

Each house is a quest on the notice board ([50](50_TOWN_WORK.md)), in the group **Build the village again**. Those that can be done stand at the
very top; the ones still closed say who must be rescued first.

| Mission | Who must be home | What it asks | What the shop sells after it |
|---|---|---|---|
| Build the elder's house again | nobody: open from the start | chop wood ×1, dig ore ×1 | Experience Crystal |
| Build the shop again | Pip | chop wood ×2, beat monsters ×5 | Iron Chest Key, Silver Chest Key |
| Build the bakery again | Baker | chop wood ×2, dig ore ×2 | Honey Bread |
| Build the healer's house again | Healer | carry water ×2, chop wood ×1, beat monsters ×8 | Blue Health Potion, Herb Tea |
| Build the smithy again | Blacksmith | dig ore ×2, Iron Ore ×2 | Twin Daggers, Guardian Plate, Iron Ore, Steel Ingot |
| Build the east cottage again | Cartographer | chop wood ×2, dig ore ×1, beat monsters ×8 | Ring of the Guardian, Star Dust |
| Build the inn again | The Innkeeper | chop wood ×3, dig ore ×2, beat monsters ×10 | Inn Stew |
| Build the library again | Scholar | chop wood ×3, dig ore ×2, Mana Shard ×2 | Focus Talisman, Gold Chest Key, Diamond Chest Key, Mana Shard |
| Build the lookout house again | Archer Scout | chop wood ×3, beat monsters ×15 | Berserker Charm, Eagle Feather |
| Build the windmill again | Miller | dig ore ×3, chop wood ×3 | Defense Gem |
| Build the weavers' house again | Weaver | carry water ×2, chop wood ×2, Bowstring ×2 | Swift Leather, Bowstring |
| Build the blue house again | Bran | dig ore ×2, chop wood ×2, beat monsters ×15 | West House Cheese |
| Build the family farm again | Dad | chop wood ×3, dig ore ×2, pick fruit ×2 | Mother's Fruit Pie |

- **Taken:** a building site with scaffolding stands there instead of the ruin.
- **Handed in:** the house stands, with its lamps and barrels, and the rubble is gone. The quest also gives gold, items and 10 affinity ([51](51_TOWN_BONDS.md)).
- **Monsters** count from the moment the mission is taken, in any tower.
- The older quests that build something or help somebody now also wait until that villager is home.

**The east cottage also opens a choice:** a chapter can then start at the highest floor reached (doc 27 §3.6).

## 3. The new job: dig ore

A sign by the rocks in the east. Since the owner's change of 2026-12-31 it is fast tapping on several rocks that get hot and can blow up, with
powder kegs that open them all: 50 §2.3.

## 4. The shop

Goods with `"town": "<quest>"` in [store.json](../../assets/data/store.json) are grey, with the mission they wait for, until that house stands.
Choosing one opens a dialog that says so. Red and magic potions, the first strength and defence potions, the copper chest key and the
starting gear are sold as soon as the shop itself stands.

## 5. The news

The first visit tells what happened to the village. After that a dialog in the town names each new mission once, when somebody has come home.

## 6. The debug tab

Run from Visual Studio (a developer's run), the board has one more tab, **除錯：村民**:

- everybody home or nobody, all houses built or all in ruins, or the real progress, in one press;
- the jobs' levels: real progress, or all open (50 §2.6);
- each villager: not rescued, or home;
- each house: ruin, building site, or built;
- **+10 monsters beaten**, for the missions already taken.

Close the board to see the town. The choices are not saved, give no affinity rewards, and do not count inside a tower. Two things are real and saved:
the +10 monsters, and a mission that is taken or handed in while trying.

## 7. Old saves

A save made before this shows the ruins too, with the missions open for everybody already rescued.

## 8. The pictures

The 3D ruins (`ruin_low`, `ruin_tall`), the rubble and the building site are painted by ComfyUI and made into models by TRELLIS.2
(`tools/town/paint_buildings.py`, `make_buildings.py`); the mine's pictures come from `tools/art/make_work_art.py`.

## 9. The code

| File | What it does |
|---|---|
| `assets/data/town.json` | a plot's `build` (its quest) and `ruin`; a prop's `quest` and `untilQuest` |
| `assets/data/town_work.json` | the missions (`"kind": "rebuild"`, `rescued`, the goal `defeat`) and the job `mine` |
| `systems/town/town_work_book` | which house stands (`f_BuiltTown`), when a mission opens, monsters beaten |
| `systems/town/town_trial` | the debug tab |
| `core/game_work.cpp` | the news in the town |

Tests: `unit.town_test`, `unit.town_folk_test`, `unit.town_work_test`, `unit.town_bonds_test`; scenarios `town_rebuild_*`, `store_town_*`.
