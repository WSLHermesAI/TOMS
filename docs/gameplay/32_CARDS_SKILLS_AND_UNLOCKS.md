# 32 — Cards, skills and unlocks: the collecting loop (design)

中文：[zh_TW/32_CARDS_SKILLS_AND_UNLOCKS.md](zh_TW/32_CARDS_SKILLS_AND_UNLOCKS.md).

The owner's new ideas, 2026-12-08. **Nothing here is built.** This document puts them in order, says what the game
already has for each, proposes how each one could work, and lists what is still open (§12, Q158–Q175). The questions
are also in [project 13](../project/13_OPEN_DECISIONS.md).

The idea in one line: **the player fights to collect.** Monsters drop cards, cards make the hero stronger, skills grow
by fighting chosen monsters, and each part of the game is opened by an event on the way up the tower.

## 0. The owner's notes (as written)

> 技能是群攻，技能樹可以自訂技能？
> 一場最多出現8隻怪物，強度弱，一場六隻兩隻中四隻弱，一場四隻中，三隻一強二中，
> Boss怪物分身組合，主體打倒分身也會掛，可能是一個頭兩隻手
>
> 魔王血量跟主角平衡要抓好，，小怪打起來不能一直重複性行為，要有收集感技能提升有感覺，想要打指定怪物刷技能，技能效果要明顯有感提升
> 打完怪要顯示技能經驗提升過程，提醒玩家再多久就能升級
> 升級才能花錢解鎖特殊技能以及裝備卡片能額外素質提升,卡片都要花錢才能解鎖裝備
> 打到越多卡片解鎖越多能力
> 收集到5/15/45/75/100都能解鎖特赦能力或是取得特殊道具，怪物不是打死一定能拿到卡片，只有初次遇到一定會掉一張
>
> 做一個卡片收集系統，還有裝備卡片的UI
>
> ，每張卡片會有基礎裝備提升的能力，收集到25、50、100能力能再提升一次，每個卡片會有指定裝備部位，頭（提升int為主），身體（def)，手(str/drx)，腳(agi),
> 列出攻擊防禦的方程式並且能快速輸入測試看結果，用來合理設定怪物素質以及角色素質，來設定遊戲時長級收集過程
> 用卡片的訓練每五場一定會掉一張卡片，原本的訓練會使用掉卡片改成一天只能用3次卡片，要增加次數必須提升道具能力，新道具，卡片管理冊，拿到後才能看到收集的卡片跟使用功能，放在三樓打死王的時候有事件說商人撿到卡片管理冊，然後去商店買，如果沒救到商人就是救到後自動解鎖
> 每項功能都要有事件解鎖，一開始就只有很陽春的狀態欄，撿到包包才能用補血跟道具還在這之前撿到道具都會說要先找到背包，無法檢取
>
> 所以第一關打死王撿包包，把商人的事件往後移一層，然後第四層是卡片收集冊，第五層有寶藏怪物了
> 卡片的功能解鎖要花錢或是撿到指定道具才能開，一開始也是只能看收集，沒撿到之前打死怪物無法收集怪物卡片，怪物要有編號，卡片會列出所有怪物編號，有收集到的才會亮起來，沒收集到的是問號
> 故意放一些不能進去的門讓玩家到高層再回來，或是放超強的怪讓玩家之後再來解鎖
> 怪物頭上會有顏色，兩者等級差太多會紅色，黃色等級相近，綠色是簡單
>
> 可以直接跳到未完成的樓層不用從該章節第一層開始
> 做一個大型魔王，在地圖看到時就可以看到它很大隻2x2格
>
> 每章節最後一關一隻大魔王
> 每章節一半一隻中魔王1X2

## 1. What the game has today

| Part | Today | Where |
|---|---|---|
| Card collection | a win may drop the monster's card: the first copy 100 %, another 50 % (`card.chance`, `card.repeatChance`); wins and losses counted; kept over rebirth; a **Cards** tab in the player menu (monsters met, easiest first, `Cards: n / all`). Cards give **no stats** | [07](07_GAMEPLAY_PLAN.md) §3, `systems/hero/card_collection.h` |
| Card training | the Cards tab's **Train** button: spends 1 card, 3 runs a day, 3 fights, EXP ×2 and weapon wins +2 a win | [16](16_SKILLS_AND_PLAYS.md) §5, Q44; `battle.json` `"training"` |
| Skills | `special_moves.json`: the weapons' ultimates and moves (single target); `skills.json`: a skill tree of 7 flat ATK / DEF bonuses. Skills have **no EXP** | [16](16_SKILLS_AND_PLAYS.md), [11](11_BATTLE_DATA.md) §1 |
| Monsters | 97 in `enemies.json` (`hp, atk, def, exp, gold, ...`); **no number, no level** | `assets/data/enemies.json` |
| Monsters in one fight | a leader and up to 2 beside it (`party`); a 4-monster scenario exists | [19](19_THREE_PART_PLAN.md) Q72 |
| Bosses | a boss fight as a sequence of guards, then the boss ([25](25_BOSS_GAUNTLET.md)); every monster is **one tile** on the map | |
| Formulas | in code (§9); no tool to try them | `power_bar.cpp`, `battle_system_hero.cpp`, `battle_system_foes.cpp` |
| Locks | the menu, the bag, items and the store are open from the start; the smith freed on F02 ([30](30_WEAPON_UPGRADES.md)), Pip's store on F07 ([23](23_STORY_REVAMP.md)), the loot runner on F02 ([31](31_MONSTER_BEHAVIOURS.md)) | |
| Climbing | a climb starts at its chapter's first floor | [27](27_ATTACK_MOMENT_AND_TOWER_RUN.md) §3 |

## 2. Fights: how many monsters, and how strong

### 2.1 A fight has a budget of 8

The owner's four teams all add up to the same number if a **weak** monster costs 1, a **medium** one 2 and a **strong**
one 4:

| Team | Cost |
|---|---|
| 8 weak | 8 × 1 = 8 |
| 6: 2 medium + 4 weak | 2 × 2 + 4 × 1 = 8 |
| 4 medium | 4 × 2 = 8 |
| 3: 1 strong + 2 medium | 4 + 2 × 2 = 8 |

So the proposal: each monster has a **tier** (`"tier": "weak" | "medium" | "strong"`), a fight has a **budget** (8 at
most; smaller on early floors), and a floor's teams are made from it. A team is still written in the stage data (as
`party` is today), or the floor picks one from its list. **At most 8 monsters** in one fight.

- **On the screen:** 8 monsters need a new layout: two rows (4 behind, 4 in front), the weak ones smaller. The six
  cells (19 §2.1) stay the hero's.
- **Not the same fight again and again:** each team mixes kinds (a healer behind, jabbers in front), monsters use
  their behaviours and moves (16 §4.1), and a floor never offers the same team twice in a row.

### 2.2 A boss made of parts

A boss can be a **body with parts**: for example **a head and two hands** (or a body and two clones).

- Each part is a fighter of its own: its HP, its moves, its card. The hands attack; the head casts.
- **The body falls, everything falls:** when the main part's HP is 0, the other parts fall with it (each plays its
  death, and its effects follow the monster-owned rule `onFoeDeath`).
- Beating a hand first makes the fight easier (fewer attacks), so the player chooses: the body fast, or the hands first.
- In the data: the boss's `"parts": [{"id": "hand_left", "at": "left"}, ...]` and `"main": true` on the body.

### 2.3 Big bosses on the map, one per chapter

- **The last floor of each chapter has a big boss** that takes **2 × 2 tiles** on the map: seen from far as a big
  monster.
- **The middle floor of each chapter has a middle boss** of **1 × 2 tiles**.
- A chapter is about 5 floors ([23](23_STORY_REVAMP.md)): the middle boss on its 3rd floor, the big boss on its 5th.
- On the map: the monster's `"size": [2, 2]`; every tile it covers blocks the way; walking into any of them starts the
  fight. The 3D floor draws one big sprite over those tiles.
- The big boss's fight can be a parts boss (§2.2) and its guards a sequence ([25](25_BOSS_GAUNTLET.md)).

### 2.4 The colour over a monster's head

Each monster on the map shows a colour mark by **its level against the hero's**:

| Colour | When (proposal) |
|---|---|
| **Green** (easy) | monster level ≤ hero level − 5 |
| **Yellow** (close) | within 4 levels either way |
| **Red** (too strong) | monster level ≥ hero level + 5 |

Monsters have no level today: each gets `"lv"` in `enemies.json` (or one from its floor). The numbers 5 / 4 are in data
(`battle.json` `"levelColour"`).

## 3. Skills: group attacks that grow by fighting

### 3.1 Skills hit every monster

A **skill** is a **group attack**: it hits all the monsters (or a row, or an area), where the normal attack hits one.
That is what makes 8 weak monsters fun instead of slow. Today's moves in `special_moves.json` get a `"targets":
"all" | "row" | "one"`.

### 3.2 Skill EXP, and monsters that teach a skill

- Each skill has **its own level and EXP** (like the weapon levels today).
- A skill gets EXP when it is used in a fight that is won, and more from some monsters: a monster's
  `"skillExp": {"fire_wave": 3}` makes it the one to **farm for that skill**. The card book shows which monster teaches
  what once its card is held.
- **Each level shows:** more damage and a bigger effect (more particles, a bigger area, one more hit), so a level-up is
  felt, not only a number.

### 3.3 After a fight: the skill's progress

The result screen shows **each skill that got EXP**: its bar filling, a level-up if one came, and a line **"2 more
fights to Lv 3"** (worked out from this fight's EXP), so the player knows how long is left.

### 3.4 Unlocking a skill costs a level and gold

A **special skill** opens only when the hero (or the skill's tree) reaches its level, and then it is **bought with
gold**. The skill tree (`skills.json`) becomes this tree.

- **Can the player make a skill of their own?** (the owner asks "技能樹可以自訂技能？"). The proposal: **no free
  building**, but each skill has 2–3 **branches** chosen in the tree (bigger area or more damage, a burn or a slow), so
  two players' skills differ. Q159.

## 4. The card collection

### 4.1 Every monster has a number

- Each monster gets a **number** (`"no": 1` ... in `enemies.json`): No. 001 Slime, No. 002 ...
- The **card book** lists **every number**: a held card is lit with its picture; a card not held shows **"?"**.
- Today there are 97 monsters; parts (§2.2) and new bosses add more.

### 4.2 Getting a card

- **No card before the card book** (§6): before it, a win gives none.
- **The first meeting always gives one:** the first win against a monster (after the book) drops its card.
- **After that, a chance**, set per monster (today `repeatChance` 50 %; a lower default is proposed, Q164).
- **Card training** gives one for sure every **5 fights** (§5).

### 4.3 What a card gives

Each card has a **slot** and a **base bonus**:

| Slot | Mainly raises |
|---|---|
| **Head** | INT |
| **Body** | DEF |
| **Hands** | STR / DEX |
| **Feet** | AGI |

- **Copies make it stronger:** with **25, 50 and 100 copies** of the same card its bonus goes up one step each time
  (for example ×1.5, ×2, ×3 of the base).
- **Equipping costs gold:** a card is put in its slot only after it is **unlocked with gold** (once per card); unlocking
  also needs a hero level ("升級才能花錢解鎖"). How many cards each slot takes is Q162.

### 4.4 The more cards, the more the hero can do

**Collection milestones** (different cards held): at **5, 15, 45, 75 and 100** the player gets a **special ability**
or a **special item**. A proposal for the five:

| Cards held | Reward (proposal) |
|---|---|
| 5 | a second card slot per part |
| 15 | the card book shows each monster's weakness and what it teaches |
| 45 | a special item: the "lure" (a chosen monster appears more often on a floor) |
| 75 | a passive ability: +10 % card drop chance |
| 100 | a special item or skill of the collector (a rare look, a title) |

With 97 monsters, 100 needs the new parts and bosses (Q166).

### 4.5 The card screens

1. **The book** (the Cards tab, opened by the card book item): a grid of numbers, lit or "?"; the count `n / all`; the
   next milestone and its reward.
2. **A card:** its picture, number, slot, bonus now and at the next step (25 / 50 / 100 copies), wins and losses, what
   it teaches (§3.2), and its **Unlock** (gold) and **Equip** buttons.
3. **Equipping:** the hero in the middle, the four parts (head, body, hands, feet) around him, each with its card slot(s);
   a part tapped shows the cards that fit, with the stat change before and after.

## 5. Card training

- Training **with a card** is a run of fights against that monster: **every 5 fights, a card for sure**.
- **It no longer spends the card.** Instead the player may train **3 times a day**.
- **More times a day** come from raising the **card book**'s level (§6): for example 3 → 4 → 5.
- What a run gives besides the card (today: EXP ×2, weapon wins +2) stays unless the owner changes it.

## 6. Everything opens by an event

The game starts with **very little**: a plain status bar. Each part opens by an event in the tower.

| What opens | How (the owner's order) |
|---|---|
| **The bag** | the **F01 boss** dropped it. Before that, an item on the floor cannot be picked up: "You need a bag to carry that." Potions and items are used only once the bag is held |
| **The merchant's event** | moved **one floor later** than today (Q168: which merchant and which floor) |
| **The card book** | on **F04** (§0 also says: on **F03** the boss beaten, an event tells that the merchant found the card book; it is then bought in the store; if the merchant was not rescued, rescuing him gives it). Q167 |
| **The treasure monster** | the loot runner moves to **F05** (today on F02, [31](31_MONSTER_BEHAVIOURS.md)) |
| **The card functions** | at first the book only shows the collection; **equipping, training and the other functions** open with gold or with a found item |

The player menu shows only what is open; a closed part is hidden, not greyed (Q169).

## 7. Floors: going back, and starting where you left off

- **Doors that cannot be opened yet:** a door with a lock from a higher floor's key, so the player comes back later.
  The event editor's key gates already do this ([event_editor/05](event_editor/05_FLOOR_LINKS.md)).
- **A monster too strong for now:** a red-marked monster (§2.4) guarding a side room, beaten later.
- **Start at an unfinished floor:** a climb may start at **any floor of the chapter not yet cleared** (or the highest
  reached), not only its first floor ([27](27_ATTACK_MOMENT_AND_TOWER_RUN.md) §3). Q171.

## 8. Balance targets

- **The boss's HP against the hero's:** a boss fight should last about **60–90 s** for a hero at the floor's expected
  level, and the hero should survive it with about a third of his HP if he guards well. A normal fight: 10–20 s.
- **Small monsters must not feel the same:** §2.1's mixed teams, skills that hit all (§3.1), a mark of progress after
  each fight (§3.3), cards that drop (§4.2).
- **The expected level per floor** is a table in data (`balance.json`: floor → hero level, gear, cards), filled in with
  the calculator (§9) and used to set the monsters' stats and the colour marks.

## 9. The formulas, and a calculator to try them

### 9.1 Today's formulas (in the code)

**The hero hits a monster:**

```
base   = max(1, heroATK - monsterDEF × defMul)
mult   = 0.2 + (maxMult - 0.2) × power / 100          power: the share of the play done (0-100); maxMult: the gear's ceiling, 2.0 by default
hit    = ceil(base × mult), × 1.25 if power ≥ 97
hit   ×= 1 + chargeDamage × charge                      the charge built while waiting (0-1)
hit   ×= resistance × the play's own (the long bow's rings, the memory blade's cues) × stagger / break
```

**A monster hits the hero:**

```
incoming = max(1, monsterATK × atkMul - heroDEF)
mitigate = guard power / 100 (at least a talent's floor); a spell: half the guard
taken    = 0 if guard power ≥ 99 (perfect), else ceil(incoming × (1 - mitigate))
taken   ×= the share not dodged (an attack beat), × (1 - the special guard play's share)
```

**The hero's growth:** a level needs `lv × 30` EXP; each level gives +2 ATK, +1 DEF, +10 HP, +1 to each stat and
attribute points (`stats.json`). How STR, DEX, INT, AGI turn into ATK and DEF is in `hero_progress.cpp`; cards (§4.3)
add to the stats.

Which form the formulas take later (free expressions or fixed with numbers to tune) is still open: [11](11_BATTLE_DATA.md)
§5 O1, O2.

### 9.2 The calculator

A **Formulas** page in the battle editor ([13](13_BATTLE_EDITOR.md)), where the growth calculator already is:

- **Input:** the hero (level, stats, weapon and its level, cards), the monster or team (from `enemies.json`, or typed),
  the play's power (perfect / good / poor), guard power.
- **Out, at once:** damage per hit each way, hits to kill and to be killed, the fight's length in seconds (from the attack
  clocks), EXP and gold per fight, fights per level.
- **A floor table:** for each floor, the expected hero (§8) against its teams: fight length, danger, the colour mark;
  rows out of the targets shown red.
- **Play time:** fights per floor × fight length + walking: the time per chapter and the whole tower, and how many fights
  to fill the card book.
- It reads the same data and calls the **same C++ functions** as the game, so the numbers it shows are the game's.

### 9.3 Reference: Dragon Quest's physical attack (the owner, 2026-12-08)

The owner gave this as the reference for the fighters' formulas and their numbers on the screen. **The text sent stops
at Step 1 of the pipeline** (the evasion line): steps 2–5 and the UI part did not come and are no longer waited for (Q177).

Dragon Quest uses a pipeline, not one equation. Every physical attack goes through five stages: **evasion check,
critical check, linear subtraction, random variance, final multipliers.**

**The attacker's attributes:**

| Attribute | Role | In the formula |
|---|---|---|
| **STR** | raw physical power | adds 1:1 to Attack (`STR + weapon ATK`); every **2 STR** is **+1 base damage** before multipliers |
| **AGI** | turn order, evasion | action order `AGI × random(0.5–1.0)`; a small bonus to physical dodge; **no** damage (in DQ1–3, `AGI / 2` was also base defence) |
| **DEX** (later titles: DQIX, DQX, DQXI) | critical hits, utility | **crit rate** ≈ base crit + `DEX / 100` %; stealing, ambush chance |

**Weapons** change how the pipeline runs, not only Attack:

- **Base Attack:** added to STR (`total ATK = STR + weapon ATK`).
- **Targets and decay:** single target (swords, spears, axes, clubs) 100 %; **a group** (whips) `100 % → 80 % → 65 % →
  50 %` along the group; **all enemies** (boomerangs) left to right `100 % → 75 % → 60 % → 50 % → 40 %`.
- **Multi-hit** (two hits a turn): the formula runs **twice**, each at about **0.75 × Attack**.
- **Slayers:** a family or element tag gives **×1.2 to ×1.5** when the monster's family or weakness matches.

**The monster receiving the hit:**

1. **DEF** is subtracted at **4 : 1** (`DEF / 4`): every 4 DEF takes 1 off the damage.
2. **Evasion (EVA):** 0 %–12.5 % (more on agile monsters), checked **before** the damage: a dodge is 0.
3. **Element / weapon resistance:** a multiplier of 0 %–200 % when the attack carries an element.
4. **Metal body:** very high DEF and a cap: a hit that is not critical does **0 or 1** (50 % each).

**The pipeline, step 1 (as far as the text goes):**

```text
Hit chance = 100% - monster evasion - dazzle penalty + accuracy bonus
```

From doc 11 O2, the rest of the usual Dragon Quest feel: **base damage ≈ ATK / 2 − DEF / 4**, a **±1/16** spread, a
crit about **1/32** that ignores defence.

### 9.4 What it would mean in this game (proposal)

Today's base is `ATK − DEF` (1 : 1) and there is no dodge roll, crit roll or spread: the play itself (power, charge,
the plays' own multipliers) decides the damage. The proposal keeps the play as the **last stage** and puts the Dragon
Quest pipeline in front of it, the same both ways (the hero hitting a monster, a monster hitting the hero):

| Stage | The hero hits a monster | A monster hits the hero |
|---|---|---|
| 1. Hit | `100 % − monster EVA (+ the hero's accuracy)`; a miss pops "Miss". Only agile monsters get EVA, so a good play is rarely wasted | the answer is the player's (guard, dodge cells, the beat), not a roll |
| 2. Crit | chance `base + DEX / 100 %` (the game's own "perfect" crit at power ≥ 97 stays) | a monster's crit chance from its DEX; a perfect guard still stops it |
| 3. Base | `max(0, ATK / 2 − DEF / 4)` with `ATK = STR + weapon ATK`; a crit is the whole `ATK` and skips DEF (as Dragon Quest) | `max(0, monster ATK / 2 − hero DEF / 4)` |
| 4. Spread | `× random(15/16 … 17/16)` | the same |
| 5. Multipliers | the play's power, the charge, **the group decay** (§3.1: the skill's targets, 100 / 80 / 65 / 50 or 100 / 75 / 60 / 50 / 40, then 40 % for the rest of 8), multi-hit (2 × 0.75), slayer ×1.2–1.5, resistance 0–200 % ([17](17_WEAPONS_AND_PLAYS.md) §10), break / stagger; **metal body**: 0 or 1 unless critical | the guard's mitigation, the beat's share not dodged, the special guard play |

- **AGI:** there are no turns; AGI keeps shortening the attack bar's wait (as now), and adds a little to the monsters'
  chance to miss the hero only if Q176 says so.
- **DEX:** besides the crit, it keeps widening the plays' windows (swipe tiers, the long bow's rings; [17](17_WEAPONS_AND_PLAYS.md), [26](26_LONG_BOW.md)).
- **Metal body** fits the treasure monster (§6, F05): hard to hurt except by a crit, worth chasing.
- **The numbers change a lot:** with `/2` and `/4`, every monster's ATK, DEF and HP must be set again. That is what the
  calculator (§9.2) is for: it shows both formulas side by side before the game switches.
- **On the screen** (until the UI part arrives): the status page shows ATK (STR + weapon), DEF, crit %, dodge %; a
  monster's card shows its EVA, resistances and family once held; the result screen and the damage numbers mark
  "Critical!", "Miss" and "Weak!".

### 9.5 Built (2026-12-08)

The owner: "please apply new formula to game". Built the same day, on Windows; **Q176 answered: apply it.**

| Piece | Where |
|---|---|
| **The pipeline** as one object: `toms::cDamageFormula` (`f_Roll`: dodge, crit, `ATK / 2 − DEF / 4`, spread; `f_ExpectedBase`; `f_MetalHit`; `f_GroupShare` for the group skills to come) | `systems/battle/damage_formula.h/.cpp`, `unit.damage_formula_test` |
| **Its numbers** in `battle.json` `"damageFormula"`: `atkDiv` 2, `defDiv` 4, `spread` 1/16, `critBase` 1/32, `critPerDex` 0.01 (DEX / 100), `critMax` 0.5, `critAtkMul` 1 (a crit is the whole ATK, DEF skipped), `foeCritBase` 1/32; `"on": false` brings back `max(1, ATK − DEF)` with no rolls | `assets/data/battle.json` |
| **The hero's attack** (the play's result and the bar tap): rolled each attack; a dodge pops **"落空！ / Miss!"**, a crit **"會心一擊！ / Critical!"**; a failed play rolls no crit. Then the play's multipliers as before (power, charge, the weapon's result, chain, ultimate, ...) | `cBattleSystem::f_RollHeroHit`, `f_ResolveCombo`, `f_ResolveAttackTap` |
| **The plays' small hits** (an answer, a free swipe, a move's hit) share the **expected base** (no rolls), so a swipe never pops a crit word | `f_NormalHitDamage` |
| **A monster's hit:** its crit from `foeCritBase` + its DEX, `ATK / 2 − DEF / 4`, the spread; no dodge roll (the player's guard, cells and beat answer it); "Critical!" over the hero when it hurts | `f_RollFoeHit`, `f_ResolveEnemyClockFire` |
| **Monsters' new fields** (`enemies.json`, all optional): `eva` (0–1), `dex`, `metal` (0 or 1 unless critical). **No monster has them yet** | `sEnemyInst`, `cFloorRules::f_EnemyFromData`, the F1 monster editor |
| **STR** adds **1 : 1** to ATK (`stats.json` `per` 0.5 → 1): every 2 STR is +1 damage after the `/ 2` | `assets/data/stats.json` |
| The rolls use their own generator, fixed in scenario runs (as the plays') | `cBattleSystem::m_oDamageRng` |

**What it does to the numbers** (a Lv 1 hero, ATK 12 DEF 4, before the play's multipliers):

| Monster | The hero's hit | Its hit on the hero |
|---|---|---|
| slime (atk 16, def 2) | 10 → 6 | 12 → 7 |
| bat (atk 22, def 1) | 11 → 6 | 18 → 10 |
| skeleton (atk 32, def 4) | 8 → 5 | 28 → 15 |

Both sides about halve at the start: fights take about twice as many hits, the danger stays about the same. At higher
levels the hero's DEF counts for less (a quarter instead of all of it). **Not done yet:** the monsters' stats set for
the new formula (the calculator, §9.2, C1); AGI making monsters miss (not asked; AGI still only shortens the wait);
the group decay (no group skills yet, §3.1); the screen numbers of §9.4 (wait for the owner's new idea, Q177).

## 10. Data (proposal)

| File | New fields |
|---|---|
| `enemies.json` | `no`, `lv`, `tier`, `card: {slot, bonus: {int: 2}, chance, repeatChance}`, `skillExp`, `size`, `parts` |
| `special_moves.json` | `targets`, `levels` (per level: damage, area, effect size), `unlock: {lv, gold}`, `branches` |
| `cards.json` (new) | the copy steps (25 / 50 / 100 and their ×), the milestones (5 / 15 / 45 / 75 / 100 and their rewards), the unlock prices, the training (5 fights a card, 3 a day, per book level) |
| `battle.json` | `fightBudget`, `tierCost`, `levelColour` |
| `balance.json` (new) | floor → expected hero |
| the saves | skill levels and EXP; cards unlocked and equipped; the unlocked parts (bag, book, ...); trainings left today |

## 11. Order of work (proposed)

| Step | Work | Needs |
|---|---|---|
| C1 | **The calculator** (§9.2) and the floor table: before any number changes | O1 |
| C2 | **Unlocks by events** (§6): the plain status bar, the bag on F01, "you need a bag", the moves of the merchant and the loot runner | Q167–Q169 |
| C3 | **Monster numbers and the card book** (§4.1, §4.5 screen 1): the book item, "?" cards, no cards before it | Q167 |
| C4 | **Card bonuses and equipping** (§4.3, §4.5 screens 2–3): slots, copies, gold unlock | Q161–Q163 |
| C5 | **Card training v2** (§5) and the milestones (§4.4) | Q165, Q166 |
| C6 | **Skills as group attacks with EXP** (§3), the result screen's progress | Q158–Q160 |
| C7 | **Teams of up to 8** (§2.1), the colour marks (§2.4) | Q170 |
| C8 | **Big bosses** (§2.3) and **parts bosses** (§2.2); start at an unfinished floor (§7) | Q171–Q173 |

## 12. Questions for the owner

| # | Question | Default | Yours | Answer |
|---|---|---|---|---|
| Q158 | **Skills as group attacks:** all of them hit every monster, or some all, some a row, some one? | not built | each skill says (`targets`); most hit all, the strongest hit one | **Each skill says whom it hits; most hit all, the strongest hits one** (Claude, at the owner's word, 2026-12-24) |
| Q159 | **"技能樹可以自訂技能？"** May the player build a skill of their own, or choose among branches? | not built | branches: 2–3 choices per skill in the tree, no free building | **Branches: 2 or 3 choices for each skill, no free building** (Claude, at the owner's word, 2026-12-24) |
| Q160 | **Skill EXP:** from using it, from the monsters beaten (`skillExp`), or both? | not built | both: a little from use, more from the monsters that teach it | **Both: a little from using it, more from the monsters that teach it** (Claude, at the owner's word, 2026-12-24) |
| Q161 | **Card copies 25 / 50 / 100:** copies of the **same** card? With 50 % repeats that is many fights; is it meant to be the long grind? | not built | yes, the same card, the long grind; card training makes it reachable | **Yes, copies of the same card** (Claude, at the owner's word, 2026-12-24) |
| Q162 | **Card slots:** how many cards on each part (head, body, hands, feet)? | not built | 1 each to start, 2 at the 5-card milestone | **One on each part; two from the 5-card milestone** (Claude, at the owner's word, 2026-12-24) |
| Q163 | **Unlocking a card for gold:** once per card, or each time it is equipped? And "升級才能": the hero's level, or the card's? | not built | once per card; the hero's level (the card's own level is its copies) | **Once for each card; the level needed is the hero's** (Claude, at the owner's word, 2026-12-24) |
| Q164 | **Drops after the first:** today a repeat is 50 %. Lower it so training matters? | 50 % | 20 % by default, set per monster | **20 %, and a monster can have its own number** (Claude, at the owner's word, 2026-12-24) |
| Q165 | **Card training:** "3 times a day" is 3 training runs (of 5 fights?), or 3 fights? And what else does a run give (today EXP ×2, weapon wins +2)? | today: 3 runs of 3 fights, spends 1 card | 3 runs of 5 fights, one sure card each run, no card spent, the rest as today | **3 runs a day of 5 fights, one sure card a run, no card spent** (Claude, at the owner's word, 2026-12-24) |
| Q166 | **The milestones 5 / 15 / 45 / 75 / 100** ("特赦能力": 特殊能力?): which rewards? And 100 needs more than today's 97 monsters | not built | §4.4's list; reach 100 with the parts and new bosses | **The rewards of §4.4. 100 can be reached: the data has 117 monsters today** (Claude, at the owner's word, 2026-12-24) |
| Q167 | **Where the card book is:** your notes say both "F03: the boss beaten, the merchant found the card book, buy it in the store (or get it when he is rescued)" and "F04 is the card book". Which? | not built | F03's boss tells of it; the store sells it once the merchant is rescued on F04 | **The boss of F03 tells of the book, and the player finds it on F04. It does not wait for the merchant: Pip is rescued only on F07** (Claude, at the owner's word, 2026-12-24) |
| Q168 | **"把商人的事件往後移一層":** which merchant (Pip and the store on F07, or the blacksmith on F02), and to which floor? Does the store close until then? | today: smith F02, Pip F07 | the blacksmith F02 → F03; Pip stays on F07 | **Nobody moves: the blacksmith stays on F02, Pip on F07** (the owner, 2026-12-24) |
| Q169 | **The plain start:** what is shown before anything opens (HP, level, gold)? A closed part of the menu hidden or greyed? | everything open | HP, level, gold, EXP; closed parts hidden until opened, with a "new!" mark | **Yes: a new game shows HP, level, gold and EXP; the bag and the card book open by events; closed parts are hidden and get a "new!" mark when they open** (the owner, 2026-12-24) |
| Q170 | **Fights of up to 8:** fixed teams written on the floor, or teams made from the budget at random? | today: `party` written in the data | written teams for bosses and set fights, random from the budget for the others | **Written in the data for bosses and set fights, made at random from the budget for the rest** (Claude, at the owner's word, 2026-12-24) |
| Q171 | **Start at an unfinished floor:** any floor not cleared, or only the highest reached? | the chapter's first floor | any floor reached in the chapter | **Any floor already reached in the chapter** (Claude, at the owner's word, 2026-12-24) |
| Q172 | **Parts bosses:** can the player target a part (a hand), and does beating a hand first change the fight? | not built | yes: each part a target; a hand down is one attack fewer | **Yes: each part is a target, and a hand down is one attack fewer** (Claude, at the owner's word, 2026-12-24) |
| Q173 | **Big bosses on the map (2 × 2, 1 × 2):** every chapter's last and middle floor from now on, also the floors already built? | one-tile bosses | all seven chapters, the floors redrawn where the room is too small | **Chapter 1 first; the other six after you have played it. The code already knows bosses of 2 × 2 tiles** (the owner, 2026-12-24) |
| Q174 | **The colour mark:** by level (monsters get `lv`) or by the calculator's danger (how many of its hits kill the hero)? | not built | by level, with the numbers in data | **By level, with the numbers in the data** (Claude, at the owner's word, 2026-12-24) |
| Q175 | **The formulas' form** ([11](11_BATTLE_DATA.md) O1): decide it before C1, or let the calculator show today's and decide after? | open | the calculator first, on today's formulas; then decide | **The calculator first, on today's formulas; their form is decided after it** (Claude, at the owner's word, 2026-12-24) |
| Q176 | **The Dragon Quest pipeline (§9.3, §9.4):** use it for both sides (dodge, crit, `ATK / 2 − DEF / 4`, spread, then the play's multipliers)? Does AGI also make monsters miss the hero? | today's `ATK − DEF` × the play | yes, as §9.4, after the calculator shows both; AGI only shortens the wait | apply it (the owner, 2026-12-08); built, §9.5 |
| Q177 | **The rest of the reference:** the text sent stops at Step 1 (evasion). Send steps 2–5 and the UI part? | §9.3 holds what came | send them; §9.4's screen list is a placeholder until then | **Closed** (the owner, 2026-12-25): they try the new gameplay first, then bring a new idea |
