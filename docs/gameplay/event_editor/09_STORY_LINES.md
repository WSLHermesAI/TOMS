# 09 — Event categories, a file per event, and the story map (a plan)

中文：[../zh_TW/event_editor/09_STORY_LINES.md](../zh_TW/event_editor/09_STORY_LINES.md)

**Status:** agreed by the owner on 2026-12-23. Built the same day: the chapters' story lists (§7) **step 1, a file for each
event** (§6b), the story flow (§6c) and **step 2, the category list** (§6d). **Step 3, "Try it", is dropped** (the owner, 2026-12-23, Q248: no). Steps 4 and 5 wait for the owner's word. Every event with its categories:
[10_EVENT_CATEGORIES.md](10_EVENT_CATEGORIES.md).

## 1. The goal

Open the event editor, pick a category, and see its events; or see the main story, the side stories and everything that
makes the player stronger as one map.

## 2. The owner's answers (2026-12-23)

| Question | Answer | In the plan |
|---|---|---|
| Q232: 4 types? | More: an event has a **list of categories**, and picking one shows its events. Some events happen once and are hard to find for a check | §3: about 40 categories in 5 groups; "Easy to miss"; the **Try it** button (§5) |
| Q233: the first sorting? | Not enough: recheck every event | All rechecked, and agreed: [10](10_EVENT_CATEGORIES.md) |
| Q234: where is it written? | A file for each event? Or a binary database? Which is the best to change and maintain? | §4: a file for each event: agreed |
| Q235: the dungeon tower? | Yes, on the map and in the HTML wiki | §6, step 5 |
| Q236: replace the chapters' old lists? | Do it | Done (§7) |
| Q237: the words into the event's file? | Yes | Done (§6b) |
| Q238: retire the HTML event editor? | Yes | Done |
| Q239: the findings of §8? | Yes, but **remove** the events that do nothing and the ones on no floor, instead of giving them an action | Done: 59 removed (§8) |

## 3. Categories

Each event has a list, for example *Grey Mask on the Stairs* = `["main", "ending"]`, *The Whole Mirror* =
`["side", "liora", "upgrade", "ending", "easy_to_miss"]`. Five groups:

| Group | Categories | Who sets them |
|---|---|---|
| **Story** | main, side, and a name for each side story (Liora, Kai, Slime King, soldier, clerk, Pip, villagers, bell, elder, dungeon ...) | you, in the editor |
| **What it gives** | new weapon, upgrade, chest, shop, item, key, gold, heals, costs HP | the editor, from the event's actions |
| **What happens** | choice, rescue, quest, comic, changes the ending | the editor; you can add |
| **How it is found** | easy to miss, needs something first, by talking, by itself, beat a monster, random, can repeat | the editor |
| **To clean up** | on no floor, does nothing, old story, no Chinese text | the editor |

- The ones the editor works out are always right after an edit and need no typing. The ones you set are saved in the event.
- Pick two categories to narrow the list: *main* + *changes the ending* = the 8 big moments.
- A new category (a name, a colour, a group) is one line in `events/categories.json`, or a click in the editor. Today's
  `kind` stays: the map's icon and the log use it.
- Stories also have steps that are no event: 8 villagers are freed by talking to them (the blacksmith, Pip, the
  innkeeper ...). Their dialogue file gets the same list, so they show too.

## 4. Where events are kept: one file each

Before step 1, 214 events were in 21 files, and each event was in pieces: its actions in `pool_*.json`, its words in the one
`text.json` (469 KB, the whole game's text), its talk in `dialogue/`.

| | One file per event (**chosen**) | Many events in a file (before) | A binary database |
|---|---|---|---|
| Find and change one event | open its file; everything is there | search a long file, then `text.json` | only with a special program |
| See what changed, undo one event in Git | yes, by event | mixed with others | no: Git only sees "the file changed" |
| Two people (or you and Claude) at the same time | no conflict | conflicts | one of the two is lost |
| The tools and scripts, Claude | work as today | work as today | all must be rewritten |
| Speed | the same: all event files are about 65 KB | the same | faster only with many thousands of events |

So: **files for making the game, the editor as the "database" to look at them.** The editor gives what a database is good
at (search, filter, sort, change many at once), and the files stay readable. If the game ever has thousands of events, the
release build can pack them into one file by itself; nobody edits that one.

```
assets/data/events/
  categories.json                  the categories: name, colour, group
  ch01/ev_c1_hungry_soldier.json   one event
  ch01/ev_c1_greymask.json
  common/  dungeon/  weapons/  chests/
```

```json
{
  "eventId": "ev_c1_hungry_soldier",
  "kind": "choice",
  "categories": ["side", "soldier"],
  "title": { "zh_TW": "飢餓的士兵", "en": "The Hungry Soldier" },
  "text":  { "zh_TW": "別殺我……", "en": "..." },
  "actions": [ { "type": "startDialogue", "dialogue": "c1_soldier" } ]
}
```

- **The words move into the event** (Q237), so one event is one file. The talk stays in `dialogue/`: it is long, and
  several events can share one. The editor opens it with one click.
- **The order of a story** is the floor order. An event that must come after another says `"after": "ev_..."`.
- The ids do not change, so the maps and saved games keep working. A script moves everything, and a test compares the
  game's events before and after: they must be the same.
- `make_chests.py` and `make_weapon_unlocks.py` write the new files too.

## 5. In the editor

**The category list** (left side, first thing seen):

```
 Story                     Gives                  Found
 [Main 23] [Side 44]       [New weapon 6]         [Easy to miss 16]
 [Liora 7] [Kai 2]         [Upgrade 14]           [By talking 8]
 [Slime King 4] [Pip 4]    [Chest 14] [Shop 7]    [Random 3]
 --------------------------------------------------------------
 Main + Changes the ending: 8 events
 F05  Grey Mask on the Stairs      ending                  [Try it]
 F24  The Collectors' Captain      choice, ending, clerk   [Try it]
```

**Try it:** the game opens beside the event with everything it needs already done (the talks counted, the flags set, the
items in the bag). This is the answer to "happens once and hard to check": the scenario files can already start the game
in such a state, so the button writes one and runs it. Your saved games are not touched.

**The story map:** floors left to right; one thick line for the main story, a thin one for each side story, and four rows
for new weapons, upgrades, shops and chests:

```
            Chapter 1: Burning Village     Chapter 2: Forest Path        Chapter 3: Gate of Lies          ...
            F01     F02   F03  F04   F05   F06    F07 F08 F09     F10    F11   F12   F13    F14  F15
MAIN  ━━━━━━●━━━━━━━━━━━━━━━━━━━━━━━●━━★━━━●━━━━━━━━━━━━━━━━━━━━━━━━━★━━━●━━━━━●━━━━━━━━━━━●━━━━━★━━━  ...
            hairpin            GreyMask    scarf                         page1 page2       page3

SIDE
 Liora                                                            ●L's letter ────────────●letter 2 ──▶ F26
 Kai                                                              ●───────────────────────────────────▶ F31
 Slime King         ●───────────────────────────────●───────────────────────────────▶ F17 ─▶ F23
 Hungry soldier                ●──────────────────────────────────────────────────────────▶ F21

STRONGER
 New weapons                                        ◆sword               ◆staff               ▶ F16 F19 F24 F31
 Upgrades                      ◆whetstone
 Shops                    ◆baker      ◆healer
 Chests                              ◆F05                         ◆F10                          ◆F15   ▶ every 5
```

Click a station: its event, with dotted arrows for "what leads here" and "what this changes" (worked out from the flags,
for example the soldier spared on F04 → the ambush on F21). Double-click: its place in the stage editor. Drag an event onto
a line: it gets that story's category. The dungeon tower has its own page of the map.

## 6. Steps

"L3" in the first version was only the name of the third step: **changing the stories by dragging** on the map. The steps
have plain names now:

| Step | What you get | Done when |
|---|---|---|
| **1. Files** (built) | A file for each event, with its categories and its words | the game's events are the same before and after (a test); the tools read and write the new files |
| **2. Categories** (built) | The category list with filters in the editor | "Easy to miss" shows its 16 events |
| ~~3. Try it~~ (dropped, Q248) | The button that starts the game at an event | each of the 16 "easy to miss" events starts |
| **4. Story map** | The map to look at, then to change by dragging | the main story can be followed from F01 to F35; a new side story is made without touching JSON |
| **5. Wiki** | The map and the category lists as pages of the HTML wiki (`docs/gdd`), with a page for the dungeon tower | the pages are made from the data, checked like the others |

After each step you can look at it before the next one starts. Step 1 comes first because all the others use its files.

## 6b. Built: step 1, a file for each event (2026-12-23)

- `assets/data/events/<folder>/<eventId>.json`: 125 files in 12 folders ([01](01_DATA_MODEL.md) lists the fields). `categories.json`
  has the folders and the categories. The stories set by hand are already in the files; the editor shows them (§6d).
- The words are in the event's file. A few lines that several events share (the chests, the store weapons) stay in `text.json`,
  and the event names their key.
- **`"pickup"`** says what a small find gives (`{"hp": 10, "gold": 12}`). The game used to guess it from words in the event's id;
  now nothing depends on a name, and every find gives what it gave before.
- The 46 events that had no Chinese have it now.
- The game, the native editor, `make_chests.py`, `make_weapon_unlocks.py`, the wiki and the stage editor in the browser read or
  write the new files. A comparison of the 155 events there were then, before and after, found no difference.
- The HTML event editor is retired (Q238); its tutorial is history ([04](04_TUTORIAL.md)).

## 6c. Built: the story flow (2026-12-23)

The event editor's first bottom tab, **Story flow**, shows the whole story of the selected event as a graph: what comes
first, what follows, where it splits and joins. It is an early part of step 4; it shows, it does not edit.

- **Gold arrow:** the first event leads to the second. It is worked out from the data: a flag, variable, counter, item or
  mission one event changes (its dialogue too) and the other waits for, an "is done" condition, or `next`. The selected
  event's arrows show the name of the value.
- **Grey arrow:** nothing joins the two but the way up; it is the next event of the story on a higher floor.
- **Dashed box:** an event of another story that leads here or follows from here.
- **Click** an event to select it, **double-click** to go to its own story, drag to move, wheel to zoom, **F** for the whole
  story. **Large view** hides the form above. The list on the left of the bar picks another story.
- Not shown: a value that more than 4 events change (trust, potions), and talks with villagers that are not events.

Code: `core/story_flow.*` (what follows what), `app/StoryGraph.*` (the drawing), `app/EventStory.cpp` (the tab).

## 6d. Built: step 2, the category list (2026-12-23)

The left side of the event editor has a button for each category, with its number of events, in five groups that fold.

- **Click a category:** the folders below become the list of its events, from the lowest floor up. "Easy to miss" lists 16.
- **Click a second one** to narrow the list: "Main story" and "Changes the ending" together leave 8. The numbers on the buttons
  show what is left, and a category with nothing left is grey. The search, the kind and "only problems" narrow the list too.
- **clear** beside the count brings the folders back. Rest the mouse on a button for what the category means.
- **In an event's form,** the row "Categories" shows all of its categories; a click lists the events of one. The stories are
  set by hand: **✕** takes the event out of one, **+ Story** puts it in one. The other categories are worked out from the event
  itself, so they cannot be wrong or forgotten.
- An event put into a story that is neither main nor side also becomes a side story.
- **"—" in place of a floor:** the event stands on no map; a talk, another event or the dungeon tower starts it.
- **Not built:** making a new category in the editor. It is one line in `assets/data/events/categories.json`.
- A category that no event has is not shown.

Code: `core/event_categories.*` (the rules), `app/CategoryPanel.*` (the buttons), `app/EventCategories.cpp` (the list and the
form's row).

## 7. Built: the chapters' lists (Q236, 2026-12-23)

`story/chapters/ch_01.json` – `ch_07.json` `"beats"` now list the main story's events of [10](10_EVENT_CATEGORIES.md) §2 and
the chapter's real boss, in place of the old story's. In the game's menu (Events), a chapter now shows its real events:
chapter 1 has 4, where it had one that was on no floor and could never be found. `floor_index.json` was rebuilt (it missed
67 placed events). The chapters' **descriptions** there still tell the old story ("the old well has woken").

## 8. Found while rechecking the events

| Found | Events | Done |
|---|---|---|
| Named a cache, relic or trap, but did nothing | 44 | removed |
| On no floor: the player never saw them | 28, many of them among the 44 | removed: 14 more |
| "打到第一層Boss" (F01): no title, no action | 1 | removed, with its tile |
| From the old story, still on floors | 30 | removed the same day, on the owner's word ("delete old story events") |
| No Chinese title or text | 46 of those left | written |

89 events are gone in all (59, then the 30 old ones), with 149 entries in the floors' lists, 81 map tiles and their words. 125 are left.
