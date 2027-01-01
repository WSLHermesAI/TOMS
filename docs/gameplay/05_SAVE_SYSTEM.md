# 05 — The save system

How the game keeps a player's progress: the three save slots, what a slot file holds, when it is written, how it is
protected against loss, how old saves keep loading after the game changes, and how floor objects are identified in a
save. Code: `src/core/game/save/` (`save_system.*`: the schema and file I/O; `save_slots.*`: the slots), the game
side in `src/core/game/core/game_title_glue.cpp`.

**Since 2027-01-01 a slot is a folder with a file per category.** How the files are written, kept in step and read is in
[55_SAVE_FOLDERS.md](55_SAVE_FOLDERS.md); this page has what a save holds.

## 1. Slots and files

| Platform | Where |
|---|---|
| desktop | the folders `save/slot1/` … `slot3/` where the game is started (`TOMS_SAVE_DIR` overrides) |
| web | `/save/` in the browser's IndexedDB (IDBFS) |
| Android | the app's private folder (`SDL_GetPrefPath`) |

In each folder: `SlotHero.json`, `SlotEvent_orphan.json`, ... and `SlotIndex.json`, each with its `.backup.json` (doc 55 §2).
Settings are separate (`save/settings.json`); they survive a new game.

**Continue** lists the slots; choosing one loads it (`Game::continueFromSlot`), and from then on the autosave writes
to that slot. An empty slot offers a new game in it.

## 2. What a slot holds

The game's data, whole. On the disk it is cut into the category files (`save_parts.cpp`), and `saveVersion` … `stageName` are in
the index. This one-file form is still what a test scenario's save is written in (`f_ReadSaveFile`).

```json
{
  "saveVersion": 1, "savedAt": "2026-10-18 10:00:00", "playTimeSec": 3725, "stageName": "...",
  "meta": { "schemaVersion": 3, "storyFlags": [], "cycleIndex": 1, "endingsSeen": [], "forgeRecipesKnown": [] },
  "run": {
    "schemaVersion": 3, "currentStageId": "F03", "floor": "F03",
    "player": { "hp": 210, "atk": 18, "key_yellow": 2, "inv": ["treasure_map"], "weapon": "iron_sword" },
    "entityStatus": { "F03#o12": "Defeated", "F03#o7": "Collected", "F02#o3": "Opened" },
    "vars": { "elder_trust": 2 }, "flags": { "met_elder": true },
    "eventsStarted": ["e_lost_key"], "eventsFinished": ["e_intro"], "eventCounts": { "e_daily_gift": 3 },
    "npcTalk": { "elder": [1, 4, 0] }, "choices": {}, "counters": { "humanity": 1 }, "sideStories": {}
  }
}
```

- `meta`: progress that survives a rebirth (story flags, endings seen, permanent bonuses, forge recipes).
- `run`: this playthrough. **Defeated monsters, picked-up items, opened doors and gates, finished map events** are in
  `entityStatus` (section 5). **Event variables** are in `vars` (only the ones that changed; the rest are at their
  default from `story/vars.json`), with `flags`, the event log, repeat counts and each NPC's talk position.

## 3. When it is written, and the guards against loss

- **Autosave:** a change marks the run dirty. It is written once nothing has changed for 30 s, at the latest after 120 s
  (`assets/data/save.json`), in the background (`save_writer.h`). A floor change, leaving a shop, a new game, a run's end, a
  quest's reward, a rescue and a beaten boss save at once.
- **On quit and in the background** (`Game::flushSave`): the window closing (`SDL_EVENT_QUIT`), Android sending the app
  to the background, and the web page being hidden or closed (`pagehide`, `visibilitychange`) write the run at once,
  so the autosave's last seconds are not lost.
- **No mix of old and new:** every file is written beside the old one, flushed to the disk and read back, then renamed into
  place; the index goes last, and the save counts from there (doc 55 §3). A power cut leaves the new save or the one before.
- **Backup:** if the last save is damaged, the one before loads; the Continue page marks it "From backup" and a message says so.
- **Damaged is not empty:** if neither save reads, the slot shows "Damaged". It is not loaded and not offered for a new
  game (that would write over a file that might still be recovered by hand); the in-game Save tab can still save over
  it on purpose.
- **A save from a newer game version** (a higher `saveVersion`) still loads, but is never written
  over: the run plays without saving to that slot, the Continue page marks it "Newer version", a message says so, and
  the Save tab does not offer that slot. Its unknown fields are kept.
- **Deleting a slot** removes its backup too.

## 4. Changing the save format (versions and migrations)

**Until the release, old saves are not converted** (the owner, 2027-01-01; doc 55 §5): a save with a lower `saveVersion`
(`g_iSlotSaveVersion`, in the index), or a one-file `slotN.json`, gives a dialog on the title, and OK deletes it.

- **Adding a field** needs nothing but a default, and no new version: the reader takes the default when a file lacks it. Write it
  in `f_ToJson` and read it with `.value(name, default)`.
- **Renaming, removing, splitting a field, or changing what it means** raises `g_iSlotSaveVersion`. From the release on it needs
  a converting step too.
- `meta` and `run` still carry their own `schemaVersion` with migration steps (`save_system.cpp`): a test scenario's old save
  loads through them.

## 5. Floor objects in the save: stable ids

A floor object whose state is saved (monster, item, key, event, gate, door) has a stable id in its stage file:
`"objects": { "5,3": { "uid": "o12" } }`. The save keys its status by it: `"F03#o12": "Defeated"`.

- **Why:** keyed by position (`"F03|5,3"`, the old way), moving an enemy in the stage editor after players have saves
  would mark the wrong cell -- a new enemy there would start out defeated, and the moved one would come back.
- **The stage editor** gives every such object a uid (`o1`, `o2` … unique on the floor) on each committed edit; the uid
  moves with the object, a new object gets a new one, and a copied one is renumbered. The object settings window keeps
  it.
- **`tools/add_stage_uids.py`** gave the shipped stage files their uids (`--check` lists any file lacking them).
- **Old saves:** when a floor loads, a status saved under an object's old position key moves to its uid key
  (`Game::migrateStatusKeys`). An object without a uid (an old or hand-written stage file) is still keyed by position.

Do not renumber uids by hand on a released floor: a player's save refers to them.

## 6. Why JSON (not SQLite or MongoDB)

- **MongoDB** is a database server: for cloud saves behind a game server, not for a local save file.
- **SQLite** would work (transactions for free), but a save is one tree of state, so it would mostly store a JSON blob;
  schema changes still need a version and migrations (`PRAGMA user_version`), and it adds a dependency and a wasm build
  for the web.
- **Versioned JSON with an atomic write, a backup and migrations** is the common choice for single-player games and is
  what this is. If size ever matters, nlohmann/json writes the same structure as MessagePack or CBOR.

## 7. Tests

`save_store_test` (unit): the categories and back; a power cut before every step of a save, then a second cut in the next one;
damaged files and index; newer and old saves; the background writer; when the autosave writes. `save_test` (unit): the schema,
a version-1 file with defaults, uid keys.
`stage_core_test`: uids are present, kept on a move, new for a new object, and unique.
