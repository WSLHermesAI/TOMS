# 57. Dodging an ultimate: three small games (built 2027-01-01)

**Status: built on Windows, not on the web, not yet played by a person.**

The owner (2027-01-01): every monster has its own special move now, but all are dodged the same way. There should be different
ways: tapping fast over 30 times, drawing the star, or a small game where the hero runs behind a rock to avoid the magic.

## 1. What the player sees

A boss's ultimate ([56](56_BOSS_ULTIMATES.md)) has a small game in the place of the danger cells. The fight waits while it is played.
The words are on the screen for 1.3 s before the time runs.

| Game | For | What to do | Keys and gamepad |
|---|---|---|---|
| **Tap fast** | crushing blows | tap anywhere, 45 to 54 times; a shield grows | confirm, or the guard button |
| **Trace** | spells | draw the sign through its numbered corners, in one stroke or several; some spells have two or three signs | confirm: the next corner |
| **Hide** | magic thrown from afar | tap a rock, or hold left or right, and he runs behind it. Each wave breaks the rock that sheltered him, so he needs another one. The last wave is the ultimate itself | left, right, or the stick |

"Draw the 5 stars" was read as the five-pointed star. Eleven of the ultimates use it, one of them twice.

**The result:**

- Done: dodged, no damage.
- **Tap, trace:** not finished in time: the part that was done takes up to 55 % off.
- **Hide:** the two first waves are a quarter of the damage each, the ultimate itself is half. Only the ones that hit him count. They are
  taken together, when the ultimate lands.

Then the ultimate comes at once with its name and its show. In "hide" he stands behind his last rock in the show, and the rock breaks.

**Harder since 2027-01-02 (the owner):** half more taps in the same time, and half the time between the waves. He runs faster (5.5 m a second,
before 3.6), or the rocks could not be reached: the longest run takes about 0.7 s of a wave's 1.15 to 1.35 s.

**Still the lit cells:** the bosses' other special attacks (`boss_near`, `boss_line`) and the Thicketoad's, which the tutorial teaches.

## 2. Which ultimate has which

| Ultimate | Move | Game | How much |
|---|---|---|---|
| Thousand-Stone Fist | `ult_golem` | Tap fast | 45 taps in 7 s |
| Crystal Shell Cyclone | `ult_cragtortle` | Tap fast | 45 taps in 7 s |
| Rise from the Deep Earth | `ult_buried_colossus` | Tap fast | 51 taps in 7.5 s |
| Hearthfire Pounce | `ult_hearthound` | Tap fast | 45 taps in 7 s |
| Claws of the Deep Winter | `ult_glacibear` | Tap fast | 48 taps in 7 s |
| The King's Great Squash | `ult_slime_king` | Tap fast | 45 taps in 7 s |
| Twin Crash of Fire and Ice | `ult_twin_golem` | Tap fast | 51 taps in 7.5 s |
| Oathbreaker's Cross | `ult_traitor_captain` | Tap fast | 48 taps in 7 s |
| The Maw That Takes Its Tithe | `ult_tithemaw` | Tap fast | 48 taps in 7 s |
| Rusted Jaws, Grinding | `ult_rustjaw` | Tap fast | 45 taps in 7 s |
| The Usurper's Fall | `ult_usurper_maul` | Tap fast | 51 taps in 7.5 s |
| Furnace Volley | `gearjaw_overheat` | Tap fast | 45 taps in 7 s |
| Bramble Verdict | `thornveil_bramble` | Tap fast | 45 taps in 7 s |
| Rockfall Quake | `cragmaul_quake` | Tap fast | 48 taps in 7 s |
| Gold Avalanche | `hoardmaw_avalanche` | Tap fast | 48 taps in 7 s |
| Devour | `hollow_devour` | Tap fast | 54 taps in 7.5 s |
| The Bell and the Blaze | `fire_night_bell` | Tap fast | 48 taps in 7 s |
| Faceless Verdict | `faceless_verdict` | Tap fast | 51 taps in 7 s |
| Demon Lord's Crimson Maelstrom | `ult_demonlord` | Trace | five-pointed star, triangle; 9.5 s |
| Reading of the Forbidden Book | `ult_grimoox` | Trace | five-pointed star; 7.5 s |
| Final Chapter: The Archive Charge | `ult_grimoox_warden` | Trace | diamond, five-pointed star; 9.5 s |
| The Last Riddle | `ult_sphinxie` | Trace | triangle, square, diamond; 9.5 s |
| The Stars Come Down | `ult_astrowl` | Trace | five-pointed star; 7 s |
| The Thrust Between Seconds | `ult_chronoknight` | Trace | circle, bolt; 9 s |
| The Last Lecture | `ult_skeleton_scholar` | Trace | triangle, five-pointed star; 9.5 s |
| Chorus of the Departed | `ult_wraith_choir` | Trace | moon, snake; 9 s |
| Inner Demon: Qingxiao's Flash | `ult_inner_qingxiao` | Trace | six-pointed star; 8.5 s |
| Twin Shadows of the Night | `ult_night_mirage` | Trace | moon, bolt; 8.5 s |
| Embrace of the Hollow | `ult_hollow_true` | Trace | six-pointed star, five-pointed star; 11.5 s |
| Cage of Thorns | `thornveil_cage` | Trace | square, diamond; 8.5 s |
| Mirror Hex | `hexwhisker_mirror` | Trace | five-pointed star; 7 s |
| Falling Stars | `sanctum_starfall` | Trace | five-pointed star, five-pointed star; 10.5 s |
| Elemental Cataclysm | `vorkath_cataclysm` | Trace | bolt, diamond, five-pointed star; 11.5 s |
| The Silence Falls | `hollow_silence` | Trace | circle, five-pointed star; 10.5 s |
| Too Late | `faceless_too_late` | Trace | circle, six-pointed star; 11 s |
| Same as Last Time | `boy_last_time` | Trace | moon, five-pointed star; 9.5 s |
| Ten Thousand Stings | `ult_hivebear` | Hide | 3 waves, 1.35 s each |
| Great Spore Burst | `ult_fungolem` | Hide | 3 waves, 1.35 s each |
| Soulfire of the Grave | `ult_gravewarden` | Hide | 3 waves, 1.3 s each |
| The Grey Curtain Call | `ult_grey_mask` | Hide | 3 waves, 1.25 s each |
| Swarm of the Blood Moon | `ult_bat_matron` | Hide | 3 waves, 1.25 s each |
| The Knell That Echoes | `ult_bell_warden` | Hide | 3 waves, 1.25 s each |
| Gamble of a Thousand Faces | `ult_masked_cutpurse` | Hide | 3 waves, 1.35 s each |
| Eye of the Quicksand | `ult_dune_seer` | Hide | 3 waves, 1.3 s each |
| Oath of Young Lightning | `ult_young_vorkath` | Hide | 3 waves, 1.2 s each |
| Bolt Barrage | `gearjaw_barrage` | Hide | 3 waves, 1.35 s each |
| Liar's Masque | `hexwhisker_masque` | Hide | 3 waves, 1.3 s each |
| Rockfall | `cragmaul_rockfall` | Hide | 3 waves, 1.25 s each |
| Rain of Gold | `hoardmaw_goldrain` | Hide | 3 waves, 1.25 s each |
| Judgement of the Sanctum | `sanctum_judgement` | Hide | 3 waves, 1.2 s each |
| The King's Decree | `vorkath_decree` | Hide | 3 waves, 1.2 s each |
| The End of All Things | `hollow_end` | Hide | 3 waves, 1.15 s each |
| Wall of Fire | `fire_night_wall` | Hide | 3 waves, 1.3 s each |
| Ten Years Alone | `boy_alone` | Hide | 3 waves, 1.2 s each |

## 3. How to change one

- The table is `DODGES` in `tools/battle3d/ultimates.py`; `python tools/battle3d/ultimates.py` writes it to `assets/data/boss_ultimates.json`.
- `"dodgeRules"` in that file is written by hand: `readMs` (the words), `resultMs`, `failShare` (the damage left when it was nearly done),
  `runSpeed` (metres a second), `cover` (metres to each side of a rock's middle).
- A sign is any shape of `f_ShapeCorners` (`src/core/game/systems/plays/gesture.cpp`).
- The rocks are `prop_cover_rock_a/b/c` in `actors3d.json`, made by `tools/model3d/make_cover_rocks.py` from the scanned rocks of the battle places.

## 4. The code

| File | What |
|---|---|
| `systems/battle/dodge_game.h`, `.cpp` | `cDodgeGame`: the rules of the three games, pure logic |
| `systems/battle/dodge_game_ui.cpp` | its marks on the screen |
| `systems/battle/battle_system/battle_system_dodge.cpp` | the fight's side: the start, effects, sounds, rocks, camera, the end |
| `sBattleFoe::m_fDodgeShare` | the damage that is left, used as the ultimate lands (`f_ResolveEnemyClockFire`) |

Auto-play answers a game by its success rate, as it does a monster's attack beat. Before, it stepped off the cells. Balance was not run again.

Tests: `unit.dodge_game_test`, `scenario.battle_dodge_mash`, `scenario.battle_dodge_draw`, `scenario.battle_dodge_hide`.
