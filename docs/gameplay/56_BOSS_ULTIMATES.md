# 56. The bosses' ultimates (built 2027-01-01)

**Status: built on Windows, not on the web, not yet played by a person.**

The owner (2027-01-01): the bosses' moves are too fixed; each boss needs its own ultimate with its own animation, effects and
name, and the camera must move like in a film when it is used.

## 1. What the player sees

1. The dodge: a small game of the ultimate's own, in the place of the danger cells ([57](57_DODGE_GAMES.md)).
2. **The show, 3.4 s.** The banner "必殺技！" types the attack's name for 1.7 s. The boss plays a clip no other boss has, a sign of
   its own lights the ground, its effect gathers, and the camera cuts between two or three moving shots.
3. **The hit, at 2.6 s.** The fight waits until then. The effect strikes the hero's place, whether the hero dodged or not.
4. The camera goes back to the fight in 0.45 s.

**When it comes:**

- A boss with an introduction opens the fight with it.
- It comes once for sure when the boss has 45 % of its HP or less.
- Otherwise it is one of the boss's moves, chosen by weight, and never twice in a row.

**"Reduce effects"** in the settings replaces the flying camera with a small zoom. The time is the same.

## 2. The ultimates

54 ultimates, one row each. Chapter bosses have more than one.

| Boss | Ultimate | Move | Camera |
|---|---|---|---|
| Stone Golem | Thousand-Stone Fist | `ult_golem` | `creep` |
| Vorkath | Demon Lord's Crimson Maelstrom | `ult_demonlord` | `crane` |
| Hivebear | Ten Thousand Stings | `ult_hivebear` | `orbit` |
| Fungolem | Great Spore Burst | `ult_fungolem` | `pullback` |
| Cragtortle | Crystal Shell Cyclone | `ult_cragtortle` | `skim` |
| The Sleeping Colossus | Rise from the Deep Earth | `ult_buried_colossus` | `below` |
| Grimoox | Reading of the Forbidden Book | `ult_grimoox` | `whip` |
| Grimoire Warden | Final Chapter: The Archive Charge | `ult_grimoox_warden` | `skim` |
| Gravewarden | Soulfire of the Grave | `ult_gravewarden` | `creep` |
| Hearthound | Hearthfire Pounce | `ult_hearthound` | `chase` |
| Sphinxie | The Last Riddle | `ult_sphinxie` | `hero_eye` |
| Glacibear | Claws of the Deep Winter | `ult_glacibear` | `orbit` |
| Astrowl | The Stars Come Down | `ult_astrowl` | `skyfall` |
| Chronoknight | The Thrust Between Seconds | `ult_chronoknight` | `spiral` |
| Grey Mask | The Grey Curtain Call | `ult_grey_mask` | `whip` |
| The Slime King | The King's Great Squash | `ult_slime_king` | `dive` |
| The Bat Matron | Swarm of the Blood Moon | `ult_bat_matron` | `behind` |
| The Skeleton Scholar | The Last Lecture | `ult_skeleton_scholar` | `pullback` |
| The Wraith Choir | Chorus of the Departed | `ult_wraith_choir` | `spiral` |
| The Twin Golem | Twin Crash of Fire and Ice | `ult_twin_golem` | `between` |
| The Traitor Captain | Oathbreaker's Cross | `ult_traitor_captain` | `chase` |
| The Bell Warden | The Knell That Echoes | `ult_bell_warden` | `crane` |
| Qingxiao, the Inner Demon | Inner Demon: Qingxiao's Flash | `ult_inner_qingxiao` | `duel` |
| Masked Cutpurse | Gamble of a Thousand Faces | `ult_masked_cutpurse` | `whip (mirrored)` |
| Dune Seer | Eye of the Quicksand | `ult_dune_seer` | `between` |
| Night Mirage | Twin Shadows of the Night | `ult_night_mirage` | `duel` |
| Tithemaw | The Maw That Takes Its Tithe | `ult_tithemaw` | `chase` |
| Rustjaw Warden | Rusted Jaws, Grinding | `ult_rustjaw` | `below` |
| Usurper Maul | The Usurper's Fall | `ult_usurper_maul` | `dive` |
| Vorkath, Young | Oath of Young Lightning | `ult_young_vorkath` | `hero_eye` |
| The Hollow God, Whole | Embrace of the Hollow | `ult_hollow_true` | `void` |
| Gearjaw Sentinel | Bolt Barrage | `gearjaw_barrage` | `skim` |
| Gearjaw Sentinel | Furnace Volley | `gearjaw_overheat` | `creep` |
| Thornveil Knight | Bramble Verdict | `thornveil_bramble` | `duel` |
| Thornveil Knight | Cage of Thorns | `thornveil_cage` | `orbit (mirrored)` |
| Hexwhisker | Liar's Masque | `hexwhisker_masque` | `spiral` |
| Hexwhisker | Mirror Hex | `hexwhisker_mirror` | `between` |
| Cragmaul | Rockfall Quake | `cragmaul_quake` | `dive` |
| Cragmaul | Rockfall | `cragmaul_rockfall` | `skyfall` |
| Hoardmaw | Gold Avalanche | `hoardmaw_avalanche` | `below` |
| Hoardmaw | Rain of Gold | `hoardmaw_goldrain` | `skyfall` |
| The Sanctum Warden | Judgement of the Sanctum | `sanctum_judgement` | `crane` |
| The Sanctum Warden | Falling Stars | `sanctum_starfall` | `skyfall (mirrored)` |
| Vorkath, the Sorcerer King | The King's Decree | `vorkath_decree` | `behind` |
| Vorkath, the Sorcerer King / Vorkath, Young | Elemental Cataclysm | `vorkath_cataclysm` | `spiral` |
| The Hollow God | The Silence Falls | `hollow_silence` | `void` |
| The Hollow God / The Hollow God, Whole | Devour | `hollow_devour` | `behind` |
| The Hollow God / The Hollow God, Whole | The End of All Things | `hollow_end` | `void (mirrored)` |
| The Night of the Fire | Wall of Fire | `fire_night_wall` | `pullback` |
| The Night of the Fire | The Bell and the Blaze | `fire_night_bell` | `creep` |
| The Faceless Captain | Faceless Verdict | `faceless_verdict` | `duel` |
| The Faceless Captain | Too Late | `faceless_too_late` | `chase` |
| The Boy in the Star | Same as Last Time | `boy_last_time` | `hero_eye` |
| The Boy in the Star | Ten Years Alone | `boy_alone` | `void` |

The two moves of the Boy in the Star use the hero's own clips, because he looks like the hero.

## 3. The files

| File | What is in it |
|---|---|
| `assets/data/boss_ultimates.json` | `hitMs`, `ms`, the 16 `cameras` and, for each move, its clip, camera, light, effects and sounds |
| `assets/media/actors3d/boss_ult_clips.glb` | the 52 clips; every `boss_lord` in `actors3d.json` adds them with `"moreClips"` |
| `assets/media/fx/ultimates.particle`, `assets/media/atlas/ultimate.*` | the effects and their 43 pictures |
| `assets/data/moves.json`, `text.json`, `enemies.json` | the move's numbers, its name, and which boss has it |

**A camera shot:** `at` (ms), `on` (0 the boss, 1 the hero), `from` / `to` (degrees round it, metres away, metres up, for a boss 3 m
tall), `look` / `lookTo` (0 the boss to 1 the hero, share of the height) and `fov`. 28° is straight from the front of the stage.

## 4. To change or add one

1. The camera: change the numbers in `"cameras"`. Nothing else is needed.
2. The rest of an ultimate is a row in `tools/battle3d/ultimates.py`: gather and blow, camera, effect, two colours, sign, sounds.
3. Run `python tools/battle3d/ultimates.py`, then `python tools/battle3d/make_ultimate_fx.py`.
4. New poses go in `tools/model3d/ultimate_poses.py`, then `make_actors_3d.py boss`. New pictures: `tools/atlas/make_ultimate_sprites.py`.

## 5. The code and the tests

- `cUltimateShow` (`systems/battle/ultimate_show.h`) keeps the time, the cues and the camera, and knows nothing of the game.
  `battle_system_ultimate.cpp` starts it and answers it.
- `unit.ultimate_show_test`: every ultimate has its own clip and real effects, and no camera stands in a fighter, behind the hero's
  back or too near the hit. `scenario.battle_boss_ultimate`: a boss opens with its own.
- The effects belong to the boss and stop when it dies.

## 6. Not checked yet

- **Balance.** The opener now does the ultimate's damage (most 1.5 times a normal attack; the shared opener did 1.2), and the ultimate at low HP is
  new. Auto-play has not been run again.
- **The web.** The effects are in the fight's download list (`web_parts.json`); no web build was made.
- On a tall phone screen, low cameras can show where the painted sky ends.
