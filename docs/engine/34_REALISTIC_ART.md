# 34. Art close to real life: a plan (2027-01-01)

中文：[zh_TW/34_REALISTIC_ART.md](zh_TW/34_REALISTIC_ART.md).

**Status: R0 to R6 are built for the two examples (§8) and wait for the owner's judgement; so does the volcano (§9).** The answers are in §7. R7 waits for the owner's word. Not on the web or a phone.

## 1. In short

- **The gap is mostly art, not light.** With the town's film light switched on for a floor (a trial, third picture below), the floor looked only a little better.
  Flat boxes with small, blurry textures stay flat boxes.
- **Three things make the difference:** materials with four fine maps (colour, bumps, roughness, depth), real shapes at the edges (planks, moss, ivy, stones), and wet
  or moving surfaces that reflect.
- **Make two examples first:** one corner of F01 and one fight with the Thicketoad. You judge them beside your pictures before the other 20 floor looks, 12 battle
  places and 117 monsters are touched.
- **How close:** the two pictures are paintings by an AI, not a running game. The aim is the same materials, light and mood at a glance, not the same picture hair by hair.

## 2. Your pictures and today

![Left: the target. Right: the game today, quality High](realistic_art/battle_target_today.jpg)
![Left: the target. Middle: the game today. Right: the trial, only the light changed](realistic_art/floor_target_today_trial.jpg)

### The battle

| In your picture | Today (measured in the files) | What closes the gap |
|---|---|---|
| Wet, pored skin, moss, a real leaf collar | The Thicketoad: 3,000 triangles, 1024 textures, no roughness map, so skin, leaves and stones all shine alike | The model made again as a boss's (Direct3D-V3, 20,000 to 60,000 triangles, 2048), with roughness; a skin shader: light under the skin, a wet coat |
| Wet mud that mirrors the fire | One flat square with a 512 texture, no roughness map | New ground with depth, puddles, and reflections of the scene |
| Burning houses in layers, smoke, a low sun | Props with 384 textures; the far side is one painted band 1536 wide | New props and far picture; haze; light shafts through the smoke |
| One strong warm light from behind, an outline of light on both | Light from the front side, high glow, purple sky | New sun, sky and colours for the place: data only |
| The monster fills the picture, the camera is low | The monster is small and the lower half is empty ground | The camera: closer and lower, above all upright. **Costs nothing** |

### The floor

| In your picture | Today | What closes the gap |
|---|---|---|
| Single planks with cracks, worn edges, gaps | Smooth boxes, 512 textures with colour and bumps only | 2048 materials with roughness and depth; planks with real edges in the walls' model |
| Moss and ivy at every foot of a wall, stones | A few flowers and grass | Edge plants put down by rule, many copies in one draw (the town's grass already works so) |
| Barrels, crates, chest with wood grain | One colour a part, no textures | The same things made again with textures |
| Clear water, light patterns on the bottom, reflections | A moving picture of a light pattern | A real water surface: depth, refraction, reflection |
| Sun through leaves, soft brown shadows | Hard, nearly black shadows | Leaf shadows thrown by the sun (a moving mask), more sky light, contact shading |
| The HUD, the map and the buttons | The same | **Not changed** |

**Your second picture also changes things that are not art:** the floor has no sea round it, and the fog hides nothing. Both stay as they are now, unless you say so (Q313).

## 3. What the game already has, and what is missing

| Part | Town | Battle | Floors |
|---|---|---|---|
| Real materials (PBR), sun shadows | yes | yes | yes |
| Bright light and glow | yes | yes | **no** |
| Contact shading, sharp shadows, haze | yes | **no** | **no** |
| Reflections of the scene, real water, light shafts, skin, depth in textures | **nowhere** | **nowhere** | **nowhere** |

**Found on the way: the model textures lie uncompressed in the video memory.** One 2048 picture takes about 21 MB; compressed (BC7) about 5 MB. A floor look with nine such
pictures needs about 190 MB today and about 48 MB compressed. So compression comes before any bigger texture.

## 4. The steps

Each ends with before and after pictures and the time a frame takes. Windows only.

| | Step | What you see | Size |
|---|---|---|---|
| **R0** | **Room for bigger art:** compressed textures for models, made when the art is packed, not while playing | The same picture, about a quarter of the texture memory | Small |
| **R1** | **Light and camera:** the town's light for the two examples, a new sun, sky and colours, the battle camera closer and lower | The mood of your pictures on today's models | Small |
| **R2** | **Materials:** a tool that makes a surface with four maps from one picture; wood for F01, wet mud for the village; depth in the texture (parallax) | Planks with cracks; stones that stand out | Medium |
| **R3** | **Shapes of F01:** uneven planks, broken edges, ivy, moss, stones; barrel, crate, pot, chest with textures | No more boxes | Medium |
| **R4** | **Wet and water:** reflections of the scene, puddles, real water in pools and the sea | Fire in the mud, clear water | Large |
| **R5** | **The Thicketoad and the hero:** new toad model, roughness, skin shader, wet coat; finer hair, leather and metal on the hero | The two in your picture | Medium |
| **R6** | **Air:** light shafts, smoke lit by the fire, leaf shadows, a soft far background | The last of the mood | Medium |
| **You judge** | The corner of F01 and the Thicketoad's fight, beside your pictures | Yes, no, or what to change | |
| **R7** | **All the rest, by chapter:** the look and the place of one chapter, its monsters, its bosses; then the next | A finished chapter at a time | Very large, mostly art |

- **R7 waits for your word.** It is most of the work: 20 floor looks, 12 battle places, 25 boss and 78 monster models, and the town so that it fits.
- **The monsters go with their chapter.** The 77 common ones have 800 triangles and 512 textures, so beside real ground they would look like toys.

## 5. How it is made

- **Materials:** ComfyUI paints the surface, as the floor looks were; then roughness, depth and bumps are worked out from it. Where a free scanned surface (Poly Haven, CC0,
  used in the ruins already) is better, it is used: **real photos beat painted ones for wood, mud and stone** (Q314).
- **Models:** the way of the bosses: picture, TRELLIS.2, Direct3D-V3, light copy. New, realistic pictures of each monster come first and you see them before a model is made.
- **Bones and clips stay:** the new Thicketoad stands on today's skeleton, so its animations and effects fit.
- **Renderer:** each feature is a field in the data of a place (`battle.json`, `stage3d.json`), as the town's are. A place without it is drawn as today, so the game is never half broken.
- **Reflections** read the finished picture (screen-space), and fall back to the sky where the picture has nothing. No ray tracing.

## 6. Limits and risks

| Risk | What is done |
|---|---|
| **Slower** | The limit: 60 pictures a second at 1920 x 1080. Each step is measured, on the RTX 4070 and on the small AMD chip. Each new feature gets a row in Settings > Graphics |
| **Phones and the web** | They keep today's art and light: the new files are for Windows, quality High (Q312) |
| **Bigger download** | Rough guess: 10 to 20 MB for each floor look and place, several hundred MB for all; the game's media is 241 MB now. Measured after R2 |
| **Mixed looks** during R7 | Whole chapters at a time, and both looks kept until a chapter is finished |
| **The cute monsters** lose their charm | The shapes and faces stay, only the surfaces become real. The Thicketoad shows whether that works |
| **Hard to read** floors: more detail hides items and ways | Items, stairs and monsters keep their lights and signs; checked on F01 at every camera level |

## 7. Questions

| Question | Default | Yours | Answer |
|---|---|---|---|
| **Q311 Which style for the whole game?** On 2026-12-25 you chose "stylised, not realistic" (Q279); these pictures are realistic | Stylised stays | **Realistic surfaces and light, today's cute shapes,** as in your pictures. It replaces Q279, and the town follows | **Realistic** (2027-01-01) |
| **Q312 Which devices?** | All the same | **Windows at High only;** phones and the web keep today's art | As recommended |
| **Q313 The sea round the floor and the fog:** your picture has neither | Both stay | **Both stay:** the fog is part of the play, and the sea gets the new water | As recommended |
| **Q314 Free scanned surfaces from the internet (CC0)?** | Only painted ones | **Yes,** for wood, mud, stone, bark. Your yes is needed for the download | As recommended: yes |
| **Q315 Start?** | Nothing starts | **R0 to R6 for the two examples,** then you judge | As recommended: started 2027-01-01 |

## 8. As built (2027-01-01)

![Left: the target. Middle: the realistic look off. Right: on](realistic_art/battle_built.jpg)
![Left: the target. Middle: the realistic look off. Right: on](realistic_art/floor_built.jpg)

**Where it shows:** every floor with the look `wood`, and every fight in the place `village`. Of the monsters only the Thicketoad has a realistic model so far.
Anyone else in those places is as before, so they do not fit together yet (R7).

### 8.1 Settings

Settings > Graphics details: **Realistic look**, **Reflections**, **Light in the air** ([27](27_GRAPHICS_OPTIONS.md) §1). On at High and at Auto on a graphics card with at least
3.5 GB of its own memory; off on a card built into the processor, but it can be switched on by hand. Never on the web or a phone, whose package leaves the files out.

### 8.2 Speed, 1920 x 1080

| | RTX 4070 (Direct3D 11, no vsync) | AMD graphics in the processor (Vulkan) |
|---|---|---|
| The village fight, on | about 2.6 ms a picture, 630 MB of video memory | did not finish the run in 100 s |
| F01, on | about 2.0 to 3.7 ms, 679 MB | about 10 pictures a second |
| F01, off | about 0.6 ms, 285 MB | about 51 pictures a second |

Cards between these two were not measured.

### 8.3 The data

- **A row's `"real"`** (`battle.json` `stages3d`, `stage3d.json` `looks`): its fields go over the row's own when the look is on (`real_look.h`). A place made from that row has them too.
- **A floor's:** `"boards"` (planks, `floor_boards.h`), `"growth"` (ivy and stones at the walls, `wall_growth.h`), `"kit"` (the model of the small things), `"seaLook"`.
- **`"surfaces"`:** a material is `wet` or `water`. **`"airLight"`:** the leaves' shade, light shafts, the fires' glow. **`"lens"`:** how soft the far side is. **`"reflect"`**.
- **An actor's** (`actors3d.json`): `"real"` names the one that plays it with the look on; `"skin"`, `"wet"`; `"tall"`: how much taller than the fight says (the camera and its name follow).

### 8.4 The files and their tools

| Files | Size | Made by |
|---|---|---|
| `stage3d/looks/real/*.ktx`: boards, planks (the crates'), mud, stones (colour, bumps, roughness; BC7) | 71 MB | `tools/stage3d/pack_boards.py`, `pack_surfaces.py` from Poly Haven scans (CC0) |
| `stage3d/scenery/things_real.glb`: ivy, stones, chest, crate, barrel, ... | 8 MB | `tools/stage3d/make_real_things.py`, `tools/model3d/paint_props.py` |
| `battle3d/village_real/`: sky, far side, ground, ruins | 21 MB | `tools/battle3d/paint_real_places.py`, `make_real_places.py` |
| `actors3d/thicketoad_real.glb` | 4 MB | `tools/model3d/make_model.py`, `make_actors_3d.py` |

### 8.5 Not as in the target yet

- The hero has today's model; his cloth, leather and hair were made more real later (§9).
- Floors: people and some items are still flat pictures, and the evening light is less strong than in the target.
- The sea moves in patches of light that look large from high up.

### 8.6 The boards made again (2027-01-01)

The owner: "the wooden seems too plain, it seems should have more detail".

![Left: the target. Middle: the owner's picture of the first boards. Right: the new ones, at another place and camera](realistic_art/boards_built.jpg)

- **Why it was plain:** 13 boards shared one 2048 picture (about 157 pixels for each), all of one smooth kind; every board was as wide as the next, straight, and as clean.
- **The picture:** `boards_*.ktx`, 2048 x 4096: 16 boards of 256 pixels, cut from old wood with deep cracks, knots and nail holes (Poly Haven `rough_wood`, `brown_planks_08`,
  `brown_planks_09`), two of them with moss (`moss_wood`). The cracks are darker, the bumps 1.7 times as deep as scanned, the long edges dirty and worn.
- **The shapes** (`floor_boards.cpp`): boards of different widths, chips out of their edges, ragged ends, wider gaps, nails with rust round them; walls of shorter pieces, some far out.
- **Dirt:** soft dark and pale patches over the boards; darker and mossier by a pool and at a wall's foot (`"boards"` `"mossy"`: how many of the last boards are overgrown).
- **The water:** its net of light shows faintly in the shade too; the sun's patches on the sea are weaker.
- **Speed:** F01 on the RTX 4070 at 1920 x 1080: about 2.5 ms a picture, 579 MB of video memory with the close camera.

## 9. The volcano: the Dungeon Tower's first floor and its fight (2027-01-01)

The owner gave two more pictures: the floor with cracked, glowing rock and flowing lava, and the fight there. Built, and waiting for the owner's judgement.

![Left: the target. Middle: before. Right: now](realistic_art/volcano_floor_built.jpg)
![Left: the target. Middle: before. Right: now](realistic_art/volcano_battle_built.jpg)

**Where it shows:** every floor with the look `volcano`, and every fight in the place `lava` (also the fights of the story's lava floors, whose own floors are as before).
The hero's new materials show everywhere the realistic look is on.

### 9.1 What was asked and what was built

| Asked | Built |
|---|---|
| Fine lava rock, cracks with glowing magma | Two scans of dark rock broken into plates; the cracks glow and breathe, some have closed |
| Lava that melts, flows, lights in orange | Two layers that flow into each other, hotter veins, plates of crust; it lights the shore, the things and the hero beside it. The shore is broken rock |
| Crystals, smoke, hot air, sparks | Crystals with fire inside, boulders and slabs, small volcanoes, smoke and embers over the lava, the air shimmers over what glows |
| The small hero in blue | The same body and clothes: weave, creases, worn leather, dust on the boots, strands of hair |
| Light like Unreal's | HDR, contact shade, shadows in three areas, reflections, glow. The light thrown by the lava is worked out from the map, not traced (no real-time GI) |
| The same screen layout | Not touched |
| The fight: haze, film colours, lens, lived-in textures | A painted mountain with a lava fall, hewn rock spikes, red haze, soft far side, darker edges, the Mossling with real moss |

### 9.2 Speed

On the RTX 4070 (Direct3D 11, 1920 x 1080, no vsync): the floor about 1.3 ms a picture, the fight about 1.7 ms. Graphics built into the processor keep the plain look by themselves (§8.1).

### 9.3 The data

- **`"surfaces"`** has two more kinds: `embers` (values: how strong the glow is, the share of open cracks, 1 for a crystal) and `magma` (repeats a metre, speed, crust); `lava_common.sh`.
- **A floor's:** `"heatLight"` (`floor_heat.h`), `"floorAir"` (`floor_air.h`: an effect of `battle.particle`, over the `sea` or the `ground`, one tile of `every`), `"pieces"` (a thing of the
  plain kit becomes one of these), `"relief"` `"rock"` / `"sideRock"` (the ground's and the shore's pictures, `"jagged"`: metres the shore is broken), `"finish"` `"shimmer"`.

### 9.4 The files and their tools

| Files | Size | Made by |
|---|---|---|
| `stage3d/looks/real/` `embers_*`, `basalt_*`, `magma_r` | 34 MB | `tools/stage3d/make_lava_ground.py` from Poly Haven scans (CC0) |
| `stage3d/scenery/things_volcano.glb` | 11 MB | `tools/stage3d/make_volcano_things.py` |
| `battle3d/lava_real/`: sky, far side, ground, spikes | 23 MB | `tools/battle3d/paint_real_places.py`, `make_lava_place.py` |
| `actors3d/hero_battle_real.glb`, `hero_walk_real.glb` | 9 MB | `tools/model3d/make_real_hero.py` (run it again after the hero is made anew) |
| `actors3d/mon_mossling_real.glb` | 7 MB | `tools/model3d/refine_model.py`, `make_actors_3d.py mossling_real`, then `grow_strands.py` |

### 9.5 Not as in the target yet

- On the floor, monsters, people and items are still flat pictures.
- Of the volcano's monsters only the Mossling has a realistic model (and the Thicketoad, §8).
- The floor's fog stays (Q313), so the lava is dark farther away.
