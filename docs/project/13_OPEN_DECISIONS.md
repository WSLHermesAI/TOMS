# 13 — Open decisions: what the owner has not decided yet

中文：[zh_TW/13_OPEN_DECISIONS.md](zh_TW/13_OPEN_DECISIONS.md).

Checked against the documents on 2026-11-04. This page collects them; the detail stays in the document each row links to.
**How it works** (a project rule, `CLAUDE.md`):

1. **You** write what you want in the **Answer** column, in this file or in the zh_TW copy, in any words. **Default** is what happens or stays if nobody decides; **Yours** is my recommendation. Doc 14 §5 has its own My Answer column for its questions.
2. **You** ask Claude to check the decisions.
3. **Claude** reads both copies and doc 14 §5. An answer that is unclear, incomplete or in conflict with another gets a question back.
4. **When every answer is clear, Claude asks whether to do the work**, and starts only after your yes.
5. Once the work is decided, the answer goes into the document the row links to, and the row is removed from here.

An empty **Answer** means not decided: nothing happens for that row, and its recommendation is not applied.

## 1. Blocking: nothing is built until you decide

| Question | Default | Yours | Answer | Waits on it | Where |
|---|---|---|---|---|---|
| **Levels:** keep +1 to every stat per level as well as the points, or points only? | Not built; waits for you | keep both |  | balance | [11](../gameplay/11_BATTLE_DATA.md) §5 O3 |
| **Q37 Skills:** two slots chosen before a fight, or today's one active button? Your note in doc 17 says each mastery has 5 moves chosen in the battle screen, which neither of these does. | Not built; waits for you | the 5 moves, chosen in battle, no slots (changed from "two slots" on 2026-11-04) |  | R6 | [15](../gameplay/15_BATTLE_REVAMP.md) §9, [17](../gameplay/17_WEAPONS_AND_PLAYS.md) §6 |
| **Q31 Loot grind:** its own mode, or the tower below its last floor? Can it play itself? | Not built; waits for you | its own mode from the hub, auto-battle on/off |  | R7 | [14](../gameplay/14_WEAPON_PLAY_AND_LOOT.md) §5 |
| **Q32 Chests:** what opens them: a new item, gold or crystals? | Not built; waits for you | a new "chest key" item |  | R7 | [14](../gameplay/14_WEAPON_PLAY_AND_LOOT.md) §5 |
| **Q33 Gear bonuses:** per piece, a full set, or both? | Not built; waits for you | both |  | R7 | [14](../gameplay/14_WEAPON_PLAY_AND_LOOT.md) §5 |
| **Q59 Two-handed sword (14 §2.5):** does this memory play replace its V swipes from doc 17, or is it only for skills and the ultimate? | Not built; waits for you | it replaces them as the normal attack |  | the two-handed sword | [14](../gameplay/14_WEAPON_PLAY_AND_LOOT.md) §2.5 |
| **Q60 Two-handed sword:** does each correct swipe hit at once with its own multiplier, or do all the swipes make one hit at the end with the last multiplier? | Not built; waits for you | each swipe hits at once: ×1.2, then ×1.4, then ×1.6 |  | the two-handed sword | [14](../gameplay/14_WEAPON_PLAY_AND_LOOT.md) §2.5 |
| **Q61 Two-handed sword:** after a wrong swipe or when time runs out, do the hits so far count, or does the whole attack fail? | Not built; waits for you | the hits so far count; the chain ends there |  | the two-handed sword | [14](../gameplay/14_WEAPON_PLAY_AND_LOOT.md) §2.5 |
| **Q62 Two-handed sword:** how big is N at each level, and how many directions (4 or 8)? Is N × X one shared time, or X for each swipe? | Not built; waits for you | N = 3 at Lv 1, up to 6; 4 directions first; one shared time |  | the two-handed sword | [14](../gameplay/14_WEAPON_PLAY_AND_LOOT.md) §2.5 |
| **Q63 Two-handed sword:** Your short note says three prompts, 0.3 s each, drawn within one second. Is it the same play as §2.5, with 1 s to answer instead of N × X (0.9 s)? Do the directions hide while answering? Are they separate swipes, or one stroke (畫完)? | Not built; waits for you | the same play: N = 3 to start, the answer time in data (1 s for N = 3), directions hidden, separate swipes |  | the two-handed sword | [14](../gameplay/14_WEAPON_PLAY_AND_LOOT.md) §2.5 |
| **Q64 Difficulty curve:** your notes go 第三層, 第五章, 第七層. With 14 bands of 5 floors (Q47), 第五章 would be F21–F25, after floor 7. Is it chapter 5, or floor 5? | Not built; waits for you | chapter 5, F21–F25: 5-hit combos need that many levels; 第三層 and 第七層 stay floors |  | W10 | [17](../gameplay/17_WEAPONS_AND_PLAYS.md) §11, §18 |
| **Q65 Epic and legendary quests:** your note says each weapon (每個武器); doc 17 wrote each class. That is 6 quests or 24. | Not built; waits for you | each class, because the moves come from the class's mastery |  | W8 | [17](../gameplay/17_WEAPONS_AND_PLAYS.md) §6, §18 |
| **Q66 Seeing resistances:** your note says the monster's description can mark them, and the card writes them after it is beaten; doc 17 wrote only once the card is held. Does the description show them before that? | Not built; waits for you | no: until then the player learns from the damage (打下去不痛) |  | W5 | [17](../gameplay/17_WEAPONS_AND_PLAYS.md) §10, §18 |
| **Q67 Gear against resistances:** your note says the player switches weapons and gear (武器跟裝備); doc 17 has only weapons. What does gear do here, and can it change in battle? | Not built; waits for you | gear changes between fights only; a piece can carry a bonus against a damage type |  | W5 | [17](../gameplay/17_WEAPONS_AND_PLAYS.md) §10, §18 |
| **Q69 Ocean in the battle:** after trying `ocean_viewer`, do you want it behind the battle? Which look, and do the fighters need something to stand on (a deck, a raft, rocks), or do they stand over the water? | Not built; waits for you | yes, with a ship's deck in front so the fighters stand on something; the look you save in the viewer |  | the ocean background | [engine 21](../engine/21_OCEAN_VIEWER.md) §7 |
| **Q73 The gun:** a fourth class with 4 types as doc 17 has, or one weapon to start? Which damage type, and what is its play? | Not built; waits for you | one gun after B7; ranged damage; its play decided then |  | part 1, B7 | [19](../gameplay/19_THREE_PART_PLAN.md) §2.3 |
| **Q74 Doc 17's order:** hold W4 (12 weapon types) and W7 (quiver, volley, charge) until the new plays are tried? | Not built; waits for you | yes; keep W5 and W6 |  | doc 17 | [19](../gameplay/19_THREE_PART_PLAN.md) §2.4 |
| **Q75 Floor goals:** which kinds first: collect, rescue, hunt, choose, timed? And which chapter is the first pattern? | Not built; waits for you | collect and hunt, in chapter 1 |  | part 2 | [19](../gameplay/19_THREE_PART_PLAN.md) §3 |
| **Q76 Tower height:** today 70 floors in 14 bands (Q47); the picture has bosses to floor 100. Grow to 100? | Not built; waits for you | keep 70; bosses at the band ends; the picture is only a look |  | part 3 | [19](../gameplay/19_THREE_PART_PLAN.md) §4 |
| **Q77 Lottery:** free crystals only, or can crystals also be bought? Are limited items only from the lottery? | Not built; waits for you | free only until the game is finished; limited items can also come from the big challenge |  | part 3 | [19](../gameplay/19_THREE_PART_PLAN.md) §4 |
| **Q78 Stronger each run:** are abilities bought after a death added to rebirth, or do they replace it? What do they cost? | Not built; waits for you | added, sharing rebirth's reset, paid in a currency kept over runs |  | part 3 | [19](../gameplay/19_THREE_PART_PLAN.md) §4 |
| **Q79 The big challenge:** "三次通關" means what: three tower clears, chapters or floors? A loss takes how many points, and can they be won back? | Not built; waits for you | every three chapters; a loss takes no points for good, only a timed weakness |  | part 1, B7 | [19](../gameplay/19_THREE_PART_PLAN.md) §2.3 |
| **Q80 Territory:** are buildings the same thing as monster cards or something new? Where is the land: the village hub? | Not built; waits for you | new items found in the tower, placed in the village hub |  | part 3 | [19](../gameplay/19_THREE_PART_PLAN.md) §4 |
| **Q22 Test scenarios:** where are they shared (cloud bucket, Google Drive, own server)? | Not built; waits for you | a cloud bucket (R2) |  | downloads (W39) | [09](../gameplay/09_DOWNLOADS_AND_DLC.md) §7 |
| **Q23 Uploads:** each developer's own key, or one shared key? | Not built; waits for you | each their own |  | downloads (W39) | [09](../gameplay/09_DOWNLOADS_AND_DLC.md) §7 |
| **Q24 DLC:** may a pack change existing content, or only add? | Not built; waits for you | add only |  | DLC (W39) | [09](../gameplay/09_DOWNLOADS_AND_DLC.md) §7 |
| **Q25 DLC:** our storage or the stores' DLC? Paid or free? | Not built; waits for you | our storage, free first |  | DLC (W39) | [09](../gameplay/09_DOWNLOADS_AND_DLC.md) §7 |
| **Q26 Team workflow:** the board still says "wait for the owner's description", but [11_TEAM_PLAN](11_TEAM_PLAN.md) now exists. Is that plan the answer? | wait for you | No preference |  | W40 | [board](progress_report/PROGRESS_REPORT.md), [team plan](11_TEAM_PLAN.md) |
| **Image stages, question 2:** one id per event, or a few "event slot" ids? | Not built; waits for you | one id per event |  | image stages | [04](../gameplay/04_IMAGE_STAGES.md) §6 |
| **Image stages, question 3:** convert all 70 floors at once, or as they are edited? | Not built; waits for you | all at once |  | image stages | [04](../gameplay/04_IMAGE_STAGES.md) §6 |
| **Languages for release:** which are required? That makes an untranslated text a warning or an error. (Q51 settled only "for now": zh_TW and English.) | Not built; waits for you | a warning |  | release | [event editor 02](../gameplay/event_editor/02_EDITOR_DESIGN.md) §6 |
| **Design-map cleanups:** do them, and in what order? Includes deciding on chapter beats. None blocks today's work. | not done | No preference |  | code structure | [19](../engine/19_DESIGN_MAP.md) |
| **Delete `combat.json` and `story.json`?** Nothing reads them. | kept | No preference |  | cleanup | [11](../gameplay/11_BATTLE_DATA.md) §5 O4, [19](../engine/19_DESIGN_MAP.md) |
| **Q98 Video model for the game's animations:** Wan 2.2 (Apache 2.0, no limits; 212 s for 3 s at 1280 × 704) or HyperFlow H3 Flash (61 s for 3 s at 832 × 480, but its licence does not cover the USA, the EU, the UK or South Korea and forbids showing its outputs there; a commercial product must show "MiniMax H3")? | HyperFlow is used for tests on this PC only; nothing made with it goes into the game | Wan 2.2 for everything that ships; HyperFlow only to try ideas quickly | | steps 2–6 of the video pipeline use the frames | [engine 24](../engine/24_VIDEO_TO_SKELETON.md) §2.1 |
| **Q99 Qwen Image 2.1 Turbo pictures in the game:** its licence allows research and evaluation only; a commercial use needs a separate licence from its maker. Use it only for trials, ask for a commercial licence, or repaint what it makes with the SDXL models already used? | trials only; nothing made with it goes into the game | trials only, and use its pictures as references that the SDXL workflow repaints, until a licence is asked for | | the hero's side-on reference pose for the video clips | [engine 24](../engine/24_VIDEO_TO_SKELETON.md) §2.1 |
| **Q106** Which new weapon or skill idea next (22 §6)? | none | the parry shield, then Blade Storm |  | the next plays | [22](../gameplay/22_MEMORY_BLADE_AND_SIGIL_CHAIN.md) §6 |
| **Q107** Keyboard for the direction plays on the desktop? | mouse only | arrow keys / WASD, diagonals with two keys |  | desktop input | [22](../gameplay/22_MEMORY_BLADE_AND_SIGIL_CHAIN.md) §6 |
| **Hard-coded names: fallback numbers.** A field's fallback in code (`value(toms::field::g_pszDark, 0.85f)`: `0.85f` is used when battle.json has no `dark`). Make each one a named constant too, or put every default in the data file so the code has none? | Fallbacks stay numbers in the code | Put the defaults in the data files (battle.json already holds most); the code keeps one safe fallback per field |  | the no-hard-coded-names rule | [12](12_CPP_NAMING.md) §7 |

## 1b. The code's structure

| Question | Default | Yours | Answer | Waits on it | Where |
|---|---|---|---|---|---|
| **The nodes' order:** move battle first, then the stage (with its 2D and 3D views), then title, the overlays, the UI? | battle, stage, title, overlays, UI | battle first: the largest, and the one you named; the stage second |  | the next node | [14](14_GAME_NODES.md) §5 |
| **A left node's resources:** freed as soon as a Discard node is left (now), or left to the cache's budget (64 MB)? | at once | at once for Discard nodes; the battle and the stage keep theirs, so a fight never reloads |  | the nodes' resources | [14](14_GAME_NODES.md) §2 |
| **A render thread (desktop):** bgfx already records every draw call into its own command buffer, and `bgfx::frame()` hands it to the GPU; today it does that on the game's thread (`bgfx_host.cpp` calls `bgfx::renderFrame()` before `init`). Give bgfx its own render thread, so the GPU work of frame N overlaps the update of frame N+1? | one thread: no change | not yet: first see in F4 (`frame.present`, the render sections) whether the GPU submit is a real share of a frame on a phone-class PC; if it is, the main thread keeps SDL's window and `bgfx::renderFrame()`, a second thread runs `cGameSession::f_Frame` + `bgfx::frame()` (one frame more latency; the web stays one thread) |  | a slow frame on the desktop | [engine 25](../engine/25_PERFORMANCE.md) |
| **The floor objects as friends of cGame:** `cMapObject` and its kinds reach into cGame 176 times. Make them send signals on `m_oBus` (a monster engaged, an item received, stairs stepped on) and take the stage's data instead? | they stay friends | yes, one kind at a time (items and stairs, then doors, NPCs, monsters), with the walk scenarios run after each |  | the walking step | [14](14_GAME_NODES.md) §9 |

## 1c. Cards, skills and unlocks (doc 32, 2026-12-08)

The owner's new ideas; nothing built yet. Each row waits on a step of [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §11.

| Question | Default | Yours | Answer | Waits on it | Where |
|---|---|---|---|---|---|
| **Q158 Skills as group attacks:** all hit every monster, or some all, some a row, some one? | Not built; waits for you | each skill says (`targets`); most hit all, the strongest hit one |  | doc 32 C6 | [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §3.1 |
| **Q159 "技能樹可以自訂技能？"** May the player build a skill of their own, or choose among branches? | Not built; waits for you | branches: 2–3 choices per skill in the tree, no free building |  | doc 32 C6 | [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §3.4 |
| **Q160 Skill EXP:** from using it, from the monsters beaten (`skillExp`), or both? | Not built; waits for you | both: a little from use, more from the monsters that teach it |  | doc 32 C6 | [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §3.2 |
| **Q161 Card copies 25 / 50 / 100:** copies of the same card? With 50 % repeats that is the long grind; meant so? | Not built; waits for you | yes, the same card; card training makes it reachable |  | doc 32 C4 | [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §4.3 |
| **Q162 Card slots:** how many cards on each part (head, body, hands, feet)? | Not built; waits for you | 1 each, 2 at the 5-card milestone |  | doc 32 C4 | [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §4.3 |
| **Q163 Unlocking a card for gold:** once per card or each time equipped? "升級才能": the hero's level or the card's? | Not built; waits for you | once per card; the hero's level |  | doc 32 C4 | [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §4.3 |
| **Q164 Drops after the first:** today 50 %. Lower it so training matters? | 50 % | 20 % by default, set per monster |  | doc 32 C3 | [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §4.2 |
| **Q165 Card training:** "3 a day" is 3 runs (of 5 fights?) or 3 fights? What else does a run give? | 3 runs of 3 fights, spends 1 card | 3 runs of 5 fights, a sure card each, no card spent, the rest as today |  | doc 32 C5 | [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §5 |
| **Q166 Milestones 5 / 15 / 45 / 75 / 100** ("特赦能力" = 特殊能力?): which rewards? 100 needs more than today's 97 monsters | Not built; waits for you | §4.4's list; reach 100 with parts and new bosses |  | doc 32 C5 | [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §4.4 |
| **Q167 Where the card book is:** your notes say both F03 (the boss beaten, the merchant found it, buy it in the store) and "F04 is the card book". Which? | Not built; waits for you | F03's boss tells of it; the store sells it once the merchant is rescued on F04 |  | doc 32 C2, C3 | [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §6 |
| **Q168 "把商人的事件往後移一層":** which merchant (Pip on F07, or the blacksmith on F02), to which floor? Is the store closed until then? | smith F02, Pip F07 | the blacksmith F02 → F03; Pip stays on F07 |  | doc 32 C2 | [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §6 |
| **Q169 The plain start:** what shows before anything opens? A closed part of the menu hidden or greyed? | everything open | HP, level, gold, EXP; closed parts hidden, a "new!" mark when opened |  | doc 32 C2 | [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §6 |
| **Q170 Fights of up to 8:** fixed teams on the floor, or teams made from the budget at random? | `party` written in the data | written for bosses and set fights, random from the budget for the rest |  | doc 32 C7 | [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §2.1 |
| **Q171 Start at an unfinished floor:** any floor not cleared, or only the highest reached? | the chapter's first floor | any floor reached in the chapter |  | doc 32 C8 | [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §7 |
| **Q172 Parts bosses:** can a part (a hand) be targeted, and does beating it first change the fight? | Not built; waits for you | yes: each part a target; a hand down is one attack fewer |  | doc 32 C8 | [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §2.2 |
| **Q173 Big bosses on the map (2 × 2, 1 × 2):** every chapter, also the floors already built? | one-tile bosses | all seven chapters; floors redrawn where the room is too small |  | doc 32 C8 | [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §2.3 |
| **Q174 The colour mark:** by level (monsters get `lv`) or by the calculator's danger? | Not built; waits for you | by level, the numbers in data |  | doc 32 C7 | [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §2.4 |
| **Q175 The formulas' form (11 O1):** decide before the calculator, or let it show today's and decide after? | open | the calculator first, on today's formulas; then decide |  | doc 32 C1 | [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §9 |
| **Q177 The rest of the reference:** the text stops at Step 1 (evasion). Send steps 2–5 and the UI part? | §9.3 holds what came | send them |  | doc 32 §9.3 | [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §9.3 |

## 1d. Auto-play and balance (doc 34, 2026-12-13)

Phases A–F are built (A, B 2026-12-13; C–F 2026-12-14: the no-draw seeded sim, the SQLite record and replay, the analysis page, challenges and the Treasure Imp's quest). Phase G has its first runs (doc 34 §12) and changes no number until these are answered. Q195 decides the play time; Q196–Q197 came from the first runs, Q199–Q201 from phase G (Q198 is done: doc 34 §10).

| Question | Default | Yours | Answer | Waits on it | Where |
|---|---|---|---|---|---|
| **Q195 The 3-hour story (Q187):** the tower has 1,151 fights; a smooth run of the 70 % player is 4.2 h (fights 3.0 h; 4.8 h before Q198, when the estimates below were made). What gives: (a) quick battles (a monster that dies in one attack is won on the map), (b) about 600 monsters, (c) faster fights (attack cycle 2.4 → 1.5 s, opening and end 3 → 1.5 s), (d) accept 4.5–5 h? By the model: (a) 4.5 h, (c) 3.3 h, (a) + (c) 3.2 h | (d): about 4.2 h | (c) + (a): 3.2 h, the tower kept |  | doc 34 phase G (tuning) | [34](../gameplay/34_AUTO_PLAY_AND_BALANCE.md) §11 |
| **Q196 The auto-player before a fight it cannot take safely** (a boss): today only item use `always` drinks a potion first. A 60 % run stopped at F33 with HP 172 / 391 in front of Vorkath King (about 139 HP lost), because `lowHp` drinks only under 35 %. Should `lowHp` also drink first when a potion makes that fight safe? | only `always` drinks first | yes: `lowHp` drinks first too; `never` never does |  | doc 34 runs | [34](../gameplay/34_AUTO_PLAY_AND_BALANCE.md) §11 |
| **Q197 The auto-player's attacks:** it makes only normal attacks. Should it use the ultimate when charged and spells (MP, a monster's weakness), rolled with `success` like the rest, so the runs and the new attack counts show them? | normal attacks only | yes: the ultimate when charged; a spell when a monster is weak to it or the hero is low on HP and has MP; a profile switch to turn each off |  | doc 34 runs | [34](../gameplay/34_AUTO_PLAY_AND_BALANCE.md) §11 |
| **Q199 Which play time Q195 is read against:** the runs are much faster than the model: the 70 % player reaches F35 in 0.94 h (1.9 h pro rata for 70 floors), the model says 4.2 h. A fight is 8.2 s and 2.1 attacks in the game, 10.2 s and 3 in the model; the pilot reads no dialogue | Q195 stays on the model's 4.2 h | read Q195 against the runs: fit model.json's fight and story time to them, and add the dialogue's reading time before choosing (a)–(d) |  | Q195 | [34](../gameplay/34_AUTO_PLAY_AND_BALANCE.md) §11, §12 |
| **Q200 The learning player (50 → 60 → 70 %)** dies in 2 runs of 3 (a slime on F08, a vampire bat on F33); 50 % dying on F07 is as meant. Should the ramp player get through? | nothing changes | yes, but measure again with Q196 and Q197 first; if it still dies before F10, soften F07–F09 for it (bat, slime, thorn boar ATK about −15 %) |  | doc 34 phase G | [34](../gameplay/34_AUTO_PLAY_AND_BALANCE.md) §11, §12 |
| **Q201 The 70 % hero's level** is on the line up to F13, then 1–3 levels under it (F35: Lv 27 against 28–32). Raise the EXP, or let the line come down? | nothing changes | neither yet: run with detour 1.0 and Q197 before touching EXP (the pilot skips fights) |  | doc 34 phase G | [34](../gameplay/34_AUTO_PLAY_AND_BALANCE.md) §11, §12 |

## 1e. The town and a clearer battle (doc 36, 2026-12-16)

The owner's notes of 2026-12-16 as 14 pending jobs; nothing is built. B1–B3, B6 and B7 need no answer.

| Question | Default | Yours | Answer | Waits on it | Where |
|---|---|---|---|---|---|
| **Q203 Yellow or blue:** which attacks are yellow, which blue? | no colours | yellow: special attacks with danger cells, heavy blows and a boss's own moves; blue: every other attack that can be dodged |  | B4 | [36](../gameplay/36_TOWN_AND_BATTLE_CLARITY.md) §2.3 |
| **Q204 Two kinds that do not fit the colours:** (a) the waves that 44 monsters spray, dodged one by one (44 attacks): are they magic, so guard only? (b) 27 attacks can be dodged but not guarded: which colour? | both as today | (a) not magic: yellow and still dodged, only real spells are red; (b) yellow with the 無法防禦 sign |  | B4, B5 | [36](../gameplay/36_TOWN_AND_BATTLE_CLARITY.md) §2.4 |
| **Q205 Guard against magic:** once guard is the only answer, how much does it take off? Today 35 %, a perfect guard 50 %. | 35 % / 50 % | 70 % / 100 %, as for any other attack |  | B5 | [36](../gameplay/36_TOWN_AND_BATTLE_CLARITY.md) §2.4 |
| **Q206 A failed dodge:** does ×1.6 / ×1.2 count when the player does nothing, or only after a wrong swipe? And what does a guard on yellow or blue do? | ×1 always | both count as failed; a guard works as today, with no multiplier |  | B4 | [36](../gameplay/36_TOWN_AND_BATTLE_CLARITY.md) §2.3 |
| **Q207 The monsters' anchor:** it is at the feet, which stands them on the ground. Move it to the middle, or keep it and add an aim point in the middle for magic? | at the feet, no aim point | keep it at the feet; add the aim point |  | B8 | [36](../gameplay/36_TOWN_AND_BATTLE_CLARITY.md) §2.6 |
| **Q208 The three camera steps:** for walking, for battle, or both? Which distances? | 4 sizes for walking, in Settings | walking: ×1, ×1.5, ×2, and the Settings row goes; battle has the tuning panel |  | C1 | [36](../gameplay/36_TOWN_AND_BATTLE_CLARITY.md) §3.1 |
| **Q209 The battle camera panel:** a tool for you, whose Save changes the game's own `battle.json` for everyone, or an option each player saves for themselves? | no panel | a tool for you, switched in `debug.json`; on F6 |  | C2 | [36](../gameplay/36_TOWN_AND_BATTLE_CLARITY.md) §3.2 |
| **Q210 Treasure hunts:** how often, and how many bounties at once? | the one Treasure Imp on F12 | 3 bounties on the board, new ones each day; a treasure monster on 1 floor in 10, at random |  | M1 | [36](../gameplay/36_TOWN_AND_BATTLE_CLARITY.md) §4 |
| **Q211 The one button:** does it open a list of places and walk the hero to the one picked? Or is it one button at a time, for the place he is near? | today's buttons | the list; tapping a building walks there too; the bag is reached from the hero's picture |  | T1 | [36](../gameplay/36_TOWN_AND_BATTLE_CLARITY.md) §5.1 |
| **Q212 What the town is made of:** a real 3D map the hero walks in, like the floors, or a painted picture he moves across? | the tower painting | a 3D map: the floors' walking, camera and editor are reused, and each town level is another map file |  | T1, T2 | [36](../gameplay/36_TOWN_AND_BATTLE_CLARITY.md) §5.1 |
| **Q213 The three values:** is the table in §5.2 right for what raises each one and what it gives? Can they fall? | no values | as in the table; they never fall; five town levels |  | T2 | [36](../gameplay/36_TOWN_AND_BATTLE_CLARITY.md) §5.2 |
| **Q214 Selling before the merchant is rescued:** possible, and does it raise trade? | selling works from the start | no selling before him: rescuing him opens it, and trade counts from there |  | T2 | [36](../gameplay/36_TOWN_AND_BATTLE_CLARITY.md) §5.2 |
| **Q215 Met on the road:** which road, the town's, the tower's floors, or both? Can such a person move into the town later? | nobody | both; after the third meeting they can be invited, which adds to the population |  | T3 | [36](../gameplay/36_TOWN_AND_BATTLE_CLARITY.md) §5.3 |

## 2. Already in the game with my proposal: answer only to change it

These were not answered, so the proposal was built. Nothing waits on them.

| Question | Default (what the game does now) | Yours | Answer | Where |
|---|---|---|---|---|
| **Q27** New plays replace the point track, or add to it? | replace, weapon by weapon; the old play stays as a setting | Keep it |  | [14](../gameplay/14_WEAPON_PLAY_AND_LOOT.md) §5 |
| **Q28** Bow: drag or hold? Do targets move? | drag back and let go | Keep it |  | [14](../gameplay/14_WEAPON_PLAY_AND_LOOT.md) §5 |
| **Q29** Sword: how are the directions shown? | shown, then hidden (reworked since by doc 16) | Keep it |  | [14](../gameplay/14_WEAPON_PLAY_AND_LOOT.md) §5 |
| **Q30** Do magic circles move from the hammer to the staff? | the staff has circles; the hammer is not built | Keep it |  | [14](../gameplay/14_WEAPON_PLAY_AND_LOOT.md) §5 |
| **Q34** How strong is the feel? | medium, in `battle.json`, with the reduce-effects setting | Keep it |  | [15](../gameplay/15_BATTLE_REVAMP.md) §9 |
| **Q35** Grades and the S bonus? | S / A / B / C; S gives +20 % gold and a better card chance | Keep it |  | [15](../gameplay/15_BATTLE_REVAMP.md) §9 |
| **Q36** The screen layout? | the play over the monsters; the guard bar only as an option | Keep it |  | [15](../gameplay/15_BATTLE_REVAMP.md) §9 |
| **Q38** Which revamp step first? | R1 + R2 first (R1–R5 are built) | Keep it |  | [15](../gameplay/15_BATTLE_REVAMP.md) §9 |
| **Q39** Sword's input window? | the last 0.5 s of each 1 s | Keep it |  | [16](../gameplay/16_SKILLS_AND_PLAYS.md) §9 |
| **Q40** Staff: a wrong circle? | a miss; the play goes on | Keep it |  | [16](../gameplay/16_SKILLS_AND_PLAYS.md) §9 |
| **Q41** Bow's charge limit? | the arrow goes by itself at full charge | Keep it |  | [16](../gameplay/16_SKILLS_AND_PLAYS.md) §9 |
| **Q42** Guard grades inside the "!"? | the first 40 % is a parry | Keep it |  | [16](../gameplay/16_SKILLS_AND_PLAYS.md) §9 |
| **Q43** How a skill is used? | Star Seal as the staff's ultimate first; skills from the list later | Keep it |  | [16](../gameplay/16_SKILLS_AND_PLAYS.md) §9 |
| **Q44** The training ground spends cards. OK? | 1 card a run, 3 runs a day, ×2 EXP and weapon uses | Keep it |  | [16](../gameplay/16_SKILLS_AND_PLAYS.md) §9 |
| **Q45** A move not finished in time? | part of the damage: done / total | Keep it |  | [16](../gameplay/16_SKILLS_AND_PLAYS.md) §9 |
| **Q46** Camera close-up? | per move in data; the setting shortens it | Keep it |  | [16](../gameplay/16_SKILLS_AND_PLAYS.md) §9 |
| **Q68** A special guard: your note binds it to the monster; is it fine on the move? | on the move (`moves.json` `guardPlay`), used by the lich and the ore golem | Keep it |  | [16](../gameplay/16_SKILLS_AND_PLAYS.md) §4.3, §9 |
| **Q84** The **staff's spells grow** along the chain: how fast? | k^1.6: of five, the first about 3 %, the last about 41 % of the play | Keep it; lower it (1.2) if the first spells feel useless |  | [20](../gameplay/20_BATTLE_EFFECTS.md) §3 |
| **Q85** The **"!" before tapping** the staff's circles is off. Keep it off? | off (`circleWarnMs` 0) | Keep it |  | [20](../gameplay/20_BATTLE_EFFECTS.md) §2 |
| **Q86** The 9 new **sounds** are synthesised placeholders. Replace them with recorded ones? | placeholders | Replace when you have recorded sounds; same names, OGG |  | [20](../gameplay/20_BATTLE_EFFECTS.md) §8 |
| **Q87** The staff's damage grows **within one attack**. Should it also grow with the **combo across attacks**? | within one attack only | Keep it; the sprays already grow with the combo |  | [20](../gameplay/20_BATTLE_EFFECTS.md) §3 |
| **Q100** The memory play: a new sword type, or the two-handed sword's play (Q59)? | a new type, 憶刃 Memory Blade; the two-handed sword keeps its V swipes | Keep it |  | [22](../gameplay/22_MEMORY_BLADE_AND_SIGIL_CHAIN.md) §1 |
| **Q101** Memory blade: a wrong swipe? | misses that prompt; the next is due; the hits so far count | Keep it |  | [22](../gameplay/22_MEMORY_BLADE_AND_SIGIL_CHAIN.md) §2 |
| **Q102** Memory blade timing by level? | answer 1 s → 1.5 s; red prompts (the other way) from Lv 6 | Keep it; try it and tune |  | [22](../gameplay/22_MEMORY_BLADE_AND_SIGIL_CHAIN.md) §2 |
| **Q103** Which weapons get the **Sigil Chain** ultimate? | the memory blade only; the iron sword's is now Tiger Wind (the owner, 2026-11-20, 22 §4.1) | Keep it |  | [22](../gameplay/22_MEMORY_BLADE_AND_SIGIL_CHAIN.md) §3 |
| **Q104** Sigil Chain: commands, time, threshold? | 10 ways, 5 s, partial finish from 6, ×12 | Keep it; add V / circle from a later level |  | [22](../gameplay/22_MEMORY_BLADE_AND_SIGIL_CHAIN.md) §3 |
| **Q108** The free swipe / tap / shot ultimates are no weapon's now (the bow's Cyclone Volley, 11-19; the sword's Tiger Wind and the staff's Star Seal, 11-20): their 3 switched-off scenarios (`battle_ultimate_free_*`) expect them and would fail | keep the moves and the scenarios as they are | delete the 3 scenarios; keep the moves for a later weapon |  | [22](../gameplay/22_MEMORY_BLADE_AND_SIGIL_CHAIN.md) §4.1 |
| **Q109** Cyclone Volley numbers? | 3 clockwise + 3 anticlockwise, 6 s, partial from 3, ×12, 10 shots in 1.5 s | Keep it; try it and tune |  | [22](../gameplay/22_MEMORY_BLADE_AND_SIGIL_CHAIN.md) §4 |
| **Q118** The walking camera: fixed (north up), or can the player turn it 90°? | fixed, tilted 55°, following the hero | Fixed: the maps are made top-down |  | [24](../gameplay/24_STAGE_3D.md) §7 |
| **Q119** Wall height: 1 m (the camera sees over) or 1.6 m with a wall in front of the hero fading? | 1 m | 1 m now; try 1.6 m with the fade |  | [24](../gameplay/24_STAGE_3D.md) §7 |
| **Q120** Monsters on the 3D map: their battle art, or new small painted map art? | their 16-pixel map sprites, larger (step 1); their battle art in step 3 | Their battle art |  | [24](../gameplay/24_STAGE_3D.md) §7 |
| **Q121** The village and the hub screens in 3D too? | no, their painted screens | No, until the floors are done |  | [24](../gameplay/24_STAGE_3D.md) §7 |
| **Q122** A boss without its own list of guards: the floor's monsters (3 kinds), or no sequence until each boss has its list? | the floor's monsters | Keep it; write lists for the story bosses later |  | [25](../gameplay/25_BOSS_GAUNTLET.md) §5 |
| **Q123** HP between a boss sequence's fights: kept, or some back after each win? | kept | Kept: the sequence is the test |  | [25](../gameplay/25_BOSS_GAUNTLET.md) §5 |
| **Q124** Each guard pays as a normal win (gold, EXP, card)? | yes | Yes |  | [25](../gameplay/25_BOSS_GAUNTLET.md) §5 |
| **Q125** A boss sequence lost: start again from the first guard, or from the fight lost? | from the first guard | From the first guard |  | [25](../gameplay/25_BOSS_GAUNTLET.md) §5 |

## 3. Not questions, but waiting for you

| What | Default | Yours | Answer | Where |
|---|---|---|---|---|
| **Your verdict on the hero's look** after the tuning (bow, sword, staff) | Waiting for you | — |  | `Build/art_out/hero_*/gif/`, [20](../engine/20_CHARACTER_ART.md) §5 |
| **Monster art:** the concept pictures and their picks. `tools/art/make_monster_concepts.py` (48 monsters in 16 teams) is not committed | Waiting for you | — |  | `Build/art_out/monster_concepts/teams.png` |
| **What to build next** from doc 17's order: W1–W3 are built (§19), W4 is next, then W5–W10 | Waiting for you | — |  | [17](../gameplay/17_WEAPONS_AND_PLAYS.md) |
| **Try the plays** in the game and say how they feel | Waiting for you | — |  | [15](../gameplay/15_BATTLE_REVAMP.md), [16](../gameplay/16_SKILLS_AND_PLAYS.md) |
| **`tools\test.cmd all`:** not run since the C++ rename; most tests are switched off | Waiting for you | — |  | [08](08_TESTS.md) |
| **The `smoke.battle` reference image:** make it once you like the battle screen's look | Waiting for you | — |  | [08](08_TESTS.md) |
| **Publish the web build** (needs your GitHub sign-in, W18) | Waiting for you | — |  | [07](07_PUBLISH_GITHUB_PAGES.md) |
| **Play a special attack with sound** (the toad, the F01-F10 bosses): the 3.5 s power-up, the roar, the 1.6 s knock-down, the boss numbers; all in `battle.json` `feelFx` `"specialAttack"` and `enemies.json` | Waiting for you | — |  | [21](../gameplay/21_BATTLE_3D.md) §8 |

The rest of the board's **Waiting to finish** list (W-numbers) is mostly tests on other devices, not decisions:
[progress_report/PROGRESS_REPORT.md](progress_report/PROGRESS_REPORT.md).

**Left out as settled:** the questions in [06](06_BUILD_ANDROID.md) §6 (built as option B), and the floor-list question in event
editor 02 §6 (the generator it depends on was removed, Q6).
