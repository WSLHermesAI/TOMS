# 48. The story as in-game cinematics, and the editor that makes them (2026-12-27)

中文：[zh_TW/48_CINEMATIC_STORY.md](zh_TW/48_CINEMATIC_STORY.md).

**Status (2026-12-27): C1, C2 and C3 of §11 are built, with one scene: the baker on F03.** You have not judged it yet. §14 says what differs from
the plan and what is missing. The open questions are in §13.

The owner (2026-12-27): the main story is too plain. A villager should be rescued from a monster that stands beside them, in an in-game
cut scene, not sent home by a talk. For that the game needs a cinematic tool: a time line that says where the camera is and what it
looks at, who acts, who speaks when with subtitles, where the player must press a key to go on, the effects and the place, with
everything a scene uses kept in the scene's data.

## 1. The plan in short

1. **A scene is one file**: its place, its actors, its camera, its words, its effects and sounds, and what it changes in the story.
2. **A scene is made of steps.** Inside a step everything runs on a time line. At a key point the step waits for the player.
3. **A rescue is a scene, a fight and a second scene**: the monster threatens the villager, the hero steps in, the player wins the
   fight, the villager is freed and goes home.
4. **A new Cinematic Editor** shows the real game, with the time line under it. What you see in it is what the player sees.
5. **Saving a scene writes the list of everything it uses.** The game loads those files before the scene starts, and a test reports
   anything missing.
6. **The baker on F03 comes first**, finished completely. You judge it, then the other scenes follow.

## 2. What there is today

| | Today | For the scenes |
|---|---|---|
| A rescue | a talk: "Hold on!" (untie him), thanks, and the villager is gone. No monster | replaced by scenes |
| While somebody talks | the 3D floor is hidden behind the talk screen | the scene stays on the screen, the words are subtitles |
| 3D villagers | all 21, with 7 shared animations: `idle walk look talk nod sway hop` | reused; acting is missing: tied, afraid, running, cheering |
| 3D monsters | all 117, with 13 shared animations: attacks, a roar, hurt, die | reused; **no monster can walk** |
| The 3D hero | fights, walks, runs | reused; he cannot talk with gestures, point or kneel |
| On the tower's floors | only the hero is 3D; villagers and monsters are painted pictures | the scene swaps in the 3D figures at its first cut |
| Places | the floor, the town and ten battle places (village, forest, crypt, ...) are three separate 3D stages | a scene can cut from the floor to a battle place |
| Cameras | the battle's: behind the shoulder, beside, close on a monster, each fitting its targets into a wide or a tall screen | the same way of thinking, for scenes |
| Time lines | special moves in `special_moves.json`: effects, camera, banner, sound at a time | the same idea, with actors, words and waiting |
| A fight started by the story | only against a monster the hero has just walked into | a new action: fight these monsters, then go on with the scene |

## 3. What the player sees: the baker on F03

**On the map** the baker stands tied to his post and a bandit walks up and down beside him. The scene starts when the hero comes within three
tiles, or walks into either of them.

| Step | Time | Camera | What happens | Goes on by |
|---|---|---|---|---|
| 1 Seen | 0–2.5 s | glides from the hero over the floor to the two | the music fades, the bandit laughs | itself |
| 2 The threat | 0–4 s | cut to the battle place; low, the bandit large in front, the baker small behind | the bandit walks to the baker and lifts his blade. Bandit: "Bread or your ears. Choose." The baker shakes | **a key** |
| 3 The hero | 0–3 s | cut to the hero running in; stops at his shoulder | baker: "Mmmph!" (Leo!). A "!" over the bandit's head, he turns | **a key** |
| 4 The answer | – | both faces, the baker between them | two answers: "Let him go!" / "I smell bread. And trouble." | **a choice** |
| 5 The blow | 0–2 s | slow, from the side | the bandit strikes at the baker. The player swipes in time and the hero catches the blade | **a swipe** |
| Fight | | the battle's own | the usual fight, in the same place. The baker stands at the back and cheers | winning |
| 6 Free | 0–5 s | slow round the two | the hero cuts the rope, the baker falls on his knees, gets up, and talks of the parents and Grey Mask | **a key** |
| 7 Going home | 0–4 s | behind the baker as he runs to the light; the picture fades to the floor | he turns once and waves. "The baker went home to the village!" | itself |

About 40 seconds, without the fight. A swipe that comes too late does not stop the story: the hero takes a scratch (a few HP) and steps in all
the same.

## 4. Rules for a good scene

- **Short:** a villager 30 to 45 seconds, a chapter's big moment up to 90. A key point at least every 15 seconds.
- **Show it first:** one or two sentences at a time. What the picture shows is not said again.
- **No two rescues alike** (§9): a cage, a chase, a joke, a trick. Not every one needs the same fight.
- **No face fills the screen.** The figures' faces do not move and their hands are fists. Feeling comes from the body, the camera, a
  sign over the head ("!", sweat, tears) and the sound.
- **Always the way out:** holding a key skips to the next choice or fight. Everything the scene gives is still given.

## 5. How a scene is built

### 5.1 Steps and tracks

One long time line is not enough: the player reads at their own speed, and Chinese and English lines differ in length. So the scene is
cut into **steps**, each with its own time from 0.

```
Scene  c1_rescue_baker
 ├─ step 1  Seen        ends by itself
 ├─ step 2  The threat  waits for a key
 │     time      0s        1s        2s        3s        4s
 │     camera    [low, bandit in front ───────────────────]
 │     bandit    [walk to baker ──][threaten ─────────────]
 │     baker     [tied ───────────][scared ───────────────]
 │     words               [Bandit: "Bread or your ears." ]  ▼ key
 │     sound     steps            blade
 │     effects                     glint on the blade
 ├─ ...
 ├─ fight   bandit
 └─ step 6  Free        waits for a key
```

**While a step waits,** the actors go on breathing and the camera drifts slowly, so the picture never freezes.

| Track | What can be on it |
|---|---|
| **Camera** | a shot (§5.2), cut or glide, shake, slow motion |
| **One for each actor** | an animation, walk or run to a mark, turn to somebody, look at somebody, appear, leave, hold a thing, a sign over the head |
| **Words** | who speaks, the line in each language, how it shows: subtitle, a bubble over the head, or a title |
| **Effects** | a particle effect at an actor's hand, head or feet, or at a mark; light, fog, darkness, a flash |
| **Sound** | an effect, the music (start, change softly, stop), later a voice |
| **Story** | what changes: rescue, give, set a flag, a quest; the same actions as in events and talks |

**A step ends** in one of five ways:

| Ends by | |
|---|---|
| `time` | itself, but never before its words can be read |
| `press` | Enter, a click, a tap or the gamepad's A. The first press shows the whole line, the next one goes on |
| `choice` | the player's answer; each can lead to another step and has its own story actions |
| `play` | a small act in time: a tap, a swipe, quick taps or a drawn shape, read by the battle's own code. Both results go on |
| `fight` | these monsters, in this place; the scene goes on after the victory |

### 5.2 The camera: shots by name

A shot names **whom** it shows, not only a point in space. The program works out the place, so it still fits when a monster is bigger or the
phone is held upright.

| Shot | Shows |
|---|---|
| `wide` | everybody named, with room around |
| `two` | two people from the side |
| `shoulder` | one person over the shoulder of another |
| `close` | one person, from the chest up |
| `low` | from the ground up: somebody looks big and dangerous |
| `follow` | goes along with somebody who walks or runs |
| `orbit` | slowly round somebody |
| `path` | through points you set by hand |
| `free` | exactly the view you had in the editor when you pressed **Take this view** |

Every shot has a side, a height, a distance, a lens and an ease. The camera stays out of walls.

### 5.3 The file

One file for each scene, `assets/data/cinematics/<folder>/<id>.json`, with its words in it, as events have been since 2026-12-23:

```json
{
  "id": "c1_rescue_baker",
  "title": { "zh_TW": "麵包師與強盜", "en": "The Baker and the Bandit" },
  "place": "village",
  "cast": {
    "leo":    { "actor": "@hero" },
    "baker":  { "actor": "folk_baker", "at": "post", "clip": "tied" },
    "bandit": { "actor": "mon_bandit", "at": "left" }
  },
  "marks": { "post": [1.2, 0, -1.0], "left": [-2.0, 0, -1.4], "front": [-0.4, 0, 0.8] },
  "steps": [
    { "id": "threat", "end": "press",
      "camera": [ { "at": 0, "shot": "low", "of": ["bandit", "baker"], "cut": true } ],
      "actors": [
        { "at": 0,    "who": "bandit", "do": "walk", "to": "post", "stop": 1.1 },
        { "at": 1600, "who": "bandit", "do": "clip", "clip": "threaten" },
        { "at": 1600, "who": "baker",  "do": "clip", "clip": "scared" }
      ],
      "words":  [ { "at": 1500, "who": "bandit", "text": { "zh_TW": "要麵包，還是要耳朵？選一個。", "en": "Bread or your ears. Choose." } } ],
      "sounds": [ { "at": 1700, "sound": "sfx.blade_draw" } ] },
    { "id": "fight", "end": "fight", "monsters": ["bandit"] },
    { "id": "free",  "end": "press",
      "story": [ { "at": 0, "type": "rescue", "npc": "baker" } ] }
  ],
  "uses": { "actors": ["folk_baker", "mon_bandit"], "places": ["village"], "effects": [], "sounds": ["sfx.blade_draw"], "music": [] }
}
```

The names in this example (`threaten`, `sfx.blade_draw`) show the idea; some do not exist yet.

### 5.4 The resources, kept automatically

- You never write `uses`. The editor makes it on every save from what the steps really use.
- **It holds names, not copies.** The baker's model is in five scenes but stored once, so a better model changes all five.
- **The game reads it** when the floor is entered and loads those files while the player walks, so the scene starts without a pause. The web
  version downloads exactly these files with the floor, and checks them again as the scene starts ([engine 26](../engine/26_WEB_DOWNLOAD_ON_DEMAND.md) §3).
- **The editor shows a missing thing in red.** A test checks every scene: names that do not exist, a list that is out of date, a line without
  Chinese or English.

## 6. The editor

`Editor\CinematicEditor.cmd`, a window of its own. The event editor opens a scene with one click.

```
┌ Scenes ────────┬ The real game ─────────────────────────┬ Selected ───────────┐
│ Chapter 1      │                                        │ Shot: low           │
│  ▸ Night raid  │        [bandit]                        │ Of: bandit, baker   │
│  ▸ Baker     ● │                    [baker]             │ Side ───●──         │
│  ▸ Healer      │                                        │ Height ●─────       │
│ Chapter 2      │   "Bread or your ears. Choose."   ▼    │ Lens  ──●───        │
│                │ [Free camera] [Take this view]         │ [Cut] [Glide]       │
│ Cast           │ [Wide screen] [Phone upright] [zh][en] │                     │
│  leo           ├────────────────────────────────────────┴─────────────────────┤
│  baker         │ ◀ 1 Seen │ 2 The threat │ 3 The hero │ 4 Answer │ Fight │ 6 ▶ │
│  bandit        │ ▶ ❚❚ 1.8 s   0s       1s       2s       3s       4s          │
│  + add         │ camera       [low ─────────────────────────────]             │
│                │ bandit       [walk ───────][threaten ──────────]             │
│ Uses  3 ok     │ baker        [tied ───────][scared ────────────]             │
│       1 missing│ words                 [Bandit: Bread or ... ───]  ▼ key      │
└────────────────┴──────────────────────────────────────────────────────────────┘
```

**How you make a scene:**

1. **New scene:** from a template (rescue, talk, boss arrives, two people meet) or empty. Pick the place.
2. **Cast:** pick villagers and monsters from a list with pictures, and drag them to their marks in the view.
3. **Steps:** add them and say how each ends.
4. **Time line:** drag animations, words, effects and sounds onto the tracks; drag their edges to change their times.
5. **Camera:** pick a shot and its people, or fly the camera with the mouse and press **Take this view**.
6. **Watch:** play from any step, at any speed, wide or upright, in Chinese or English.
7. **Save** (Ctrl+S): with undo, and a backup as the other editors make. The game reads it at its next start.

**The view is the real game** (the battle editor's `cBgfxViewport` already runs it, with pause, speed and start from a scenario), so nothing
has to be drawn twice. The window uses Qt and the look, languages and backups of the other editors (`tools/studio_common`).

## 7. In the game

- **What starts a scene:** a new story action `cinematic` `{scene}`. Every way an event starts today works: stepping on it, talking, beating a
  monster, New Game, a boss's floor. New: coming within some tiles of it.
- **The picture:** the panels hide and two black bars slide in. On an upright phone the bars are thin, so the picture stays big.
- **Subtitles:** the speaker's name in their colour, two lines at most, the letters large enough on a phone.
- **Skip:** hold Esc, B or the skip button for 0.8 s. All story actions left are done in their order, up to the next choice or fight.
- **A fight lost** is lost like any other. When the player comes back, the scene starts at the step marked `again`, just before the fight.
- **Saving waits** until the scene is over. Leaving the game in the middle of a scene plays it again from its start.
- **Story actions run exactly once,** also when a scene is skipped or the player presses fast.
- **Auto-play, replays and 3D figures switched off:** no show. The words come as today's talk pages, and the results are the same.
- **Sound** goes through the game's `Audio`, so a run in the background stays silent. An effect or sound an actor starts belongs to that actor
  and ends with them, as in battle.
- **"Reduce effects"** turns shaking and slow motion down.

## 8. The acting that is missing

Each set is shared, so one new animation serves every villager or every monster:

| Set | To make first | Later |
|---|---|---|
| Villagers (21) | `tied`, `scared`, `run`, `fall`, `get_up`, `cheer`, `wave` | `cry`, `hug`, `sit`, `point` |
| Monsters (117) | `walk`, `threaten`, `laugh`, `look_round` | `carry`, `run_away` |
| Hero | `talk`, `point`, `kneel` (cuts the rope), `block` | `hug`, `sit`, `look_up` |

They are made by the scripts that made today's (`folk_poses.py`, `boss_poses.py`, `hero_poses.py`), so they cost work but no new tool. **Monsters
without legs** (slimes, bats, ghosts) need care: `walk` has to look like hopping or floating on them.

**No 3D figure yet:** Kai, Princess Liora, Sir Wobbles, the shepherd girl, the clerk, the Collectors' soldiers and captain. Vorkath, Grey Mask
and the parents have one (Grey Mask's is still the Chronoknight's).

## 9. The scenes

**Built 2026-12-31 (the owner: "all and make ending a cut scene too"):** every rescue, the choice at the Star, and the eight endings of the two
stories. Not yet: the big moments at the end of this section.

### 9.1 The rescues

All are in `cinematics/chNN/`. Losing a fight puts the player back in the scene just before it.

| Floor | Scene | Danger | What happens |
|---|---|---|---|
| F01 | `c1_rescue_tobi` | slime | it sniffs at his barrel. The first small fight |
| F02 | `c1_rescue_blacksmith` | skeleton guard | the key jams; he bends the bars himself while the hero fights |
| F03 | `c1_rescue_baker` | bandit | the example of §3 |
| F05 | `c1_rescue_healer` | thorn boar | it charges at her and her sheep; the hero jumps between |
| F09 | `c2_rescue_cartographer` | vine snake | hanging upside down, he still corrects his map |
| F11 | `c3_rescue_innkeeper` | kobold | it eats her stew. The right answer wins it over without a fight |
| F13 | `c3_rescue_scholar` | two living books | he scolds the books that bury him |
| F16 | `c4_rescue_dwarf` | mole miner | the ground breaks open beside him |
| F20 | `c4_rescue_archer` | bone archer | arrows fly from the dark; she can fire the last one |
| F23 | `c5_rescue_cells` | two guards | miller, weaver, fisherman, tailor. If the Slime King was freed, his army can do the fighting |
| F24 | `c5_rescue_mira` | none | she has nearly dug herself out with a spoon; Kai sees her |
| F28 | `c6_rescue_children` | none | quiet: three crystal cradles to break, gently |

### 9.2 The Star and the endings

The scene of an ending plays first, then its page of text as before.

| Ending | Scene | Where |
|---|---|---|
| The choice (F35) | `ch07/c7_star` | before the Star, with Liora |
| Home (`e_home`) | `ch07/end_home` | the village: his parents, Kai, Liora |
| The Avenger (`e_avenger`) | `ch07/end_avenger` | under the scorched oak; his mother comes |
| The God (`e_god`) | `ch07/end_god` | the throne; Liora leaves alone |
| The secret one (`e_secret`) | `ch07/end_secret` | the feast, with everybody |
| Ten Years Later: best (`e_l_best`) | `later/end_best` | the boy comes home |
| Whole (`e_l_whole`) | `later/end_whole` | puddles on the way home, with Nia |
| Lamplighter (`e_l_lamplighter`) | `later/end_lamplighter` | the Star Festival; everybody waves to him |
| Ashes (`e_l_ashes`) | `later/end_ashes` | dinner; he has forgotten everything |

**The village in these scenes is the player's own:** a house not built yet (docs/gameplay/53) is still a ruin there. The 15 endings of the old
story have no scene.

### 9.3 What starts a scene, and what is new in the file

| Where | Field | Does |
|---|---|---|
| An NPC's line (`npcs/*.json`) | `"scene": "ch01/c1_rescue_tobi"` | plays the scene instead of the talk. `"dialogue"` stays: auto-play and replays use it |
| An ending (`story/endings.json`) | `"scene"` | plays before the ending's page |
| An event | the action `cinematic` | as before |
| A step or an answer | `"requires"` | left out unless its condition holds (the slime army of F23) |
| A step | `"next": "end"` | the scene ends there |
| A cast entry, or a cue `"do": "tilt"` | `"tilt"` | leans or lays somebody down, in degrees: lying in a cradle, hanging upside down |

The Cinematic Editor has a form for `tilt`; `"requires"` is written in the file.

### 9.4 Still to make

| Scene | Where | Priority |
|---|---|---|
| The night raid: the village burns, the parents are taken | New Game | high: the first thing a player sees |
| Grey Mask on the stairs | F05 | high |
| Kai caught in the snare | F10 | middle |
| The unmasking and the choice | F25 | high |
| The parents found | F30 | high |
| Vorkath's truth | F33 | middle |

**The other talks** stay talks. In step C6 they get a simple automatic staging: both people in 3D, the camera on whoever speaks. No
scene has to be made for them.

## 10. The code

New objects in `src/core/game/systems/cinema/`, by the project's rules (made once, data in, events out, a test each):

| Object | Does |
|---|---|
| `cSceneBook` | reads and writes the files, works out `uses`, finds mistakes |
| `cScenePlayer` | the steps and their time: what is due now, waiting, skipping. No drawing |
| `cSceneCamera` | from a shot and where its people stand to the camera |
| `cSceneCast` | the 3D figures (`cActor3D`): walking, turning, looking, their effects |
| `cSceneScreen` | bars, subtitles, answers, the key mark (RmlUi: `cinema.rml`) |
| `cCinemaSystem` | puts them together; tells the story, the battle and the sound through events |

**Changed:** the host (`session_render.cpp`) shows a battle place without a fight, and keeps it as the fight begins; the battle takes monsters from
the story and says who won; the walking view gives the camera away; the event editor knows `cinematic`.

**Tests:** units for the book, the player (every way a step ends; skipping gives the same result as watching) and the camera (everybody named
is in the picture, wide and upright); a data test for all scenes; a scenario for each rescue. Rules for them go into `tools/test_select.py`.

## 11. The steps

| Step | What | Done when |
|---|---|---|
| **C1** The player | The file, steps, shots, subtitles, keys, choices, skip, the fight from the story. The baker's scene written by hand with today's animations | the baker is rescued from start to end in the game |
| **C2** The example | The missing animations of §8's first column, the swipe, light, sound, music: the baker's scene finished | **you judge it: is this the story you want?** |
| **C3** The editor | Everything of §6, tried by changing the baker's scene in it | you can make a small scene without touching a file |
| **C4** Chapter 1 | The night raid, Tobi, the blacksmith, the healer, Grey Mask, made in the editor | chapter 1 played from New Game to its boss |
| **C5** The big moments | F25, F30, F35 and the endings; the missing 3D figures | the main story has its scenes |
| **C6** The rest | The other rescues; automatic staging for the ordinary talks | no rescue is only a talk |
| **C7** Later | Voices, if you want them; the web version, when you ask | – |

C2 comes before the editor on purpose: if the look has to change, it changes before the editor is built round it.

## 12. Risks

| Risk | Answer |
|---|---|
| The figures look stiff up close | §4's rule on faces, signs and sound; C2 shows it early, in one scene |
| A floor's passage is one tile wide: no room for three people and a camera | the floor only for the first shot, then a battle place (Q305) |
| One set of animations on 117 different monsters | check the monsters of the scenes, not all; an animation of their own where it looks wrong |
| Scenes get boring the second time | hold to skip, always |
| More fights change the balance | measure chapter 1 again with auto-play after C4 |
| Slow on a phone | at most 5 figures in a scene until it is measured |

## 13. Questions

Also in [13_OPEN_DECISIONS.md](../project/13_OPEN_DECISIONS.md). Decided by the owner (2026-12-27): the baker on F03 is the example (Q304), and it is
built now with the editor (Q309). For the four below, the baker's scene uses "Yours"; they still wait for your answer.

| Question | Default | Yours | Answer |
|---|---|---|---|
| **Q305** Where does a rescue scene play? | on the floor only | The first shot on the floor, then the battle place of that floor's look: made for near cameras, and the fight begins there without a break |  |
| **Q306** Does every rescue have a fight? | every one | Most. Some by an answer, a chase or a trick, so they do not repeat (§9) |  |
| **Q307** Are the lines spoken? | subtitles only | Subtitles and short sounds first (a laugh, a gasp). Voices later, for the big moments, with the speech tool we have; the time line has their place already |  |
| **Q308** May the player skip a scene never seen before? | yes, by holding a key | Yes |  |

## 14. What is built, and what is not (2026-12-27)

**To see it:** walk to the baker on F03, or open the blacksmith's cage on F02 with the key. **To change it:** `Editor\CinematicEditor.cmd`, scene `ch01/c1_rescue_baker`; the game reads the file at its
next start.

| | Plan | Now |
|---|---|---|
| Start | within three tiles | on stepping onto the event's tile, as every event |
| The blow (step 5) | a swipe | a key, click or tap in time |
| Words | subtitles, bubbles, titles | subtitles, and signs over the heads |
| The camera and walls | stays out of walls | not checked: look at each shot in the editor, wide and upright |
| Marks | dragged in the view | numbers in the form |
| Templates, pictures of the cast | yes | no: duplicate a scene, pick names from a list |
| Opening a scene from the event editor | one click | not yet |
| Auto-play and replays | the words as talk pages | the event's old talk, same results |
| Web | later | built 2026-12-27, when the owner asked |
| Android | later | not built |

**After the first look at the pictures (2026-12-27):** the baker is tied to a post with a rope, the bandit has a knife (also in his fights elsewhere), both
are seen on the floor in the first shot, the hero comes in from the side so the blow can be seen, and he puts his sword away after the fight. For this
an actor's cue can show or hide one thing somebody carries (`"do": "hide", "part": "weapon"`), a cast entry can be a thing (`prop_post`), and a cast
entry's `tile` puts it on the floor. The rope, the post and the knife are made by `tools/model3d/make_scene_props.py`; the rope fits the baker only, in the
animations `tied` and `struggle`.

**Files:** `src/core/game/systems/cinema/` (the player), `src/editor/src/cined/` (the editor), `assets/data/cinematics/` (the scenes).
**Tests:** `unit.scene_player_test` checks every scene file, `scenario.cinematic_baker` wins the fight, `scenario.cinematic_baker_lost` loses it,
`cinematic_editor.selftest` and `smoke.cinematic_editor` try the editor.
