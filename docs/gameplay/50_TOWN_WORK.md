# 50. Work and quests in the town (built 2026-12-30)

中文：[zh_TW/50_TOWN_WORK.md](zh_TW/50_TOWN_WORK.md).

**Status: built on Windows, not on the web version. Waiting for the owner to play it.**

The owner (2026-12-30): part-time jobs for the villagers as small games (chop wood, carry water, pick fruit) that earn money and random
items; items some weapons need can also come from quests; a Quest button in the town where the player chooses which tower's quests to see,
or the town's own, with quests that help the town grow. All its pictures are to look like real life and are made with ComfyUI.

Since 2026-12-30 each quest also raises a villager's affinity, and the board has a Villagers tab: [51](51_TOWN_BONDS.md).

Since 2026-12-31 there are two more jobs, digging ore and hunting (§2.3, §2.4), and the missions that build the ruined village again stand at the top of the board:
[53](53_TOWN_REBUILD.md).

## 1. The notice board

**Quests** (任務) in the town and on the main screen opens the board.

- **The tabs:** the town, then one for each tower story. In the town it opens on the town's tab, elsewhere on the first tower's.
- **The town's tab** lists the jobs, then the quests in three groups: *build the town*, *help the villagers*, *weapon materials*. Finished
  quests go to the end of their group.
- **A quest** is taken, worked on, and handed in on the board. Items it asks for leave the bag when it is handed in. A closed quest says what
  opens it (a chapter, or another quest).
- **Keys:** arrows choose a row or a tab, Enter does it, Esc closes. A finger or the mouse works everywhere.

Five signs in the town (砍柴, 挑水, 撿水果, 挖礦, 打獵) start their job at once when the hero walks up to them.

## 2. The five jobs

This is level 1 of each; the harder levels are in §2.2. Each job is played with another skill (the owner, 2026-12-31: "the small games are too
much alike"): timing, balance, catching, fast tapping, quick reactions.

| Job | What the player does | The score |
|---|---|---|
| **Chop wood** | 7 logs. Hold: the axe goes up and the white mark runs; let go in the green part. The green part gets smaller and the mark faster | a hit in the middle counts fully, a hit in the green counts a part, a miss nothing |
| **Carry water** | 15 seconds. A big arrow shows which way the wind blows; hold the other side to keep the pole level | the water left in the two buckets |
| **Pick fruit** | 16 seconds. Pull the basket under the apples | caught apples; a golden one counts three, a rotten one takes one away |
| **Dig ore** | 24 seconds, 3 rocks at once. Tap the ring on a rock fast; leave a rock before it gets too hot (§2.3) | the rocks opened, out of 8 |
| **Hunt** | 8 animals. A bush rustles, an animal comes out: hold to draw the bow, aim ahead of it, let go (§2.4) | each animal by how quickly it was hit |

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
| the player's push, the wind | light on the side held; at level 1 wind and leaves from the side it blows (no sign of it at levels 2 and 3) |
| a spill | water over the rim, and splashes on the ground |
| **Fruit:** an apple lets go | leaves; a golden one shines and leaves a trail; each has a growing shadow where it will land |
| caught | light, a ring, the basket gives; the apples pile up in it; the sound goes up with each one in a row |
| golden, rotten | golden stars; brown dust and a shake |
| not caught | it bounces, rolls and is gone |
| the basket runs | it leans, with dust behind it |
| **Mine:** a tap; hot | sparks and splinters, the rock shakes; hot, it glows and steams, with the words "too hot" |
| a rock opened; blown up | it breaks in two; fire, smoke and a shake |
| the powder keg | it drops in with a burning fuse and blinks before it goes; lit, one great blast opens every rock |
| **Hunt:** a bush | it rustles, with leaves, where the animal will come out |
| the arrow; a hit | the bow turns to the place and the arrow flies; stars and a ring, a golden one when it was quick |
| A job done well enough | leaves and gold rain down |

Settings > reduce effects takes away the shake, the push forward and what floats in the air.

### 2.2 Three levels (the owner, 2026-12-31)

Each job has three levels. Level 1 is the table above.

| Job | Level 2 | Level 3 |
|---|---|---|
| **Chop wood** | 8 logs: tap while the mark is over the green part | 7 hard logs, three blows each, a faster mark |
| **Carry water** | 18 seconds, no arrow: see which way the pole tips. The green part is 30 % of the bar (level 1: 40 %) | 20 seconds, no arrow, the green part is 20 %, and the wind changes about every second instead of every 2 to 3 |
| **Pick fruit** | 20 seconds, faster apples: a tap in the green shakes the branch and 3 more fall | 24 seconds: hold to bend the branch, let go in the green and 4 fall |
| **Dig ore** | 26 seconds, 4 rocks, 10 to open; the ring moves every 4 taps, a rock is hot sooner | 28 seconds, 5 rocks, 12 to open; the ring moves every 2 taps, the kegs stay a shorter time |
| **Hunt** | 10 deer and foxes: they stop for 0.9 down to 0.55 seconds | 12 boars and wolves: they do not stop, and cross in 2.7 down to 2 seconds |

- **Chopping was moved about** (the owner, 2026-12-31): the old level 3 (hold and let go) is now level 1, made easier; the old levels 1 and 2 are
  now 2 and 3. **The water** was too hard: the wind is much weaker, and the stones to step over are gone.
- **A perfect shake** makes one of the apples golden.
- **The next level opens** after 3 goes over 80 points at the level before it, or after 30 goes at it, good or bad. A dialog says so. A go that
  was given up does not count.
- **Choosing:** the three buttons on the job's paper (keys 1, 2, 3), or "Try level 2" on the result. The paper says what the next level still
  needs. A sign in the town and a villager's errand start the chosen level. Every level counts the same for quests.
- In `town_work.json`: `"levels"` of a job, and `levelScore`, `levelGood`, `levelPlays`. `cJobMoment` (`job_moment.h`) is the timing bar of
  the fruit.

### 2.3 Digging ore (the owner, 2026-12-31)

It was nearly the same as chopping. Now it is fast tapping (`cMinePlay`, `job_play_mine.h`).

- **The rocks** stand side by side, each with a ring. Taps on the ring open it; the yellow bar under it shows how far it is. An opened rock is
  followed by a new one.
- **What was done fades** (the owner, 2027-01-02): a rock left alone for 0.6 s slowly loses its progress, 0.6, 0.8 and 1 tap a second by level, so
  turning between rocks is a race.
- **The heat:** each tap also makes the rock hotter (the red bar). Left alone, it cools. Warned by "too hot", the player goes to another rock;
  at the end of the red bar it **blows up**: the rock is lost, one is taken from the count, and nothing can be tapped for 0.9 seconds.
- **The powder keg** comes from time to time and stays 3 seconds (1.7 at level 3). **One tap on it opens every rock on the screen.**
- **Keys:** ← → choose a rock or the keg, Space strikes.
- Rules: `rocks`, `opened` (for 100 points), `taps`, `heatTaps`, `cool`, `decay`, `spotTaps`, `kegMs`, `kegStayMs`.

### 2.4 Hunting (the owner, 2026-12-31)

A new job for quick reactions (`cHuntPlay`, `job_play_hunt.h`). Its sign stands at the edge of the woods in the west.

- **An animal** is announced by a rustling bush, comes out, and runs off on the other side.
- **The shot** (the owner, 2027-01-02): hold to draw the bow (0.6 to 0.65 s for a full draw), move to aim, let go. The arrow takes 0.3 to 0.9 s to get
  there, the less the further the bow was drawn, so the player aims **where the animal will be**. Hardly drawn, it falls short. A plain click hits
  nothing. Keys: hold Space, the arrows aim.
- **The score of a hit** is 100 when it was quick, down to 70 when the animal was nearly gone; one that got away gives nothing. After each arrow
  the bow needs 0.35 to 0.45 seconds, so shooting at random does not help.
- **The animals:** hare and pheasant at level 1, deer and fox at level 2, boar and wolf at level 3.
- **The pay** is a little higher than the others'; feathers, bowstrings, bones, stew and star dust are found. No quest asks for hunting.
- Rules: `count`, `animals`, `standMs` (how long it stops), `crossMs` (how long it runs), `waitMs`, `quickMs` (a hit in this time is quick), `drawMs`, `flyMs` (the
  flight, fully drawn and hardly drawn), `reloadMs`.

### 2.5 Tilting the phone

**Carrying water, the phone can be tilted** to the left and right to keep the pole level (the owner, 2026-12-31). A finger still works, and
wins while it presses a side.

- However the phone is held at the first tap is level. 20 degrees are the full push, under 2 degrees nothing.
- `cTiltSense` (`systems/ui/tilt_sense.h`) joins the gyroscope and the accelerometer, so it is quick and does not drift. It works upright, flat
  and with the screen turned. `app_tilt.cpp` reads the sensors, only while this job is on the screen.
- On a PC `--tilt=<degrees@frame,...>` stands for the phone (tests).
- **Not tried on a real phone yet.** A browser on an iPhone gives no motion without a permission question, which is not built: there the finger steers.

### 2.6 The debug button (the owner, 2026-12-31)

**Run from Visual Studio** (F5 or Ctrl+F5), the board has a button in its left top corner: "Debug: open all". Pressed, every level of the
jobs, every quest and every villager is open, and the pay does not run out. Pressed again, all is as it was. It is off at each start and is
not saved; the gold, items and finished quests are. The players' version never shows it.

Two more ways to levels 2 and 3 (the owner, 2026-12-31), for all five jobs:

- **On the job itself and on its result,** also when it was started at its sign in the town: "Debug: play level" with a button for each level, at
  the bottom left (upright: under the title). A press starts that job at that level at once, open or not.
- **On the debug tab** (53 §6): the row "The jobs' levels", real progress or all open. It is the same switch as the button in the corner.

## 3. The pay

| Level | Gold (50 to 100 points) | Items found |
|---|---|---|
| 1 | 6 to 16 | 1 |
| 2 | 14 to 32 | 2, better ones |
| 3 | 26 to 55 | 3, the best ones |

Mine and hunt pay a little more (`"gold"` of the level).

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
| `atlas/work.atlas` | every thing of the five jobs, and the light, dust, ring, drop the effects are made of: one page |
| `work/<job>.webp`, `work/<job>_soft.webp` | a job's place, and the soft one behind the board |
| `ui/photo/work/` | the board, the paper, the cards |

Pictures in a folder named `photo` are drawn smooth; the game's pixel art keeps its sharp squares.

## 7. The code

| Class | What it does |
|---|---|
| `cJobPlay` (`systems/town/job_play.h`) | one go of a small game; knows no window, so its test plays it |
| `cMinePlay`, `cHuntPlay` (`job_play_mine.h`, `job_play_hunt.h`) | the two jobs that share little with the others; `cJobPlay` owns one |
| `cJobView` (`job_view.h`) | draws the job in the game layer, under the words: the place, the things, the bars, the effects and the shake for each cue |
| `cTownWorkBook` (`town_work_book.h`) | the data: jobs, quests, what is open, the pay, what stands in the town |
| `cTownWork` (`town_work.h`) | the board, the job on the screen, its result; tells the game through events |

A play says what happened and where (`sJobCue`). `cTownWork` plays its sound and says its word, `cJobView` shows its effect: one table in each.

**Speed** (2026-12-30, this PC, a frame): the jobs were drawn by the UI over the whole hidden town.

| | Before | Now |
|---|---|---|
| Debug, as run from Visual Studio | 18 to 21.5 ms (it missed 60 frames a second) | 4.1 to 4.7 ms |

In Debug the first opening of the board takes 35 ms once and the first start of a job about 85 ms once (new letters are drawn).

**Tests:** `town_work_test` (a careful player gets at least 90 in every job and level, also by tilting; one who reacts a quarter of a second late still passes; somebody who does nothing never passes; how the levels open), `town_folk_test`
(the villagers find their way with everything built), and the scenarios `town_work_job`, `town_work_hunt`, `town_work_levels`, `town_work_quest`, `town_work_towers`.

## 8. Questions (all answered 2026-12-30)

| Question | Default | Yours | Answer |
|---|---|---|---|
| **Q322** How many jobs are paid between two climbs? | 5 | 5: enough for a potion or two, and climbing stays the main income | Yours (the owner, 2026-12-30): 5 |
| **Q323** Do the weapon materials also come from a quest right after their chapter? | yes, all six | Yes. The monster is still the faster way | Yours (the owner, 2026-12-30): yes, all six |
