# Camera levels, map icons and stairs

Built 2026-12-26 on Windows (the owner, 2026-12-26: "make [the] camera [have] different level[s] to follow [the] player …
[the] mini map will change icon while unreal in log … the stair should be easy to understand too"). "Unreal in log" was
read as "not revealed in the fog".

## 1. The camera's levels

Both walking views (from above and first person) have four levels, and an automatic one, which is the default.

| Level | What it shows |
|---|---|
| Close | 0.72 x the view's own distance: the hero and who stands beside him |
| Normal | the view's own distance |
| Far | 1.7 x: the ways round him |
| Whole floor | the camera high over the floor, all of it on the screen. The ways not walked yet show dimly; nothing of them counts as seen |
| **Automatic** | close beside a monster or a person; far in an open place or after 4 steps on end; else normal. It changes only after half a second, so it does not flutter |

The player changes it with:

- **the camera button** under the mini map: automatic, close, normal, far, whole floor, and round again. Its bars show the
  level now; its lens is green on automatic;
- **the mouse wheel**: a level nearer or further;
- **G**, or 5 on the numpad (`keymap.json` `"walk"` `"camera"`).

**The whole floor is seen only once it is cleared** (the owner, 2026-12-27): its boss beaten, or on a floor with no boss
the player has reached its stairs up (also while they are locked). A floor with neither: every monster beaten. Before that the button and the wheel pass over it, with a line saying why, and the first look (§2) is
skipped. The mini map follows the same rule: until then it shows only the ground, things and stairs already seen. A quest's
target and a monster carrying treasure still show.

A line on the screen names the level, and the settings keep it. A first-person camera set at the hero's eyes (less than
0.8 m behind him) keeps its place at close, normal and far.

## 2. A floor entered for the first time

On a floor whose whole view is allowed (§1), the camera first shows the whole floor with its fog lifted for 1.5 seconds, stairs and all, then comes down to the hero. A
step ends it at once. Nothing it shows counts as seen. The Dungeon Tower's mazes have no such look, and their unseen parts
stay dark at the whole floor: a maze is there to be explored.

## 3. The mini map's icons

Each thing has its own picture in place of the question mark. Once the floor is cleared (§1), what is still in the fog shows too, dimmer and without a
dark plate (not in the mazes).

| Picture | What it is |
|---|---|
| Two crossed swords | a monster to fight; red when it would join a fight now |
| A skull | a monster larger than one tile |
| A coin with a money sign | a treasure box or an item |
| A key | a key |
| A person | someone to talk to |
| A violet "?" | an event |
| "!" | a quest's target |
| A padlock | a gate |
| A staircase and an arrow | a stair: gold up, blue down; with a small padlock while it is locked |

A stair already seen but out of the map's range lies at the map's edge, on its side, so the map always tells the way to it.

## 4. The stairs on the floor

A stair has a board over it with the same staircase and arrow as the map: gold up, blue down. It is dimmer with a padlock
while it is locked. A light in its colour stands over it and shows over the walls. A stair just opened beats quicker.

## 5. Settings and code

- `assets/data/stage3d.json`:
  - `"cameraLevels"`: `close`, `far`, `ease`, `holdMs`, `farSteps`, `openShare`, `floorPitch`, `floorMost`, `intro`
    (false: no look at a new floor), `introHoldMs`, `glimpse`, `unseen` (0: the unwalked ways stay dark), `button`;
  - `"miniMap"`: `unseen` (false: only what is seen), `minIcon`;
  - `"stairSign"`: `size`, `speed`.
- Code: `cWalkCamera` (`systems/floor/walk_camera.h`), `f_AddMapIcon` (`systems/ui/map_icons.h`), `cMiniMap`,
  `f_DrawStairSign` and `f_DrawStairBeam` (`walk_view3d_draw.cpp`).
- Tests: `unit.walk_camera_test`, `unit.mini_map_test`, `scenario.walk_camera_button`, `_near`, `_intro`, `scenario.walk_minimap_cleared`, `_stairs`. A scenario has the
  normal level and no introduction unless it says `"cameraLevel"` (`auto`, `close`, `normal`, `far`, `floor`) or
  `"floorIntro": true`, and `"cleared": true` beats its monsters and counts its stairs up as reached; it can expect `cameraLevel`, `miniMapUnseen` (at least; 0: none) and `miniMapStairs`.
