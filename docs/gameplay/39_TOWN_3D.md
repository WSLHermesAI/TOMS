# 39. A 3D town that grows, then 3D monsters (plan, 2026-12-23)

中文：[zh_TW/39_TOWN_3D.md](zh_TW/39_TOWN_3D.md).

**Status: the first town to walk in is in the game on Windows since 2026-12-23 (§4.0). Rescued people live in it and it grows with
them ([40](40_TOWN_PEOPLE.md)). The trial fight in 3D (M1, M2) is in the game** since 2026-12-23:
[engine/29](../engine/29_3D_HERO.md). The owner (2026-12-23) wants the main screen to be a 3D town that grows. Later some
monsters may become 3D, because in 2D the animation and the special effects are visibly away from the right place.

This continues doc [36](36_TOWN_AND_BATTLE_CLARITY.md) §5 (the town's rules: values, places, people). The questions are in §8.

## 1. The plan in short

1. **One 3D monster as a trial (M1–M2):** the Thicketoad, the tutorial's monster (Q244). It shows whether 3D puts
   animation and effects in the right place. The owner compares it with the 2D one before any other is made.
2. **The town in 3D (T0–T4):** a medieval castle in the middle with cyberpunk technology around it, a camera the player
   turns, one map where each building grows on its own. The hero and the people stay painted 2D (Q245).
3. **The 2D fighters' positions (A1–A3) come later** (Q240). The gap comes from how the game places effects, not from the
   drawings being 2D, so the 3D monster gets sockets and marks (§3) from the start. **Until A is done, effects that start
   at the 2D hero's weapon stay as far off as today**; those that start at or land on the 3D monster are right.

Two points where the owner judges the look, before the expensive art: one house (T1) and one monster (M2).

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

## 4. T: the town

### 4.0 Built: a town to walk in, with the view button (2026-12-23)

The owner: "make a button to switch whole town view and make camera focus on player, while focus on player it will like dragon
quest walk in town". Main screen > **Town** (城鎮). Today's main screen stays as it was.

![the whole town, and behind the hero](town/town_two_views.jpg)

| | Whole town | Follow the hero |
|---|---|---|
| The camera | high, north up; all of the town in the window, landscape or portrait | low behind the hero, 6 m away; swings slowly behind him while he walks, comes closer when a building is in the way |
| **The button at the bottom right, or Tab** | goes to the hero | goes back to the whole town |
| Walk | arrow keys or WASD, or tap the ground or a sign | the same; up is always away from the camera |
| Turn | drag, Q / E | drag (up and down tilts too), Q / E |
| **+ and − at the right, or the wheel** | nearer, and the picture follows the hero; − goes back to all of the town | nearer or farther, 2.6 to 10 m |

- **Going into a place:** tap the building or its sign: the hero walks to its door and it opens. Or walk there and press the
  red button (Enter, Space). Esc or "Back" leaves the town.
- **The places:** the castle (quests), the tower (a climb), the village, the shop, the smith (a ruin until he is rescued).
- **The art:** the castle, the house and the ruin of §4.5 (TRELLIS.2, 6,000 triangles each), the battle stage's tower and plants, the
  floors' ground pictures; the day sky is drawn by `tools/town/make_sky.py`.
- **Data:** `assets/data/town.json`: the ground, the places with their doors, the cameras. A new building is a model file and one line.
- **Code** (`systems/town/`): `cTownPlan` (where he can walk, the way to a door), `cTownCamera` (the two views), `cTownView` (the
  town on the screen). `unit.town_test`, `scenario.main_town`.
- **Every window size, both ways up** (2026-12-24): looked at from 390 × 844 to 2560 × 1080, landscape and portrait, with the phone layout and
  without. Signs, names and words never cover each other or the panels, and none is cut off (`cTownLabels`). In a tall window the
  whole town is seen more from above, so it fills more of the screen.

![the town in seven window sizes](town/town_sizes.jpg)

- **He never leaves the picture** (the owner, 2026-12-24): an invisible wall runs round the town (`town.json` `sizes`: `from`, `to`), and the
  whole-town view always holds all the ground inside it, with room for the buttons below. So it holds at any turn, zoom and window
  shape; `unit.town_test` checks the corners, sides and middle at 8 turns, 8 zooms and 5 window shapes.
- **Loading** (2026-12-24): the first time the town is ever opened, the light of its sky is worked out, then kept on disk. In the debug
  build that took 7 s. The work is now compiled optimised in debug too (`src/game/pictures`) and done on all six sides of the sky at
  the same time. The town also loads while the main screen shows, and the floor stays loaded behind it.

  | Until the town is ready | Before | Now |
  |---|---|---|
  | Debug build, first time | 7.2 s | 1.0 s |
  | Debug build, later | 0.8 s | 0.7 s |
  | Release build, first time | 0.9 s | 0.4 s |
  | Release build, later | 0.14 s | 0.15 s |

- **People and growing:** built later the same day, doc [40](40_TOWN_PEOPLE.md). Two sizes more, at 4 and 10 rescued people.
- **Not yet:** places that change their look by level (§4.2), the cyberpunk part, the camera going to a place by its button (Q241), two fingers to zoom.
  The hero is seen only with 3D fighters on; without them a "You" sign marks him.
- **Not in the web version** until the owner asks: the button does not show there.

### 4.1 What is reused

| Need | Already there |
|---|---|
| Ground, walking, tapping a place, finding the way, people | the 3D floors (doc [24](24_STAGE_3D.md)) |
| A camera turned 45°, 8 directions | the dungeon tower (doc [38](38_DUNGEON_TOWER.md)) |
| Models placed at a point, one file holding many pieces | the battle stage's `"props"` with `"node"` |
| The 17 places, who opens each, what they do | `hub.json` and its rescue flags |
| Loading in the background, the loading circle, graphics options | the floors' stage; the town takes its slot, since a floor is never shown with the main screen |

### 4.2 One map, plots that grow

Doc 36 proposed another map file for each town level. **This plan uses one map instead:** the player learns where things
are, each building can change alone, and there is one map to keep, not five. A **plot** is a piece of land with a list of
stages; the last stage whose conditions are met is shown.

```json
"levels": ["ruins", "camp", "village", "town", "city"],
"plots": [
  { "id": "forge", "place": "hub_blacksmith", "at": [12, 8], "turn": 90, "size": [3, 2], "door": [12, 10],
    "stages": [
      { "model": "ruin_b" },
      { "model": "forge_1", "needs": { "flag": "home.blacksmith" } },
      { "model": "forge_2", "needs": { "flag": "home.blacksmith", "level": "town" } } ] },
  { "id": "east_road", "at": [20, 6], "size": [1, 3],
    "stages": [ { "model": "rubble" }, { "model": "", "needs": { "population": 8 } } ] }
]
```

- **What grows:** buildings (ruin, repaired, larger), blocked roads that open, and extras by level (lamps, stalls, flags,
  trees, more people).
- **Nothing about the look is saved.** It follows from the rescue flags and the three values of doc 36 §5.2, so an old
  save opens with the right town.
- **The moment of growth:** the first time the town is entered after a change, it shows the old state, the camera goes to
  the plot, dust rises, the new building stands up, and a dialog with OK says what happened. Several changes play one after
  the other; a tap skips.
- **Adding a building later** is a model piece and a few lines of data, no code.

### 4.3 The screen

- The tower stands behind the town, always in view. Its gate is a place like the others and starts a climb.
- Tap a building or its sign: the hero walks to its door and it opens. A name sign
  floats over each open building.
- Gold, crystals and stamina stay on the screen. Landscape and portrait both work.

**The camera (Q241, 2026-12-23): both angles, and the player can turn it.**
- **Entering the town:** north up, the whole town in view.
- **Pressing a place's button** (the store, the smith, ...): the camera glides to that building and turns to whatever angle
  shows it best. Each plot can say its own view (`"view"`: turn, tilt, distance); without one, the camera faces the door,
  turned a little to the side, at the distance where the whole building fits, in landscape and in portrait.
- **Leaving the place:** the camera glides back to where it was.

The same town north up and turned 45°:

![north up and turned 45 degrees](town/camera_north_vs_45.jpg)

| | North up | Turned 45° |
|---|---|---|
| What is seen of a house | mostly its front or back and roof | two sides, so its shape is clearer |
| The streets | level and upright; the way up the screen is the way north | slanted, as in Diablo |
| The tower | straight behind the castle | to the side, less hidden |
| Weak point | flat, like the story floors | a house in front can hide the hero |

Turned by the player from there:

![other angles](town/camera_free.jpg)

- **Mouse and keys:** right drag turns and tilts, the wheel goes nearer or farther, Q / E turn by 45°, Home goes back.
- **Touch:** drag on empty ground turns, two fingers go nearer or farther, a small compass button goes back.
- **Limits:** any way round, a tilt of 20–65°, never under the ground. Entering the town always starts north up.
- The walking keys follow the screen (up is always away from the camera). A house between the camera and the hero is drawn
  half seen-through, as the walls are in the first-person view.

The pictures are gray-box mock-ups: sizes and places only, not the art.

### 4.4 The code

| Part | What | Where |
|---|---|---|
| `cTownSystem` | the values, the levels, which stage each plot shows, what changed since the last visit; no drawing; a unit test | `systems/town/` (new) |
| `cTownView3D` | the stage row, the camera, the tapped building, the signs' places, the growth moment | `systems/town/` (new) |
| `cMainScreenNode` | stays the node; the panels (chapters, smith, shop) open from places | `nodes/` |
| `town.json` | §4.2 | `assets/data/` |
| The stage host | new: a model that moves, hides or **plays its animation** while shown. Today every model stands still in its rest pose | `battle_stage.*` |

A switch in the data keeps today's main screen until the owner accepts the town.

### 4.5 The art

**The style (Q242):** a medieval castle in the middle, cyberpunk technology mixed in around it. Read here as: stone, wood
and tiled roofs stay, and light strips, signs, antennas and holograms are added, more at each level. The castle grows too.

**How the models are made (Q242: the owner asks for an open-source tool that makes a model from a picture or a text).**
Checked on 2026-12-23 against this PC: RTX 4070 with 12 GB, ComfyUI 0.44.2.

| Tool | From | Gives | Graphics memory | Licence | Here |
|---|---|---|---|---|---|
| **Pixal3D** (Tencent ARC), in ComfyUI | one picture; a second model takes several views | shape and PBR textures, `.glb`; its front follows the picture closely | not stated; the compressed (int8) model file is 5.6 GB | MIT | **try first** |
| **TRELLIS.2** (Microsoft), in ComfyUI, the same workflow | one picture | the same | its own code asks for 24 GB; the compressed (int8) model file is 5.3 GB | MIT; its original code also uses NVIDIA parts with their own licences | **try second, by one switch** |
| **Hunyuan3D 2.0 / 2.1** (Tencent) | one picture | 2.0: installed, shape only in ComfyUI; 2.1: shape and textures | 2.1: 10 GB for the shape, 21 GB for the textures | **not for use in the EU, the UK and South Korea** | not for a released game |
| **TripoSG** (VAST) | one picture | shape only | 8 GB | not checked | spare |
| Meshy, Tripo, Rodin | picture or text | shape, textures, some rig too | none, they run online | paid | **not used:** the pictures would be uploaded |

- **From a text:** in two steps. ComfyUI paints a picture from the text (as our concepts are made), then the picture becomes
  the model. The picture can be judged and repainted before any 3D is made.
- **Installed:** the model files are in the local ComfyUI since 2026-12-23. Both tools run on the 12 GB card (results below).
- **After it, always:** the model is cut down to the game's triangle limit and its texture made smaller (Blender, and
  `simplify_gltf.py`). These tools make far more triangles than the game can draw.
- **For monsters, a skeleton too: UniRig** (MIT, 8 GB, for people, animals and objects) makes bones and skin weights from a
  model. Its successor SkinTokens asks for 14 GB. **Neither makes our attack animations:** those are still posed in Blender.

**Proposed:** paint pictures of the castle and one house at looks 1, 2 and 3, make each into a model with Pixal3D and with
TRELLIS.2, and let the owner choose. Buildings suit these tools: they stand still. Neon strips and signs are added as separate
glowing pieces, so they stay sharp. Poly Haven props (CC0) serve for carts, barrels and plants.

**Tested on 2026-12-23** (look 3 of the castle and the house, and the Thicketoad). Left to right: the painted picture, Pixal3D
front and back, TRELLIS.2 front and back.

![The two tools compared](town/tools_compared.jpg)

| | Pixal3D | TRELLIS.2 |
|---|---|---|
| Time: house (at 1536) | 6.6 min | 10.1 min |
| Time: castle / Thicketoad (at 1024) | 1.9 / 2.7 min | 4.0 / 6.4 min |
| Standing | leans by the picture's camera angle; turning the house 12-15 degrees put it right | upright |
| Buildings | front true to the picture; stone and plaster darker | clean shape and roof, brighter; small props messy |
| The Thicketoad's back | wrong: a smooth lump like a second frog | whole, all moss; the moss is yellower than the picture |

- **Decided (the owner, 2026-12-23): TRELLIS.2.** Pixal3D is tried too when a result is not good enough.
- **Memory:** ComfyUI crashed on the Thicketoad at 1536, twice. At 1024 all four models were made. Use 1024.
- **Size:** each model came out at 14-21 MB and 60,000 triangles. A light copy still looks good at **6,000 triangles for a
  building and 3,000 for the Thicketoad**, about 1.5 MB. How: [engine/28](../engine/28_AI_3D_MODELS.md) §4.
- **The limits below:** 17 places at 6,000 are about 102,000 triangles, so far places need a 3,000 copy (three near at 6,000 and
  fourteen far at 3,000 are 60,000). The 3 MB of download needs shared or smaller textures.
- **Glow:** the light strips and signs come out as plain colour, so they are added as separate glowing pieces, as proposed.
- **Look 1** (the ruined house) also came out well, full and at 6,000 triangles.
- **The skeleton for the Thicketoad** works, from a new picture with its arms apart ([engine/28](../engine/28_AI_3D_MODELS.md) §7).
- **Not tested:** look 2.

**Limits:** all pieces of a level in one file sharing one texture; the town at most 60,000 triangles (the battle stage has
56,000), 60 draws and 3 MB of download a level. The browser and phones show no shadows from the sun.

## 5. M: 3D monsters

**Built (2026-12-23), described in [engine/29](../engine/29_3D_HERO.md) §4.** The Thicketoad and the hero fight in 3D. Different from this plan:
one data file, `assets/data/actors3d.json`, for every fighter in place of an `.actor.json` each; a unit test in place of
`check_actor.py`; an editor for the weapon, the arrow, the effects and the times.

### 5.0 The trial monster: the Thicketoad (Q244, 2026-12-23)

The owner chose the tutorial's monster in place of the Stone Golem proposed in §5.1. The rest of §5.1 is kept for the golems.

- **For it:** every new player meets it; it is a boss-like fight with lunges, sweeps, slams and spells, so it tests every
  kind of position; its body is round, with no cape and no human face. Today it is two pieces, so its arms never move.
- **Harder than the golem:** its skin must bend at the elbows, knees and belly, and it wears moss, ferns and flowers.
- **How:** its painting becomes a model with the same tool as the buildings (§4.5), then a skeleton from UniRig, then the
  clips posed in Blender. If the skin bends badly, the limbs are cut into separate pieces, each on its own bone.
- **Sockets:** `strike` on each hand, `mouth` for spells, `aim` on the belly, `head`, `feet`.
- **Its painted 2D version stays**, for the comparison and for going back.

### 5.1 What went wrong in November, and what is different

The 3D hero of 2026-11-02 "looks very bad" (doc [engine/20](../engine/20_CHARACTER_ART.md) §4): an AI-made human, a soft face,
a cape, one skin over all of it, and poses made by code. The trial avoids every one of these.

**First proposed: the Stone Golem (`golem`)**, now a candidate for M3:
- **Stone blocks need no skin.** Each block hangs on one bone, so nothing stretches at the elbows.
- It has no face or cloth to get wrong, and its fists show at once whether effects land correctly.
- It is a one-picture monster today, so the gain is large.
- **One model can serve five monsters:** stone, ore, lava, ice and the twin golem, by texture and size.

### 5.2 The rules a 3D fighter must follow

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

### 5.3 The code

- `cGltfFighterView` beside `cAnimFighterView`: `looks.json` already has `"render": "3d"` and `"model"`; today the game says it
  cannot and draws 2D.
- The engine can already do the rest: skins, blending, each bone's place, shadows. New is handing the posed model from the
  battle to the stage that draws it.
- **2D and 3D can stand in one fight**, and one word in the data goes back to 2D.
- What must work on it as on the others: the tint, the darkening before a boss's banner, the attack beat's lunge, the
  special attack's introduction, dying.

## 6. The steps

| Step | What | Size | Waits on | The owner sees |
|---|---|---|---|---|
| **A1** | sockets, effects from them, F1 > Sockets | small | | GIFs before / after |
| **A2** | `release` and `hit` marks in the clips | small | | the same |
| **A3** | battle effects placed in the scene | medium | | the same, with a moving camera |
| **T0** (built, §4.0) | the town: map, places, walking, tapping, two views; with real models instead of gray boxes, without the slider for the level | medium | | a town to walk in |
| **T1** | **the tools tried: the castle and one house at looks 1–3**, in the town's light | medium | Q242 | **judge the look: go on or change** |
| **T2** | the values and rules (doc 36 §5.2), the moment of growth | medium | T0 | rescuing somebody changes the town |
| **T3** | all 17 places at the first levels; it replaces today's main screen | large, mostly art | T1 accepted | the new main screen |
| **T4** | life: smoke, the forge's fire, a turning mill; the later levels. People walking: built ([40](40_TOWN_PEOPLE.md)) | medium | T3 | |
| **M1** (built) | `cGltfFighterView`, `.actor.json`, `check_actor.py`, sockets and marks for a 3D fighter, its effects placed in the scene; with a test model | medium | | F1 > Sockets on a test model |
| **M2** (built) | **the Thicketoad** | medium | M1 | **the tutorial fight in 2D and 3D, side by side: go on or stop** |
| **M3** | monsters chosen by the owner (five golems could share one model) | by monster | M2 accepted | |

- **M1 and M2 come first** (Q240: try 3D). They wait on no answer. A1–A3 come later and reuse M1's sockets for the 2D fighters.
- The town and the monsters do not depend on each other; either can wait.
- Windows only, until the owner asks for the browser or Android.

## 7. Risks

| Risk | Answer |
|---|---|
| 3D buildings beside painted 2D people look like two games | seen in T1 with the hero standing at the house; the same light falls on both |
| 3D monsters look worse than the paintings, as the hero did | M2 is one monster, and going back is one word |
| The town loads slowly or is slow on phones | the limits of §4.5; the graphics options work on it |
| The town becomes a detour before each climb | the list and the gate are one tap away; no walking is forced |
| An AI 3D model's licence forbids selling somewhere | the proposed tools are MIT; check the licence before using Hunyuan3D output in a release |

## 8. Questions

The owner's answers of 2026-12-23:

| Question | Answer |
|---|---|
| **Q240 First step** | the 2D positions later; try 3D to fix them |
| **Q241 The town's camera** | both: it starts north up; a place's button moves the camera there, at any angle that fits; the player can turn it (§4.3) |
| **Q242 The town's art** | a castle in the middle, cyberpunk technology around it; made with an open-source tool from a picture or a text (§4.5). **The tool: TRELLIS.2; Pixal3D is tried too when a result is not good enough** |
| **How many triangles** (12-23) | the light copies are fine for most things; **bosses and some special things keep many triangles** ([engine/28](../engine/28_AI_3D_MODELS.md) §4) |
| **Q243 How many looks at first** | looks 1–3 |
| **Q244 The first 3D monster** | the tutorial's monster (the Thicketoad) |
| **Q245 The hero and the people** | painted 2D for now. Later the same day the owner asked for the hero in 3D: [engine/29](../engine/29_3D_HERO.md), now in the game |
| **Q246 The 3D hero** | good enough for now; one model for the battle, one for walking; model and animation separate |
| **Q247 A fight in 3D** | yes: the hero and the Thicketoad, the hero facing the monster, not the camera |
| **Q211 The one button** | cancelled. Later the same day the owner asked for the button that switches the whole town and the hero's view (§4.0) |
| **Q212 What the town is made of** | a real 3D map the hero walks in |
| **Q213 The three values** | as proposed: the table of doc [36](36_TOWN_AND_BATTLE_CLARITY.md) §5.2, they never fall, five town levels |
| **Q214 Selling before the merchant is rescued** | not possible; rescuing him opens it, and trade counts from there |

**Q243, "the rules for five, the art for three":** the town has five looks, one for each level it reaches:

![five looks](town/five_looks.jpg)

- **Rules for five:** the game knows from the start when the town goes from look 1 up to look 5. That is data, and cheap.
- **Art for three:** at first only looks 1–3 (ruins, camp, village) get finished models. A town that reaches level 4 or 5
  still counts as that level, but keeps the look of level 3 until those models are made.
- **Why:** the models are most of the work. Three looks show the style before looks 4 and 5 are made.
- **The cyberpunk part** shows mostly in looks 4 and 5, so looks 1–3 already get a little of it: a glowing strip, a lamp, a
  small sign. Otherwise the mixed style would not be seen in the first version.

Next for the town: the owner tries it, then T2 (growing) and T3 (it replaces today's main screen) on their word.
