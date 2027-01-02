# 54. The twin daggers' attack: a bar of hints (built 2026-12-31)

**Status: built on Windows, not on the web, not yet played by a person.**

The owner (2026-12-31): each hint point gives a direction or just a click, at random; in the right timing the player draws the
direction or clicks, and the hero attacks right away; one failed hint stops the attack; each attack is a real animation on the
monster; a higher combo does more damage.

## 1. How it is played

1. Attack is chosen, the hero jumps to the monster, and the bar shows over him with its 4 to 6 hints.
2. A marker runs along the bar. It reaches the first hint after 1 s, then the next after 0.76 s, and each gap is 16 % shorter than
   the one before, never under 0.34 s (the owner, 2027-01-02: an even beat is boring, the longer the combo the harder).
3. As it reaches a hint, the hint turns gold:
   - **an arrow:** swipe that way (one of 8);
   - **a dot:** click, anywhere on the screen.
4. **Right and in time:** he cuts at once. A swipe counts as soon as the finger has gone 45 px; it need not lift.
5. **The wrong way, a click for an arrow, a swipe for a dot, or a hint let pass:** the attack stops there ("Combo broken").
   The cuts already made count. If it is the first hint, the attack misses.
6. **All of them right:** a big closing blow follows the last cut.

An answer before the hint turns gold does nothing, so a hand that is too quick loses nothing.

| Weapon level | 1–2 | 3–4 | 5 and up |
|---|---|---|---|
| Hints | 4 | 5 | 6 |

- **Timing:** a hint takes its answer from 0.19 s before the marker to 0.19 s after it, and DEX widens that. Within 0.075 s is
  perfect: that cut does 30 % more.
- **Keyboard and gamepad:** the directions swipe (two at once: a slant), confirm clicks.
- **A monster's attack in between:** the marker goes back, so the next hint is 1 s away again.

## 2. Damage

Each cut is worth half a first cut more than the one before it:

| Cut | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| Against the first | x1 | x1.5 | x2 | x2.5 | x3 | x3.5 |

The cuts together deal 80 % of a whole attack and the closing blow the rest, so a full row is about as strong as the daggers were
before. Stopping early costs the strongest cuts and the closing blow. A monster's guard and the charge count in every cut.

## 3. What is seen and heard

- Each cut has its own attack clip (four of them, in turn), its violet and crimson cut, and a white slash the way it was swiped.
- The swing's sound rises with each cut, and the count shows under the bar.

## 4. Data and code

- `weapon_play.json` `twin_daggers`: `"play": "hintBar"`; `hintBar` (`leadMs`, `stepMs`, `windowMs`, `perfectMs`, `tapShare`: the share
  of dots, 0.35); `comboDamage` (0.5); `answerShare` (0.8); `comboTiers` (clip, effect and feel of each cut).
- Any weapon can use it: give it `"play": "hintBar"`.
- `cHintBar` (`systems/plays/hint_bar.h`) keeps the hints, the marker and the judging, without the game. `cTouchPlay` owns one.
- The dots' pictures `tap_*.png` are drawn by `tools/art/make_cue_icons.py`.
- Tests: `unit.hint_bar_test`, `scenario.battle_daggers_combo`, `scenario.battle_daggers_stop`.
