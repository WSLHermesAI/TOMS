# Event editor

**Status:** the native event editor is in `stage_event_editor.exe` ([02](../02_STAGE_EDITOR.md) section 6; see
"Next steps" below). This folder's design was first planned as a tab in `toms_editor`; `toms_editor` and its
read-only flow map code (`src/editor/src/event_graph.*`, `event_flow_view.*`) were removed on 2026-10-31.

The event editor is for the random floor events: the relics, whispers,
caches, traps and rescues that each floor can roll. It shows which floors can roll
which events, lets you edit an event and its text in one place, and lists the data problems before
the game finds them.

## Documents

| File | What it covers |
|---|---|
| [01_DATA_MODEL.md](01_DATA_MODEL.md) | The event files, folders and categories, how they link to the floors, the problem rules |
| [02_EDITOR_DESIGN.md](02_EDITOR_DESIGN.md) | The window layout, each panel, saving, undo, and the build phases |
| [03_USER_GUIDE.md](03_USER_GUIDE.md) | How to do common jobs: by hand today, and in the editor once it ships |
| [05_FLOOR_LINKS.md](05_FLOOR_LINKS.md) | Several stairs per floor, stairs locked until an event is finished: format, game rules, checks |
| [06_EVENT_LOGIC.md](06_EVENT_LOGIC.md) | Event triggers (step, talk, variable change, link), conditions, actions, direct links, event variables, and the node-graph editor |
| [07_KEY_GATES.md](07_KEY_GATES.md) | Key gates (a gate only one story item opens), event actions that give it, and the bell chain: a six-event chain across F02–F06 |
| [08_NPC_DIALOGUE.md](08_NPC_DIALOGUE.md) | NPCs and their events (built 2026-10-16): chat lines rotating with a talk index, a topic menu when several events are active, choices with results (stats, variables, items, events), what a finished topic does, and how the same pieces connect bigger stories |
| [09_STORY_LINES.md](09_STORY_LINES.md) | A list of categories on every event, a file for each event (built 2026-12-23); a plan for the story map and the wiki pages |
| [10_EVENT_CATEGORIES.md](10_EVENT_CATEGORIES.md) | All 125 events with their floors and categories |
| [04_TUTORIAL.md](04_TUTORIAL.md) | History: the tutorial of the retired HTML editor |

## Saving

**Save** in `stage_event_editor.exe` writes only the files that really change, and copies each one to
`Build/editor_backups/<date-time>/` first:

| File | How |
|---|---|
| `assets/data/events/<folder>/<eventId>.json` | the events you changed, one file each, their words in it; a renamed, moved or deleted event's old file is removed; fields the editor does not know are kept |
| `assets/data/events/categories.json` | only when there is a new folder |
| `assets/data/events/kinds.json`, `story/vars.json` | from the Kinds tab / the event variables |
| `assets/data/story/floors/F??.json` | only `events`, `act` and `stairs`; everything else in the floor spec stays |
| `assets/data/story/flags.json`, `counters.json` | only the changed entries' lines, so the hand-aligned layout stays |

The browser's **stage** editor (`tools\web_editors\serve.cmd`) still works; its event buttons point here. The HTML event editor
and its tutorial were retired on 2026-12-23 (Q238; in the Git history).

## Next steps

The categories, the story map and the wiki pages: [09_STORY_LINES.md](09_STORY_LINES.md) §6. The older plan:
[02_EDITOR_DESIGN.md](02_EDITOR_DESIGN.md) section 5 has the detail.
