# 13 — Open decisions: what the owner has not decided yet

中文：[zh_TW/13_OPEN_DECISIONS.md](zh_TW/13_OPEN_DECISIONS.md).

**On 2026-12-24 this list was cleared by the decision planner** ([16](16_DECISION_PLAN.md)): the owner answered the big questions, Claude
decided the rest at the owner's word. Here are only the few left. The detail is in the document each row links to.

**How it works** (a project rule, `CLAUDE.md`):

1. A new open question becomes a row here, with an empty **Answer**. **Default** is what happens or stays if nobody decides; **Yours** is Claude's
   recommendation.
2. **You** either write an answer (here or in the zh_TW copy, in any words) or ask for the decision planner.
3. An empty **Answer** is not a decision. An unclear one gets a question back.
4. When the answers are clear, Claude asks whether to do the work, and starts only after your yes.
5. A decided row leaves this page; its answer goes into the document it links to.

## 1. Left open on purpose

Q25 needs an account and perhaps money, so it waits until extra content is started (the owner, 2026-12-25: still pending, with Q31 and Q216). You wrote that the rest of Q31 is
decided once the story tower is finished.

| Question | Default | Yours | Answer | Where |
|---|---|---|---|---|
| **Q31 Loot grind:** its own mode, or the tower below its last floor? Can it play itself? | Not built; waits for you | its own mode from the hub, auto-battle on/off | a new mode, no story, only a lot of monsters in the tower; higher, the monsters grow stronger. (12-18) It opens and can be picked once the story tower is finished; the rest is decided later | [14](../gameplay/14_WEAPON_PLAY_AND_LOOT.md) §5 |
| **Q25 DLC:** our storage or the stores' DLC? Paid or free? | Not built; waits for you | our storage, free first |  | [09](../gameplay/09_DOWNLOADS_AND_DLC.md) §7 |
| **Q273 Web download:** Brotli, unpacked by our page? | Not built | Not now | Later (2026-12-25) | [32](../engine/32_SMALLER_DOWNLOADS.md) §2B |

## 2. You wanted to test these first

| Question | Default (what the game does now) | Yours | Answer | Where |
|---|---|---|---|---|
| **Q216 Chest floors without a boss:** F40, F45, F50, F55, F60 and F65 have no boss (no "bossTier"). Whose defeat reveals their chest? | its strongest monster by HP (that one copy on the map: golem, demon, ice slime, yeti, mammoth, demon guard) | Keep it, until those floors get their bosses | (12-18) fine for now; you will test it and decide later | [14](../gameplay/14_WEAPON_PLAY_AND_LOOT.md) §5 |

## 2b. The modern town (2026-12-25)

| Question | Default | Yours | Answer | Where |
|---|---|---|---|---|
| **Q283 The price of a building's upgrade:** what does the player pay? | Not built | Gold and monster drops (slime gel, bat wings, ...). They are only sold or asked for today, so the smith's ore is left for weapons |  | [39](../gameplay/39_TOWN_3D.md) §9.4 |
| **Q284 The buildings' bonuses:** the six proposed? How strong? | Not built | The six, small: together about 10 % help at the highest level, measured by auto-play |  | [39](../gameplay/39_TOWN_3D.md) §9.4 |
| **Q285 What is built first:** the picture or the upgrades? | Nothing starts | The picture, V1 to V3; then you judge one finished corner |  | [39](../gameplay/39_TOWN_3D.md) §9.5 |

## 2c. The modern battle (2026-12-25)

| Question | Default | Yours | Answer | Where |
|---|---|---|---|---|
| **Q286 The modern battle: when?** The town comes first (Q281). Built 2026-12-25 without waiting, except the glow: keep it? | It waits for the town | Steps 0 and 1 now (a hit as one moment, then one fight as the example; no new renderer); glow after the town's V1; the rest after V3 |  | [42](../gameplay/42_MODERN_BATTLE.md) §10 |
| **Q287 How many battle places?** All ten are built: keep all? | One | Seven for F01–F35 first; lava, desert and ice later |  | [42](../gameplay/42_MODERN_BATTLE.md) §10 |
| **Q288 Which bosses first** get their own introduction, attack and second phase? Built as recommended | None | The eight of §7.3; the others get names and entrances only |  | [42](../gameplay/42_MODERN_BATTLE.md) §10 |
| **Q289 A quick skill (1 charge):** may it leave out the 1.7 s introduction? | No: every skill has it | Yes, or a fight becomes slow |  | [42](../gameplay/42_MODERN_BATTLE.md) §10 |
| **Q290 New sounds:** by formula as today, or recorded CC0 sounds? | By formula | Recorded CC0 for hits and monsters, formulas for magic and buttons |  | [42](../gameplay/42_MODERN_BATTLE.md) §10 |

## 2d. The story as cinematics (2026-12-27)

| Question | Default | Yours | Answer | Where |
|---|---|---|---|---|
| **Q305** Where does a rescue scene play? | on the floor only | The first shot on the floor, then the battle place of that floor's look: made for near cameras, and the fight begins there without a break |  | [48](../gameplay/48_CINEMATIC_STORY.md) §13 |
| **Q306** Does every rescue have a fight? | every one | Most. Some by an answer, a chase or a trick, so they do not repeat (§9) |  | [48](../gameplay/48_CINEMATIC_STORY.md) §13 |
| **Q307** Are the lines spoken? | subtitles only | Subtitles and short sounds first (a laugh, a gasp). Voices later, for the big moments, with the speech tool we have; the time line has their place already |  | [48](../gameplay/48_CINEMATIC_STORY.md) §13 |
| **Q308** May the player skip a scene never seen before? | yes, by holding a key | Yes |  | [48](../gameplay/48_CINEMATIC_STORY.md) §13 |

## 3. Not questions, but waiting for you

| What | Default | Yours | Answer | Where |
|---|---|---|---|---|
| **Cloud save:** register the game with Google and put its client ID into `assets/data/cloud.json` (the steps are in the document). Until then no player sees the cloud saves | Waiting for you | — | | [59](../gameplay/59_CLOUD_SAVE.md) §4 |
| **Your verdict on the hero's look** after the tuning (bow, sword, staff) | Waiting for you | — | | `Build/art_out/hero_*/gif/`, [20](../engine/20_CHARACTER_ART.md) §5 |
| **Monster art:** the concept pictures and their picks. `tools/art/make_monster_concepts.py` (48 monsters in 16 teams) is in git | Waiting for you | — | | `Build/art_out/monster_concepts/teams.png` |
| **Try the plays** in the game and say how they feel | Waiting for you | — | | [15](../gameplay/15_BATTLE_REVAMP.md), [16](../gameplay/16_SKILLS_AND_PLAYS.md) |
| **`tools\test.cmd all`:** not run since the C++ rename; most tests are switched off | Waiting for you | — | | [08](08_TESTS.md) |
| **The `smoke.battle` reference image:** make it once you like the battle screen's look | Waiting for you | — | | [08](08_TESTS.md) |
| **Play a special attack with sound** (the toad, the F01-F10 bosses): the 3.5 s power-up, the roar, the 1.6 s knock-down, the boss numbers; all in `battle.json` `feelFx` `"specialAttack"` and `enemies.json` | Waiting for you | — | | [21](../gameplay/21_BATTLE_3D.md) §8 |
