# 30. Making the low-poly models look great (2026-12-24)

中文：[zh_TW/30_LOW_POLY_LOOK.md](zh_TW/30_LOW_POLY_LOOK.md).

**Steps L1 and L2 are built, on Windows (2026-12-24); the results are in §8.** L3 to L6 wait for the owner's word after seeing the pictures. The owner's answers are in §7.

The owner, 2026-12-24: "I am planning to make this game run on web, so the download size will be a big concern, so some models is small and don't have enough
vertices to make it looks better", and "make a plan for how to make low poly looks great, it should be some setting in the game for different platform too".

## 1. In short

- **Do the free things first.** Several improvements need no download at all: turn the models' surface detail on for phones, smooth jagged edges, add a light edge around the fighters.
- **Round the corners when the model loads.** The file stays small; the device makes the extra triangles.
- **Then make the files smaller,** and spend part of what is saved on real triangles where the camera comes close.
- **Each device gets its own level by itself,** and the player can change it in Settings > Graphics.

## 2. What makes a model look low-poly today

| Cause | Today | Fix |
|---|---|---|
| **Corners on the outline** (heads, arms, horns) | 3,000 triangles for the Thicketoad, 14,000 for the battle hero and each boss, 4,000–6,000 for town people | Round them at load (§3 C); more real triangles (D) |
| **Flat surfaces on phones** | Every model has a normal map (small bumps drawn by light), and the phone downloads it. But the phone's default, Lighting: Simple, does not use it | Use it for the fighters on phones too (A) |
| **Jagged edges** | The game draws its 3D with no edge smoothing; a lower 3D resolution makes that worse | Edge smoothing (A) |
| **The fighter sinks into the background** | The same light on both, nothing separates them | A light edge and softer light (B) |

## 3. The ways, compared

| | Way | What the player sees | Download | Cost on the device |
|---|---|---|---|---|
| **A** | **Use what is there:** normal maps for the fighters on phones; edge smoothing (2 or 4 samples a pixel) | Skin, cloth and scales get depth; clean edges | None | Small; to be measured on a phone |
| **B** | **A painted look:** a light edge around the fighter, softer steps from light to shadow | The model looks drawn, closer to the 2D art. A style hides few triangles better than anything else | None | Very small |
| **C** | **Smoothing at load:** each triangle becomes four, and the new points are moved onto a curve | Round heads and arms. No new detail: no new fingers or folds | None | 4 times the triangles to draw, some memory, a short time at load |
| **D** | **More real triangles** for models the camera comes close to, made again from the 60,000-triangle original ([28](28_AI_3D_MODELS.md) §4) | Real shape: fingers, horns, folds | More, paid for by E | As many triangles as we choose |
| **E** | **Smaller files:** pack the mesh; smaller pictures on the web | Nothing, if done well | Less | A short time to unpack |
| **F** | **Fewer triangles far away:** half and a quarter, made at load | Nothing; the game runs faster | None | Less drawing |

- **Why not a GPU tessellation or geometry shader:** WebGPU has neither, so it could not work in the web version. C gives the same rounding, once, when the model loads.
- **Why not a compute shader:** WebGPU has them, but the result is the same every time, so making it once on the processor is simpler. Taking triangles away also works
  badly in parallel.

### What the files hold today (desktop, 76.4 MB together)

| Part | Size | Share |
|---|---|---|
| Pictures | 51.0 MB | 67 % |
| Mesh | 23.0 MB | 30 % |
| Animation | 0.8 MB | 1 % |

A point takes about 52 bytes today and fits in 24 by storing smaller numbers. Packing it as well should make the mesh 3 to 4 times smaller; that is an estimate, to be measured in step L3.
The web already makes the pictures smaller (512 pixels, 1024 for the hero and the Thicketoad).

## 4. The levels for each platform

Two new rows in Settings > Graphics, beside the six there ([27](27_GRAPHICS_OPTIONS.md)). Each row has Auto, which is the device's own default.

| Setting | Choices | Desktop | Web on a PC | Phone (app or web) |
|---|---|---|---|---|
| **Model detail** (new) | High, Medium, Low | High | Medium | Medium |
| **Smooth edges** (new) | 4x, 2x, Off | 4x | 2x | 2x |
| Lighting (there today) | Full, Simple | Full | Full | Simple, but the fighters keep their normal map |

What Model detail means:

| | Models under 6,000 triangles, close up | Hero and bosses in a fight | Far away (town people, floors) |
|---|---|---|---|
| **High** | Smoothed (Thicketoad: 3,000 → 12,000) | Smoothed (14,000 → 56,000) | As in the file |
| **Medium** | Smoothed | As in the file | Half |
| **Low** | As in the file | Half | A quarter |

- **The download is the same at every level.** Only the web's pictures stay smaller, as today.
- **The painted look (B) is the same on every device,** so the game looks like one game. It is not a setting.
- **These are starting values.** No phone has been measured yet; step L5 sets them.

## 5. How it is built

- **`cMeshRefine`:** makes the smoothed, half and quarter versions of a mesh at load. It works on the model in its rest pose and gives each new point its place, texture
  position and bone weights, so all animations keep working. Points shared across a texture seam get one common direction, or the surface would crack there. A class of its
  own, tested without the game.
- **The library for fewer triangles** is meshoptimizer (free, MIT licence). It is already downloaded with our graphics library.
- **Loading:** the work is done in the background, one model at a time. A model shows as it is in the file until its better version is ready.
- **The light edge and softer light** are a small change in the model shader (`fs_mesh.sc`), only for fighters; its strength is data in `actors3d.json`.
- **Settings:** two more options in `graphics_options.h`, saved with the others, on both Settings pages, in 6 languages.
- **Packed files:** the web build's `tools/web/pack_glb.py` packs the mesh; the desktop files stay as they are and remain the source.

**Risks:**

- **Rounding makes sharp things soft** (swords, armour, stone golems). Each model can switch it off, and hard edges in the model stay hard.
- **Smoothing 14,000 triangles may add little** that the eye can see. The pictures of step L2 decide whether High does it for bosses.
- **Edge smoothing on a phone** can cost more than expected, because the 3D is drawn into its own picture there.

## 6. Steps

Each step ends with before and after pictures, on the desktop and with the phone's settings (`--phone`).

| | Step | You can see | Download |
|---|---|---|---|
| **L1** | A: normal maps for fighters on phones, edge smoothing, its setting | The hero, the Thicketoad and one boss, before and after | Same |
| **L2** | C on the Thicketoad and the bow hero; B on the same two | Four pictures side by side: today, smoothed, painted look, both | Same |
| **L3** | E: packed meshes for the web, measured | The size before and after | Smaller |
| **L4** | F, and the Model detail setting for all models | The setting in the game | Same |
| **L5** | You try it on your phone; the defaults are set from that | Pictures a second at each level | Same |
| **L6** | D: more real triangles for the models that still need it, inside the size saved in L3 | The Thicketoad with 6,000–8,000 triangles first | Not above today's |

L1 and L2 are small and show whether the rest is worth it. The web version is built and tested only when you ask for it.

## 7. The owner's answers (2026-12-24: "Q265 to 269 all yours and windows only")

| Question | Default | Yours | Answer |
|---|---|---|---|
| **Q267 Which look?** | Today's light, more detail | **Painted look** (B), tried on two models first | **Yours** |
| **Q268 Which parts first?** | Nothing is built | **L1 and L2**, then you look at the pictures | **Yours**, built (§8) |
| **Q269 May Auto lower the graphics by itself when the game runs slowly?** | No, Auto only looks at the kind of device | Yes: under 30 pictures a second for 5 seconds, one level down, with a short message | **Yours**, to be built with L4 (it needs the Model detail setting) |

## 8. What L1 and L2 gave (Windows)

| Part | Result | Now in the game |
|---|---|---|
| **Smooth edges** | Clear gain everywhere: fighters, walls, plants | Settings > Graphics > Smooth edges: desktop 4x, phone 2x |
| **Normal maps with Lighting: Simple** | Clear gain: the Thicketoad's skin gets its bumps back | All 3D fighters |
| **Painted look** | Lifts the outline off the background, softer shadows | All 3D fighters (the owner, 2026-12-24); set once at `hero` and once at `boss` in `actors3d.json`. The town's people do not have it |
| **Smoothing** on 3,000 triangles (Thicketoad) | Small but visible: rounder eyes, fingers and toes. About 2 ms more, once, when it loads | The Thicketoad |
| **Smoothing** on 14,000 triangles (hero) | **Nothing the eye can see**, for about 8 ms more at load and 4 times the triangles | Off |

- **What this changes in the plan:** in §4, High should not smooth the hero and the bosses. Smoothing is for models under about 6,000 triangles.
- **What smoothing cannot do:** the Thicketoad's fingers and belly are still simple shapes. Only more real triangles (D, step L6) change that.
- **Cost of Smooth edges 4x:** 1.21 ms a frame at 8K on an RTX 4070, so about 0.08 ms at 1920×1080 (an estimate; [31](31_LOW_POLY_MONSTERS.md) §2). Not measured on a phone yet (step L5).
- **On a model with 800 triangles the improvement is much easier to see** ([31](31_LOW_POLY_MONSTERS.md)).
- **On the web, 2x does nothing yet:** WebGPU has only 1 or 4 samples a pixel, and our graphics library turns 2 into 1. So a phone's default gives no smoothing there. 4x works (tried in Chrome). Step L5 decides whether phones on the web get 4x.
- **Code:** `gltf/mesh_refine.*` (`cMeshRefine`, test `unit.mesh_refine_test`), `u_rim` and the softer light in `fs_mesh.sc`, `sFrame::m_iEdgeSamples` in `gltf_renderer.h`.
- **Data:** `"smooth"` (0 to 2), `"rim"` and `"soft"` for each figure in `actors3d.json` ([29](29_3D_HERO.md) §4.1).
