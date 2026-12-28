# 49. Ten Years Later: the new story after the last boss (plan, 2026-12-28)

中文：[zh_TW/49_TEN_YEARS_LATER.md](zh_TW/49_TEN_YEARS_LATER.md).

**Status: the whole story is built (2026-12-28, Windows): T1 (§11), chapter 1 (§12), chapters 2–5, the last boss, the four endings and weapon levels 11–15 (§13). Leo at 22, Nia and her help in a fight: §14. Not built: new music, the town's changes.** All questions are decided (2026-12-28, §10).

The owner (2026-12-28): a whole new story, like a DLC. The same hero, after he beat the last boss. The boss did not really die, for a
reason in the story, and comes back ten years later. The hero keeps his attributes, his level, his weapons and all his items, so the
new magic tower is stronger. ("Magic town" is read here as the magic **tower**; the town has grown too, §4.)

## 1. The story in short

Ten years ago Leo, twelve years old, beat the Hollow God and poured all his Godborn power back into the Star of Peace. The Star was lit and
everybody went home.

On the tenth Festival of the Star the light goes out. The tower stands up again, taller than before. A nine-year-old girl, Nia, has
walked into it alone, because "my friend in the Star is lonely".

Leo is twenty-two. He takes his old weapon from the wall and climbs again. At the top the god is waiting, and it has Leo's own face:
**the face of the twelve-year-old boy he left behind.**

- **The first story:** a child climbs to bring his parents home.
- **This story:** a grown man climbs to bring home a child. The child turns out to be himself.

## 2. Why the boss did not die

What the first story shows, unchanged (`dialogue/c7_star.json`): the Hollow God falls, becomes black mist and **slips back into the crack in
the Star**. Then Leo pours the power into the Star and it is lit.

What nobody knew:

1. **The god was inside when the Star closed.** The light did not kill it. It locked it in.
2. **Leo gave it what it had always wanted.** It wanted a Godborn body. The power Leo poured in had been part of him since he was born, and it
   still had his shape: a boy of twelve. The god put it on.
3. **The boy is real.** He has Leo's memories up to that night. He thinks: "I lit the Star. Then everybody went home, and nobody came back for
   me." He has been alone in there for ten years.
4. **The god was a child once.** It is the first Godborn, who climbed the tower long ago. Nobody waited for him at home, so nobody came for him,
   and what was left of him was only hunger. That is why it is called hollow.

So the enemy is two in one: **the Hollow**, which must be stopped, and **the Boy**, who must be fetched. The player learns this step by step (§5).

**Why the tower is stronger.** It is built from everything Leo poured in: every monster he ever beat. The tie between Leo and that power was
never cut, so **whatever Leo learns, the tower learns too**. This is the story's own reason for monsters that grow with the hero (§6.2).

**Why Leo is still strong.** The god's power left him. His level, his attributes and his skill with a weapon were his own work. The monster cards are
his memories, and he gave none of those away.

## 3. How each first ending leads here

The new story starts from any of the four endings. The Boy is in the Star each time.

| The first ending | The ten years | What is different in the new story |
|---|---|---|
| **Home** (`e_home`) | as §1 | the standard line |
| **Everyone Home** (`e_secret`) | as §1, with everybody saved | everyone in the town helps; the best ending needs fewer steps |
| **The Avenger** (`e_avenger`) | Leo lives alone near the scorched oak | if Bran is dead, chapter 3 is about his grave and his letters instead of him; Nia lives with Mira |
| **The dark one** (`e_god`) | Leo was the god for one year. Liora and Kai climbed and poured the power out of him; it went into the Star | some people are still afraid of him. He begins with less trust and hears "I know that voice" |

Bran, Vorkath, the Slime King and Mira are there, or not, by what the player did (`c5.*`, `c7.*`, `home.*`). A save with none of these flags counts as
Home, with Bran spared.

## 4. The people, ten years later

| Who | Then | Now |
|---|---|---|
| **Leo** | 12, an orphan | 22. Mends roofs, teaches children to hold a bow, is bad at being famous |
| **Nia** (new) | – | 9. Found as a baby at the tower's door in the winter after the Star was lit; Bran brings her up. Her palms glow. She talks to the Boy through the Star. Brave, stubborn, asks "why?" about everything |
| **Liora** | the sealed princess | the queen. Climbs out of council meetings by the window. She lit the Star, so she feels guilty first |
| **Kai** | the knight | captain of the guard, a bad knee, still in front |
| **Mira** | the girl with the spoon | the schoolteacher. The spoon hangs over the blackboard |
| **Bran** | Grey Mask | the lamplighter. Lights every lamp himself, every evening |
| **Pip** | the greedy merchant | "Pip & Co. Tower Tours". He sold tickets to the tower, the season pass included. He is very sorry and gives no refunds |
| **Tobi** | the village boy | 20, a guard recruit who knows every story about Leo, all of them wrong |
| **Sir Wobbles** | the slime knight | in charge of a school for young slimes |
| **Mom and Dad** | stolen and saved | older. Dad's hands shake. The stew is the same |
| **The elder** | the village's head | died in peace last winter. His chair is still in the square (Q317) |
| **Vorkath** | the Sorcerer King | if spared: an old man growing pumpkins badly, the only one who knows how a seal works |

**The town** is the 3D town grown once more: a festival square, the school, Pip's ticket office, lamps along the road. Everybody rescued in
the first story still lives there.

**The tone** stays: a sincere story, comedy from the people. The first story asked "will somebody come for me?" This one asks "whom did I forget?"

## 5. The five chapters

25 floors, N01–N25. Each chapter is one climb with a boss, as today. Each has a choice that counts later.

**The way is 3 tiles wide** (the owner, 2026-12-28). A floor is a grid of cells with walls one tile thick between them. In The Orphan's Story a cell is
2 × 2 tiles; in Ten Years Later it is 3 × 3. The walls stay one tile. A floor with as many cells is about a third longer and wider: 14 × 10 cells
are 43 × 31 tiles in the old story and 57 × 41 here. The old floors do not change. Chapter 1's floors are made this way (§12).

### Chapter 1: The Tenth Festival (N01–N05) — wood, then castle

- **The opening:** the festival. Leo is asked for a speech and hides. Nia asks him: "Did you say goodbye to him?" "To whom?" The Star goes out.
- **N01–N02:** the tower's lowest floors are still Pip's tour: signs, a gift shop, a cardboard Hollow God. Tourists have to be led out.
- **N03:** Tobi, who ran in first to be a hero, up a pillar with a slime under him.
- **N04:** Nia's drawing on the wall: two children holding hands. One of them has Leo's bow.
- **N05, boss: the Remembered Gearjaw.** The guard Leo beat at twelve, with cracks of starlight. It knows his old moves.
- **Choice:** send Tobi home, or let him hold the gate.

### Chapter 2: The Village That Never Burned (N06–N10) — forest, wood

- The stairs open onto Leo's village, whole, on the evening before the fire. A Mom and a Dad who never aged set the table for three.
- The dead elder sits in his chair and is glad to see him. The tower gives people back what they lost, and then keeps them.
- Tour visitors live here and do not want to leave. Leo must talk them out of it, one by one.
- **N10, boss: the Night of the Fire.** The village burns again. This time he is strong enough to stop it, and it changes nothing.
- **Choice:** what to tell the elder. The truth, or one more quiet evening.

### Chapter 3: The Book of the Forgotten (N11–N15) — ice, castle

- A frozen library with the names of all the children nobody came for. The oldest page has no name, only a small handprint.
- **Bran** has followed Nia up the tower. He was once too late for his sister. (If he is dead: his letters, and his mask on the reading desk.)
- **N14:** Nia is found, and does not want to be saved. "You are all here for me. Who is here for him?" She goes on up.
- **N15, boss: the Faceless Captain.** Grey Mask as he would be if nobody had ever forgiven him.
- **Choice:** Nia climbs along with Leo, or goes home with Bran.

### Chapter 4: The Hundred Years (N16–N20) — sand, lava

- Vorkath's memory: the hundred years he held the door alone. If he lives, he walks with Leo and is ashamed; if not, only his voice.
- **The truth:** he knew what the god had been. He met the first Godborn's shadow and heard a child crying. He sealed the door all the same.
- **N19:** through the last mirror Leo sees the Boy, and the Boy sees him. "You got old."
- **N20, boss: Vorkath in his best years**, young and without doubt, the strongest wizard of his time.
- **Choice:** forgive Vorkath's silence, or not.

### Chapter 5: The Boy in the Star (N21–N25) — crystal, shadow

- The tower is made of Leo's childhood now. Each floor is one evening from the ten years in which he did not come.
- **N22:** the Boy sends his only friends to stop Leo: the monsters Leo beat, small and tame.
- **N24:** the last evening in the village. The town's people, each with one thing for the Boy: a bread, a drawing, a bad joke, the spoon.
- **N25, the last boss, in three phases:**
  1. **The Boy:** fights with **the weapon the player has used most**, with its real moves.
  2. **The Hollow God:** tears itself out of him, in its full shape. The real test.
  3. **The door:** no more fight. The Hollow pulls the Boy back into the dark. The player holds his hand, with marks to press in time, and calls
     him with what the town sent.
- **Then the choice**, and the ending.

### The endings

| Ending | How | What happens |
|---|---|---|
| **Two Bowls More** (best) | the Boy held; Nia trusted; at least four of the five gifts; the elder told the truth | the Boy walks out of the tower on his own feet. Leo gets a little brother. The first Godborn is given a name, and sleeps. Mom puts two more bowls on the table |
| **Whole Again** (good) | the Boy held | the Boy goes back into Leo's heart. The tower falls silent for good. Leo laughs like a twelve-year-old for the first time in ten years |
| **The Lamplighter** (bittersweet) | Leo takes his place | Leo stays in the Star so that it stays lit. Every year the town rings a bell, and every year the Star blinks once |
| **Ashes** (dark) | the Boy struck down | the god is dead, really this time. So is the Star. Leo cannot remember his own childhood any more |

## 6. The hero keeps everything, so the tower is stronger

### 6.1 What he keeps

| Kept | How it works today |
|---|---|
| Level, EXP, attribute points | one hero for every story in "Choose a story"; an ending saves him and does not reset him |
| Every weapon with its level and EXP, armour | the same |
| Items, materials, keys, gold, crystals, cards, skills, spells | the same |
| The choices of the first story | the flags of the same save |

**The new story is a fourth entry in "Choose a story"**, open once the last chapter of The Orphan's Story is cleared (at once in a run from Visual Studio or a web page on this computer, Q313). The older stories stay playable with the
same hero. Four tests check that the hero is complete after each ending (§11).

### 6.2 How strong the monsters are

The first story is finished at about **Lv 24–28** (auto-play, doc [34](34_AUTO_PLAY_AND_BALANCE.md) §13). Each new chapter has its own level:

| Chapter | Its level | The hero at that level: ATK / DEF / HP | EXP to the next chapter's level |
|---|---|---|---|
| 1 | 28 | 480 / 131 / 276 | 328,000 |
| 2 | 32 | 785 / 156 / 322 | 347,000 |
| 3 | 36 | 1,039 / 181 / 375 | 366,000 |
| 4 | 40 | 1,127 / 227 / 476 | 367,000 |
| 5 | 44 | 1,414 / 287 / 626 | (Lv 48: 710,000) |

(From `stats.json`, without weapon and points. A level past 28 costs about 82,000 EXP, so the new monsters must give much more EXP than the old ones.)

**A hero who is already stronger still gets a fight.** The monsters' level is set when a climb starts, and stays for that climb:

> monster level = the chapter's level + 70 % of the levels the hero has above it

| Hero | Chapter 1's monsters | Who is ahead |
|---|---|---|
| Lv 25 | Lv 28 | the monsters: the chapter list shows "recommended Lv 28" |
| Lv 28 | Lv 28 | even |
| Lv 40 | Lv 36 | the hero, a little |
| Lv 60 | Lv 50 | the hero, clearly |

- **Growing always pays:** 30 % of every extra level, and all of the weapon levels, attribute points, armour and skills, are the player's to keep. The monsters
  do not follow those.
- **A level is never lost to them:** the level table is uneven, so past the chapter's level the monsters also never get more than 70 % of what the hero's own numbers
  gained.
- **Never lower:** a chapter does not get easier than its own level.

### 6.3 The weapons grow on

- **Levels 11 to 15** for every weapon he owns, at the smith, as today: EXP makes it ready, then gold and a material. New material: **star shards**, from the new
  tower only.
- **Level 15 is the awakening:** the weapon's ultimate becomes stronger and gets starlight in its effects.
- No old weapon is replaced by a better one from a chest. The old bow stays the bow.

### 6.4 New in a fight

- **Remembered monsters:** today's monsters with star cracks. They have seen the hero's moves: after the same command three times in a row, they are ready
  for it (built: §12). That makes the player change weapons, spells and commands.
- **Bosses with phases** as built in doc [42](42_MODERN_BATTLE.md).
- **Nia's help** (if she climbs along): once a fight she shows the next attack early.

**Seen on the way:** by `enemies.json` the first story's last boss, the Hollow God on F35, is weaker (HP 1,300, ATK 58) than Vorkath two floors
before (HP 3,725, ATK 118). For a story about this boss coming back, the first meeting should be the hardest fight (Q321).

## 7. What exists and what must be made

| | There already | New |
|---|---|---|
| Floors | the editor, 10 looks (ice, sand, lava and crystal hardly used in the story) | 25 maps |
| Monsters | 117 models, 25 boss models | the star cracks (one effect for all); the Night of the Fire; young Vorkath and the Faceless Captain as variants of today's |
| The Boy | **today's hero model is the Boy** | nothing |
| Leo at 22 | the skeleton, clips and weapons | one new model |
| Nia | the town people's shared animations | one model, a talk picture |
| The others | all 21 people | older clothes or hair, only where it matters: Mira, Tobi, Liora, Kai |
| Story | talks, events, choices, missions, endings | about 30 events, 10 side quests, 4 endings, in Chinese and English |
| Code | the story list, climbs, weapon levels, phases | the monster level rule, weapon levels 11–15, monsters that remember a command, the Boy with the player's weapon, the last phase |
| Music | the tools | a festival, the false village, the last boss |

**Cinematic scenes:** the big moments (the festival, the Boy in the mirror, the last door) suit them. The baker's scene on F03 has to be judged first
([48](48_CINEMATIC_STORY.md)), so everything is written as talks, and these three can become scenes later.

## 8. The order of work

| Step | What | You can then |
|---|---|---|
| **T1** | The save test after each ending; the fourth story in the list; the monster level rule, tried on one floor | climb a test floor with your own hero |
| **T2** | **Chapter 1 complete**: 5 floors, the festival, Nia, Tobi, Pip, the boss | **play it and judge** the story, the tone and the difficulty |
| **T3** | Leo at 22 and Nia in 3D; weapon levels 11–15 | see your weapons grow on |
| **T4** | Chapters 2 and 3 | |
| **T5** | Chapters 4 and 5, the last boss, the endings | play it through |
| **T6** | Balance with auto-play, for heroes of Lv 28, 40 and 60; music; the town's changes | |

Each step stops for your word. Windows first; the web when you ask.

## 9. Risks

- **The level table is uneven.** From Lv 28 to 32 the attack grows by 64 %, from 36 to 40 by 8 %, and from 60 to 99 almost not at all. The monster rule reads the
  same table, so fights stay fair (with the limit in §6.2), but levels above 60 feel like nothing. If players get there, the table needs work.
- **Monsters that grow can make levels feel useless.** That is why they follow only 70 %, and never the weapons.
- **Four starting points** (§3) multiply the talks. Only chapter 3 and a few lines change; the maps and bosses are the same.
- **The last phase has no fight in it.** It must be tried early with plain figures.

## 10. The questions and the owner's answers

| # | Question | Default | Yours | Answer |
|---|---|---|---|---|
| **Q311** | The boss's secret: it comes back in the shape of twelve-year-old Leo, whom he left in the Star | nothing is built | Yes: it follows from the first ending as written, and the last fight is about someone, not only something | **As recommended** (the owner, 2026-12-28) |
| **Q312** | How long is it? | nothing is built | 5 chapters of 5 floors; chapter 1 first, then you judge | **As recommended** (the owner, 2026-12-28) |
| **Q313** | Who may start it? | nothing is built | Only a save that finished The Orphan's Story, with any ending | **Only after The Orphan's Story; a run from Visual Studio, or the web version opened on this computer (localhost, 127.0.0.1), can play it at once** (the owner, 2026-12-28) |
| **Q314** | How do monsters follow a strong hero? | fixed numbers, as today: a Lv 60 hero wins everything in one hit | 70 % of his extra levels, never his weapons (§6.2) | **As recommended** (the owner, 2026-12-28) |
| **Q315** | How do the old weapons grow? | they stop at level 10 | Levels 11–15 for all, awakening at 15; no better weapon in a chest | **As recommended** (the owner, 2026-12-28) |
| **Q316** | Who took the dark ending: may they play it? | nothing is built | Yes: Liora and Kai pulled him out after a year (§3) | **As recommended** (the owner, 2026-12-28) |
| **Q317** | Has the elder died in the ten years? | he lives, as in the town today | Yes, in peace, in the new story only: chapter 2 needs somebody Leo really misses | **As recommended** (the owner, 2026-12-28) |
| **Q318** | Does Leo look 22? | today's model | Yes, one new model in step T3; chapter 1 is tried with today's | **As recommended** (the owner, 2026-12-28) |
| **Q319** | How does it reach the player? | part of the game's data | Part of the game, no separate pack; on the web its floors are downloaded when needed, as today's are | **As recommended** (the owner, 2026-12-28) |
| **Q320** | The name | 「十年後」 / Ten Years Later | 「十年後：星星裡的孩子」 on the ending screen only; before it just 「十年後」, or the name gives the secret away | **As recommended** (the owner, 2026-12-28) |
| **Q321** | Make the first story's Hollow God stronger than Vorkath? | stays weaker | Yes, checked with auto-play | **As recommended** (the owner, 2026-12-28) |

## 11. What is built: T1 (2026-12-28, Windows)

(The trial floor N00 was replaced by chapter 1 the same day, §12; the numbers in the table below are the trial's.)

| What | How it works | Where to change it |
|---|---|---|
| **The fourth story** | "Ten Years Later" in "Choose a story", for now with one chapter: the trial floor "The Gate of Memory" (N00). It opens after the last chapter of The Orphan's Story; at once in a run from Visual Studio (F5 or Ctrl+F5) or a web page on this computer. Nothing is marked as cleared by that | `tower_run.json` `"later"`, `"developerOpen"`; `developer_run.cpp` |
| **An ending finishes chapter 7** | An ending starts at the Star, so the hero never walked up the last stairs and chapter 7 was never marked cleared. Now each of the four endings does it, also for a save that has already seen one. The Challenge Tower VII opens by the same rule | `endings.json` `"chapter"` |
| **Monsters that follow the hero** | §6.2, set when the climb starts. The chapter's row says "for Lv 28", and the monsters' level when it is higher | `tower_run.json` `"monsterLevel"`, and a chapter's `"level"`, `"fromLevel"`, `"hpX"`, `"atkX"`, `"defX"`, `"expX"`, `"goldX"`; `monster_level.cpp` |
| **The trial floor** (gone) | six monsters of the last floors, then the Echo of the Gearjaw Sentinel with its rounds (1, 2, 4) before the stairs. Its map, monsters and pay are only for trying the rules; its cells are 3 × 3 (§5) | – |

**How a fight comes out**, worked out with the game's damage formula (the level table plus 160 ATK for weapon and points; not measured by playing):

| Hero | Monsters | Hits to beat a ghost maiden | Hits to beat the boss | A boss hit takes |
|---|---|---|---|---|
| Lv 28 | Lv 28 | 3.1 | 23 | 17 % of his HP |
| Lv 40 | Lv 36 | 3.0 | 22 | 11 % |
| Lv 50 | Lv 43 | 1.5 | 11 | 9 % |
| Lv 60 | Lv 50 | 2.1 | 15 | 12 % |
| Lv 80 | Lv 64 | 2.9 | 21 | 11 % |

Every stronger hero has it easier than the Lv 28 one, but not evenly: that is the level table (§9).

**Tests:** `unit.monster_level_test`; scenarios `later_locked`, `later_developer`, `later_strong_hero`, `later_fight`, `later_cleared`, and
`later_after_home`, `_secret`, `_avenger`, `_god` (saved, loaded again: level, numbers, weapon and its level, items, money and cards the same).

**Not tried:** the web page on this computer (the web version is built only when you ask), and a start from Visual Studio itself.

## 12. What is built: T2, chapter 1 "The Tenth Festival" (2026-12-28, Windows)

**To play it:** main screen > choose a story > Ten Years Later > chapter 1 (made for Lv 28). It takes about 15–20 minutes of walking and fighting, without reading.

| Floor | What happens |
|---|---|
| **N01 The Ticket Office** (wood, 29 × 21) | On arriving: the festival, Nia, the Star goes out. The page about the people changes after the dark ending, and when Bran is dead. Pip and his closed ticket desk; the board; the cardboard god with a hole for a face; two tourists. The scholar explains the remembered monsters. A yellow door: the VIP room |
| **N02 The Gift Shop** (wood, 33 × 25) | A slime pupil of Sir Wobbles minds the shop (the store). Two more tourists; with all four out, Pip sends up a parcel, "free". Nia's first drawing. A blue door. **Boss:** the Remembered Hivebear |
| **N03 The Hero up the Pillar** (castle, 33 × 29) | Tobi and the slimes under him. **The choice:** send him home (his pack: 2 red potions, 1 magic potion) or let him hold the gate. The second drawing |
| **N04 The Drawn Wall** (castle, 37 × 29) | Nia's big drawing: the boy carries Leo's old bow, with a notch nobody else knows about. **Boss:** the Remembered Cragtortle |
| **N05 The Sentinel's Memory** (castle, 33 × 25) | Nia's voice ahead. Tobi's choice shows: from the gate he shouts that the way back is safe, and Leo is healed; from his pack comes a warm rice ball. **Boss:** the Remembered Gearjaw Sentinel with its rounds (1, 2, 4); then a child's voice, "You don't remember me" |

| Part | How it works | Where to change it |
|---|---|---|
| **Remembered monsters** | On these floors a small monster of the first floors has the numbers of one from the last floors; its look, attacks and drops stay its own. It is called "Remembered Slime", glitters with starlight on the map and stands in blue light in a fight | a floor's `"echoes"` (`"as"`, or its own `hp`, `atk`, `def`, `exp`, `gold`, `atk_interval_ms`); `memory_echo.*` |
| **It knows this move** | The same command three times in a row: a warning. The fourth and further ones do half their damage ("Seen through!"), until the hero does something else; a potion or a guard counts as that | `battle.json` `"memory"` |
| **A talk on arriving** | An event may start when the hero comes to a floor: `"trigger": {"on": "floorEntered", "floor": "N01"}`, once a save. **The event editor does not list this trigger yet** | `events/later1/` |
| **The maps** | From plans of cells. The tool also checks them: every way 3 tiles wide, everything reached, a key before its door | `tools/make_later_floors.py`; after that the stage editor |
| **The story** | 21 talks, 14 events, 4 people, Traditional Chinese and English. A line break in a talk is now shown as one, in every talk of the game | `dialogue/n1_*.json`, `events/later1/`, `npcs/` |
| **The pay** | EXP × 2.5, gold × 8 of the monsters' own | `tower_run.json` `"n_01"` |

**The difficulty, measured with auto-play** (8 runs from N01 to the end, seeds 1–4; a hero as he comes out of the first story: Lv 24, bow, ATK about 460, DEF 180, HP 323, 45 HP potions):

| Player | Finished | Lv at the end | Potions left | The most HP lost in one fight |
|---|---|---|---|---|
| does 60 % right | 4 of 4 | 30–31 | about 60 | 46–176 |
| does 80 % right | 4 of 4 | 30–31 | about 60 | 20–66 |

- **It is on the easy side for a hero with a full bag.** He ends with more potions than he brought. To make it harder, raise the chapter's `"atkX"`.
- **A hero with only the table's numbers does badly:** Lv 28 with DEF 131, no points spent and 8 HP potions was beaten in 8 of 8 runs, 7 of them on N02 (measured before the last changes). That is a hero nobody has after 35 floors.
- **Found by these runs and mended:** the remembered Slime kept its old rhythm, one attack a second, with the strength of a late monster. Now it is one in three seconds.

**Tests:** `unit.memory_echo_test`, `data.later_floors`; scenarios `later_festival`, `later_festival_dark`, `later_tourists`, `later_tobi`, `later_tobi_gate`, `later_seen_through`, `later_cleared`.

**Not there yet:** Leo and Nia in their own 3D models (T3: until then the hero looks twelve), a festival tune, the festival as a cinematic scene. **Not tried:** a person playing it from start to end, a gamepad, the web.

## 13. What is built: chapters 2 to 5, the endings, weapon levels 11–15 (2026-12-28, Windows)

The owner: "I wanna build it first check later so please build as many as you can". So these steps did not stop for a word between them.

| Chapter | Its floors | The story | Its choice | Its boss |
|---|---|---|---|---|
| **2 The Village That Never Burned** | N06–N10 | the evening before the fire; a Mom who has not aged; the elder in his chair; three visitors who will not leave (all three out: a parcel) | tell the elder the truth, or give him one more evening | The Night of the Fire |
| **3 The Book of the Forgotten** | N11–N15 | a frozen library; three names read aloud light the lamps; the oldest page; Bran, or his apprentice with seven letters if he is dead; Nia found | Nia climbs along, or goes home | The Faceless Captain |
| **4 The Hundred Years** | N16–N20 | Vorkath at a camp fire with a pumpkin, or only his voice; his memories in the sand; the truth; the mirror: "You got old" | forgive him, or not | Vorkath, Young |
| **5 The Boy in the Star** | N21–N25 | evenings of ten years; the Boy's only friends; the village climbs up with five gifts (each must be fetched) | the last door | the Boy, then the Hollow God, Whole |

**The last boss (N25).** First the Boy, alone: the hero's own figure with **the weapon in the hero's hand** and its moves. Then the Hollow God in its full shape. Then the door:
his hand must be held at five marks, with any number of tries. (The plan said the weapon used *most*; it is the one worn now.)

| Ending | What it asks |
|---|---|
| **Two Bowls More** | his hand held; Nia climbed along; the elder knows the truth; 4 of the 5 gifts (3 when the first story brought the children home with mercy 4 or more) |
| **Whole Again** | his hand held |
| **The Lamplighter** | take his place |
| **Ashes** | strike |

The elder's and Nia's choices are made once in a save. The last door can be opened again on a later climb.

| Part | How it works | Where to change it |
|---|---|---|
| **Weapon levels 11–15** | EXP (1,200 to 2,600 a level), gold, the family's materials and 1 to 5 star shards. A chapter gives about 15 shards, as many as one weapon needs | `weapon_play.json` `levels`, `levelExp` `"more"`; `weapon_upgrade.json` `"star"` |
| **Level 15, awakening** | the ultimate does 1.5 times its damage, with starlight on the hero | `weapon_upgrade.json` `"awakening"` |
| **A foe with the hero's figure** | one actor for each kind of weapon | `actors3d.json` `"the_boy"`, `boy_*` |
| **A boss with one guard** | `"rounds": false` on the map's object: each guard once, not the 1, 2, 4 of other bosses | the stage file |
| **A mini game the story goes on by** | actions when it is won and when it is lost | `minigames.json` `"wonDo"`, `"lostDo"` |
| **The maps N06–N25** | made from a seed and checked | `tools/later_floor_plans.py`, `tools/make_later_floors.py` |
| **The story** | 46 talks and 44 events in Traditional Chinese and English | `dialogue/n2_*` to `n5_*`, `events/later2` to `later5` |
| **The first story's Hollow God** (Q321) | HP 1,300 → 4,100, ATK 58 → 122, DEF 13 → 200: stronger than Vorkath. Auto-play of chapter 7 beat him in 9 of 12 runs; the other 3 (Lv 20, 60 % done right) ran out of stamina | `enemies.json` `hollow_god` |

**The difficulty, measured with auto-play** (each chapter on its own, a bow, 20 red and 10 blue potions; 60 % and 80 % done right):

| Chapter | The hero starts at | Finished | At the end |
|---|---|---|---|
| 2 | Lv 31 | 7 of 8 | Lv 36–37 |
| 3 | Lv 36 | 8 of 8 | Lv 41 (EXP × 2.0; it was 43–44 with × 3.0) |
| 4 | Lv 40 | 7 of 8 | Lv 45 (EXP × 2.0; it was 46–47 with × 3.0) |
| 5 | Lv 44 | 6 of 6 beat both bosses | Lv 48–49 |

The auto-play cannot hold the Boy's hand (it closes every mini game), so its runs stop at the door; scenarios check the door and every ending.

**Tests:** scenarios `later_end_*` (5), `later_boss_*` (3), `later_the_boy`, `later_hollow_true`, `later_last_talk`, `later_elder_truth`, `later_nia_home`, `later_bran_dead`; checks in
`unit.weapon_upgrade_test`, `unit.play_types_test`, `unit.mini_game_test` (these three are switched off in `test_switches.json`, so they were compiled but not run).

**Not there yet:** new music, the town's changes. The new bosses borrow existing
models: the Flame Spirit, the Chronoknight, Vorkath, the Gravewarden. **Not tried:** a person playing it from start to end, a gamepad, the web.

## 14. Leo at 22, Nia, and her help (2026-12-28)

| What | How it works | Where to change it |
|---|---|---|
| **Leo at 22** (Q318) | a taller man with a red scarf and a steel shoulder, on every floor and in every fight of this story, with every weapon. The first story, the town and the main screen keep the boy, and so does the Boy he fights | `actors3d.json` `"heroOfStory"`, `leo_*` |
| **Nia climbs along** | from N16 to N25, if she was allowed to at the end of chapter 3: she walks on the tile he just left, so she is never in his way. Not drawn in first person | `tower_run.json` `"friends"`, a chapter's `"friend"`; `walk_friend.h` |
| **Her help** | she stands behind him in a fight; the fight's first special attack lands 2 seconds later, with her call "Look out, it's coming!" | `"earlyMs"`, `"word"`; `battle_friend.h` |

**Her help needs a special attack with danger cells:** in a fight whose monsters have none she only stands there.

The models: `make_hero.py paint-grown`, `model g3:grown_3:7`, `face-grown g3`, then as [engine/29](../engine/29_3D_HERO.md) §3 with `--face ... 0 0.41 0.20`; `make_actors_3d.py leo nia`.
In the talks Nia still has her old small picture.

**Tests:** `unit.monster_level_test` (who climbs along, on which floors), `scenario.later_nia_walks`, `scenario.later_nia_helps`.
