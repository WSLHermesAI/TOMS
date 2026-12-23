# 01 — Data model

The event editor has no file format of its own: it reads and writes the files the game uses. The game's loader is
`src/core/game/systems/story/event_files.h`, the editor's `tools/stage_event_editor/core/event_store.h`, the Python tools'
`tools/event_files.py`.

## 1. The files

### Events: `assets/data/events/<folder>/<eventId>.json`

**One file per event** (since 2026-12-23; before, 21 `pool_*.json` files). The file's name is the event's id, and its words are in
it. The folder only keeps related events together; it does not decide where they appear. Each floor's own `events` list and map
decide that.

```json
{
  "eventId": "ev_c1_hungry_soldier",
  "kind": "choice",
  "categories": ["side", "soldier"],
  "title": { "zh_TW": "飢餓的士兵", "en": "The Hungry Soldier" },
  "desc":  { "zh_TW": "...", "en": "..." },
  "text":  { "zh_TW": "...", "en": "..." },
  "actions": [ { "type": "startDialogue", "dialogue": "c1_soldier" } ]
}
```

| Field | Meaning |
|---|---|
| `eventId` | The same as the file's name, unique across all folders. The convention is `ev_<place>_<name>`, but any name works, Traditional Chinese included; `" ' < > & \| \ / : * ?` are refused, because it is a file name |
| `kind` | A kind from `assets/data/events/kinds.json`: its icon on the map and in the log; edited in the **Kinds** tab ([06](06_EVENT_LOGIC.md)) |
| `categories` | The stories it belongs to, set by hand. The other categories are worked out from the data, never written ([09](09_STORY_LINES.md) §3) |
| `title`, `desc`, `text` | Its name and description in the player's event log, and the line shown on the map: one text per language. A string instead of the languages is the key of a line in `text.json` that several events share (the chests, the store weapons) |
| `pickup` | What stepping on its tile gives, every time: `{"hp": 10, "gold": 12}`, `{"hp": -8}`, `{"shard": true}`. Before 2026-12-23 the game guessed this from words in the id |
| `trigger`, `requires`, `actions`, `next` | When it fires, on what condition, what it does ([06](06_EVENT_LOGIC.md)). `actions` run once per event, `pickup` on each tile |
| `inLog` | Optional. `false` keeps this event out of the event log; the default comes from its kind |

### Folders and categories: `assets/data/events/categories.json`

`folders` lists the folders in reading order. **A new folder must be added there** (the editor does it): Android cannot list a
folder's files. `groups` lists the categories with their names and colours.

| Folder | What | Events |
|---|---|---|
| `village/` | The village: the bell and the elder | 13 |
| `ch01/` | Chapter 1 | 10 |
| `ch02/` | Chapter 2 | 4 |
| `ch03/` | Chapter 3 | 7 |
| `ch04/` | Chapter 4 | 5 |
| `ch05/` | Chapter 5 | 8 |
| `ch06/` | Chapter 6 | 8 |
| `ch07/` | Chapter 7 | 6 |
| `chests/` | Boss chests | 14 |
| `common/` | Small finds on many floors | 38 |
| `dungeon/` | The dungeon tower | 6 |
| `weapons/` | Weapons the store can build | 6 |

### Floors: `assets/data/story/floors/F01.json` … `F70.json`

Each floor spec lists the events it can roll in `"events"`, along with its `act` (`ch_01` …
`ch_10`), maze, enemies and story. `F01.stage.json` next to it is the generated grid; it has no
events, and the editor skips it.

```json
{ "id": "F01", "act": "ch_01", "events": ["ev_c1_hairpin", "ev_c1_hungry_soldier"], ... }
```

### Text: `assets/data/text.json`

The words of everything else in the game, and the few lines several events share. An event's own words are in its file.

## 2. How they link

```
floor ──lists / places──▶ event (its words, actions, pickup) ──startDialogue──▶ dialogue/<id>.json
```

## 3. Problem rules

The loader reports three kinds of problem. Each one is something the game would otherwise hit at
run time or never show:

| Rule | Meaning | What happens in game |
|---|---|---|
| **Orphan event** | An event you step on is on no map (tower floors, the dungeon tower) and no floor lists it | It can never appear |
| **Missing event id** | A floor lists an id that no pool defines | The roll finds nothing for that slot |
| **Missing text key** | An event's `text` key has no entry in `text.json` | The player sees the raw key |

Rules worth adding in the editor (not in `event_graph.cpp` yet):

- **Untranslated text:** every language has the same string, or the string has `"_todo": true`.
- **Duplicate id:** the same `eventId` in two pools. Today the second one is silently skipped.
- **Pool mix:** a floor whose events break the generator's rule of at least one relic or whisper and
  at least one cache (the constraint noted in `pool_common.json`'s comment).

## 4. What the current data shows

*This section is history: counts and pool names from before 2026-12-23. Since then there are 125 events in the folders above,
and the native editor writes `floor_index.json`; by hand: `node tools/web_editors/sync_floor_index.mjs`.*

Run against the repo on 2026-10-05:

- **4 orphan events:** `ev_village_grave_new`, `ev_village_dog_bowl`, `ev_village_bell_rope`,
  `ev_gate_broken_ram`.
- **376 missing event references, to 92 different ids, on 49 floors (F22–F70, chapters ch_04 to
  ch_10).** There are no pool files past act 3. The ids are already named, for example
  `ev_cavern_echo_wall` and `ev_common_relic_road_v3`, and each has a placeholder in `text.json`
  under the bare id (no `.text` suffix), marked `"_todo": true`, whose text is the id itself.
- **0 missing text keys** for events that are in pools.
- **No translations yet:** the existing event strings hold the same Chinese text in every language.

So the editor's first real job is to create `pool_act04` … `pool_act10` from the ids the floors
already use, and to write their text.

**Done 2026-10-12 (the owner's Q10 answer "a"):** every one of the 92 ids is now its own event, with a pool record
and its own English title, description and text: `pool_act04` … `pool_act10` (the chapter 4–10 seed ids and their
variants) and 28 more `ev_common_*_v2` … `_v5` records in `pool_common`. The `_v2` … `_v5` ids are no longer copies
of one event: each tells something different. The pools now hold 126 events, and no floor names an undefined id
(`unit.player_menu_test` checks it). English only for now: other languages fall back to English until translations
are asked for.

**The per-floor event index** (`assets/data/events/floor_index.json`, Q10): one generated file lists, for each
floor, the events it lists or places (id, kind, English title, pool, tiles), its chapter beats and its stair locks,
and maps every event back to its floors. The HTML editors write it (`tools/web_editors/floor_index.js`): when the
stage or event editor opens the project folder, and after every Save into it. `unit.floor_index_test` fails when it
no longer matches the floors (after a hand edit of the JSON: open the folder in an editor).
