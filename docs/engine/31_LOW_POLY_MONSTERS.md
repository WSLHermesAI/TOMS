# 31. The common monsters in 3D with 800 triangles (2026-12-24, all of them 2026-12-25)

中文：[zh_TW/31_LOW_POLY_MONSTERS.md](zh_TW/31_LOW_POLY_MONSTERS.md).

The owner, 2026-12-24: "please pick 3 monster from 2d to 3d and make those 3 monsters very low poly, then show me step by step how you make it and explain how much
performance had spent, the before after comparison pictures".

**Capling, Mittenpip and Bonekit now fight in 3D, on Windows.** Each model has 800 triangles; a boss has 14,000. The game rounds them when they load. On the map they are still 2D.

![2D, not improved, improved](models_3d/low_poly_before_after.jpg)

The close-ups in this document show the monsters 2.2 times larger than in the game. At normal size the difference is smaller.

## 1. How one is made

![The steps](models_3d/low_poly_steps.jpg)

| | Step | Command (`python tools/model3d/...`) | Time for one |
|---|---|---|---|
| 1 | Repaint the 2D art: standing, arms out, hands empty | `paint_bosses.py capling` | 12 s a picture |
| 2 | Turn the picture into a full model: 60,000 triangles, 19–28 MB | `make_low_poly.py capling` | 106–133 s |
| 3 | Cut it to 800 triangles | (same command) | 5–10 s, with step 4 |
| 4 | Bake the lost detail into two pictures of 512 pixels: colour, and small bumps | (same command) | |
| 5 | Give it a skeleton | (same command) | 43–93 s |
| 6 | Fit the shared skeleton, so it plays the bosses' animations | `make_actors_3d.py capling` | seconds |
| 7 | Two entries in `assets/data/actors3d.json`: the figure in `actors`, the monster in `monsters` | by hand | |

About 4 minutes a monster, nearly all of it on the graphics card. No new animation and no new code in the game.

**What the game does when it loads the model** (`"smooth": 2, "rim": 0.6, "soft": 0.7`, [30](30_LOW_POLY_LOOK.md) §8): each triangle becomes 16 on a curve (800 → 12,800), a light
edge and softer shadows are drawn, and Smooth edges removes the jagged pixels.

## 2. What it costs

An NVIDIA RTX 4070, Capling's fight, 16 averages of 120 frames for each row.

| | Triangles drawn (whole fight) | Time for one frame at 8K | Difference |
|---|---|---|---|
| 2D monster | 109,541 | 2.74 ms | |
| 3D, 800 triangles | 111,137 | 2.75 ms | +0.01 ms |
| + rounded once (3,200) | 115,937 | 2.77 ms | +0.01 ms |
| + rounded twice (12,800) | 135,137 | 2.78 ms | +0.01 ms |
| + light edge and softer light | 135,137 | 2.78 ms | nothing measurable |
| + Smooth edges 4x (the whole picture, not only the monster) | 135,139 | 3.99 ms | **+1.21 ms** |

- **At 1920×1080 all of them take the same 0.77 ms.** The card waits for the processor there, so the rows were measured at 7680×4320, with 16 times the pixels. By the number of pixels,
  Smooth edges should cost about 0.08 ms at 1920×1080; that is an estimate.
- **Differences of 0.01 ms are about as small as the measurement's own noise** (0.01–0.02 ms). As a check, a boss rounded from 14,000 to 224,000 triangles added 0.12 ms.
- **Once, when it loads:** 1.7 ms without rounding, 2.0 ms rounded once, 3.0–3.3 ms rounded twice.
- **File:** 0.18, 0.22 and 0.24 MB. A boss is 1.6 to 3.9 MB. The rounding adds nothing to the download.
- **Not measured:** any phone, and the web version. A phone is far slower than this card.

## 3. How low can it go?

![300 and 800 triangles](models_3d/low_poly_300_800.jpg)

- **300 works for simple round bodies:** Capling and Mittenpip rounded from 300 look smoother than 800 without rounding.
- **300 breaks Bonekit:** the legs grow together, and the ears and helmet tear. Thin parts need triangles.
- **800 is the number in use,** because it was safe for all three.

## 4. Not good yet

- **Repaired 2026-12-24: the colours.** Step 2 changes the hues: Capling's gold came out red-orange, Mittenpip's blue came out green-blue. `match_colours.py`
  lays the model over its painting, compares the main colours and moves the model's to the painting's. `make_actors_3d.py` runs it by itself.
  In the fight the evening light still makes them a little darker than on paper.

![The painting, the model before, the model now](models_3d/low_poly_colours.jpg)

- **Lost on purpose:** Capling's leaf, Bonekit's tail and the snow on Mittenpip. Thin or loose parts come out badly at this size.
- **All three move like the bosses.**
- **Repaired 2026-12-24: Bonekit's crooked mouth.** Its chin hangs lower than its shoulders, so step 6 tied it to an arm, which pulled it down. `chin` in
  `make_actors_3d.py` now keeps the chin and the collar with the head.
- **Rounding cannot add shape:** fingers and toes stay simple.

## 5. All of them (2026-12-25)

The owner, 2026-12-24: "make all monsters to 3D, make it's low poly and put those monsters in game". **All 117 monsters of the game now fight in 3D:** 79 common ones with 77 low-poly
models (the Loot Runner and the Treasure Imp wear the Sprout Imp's), and the Thicketoad and 37 bosses with the high-poly models of [29](29_3D_HERO.md). On the map they are still 2D.

![The 77 models](models_3d/low_poly_all.jpg)

**What it took:** 160 to 360 KB a model, 18.2 MB in all before the web's packing ([32](32_SMALLER_DOWNLOADS.md) §6). About 4 minutes of the graphics card each, as in §1.

**What is new against §1:**

- **`monster_designs.py`: the words for each picture.** 65 monsters had only a 32-pixel sprite, so Capling's painting gives the style and the words say who stands there instead, in the
  sprite's shape and colours. Nine were painted from their own concept art. Everybody stands on two legs with two arms, because they all play the bosses' animations.
- **`paint_face.py`: the face from the painting.** Step 2 loses thin lines, so the painting is laid over the model's head and what looks to the front takes its colours. `match_colours.py` runs it.
- **`list_monsters.py`: step 7 by itself.** It writes both lines of `actors3d.json`, each figure as tall as its 2D picture was. `--check` says which monsters are still 2D.

**When one comes out wrong:**

| What you see | What to do |
|---|---|
| The card runs out of memory (fur, moss) | `make_low_poly.py yeti --spare` |
| Black or much too dark colours, or a skeleton with only wings | move its `mon_<name>*` files out of `Build/art_out/models`, then `make_low_poly.py <name> --seed 43` |
| A belt, a chin or a trunk follows the arms | `body` or `chin` for it in `make_actors_3d.py` `MONSTERS` |
| Spikes from a veil or long hair | change its words in `monster_designs.py` (short hair, no veil) and paint it again |

**Not good yet:** all of them move alike; the backs are plainer than the fronts, because the picture shows only the front.
