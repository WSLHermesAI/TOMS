# 28. Making 3D Models with AI

中文：[zh_TW/28_AI_3D_MODELS.md](zh_TW/28_AI_3D_MODELS.md).

One picture becomes a 3D model on this PC, then a light copy that a phone can draw. Nothing is uploaded, and nothing goes
into the game until someone copies it there. The plan that uses the models is
[gameplay/39_TOWN_3D.md](../gameplay/39_TOWN_3D.md).

```
python tools/model3d/make_model.py picture.png --name house --kind building
```

| Step | Tool | Result in `Build/art_out/models/` | Time |
|---|---|---|---|
| 1. A picture | any painting tool, such as Z-Image in ComfyUI | your picture | seconds |
| 2. The full model | `tools/model3d/make_model.py` (TRELLIS.2 in ComfyUI) | `house.glb`: 60,000 triangles, 16 to 26 MB | 3 to 7 minutes |
| 3. The light copy | the same command, through `tools/model3d/lighten.py` (Blender) | `house_6000.glb`: 6,000 triangles, about 1.5 MB | about 10 s |

![The full models and the light copies](models_3d/full_and_light.jpg)

## 1. The picture

- **One object, all of it in the picture,** on a plain white background, with nothing cut off at the edges.
- **Seen from a corner and a little above** for a building, so two walls and the roof show. From the front for a monster,
  **with its arms away from its body**: parts that touch become one skin and cannot move apart (§7).
- **The back is invented.** Only the painted side is known, so look at the back of every model.
- **Paint no glow.** Neon signs and light strips come out as plain colour; they are added in the game as glowing pieces.
- **From a text:** paint a picture from the text first. It can be judged and repainted before any 3D is made.

## 2. The model files

Double-click `AIGamestyle/_pipeline/tools/DownloadModels/download_models.cmd`, give ComfyUI's models folder (on this PC
`D:\Work\AI\models`), choose **1 Download**, and pick these files. No sign-in is needed.

| File | Size | Needed for |
|---|---|---|
| `diffusion_models/trellis_2_int8_convrot.safetensors` | 5.3 GB | TRELLIS.2 |
| `vae/trellis_2_shape_vae_bf16.safetensors` | 1.1 GB | both |
| `vae/trellis_2_texture_vae_bf16.safetensors` | 0.9 GB | both |
| `clip_vision/dino_v3_L_naf_fp32.safetensors` | 1.2 GB | both |
| `background_removal/birefnet.safetensors` | 0.4 GB | both |
| `diffusion_models/pixal3d_int8_convrot.safetensors` | 5.6 GB | Pixal3D only |
| `geometry_estimation/moge_2_vitl_normal_fp16.safetensors` | 0.7 GB | Pixal3D only |

- **`geometry_estimation` is not in our `extra_model_paths.yaml`.** On this PC that file is therefore in ComfyUI's own folder
  (`AIGamestyle/_comfyui/ComfyUI/models/geometry_estimation/`), and the downloader calls it missing in `D:\Work\AI\models`.
  Don't download it again. On another PC, put it in ComfyUI's own folder too, or add the line
  `geometry_estimation: geometry_estimation` to that file.
- **Also needed:** ComfyUI with its TRELLIS.2 nodes (0.44.2 has them), a graphics card with 12 GB, and
  [Blender](https://www.blender.org/download/) (5.2 is used here).
- **Licence:** all seven are listed as MIT on their download pages.

## 3. The full model: `make_model.py`

| Option | Meaning |
|---|---|
| `--kind building` or `creature` | how the light copy is made (§4). Always needed |
| `--name` | the file's name |
| `--seed` | another number gives another try from the same picture |
| `--triangles`, `--texture` | the light copy's triangles and texture size (1024) |
| `--tool pixal` | Pixal3D in place of TRELLIS.2 |
| `--resolution` | the shape's detail (1024). At 1536 ComfyUI ran out of memory on the Thicketoad and stopped |

- It starts ComfyUI hidden when it is not running, and leaves it running.
- It follows ComfyUI's own workflow, *3d_pixal3d_trellis2_image_to_model*. The same workflow can be opened in ComfyUI's page
  to change more settings by hand.
- **Which tool:** TRELLIS.2 stands upright and makes a whole back. Pixal3D is faster and truer to the front of the picture,
  but its models lean and the Thicketoad's back was wrong
  ([39](../gameplay/39_TOWN_3D.md) §4.5 has the pictures).

## 4. The light copy: `lighten.py`

```
python tools/model3d/lighten.py Build/art_out/models/toad.glb --kind creature --triangles 3000
```

| | `building` | `creature` |
|---|---|---|
| What it does | drops the faces nobody outside can see, then merges triangles | puts one closed skin round the model and bakes its colour and small shapes into the textures |
| Good for | thin walls, signs, sharp edges | round bodies, moss, fur |
| Looks good down to | **6,000** triangles; 3,000 from far away; 1,500 falls apart | **3,000** triangles |
| Loses | nothing much at 6,000 | thin grass and stems |
| Can it bend with a skeleton | not meant to | the body yes; arms only if they do not touch the body in the picture (§7) |

- **Why a plain cut is not enough:** the AI also makes walls inside the model. They were 28,000 of the house's 60,000
  triangles. A plain cut left gaps in the house at 7,000.
- **The wrong kind breaks the model:** `creature` leaves holes in a house's thin walls, and `building` cannot merge the
  Thicketoad's thousands of loose bits of moss.
- **Bosses and special things keep many triangles** (the owner, 2026-12-23). Give the number yourself, such as
  `--kind creature --triangles 20000 --texture 2048`, or use the full model. Only one boss is on the screen at a time.
- **Thin cloth and faces:** `--detail 420` keeps thin cloth whole, `--detail 800` a skirt or a long coat; `--thin` is for cloth that is a single sheet and vanishes; and `--face` puts a repainted front view on a face
  ([29](29_3D_HERO.md) §2).
- **Smaller files:** most of a light copy is its textures. With `--texture 512` the house is 0.7 MB in place of 1.5 MB.

## 5. Look at it

```
Build\windows-release\bin\gltf_viewer.exe Build\art_out\models\house.glb Build\art_out\models\house_6000.glb
```

The viewer shows both side by side; *Add...* brings in more ([08_GLTF.md](08_GLTF.md) §4). Turn it round and check the back,
the underside of the roof, thin parts, and holes.

## 6. For the phone

- **Triangles:** 17 town places at 6,000 are about 102,000. The town's limit is 60,000 ([39](../gameplay/39_TOWN_3D.md) §4.5).
  Three places near the camera at 6,000 and fourteen farther away at 3,000 are 60,000.
- **Download:** the limit is 3 MB a level, so the pieces of a level must share textures or use smaller ones.
- **Not measured:** none of these models has been drawn on a phone yet.

## 7. The skeleton: UniRig

UniRig (MIT; `D:\Work\AI\UniRig`, outside the project) puts bones into a light copy in about a minute. Run it in its own folder,
then correct the arms from the TOMS folder:

```
.venv\Scripts\python.exe local\rig.py model.glb rigged.glb
python tools/model3d/arm_weights.py rigged.glb fixed.glb --arms bone_7,bone_26 --spine bone_3,bone_4,bone_5,bone_6
```

**The picture decides the skeleton** (the Thicketoad, 2026-12-23):

| Picture | Bones | Result |
|---|---|---|
| Hands resting on the belly | 14, no legs | the arms drag the belly along |
| Arms away from the body | 53, with fingers and legs | the arms move alone; it can punch and step |

- **Why the arms need correcting:** UniRig let the shoulder bones pull the collar and the back too, so a raised arm opened the
  back. `arm_weights.py` gives that share to the spine. The bone names and sizes above are the Thicketoad's; another monster
  has its own.
- **Still visible:** in extreme poses a bit of the collar follows an arm, and the blue pendants stretch.
- **Not solved:** puffing the belly hardly shows.
- **To repaint a picture:** the old painting was changed with Qwen Image in ComfyUI ("arms away from the body"), and kept its
  face and colours.

![The Thicketoad with its arms apart, bent by its skeleton](models_3d/skeleton_arms_apart.jpg)

The first try, with the hands on the belly: [skeleton_bend_test.jpg](models_3d/skeleton_bend_test.jpg).

### 7.1 SkinTokens, on trial (2026-12-26)

![Vorkath in a fight: UniRig above, SkinTokens below](models_3d/vorkath_skeleton_before_after.jpg)

SkinTokens (the Rust version, `github.com/chris-straka/skintokens`) does the same job in 7 to 18 seconds with about 5 GB of graphics
memory. It runs in WSL2 Ubuntu 22.04, installed in `~/skintokens-try` (11 GB). The program is GPL-3: use it only as a separate tool,
and never link its code into the game. **Only Vorkath uses it in the game.**

- **Better than UniRig** on 5 of the 6 models compared with the game's own: 37 to 44% less badly stretched skin (Vorkath 3.12 -> 1.74%). The forest wolf
  is a little worse (1.52 -> 1.92%). The numbers are in [DAILY_2026-12-26.md](../project/progress_report/DAILY_2026-12-26.md).
- **The crystal spider fails:** it gets too few bones for `person_blender.py`, with seeds 0 to 3. Winged monsters were not tried.

**To rig a model with it:**

1. In Ubuntu: `skintokens rig light.glb rigged.glb --class humanoid --seed 0`. The class is `humanoid`, `quadruped` or `custom`.
2. Keep the old file, then save the result as `Build/art_out/models/boss_<name>_rigged.glb`.
3. `python tools/model3d/make_actors_3d.py <name>` as before. Keep the `head` setting: without it the average is a little better, the worst pose worse.
4. Set `"scale"` in `actors3d.json` again: the number it prints times 0.88. A new skeleton has its hips at another height.

Vorkath's UniRig files are kept in `Build/art_out/models/unirig_kept/`, on the owner's PC only.

## 8. Not done yet

- **Switching to the lighter copy** when a building is far from the camera.
- **One shared texture** for the pieces of a town level.

## 9. Motions from text: Kimodo, a trial (2026-12-30)

NVIDIA's Kimodo makes a human motion from a sentence. `kimodo.cpp` (localai-org, Apache-2.0) runs it without Python or CUDA. Two of its motions are the
hero's sword attack and hit since the same day ([29](29_3D_HERO.md) §3c); the owner: "new one is better".

- **Where:** `D:\Work\AI\kimodo.cpp`, 9.1 GB with the models; `build_windows.cmd` there builds it. Changed for Windows: `src/ggml_weights.cpp` (`setenv`),
  `CMakeLists.txt` (the library is static). Set `GGML_VK_DISABLE_COOPMAT`, `GGML_VK_DISABLE_COOPMAT2` and `GGML_VK_DISABLE_F16` to 1: the program does so itself on Linux only.
- **Cost on the RTX 4070:** 10 to 15 seconds for 2 to 4 seconds of motion, about 2 GB of graphics memory for one and up to 3.9 GB after 16 in a row (`KIMODO_TEXT_LAYER_CHUNK=8`).
- **Licence:** only the SOMA models (NVIDIA Open Model License, commercial use allowed); never the SMPL-X ones (research only). The text model is under Meta's Llama 3 terms.
- **The trial:** a walk, a sword swing (two sentences) and being hit, four tries each, moved from its 30-joint skeleton to the hero's in Blender.
- **Left to do for real use:** cut and time each clip to the game's hit moments, begin and end in the game's stance, close the walk's loop, take out the way he moves.
  It knows nothing of the weapon: only the hand moves it, and a try can swing with the wrong arm. Bow, staff, people and monsters were not tried.

## 10. Sharper models: Direct3D-V3 1.1, in use (2026-12-31)

Direct3D-V3 1.1 (DreamTechAI, MIT; its picture reader is Meta's DINOv3, under Meta's own licence) does not make a model from nothing. It takes
the TRELLIS.2 model and the same front picture, and makes the shape and the colours again, finer. Tried on the hero
and Cragmaul on 2026-12-30; the owner chose it, and the hero, Leo at 22 and all 25 bosses were made again with it. The low-poly monsters and the town's people were not.

`python tools/model3d/refine_model.py <names>`, then `metal_parts.py` and `make_actors_3d.py`. The new model stands exactly where the old one did, on the same
skeleton, so the clips and settings stay. What it replaced is in `Build/art_out/models/before_refine/`.

- **Where it is:** a ComfyUI of its own, `D:\Work\AI\ComfyUI-d3d` (0.50.0, port 8190); the working one is 0.50.0 too since 2026-12-31, but without the colour step. The models are in
  `D:\Work\AI\models`. The colour step is not in ComfyUI yet: pull request #18720 (still a draft) is applied to that copy only.
- **What it costs on the RTX 4070:** 161 to 172 s for the hero and 431 s for Cragmaul, after TRELLIS.2's 66 to 77 s. The card was at 11 to 11.9 GB of
  12 (other programs included), so close other programs that use the card.
- **Better:** the hero's face is real shape (TRELLIS.2 leaves it nearly blank, so §4's `--face` paints one on); cloth folds, buckle, emblem,
  hem; Cragmaul's fur, brow, teeth, crystal and chains.
- **It follows the picture closely.** The first hero frowned because `a_2.png` does; the friendly face had to be put into the picture first. Light
  painted into the picture stays too: Cragmaul's back came out bright blue from the picture's blue rim light. Use evenly lit pictures.
- **Sides and back:** it gets pictures of the old model from the back, left and right, with their colours matched to the painted front. For seven bosses
  (`BY_HISTOGRAM` in the script) that put wrong colours on the back, such as yellow on the slime king's white fur; they use a gentler matching (histogram, half strength).
- **The skin must be closed, finely.** Straight from the model it has gaps, and `lighten.py --detail 700` then loses the body. ComfyUI's
  "Remesh" step (`solid`) closes it, but at its template's 384 the face is gone: use 1024.
- **The light copy:** 30,000 triangles straight from the fine shape, with its detail baked into a normal map, looked better than `lighten.py`.
- **Size in the game:** 30,000 triangles for the hero and Leo, 20,000 for a boss (it was 14,000). The 27 files are 86.0 MB together, they were 83.1 MB.
- **A new model needs its metal baked again.** 18 bosses first got the metal map of the old layout: grey metal patches on Thornveil's face, torn metal on armour, a bronze
  bell warden (the owner saw it, 2026-12-31). `make_metal.py` now bakes again by itself when the light copy is newer than the bake. To check a face, look at its metal map alone.
- **Colours that moved:** the hive bear's hat (orange to yellow), Astrowl's wings (bluer), Vorkath's face (whiter).
