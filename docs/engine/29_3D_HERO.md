# 29. The 3D fighters: the hero and the Thicketoad

中文：[zh_TW/29_3D_HERO.md](zh_TW/29_3D_HERO.md).

**Status (2026-12-23):** in the game on Windows. The hero (sword, bow, staff) and the Thicketoad fight as 3D figures and look at
each other; the hero also walks the floors in 3D. Every other monster is still 2D and can stand in the same fight.

![The 3D hero and the Thicketoad in the game](models_3d/battle_3d_fighters.jpg)

**The owner's answers (2026-12-23):**

| Question | Answer |
|---|---|
| Q246 The 3D hero | Good enough for now. Two models: one for the battle, one for walking the stage, because the cameras see different things. Model and animation are separate, so a model can change without its animations |
| Q247 A fight in 3D | Yes: both in the battle, the hero facing the monster and not the camera |
| How a weapon is bound | The weapon has its own model and animations, the hero his own for each weapon. The program attaches, moves and plays the effects of the arrow. An editor binds them |

## 1. Look at it

- **In the game:** play as usual. *System > Debug: gameplay > 3D hero and monsters* switches back to the 2D pictures.
  `toms_game.exe --actors-3d=off` does the same for one run.
- **In the editor:** double-click `Editor\ActorEditor.cmd` (§4.3).
- Auto-play and replays use the 2D fighters, so a run goes the same way every time.

## 2. The files

Everything is in `assets/media/actors3d/`. **A model has no animation in it, and an animation file has no model in it.**

| File | What | Triangles | Size |
|---|---|---|---|
| `hero_battle.glb` | the hero for the battle's near camera | 14,000 | 2.5 MB |
| `hero_walk.glb` | the hero for walking: seen from far, so lighter, with a bigger head | 4,000 | 0.9 MB |
| `hero_sword_clips.glb`, `hero_bow_clips.glb`, `hero_staff_clips.glb` | his 11 animations with that weapon; both models use them | none | 0.3 MB each |
| `weapon_sword.glb`, `weapon_staff.glb`, `weapon_bow.glb` | a weapon alone | 1,500 | 0.3–0.7 MB |
| `weapon_bow_clips.glb` | the bow's own animations: its string | none | 12 KB |
| `arrow.glb` | one arrow | few | 4 KB |
| `thicketoad.glb`, `thicketoad_clips.glb` | the Thicketoad and its 13 animations | 3,000 | 1.0 + 0.4 MB |

**The hero's animations:** `idle`, `charge`, `attack`, `attack_big`, `miss`, `hurt`, `hurt_big`, `die`, `win`, `walk`, `run`.

**Seven weapons share the three models:** the swords use the sword, the wand the staff, the long bow the bow. A weapon with no
entry is drawn in 2D.

## 3. How they are made

1. **The picture:** the hero's design (concept 606) was repainted with Qwen Image in ComfyUI: arms and legs apart, fists closed,
   no long cape. The cape was one reason the November try looked bad ([20](20_CHARACTER_ART.md) §4).
2. **The models:** `make_model.py` with TRELLIS.2 ([28](28_AI_3D_MODELS.md)).
3. **The light copy of the hero:**
   ```
   python tools/model3d/lighten.py Build/art_out/models/hero_boy.glb --kind creature --triangles 14000 --texture 2048 --detail 420 --face Build/art_out/hero3/pictures/hero_face.png 0.01 0.36 0.26
   ```
   - `--detail 420` makes a finer skin, so the thin tunic stays whole (220 tore it).
   - `--face` paints a front view over the face. TRELLIS.2 smeared the eyes, so the model's own front view was rendered, its eyes
     were repainted with Qwen Image, and the picture was put back in the same place.
4. **The skeleton:** UniRig ([28](28_AI_3D_MODELS.md) §7).
5. **The game's files:** `python tools/model3d/make_actors_3d.py` writes everything in §2.

**To change a movement:** the poses are plain numbers in `tools/model3d/hero_poses.py` and `toad_poses.py`: where the fists and
feet are, where the weapon points, how the body turns, and at which second. Change one, run `make_actors_3d.py`, and look at it
in the editor.

**To change a model:** any model works with the same animations if its bones have the same names. The unit test says so if one is
missing.

## 4. What binds them together

### 4.1 The data: `assets/data/actors3d.json`

It says which model, animations and weapon go together, and what happens during a clip. No model file holds any of it.

| Field | What it says |
|---|---|
| `hero` | for each weapon: the figure in the battle and the one that walks |
| `monsters` | the monsters that have a 3D figure |
| `actors` | the figures. One can start from another (`"base"`) and say only what is different |
| `attach` | the weapon: which model, on which bone, moved and turned how far |
| `hitMs`, `stepM` | when a clip's blow lands, and how far the fighter steps to the target for it |
| `events` | at a time in a clip: an effect, a sound, the arrow on the string, the arrow away |
| `shot` | the arrow: where it is held, how long it flies, its arc, its trail, its effect and sound as it lands |

All fields: `src/core/game/systems/actors/actor_book.h`.

- **`@release`** as an effect's name means "what this weapon has at its level" (`weapon_play.json`).
- **A place** is a bone (`hand_r`), the weapon (`weapon`) or a point of the weapon (`weapon:string`).

### 4.2 The arrow

The program holds the arrow: *on the string* puts it there and points it over the bow, *away* sends it off, and it lands on the
monster's skin at the moment of the blow. The flight, its arc and its effects are numbers in the data.

### 4.3 The editor

`Editor\ActorEditor.cmd`, or the `actor_editor` item in Visual Studio (F5).

![The actor editor: the bow's attack, the arrow in the air](models_3d/actor_editor.jpg)

1. **Pick a fighter** at the top left, and a target: a practice post or the Thicketoad.
2. **Pick a clip.** It plays again and again on the battle's own stage, with the weapon, the arrow, the effects and the sounds.
3. **Change its times:** drag a mark on the time line. The red one is the blow.
4. **Change what is bound,** on the right: add an effect or a sound, choose its place, move, turn and resize it. The weapon's
   grip and the arrow are below.
5. **Look closer:** drag to turn the camera, use the wheel, or press *Battle*, *Side*, *Front* or *Back*. *speed* goes down to
   0.05. *show the places* marks every point something can be bound to.
6. **Save** (Ctrl+S) writes `actors3d.json`. Ctrl+Z and Ctrl+Y undo and redo. The game reads the file when it starts.

It plays with the game's own code, so what it shows is what the game shows.

**Pictures of every clip, without a window:**
```
Build\windows-release\bin\actor_editor.exe --actor=hero_bow --target=1 --pictures=<folder>
```

### 4.4 In the battle

- **Facing:** each fighter turns to its enemy, wherever they stand.
- **The blow:** the damage number, the hit effect and the monster's recoil come when the clip's blow lands. A long clip starts
  part way in, so the blow is never later than 0.45 s after the tap.
- **A monster's attack** starts early enough for its blow to land with the hit.
- **Effects** start at the real place in 3D. They are drawn a little nearer the camera, so the body does not cut them.
- **On the floor** the hero turns the way he walks, and his legs move only while he moves.

### 4.5 The code

| Class | Job |
|---|---|
| `cActorBook` | the data: read, changed, written |
| `cActorModels` | the files, read once each, in the background |
| `cActor3D` | one fighter playing: clips, weapon, arrow, events |
| `cActorCast` | who is 3D now, and the switch |
| `cWalkHero3D` | the hero walking a floor |

The first four are in `src/core/game/systems/actors/`, the last in `systems/floor/`. The battle's part is
`battle_system_actors.cpp`. A 3D fighter is one more `cFighterView` ([gameplay/18](../gameplay/18_FIGHTER_VIEWS.md)).

## 5. Checked

- `unit.actor3d_test`: the shipped data and files, the arrow landing with the blow, the sword's reach, the grip in the hand,
  saving.
- `tools.actor_editor_selftest`: every clip of every fighter plays in a hidden window.
- `scenario.battle_actors_3d`: a fight where both are 3D and face each other.
- All 46 clips were looked at in pictures, and fights with each weapon in recorded frames.

## 6. Not good yet

- **The face does not move.** There are no bones for eyes or mouth.
- **The hands are always fists,** also on the bow's string.
- **Hair and tunic do not swing** by themselves.
- **While the Thicketoad fades away,** its inside shows a little.
- **The web version does not carry these files,** and phones were not measured.

## 7. The Thicketoad

- Its painting was made again with the arms away from the body ([28](28_AI_3D_MODELS.md) §7), so its arms move without dragging the
  belly along.
- **13 animations:** `idle`, `charge`, `attack`, `attack_lunge`, `attack_sweep_low`, `attack_sweep_high`, `attack_slam`, `attack_cast`,
  `power`, `special`, `transform`, `hurt`, `die`.
- **The next 3D monster** needs its model and clips in `actors3d/`, one entry in `actors` and one in `monsters`. No code.
