# 50. Work and quests in the town (built 2026-12-30)

中文：[zh_TW/50_TOWN_WORK.md](zh_TW/50_TOWN_WORK.md).

**Status: built on Windows, not on the web version. Waiting for the owner to play it.**

The owner (2026-12-30): part-time jobs for the villagers as small games (chop wood, carry water, pick fruit) that earn money and random
items; items some weapons need can also come from quests; a Quest button in the town where the player chooses which tower's quests to see,
or the town's own, with quests that help the town grow. All its pictures are to look like real life and are made with ComfyUI.

Since 2026-12-30 each quest also raises a villager's affinity, and the board has a Villagers tab: [51](51_TOWN_BONDS.md).

Since 2026-12-31 there is a fourth job, digging ore, and the missions that build the ruined village again stand at the top of the board:
[53](53_TOWN_REBUILD.md).

## 1. The notice board

**Quests** (任務) in the town and on the main screen opens the board.

- **The tabs:** the town, then one for each tower story. In the town it opens on the town's tab, elsewhere on the first tower's.
- **The town's tab** lists the jobs, then the quests in three groups: *build the town*, *help the villagers*, *weapon materials*. Finished
  quests go to the end of their group.
- **A quest** is taken, worked on, and handed in on the board. Items it asks for leave the bag when it is handed in. A closed quest says what
  opens it (a chapter, or another quest).
- **Keys:** arrows choose a row or a tab, Enter does it, Esc closes. A finger or the mouse works everywhere.

Four signs in the town (砍柴, 挑水, 撿水果, 挖礦) start their job at once when the hero walks up to them.

## 2. The three jobs

This is level 1 of each; the harder levels are in §2.2.

| Job | What the player does | The score |
|---|---|---|
| **Chop wood** | 8 logs. Tap while the white mark is over the green part; the green part gets smaller and the mark faster | a hit in the middle counts fully, a hit in the green counts a part, a miss nothing |
| **Carry water** | 15 seconds. Hold the left or right side to keep the pole level | the water left in the two buckets |
| **Pick fruit** | 16 seconds. Pull the basket under the apples | caught apples; a golden one counts three, a rotten one takes one away |

A job waits until the first tap, so the player can read how it is played. The numbers are in `assets/data/town_work.json`, `"rules"`.

**While the board, a job or its result is open, only that is on the screen** (the owner, 2026-12-30): the town and the main screen are neither
drawn nor moved. Behind the board is a dark, soft picture of a job's place.

### 2.1 What is seen, heard and felt

| When | What happens |
|---|---|
| Any tap | a ring of light under the finger |
| **Chop:** the axe | it goes back a little, comes down faster and faster with a trail, with a swish |
| a hit; the middle | the axe sticks a moment, chips fly, dust, a ring, the picture shakes; in the middle: golden light and stars too |
| a miss | dust beside the log, the log shakes |
| the halves, the next log | the halves fly apart, land in dust and stay a moment; the next log drops onto the stump |
| **Water:** walking | dust and a sound at each step, the buckets hang and swing |
| the player's push, the wind | light on the side held; wind and leaves from the side it blows |
| a spill | water over the rim, and splashes on the ground |
| **Fruit:** an apple lets go | leaves; a golden one shines and leaves a trail; each has a growing shadow where it will land |
| caught | light, a ring, the basket gives; the apples pile up in it; the sound goes up with each one in a row |
| golden, rotten | golden stars; brown dust and a shake |
| not caught | it bounces, rolls and is gone |
| the basket runs | it leans, with dust behind it |
| A job done well enough | leaves and gold rain down |

Settings > reduce effects takes away the shake, the push forward and what floats in the air.

### 2.2 Three levels (the owner, 2026-12-31)

Each job has three levels. Level 1 is the table above.

| Job | Level 2: more taps | Level 3: hold and let go in time |
|---|---|---|
| **Chop wood** | 7 hard logs, three blows each, a faster mark | 7 logs, two blows each. Hold: the axe goes up and the mark runs; let go in the green. Held too long, it misses |
| **Carry water** | 20 seconds, stronger wind, stones on the path: tap in the green to step over | 24 seconds, still stronger wind: hold, and let go in the green to jump |
| **Pick fruit** | 20 seconds, faster apples: a tap in the green shakes the branch and 3 more fall | 24 seconds: hold to bend the branch, let go in the green and 4 fall |

- **A stone not stepped over** makes him stumble: some water is lost and the pole tips. **A perfect shake** makes one of the apples golden.
- **The next level opens** after 3 goes over 80 points at the level before it, or after 30 goes at it, good or bad. A dialog says so. A go that
  was given up does not count.
- **Choosing:** the three buttons on the job's paper (keys 1, 2, 3), or "Try level 2" on the result. The paper says what the next level still
  needs. A sign in the town and a villager's errand start the chosen level. Every level counts the same for quests.
- In `town_work.json`: `"levels"` of a job, and `levelScore`, `levelGood`, `levelPlays`. `cJobMoment` (`job_moment.h`) is the timing bar of
  the water and the fruit.

### 2.3 Tilting the phone

**Carrying water, the phone can be tilted** to the left and right to keep the pole level (the owner, 2026-12-31). A finger still works, and
wins while it presses a side; a press in the middle of the picture only answers a stone and does not tip the pole.

- However the phone is held at the first tap is level. 20 degrees are the full push, under 2 degrees nothing.
- `cTiltSense` (`systems/ui/tilt_sense.h`) joins the gyroscope and the accelerometer, so it is quick and does not drift. It works upright, flat
  and with the screen turned. `app_tilt.cpp` reads the sensors, only while this job is on the screen.
- On a PC `--tilt=<degrees@frame,...>` stands for the phone (tests).
- **Not tried on a real phone yet.** A browser on an iPhone gives no motion without a permission question, which is not built: there the finger steers.

### 2.4 The debug button (the owner, 2026-12-31)

**Run from Visual Studio** (F5 or Ctrl+F5), the board has a button in its left top corner: "Debug: open all". Pressed, every level of the
jobs, every quest and every villager is open, and the pay does not run out. Pressed again, all is as it was. It is off at each start and is
not saved; the gold, items and finished quests are. The players' version never shows it.

Two more ways to levels 2 and 3 (the owner, 2026-12-31), for all four jobs:

- **On the job itself and on its result,** also when it was started at its sign in the town: "Debug: play level" with a button for each level, at
  the bottom left (upright: under the title). A press starts that job at that level at once, open or not.
- **On the debug tab** (53 §6): the row "The jobs' levels", real progress or all open. It is the same switch as the button in the corner.

## 3. The pay

| Level | Gold (50 to 100 points) | Items found |
|---|---|---|
| 1 | 6 to 16 | 1 |
| 2 | 14 to 32 | 2, better ones |
| 3 | 26 to 55 | 3, the best ones |


- **From 50 points a job is paid,** by the score. It grows by a quarter with every chapter of the first story that was
  cleared.
- **Each paid job also brings random items.** The rare ones need 90 points at level 1, 85 at levels 2 and 3.
- **Five jobs are paid between two climbs.** More can be played and still count for quests, but bring no gold and no item. Starting a
  climb gives the five back.

## 4. The quests

15 quests, all in `town_work.json`:

| Group | Quests | What they give |
|---|---|---|
| Build the town | benches, plants by the road, a market stall, a small orchard, lamps | gold, items, **and the thing stands in the 3D town from then on** |
| Help the villagers | the elder, the baker, the inn, the smith | gold and items |
| Weapon materials | sword, staff, memory blade, long bow, war hammer, greatsword | the special material the store builds that weapon from |

- **What a quest builds** is in `town.json`: a prop or tree with `"quest": "<id>"` appears once that quest is done.
- **A weapon's material** could only be won from its monster before. Its quest opens after the chapter where the monster is met, so it is a
  second way for somebody who missed it. The store still asks for its other items and its gold.

## 5. The towers' tabs

A tower's tab shows its chapters and its events that are under way or done, the same information as in the tower. Nothing is taken or
handed in there. Which events belong to which story: `tower_run.json`, `"eventFolders"`.

## 6. The pictures

All of them are photo-like pictures made on this PC by ComfyUI (Juggernaut XL): the places, the board, the paper, the cards, and the axe,
logs, buckets, apples and the others, cut out of their background.

```
python tools/art/make_work_art.py draw [name ...]   # four of each, and a sheet to choose from: Build/art_out/town_work/
python tools/art/make_work_art.py pack              # the chosen ones (PICK), to the three places below
python tools/art/make_work_fx.py                    # the particle effects: assets/media/fx/town_work.particle
```

| Where | What |
|---|---|
| `atlas/work.atlas` | every thing of the three jobs, and the light, dust, ring, drop the effects are made of: one page |
| `work/<job>.webp`, `work/<job>_soft.webp` | a job's place, and the soft one behind the board |
| `ui/photo/work/` | the board, the paper, the cards |

Pictures in a folder named `photo` are drawn smooth; the game's pixel art keeps its sharp squares.

## 7. The code

| Class | What it does |
|---|---|
| `cJobPlay` (`systems/town/job_play.h`) | one go of a small game; knows no window, so its test plays it |
| `cJobView` (`job_view.h`) | draws the job in the game layer, under the words: the place, the things, the bars, the effects and the shake for each cue |
| `cTownWorkBook` (`town_work_book.h`) | the data: jobs, quests, what is open, the pay, what stands in the town |
| `cTownWork` (`town_work.h`) | the board, the job on the screen, its result; tells the game through events |

A play says what happened and where (`sJobCue`). `cTownWork` plays its sound and says its word, `cJobView` shows its effect: one table in each.

**Speed** (2026-12-30, this PC, a frame): the jobs were drawn by the UI over the whole hidden town.

| | Before | Now |
|---|---|---|
| Debug, as run from Visual Studio | 18 to 21.5 ms (it missed 60 frames a second) | 4.1 to 4.7 ms |

In Debug the first opening of the board takes 35 ms once and the first start of a job about 85 ms once (new letters are drawn).

**Tests:** `town_work_test` (a careful player gets at least 90 in every job and level, also by tilting; somebody who does nothing never passes; how the levels open), `town_folk_test`
(the villagers find their way with everything built), and the scenarios `town_work_job`, `town_work_levels`, `town_work_quest`, `town_work_towers`.

## 8. Questions (all answered 2026-12-30)

| Question | Default | Yours | Answer |
|---|---|---|---|
| **Q322** How many jobs are paid between two climbs? | 5 | 5: enough for a potion or two, and climbing stays the main income | Yours (the owner, 2026-12-30): 5 |
| **Q323** Do the weapon materials also come from a quest right after their chapter? | yes, all six | Yes. The monster is still the faster way | Yours (the owner, 2026-12-30): yes, all six |
