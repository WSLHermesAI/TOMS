# 36. The growing town, and a battle that says what happens (2026-12-16)

中文：[zh_TW/36_TOWN_AND_BATTLE_CLARITY.md](zh_TW/36_TOWN_AND_BATTLE_CLARITY.md).

**Status: pending jobs, nothing built.** The owner's notes of 2026-12-16 (in Chinese; the original text is in the zh_TW
copy, §0), sorted into 14 jobs. Each was compared with the code and data on 2026-12-16. The questions are Q203–Q215 in
[project 13](../project/13_OPEN_DECISIONS.md) §1e.

## 1. The jobs

| Job | What the owner asked | Today | Size | Waits on |
|---|---|---|---|---|
| **Battle: say what happens** | | | | |
| **B1** | Over an attacking monster's head: what attack it uses | Partly: its next move's name and seconds show before the attack; only special attacks get a banner. Plain attacks have no name of their own | medium | |
| **B2** | After an attack: dodged, or how much HP was lost, for both sides, when the animation ends | Partly: numbers and 閃開！ / 擋下 / 招架！ / 落空！ pop up at the hit; no total for a move of several hits | medium | |
| **B3** | Anyone's move, a small monster's or the player's, gets a message: who used what | Partly: the hero's ultimate and spells, and monsters' special attacks | small, with B1 | |
| **Battle: attacks and magic** | | | | |
| **B4** | Red, yellow and blue warnings; a failed dodge costs ×1.6 (yellow) or ×1.2 (blue) | Not there: a 無法閃避 and a 無法防禦 sign, no colours, a failed dodge is the plain hit | medium | Q203, Q204, Q206 |
| **B5** | Magic cannot be dodged, only guarded | **The opposite:** a monster's spell takes the answer of its ordinary attacks, so it can be dodged | medium | Q204, Q205 |
| **B6** | Spells not learned are not shown in battle | They show in gray with the level they come at | small | |
| **B7** | Magic can be picked before the first attack | Allowed by the rules, but the button is gray at some moments (§2.5) | small | |
| **B8** | Magic flies to the monster's middle; check that the paper monsters' anchor is their middle, not the top left | The anchor is the feet, not the top left; spells aim at the fighter's box, not at the painted body (§2.6) | medium | Q207 |
| **Cameras** | | | | |
| **C1** | A camera with three steps, as a button on the screen | The walking camera has 4 view sizes, only in Settings | small | Q208 |
| **C2** | Battle camera: a hotkey turns on mouse control, a panel shows the values, Save overwrites, Default brings the original back | Not there: the numbers are edited by hand in `battle.json` | medium | Q209 |
| **Quests** | | | | |
| **M1** | Quests to beat a named monster for items and gold, such as the treasure monster that runs about | Mostly there: 6 quests of this kind (one daily), with the Treasure Imp on F12. No random or repeating treasure hunt | medium | Q210 |
| **The town** | | | | |
| **T1** | The main screen becomes a town; the many buttons go and one is left, which walks to a character's place | A tower painting with 7 side buttons; the village is a text list | large | a first town is built beside today's main screen ([39](39_TOWN_3D.md) §4.0); replacing it waits on the owner |
| **T2** | The town grows: civilization, trade, population; its look and size change; places open as people are rescued | 17 village places opened by rescue flags; no values, no look | large | T1 |
| **T3** | Not every character lives in town; some are met by chance on the road | Not there: every character has a fixed place | medium | Q215 |

## 2. Battle

### 2.1 B1, B3: who uses what

- **One message for every move:** "{who} 使出 {move}！", over the one who makes it. The same call serves the hero, small
  monsters and bosses.
- **When:** as the attack starts, so the message says what is happening now. The line with the next move and its seconds
  stays as it is.
- **A special attack keeps its rundown** (CLAUDE.md "Special attacks"): its banner already names the move, so the message
  does not repeat it.
- **Names needed:** the monsters' `"attacks"` (`enemies.json`) have none. One name per pose and kind of monster (claw,
  bite, slam, ...) is enough to start, written by `tools/make_monster_attacks.py` into `text.json`.

### 2.2 B2: the result

Shown once, after the move's animation ends. The numbers at each hit stay.

| What happened | Over whom | Message |
|---|---|---|
| The hero dodged | the hero | 閃避成功 |
| The hero guarded or parried | the hero | 擋下 / 招架, −N HP |
| The hero was hit | the hero | −N HP; on a failed dodge also ×1.2 or ×1.6 |
| The hero's move hit | each monster hit | the total of all its hits |
| The hero's move missed, or did nothing | the monster | 落空 / 無效 |

### 2.3 B4: the three colours

| Colour | Meaning | Player's answer | A failed dodge |
|---|---|---|---|
| **Red** | cannot be dodged | guard only | (the plain hit) |
| **Yellow** | a move that can be dodged | dodge (or guard) | ×1.6 damage |
| **Blue** | an ordinary attack | dodge (or guard) | ×1.2 damage |

- The colour is on the monster's "!", the dodge arrow and the attack's sign, so it is seen wherever the player looks. Each
  colour also gets its own shape, for colour-blind players.
- The multipliers and colours go in `battle.json` `"attackMoment"`; an attack in `enemies.json` can say its own.
- **It makes fights harder.** Today a failed dodge costs ×1. The balance of doc [34](34_AUTO_PLAY_AND_BALANCE.md) was made
  on that, so the auto-play runs are needed again after this job.

### 2.4 B5: magic is guard only

- The attack beat does not know that the move is a spell: it picks one of the monster's ordinary `"attacks"`, often a
  dodge. A spell must bring its own answer: guard only, red.
- **Guard is weak against magic today:** it takes off 35 % (half of the usual 70 %), a perfect guard 50 %. Once guard is the
  only answer, that decides how hard every caster hits (37 monsters have spells): Q205.
- **It meets an older idea.** Doc [27](27_ATTACK_MOMENT_AND_TOWER_RUN.md) has monsters that spray "waves" the player dodges
  one by one (44 attacks). Whether those are magic is Q204.

### 2.5 B6, B7: the spellbook

- **B6:** unlearned spells leave the list, and so does an element with nothing learned. The battle book only; the level each
  spell comes at can still be read in the menu or the level-up notice.
- **B7:** to reproduce first. The rules allow a spell as the first move, but the Magic button is:
  - hidden below hero level 2 (no spell yet),
  - gray during a boss's introduction and for 1.2 s when a monster has an opening line,
  - gray while a monster's attack runs, or while one is ready to strike.

  Proposed: at the start of a fight the button works as soon as the fight is on the screen; a press while it is gray is
  remembered, and the book opens when it can.

### 2.6 B8: where magic lands

- **Checked:** every monster animation file puts its main anchor at the **bottom middle** (the feet, `0.5, 1.0`), some parts
  a little above. None is at the top left.
- **The anchor should stay there:** it is what stands the monster on the 3D ground. At the middle, every monster would sink
  to its waist.
- **The likely cause:** a spell flies to a random point near the middle of the fighter's *box* (35–65 % across, 35–60 %
  down). A monster whose painting does not fill its box is then hit beside its body.
- **Proposed:** an **aim point** for each monster, by default the middle of its painted picture, which can be moved in the
  animation editor. Spells, arrows and hit effects all use it.

## 3. Cameras

### 3.1 C1: three steps on the screen

A small button cycles near, middle, far, and the choice is saved as the Settings row is today. The steps are data
(`stage3d.json` `"viewScales"`, now ×1, ×1.5, ×2, ×3).

### 3.2 C2: tuning the battle camera

- **Hotkey on:** the fight waits. Left drag turns round the stage, right drag moves, the wheel goes nearer or farther.
- **The panel** shows the values as they change: eye, look-at point and field of view, with sliders.
- **Save** overwrites the stage's camera in `battle.json`. **Default** brings back the original values, which are kept in the
  file beside it, so saving never loses them.
- **Hotkey off:** the fight goes on with the new camera.
- It is an object of its own (`cBattleCameraTuner`), switched in `debug.json` like the other tools.

## 4. M1: treasure hunts

Built already: the `"defeat"` quest, quests that start on entering a floor and pay at once, the run-away behaviour (doc
[31](31_MONSTER_BEHAVIOURS.md)), and the Treasure Imp on F12 with a red "!" on the mini map. To add:

- **Bounties:** quests drawn from a list (monster, count, reward), limited to floors the player has reached.
- **A treasure monster at random:** now and then one appears on a floor, with its quest.
- **Where to take them:** a bounty board, a place in the town (T1).

## 5. The town

**How it is built in 3D** (one map with plots that grow, not a map a level): doc [39](39_TOWN_3D.md), 2026-12-23.

### 5.1 T1: the town is the main screen

- The town takes the place of the main screen of doc [27](27_ATTACK_MOMENT_AND_TOWER_RUN.md) §6. The hero stands in it, and the
  buttons for quests, bag, shop, village and smith go.
- **The town is a real 3D map the hero walks in**, like the floors (Q212, the owner, 2026-12-23: yes).
- **The one button is cancelled** (Q211, the owner, 2026-12-23): a place is reached by walking there or by tapping it or
  its sign, and one button switches the whole town and the hero's view ([39](39_TOWN_3D.md) §4.0). The tower's gate is one of the places and starts a climb.
- Gold, crystals and stamina stay on the screen.

### 5.2 T2: the three values

Decided by the owner, 2026-12-23 (Q213, Q214): the table below, the values never fall, five town levels. **Nothing can be sold
before the merchant is rescued**; rescuing him opens selling, and trade counts from there.

| Value | Grows from | Gives |
|---|---|---|
| **Population** 人口數 | each rescued villager; new settlers as civilization rises | more houses and people in the streets |
| **Trade** 貿易值 | monster loot sold to the merchant, by its price | more goods in the shop, better selling prices |
| **Civilization** 文明度 | special places opened (smith, merchant, ...), plus population and trade | the town's level: its look, its size, new areas |

- **The town's level** picks its look. The five: burnt ruins, camp, village, town, city. Doc
  [23](23_STORY_REVAMP.md) §5 already says the village starts burnt and fills up.
- **Closed areas:** a blocked road opens by a rescued person, a population or a town level, as data.
- **Built already:** the 17 places and their rescue flags (`hub.json`), loot drops, and the shop's 賣出 tab (doc
  [30](30_WEAPON_UPGRADES.md) §3), where trade would be counted.
- **Saves:** the three values are saved. An old save gets its population and places from its rescue flags; its trade starts
  at 0.
- **Code:** its own system (`cTownSystem`, a new `town.json`) with a unit test, not part of cGame.

### 5.3 T3: met on the road

A character without a house can appear by chance on a road, with a talk, a small trade or a quest. Who, where and how often is
data. People the story needs never depend on chance.

## 6. Proposed order

| Step | Jobs | Why here |
|---|---|---|
| 1 | B6, B7, then B1 + B3, B2 | no answers needed; the fight is easier to read at once |
| 2 | B8, B4 + B5 | change how fights play; then new auto-play runs for the balance |
| 3 | C1, C2 | separate from the rest |
| 4 | T2's values and places, without new art | the rules can be tried on today's village list |
| 5 | T1 with the first town look, then the other looks | the largest part, mostly art |
| 6 | M1, T3 | both use places and roads of the town |

Related open questions in project 13: Q167–Q169 (the merchant's floor, when the shop and the other parts open).

## Decided on 2026-12-24

From the decision planner ([project 16](../project/16_DECISION_PLAN.md)).

| Question | Answer | Decided by |
|---|---|---|
| **Q203 Yellow or blue:** which attacks are yellow, which blue? | Yellow: attacks with danger cells, heavy blows, a boss's own moves. Blue: every other attack that can be dodged. Each colour has its own shape too | the owner |
| **Q204 Two kinds that do not fit the colours:** (a) the waves that 44 monsters spray, dodged one by one (44 attacks): are they magic, so guard only? (b) 27 attacks can be dodged but not guarded: which colour? | (a) not magic: yellow and still dodged; only real spells are red. (b) yellow, with the 無法防禦 sign | Claude |
| **Q205 Guard against magic:** once guard is the only answer, how much does it take off? Today 35 %, a perfect guard 50 %. | 70 %, a perfect guard 100 %, as for any other attack | Claude |
| **Q206 A failed dodge:** does ×1.6 / ×1.2 count when the player does nothing, or only after a wrong swipe? And what does a guard on yellow or blue do? | The mild version: a failed dodge costs normal damage (×1). The multiplier is a number in the data, so ×1.6 / ×1.2 can be tried later. A guard works as today | the owner |
| **Q207 The monsters' anchor:** it is at the feet, which stands them on the ground. Move it to the middle, or keep it and add an aim point in the middle for magic? | It stays at the feet; an aim point in the middle is added for spells, arrows and hit effects | Claude |
| **Q208 The three camera steps:** for walking, for battle, or both? Which distances? | Walking only: ×1, ×1.5, ×2 on a screen button; the Settings row goes | Claude |
| **Q209 The battle camera panel:** a tool for you, whose Save changes the game's own `battle.json` for everyone, or an option each player saves for themselves? | A tool for you, on F6, switched on in `debug.json`; the original values are kept | Claude |
| **Q210 Treasure hunts:** how often, and how many bounties at once? | 3 bounties on the board, new ones each day; a treasure monster on 1 floor in 10 | Claude |
| **Q215 Met on the road:** which road, the town's, the tower's floors, or both? Can such a person move into the town later? | Both; after the third meeting the person can be invited to live in the town | Claude |
