# Controls: keyboard, gamepad, touch

Built 2026-12-27 (Windows). The owner asked for a settings menu for the controls: playable with a gamepad, the keyboard's
keys can be set, playable by touch; and a choice of the camera's swipe direction, the opposite of the old one by default.

## 1. The Controls screen

Opened from the player menu's **System > Controls**, or the title's **Settings > Controls**. Each action is a row with two
cells: its keyboard keys and its gamepad buttons.

- **Change a key:** pick a cell (click, tap, Enter or A), then press the new key or button. Esc or tapping Cancel leaves it as it was.
- **A key already used** in the same place changes sides: the other action gets the old key. Nothing is left without a key.
- **Fixed keys** (the arrow keys, Enter, Esc, the gamepad's cross and Menu button) stay with their actions, so nobody locks
  themselves out.
- **Swiping left / right turns the camera:** default or reversed. The new default is the opposite of the old one. It turns the camera in
  the 3D town, the only place where a swipe turns it.
- **Arrows on the screen:** automatic (in first person, as before), always shown (also from above) or hidden.
- **Reset everything to default** puts every key and choice back.

Everything is saved at once in `settings.json` (`"controls"`, `"touchPad"`, `"swipeReversed"`).

## 2. The default keys

| Action | Keyboard | Gamepad |
|---|---|---|
| Walk | arrows, W A S D, numpad 8 2 4 6 | cross or left stick |
| Turn left / right | Q / E, numpad 7 / 9 | LB / RB, right stick |
| Camera near or far | G, numpad 5 | Y |
| Map on half the screen | M | X |
| Guard | F | X |
| Ultimate | G | Y |
| Active skill | H | LB |
| Confirm | Enter, Space | A |
| Back, menu | Esc | B, Menu |
| In the player menu: a weapon's details (not changeable) | F | X |
| Status | C | LT |
| Bag | I | RT |
| Shop | B | |
| Floors | Tab | View |

Walking and battle may share a key; the others are the same everywhere. In a screen that has only buttons to touch, the
right stick moves a pointer and A clicks.

## 3. The battle's plays with keys

The plays are made for a finger. `cKeyFinger` turns keys into that finger's moves, so hits are judged by the same rules.

| Play | Keys or gamepad |
|---|---|
| A direction to swipe | that direction; two together make a slant |
| A shape to draw | confirm draws the one asked for |
| Tap, mash | confirm |
| A shape to trace | confirm goes to the next corner |
| Spots to tap in order | the directions move a ring between them, confirm taps |
| Bow | hold confirm to pull, steer with the directions, let go to shoot |
| Circles round a ring | turn the stick, or press the directions one after another |

While the hero steps between danger cells, the directions move him.

## 4. Settings and code

- `assets/data/keymap.json`: the defaults (`walk`, `battle`, `always`, `menu`), `fixed`, and `labels`, how a key is written on the screen.
- `cControls` (`systems/ui/controls.h`): who has which key. `cControlsScreen` (`controls_screen.h`): the screen.
  `cKeyFinger` (`systems/plays/key_finger.h`). The window side: `session_controls.cpp`, `app_gamepad.cpp`.
- Tests: `unit.controls_test`, `unit.key_finger_test`, `scenario.controls_menu` (a key changed and saved),
  `scenario.battle_gamepad` (a fight with the gamepad's keys). A scenario can expect `"controls": {"map": ["c"]}`.
- **Not tried yet:** a real gamepad (the tests send its keys), and the web and Android versions.
