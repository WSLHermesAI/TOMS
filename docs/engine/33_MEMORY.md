# 33. Memory: what is let go, and when (2027-01-01)

中文：[zh_TW/33_MEMORY.md](zh_TW/33_MEMORY.md).

The owner, 2027-01-01: today's art is light, but a later art style will use much more memory. So the graphics card's memory (VRAM) and the computer's own (RAM) follow one rule.

## 1. The rule

| When | What is let go |
|---|---|
| A thing was **not used for 5 minutes** | that thing |
| **Another scene** (another floor, the town, the title) | no waiting: what the new scene does not use. What both use stays and is not loaded again |
| Memory is **85 % full** | everything unused, at once |
| Still **95 % full** after that | the run is saved and a dialog asks the player to lower the graphics quality |

- **A thing in use is never let go**, whatever its age.
- **A fight is not another scene.** It happens on its floor, which comes back after it, so the floor stays loaded.
- "Full" is measured against what the system allows the game: for VRAM, the budget Windows gives it; for RAM, what the game uses plus what is free.
- F4 shows both: `VRAM used ...` and `RAM used ...`, red from 85 %.

### When memory stays nearly full

It looks once a second, which costs almost nothing. What costs time is letting things go and loading them again, so that is held back:

- **One high reading is not enough:** 85 % must last 3 seconds. Only 95 % acts at once, and only one time until memory was calm for 5 minutes.
- **Each release waits longer than the one before:** 30 seconds, then 1, 2, 4 and at most 5 minutes. It starts over after 5 minutes under 75 %.
- **What was used in the last 10 seconds stays**, so it is not loaded again a moment later.
- **The question** needs 95 % for 5 seconds after a release. It comes again only when memory was under 75 % in between and 10 minutes went by.
- While another scene is loading, only the 95 % case acts: the new scene brings its own release.

The numbers are in [`assets/data/memory.json`](../../assets/data/memory.json): `keepMinutes`, `releaseAtPercent`, `askAtPercent`, `calmAtPercent`, `releaseAgainSeconds`, `askAgainMinutes`.

## 2. The dialog

"Not enough video memory" (or "Not enough memory"): "Your progress is saved. Lower the graphics quality so the game runs well?"

- **Lower quality** (Enter): one level down (High, Auto or own settings to Medium, Medium to Low).
- **Continue** (Esc): nothing changes. When it may ask again: §1.
- At the lowest level there is only OK, and the text says to close other programs.

The run is saved into the normal save at once, before the dialog. The dialog itself waits until no fight, cut scene, talk or title is on.

## 3. What is covered

| Things | Where they are | Who lets them go |
|---|---|---|
| A place's 3D models (a floor's look, the town, a battlefield) | VRAM | `cBattleStage::f_Request`: compares the new place's files with the old one's, drops the others first, then loads |
| Figures (the hero, monsters, villagers) | VRAM | `cStageModels` (`src/game/src/battle_stage/stage_models.h`), one copy for all three stages |
| The figures' files: models, clips, weapons | RAM | `cActorModels`; the fighters a floor will need are kept while the hero is on it |
| 2D pictures, atlases, effects, sounds | both | `cResourceManager::f_ReleaseIdle` |

`cMemoryKeeper` (`src/core/engine/memory_keeper.h`) only decides when; the host asks it each frame (`game_session/session_memory.cpp`) and tells the others. New kinds of things with their own store join by a `f_ReleaseIdle(now, idle)` called from there.

Where the card's numbers are not known, 2D things keep their older limit as well: 64 MB of unused ones ([12](12_RESOURCE_MANAGER.md)).

## 4. Trying it

`toms_game.exe --vram-limit=400` treats the card as if the game could have only 400 MB, so 85 % and 95 % come early. The log says what went: `[memory] another scene (main): ...`.
