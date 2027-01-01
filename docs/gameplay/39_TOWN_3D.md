# 39. A 3D town that grows (plan, 2026-12-23)

中文：[zh_TW/39_TOWN_3D.md](zh_TW/39_TOWN_3D.md).

**Status: the first town to walk in is in the game since 2026-12-23 (§4.0).** Rescued people live in it and it grows with
them ([40](40_TOWN_PEOPLE.md)). Since 2026-12-31 it starts in ruins and is built again by missions ([53](53_TOWN_REBUILD.md)). The owner (2026-12-23) wants the main screen to be a 3D town that grows.

**The next version of the town is planned in §9** (2026-12-25): AAA rendering, and buildings the player upgrades.

This continues doc [36](36_TOWN_AND_BATTLE_CLARITY.md) §5 (the town's rules: values, places, people). The questions are in §8.
**The 3D monsters and the places of battle effects have their own document since 2026-12-25: [43](43_3D_MONSTERS.md).** The other
sections keep their numbers.

## 1. The plan in short

- **The town (T0–T4):** a medieval castle in the middle with cyberpunk technology around it, a camera the player turns, one map
  where each building grows on its own.
- **The people** are 3D, all of them, since 2026-12-27 (Q258, [40](40_TOWN_PEOPLE.md) §8).
- **The owner judges the look before the expensive art:** one finished corner (step V3, §9.5).

## 2. Why effects are in the wrong place today

Moved to [43](43_3D_MONSTERS.md) §2.

## 3. A: one rule for positions and times

Moved to [43](43_3D_MONSTERS.md) §3.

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
| Turn (which way a drag turns: [46](46_CONTROLS.md) §1; opposite to before since 2026-12-27) | drag, Q / E | drag (up and down tilts too), Q / E |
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

- **He walks, then runs** (2026-12-30): he sets out walking (1.7 m a second), runs after 1.5 seconds when the way is still long
  (3.9 m a second), and walks the last 2.5 m. `town.json` `"hero"`: `walkSpeed`, `runAfterMs`, `speed`. A very large `runAfterMs` makes
  him always walk. His steps: [29](../engine/29_3D_HERO.md) §3b.
- **People and growing:** built later the same day, doc [40](40_TOWN_PEOPLE.md). Two sizes more, at 4 and 10 rescued people.
- **Not yet:** places that change their look by level (§4.2), the cyberpunk part, the camera going to a place by its button (Q241), two fingers to zoom.
  The hero is seen only with 3D fighters on; without them a "You" sign marks him.
- **In the web version since 2026-12-24** (the owner asked): downloaded the first time it is opened ([26](../engine/26_WEB_DOWNLOAD_ON_DEMAND.md) §4.7).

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

**Limits** (since 2026-12-25 for the web and phones only, §9.3): all pieces of a level in one file sharing one texture; the town at most 60,000 triangles (the battle stage has
56,000), 60 draws and 3 MB of download a level. The browser shows shadows from the sun at graphics quality High or Medium (since 2026-12-28); phone apps show none.

## 5. M: 3D monsters

Moved to [43](43_3D_MONSTERS.md) §4.

## 6. The steps

| Step | What | Size | Waits on | The owner sees |
|---|---|---|---|---|
| **T0** (built, §4.0) | the town: map, places, walking, tapping, two views; with real models instead of gray boxes, without the slider for the level | medium | | a town to walk in |
| **T1** | **the tools tried: the castle and one house at looks 1–3**, in the town's light | medium | Q242 | **judge the look: go on or change** |
| **T2** | the values and rules (doc 36 §5.2), the moment of growth | medium | T0 | rescuing somebody changes the town |
| **T3** | all 17 places at the first levels; it replaces today's main screen | large, mostly art | T1 accepted | the new main screen |
| **T4** | life: smoke, the forge's fire, a turning mill; the later levels. People walking: built ([40](40_TOWN_PEOPLE.md)) | medium | T3 | |

- The steps M1–M3 and A1–A3 (monsters, battle effects) are in [43](43_3D_MONSTERS.md) §5. The town does not depend on them.
- Windows only, until the owner asks for the browser or Android.

## 7. Risks

| Risk | Answer |
|---|---|
| 3D buildings beside painted 2D people look like two games | seen in T1 with the hero standing at the house; the same light falls on both |
| The town loads slowly or is slow on phones | the limits of §4.5; the graphics options work on it |
| The town becomes a detour before each climb | the list and the gate are one tap away; no walking is forced |
| An AI 3D model's licence forbids selling somewhere | the proposed tools are MIT; check the licence before using Hunyuan3D output in a release |

## 8. Questions

The owner's answers of 2026-12-23:

| Question | Answer |
|---|---|
| **Q241 The town's camera** | both: it starts north up; a place's button moves the camera there, at any angle that fits; the player can turn it (§4.3) |
| **Q242 The town's art** | a castle in the middle, cyberpunk technology around it; made with an open-source tool from a picture or a text (§4.5). **The tool: TRELLIS.2; Pixal3D is tried too when a result is not good enough** |
| **How many triangles** (12-23) | the light copies are fine for most things; **bosses and some special things keep many triangles** ([engine/28](../engine/28_AI_3D_MODELS.md) §4) |
| **Q243 How many looks at first** | looks 1–3 |
| **Q245 The hero and the people** | painted 2D for now. Later the same day the owner asked for the hero in 3D: [engine/29](../engine/29_3D_HERO.md), now in the game |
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

Next for the town: the steps of §9.5, on the owner's word.

## 9. The modern town: AAA rendering, buildings to upgrade (plan, 2026-12-25)

**Status: V1 to V4 are built (2026-12-26 and 27, §9.7–§9.10). The rest is a plan.** The owner wants the town to look like a modern game: **the rendering is meant, not
another style of town.** The castle with cyberpunk technology (Q242) stays. The answers are in §9.6, the open points in
[13](../project/13_OPEN_DECISIONS.md) §2b.

**Every step is made for the PC and the web together (the owner, 2026-12-26):**

- A step is finished when it runs in the Windows version **and** in the web version. The web version is built and tried each
  time; it is published only when the owner asks.
- Every effect can be changed by the player in **Settings > Graphics**, the game's own screen, never only in a debug window
  (ImGui). Its row comes in the same step as the effect, with "Auto" choosing by device (§9.3).
- The rows read well on every screen ([12](12_UI_LAYOUT.md) §4.3).
- The base is there: the town already runs on the web and downloads its files (6.8 MB) the first time it is opened
  ([engine/26](../engine/26_WEB_DOWNLOAD_ON_DEMAND.md) §4.7), and Settings > Graphics is the same on both.

### 9.1 Why today's town looks old

| | Today | Seen as |
|---|---|---|
| **The renderer has** | physically based materials with normal maps, light and reflections from the sky picture, one sun with shadows, ACES tone mapping, 4x smooth edges | a good base; it stays |
| **No HDR picture** | each model's shader turns its own light into screen colours at once | lamps and windows cannot glow; no colour grading for the whole picture |
| **No ambient occlusion** on the screen | only what is painted into each model | houses seem to float on the grass |
| **One shadow map** for the whole town | its detail is spread over everything | coarse shadows beside the hero |
| **No air** | the far ground is as clear as the near | no depth, an empty horizon |
| **Models** | 12 buildings share one house of 6,000 triangles, with 1024 textures | the same house everywhere, coarse up close |
| **Ground** | flat squares with a repeating picture, a few ferns | a board, not a place |
| **People** | 2 in 3D, the others 32-pixel pictures | two games in one picture (Q258: all in 3D) |

The renderer and the content must both change: effects over 12 equal houses on flat grass would still look empty.

### 9.2 The picture we aim for

- **Stylised AAA:** rich light, air and detail with painted shapes and colours, in the direction of Genshin Impact and Zelda. It
  fits the painted look of the hero and the bosses ([engine/30](../engine/30_LOW_POLY_LOOK.md)); the town's people get it too.
- **Always late afternoon:** a low, warm sun, long shadows, haze between the houses, lit windows and forge fire. The glowing
  technology is seen well against it. The sun never moves, so every place is tuned once.
- **A compact town:** houses close together round a square, their fronts to the street, low walls, stalls, lamps, trees; hills and
  the tower behind, so no empty horizon.

### 9.3 The rendering

| | What | How | Windows | Web on a PC | Phone |
|---|---|---|---|---|---|
| 1 | **HDR picture, then one finishing pass** | the scene is drawn into RGBA16F; exposure, ACES and colour grading move from `fs_mesh.sc` to the end | yes | yes | yes, if a phone is fast enough |
| 2 | **Bloom** | bright parts made smaller and blurred in steps, then added | full | half | small or off |
| 3 | **Ambient occlusion** | from the depth of the scene, at half size | yes | off at first | off |
| 4 | **Sharper sun shadows** | 3 areas, near to far, in today's shadow atlas; softer edges | yes | soft disc, as today | soft disc, as today |
| 5 | **Haze by distance and height,** then sun shafts | haze in the shader; shafts in the finishing pass | both | haze | haze |
| 6 | **Grass, flowers and trees** that move in the wind | many copies in one draw; the wind in the vertex shader | thick | thinner | few |
| 7 | **Ground with height** | grass, earth and paving blended into each other, soft road edges | yes | yes, smaller textures | yes, smaller textures |
| 8 | **Lamps and windows** | glowing pieces with bloom; real light only from the nearest (the shader takes 4 lights, the sun is one) | 3 lamps | 1 lamp | glow only |

- **Models on Windows:** 20,000–40,000 triangles and 2048 textures for a building near the camera, with lighter copies farther
  away. The AI tool already makes 60,000 triangles, which are cut down today. The web and phones keep the light copies.
- **At least five building shapes:** house, shop, smith, inn, mill. Then each important place gets its own.
- **The limits of §4.5** (60,000 triangles, 60 draws, 3 MB a level) now count **for the web and phones only.**
- **Windows target (proposed):** 60 pictures a second at 1920 × 1080 on a middle-class graphics card. Only an RTX 4070 is here to
  measure on, so the limit there is about 6 ms of its time a frame.
- **One renderer, switched on by scene:** each effect is a field of the stage's data, and only the town has it at first. Battles
  and floors keep today's picture, pixel for pixel, until the owner likes the town. Then they follow.
- **Settings > Graphics** gets each effect as a row in the step that builds it, with Auto by device ([engine/27](../engine/27_GRAPHICS_OPTIONS.md)).
- **Not planned:** ray tracing, light bouncing in real time, a moving sun. They cost most and show least in this fixed light.

### 9.4 What the player does: build and upgrade

```
climb ──> bring back people, gold and materials ──> choose a building ──> see it grow ──> its bonus helps the next climb ──┐
  ▲                                                                                                                        │
  └────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────┘
```

- **Rescued people open a building, materials upgrade it.** Three levels, which are the looks 1–3 (Q243).
- **The town's level** comes from the three values (Q213) and says how high a building can go. The values never fall, and nothing is ever lost.
- **Before paying,** the player sees the next look, the price and the bonus.
- **The moment of growth** (§4.2): the camera goes there, dust, the new building, a dialog with OK.
- **Main places stay fixed; a few free plots** take buildings found in the tower, which give small rewards (Q80).
- **No chores:** no waiting time, no daily login, no repairs. Every place can be reached with one tap.

**The first bonuses (proposed, Q284):**

| Building | Each level gives |
|---|---|
| Smith | weapon upgrades cost less |
| Shop | more goods |
| Healer | a potion at the start of each climb |
| Bakery | a little more HP for the climb |
| Inn | more stamina at most |
| Library | a hint about the next boss |

They change how hard the tower is, so they are measured with auto-play ([34](34_AUTO_PLAY_AND_BALANCE.md)) before they stay.

**At a place:** the camera glides in to its owner at work outside (the smith at the anvil), and the menu stands beside them, not
over them. Upright, the menu is below. Closing it glides back. No rooms inside, no loading. This replaces today's list over the town.

### 9.5 The steps

| Step | What | The owner sees |
|---|---|---|
| **V1** | **Built 2026-12-26 (§9.7).** Rows 1, 2 and 5 of §9.3 (haze only) and the late-afternoon light, on today's town | the same view before and after |
| **V2** | **Built 2026-12-26 (§9.8).** Rows 3 and 4 | the same |
| **V3** | **Built 2026-12-26 (§9.9).** **One finished corner:** the smith and two different houses, ground, grass, lamps, the hero | **judge the look: go on or change** |
| **V4** | **Built 2026-12-27 (§9.10).** The compact town with all buildings, trees and hills; everybody in 3D (Q258) | the new town |
| **T2** | the values, upgrades with their price and bonus, the moment of growth | a building upgraded after a climb |
| **T3** | the camera moving in at each place, the free plots | the finished loop |
| **V5** | tried on a phone, the Auto choices of each device adjusted by what was measured | the same town on each device |
| **V6** | the same rendering in battles, then on the floors | before and after |

- V1 and V2 need no new art, so they show early how much the renderer alone gives.
- The expensive art starts only after V3 is accepted.
- T2 does not depend on V1–V4: it can come first (Q285).
- Today's main screen stays until the town is finished and tried on a phone, as decided ([16](../project/16_DECISION_PLAN.md) §3).

**Risks:**

| Risk | Answer |
|---|---|
| Bright edges look jagged once the HDR picture is smoothed before its tone mapping | checked in V1; bright samples weigh less when they are joined |
| The 2D sprites, effects and signs change colour in the finishing pass | the screen's texts are drawn after it; sprites and effects standing in the scene are compared picture by picture |
| AI-made buildings do not look alike | one painted sheet with all buildings first, then a model from each |
| Bonuses make the tower too easy | small numbers, in data, measured by auto-play |
| Windows and the web drift apart | one `town.json`; only models, textures and settings differ |

### 9.6 The owner's answers (2026-12-25)

| Question | Answer |
|---|---|
| **Q275** What does "modern" mean? | the rendering (AAA), not the look of the town |
| **Q276** What does the player do there? | build and upgrade |
| **Q277** What happens at a place? | the camera moves in on its owner, the menu beside them |
| **Q278** Who decides the layout? | main places fixed, a few free plots |
| **Q279** Which AAA style? | stylised (since 2027-01-01: realistic, Q311, [34](../engine/34_REALISTIC_ART.md) §7; the town follows in its R7) |
| **Q280** Which devices? | Windows gets everything, the web and phones less |
| **Q281** Where? | the town first, then battles and floors |
| **Q282** Which light? | always late afternoon |

Still open: the price of an upgrade (Q283), the bonuses (Q284), what is built first (Q285).

### 9.7 V1 as built (2026-12-26)

![left: before, right: V1, on Windows](town/v1_before_after.jpg)

The same models, the same camera. What changed:

- **Light:** a low, warm sun with long shadows, and a painted late-afternoon sky (`town/sky_afternoon.jpg`, made by
  `tools/town/make_sky.py`, which puts its sun where `town.json` puts the light).
- **One finishing pass:** the scene is drawn as HDR light; glow, tint, contrast, saturation and darker corners are applied to
  the whole picture at the end (`cPostPass`, `src/engine/src/gltf_renderer/post_pass.h`; shader `fs_finish.sc`).
- **Glow:** light above a threshold spreads softly, in 6 sizes (half: 5).
- **Haze:** thicker with distance, thinner with height, golden towards the sun.
- **The data:** `town.json` stage `"finish"` and `"haze"`; its `_doc` explains each field. A stage without them is drawn as before,
  so floors keep their picture (battles have it since 2026-12-26: [42](42_MODERN_BATTLE.md) §3.1).

**In Settings > Graphics** ([engine/27](../engine/27_GRAPHICS_OPTIONS.md) §1), Auto means:

| Row | Windows | Web on a PC | Phone |
|---|---|---|---|
| Film light (HDR) | on | on | off |
| Glow | full | half | off |
| Distant haze | on | on | on |

**Measured** at 1920 × 1080 on the RTX 4070, whole town and behind the hero: 0.66 and 0.72 ms of the graphics card a frame with
all three, 0.60 and 0.55 ms without. **No real phone has been tried yet** (V5).

**Checked:** Direct3D 11 and 12 and Vulkan give the same picture, OpenGL nearly the same. The web version draws it with WebGPU at
60 pictures a second in a PC browser, also at a phone's screen size.

**A fault found on the way and fixed:** with the web's "small files" download, the ground of the town was white. The model reader
opened a ground picture by its own name and missed the small copy ([engine/32](../engine/32_SMALLER_DOWNLOADS.md)).

**Still visible, for the next steps:** the empty horizon and the equal houses (V3, V4) (the coarse shadow edges are gone since V2).

### 9.8 V2 as built (2026-12-26)

![left: V1, right: V2 with the new hero, on Windows](town/v2_before_after.jpg)

- **Contact shading** (ambient occlusion): soft shade where things meet, for example under the battlements, round the castle door and
  where a stone lies on the grass. It is computed at half size from the distances the scene leaves in its picture (`fs_shade.sc`,
  smoothed by `fs_shade_blur.sc`). Bright, sunlit places get less of it.
- **Sharper sun shadows:** the view is cut into 3 areas, near to far, and each gets its own shadow picture. The hero's bow
  can now be seen in his shadow, and the edges are soft.
- **Flat ground no longer throws a shadow.** The paths lie a little above the grass, so sharp shadows drew a black line along them.
- **The data:** `town.json` stage `"finish"` `contactShade` and `shadeReach`, and `"shadowAreas": 3`. A stage without them is drawn
  as before; battles do not use them yet.
- **The new hero** ([engine/29](../engine/29_3D_HERO.md) §3) walks the town with the battle's model.

**In Settings > Graphics,** Auto means:

| Row | Windows | Web on a PC | Phone |
|---|---|---|---|
| Contact shading | on | off, can be switched on | off |
| Sun shadows | sharp | since 2026-12-28: sharp at quality High, simple at Medium, else only the soft disc | no effect |

**Measured** at 1920 × 1080 on the RTX 4070, graphics card time a frame:

| View | V2 | without contact shading | without sharp shadows | without both |
|---|---|---|---|---|
| Behind the hero | 1.27 ms | 1.06 ms | 1.01 ms | 0.79 ms |
| Whole town | 0.93 ms | 0.79 ms | 0.79 ms | 0.78 ms |

**Checked:** each switch alone; Direct3D 11 and 12 and Vulkan give the same picture, OpenGL nearly the same. The web version runs at 60
pictures a second in Chrome on the same PC, with contact shading on and off. **No real phone has been tried yet** (V5).

**A fault found on the way and fixed:** with Lighting on "simple" (phones), models with metal parts were drawn as if all of them
were metal, so the hero and some bosses were nearly black.

### 9.9 V3 as built (2026-12-26)

![left: V2, right: V3, on Windows](town/v3_before_after.jpg)

![the finished corner: the smith, the meadow, against the sun](town/v3_corner.jpg)

- **Three new buildings,** made as in [engine/28](../engine/28_AI_3D_MODELS.md) from new paintings: an open smithy with a fire, a narrow
  timbered house with a round tower, a thatched cottage. Each has 24,000 triangles with 2048 pictures on Windows, and 7,000 with 1024
  ones for the web and phones (`web_parts.json` "instead"). Their windows, fire and magic lines glow (`tools/town/make_buildings.py`).
  **The smithy stands once the blacksmith is rescued;** until then its ruin does, as before.
- **One ground instead of flat squares:** grass, earth and paving go over into each other with soft, uneven edges, with small bumps, and
  low hills far out (`ground_mesh.h`; `town.json` `"terrain"` and `"ground"`). It covers the whole town. The pictures are made by
  `tools/town/make_ground.py`.
- **A meadow in the wind:** tufts and flowers where no road or building is, up to 26 m from the camera. They bend away from the hero
  (`grass_field.h`, `mesh_common.sh`; the kit: `tools/town/make_pieces.py`).
- **Four street lamps** and the smith's fire light what is near them. Only the nearest are real lights; all of them glow.
- **Moved for the corner:** the road to the tower now passes west of the smith, the library is 2.3 m further east, and the cottage
  stands in the place of the east house.

**In Settings > Graphics,** Auto means:

| Row | Windows | Web on a PC | Phone |
|---|---|---|---|
| Grass (new) | thick | thin | few |
| Stair and lamp lights | 3 | 3 | 1 |

**Measured** at 1920 × 1080 on the RTX 4070, graphics card time a frame, the hero in the meadow:

| Grass | thick | thin | few | none |
|---|---|---|---|---|
| Time | 1.75 ms | 1.45 ms | 1.36 ms | 1.32 ms |

**On the web** the new files add about 1.9 MB to the town's download at high quality and 0.9 MB at small.

**Checked:** Direct3D 11 and 12, Vulkan and OpenGL; a phone's settings on the PC; the town at its smallest and largest; a tower floor and
a battle look right. The web version runs at 60 pictures a second in Chrome on the same PC, at PC size and at phone size with
the small download. **No real phone has been tried yet** (V5).

**Still visible, for V4:** the other houses, the castle, the tower and the dark ferns are the old ones; no trees; a bare horizon.

### 9.10 V4 as built (2026-12-27)

**On the web the town is open** since version 47 (the owner, 2026-12-28; locked for a day because of its download: `town.json` `"webLocked"`, [engine 26 §4.7](../engine/26_WEB_DOWNLOAD_ON_DEMAND.md)).

![left: V3, right: V4, on Windows; the whole town, and behind the hero](town/v4_before_after.jpg)

![the library, the farmhouse, the mill, the south street](town/v4_places.jpg)

- **Every place has its own building:** castle, magic tower, village hall, shop, inn, bakery, clinic, library, mill, weavers' house,
  farmhouse and a blue house, beside the three of V3. The smithy's ruin is new too. All doors face the street.
- **A square to come home to:** a fountain with a crystal, a market stall, a hay cart, benches, flower tubs, low walls and fences.
  The houses stand closer together than before.
- **Trees, woods and hills:** trees between the houses, woods all round, mountains at the horizon. A tree stands where a house will
  come and makes room for it when the town grows (`"until"` in `town.json`). Nobody walks through a trunk. A tree close to the camera is not drawn while
  the camera is inside its leaves. **Its shadow stays** (2026-12-30, `cTreeField::f_ChooseShade`, `cGltfRenderer::f_DrawShadow`), and so does that of a lamp or signpost
  left out because it is right before the camera; before, the shadow went out and came back as the hero walked. The woods throw shadows 24 m farther than their full trees (56 m).
- **The mill's sails turn** (`"spin"`).
- **Everybody is in 3D** (Q258): 17 new people, 21 in all ([40](40_TOWN_PEOPLE.md)).

**How it is made.** The paintings come from `tools/town/paint_buildings.py`, the models from TRELLIS.2, the game's files from
`tools/town/make_buildings.py`. The trees and the small pieces are built by scripts, without AI (`make_trees.py`, `make_pieces.py`). The woods are
drawn by `tree_field.h`: full trees near the camera, light copies farther away. The Grass setting also thins the woods.

**Measured** at 1920 × 1080 on the RTX 4070, graphics card time a frame, the town at its largest:

| View | Time |
|---|---|
| Whole town | 2.0 ms |
| Behind the hero, four directions | 2.2 to 2.6 ms |
| The same with a phone's settings, on the PC | 1.0 ms |

V3 took 1.75 ms.

**Loading and memory.** With the first version of the new models the game stopped for about 1.3 s once the town had loaded. The
textures' smaller copies are now made while loading, in the background, and the stop is about 0.13 s. The PC's surface textures are 1024 instead of 2048, with no
difference to be seen beside a house. The town's textures take about 0.65 GB on the graphics card, instead of 1.4 GB.

**On the web** the new files add about 9 MB at high quality and 6 MB at small, for the whole town with everybody in it.

**Checked:** Direct3D 11 and 12, Vulkan and OpenGL; a phone's settings on the PC; the town at its smallest and largest; a tower floor and
a battle. The web version runs at about 57 pictures a second in Chrome on the same PC, at PC size and phone size at the same time,
**with the town at its smallest**. Its largest size was not measured on the web, and **no real phone has been tried** (V5).

**Still visible:**

- Long skirts and coats bend with the legs like trousers. Faces do not move and hands are fists.
- The fields outside the town are empty between the woods and the houses.
- The paintings were made with Qwen-Image 2.1, which **does not allow commercial use**. Before the game is sold they have to be made again with
  another model (Q99, [16](../project/16_DECISION_PLAN.md)).
