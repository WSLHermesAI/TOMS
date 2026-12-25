# 43. 3D monsters, and battle effects in the right place (plan, 2026-12-23)

中文：[zh_TW/43_3D_MONSTERS.md](zh_TW/43_3D_MONSTERS.md).

**Status: the trial (M1, M2) is in the game since 2026-12-23:** the hero and the Thicketoad fight in 3D. Every boss followed on
2026-12-24. How it works: [engine/29](../engine/29_3D_HERO.md). **Not built:** the rule for the 2D fighters' positions (A1–A3, §3).

Until 2026-12-25 this was part of the town's plan, [39](39_TOWN_3D.md). The sections are the plan as written on 2026-12-23.

## 1. The plan in short

1. **One 3D monster as a trial (M1–M2):** the Thicketoad, the tutorial's monster (Q244). It shows whether 3D puts
   animation and effects in the right place.
2. **The 2D fighters' positions (A1–A3) come later** (Q240). The gap comes from how the game places effects, not from the
   drawings being 2D, so the 3D monster gets sockets and marks (§3) from the start. **Until A is done, effects that start
   at a 2D hero's weapon stay off**; those that start at or land on a 3D monster are right.

## 2. Why effects are in the wrong place today

Checked in the code and measured in the hero's clips on 2026-12-23.

| # | Cause | Where | What is seen |
|---|---|---|---|
| 1 | The hero's effects start at a **fixed point of his box** (73 % across, 49 % down), whatever his pose | `battle_system_fx.cpp` `f_PlayBattleFx`, `f_WeaponPoint` | a glow at his hip while the sword is over his head |
| 2 | A monster's effects start at the **middle of its box**, not of its body or its fist | the same | small or oddly shaped monsters are hit beside the body |
| 3 | The hit effect comes a **fixed 180 ms** after the attack starts. Clips can hold `release` and `hit` marks, but the battle throws them away, and the new hero clips have none | `hit_number_delay_ms`; `fighter_view.cpp` `f_Update` | the spark comes before or after the blow |
| 4 | The box **does not move with the fighter**: a monster's lunge and the hero's dodge step move only the picture | `f_PlaceBattle3DBoxes` against `f_DrawBattle3DFighter` | effects stay where the fighter was |
| 5 | Fighters are drawn **in the 3D scene**, effects **on the screen** over it | doc [21](21_BATTLE_3D.md) B3, not built | they slide apart when the camera moves |
| 6 | Many monsters **cannot take the pose**: Cragmaul is two pieces (head, body), so its punch moves no arm; 76 of 117 monsters use the common one-picture animation | the art | an attack is a push of the whole picture |

**How far off cause 1 is** (from the hand to where the effect starts, as a share of the hero's height):

| Weapon | Standing | Charging | As the attack starts |
|---|---|---|---|
| Sword | 19 % | 81 % | 81 % |
| Staff | 17 % | 69 % | 69 % |
| Bow | 17 % | 46 % | 47 % |

For the bow on a 1280 × 720 screen that is about 155 pixels: the hand is at his shoulder, the effect starts at his hip.

**What each fix solves:**

| Cause | Fixed by A1–A3 | Needs 3D |
|---|---|---|
| 1–5 | yes, in 2D and in 3D | no |
| 6 | no | yes, or a much richer 2D rig for each monster |

So 3D is worth it for monsters whose **pose** is wrong. For the hero, whose arms do move, A1–A3 may be enough.

## 3. A: one rule for positions and times

### 3.1 Sockets (A1)

A **socket** is a named point that moves with the fighter's animation. Effects, arrows and spells ask the fighter for a
socket; no code holds a fraction of the box any more.

| Socket | On | Used for |
|---|---|---|
| `hand`, `hand_far` | the hero (already in every hero clip) | holding the weapon |
| `tip` | the weapon (new: an empty node in its `.anim`) | the sword's end, the staff's crystal, the bow's arrow |
| `aim` | everyone; by default the middle of the painted picture | where spells, arrows and hits land (job B8 of doc 36) |
| `strike` | a monster: its fist, claw or mouth | where its attack starts |
| `feet`, `head` | everyone | dust, shadow; name, HP, "!" |

- `cFighterView` gets one new call, "where is this socket now". It includes the lunge, the step and the stretch (cause 4).
- A fighter without a socket uses the nearest sensible one (`tip` → `hand` → `aim`) and the log says so once.
- A looping effect follows its socket every frame; a burst stays where it started.
- A monster's effects stay bound to that monster and obey `"onFoeDeath"` (CLAUDE.md).
- **F1 > Sockets** draws a cross and the name on each one, so a wrong place is seen at once.

### 3.2 Times (A2)

- The clips get their marks back: `release` (the arrow or spell leaves) and `hit` (the blow lands).
- The effect, the sound and the damage number use the clip's mark; 180 ms stays only for a clip without one.
- **The marks move the show, never the rules.** Damage and clocks stay as they are, so auto-play without drawing gives
  the same results.

### 3.3 The same space (A3)

The battle's effects are placed in the scene, in metres, at their socket. The stage's fires already work this way (a world
group, doc 21 §4.3), so this is a small first part of B3. Full 3D particles (rings on the ground, trails) stay in B3.
Limit: particles simulated on the GPU are not drawn in a world group; these effects use the CPU.

### 3.4 Accepted when

- For every hero clip and weapon, a release effect starts within **3 %** of the hero's height from the socket, and within
  one frame of its mark (a unit test).
- A GIF of each weapon's attack, before and after, for the owner.

## 4. M: 3D monsters

**Built (2026-12-23), described in [engine/29](../engine/29_3D_HERO.md) §4.** The Thicketoad and the hero fight in 3D. Different from this plan:
one data file, `assets/data/actors3d.json`, for every fighter in place of an `.actor.json` each; a unit test in place of
`check_actor.py`; an editor for the weapon, the arrow, the effects and the times.

### 4.0 The trial monster: the Thicketoad (Q244, 2026-12-23)

The owner chose the tutorial's monster in place of the Stone Golem proposed in §4.1. The rest of §4.1 is kept for the golems.

- **For it:** every new player meets it; it is a boss-like fight with lunges, sweeps, slams and spells, so it tests every
  kind of position; its body is round, with no cape and no human face. Today it is two pieces, so its arms never move.
- **Harder than the golem:** its skin must bend at the elbows, knees and belly, and it wears moss, ferns and flowers.
- **How:** its painting becomes a model with the same tool as the buildings ([39](39_TOWN_3D.md) §4.5), then a skeleton from UniRig, then the
  clips posed in Blender. If the skin bends badly, the limbs are cut into separate pieces, each on its own bone.
- **Sockets:** `strike` on each hand, `mouth` for spells, `aim` on the belly, `head`, `feet`.
- **Its painted 2D version stays**, for the comparison and for going back.

### 4.1 What went wrong in November, and what is different

The 3D hero of 2026-11-02 "looks very bad" (doc [engine/20](../engine/20_CHARACTER_ART.md) §4): an AI-made human, a soft face,
a cape, one skin over all of it, and poses made by code. The trial avoids every one of these.

**First proposed: the Stone Golem (`golem`)**, now a candidate for M3:
- **Stone blocks need no skin.** Each block hangs on one bone, so nothing stretches at the elbows.
- It has no face or cloth to get wrong, and its fists show at once whether effects land correctly.
- It is a one-picture monster today, so the gain is large.
- **One model can serve five monsters:** stone, ore, lava, ice and the twin golem, by texture and size.

### 4.2 The rules a 3D fighter must follow

| Rule | Why |
|---|---|
| Metres; the feet at the origin; facing +Z | stands on its mark without corrections |
| The same clip names as in 2D (`idle`, `attack`, `hurt`, `die`, ...) | the battle code does not change |
| The sockets of §3.1 as empty nodes on the bones | effects come from the hand itself, in 3D |
| At most 48 joints | the browser's and the phones' limit |
| Clips stay in place; the game moves the fighter | no sliding feet, no double movement |
| 0.1–0.15 s of blending between clips | no jump from one pose to the next |

- **Marks:** glTF has no standard for `release` and `hit`, so a small `<name>.actor.json` beside the model holds them, with the
  size and the clip names.
- **`tools/check_actor.py`** refuses a model that breaks a rule, and is run as a test. A wrong model is found before the game.

### 4.3 The code

- `cGltfFighterView` beside `cAnimFighterView`: `looks.json` already has `"render": "3d"` and `"model"`; today the game says it
  cannot and draws 2D.
- The engine can already do the rest: skins, blending, each bone's place, shadows. New is handing the posed model from the
  battle to the stage that draws it.
- **2D and 3D can stand in one fight**, and one word in the data goes back to 2D.
- What must work on it as on the others: the tint, the darkening before a boss's banner, the attack beat's lunge, the
  special attack's introduction, dying.

## 5. The steps

| Step | What | Size | Waits on | The owner sees |
|---|---|---|---|---|
| **M1** (built) | `cGltfFighterView`, `.actor.json`, `check_actor.py`, sockets and marks for a 3D fighter, its effects placed in the scene; with a test model | medium | | F1 > Sockets on a test model |
| **M2** (built) | **the Thicketoad** | medium | M1 | **the tutorial fight in 2D and 3D, side by side: go on or stop** |
| **M3** | monsters chosen by the owner (five golems could share one model) | by monster | M2 accepted | |
| **A1** | sockets, effects from them, F1 > Sockets | small | | GIFs before / after |
| **A2** | `release` and `hit` marks in the clips | small | | the same |
| **A3** | battle effects placed in the scene | medium | | the same, with a moving camera |

- **M1 and M2 came first** (Q240: try 3D). A1–A3 come later and reuse M1's sockets for the 2D fighters.
- Windows only, until the owner asks for the browser or Android.

## 6. Risks

| Risk | Answer |
|---|---|
| 3D monsters look worse than the paintings, as the hero did | M2 is one monster, and going back is one word |

## 7. The owner's answers (2026-12-23)

| Question | Answer |
|---|---|
| **Q240 First step** | the 2D positions later; try 3D to fix them |
| **Q244 The first 3D monster** | the tutorial's monster (the Thicketoad) |
| **Q246 The 3D hero** | good enough for now; one model for the battle, one for walking; model and animation separate |
| **Q247 A fight in 3D** | yes: the hero and the Thicketoad, the hero facing the monster, not the camera |
