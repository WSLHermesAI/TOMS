# 55 — Save folders: one folder per slot, one file per category

**Built 2027-01-01 on Windows** (S1–S3 of §6; the web and Android use the same code but were not built or tried). What a save
holds is in [05_SAVE_SYSTEM.md](05_SAVE_SYSTEM.md). The idea is the owner's: a folder per slot, a file per category, changes kept
in memory, a new file renamed into place with the old one as a backup; §3 is what several files need to stay in step.

Code, in `src/core/game/save/`: `save_parts.*` (the categories), `save_store.*` (a folder written and read), `save_writer.*`
(the background thread), `save_clock.h` (when), `save_slots.*` (the slots). A new category: a row in `save_parts.cpp`'s table.

## 1. Why

- **Smaller writes.** Before, every save rewrote everything. A save is about 5 KB now; a finished game is estimated at
  about 106 KB, and about 1 MB with ten times the content. With categories, only what changed is written.
- **Damage stays in one file.** A bad file costs one category's last changes, not the slot.
- **No wait in the game.** The disk work leaves the game's thread.

Splitting alone does not reduce disk work: five small files cost more than one of the same total size, because each is
flushed to the disk by itself. The gain comes from writing only the changed categories, and less often.

## 2. The folder

```
save/
  settings.json                 as today
  slot1/
    SlotIndex.json              versions, saved at, play time, what Continue shows, and each file's save number
    SlotHero.json               the hero: attributes, bag, gear, weapon levels, skills
    SlotStage_<tower>.json      one file per tower: entityStatus, fogSeen, walked, clearedFloors of its floors
    SlotEvent_<tower>.json      one file per tower: its events started, finished and counted, its flags, vars, choices, counters, side stories
    SlotShared.json             what no single tower owns: NPC talk, missions
    SlotTown_<town>.json        one file per town: what is rebuilt, its jobs, quests and the villagers' affinity
    SlotMeta.json               what survives a rebirth: story flags, endings, cards, permanent bonuses
    SlotHero.backup.json        each file's version before the last one
    SlotHero.tmp.json           only while a save is being written
  cloud.json                    the cloud saves: the sealed sign-in, what was last the same (59); not part of any slot
  replaced/slot1/               the save a choice between this device and the cloud put aside (59)
```

- **A new system that saves data gets its own category and file.** It hands the save system a name, a version, a "write"
  and a "read" function; the save system does not know what is inside.
- **Each tower has its own floor file** (the owner, 2027-01-01). Its name is the story's id in `tower_run.json` `"stories"`:
  the first tower, Ten Years Later and the Dungeon Tower each get one. Playing one tower never rewrites another, and a new
  tower adds a file without touching the old ones.
- **Each town has its own file too:** the town ten years later is another town, with its own houses and people. Today both
  stories share the one town (`town.*`); they part when the later town is made.
- **Each tower has its own event file too** (the owner, 2027-01-01). `tower_run.json` says what is whose, story by story:
  `"eventFolders"` (its events, by their folder in `data/events`; an `event_<id>` flag goes with its event) and `"dataNames"` (how
  the names of its flags, variables and choices begin). What no story claims is the first story's. **A new story needs both.**
  - All the files are read together, so Ten Years Later still reads the choices of the first story.
  - `listOrder` in an event file holds each event's place in the whole list, so the event log keeps the order things happened in.
- **Shared by all towers, so in one file each:** the hero (one hero plays every story), and `SlotShared.json`.
- **A file stays under about 200 KB.** One that grows past it is split again, by chapter (`SlotStage_orphan_ch01.json`).
- **Each file has its own `schemaVersion`** and its own migration steps (doc 05 §4).

## 3. Keeping the files in step

Renaming protects one file. It does not protect five files together. Example: the hero opens a chest for 100 gold.
`SlotHero.json` is written with the gold, the power goes out, and `SlotStage_orphan.json` still says the chest is closed. After
loading, he can take the gold again. The other way round, the gold is lost for good.

**So each save has a number, and `SlotIndex.json` is written last.** Each file holds the number of the save that wrote
it, and the index lists the number of every file:

```json
{ "saveVersion": 2, "save": 42, "savedAt": "2027-01-01 15:00:00",
  "files": { "SlotHero": 42, "SlotStage_orphan": 42, "SlotStage_later": 17, "SlotEvent_orphan": 40, "SlotEvent_later": 17, "SlotShared": 40, "SlotTown_orphan": 31, "SlotMeta": 12 } }
```

Here save 42 changed only the hero and the floor. **A save counts only once its index is in place.**

### Writing save 42

1. Write every changed category to `X.tmp.json`, flush it to the disk, and read it back to check it.
   If one fails, stop: nothing of save 41 has been touched.
2. When **all** of them are good, for each: rename `X.json` to `X.backup.json` (replacing the older backup), then
   `X.tmp.json` to `X.json`.
3. Write `SlotIndex.json` the same way, last.

- The old backup needs no separate delete: the rename replaces it in one step (`std::filesystem::rename`, already used
  today). Deleting first would only add a moment with no backup.
- A damaged `X.json` is never made the backup: it would replace a good one.

### Loading

1. Read the index. If it is damaged, use its backup, which describes the save before.
2. For each category take the file **with the number the index names**: `X.json`, or `X.backup.json` when the save was cut
   off during step 2.
3. If a file of the last save is damaged, load the whole save before it (the index's backup) and say so. If that is not whole
   either, load what still reads and say so. Never show the slot as empty.

Nothing needs repairing after a cut: step 2 makes a file the backup only when the index names it, so the next save replaces an
unfinished file and leaves the good backup alone.

| The power goes out | What loads |
|---|---|
| while the `.tmp.json` files are written | save 41, whole |
| between two renames | save 41, whole: the files already renamed come from their backups |
| after the files, before the index | save 41, whole |
| after the index | save 42, whole |

## 4. Changes in memory, the disk in the background

- **The game's state in memory is the real one; a change never writes to the disk.** A change only marks the run dirty. Which
  categories changed is found when writing, by comparing with the last save, so no code has to say it.
- **The save waits until nothing has changed for 30 seconds** (the owner, 2027-01-01). The time is in a data file,
  `assets/data/save.json`:

  ```json
  { "quietSeconds": 30, "maxWaitSeconds": 120 }
  ```

  `maxWaitSeconds` is needed because walking changes the save too (the fog and the map): a player who never stands still for
  30 seconds would otherwise never be saved. After 120 seconds of waiting it is written anyway.
- **When it is time to save:** the game's thread copies the run (fast, no disk), and one background
  thread cuts it into categories and writes the changed ones. The thread never reads the game's live data.
- **One save at a time.** Changes made meanwhile wait for the next save. A failed save leaves the run dirty.
- **Save at once** on: a floor change, leaving a shop, a quest's reward, a rescue, a beaten boss, a new game, a run's end. Closing the
  game or sending it to the background also **waits for the write to finish**.
- **Web:** the build uses no threads, so a save is written when it is asked for, and goes to IndexedDB in one sync after the
  index. Spreading it over several frames is step S4.

## 5. When the save format changes

**Now, while the game is in development** (the owner, 2027-01-01): old saves are not converted and not kept.

- A save in another format (the one-file `slotN.json`, or a lower `saveVersion`) opens a dialog on the title screen: the save
  format has changed and all saves are lost. **The files are deleted when the player presses OK**, not before.
- Settings (`settings.json`) are not a save and stay.
- **`saveVersion` is raised only when an old save can no longer be read correctly.** A new field with a default does not need
  it, or every small update would wipe the saves. The online web version has players too: theirs are lost the same way.
- A save from a **newer** version is never deleted or written over, as today.
- `f_ReadSaveFile` keeps reading the one-file form: test scenarios use it.

**From the release on:** saves are never thrown away.

- `assets/data/version.json` gets the game version (`"game": "1.0.0"`) and `"released": true`. The index keeps the game version
  that wrote the save, to show and to find problems.
- The converting itself goes by `saveVersion`, one step per change (1 → 2 → 3): two game versions often have the same format.
- The old folder is kept as `slotN.old/` until the converted save has been read back correctly.

Deleting a slot deletes its index first, then the other files the game knows, then the empty folder.

## 6. Steps

| Step | What | Result |
|---|---|---|
| S1 (built) | `cSaveStore` (own class, runs without the game): write, load and repair a folder by §3 | unit test that cuts a save off after every single step and loads it |
| S2 (built) | The categories, a file per tower and town, `save.json`, and the dialog for an old save | a run saves as a folder after 30 quiet seconds; an old save gives the dialog |
| S3 (built) | The background thread; waiting on close | no disk work on the game's thread |
| S4 | Web: over several frames, one sync | only when the owner asks for the web version |
| S5 | The game version and the converters | before the release |

The S1 test matters most: after a cut at any step, the loaded save must be exactly 41 or exactly 42, never a mix.

## 7. Questions

- **Q325 (how long a change may wait), answered 2027-01-01:** until nothing has changed for 30 seconds, adjustable in a file (§4).
- **Q326 (the old saves), answered 2027-01-01:** not kept; a dialog says they are lost. Converting starts with the release (§5).
- **Q324 (when to build it), answered 2027-01-01:** now.
