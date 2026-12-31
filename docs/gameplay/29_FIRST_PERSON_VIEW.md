# 29. The first-person view (2026-11-30)

The owner, 2026-11-30: a 3D view at the hero's eyes, like the first 3D first-person corridor games ("a 3D view like what
picture show"), with "four direction arrow press to go", as a new view mode chosen in the game's debug window. Built the
same day on the Windows desktop (the web and Android are not tried). Our own floors, looks and sprites: only the way of
looking is new.

## 1. What the player does

| Input | From above (as before) | First person |
|---|---|---|
| Up (↑, W, the screen's ↑ arrow) | a tile north | a tile **forward** |
| Down (↓, S, ↓) | a tile south | a tile **back** (still facing the same way) |
| Left (←, A, ←) | a tile west | a tile **aside to his left** (still facing the same way) |
| Right (→, D, →) | a tile east | a tile **aside to his right** |
| Turn (Q / E, the screen's ↶ ↷ buttons) | (nothing) | a **quarter turn** left / right (no step) |
| A click on the floor | walk there | walk there; the camera keeps its way (it may step aside or back) |

- Held, an arrow repeats as before. **A screen arrow too** (the owner, 2026-12-05: on a phone, "pressed to move not every
  click"): a step at the press, then again every 110 ms after 220 ms, as a held key, until the finger lets go
  (`Game::f_FpPadHeldDir`, added to the held keys by the host). The turns stay one quarter a press. `scenario.walk_pad_hold`.
- **Only the player turns the camera** (the owner, 2026-11-30: "while player is moving please do not rotate the camera,
  only let player rotate the camera"), with **Q / E** or the two turn buttons. Every step (forward, back, aside, a
  click-to-move walk) keeps it facing the same way. Left / right were turns at first; the owner, the same day: "add 2
  more buttons to do rotation angle, and left and right button should be to move left and right not rotation".
- **The hero himself turns the way he steps** (the owner, 2026-12-31), also toward a wall or a monster that stops him: stepping back he faces the
  camera, stepping aside he is seen from the side. The camera stays as it is. Turning the camera turns him with it (`sHeroFaces`,
  `sWalkState::m_v2HeroFace`). The view from above does the same.
- The camera eases after a step and a turn (it does not jump).
- **Six buttons** stand at the screen's bottom right in first person only: the four steps in a cross (↑ forward, ↓ back,
  ← → aside) and the two turns in its top corners, beside ↑ (their plates a little bluer, their arrows curling). A press
  is one move; the one just pressed lights up gold a moment.
- **The numpad** (the owner, 2026-12-02: "make 1-9 key[s on the] right [of] the keyboard … apply to the UI"): its keys sit
  as the buttons do. **8 / 2** forward / back, **4 / 6** aside, **7 / 9** turn left / right; each lights its button.
  8 2 4 6 go the arrows' way, so they repeat when held (and move north / south / west / east from above); 1, 3 and 5 have
  no button and do nothing. They are `Key::Kp1`..`Kp9` (the top row's digits stay `Num1`..`Num9`, the store's); in a
  scenario `"kp1"`..`"kp9"` (`scenario.walk_numpad`).
- **Every walking key comes from `assets/data/keymap.json`** (the owner, 2026-12-02: "not hard code key to game UI button,
  make a key map file"), section `"walk"`: each action (`forward`, `back`, `left`, `right`, `turnLeft`, `turnRight`;
  `toms::walk_action`) with its key names, today `up w kp8`, `down s kp2`, `left a kp4`, `right d kp6`, `q kp7`, `e kp9`.
  Each screen button belongs to an action (`toms::sFpPadButton::m_pszAction`); a key of that action lights it
  (`Game::f_FpPadAction`). `cControls` holds them; the key names are one table,
  `f_KeyFromName` (game_session.cpp), shared with the scenarios' `"keys"`; a name it does not know is said in the log
  (`[keymap] walk forward: no key named ...`). Since 2026-12-27 it also holds the battle's and
  the menus' keys and the gamepad's buttons, and the player changes them in Settings > Controls ([46](46_CONTROLS.md)).
- Walking into a monster starts its fight, an item is picked up, a door opens with its key: all as before.
  `f_MovePlayer` is the same; only the way an arrow is read changes (`Game::f_MoveByArrow`).

## 2. Switching

Two ways, both test switches. **Saved with its Save button** (the owner, 2026-11-30: "it should be saved and add a set
all to default button", then "add a save button in gameplay setting, while click save button save the settings"): what
the Debug: gameplay window (or F1) changes works at once; **Save** writes the view, the first-person camera and the fog
to `settings.json` `"gameplayDebug"` (and the text size to `"uiFontScale"`), and they come back when the game starts.
Until then the window says "(not saved)"; closing it without Save keeps the changes for this run only. **Set all to
default** goes back to `stage3d.json`'s, from above and text x1.5 (saved by Save too). `stage3d.json` is the default file and `"gameplayDebug"` the
player's own: **Save keeps only the values that differ from `stage3d.json`** (the owner, 2026-12-05: "a default setting
file, and if [the] player change[s] it, create a player current setting, not hard code in the game"), so a later
`stage3d.json` change reaches the player for every value they never changed; all at the defaults, it is empty. A camera
place other than the default one is saved with only its values that differ from that place's. The camera's numbers come
from `stage3d.json` only (`toms::cGameplayDebug::f_CameraOfPlace`; a missing one is logged). **Font size** (x0.75–x4; the owner: "the font
is hard to see on mobile") sizes the ImGui windows' text: the window grows with it, stays on the screen and scrolls when
taller than it. The perf checker is not kept (F4). A
scenario starts from `stage3d.json`'s whatever was saved; its `"gameplayDebug"` stands for a saved one
(`scenario.walk_saved_debug`).

- **Menu > System > Debug: gameplay** opens a window over the game (ImGui; the menu closes, so what a switch does
  shows at once). Its **View** list: "From above" or "First person". The row says on / off; the row again, or the
  window's X, closes it. The owner, 2026-11-30, asked for it in steps: first a row in Settings, then a page of its own
  ("move all gameplay selection settings into debug gameplay"), then this window ("use imgui window … because
  gameplay need to see what happen to the game").

  Its text and buttons follow the screen's size (2026-12-26, [12](12_UI_LAYOUT.md) §4.3).

  **The window** (after Settings on the System list; `debug.json` `systemDebugPage`) holds every gameplay test switch,
  moved out of Settings: **Jump to any floor**, **Perf checker (F4)**, **View**, the **first-person camera** (§4) and
  the **fog** ([28](28_STAGE_FOG.md)). Settings keeps the player's own: language, art style, reduce effects, battle
  speed, 3D battle, view size and (the web) download format. English only: ImGui's font has no Chinese. A click on it
  goes to it alone, never to the menu or the floor under it.
- **F1 > View**: "From above" or "First person" (the debug window, `debug.json` `f1DebugWindow`).

A scenario says `"viewMode": "firstPerson"`, puts the System list's cursor on the row with `"menu": {"tab": "system",
"row": "debug"}`, and expects the window with `"expect": {"debugWindow": true}` (a view: `"viewMode"`; a camera:
`"cameras"`).

On a switch, the floor's model is made again with the walls of that view, behind the loading circle if it takes a moment.

## 3. What changes in first person

- **The walls are taller** (`wallHeight` 2 m in place of 1 m), so the corridors stand over the hero. The stairs climb to
  the walls' top, and their signs and lights move up with it.
- **The sprites stand upright** (no lean back) at their own heights (`heights`: a door 1.9 m, a monster 1.4 m, an item 0.6 m).
- **The hero stands in front of the camera** (the owner, 2026-11-30: "please show character in 3D view too"; at first he
  was not drawn, being the camera): his painted battle character, upright, at the camera's eased place (he glides with it,
  no jump a tile at a time), **1.0 m tall** (`heroHeight`; 1.6 m would fill the screen this close) and **0.25 m ahead** of
  his tile's middle (`heroAhead`), with his shadow disc. A camera closer than 0.8 m fades him out (gone by 0.45 m: the near
  camera; a wall right behind him only with see-through walls off). `showHero` false: not drawn. Debug: gameplay > First-person camera has **Show hero**,
  **Hero height** and **Hero ahead** (saved with Save).
- **A wall in the way of him is drawn half** (the owner, 2026-12-02: "if [the] camera change[s] height or back … [and a]
  wall block[s] the vision to see the character, make [the] wall half transparent", then "set alpha to 0.5 not 1"): the wall inside
  the cone from the camera to his middle (`heroHeight` × 0.65 m round him, narrowing to the camera; never the floor) is
  drawn at **alpha 0.5** over him, so he shows through it, with the rest of the wall solid round it. Two passes: the floor's
  model leaves the cone out (`fs_mesh.sc`, `u_seeThrough`), then `GltfRenderer::f_DrawSeeThrough` draws only the cone,
  blended, after everything (the hero too). Set by `f_Walk3DCamera`; **See-through walls** in the window, `seeThrough`
  and `seeThroughAlpha` (0.5) in `stage3d.json`. (At first every other pixel was left out: the owner asked for real alpha.)
  Its size: `heroHeight` × 0.65 m × **`seeThroughSize`** (2: the owner, 2026-12-02, "make it bigger 2x"), the window's
  **See-through size** slider (saved with Save).
- **The fog** ([28](28_STAGE_FOG.md)) works as from above. Clear 4 tiles and gone by 6 reads as a corridor fading into the
  dark, and the tiles once seen are remembered.
- Name plates, the stair badge at the screen's edge, the ground's marks: as before.

## 3a. The default view, the doors (2026-12-02)

- The owner: "make 3D view as default". **A player starts in first person** (`stage3d.json` firstPerson `"default": true`;
  "Set all to default" goes back to it). A saved choice (Save in the Debug: gameplay window) still wins. Scenarios stay
  from above unless they say `"viewMode"`.
- "The yellow gate ... in 3D view the gates lay down on the ground": **a key door now stands** in the middle of its
  tile, across its passage (along x when a wall or door is beside it east or west, else along z), as tall as the walls,
  seen from both sides (`Game::f_DrawWalk3DDoors`), in both 3D views; it is no longer drawn on the ground.
- **Door tiles of one colour side by side are one gate** (the owner, 2026-12-26; `systems/floor/door_gate.h`): drawn as one
  door across all its tiles, opened whole by one key, one bar in the mini map. A save with half a gate open has it all open.

## 3b. The mini map (2026-12-02)

The owner: "a mini map in [the] 3D view ... all monsters and items will become a question icon, and [its] view range is
adjustable". In the walking scene, from above and in first person, a square at the screen's top left:

- **North up**, the hero in the middle: an arrow his way in first person, a dot from above.
- **Its range:** `radius` tiles round him each way (5: 11 × 11). **The − and + buttons under it** (the owner, 2026-12-02)
  make it a tile smaller / bigger (1–15; the button lit gold a moment, dimmed at the end), kept in `settings.json` at once
  (`"gameplayDebug"` `"miniMap"`, alone: the window's other changes still wait for Save). Also **Debug: gameplay > Mini
  map / Mini map range**. A click on the map or its buttons never walks the floor behind them (`toms::cMiniMap::f_Press`).
- **The on / off button under its left end** (the owner, 2026-12-23): a 3 × 3 grid sign. Pressed, the map, − and + go
  away and only this button stays, in the same place and dimmed; pressed again, the map is back. Kept in `settings.json`
  at once, as the range (`"miniMap"` `"on"`). While off, a click where the map was walks the hero there.
  `scenario.walk_minimap_toggle` (`"miniMapOn": false`).
- **The map on half the screen** (the owner, 2026-12-27): the button beside +, the M key or a gamepad's X. A wide screen is
  split left and right, a tall one top and bottom: the map in one half, the game in the other. Tap a tile of the map and
  the hero walks there, so he can be played from the map alone. − and + change its own range (`"splitRadius"`, 8). Pressed
  again, the small map is back; the choice is kept. `scenario.walk_minimap_split`.
- **Only the tiles seen** in the fog ([28](28_STAGE_FOG.md)): walls light stone, the ground dark, the rest dark (with no
  fog, all). Doors as a bar in their key's colour; stairs as a staircase with its arrow, gold up,
  blue down ([45](45_CAMERA_LEVELS.md) §3).
- **Every monster, item, person and event has a picture of its kind** (since 2026-12-26; a question mark before), those
  still in the fog dimmer and only once the floor is cleared: [45](45_CAMERA_LEVELS.md) §3. Doors are drawn with the tiles.
- `stage3d.json` `"miniMap"`: `on`, `radius`, `size` (its side, design pixels: 200), `x`, `y` (its top left: 16, 120),
  `alpha` (0.85). Drawn by `toms::cMiniMap` (`systems/ui/mini_map.h`, its own object; docs/project/12 §8) after the floor's sprites; its colours are linear, as
  the sprites blend. The web and Android blend in gamma space, so there the renderer encodes every solid quad's colour
  (`f_SolidForScreen`, `color_space.h`; 2026-12-23): until then the map was nearly black on the web.
  The same day: sprites standing in the 3D scene (monsters, items, fighters) were pale on the web, encoded twice; `fs_mesh.sc`
  now decodes their atlas first (`u_uvRotation.y`), as on the desktop.
- `scenario.walk_minimap`: F01 in first person after a turn and three steps; `"miniMapMarks": [2, 2]`, the seen things
  it drew. `scenario.walk_minimap_zoom`: + twice and − once: `"miniMapRadius": 6`, the hero still on his tile.

- **The tiles walked are green** (the owner, 2026-12-02: "mark walked grid to green color, so player know where should
  go"): every tile the hero has stood on, a floor each (`Game::m_mapWalked`, `f_MarkWalked` every frame), kept in the
  save (`"walked"`, the fog's text form) and cleared by a new game or a rebirth. Its colour: `stage3d.json` miniMap
  `"walkedColor"` (linear). Test: `scenario.walk_minimap_walked` (a turn and three steps: 4 tiles).

## 4. `data/stage3d.json` "firstPerson"

| Key | What | Default |
|---|---|---|
| `wallHeight` | the walls' height in this view (metres) | 2.0 |
| `cameras` | the camera's places, each with a `name` (in each language), `eyeHeight` (metres up), `back` (metres behind the hero's tile middle), `pitch` (degrees looking down), `fov` (degrees up and down) | near 1.15 / 0.35 / 10° / 62°, far 2.65 / 1.35 / 47° / 62°, high 2.6 / 1.6 / 32° / 60° |
| `camera` | the one at start (0 near, 1 far, 2 high) | 1 (far) |
| `follow` | how fast the camera catches up with a step (1/s) | 12 |
| `turn` | how fast a turn is (1/s) | 12 |
| `heights` | a one-tile sprite's height by kind, in place of `sprites` `heights` | monster 1.4, npc 1.6, item 0.6, door 1.9, event 1.0, other 1.2 |
| `pad` `size` | an arrow button's size (design pixels) | 64 |
| `pad` `phoneSize` | the same on a phone (2026-12-05; [12](12_UI_LAYOUT.md) §4.1) | 120 |

**The camera** (the owner, 2026-11-30: the first one, 1.15 m up and 0.35 m back, was "too close, [it] makes the player
feel so bad"; "make camera higher and back … adjustable"):

- **Far** is the default: 2.65 m up, 1.35 m behind him, looking 47° down (the owner, 2026-12-05). **Near** is the first one, at his eyes.
  **High** is over the walls' top (2.6 m), so it looks over them like a camera following him.
- **A wall behind him:** with the hero shown and see-through walls on (the defaults), the camera keeps its place behind
  him, and a wall between it and him is drawn half (see-through, above): he is never hidden at the start of F01, whose
  first tile has a wall right behind him (the owner, 2026-12-05: "when game start character is not shown"). With either
  off, while the camera is under the walls' top, it comes closer where a wall stands behind him (0.4 m for a wall right
  behind, 1.4 m for one two tiles behind), easing there.
- **Debug: gameplay > First-person camera** (and F1, the same controls): **Near / Far / High** take one of
  `cameras` (the one in use has a *), and its sliders set any value between: **Height** 0.2–8 m, **Back** 0–6 m,
  **Looks down** −30–89°, **Field of view** 30–110° (Ctrl + click a slider to type a number). While a wall behind
  him holds the camera closer, the window says how far back it is now. **Camera back to stage3d.json** undoes the
  sliders. Kept in `settings.json` (§2); to make it everyone's start, put it into `cameras`.

## 5. In the code

- `game_walk3d.cpp`: `f_Walk3DCamera` (the first-person camera), `f_Walk3DWallHeight`, `f_MoveByArrow`, `f_FpTurn`,
  `f_SetFirstPerson`.
- `systems/ui/fp_pad.h` (`toms::cFpPad`, its own object; docs/project/12 §8): the arrows on the screen (`f_Buttons`,
  `f_Press`, `f_HeldDir`, `f_LightAction`, `f_Draw`); it tells the game a step or a turn through its events.
- `game_input.cpp`: the keys, the hold repeat (`game.cpp`) and click-to-move go through `f_MoveByArrow`. A
  screen press reaches the arrows first (`f_HandleTouch`).
- `systems/ui/gameplay_debug.h` (`toms::cGameplayDebug`, its own object; docs/project/12 §8): the cameras (`f_LoadCamera`, `f_CameraOfPlace`), the fog's settings, Save and Set all to default, the window. `game_walk3d.cpp`: the wall behind in `f_Walk3DCamera`.
- `game_scene_draw.cpp`: F1 > View. `game_scenario.cpp`: `"viewMode"`, and the expectations `"facing"` (0 north .. 3 west)
  and `"at"` ([x, y], the hero's tile). In first person, `"walk3d"` checks a click on a tile ahead of him.

## 6. Tests

`scenario.menu_debug_gameplay`: the System list's cursor on Debug: gameplay; Enter opens its window and the menu closes
(the floor shows).

`scenario.walk_first_person`: F01 in first person. E turns him east, two steps forward, then ← a step aside (north)
without turning. The floor is drawn in 3D, a click on a tile ahead finds it, he faces east (1), and he stands on
(4, 13): two tiles east of his start (2, 14), one north.
`scenario.walk_saved_debug`: a saved `"gameplayDebug"` (first person, the high camera made taller, the fog off) comes back.
`unit.title_screen_test`: `"gameplayDebug"` survives settings.json, and none is written while nothing changed.

## 7. Later (not asked yet)

- A ceiling over the corridors (today the dark above the walls is the fog's colour).
- The arrows in the view from above too (for a phone). (A held screen arrow repeating: built 2026-12-05, §1.)
- First person as a player's setting, saved (today a test switch).
