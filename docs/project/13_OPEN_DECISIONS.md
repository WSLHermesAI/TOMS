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

Q22 and Q25 need an account and perhaps money, so they wait until downloads are started. Only you can answer Q177. You wrote that the rest of Q31 is
decided once the story tower is finished.

| Question | Default | Yours | Answer | Where |
|---|---|---|---|---|
| **Q31 Loot grind:** its own mode, or the tower below its last floor? Can it play itself? | Not built; waits for you | its own mode from the hub, auto-battle on/off | a new mode, no story, only a lot of monsters in the tower; higher, the monsters grow stronger. (12-18) It opens and can be picked once the story tower is finished; the rest is decided later | [14](../gameplay/14_WEAPON_PLAY_AND_LOOT.md) §5 |
| **Q22 Test scenarios:** where are they shared (cloud bucket, Google Drive, own server)? | Not built; waits for you | a cloud bucket (R2) |  | [09](../gameplay/09_DOWNLOADS_AND_DLC.md) §7 |
| **Q25 DLC:** our storage or the stores' DLC? Paid or free? | Not built; waits for you | our storage, free first |  | [09](../gameplay/09_DOWNLOADS_AND_DLC.md) §7 |
| **Q177 The rest of the reference:** the text stops at Step 1 (evasion). Send steps 2–5 and the UI part? | §9.3 holds what came | send them |  | [32](../gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §9.3 |

## 2. You wanted to test these first

| Question | Default (what the game does now) | Yours | Answer | Where |
|---|---|---|---|---|
| **Q216 Chest floors without a boss:** F40, F45, F50, F55, F60 and F65 have no boss (no "bossTier"). Whose defeat reveals their chest? | its strongest monster by HP (that one copy on the map: golem, demon, ice slime, yeti, mammoth, demon guard) | Keep it, until those floors get their bosses | (12-18) fine for now; you will test it and decide later | [14](../gameplay/14_WEAPON_PLAY_AND_LOOT.md) §5 |
| **Q222 Fights above F20 are mostly one hit:** with every weapon hit ×0.45 (`damageFormula.weaponScale`), auto-play to F35 still ends most fights above F20 in one hero attack (the hero's ATK grows faster than monster HP). Change it? | as it is | Test it first; if it is too easy, give the monsters above F20 more HP (a factor per floor band) rather than lowering weaponScale again (that made F15 deadly) | (12-20) you will test it later | [34](../gameplay/34_AUTO_PLAY_AND_BALANCE.md) |

## 3. Not questions, but waiting for you

| What | Default | Yours | Answer | Where |
|---|---|---|---|---|
| **Your verdict on the hero's look** after the tuning (bow, sword, staff) | Waiting for you | — | | `Build/art_out/hero_*/gif/`, [20](../engine/20_CHARACTER_ART.md) §5 |
| **Monster art:** the concept pictures and their picks. `tools/art/make_monster_concepts.py` (48 monsters in 16 teams) is in git | Waiting for you | — | | `Build/art_out/monster_concepts/teams.png` |
| **Try the plays** in the game and say how they feel | Waiting for you | — | | [15](../gameplay/15_BATTLE_REVAMP.md), [16](../gameplay/16_SKILLS_AND_PLAYS.md) |
| **`tools\test.cmd all`:** not run since the C++ rename; most tests are switched off | Waiting for you | — | | [08](08_TESTS.md) |
| **The `smoke.battle` reference image:** make it once you like the battle screen's look | Waiting for you | — | | [08](08_TESTS.md) |
| **Play a special attack with sound** (the toad, the F01-F10 bosses): the 3.5 s power-up, the roar, the 1.6 s knock-down, the boss numbers; all in `battle.json` `feelFx` `"specialAttack"` and `enemies.json` | Waiting for you | — | | [21](../gameplay/21_BATTLE_3D.md) §8 |
