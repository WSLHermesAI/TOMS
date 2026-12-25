# 16 — The decision planner: what is decided, and in which order it is built (2026-12-24)

中文：[zh_TW/16_DECISION_PLAN.md](zh_TW/16_DECISION_PLAN.md).

The owner asked for a planner that goes through every undecided question, decides the small ones, and asks about those that make a big
difference. This is its first run: **99 questions closed**. The owner chose 8 answers through 8 questions, Claude decided 61, and 30 parts that are already
in the game stay as they are. 6 are still open, in [13](13_OPEN_DECISIONS.md).

**Nothing here is built yet by being decided.** Each step of §2 starts on the owner's yes. Any answer can be changed: say its number.

## 1. How the planner decides

| Claude decides | The owner is asked |
|---|---|
| the change is small, or easy to take back | it changes what the game is, or how hard or long it is |
| it only says how something is built | it throws away work, or touches many floors, people or monsters |
| one answer is clearly the safe one (a licence, a test) | it costs money, needs an account, or puts something online |
| the owner's own notes already say it | the owner's notes disagree with each other or with the game |

Before deciding, every question is checked against today's game: an old recommendation can be out of date. Three were this time: Q167, Q195 and the
deletion of `story.json`.

To run it again: "run the decision planner", or `/decision-planner` in Claude Code on this PC.

## 2. The order of work

| | Work | What is in it |
|---|---|---|
| 1 | **Town** | Since 2026-12-25 in the steps of doc [39](../gameplay/39_TOWN_3D.md) §9.5: AAA rendering, buildings to upgrade. In it or after it: all people in 3D (Q258); places that change their look as they grow (doc 39 §4.2); people met on the road (Q215); a bounty board (Q210); then free plots for buildings found in the tower (Q80) |
| 2 | **Clearer battle** | Attack colours in the mild version, spells guard only (Q203–Q206); the aim point (Q207); the camera steps and the camera panel (Q208, Q209) |
| 3 | **Measure the balance again** | The auto-player learns potions before hard fights, ultimates and spells (Q196, Q197), then the runs (Q199–Q201). After the battle work, because that changes the numbers |
| 4 | **Cards and unlocks** | The calculator, the plain start, the card book on F04, card slots, card training, skills (Q158–Q175); the big bosses of chapter 1 at the end (Q173) |
| 5 | **Dungeon tower** | Its balance by auto-play, then loot that grows (doc 38, D5 and D6) |
| 6 | **Later** | Lasting abilities after a death (Q78), the parry shield and Blade Storm (Q106), floor goals (Q75), the gun (Q73), the ocean stage (Q69), downloads and DLC |

The 3D town stays beside today's main screen until it is finished and tried on a phone (the owner, 2026-12-24).

## 3. Decided by the owner

| Question | Answer |
|---|---|
| Should the 3D town replace today's main screen? | Not yet: both stay until the town is finished and tried on a phone |
| Which big piece of work comes first? | The town |
| **Q78 Stronger each run:** are abilities bought after a death added to rebirth, or do they replace it? What do they cost? | Yes, beside rebirth: a currency kept over runs buys small lasting bonuses. Rebirth stays |
| **Q80 Territory:** are buildings the same thing as monster cards or something new? Where is the land: the village hub? | In the 3D town: buildings found in the tower are placed on free plots and give small rewards. They are not monster cards |
| **Q168 "把商人的事件往後移一層":** which merchant (Pip on F07, or the blacksmith on F02), to which floor? Is the store closed until then? | Nobody moves: the blacksmith stays on F02, Pip on F07 |
| **Q169 The plain start:** what shows before anything opens? A closed part of the menu hidden or greyed? | Yes: a new game shows HP, level, gold and EXP; the bag and the card book open by events; closed parts are hidden and get a "new!" mark when they open |
| **Q173 Big bosses on the map (2 × 2, 1 × 2):** every chapter, also the floors already built? | Chapter 1 first; the other six after you have played it. The code already knows bosses of 2 × 2 tiles |
| **Q203 Yellow or blue:** which attacks are yellow, which blue? | Yellow: attacks with danger cells, heavy blows, a boss's own moves. Blue: every other attack that can be dodged. Each colour has its own shape too |
| **Q206 A failed dodge:** does ×1.6 / ×1.2 count when the player does nothing, or only after a wrong swipe? And what does a guard on yellow or blue do? | The mild version: a failed dodge costs normal damage (×1). The multiplier is a number in the data, so ×1.6 / ×1.2 can be tried later. A guard works as today |
| **Q258** After seeing both walk: are the town's people 2D or 3D? | All in 3D |

## 4. Decided by Claude

| Question | Answer |
|---|---|
| **Q33 Gear bonuses:** per piece, a full set, or both? | Both: each piece has its own bonus, a full set adds one more |
| **Q65 Epic and legendary quests:** your note says each weapon (每個武器); doc 17 wrote each class. That is 6 quests or 24. | One quest for each class: 6 quests, not 24 |
| **Q66 Seeing resistances:** your note says the monster's description can mark them, and the card writes them after it is beaten; doc 17 wrote only once the card is held. Does the description show them before that? | No: until its card is held, the player learns it from the damage |
| **Q67 Gear against resistances:** your note says the player switches weapons and gear (武器跟裝備); doc 17 has only weapons. What does gear do here, and can it change in battle? | Gear changes between fights only; a piece can carry a bonus against a damage type |
| **Q69 Ocean in the battle:** after trying `ocean_viewer`, do you want it behind the battle? Which look, and do the fighters need something to stand on (a deck, a raft, rocks), or do they stand over the water? | Yes, later: with a ship's deck in front to stand on, in the look you save in the viewer. After the battle work, not before |
| **Q73 The gun:** a fourth class with 4 types as doc 17 has, or one weapon to start? Which damage type, and what is its play? | One gun first, after B7; ranged damage; its play is designed then |
| **Q74 Doc 17's order:** hold W4 (12 weapon types) and W7 (quiver, volley, charge) until the new plays are tried? | Yes: W4 and W7 wait; W5 and W6 stay in the plan |
| **Q75 Floor goals:** which kinds first: collect, rescue, hunt, choose, timed? And which chapter is the first pattern? | Collect and hunt first, in chapter 1 |
| **Q76 Tower height:** today 70 floors in 14 bands (Q47); the picture has bosses to floor 100. Grow to 100? | Keep 70 floors, bosses at the ends of the bands |
| **Q77 Lottery:** free crystals only, or can crystals also be bought? Are limited items only from the lottery? | Free crystals only until the game is finished; limited items also come from the big challenge. Selling crystals would be asked again |
| **Q79 The big challenge:** "三次通關" means what: three tower clears, chapters or floors? A loss takes how many points, and can they be won back? | Every three chapters; a loss takes no points for good, only a weakness for a while |
| **Q23 Uploads:** each developer's own key, or one shared key? | Each developer their own key |
| **Q24 DLC:** may a pack change existing content, or only add? | Add only: a pack never changes existing content |
| **Q26 Team workflow:** the board still says "wait for the owner's description", but [11_TEAM_PLAN](11_TEAM_PLAN.md) now exists. Is that plan the answer? | Yes: the team plan (doc 11) is the answer; change it when somebody joins |
| **Image stages, question 2:** one id per event, or a few "event slot" ids? | One id for each event |
| **Image stages, question 3:** convert all 70 floors at once, or as they are edited? | All 70 floors at once, by the converter, when that work is started |
| **Languages for release:** which are required? That makes an untranslated text a warning or an error. (Q51 settled only "for now": zh_TW and English.) | Traditional Chinese and English are required; a missing text in the other languages is a warning |
| **Design-map cleanups:** do them, and in what order? Includes deciding on chapter beats. None blocks today's work. | No separate project: each cleanup is done when its file is being changed anyway |
| **Delete `combat.json` and `story.json`?** Nothing reads them. | Delete combat.json only. story.json stays: the wiki tool and the monster sheet read it (checked 2026-12-24) |
| **Q98 Video model for the game's animations:** Wan 2.2 (Apache 2.0, no limits; 212 s for 3 s at 1280 × 704) or HyperFlow H3 Flash (61 s for 3 s at 832 × 480, but its licence does not cover the USA, the EU, the UK or South Korea and forbids showing its outputs there; a commercial product must show "MiniMax H3")? | Wan 2.2 for everything that ships; HyperFlow only for quick tests on this PC |
| **Q99 Qwen Image 2.1 Turbo pictures in the game:** its licence allows research and evaluation only; a commercial use needs a separate licence from its maker. Use it only for trials, ask for a commercial licence, or repaint what it makes with the SDXL models already used? | Trials only; the SDXL models repaint what goes into the game. A licence would be asked for only after you say so |
| **Q106** Which new weapon or skill idea next (22 §6)? | The parry shield, then Blade Storm |
| **Q107** Keyboard for the direction plays on the desktop? | Yes: arrow keys / WASD, two keys together for a diagonal |
| **Hard-coded names: fallback numbers.** A field's fallback in code (`value(toms::field::g_pszDark, 0.85f)`: `0.85f` is used when battle.json has no `dark`). Make each one a named constant too, or put every default in the data file so the code has none? | The numbers go into the data files; the code keeps one safe fallback for each field. Done as files are touched |
| **The nodes' order:** move battle first, then the stage (with its 2D and 3D views), then title, the overlays, the UI? | Battle, stage, title, overlays, UI. Battle, stage and the main screen have their nodes; the title is next |
| **A left node's resources:** freed as soon as a Discard node is left (now), or left to the cache's budget (64 MB)? | Freed at once, except the battle's and the stage's, so a fight never loads again |
| **A render thread (desktop):** bgfx already records every draw call into its own command buffer, and `bgfx::frame()` hands it to the GPU; today it does that on the game's thread (`bgfx_host.cpp` calls `bgfx::renderFrame()` before `init`). Give bgfx its own render thread, so the GPU work of frame N overlaps the update of frame N+1? | Not now. Only if F4 shows that handing the picture to the graphics card takes a real share of a frame |
| **The floor objects as friends of cGame:** `cMapObject` and its kinds reach into cGame 176 times. Make them send signals on `m_oBus` (a monster engaged, an item received, stairs stepped on) and take the stage's data instead? | Yes, one kind at a time: items and stairs, doors, people, monsters; the walking tests after each |
| **Q158 Skills as group attacks:** all hit every monster, or some all, some a row, some one? | Each skill says whom it hits; most hit all, the strongest hits one |
| **Q159 "技能樹可以自訂技能？"** May the player build a skill of their own, or choose among branches? | Branches: 2 or 3 choices for each skill, no free building |
| **Q160 Skill EXP:** from using it, from the monsters beaten (`skillExp`), or both? | Both: a little from using it, more from the monsters that teach it |
| **Q161 Card copies 25 / 50 / 100:** copies of the same card? With 50 % repeats that is the long grind; meant so? | Yes, copies of the same card |
| **Q162 Card slots:** how many cards on each part (head, body, hands, feet)? | One on each part; two from the 5-card milestone |
| **Q163 Unlocking a card for gold:** once per card or each time equipped? "升級才能": the hero's level or the card's? | Once for each card; the level needed is the hero's |
| **Q164 Drops after the first:** today 50 %. Lower it so training matters? | 20 %, and a monster can have its own number |
| **Q165 Card training:** "3 a day" is 3 runs (of 5 fights?) or 3 fights? What else does a run give? | 3 runs a day of 5 fights, one sure card a run, no card spent |
| **Q166 Milestones 5 / 15 / 45 / 75 / 100** ("特赦能力" = 特殊能力?): which rewards? 100 needs more than today's 97 monsters | The rewards of §4.4. 100 can be reached: the data has 117 monsters today |
| **Q167 Where the card book is:** your notes say both F03 (the boss beaten, the merchant found it, buy it in the store) and "F04 is the card book". Which? | The boss of F03 tells of the book, and the player finds it on F04. It does not wait for the merchant: Pip is rescued only on F07 |
| **Q170 Fights of up to 8:** fixed teams on the floor, or teams made from the budget at random? | Written in the data for bosses and set fights, made at random from the budget for the rest |
| **Q171 Start at an unfinished floor:** any floor not cleared, or only the highest reached? | Any floor already reached in the chapter |
| **Q172 Parts bosses:** can a part (a hand) be targeted, and does beating it first change the fight? | Yes: each part is a target, and a hand down is one attack fewer |
| **Q174 The colour mark:** by level (monsters get `lv`) or by the calculator's danger? | By level, with the numbers in the data |
| **Q175 The formulas' form (11 O1):** decide before the calculator, or let it show today's and decide after? | The calculator first, on today's formulas; their form is decided after it |
| **Q195 The 3-hour story (Q187):** the tower has 1,151 fights; a smooth run of the 70 % player is 4.2 h (fights 3.0 h; 4.8 h before Q198, when the estimates below were made). What gives: (a) quick battles (a monster that dies in one attack is won on the map), (b) about 600 monsters, (c) faster fights (attack cycle 2.4 → 1.5 s, opening and end 3 → 1.5 s), (d) accept 4.5–5 h? By the model: (a) 4.5 h, (c) 3.3 h, (a) + (c) 3.2 h | No faster fights and no quick battles for now. The runs are shorter than the 3 hours, not longer (0.94 h to the story's end), so speeding up would make it worse. Measure again after Q196, Q197 and Q199 |
| **Q196 The auto-player before a fight it cannot take safely** (a boss): today only item use `always` drinks a potion first. A 60 % run stopped at F33 with HP 172 / 391 in front of Vorkath King (about 139 HP lost), because `lowHp` drinks only under 35 %. Should `lowHp` also drink first when a potion makes that fight safe? | Yes: `lowHp` drinks before such a fight too; `never` never does |
| **Q197 The auto-player's attacks:** it makes only normal attacks. Should it use the ultimate when charged and spells (MP, a monster's weakness), rolled with `success` like the rest, so the runs and the new attack counts show them? | Yes: the ultimate when charged, a spell on a weakness or when HP is low, a switch for each |
| **Q199 Which play time Q195 is read against:** the runs are much faster than the model: the 70 % player reaches F35 in 0.94 h (1.9 h pro rata for 70 floors), the model says 4.2 h. A fight is 8.2 s and 2.1 attacks in the game, 10.2 s and 3 in the model; the pilot reads no dialogue | Against the runs: fit the model to them and add the time to read the dialogue |
| **Q200 The learning player (50 → 60 → 70 %)** dies in 2 runs of 3 (a slime on F08, a vampire bat on F33); 50 % dying on F07 is as meant. Should the ramp player get through? | Yes, but measure first with Q196 and Q197; only then soften F07–F09 (attack about −15 %) |
| **Q201 The 70 % hero's level** is on the line up to F13, then 1–3 levels under it (F35: Lv 27 against 28–32). Raise the EXP, or let the line come down? | No change yet: first a run that skips no fights, with Q197 |
| **Q204 Two kinds that do not fit the colours:** (a) the waves that 44 monsters spray, dodged one by one (44 attacks): are they magic, so guard only? (b) 27 attacks can be dodged but not guarded: which colour? | (a) not magic: yellow and still dodged; only real spells are red. (b) yellow, with the 無法防禦 sign |
| **Q205 Guard against magic:** once guard is the only answer, how much does it take off? Today 35 %, a perfect guard 50 %. | 70 %, a perfect guard 100 %, as for any other attack |
| **Q207 The monsters' anchor:** it is at the feet, which stands them on the ground. Move it to the middle, or keep it and add an aim point in the middle for magic? | It stays at the feet; an aim point in the middle is added for spells, arrows and hit effects |
| **Q208 The three camera steps:** for walking, for battle, or both? Which distances? | Walking only: ×1, ×1.5, ×2 on a screen button; the Settings row goes |
| **Q209 The battle camera panel:** a tool for you, whose Save changes the game's own `battle.json` for everyone, or an option each player saves for themselves? | A tool for you, on F6, switched on in `debug.json`; the original values are kept |
| **Q210 Treasure hunts:** how often, and how many bounties at once? | 3 bounties on the board, new ones each day; a treasure monster on 1 floor in 10 |
| **Q215 Met on the road:** which road, the town's, the tower's floors, or both? Can such a person move into the town later? | Both; after the third meeting the person can be invited to live in the town |
| **Q86** The 9 new **sounds** are synthesised placeholders. Replace them with recorded ones? | Keep the placeholders until recorded sounds exist; same names, OGG |
| **Q108** The free swipe / tap / shot ultimates are no weapon's now (the bow's Cyclone Volley, 11-19; the sword's Tiger Wind and the staff's Star Seal, 11-20): their 3 switched-off scenarios (`battle_ultimate_free_*`) expect them and would fail | Delete the 3 switched-off scenarios, keep the moves for a later weapon |
| **Q119** Wall height: 1 m (the camera sees over) or 1.6 m with a wall in front of the hero fading? | Keep 1 m |
| **Q120** Monsters on the 3D map: their battle art, or new small painted map art? | Their battle art |
| **Q121** The village and the hub screens in 3D too? | No: the 3D town (doc 39) is the 3D version of them |

## 5. Already in the game: kept as it is

| Question | Answer |
|---|---|
| **Q27** New plays replace the point track, or add to it? | Keep what the game does now |
| **Q28** Bow: drag or hold? Do targets move? | Keep what the game does now |
| **Q29** Sword: how are the directions shown? | Keep what the game does now |
| **Q30** Do magic circles move from the hammer to the staff? | Keep what the game does now |
| **Q34** How strong is the feel? | Keep what the game does now |
| **Q35** Grades and the S bonus? | Keep what the game does now |
| **Q36** The screen layout? | Keep what the game does now |
| **Q38** Which revamp step first? | Keep what the game does now |
| **Q39** Sword's input window? | Keep what the game does now |
| **Q40** Staff: a wrong circle? | Keep what the game does now |
| **Q41** Bow's charge limit? | Keep what the game does now |
| **Q42** Guard grades inside the "!"? | Keep what the game does now |
| **Q43** How a skill is used? | Keep what the game does now |
| **Q44** The training ground spends cards. OK? | Keep what the game does now |
| **Q45** A move not finished in time? | Keep what the game does now |
| **Q46** Camera close-up? | Keep what the game does now |
| **Q68** A special guard: your note binds it to the monster; is it fine on the move? | Keep what the game does now |
| **Q84** The **staff's spells grow** along the chain: how fast? | Keep what the game does now |
| **Q85** The **"!" before tapping** the staff's circles is off. Keep it off? | Keep what the game does now |
| **Q87** The staff's damage grows **within one attack**. Should it also grow with the **combo across attacks**? | Keep what the game does now |
| **Q100** The memory play: a new sword type, or the two-handed sword's play (Q59)? | Keep what the game does now |
| **Q101** Memory blade: a wrong swipe? | Keep what the game does now |
| **Q102** Memory blade timing by level? | Keep what the game does now |
| **Q103** Which weapons get the **Sigil Chain** ultimate? | Keep what the game does now |
| **Q104** Sigil Chain: commands, time, threshold? | Keep what the game does now |
| **Q109** Cyclone Volley numbers? | Keep what the game does now |
| **Q118** The walking camera: fixed (north up), or can the player turn it 90°? | Keep what the game does now |
| **Q122** A boss without its own list of guards: the floor's monsters (3 kinds), or no sequence until each boss has its list? | Keep what the game does now |
| **Q123** HP between a boss sequence's fights: kept, or some back after each win? | Keep what the game does now |
| **Q125** A boss sequence lost: start again from the first guard, or from the fight lost? | Keep what the game does now |
