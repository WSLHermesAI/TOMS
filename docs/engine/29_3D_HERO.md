# 29. The 3D fighters: the hero, the Thicketoad and the bosses

中文：[zh_TW/29_3D_HERO.md](zh_TW/29_3D_HERO.md).

**Status (2026-12-24):** in the game on Windows, and in the web version (§8). The hero (sword, bow, staff) and the Thicketoad fight as 3D figures and look at
each other; the hero also walks the floors in 3D. Since 2026-12-24 the bosses are 3D too, on Windows (§10).
Since 2026-12-25 every monster is 3D ([31](31_LOW_POLY_MONSTERS.md)), and since 2026-12-28 there is no 2D battle any more: its code, clips, pictures
and tools are deleted.

![The 3D hero and the Thicketoad in the game](models_3d/battle_3d_fighters.jpg)

**The owner's answers (2026-12-23):**

| Question | Answer |
|---|---|
| Q246 The 3D hero | Good enough for now. Two models: one for the battle, one for walking the stage, because the cameras see different things. Model and animation are separate, so a model can change without its animations |
| Q247 A fight in 3D | Yes: both in the battle, the hero facing the monster and not the camera |
| How a weapon is bound | The weapon has its own model and animations, the hero his own for each weapon. The program attaches, moves and plays the effects of the arrow. An editor binds them |

## 1. Look at it

- **In the game:** play as usual. There is nothing to switch: the 2D pictures and `--actors-3d` are gone (2026-12-28).
- **In the editor:** double-click `Editor\ActorEditor.cmd` (§4.3).
- **Every weapon has a 3D look:** the war hammer got its own model (`tools/model3d/make_war_hammer.py`, `weapon_war_hammer.glb`), and a hero without a
  weapon fights with his fists (`actors3d.json` `hero_unarmed`). Both use clips that were there already.
- **Automatic tests** draw the 3D battle only when they ask for it (`"battle3d": true` in a scenario); without it a fight has no figures, only its rules
  and its screen. A watched replay draws it; the fast hidden runs (`--sim`) do not, except with `--sim-draw`. A replay recorded before 2026-12-28 no longer matches.

## 2. The files

Everything is in `assets/media/actors3d/`. **A model has no animation in it, and an animation file has no model in it.**

| File | What | Triangles | Size |
|---|---|---|---|
| `hero_battle.glb` | the hero for near cameras: the battle and the 3D town | 30,000 | 3.2 MB |
| `hero_walk.glb` | the hero for walking: seen from far, so lighter, with a bigger head | 10,000 | 1.1 MB |
| `hero_sword_clips.glb`, `hero_bow_clips.glb`, `hero_staff_clips.glb` | his 11 animations with that weapon (the sword 14); both models use them | none | 0.3–0.4 MB each |
| `weapon_sword.glb`, `weapon_staff.glb`, `weapon_bow.glb` | a weapon alone | 1,500 | 0.3–0.7 MB |
| `weapon_bow_clips.glb` | the bow's own animations: its string | none | 12 KB |
| `arrow.glb` | one arrow | few | 4 KB |
| `thicketoad.glb`, `thicketoad_clips.glb` | the Thicketoad and its 13 animations | 3,000 | 1.0 + 0.4 MB |

**The hero's animations:** `idle`, `charge`, `attack`, `attack_big`, `miss`, `hurt`, `hurt_big`, `die`, `win`, `walk`, `run`. The sword has three more, for its jump to the monster: `jump_in`, `land`,
`jump_back` ([41](../gameplay/41_BATTLE_COMMANDS.md) §4).

**Eight weapons share the three models:** the swords use the sword, the wand the staff, the long bow the bow. The twin daggers are two small
swords, the left one held backwards, with the sword's animations (2026-12-24). A weapon with no entry is drawn in 2D: only the war hammer now.

## 3. How they are made

**The hero was made again on 2026-12-26,** because the owner found him awful. Two things were wrong: the first painting had thin, frizzy
hair and loose straps, which became ragged; and the light copy for walking was torn (point 5).

![top: the old hero, as the town showed him; bottom: the new one](models_3d/hero_before_after.jpg)

1. **The picture:** Qwen Image in ComfyUI repaints the hero: few large locks of hair, thick clothes with nothing dangling, arms and legs
   apart, fists closed, no cape. The words are in `tools/model3d/make_hero.py`.
2. **The model:** TRELLIS.2 ([28](28_AI_3D_MODELS.md)) with 150,000 triangles.
3. **The face and the light copy** (points 1 to 3 are these commands; look at the pictures between them and pick):
   ```
   python tools/model3d/make_hero.py paint
   python tools/model3d/make_hero.py model m2:a_2:7
   python tools/model3d/make_hero.py face m2
   copy Build/art_out/hero4/m2.glb Build/art_out/models/hero_v2.glb
   python tools/model3d/lighten.py Build/art_out/models/hero_v2.glb --kind creature --triangles 30000 --texture 2048 --detail 700 --face Build/art_out/hero4/face_a_1.png 0 0.38 0.26
   ```
   - `--detail 700` makes a finer skin, so the clothes stay whole.
   - `--face` paints a front view over the face. TRELLIS.2 smears the eyes, so the model's own front view is rendered, its face is
     repainted, and the picture is put back in the same place.
4. **The skeleton:** UniRig ([28](28_AI_3D_MODELS.md) §7), saved as `hero_v2_rigged.glb`. The people, bosses and monsters keep the old hero's
   skeleton (`hero_boy`), because their clips are made for it.
5. **The game's files:** `python tools/model3d/make_actors_3d.py` writes everything in §2. The walking copy is thinned from the battle's.
   Since 2026-12-26 its split corners are joined first; before that, thinning pulled them apart and left slits in the face and clothes.

**To change a movement:** the poses are plain numbers in `tools/model3d/hero_poses.py` and `toad_poses.py`: where the fists and
feet are, where the weapon points, how the body turns, and at which second. Change one, run `make_actors_3d.py`, and look at it
in the editor.

**To change a model:** any model works with the same animations if its bones have the same names. The unit test says so if one is
missing.

### 3b. Walking and running (2026-12-30)

The hero's and the town's people's `walk` and `run` are worked out step by step in `tools/model3d/gait.py`, one pose for every frame.
Before, each was four poses with bent knees and high fists, played at one speed whatever the ground did, so the feet slid.

- **The foot** lands on its heel, lies flat, rolls over its ball and lets go with the toes. While it is on the ground it moves back at the ground's speed.
- **The hips** are lowest just after a foot lands and highest over the standing leg, and move over that leg. The shoulders turn against them.
- **The arms** hang and swing, bent only for running. The arm with the weapon swings less: the sword low and forward, the bow level at
  his side, the staff upright as a walking staff (`sword_arm`, `staff_arm`, `bow_arm` in `hero_poses.py`).
- **Speed:** `"pace"` in `actors3d.json` says how many of his heights a clip carries him in a second (walk 0.95, run 2.25; the numbers
  `PACE` in `gait.py`). `cActor3D::f_PaceTo` plays the clip faster or slower by it, in the town, on the floors and in the cinematics.
  After changing a stride or a time in `gait.py`, write the new `PACE` there.
- From the walk into the run the same foot goes on.
- The bosses keep their own heavy walk (`step` in `hero_poses.py`, `stomp` in `boss_poses.py`).

### 3c. Two sword clips made from text (2026-12-30)

The hero's `attack` and `hurt` with the sword (also the knife, hammer, daggers and bare hands, which share that file) come from Kimodo
([28](28_AI_3D_MODELS.md) §9), not from key poses. His bow and staff and all of Leo's clips are as before.

- **The motions:** `tools/model3d/motions/hero_slash.json` and `hero_hit.json`, the picked part of one try each. Kimodo is not needed to make the clips again.
- **The fitting:** `"motions"` of the hero in `make_actors_3d.py`; `motion.py` says what each number is. The swing is sped up so the blade is in
  front at 0.18 s, where the game's blow is, and both end in the sword's stance. In `hurt` the hands are the stance's, moved by 45% of what the motion's hands do.
- **Back to the key poses:** take `"motions"` out and run `make_actors_3d.py hero`.
- **A blow on the standing hero now plays `hurt`,** with every weapon (`f_ShowDamage` in `battle_system_fx.cpp`). Before, no blow played it: he was only pushed.
  His own attack, his aim, a jump and a fall go on. `scenario.battle_hero_hurt` checks it.
- **Not seen in every attack:** during a tap prompt on a small monster the camera is close on the monster, and the hero is out of the picture as he is hit.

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
| `smooth`, `rim`, `soft` | how the figure is made to look better: rounded at load (0 to 2), light along its outline, softer light from 0 to 1 ([30](30_LOW_POLY_LOOK.md) §8) |
| `shine` | how bright a lamp its polished and metal parts reflect, 0 to 4 ([gameplay/42](../gameplay/42_MODERN_BATTLE.md) §5.1) |
| `real`, `skin`, `wet`, `tall` | the figure that plays it with the realistic look on; living skin and its wet coat, 0 to 1; how much taller a monster is in a fight ([34](34_REALISTIC_ART.md) §8.3) |
| `shot` | the arrow: where it is held, how long it flies, its arc, its trail, its effect and sound as it lands |

All fields: `src/core/game/systems/actors/actor_book.h`.

- **`@release`** as an effect's name means "what this weapon has at its level" (`weapon_play.json`).
- **A place** is a bone (`hand_r`), the weapon (`weapon`) or a point of the weapon (`weapon:string`).

### 4.2 The arrow

The program holds the arrow: *on the string* puts it there and points it over the bow, *away* sends it off, and it lands on the
monster's skin at the moment of the blow. The flight, its arc and its effects are numbers in the data.

### 4.3 The editor

`Editor\ActorEditor.cmd`, or the `actor_editor` item in Visual Studio (F5). A Qt window since 2026-12-28, in English and 中文: the
button at the top right changes the language, also for the other editors.

![The actor editor: the bow's attack, the arrow in the air](models_3d/actor_editor.jpg)

1. **Pick a fighter** at the top left, and a target: a practice post or any monster. Type a part of a name to find it.
2. **Pick a clip.** It plays again and again on the battle's own stage, with the weapon, the arrow, the effects and the sounds.
3. **Change its times:** drag a mark on the time line. The red one is the blow.
4. **Change what is bound,** on the right: add an effect or a sound, choose its place, move, turn and resize it. The weapon's
   grip and the arrow are below. A number is typed, or changed by dragging its name left and right.
5. **Look closer:** drag to turn the camera, use the wheel, or press *In battle*, *Side*, *Front* or *Back*. *Speed* goes down to
   0.05. *Show the places* marks every point something can be bound to.
6. **Save** (Ctrl+S) writes `actors3d.json`. Ctrl+Z and Ctrl+Y undo and redo. Space plays and pauses, left and right go one
   frame back or on. The game reads the file when it starts.

It plays with the game's own code, so what it shows is what the game shows.

**Pictures of every clip, without a window:**
```
Build\windows-release\bin\actor_editor.exe --actor=hero_bow --target=1 --pictures=<folder>
```

**The code** (`tools/actor_editor/`): `cActorEditor` is the scene and the playing and knows no window; `cActorView` shows its picture;
`cActorLine` is the time line, `cActorForm` the right side, `cActorWindow` the rest. The Chinese words are in
`tools/studio_common/i18n/zh_TW/actor_editor.json`; `actor_editor --self-test` plays every clip and checks the form, the time line and
both languages.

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
`battle_system_actors.cpp`. (The 2D and 3D interface `cFighterView` went with the 2D battle.)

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
- **Phones were not measured.** The web version: §8.

## 7. The Thicketoad

- Its painting was made again with the arms away from the body ([28](28_AI_3D_MODELS.md) §7), so its arms move without dragging the
  belly along.
- **13 animations:** `idle`, `charge`, `attack`, `attack_lunge`, `attack_sweep_low`, `attack_sweep_high`, `attack_slam`, `attack_cast`,
  `power`, `special`, `transform`, `hurt`, `die`.
- **The next 3D monster** needs its model and clips in `actors3d/`, one entry in `actors` and one in `monsters`. No code.

## 8. On the web (2026-12-23)

![The web version in Chrome: the three weapons against the Thicketoad, and the hero on floor 1](models_3d/web_3d_fighters.jpg)

Tested in Chrome on this PC and **published as version 39**. The 3D fighters are on in the web version as on Windows. Their files are
downloaded when first needed ([26](26_WEB_DOWNLOAD_ON_DEMAND.md) §3): the hero with the weapon he wears, the Thicketoad with its fight.

**After version 39** (the owner, 2026-12-23, Q249 and Q250: yes to both), online since version 40: the pause as the first
fight starts is gone, and the models' pictures are smaller.

| Size | Version 38 (2D) | Version 39 | After version 39 |
|---|---|---|---|
| Before the title (`.wasm` + `.data` + `.js`), compressed by the server | 5.9 MB | 5.9 MB | 5.9 MB |
| Downloaded on demand until the first fight | 7.2 MB | 12.5 MB | 11.0 MB |
| All on-demand files (WebP pages) | 15.0 MB | 22.0 MB | 19.9 MB |

| Speed, Chrome on an RTX 4070 | 3D off | 3D on (version 39) |
|---|---|---|
| Fight, no frame limit | 770 fps | 808 fps |
| Floor, no frame limit | 1,385 fps | 1,442 fps |
| Fight, processor slowed 4 times, phone layout: processor time a frame | 5.7 ms | 7.1 ms |
| New game, pauses as the first fight starts | 398 ms | 397 + 164 + 94 ms; after version 39: none over 40 ms |
| The same, multithreaded build | not measured | 402 + 106 ms |

- **While playing, 3D costs nothing you can see.** The fps differences on the RTX 4070 are noise.
- **The start of the first fight:** version 39 paused about 0.26 s longer than 2D on this PC. Now the files are downloaded and read
  during the story talk, one a frame (`cActorCast::f_Ahead`, `f_StepAhead`; the talk announces the fight with `sFightSoon`), and
  the 2D fighters and the painted backdrop were read only when shown (both gone since 2026-12-28). A floor's
  monsters are read ahead the same way.
- **One older pause stays:** about 0.2 s as the story talk begins, the same in version 38.
- **Not measured: a real phone.** A slowed-down PC processor says nothing about a phone's graphics chip.
- **The models' pictures are smaller on the web only** (`tools/web/pack_glb.py`, run by the web build; sizes in `web_parts.json`
  `pictures`): the battle hero 1024 pixels instead of 2048, the walking hero and the weapons 512 instead of 1024, the Thicketoad
  still 1024 but saved again. No difference was seen in the fight's pictures. The desktop game and the editors read the full ones.
  Since 2026-12-25 the whole model is packed, in two qualities: [32](32_SMALLER_DOWNLOADS.md) §6–7.

## 9. The town's people in 3D: one set of animations (2026-12-24)

![The baker, Tobi and Mira doing every shared animation](models_3d/town_people_clips.jpg)

All 21 people walk the town as 3D figures since 2026-12-27 ([doc 40](../gameplay/40_TOWN_PEOPLE.md)). **They all play the same file,
`folk_clips.glb`** (0.3 MB). A person's own file is only the model: 4,000 to 6,000 triangles, a 1024 texture, 0.8 to 1.0 MB.

| Animation | Played when the person |
|---|---|
| `idle`, `walk` | stands, walks; the walk plays as fast as the person goes |
| `look` | has stopped on the way |
| `talk` | has words over the head |
| `nod`, `sway`, `hop` | works: digging or hammering; sweeping or kneading; calling out, playing |

**Why one set fits all bodies.** UniRig gives every model a skeleton of its own. `person_blender.py` replaces it with the hero's:

1. It finds the hips, spine, arms and legs by where they are, and gives them the hero's names. Fingers and other extra bones go
   into the hand.
2. It bends the arms and legs into the hero's rest pose.
3. It scales the model until the hips are as high as the hero's. The figure's real height comes from `"scale"` in `actors3d.json`
   and `"height"` in `town_people.json`.
4. A wide body can hold its arms farther out in every animation (`arms_out`, 14 degrees for the baker).
5. An apron hides a second layer of cloth that comes through it in a movement; `apron` in `make_actors_3d.py` (from its hem to the belt)
   takes that layer out.

**To add a person:**

1. A text for the picture in `paint_people.py`, then `python tools/model3d/paint_people.py <name>`. Choose one of the pictures.
2. `make_model.py` with that picture, then `lighten.py --kind creature --triangles 6000 --detail 420`. An apron or a skirt with dark
   patches needs `--triangles 14000`, as the baker's did; a torn or missing skirt `--detail 800` or `--thin` ([28](28_AI_3D_MODELS.md) §4).
3. UniRig ([28](28_AI_3D_MODELS.md) §7), an entry in `PEOPLE` in `make_actors_3d.py`, then `python tools/model3d/make_actors_3d.py <name>`.
   It prints the `"scale"`.
4. One line in `actors3d.json` (`"base": "folk"`) and `"actor"` in `town_people.json`. No code.

**To change a movement for everybody:** the numbers in `folk_poses.py`, then `make_actors_3d.py folk`.

**Not good yet:** faces do not move and hands are always fists, as with the hero; nobody holds a tool.

## 10. The bosses in 3D: one set of animations too (2026-12-24)

![The sixteen 3D bosses](models_3d/bosses.jpg)

Every boss with a painted look fights as a 3D figure: 25 looks for 37 monsters, besides the Thicketoad. **They all play the same file,
`boss_clips.glb`** (0.3 MB, the Thicketoad's 13 animation names and hit times). A boss's own file is only the model: 20,000 triangles (14,000 before 2026-12-31, [28](28_AI_3D_MODELS.md) §10)
and a 2048 texture, because a boss stands near the camera.

| 3D model | Monsters that use it |
|---|---|
| `boss_gearjaw` | Gearjaw Sentinel; Rustjaw Warden |
| `boss_thornveil` | Thornveil Knight, with its spear |
| `boss_hexwhisker` | Hexwhisker, with its staff; Masked Cutpurse, without |
| `boss_cragmaul` | Cragmaul; Usurper Maul |
| `boss_hoardmaw` | Hoardmaw; Tithemaw |
| `boss_vorkath` | Vorkath; Vorkath, the Sorcerer King |
| `boss_astrowl` | Astrowl; The Sanctum Warden |
| `boss_gravewarden` | Gravewarden, with its torch; The Hollow God, without |
| `boss_chronoknight` | Chronoknight, with its shield; Grey Mask and Night Mirage |
| `boss_glacibear`, `boss_sphinxie`, `boss_hearthound`, `boss_grimoox`, `boss_cragtortle`, `boss_fungolem`, `boss_hivebear` | those bosses; Dune Seer (Sphinxie), Grimoire Warden (Grimoox), The Sleeping Colossus (Cragtortle) |

- **A monster made from another's look keeps its own colour** (`"tint"` in `enemies.json`), as in 2D.
- **A weapon is a file of its own** (`boss_thornveil_spear.glb`, ...), held by the hand through `attach` in `actors3d.json`.
- **What changed from the paintings:** all of them stand on two legs with free arms. So Hoardmaw is without its chest, the Hivebear without
  its honeycomb and wings, and the Grimoox wears its book on its chest.
- **The nine that had no painting** (Q257, 2026-12-24; the owner let Claude pick): two designs of each were painted. Taken: A for the Stone
  Golem, Slime King, Bat Matron, Skeleton Scholar and Twin Golem, B for the Wraith Choir, Traitor Captain, Bell Warden and Qingxiao. They
  are `boss_golem`, `boss_slime_king`, ... In 2D and on the floor's map they still have their small sprites.
- **Eyes** must be painted flat and bright: dark, glossy ones come out of TRELLIS.2 as holes. **Thin layers of cloth** (lace, a second skirt) get lost, so the Bat Matron wears one thick
  coat instead of the painted dress.

![The nine in their fights](models_3d/nine_bosses_fight.jpg)

![Two designs, A and B, for each of the nine](models_3d/nine_bosses.jpg)

**To make or change one:**

1. `paint_bosses.py <name>` repaints the concept art: upright, arms out, hands empty. A weapon gets a picture of its own.
2. `make_bosses.py <name>` makes the model, the lighter copy and the skeleton: about 3 minutes on the graphics card.
3. `make_actors_3d.py <name>` gives it the shared skeleton and prints the `"scale"`; times 0.88, it is as tall as its 2D picture was. Its settings are in `BOSSES`: `head` makes a big head or
   helmet move as one piece, `arms_out` keeps the arms away from a wide body. UniRig gives a round body fewer bones; the missing ones are put in.
4. One line in `actors` (`"base": "boss_lord"`, which is `boss` plus the ultimates' clips, `"moreClips"`: [56](../gameplay/56_BOSS_ULTIMATES.md)) and one in `monsters` in `actors3d.json`. No code.

**To change a movement for every boss:** the numbers in `boss_poses.py`, then `make_actors_3d.py boss`.

**Waiting** (the owner, 2027-01-01: "like a statue"): `idle` was one breath of 1.5 % of the height; now every monster shifts from leg to leg in
2.4 s, its hands and head moving with it (the Thicketoad's own: 2.0 s). Several in one fight are not in step.

**Size:** 1.6 to 3.9 MB a boss, 66 MB together. A fight reads only its own boss. **In the web version since version 40** (2026-12-24), with smaller pictures.

**Three common monsters use the same animations** with 800 triangles each: [31](31_LOW_POLY_MONSTERS.md).

**Not good yet:** faces do not move, and all bosses move alike except in their ultimates. The three biggest (Usurper Maul, Tithemaw, Night Mirage) still have the
top of the head behind the name bar, as in 2D.

## 11. Things and people for the scenes (2026-12-31)

Liora (`folk_liora`) and Kai (`folk_kai`) are 3D people like the town's (§9). The things of the rescue and ending scenes (barrel, books, stew, star, cradle,
bucket, table, feast, throne, oak, sheep) are made from pictures too:

1. `paint_props.py <name>` paints the picture with ComfyUI.
2. `make_prop.py <name>` makes the model, the lighter copy and `prop_<name>.glb`, standing on the floor and 1 tall. It prints how wide it is;
   the scene's `"height"` sets the size. `--only-place` repeats only the last step.
3. One line in `actors3d.json`.

The ropes are drawn round a body by `make_scene_props.py`, so each fits one person only. Sir Wobbles is a slime with the bucket attached (`slime_knight`).
