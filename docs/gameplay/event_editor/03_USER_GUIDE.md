# 03 — User guide

> **2026-12-23:** the HTML event editor was retired (Q238); its files are in the Git history. The event editor is the **Events** tab
> of `stage_event_editor.exe`. Events are now one file each ([01](01_DATA_MODEL.md)): read "pool" below as "folder".

Section 1 is how to work today, by hand. Section 2 is how the same jobs will go in the editor; the
HTML event editor ([tools/web_editors/](../../../tools/web_editors/index.html)) shows each screen, and its tutorial lets you
do sections 2.2 to 2.5 step by step.

## 1. Today: editing the JSON by hand

### Add a new event

1. Choose a folder in `assets/data/events/`: the chapter's, or `common`.
2. Add a file named after the event, `ev_village_scarecrow.json` ([01](01_DATA_MODEL.md) lists the fields):
   ```json
   {
     "eventId": "ev_village_scarecrow",
     "kind": "whisper",
     "categories": [],
     "title": { "zh_TW": "稻草人", "en": "The Scarecrow" },
     "desc": { "zh_TW": "稻草人轉過頭來看你。", "en": "The scarecrow turned its head." },
     "text": { "zh_TW": "稻草人轉過頭來看你。", "en": "The scarecrow turns its head to watch you." }
   }
   ```
3. List the id in the `"events"` array of each floor that has it, for example `assets/data/story/floors/F02.json`, and place it
   on the map in the stage editor.
4. Run `node tools/web_editors/sync_floor_index.mjs`, then `tools\test.cmd`.

### Check your work

`unit.event_files_test` reports a wrong file name, an id used twice and missing words; `unit.floor_index_test` a stale floor
index; the editor's **Problems** tab the rest (an event on no floor, an id nobody defines).

### Find events by category

Open `stage_event_editor.exe` and choose the **Events** tab. Click a category on the left, such as **Easy to miss**, to list its
events by floor; a second category narrows the list; **clear** brings the folders back. To put an event into a story, open it
and use **+ Story** in its "Categories" row. All of it: [09](09_STORY_LINES.md) §6d.

## 2. In the editor (planned)

(Planned for `toms_editor`, which was removed on 2026-10-31; the native event editor is in `stage_event_editor`.)
Open `toms_editor` and choose the **Events** tab. It loads every pool, floor spec and
`text.json` from the project root.

### Find out where an event appears

1. Type part of the id in the events tree, or pick its pool in **章節**.
2. Click the event. The map highlights its pool, every floor that can roll it, and its text key.
   The inspector lists the floors as chips.

*In the HTML editor: the **Relationship diagram** tab. Click `ev_common_cache_wall`.*

### Add a new event

1. Right-click a pool in the events tree and choose **New event**.
2. In the inspector, type the id; the text key fills in as `<id>.text`.
3. Choose the **kind**.
4. Under **Floors**, click **Add floor…** and tick the floors.
5. Type the text for each language. Leave **todo** ticked for languages you have not written.
6. Press **Ctrl+S**. The pool file, the floor files and `text.json` are saved together.

*In the HTML editor: tutorial part 1.*

### Rename an event

Change `eventId` in the inspector. Every floor that lists it and its text key change with it, in one
undo step.

### Fix problems

1. Tick **只看有問題的**, or open the **Problems** dock.
2. Double-click a row to select it.
3. Use the quick fix on the row, or edit by hand in the inspector.

*In the HTML editor: the **Problems** tab, which shows the real problems in today's data.*

### Fill in chapters 4–10

*Done in the data on 2026-10-12 (Q10 a): the 92 ids are real events now. The steps below still work for new ids,
and the tutorial practises them on its frozen copy of the older data.*

Floors F22–F70 named 92 event ids that had no pool. In the Problems dock, select the
*Missing event id* rows for one chapter and choose **Create events in pool…**, then pick (or
create) `pool_act04`. The editor makes one record per id and links each one to its placeholder text.
Then set each event's kind and write its text.

## 3. Shortcuts (planned)

| Key | Action |
|---|---|
| Ctrl+S | Save changed files |
| Ctrl+Z / Ctrl+Y | Undo / redo |
| Ctrl+F | Focus the events tree search |
| F5 | Reload from disk |
| Del | Delete the selected event (asks first if floors use it) |
| Drag / wheel | Pan / zoom the map |
