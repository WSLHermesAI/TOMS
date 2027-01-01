# 12 — UI layout: landscape and portrait

> 中文版：[zh_TW/12_UI_LAYOUT.md](zh_TW/12_UI_LAYOUT.md)

**Status:** steps 1–3 built for the map, the HUD, the notices and the battle (2026-10-25), waiting for the owner's
review; the other 10 screens are next (§5).

## 1. The owner's decisions (2026-10-25)

| Question | Answer |
|---|---|
| Long phone screens (16:9, 20:9) | **Fill the screen, no black bars.** |
| When the orientation changes | **Live, any time**: turning the phone or resizing the window switches at once, in a battle too. |
| The portrait battle screen | **The monster on top, the player below it, the controls at the bottom** (for thumbs). |
| How to review | **Battle and HUD first**, screenshots in both orientations, then the other screens the same way. |

## 2. The canvas

Everything is laid out on a canvas of design pixels and scaled to the screen ([canvas.h](../../src/core/engine/canvas.h)):

- the **short side is always 768**, so text and buttons have the same size in either orientation;
- the **long side follows the screen's shape**, from 1024 (the 4:3 canvas the layouts were made for: a 4:3 window looks
  as it always did) up to 2048;
- a screen squarer than 4:3 or 3:4 gets the 4:3 or 3:4 canvas, with thin bars.

| Screen | Canvas |
|---|---|
| 4:3 window, iPad landscape | 1024 × 768 |
| 1920 × 1080 (16:9) | 1365 × 768 |
| phone 2400 × 1080, landscape | 1707 × 768 |
| phone 1080 × 2400, portrait | 768 × 1707 |
| iPad portrait (3:4) | 768 × 1024 |

`GameSession::fitCanvas` works it out every frame. When it changes, the renderer (`BgfxRenderer::kDesignW/H`), the UI
(`RmlUi::setDesignSize`: the documents lay out again and match their `@media` rules again) and the game
(`Game::canvasChanged`: the camera fits the new canvas at once) all follow it.

`--design=WxH` pins a canvas (letterboxed); `--design=default` pins the default one, as the screenshot tests do, so their reference images stay valid.
`--window=WxH` sets the desktop window's size (e.g. `--window=540x1200` to see a portrait phone); `--resize=FRAME:WxH`
resizes it at that frame. Checked 2026-10-25: a battle started at 1280 x 720 and turned to 540 x 1200 at frame 48
switches to the portrait layout in the same fight (and back), the fighters and the track's hint moving with it.

Android: `screenOrientation="fullSensor"`; the activity already handles a rotation itself (`configChanges`), so a turn
arrives as a resize.

Web: the page's "rotate your device" hint for portrait phones is gone (`src/game/web/shell.html`, 2026-10-25); the game
lays itself out for portrait instead.

`uiScale` (bigger UI objects on small screens, the web build on phones) stays as it was, on top of the canvas.

### 2.1 No design resolution in the code (2027-01-01)

The owner: "if any code has design resolution it should not hard code, it should get from a variable". The canvas changes with
the screen, so a number written for it is right on one screen only. The numbers stand in `canvas.h` and nowhere else.

| What is needed | Use |
|---|---|
| the size of the screen now | `toms::f_ScreenSize(renderer)` ([screen_size.h](../../src/core/engine/screen_size.h)) |
| the default canvas (before the start, in a unit test) | `toms::sCanvas{}`, `toms::g_fDefaultW` / `g_fDefaultH` |
| an auto-play run's or a replay's | `toms::g_oReplayCanvas` |
| the short side the UI is made for | `toms::g_uShortSide` |
| a script of the tests | `--design=default` |

- **A scenario run with `--scenario-test` is always on the default canvas**, by hand or as a test, whatever the window. Before, the
  test's script pinned it and a hand run followed the window, so clicks measured in one missed in the other. `--design=WxH` still wins.
- **A scripted click, or the start of a drag, off the canvas fails the scenario** and says so: it was written for another canvas.
- `lint.design_size` (`tools/naming/check_design_size.py`) fails on such a number in `src/`, `tools/` and the tests' scripts. A number
  that is something else (a window's first size) carries `// size-ok`.

## 3. The map

The zoom (`viewCols`, Settings) means "this many tiles across a 1024-wide canvas": a tile is `1024 / viewCols` design
pixels on **every** canvas, and the camera shows what fits ([camera.h](../../src/core/game/systems/camera.h)
`kZoomWidth`). A wide screen shows more columns, a portrait one fewer columns and more rows, with the same tile size.
The view's width counts part-tiles (a 768-wide canvas holds 9.75 tiles at the default zoom), so it scrolls to the
grid's real edge.

## 4. The screens

Each `.rcss` keeps its landscape rules and adds `@media (orientation: portrait)` blocks (RmlUi 6 matches
`orientation`, `min-height`, `max-width`, `aspect-ratio`, ...). Rules for laying out:

- **Landscape** is always 768 high, so rules anchored to the top keep working; only the width grows. A block that was
  placed for the 1024 canvas is placed from the centre (`left: 50%; margin-left: -250px` = x 262 on 1024), so a wide
  screen keeps it in the middle and the 1024 canvas is pixel-identical.
- **Portrait** is 768 wide: rows 40 px from each edge (688 px wide). What is tapped is anchored to the bottom
  (`bottom: ...`), what is read to the top.
- **The game never copies a UI position.** Where the game draws on a UI element (the battle's fighters, their particles
  and damage numbers, the attack track's hints), `GameUi::sync` reads the element's layout and tells the game
  (`Game::setBattleBoxes`, `setComboPointsOnScreen`).

| Screen | Landscape | Portrait | Status |
|---|---|---|---|
| Battle (`battle.rcss`) | the 700 px block, centred | fighters at the top; the clock, the attack, the defence and super anchored to the bottom. **A tall phone** (`min-height: 1300px`): the monster above the player, 180 px each. **A short portrait** (3:4): side by side, 134 px | built |
| HUD (`hud.rcss`) | unchanged; the act card centred | the title line wraps clear of the menu button; the story line on the bottom edge; the act card across the width | built |
| Notices (`overlay.rcss`) | unchanged | across the width, in the middle (the top holds the monster in a battle, the bottom its controls); the toast lower | built |
| A used item's toast (`#toast.good`) | green, the item and its new numbers: "HP 136/144 (+40)" (`systems/hero/item_said.h`; 2026-12-26), from the bag and in a fight | the same, a little lower | built |
| Player menu (`player.rcss`) | the 992 × 744 panel, centred; the confirm dialogs centred on any canvas | the panel fills the screen less 12 px; each page's two columns stacked (the list above, the detail below); Status: the stats at their own height, then the attributes (a short 3:4 screen: the stats scroll in 360 px). The lists (grid, events, system rows) are flex columns filling the height under their filters, which also stopped the Cards grid running out of the panel | built (2026-10-25) |
| Save / load (`saveload.rcss`) | the 800 px panel, centred on any canvas | 688 px, 40 px from each edge (2026-12-26: it ran off the right edge before); on a phone bigger cards, tabs and close button | built |
| Dialogue, store, stage select, dialogs, title, ending, mini-game | — | — | next |

### 4.1 A phone: bigger, by the `phone` class (2026-12-05)

The canvas is 768 on its short side on every device, so on a phone held sideways it is only about 7 cm tall: an 18 px
line is under 2 mm. The owner, 2026-12-05: the confirm dialog and the main screen "in the mobile is too small". On a
phone (Android, a phone's or tablet's browser, the desktop's `--phone`; `Game::f_IsPhone`) `GameUi` puts the class
`phone` on every document's body, and `body.phone` rules at the end of a `.rcss` give real sizes (no `transform: scale`:
scaled text is blurred). The desktop does not change.

| Screen | On a phone |
|---|---|
| Confirm boxes (`dialogs.rcss`, `title.rcss`, `saveload.rcss`, `player.rcss`, `main.rcss`) | about 1.35–1.6 times bigger: the question 38–40 px, the answers 72–80 px high; still in the middle, and they fit a portrait 768 |
| Main screen (`main.rcss`) | the hero, the money and the stamina 1.5 times; the buttons two columns down the right (portrait: two rows under the hero); the tower's bands wider (540 px) with 28 px names; "challenge the tower" 460 × 86; the subtitle hidden in landscape (room for the tower); the chapter list bigger, opaque, and it scrolls when it does not fit |
| First person's arrows | `stage3d.json` `pad` `phoneSize` (120 design px, against `size` 64); a held arrow keeps walking ([29](29_FIRST_PERSON_VIEW.md) §1) |

Seen on the desktop with `--phone --design=1707x768` (a 2400 × 1080 phone sideways) and `--design=768x1707`.

### 4.2 Important news is a dialog (2026-12-18)

The owner, 2026-12-18: "important message should popup as a dialog then user must click confirm to close the UI ... please
make important event or hint as a popup dialog". Before this, an item received or an event's words passed in the middle of
the screen for a few seconds and were easy to miss.

- **A dialog with OK** (Enter or the button; `dialogs.rml` `#notice`) for:
  - **Received** (獲得道具): a chest opened, with its gold and items in one dialog; an item an event or a person gives;
    an important item picked up (a story item, a chest key) with its description; the weapon chosen at the trial.
  - **Hint** (提示): a floor event's words (a whisper, a memory shard, a trap, a cache), an event's message, an event that
    cannot be done yet (its title and description).
  - **Progress** (進展): the floor's boss beaten and the stairs up open, the stairs' other events still to do, a gate
    opened, a quest started, ready or done, a person rescued, an event that happens by itself.
  - **Learned!** (學會了！): a spell learned at a new level, a skill an event unlocks.
- **Still a passing line:** small feedback, such as a stat +1, "not enough gold", a locked door or chest, an item given
  away, the spring, level up, and what a chapter gives at its start.
- **The door keys** (yellow, blue, red) say nothing: a tower has many, and the HUD counts them.
- Lines with the same title at the same moment join one dialog, a line each (at most 8). The dialog is as tall
  as its lines and sits **in the middle of the screen**, like every popup (the owner, 2026-12-21; it was at the bottom
  from 2026-12-19). No dim: the game stays in view around it, and a clear layer holds the clicks until OK.
- **One at a time:** a talk, a mini-game, a yes/no box or the store's "open" box that comes with a dialog waits until its
  OK, and so do the passing lines (`cOverlays::f_NewsOpen`, `f_TalkShown`; the scenario `notice_then_talk`).
  Dialogs come one after another: after a boss, for example, "Learned!", then "Progress", then the chest's dialog.
- A system asks for one on the game's bus (`toms::sAnnounce{title, line}`, `game_events.h`). The game queues it
  (`toms::f_Announce`, `systems/ui/announce.h`; unit test `unit.announce_test`). Auto-play closes it with Enter, like a
  player.

### 4.3 Text that can be read on every screen (2026-12-26)

The owner, 2026-12-26: "make sure the text is bigg enough for different resolution ... is any way to make text fit the
resolution? make it can easy to be readed by human".

- **The game's screens:** text of 22 px or less is written in `dp` in the `.rcss` files, and **none is under 17dp**. One dp is one
  design pixel times the text size of Settings > Graphics (x1, x1.15 or x1.3; [engine/27](../engine/27_GRAPHICS_OPTIONS.md)).
  New text of 22 or less is written the same way. The `body.phone` rules (§4.1) stay in `px`: they are real sizes already.
- **A box that holds dp text grows with it** (`min-height`, not `height`). Check a new screen at Extra large.
- **Sharp letters on Windows:** letters were drawn at the design size and then stretched, so they were blurred on a bigger
  screen. Now they are drawn at the screen's own size (`src/engine/src/rml_sharp_font.h`). The web already did this.
- **The debug windows (ImGui)**, "Debug: gameplay" among them: they had one fixed size on every screen. Now their text and
  buttons grow with the screen's short side (x1 at 768, x1.4 at 1080, x2.8 at 4K), times the text size
  (`src/core/engine/imgui_scale.h`). A window taller than the screen scrolls. The replay windows keep their own size.

## 5. Next

1. The owner reviews the battle, the HUD and the notices in both orientations and on a phone.
2. The other 10 screens, the same way.
3. Portrait screenshot tests, with reference images, once the layouts are approved.

Open for the review: on a tall phone the battle has empty space between the message and the controls (the fighters
could be bigger on 20:9, but not on 16:9 without meeting the controls).
