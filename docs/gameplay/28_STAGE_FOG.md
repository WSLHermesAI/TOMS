# 28. The floor in fog: explore as you walk (2026-11-30)

The owner, 2026-11-30: "make stage view full of fog, and only a certain distance (adjustable) player can see … I would
like to make player to explore the stage". Built the same day on the Windows desktop (the web and Android are not tried:
they are built only when the owner asks).

## 1. The owner's answers

| Question | Answer (the owner, 2026-11-30) |
|---|---|
| Remember the tiles once seen (fog of war)? | **Remembered**: walls and ground stay, greyed and darker; their monsters, people and things are not shown |
| Do walls block the sight? | **No**: a plain circle round the hero, "so player might [walk] into some fight immediately, surprisingly" |
| Which floors? | **All floors** |
| How far? | **4 tiles clear, gone by 6**, adjustable in the game's debug settings (F1 > Fog). Items that see further: later |
| The camera (Settings > View size) | **Kept** as it is: at a larger view size the fog fills the screen's edges |
| The fog's edge | **Smooth**, with a cheap way to turn to if it is too slow |

## 2. What the player sees

```
        never seen: the fog's colour (dark, blue-grey)
     ┌───────────────────────────────────────────┐
     │      seen before: greyed, 45 % bright      │
     │      no monster, person, item shown        │
     │            ┌──── gone by 6 ────┐           │
     │            │   ┌─ clear 4 ─┐   │           │
     │            │   │   hero    │   │  fading   │
     │            │   └───────────┘   │           │
     │            └───────────────────┘           │
     └───────────────────────────────────────────┘
```

- **In sight** (to `clearRadius` tiles from the hero): as before. From there to `fadeRadius` it fades out smoothly.
- **Seen before**: a tile once in the clear stays seen for the run (saved). Its walls and ground show greyed and darker
  (`seenBright`); doors and the stairs' signs stay there too. Monsters, people, items and events show only while in sight,
  so a monster can stand on a corridor the hero walked an hour ago.
- **Never seen**: the fog's colour. Past the map's edge too (the screen's clear colour is the fog's).
- **Hidden with it:** a monster's shadow disc and a boss's or roamer's name plate show only while it is in sight
  (a plate from half sight). **Not hidden:** the badge at the screen's edge that points to a stair just opened (it is a
  hint the game gives on purpose).
- The clear point eases after the hero (he steps a tile at a time) as the camera does; on a new floor it is on him at once.
- A new run (a new game, a rebirth) puts every floor back in the fog.

## 3. `data/stage3d.json` "fog"

| Key | What | Default |
|---|---|---|
| `on` | the fog on every floor | `true` |
| `clearRadius` | tiles clear round the hero; the tiles within it become seen | 4 |
| `fadeRadius` | tiles: gone into the fog by there | 6 |
| `color` | the fog's colour (linear, after tone mapping); a look's own `"fogColor"` in its `looks` row replaces it | `[0.02, 0.022, 0.032]` |
| `seenBright` | how bright a tile seen before stays (0..1) | 0.45 |
| `mode` | `smooth` (a soft edge) or `cheap` (one value a tile: a stepped edge, the seen map not blended) | `smooth` |

**F1 > Fog** (the debug window, `debug.json` `f1DebugWindow`) changes them while the game runs, not saved: on, clear,
faded out by, seen tiles' brightness, the edge, the colour; **Reveal this floor**, **Forget this floor**, and **Back to
stage3d.json**.

## 4. How it works

- **The shader** (`src/engine/shaders/fs_mesh.sc`): every 3D draw of the floor (walls, ground, stairs, the sprites
  standing in it) works out its sight from its distance to the clear point (x, z) and reads the **seen map**, a small
  texture of one byte a tile (and a border of never-seen tiles round it, so the map's edge fades into the fog). A pixel
  deep in the fog is not lit at all (the fog's colour, or nothing for a sprite): the fog makes the floor cheaper, not dearer.
- **What fades how** (`IRenderer::f_SetWorldFog`, a world group's `m_iFog`): 0 like the floor (greyed once seen: a door,
  the ground's marks, a stair's sign), 1 only in sight (a monster, a person, an item, an event, the hero).
  `Game::f_Walk3DBeginObject` gives each map object its kind.
- **The renderer** (`GltfRenderer::Frame` fog fields, `f_SetFogSeen`; uniforms `u_fog`, `u_fogColor`, `u_fogMap`,
  `u_fogKind`, sampler `s_fogSeen` on stage 10): off unless the frame has it, so the 3D battle and the title are as before.
- **The game** (`game_walk3d.cpp`): `f_Walk3DFog` each frame the floor is drawn marks the tiles in the clear as seen,
  eases the clear point and gives the host the fog (`BattleStage::Camera::m_oFog`); `f_FogSight` answers "in sight?" for
  the shadow discs and the name plates. The seen tiles: `fog_seen.h` (pure functions, `unit.fog_seen_test`).
- **The save** (`RunSaveData::m_mapFogSeen`, `"fogSeen"`): per floor `"<w>x<h>:<hex>"`, a bit a tile (a 19 × 16 floor:
  82 characters). An older save has none: its floors start in the fog. A floor whose map changed size starts again.

## 5. Tests

- `unit.fog_seen_test`: the marking round the hero, the save's text and back (and broken text refused), the fade.
- `scenario.walk_fog`: F05 at view size 2, the hero walks five steps down; the floor is drawn in 3D and 70–90 of its
  tiles are seen (78 today). Its picture shows the three states.

## 6. Later

- Items or skills that see further (the owner: "some item might increase the length but do it later"): they change
  `clearRadius` / `fadeRadius` while worn.
- The web and Android builds: built and looked at when the owner asks for them.
