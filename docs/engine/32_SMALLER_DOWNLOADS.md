# 32. A smaller web download (2026-12-25)

中文：[zh_TW/32_SMALLER_DOWNLOADS.md](zh_TW/32_SMALLER_DOWNLOADS.md).

The owner, 2026-12-25: "think about how to make download size smaller, for example compress, upload, download, then decompress". Sections 1 to 3 are the plan of that day; **A is built** (§6), with a choice of two qualities (§7). Not on the web yet: the next published version has it.

**In short:** everything the game can download went from 37.5 MB (version 41) to **32.4 MB in high quality or 20.7 MB as small files**, with 74 more 3D monsters in it. The player chooses
before the first download and can change it in Settings.

## 1. What is downloaded now

Version 41, measured on 2026-12-25 on the live page or from its files.

| | On the server | Over the network (gzip) |
|---|---|---|
| The program (`.wasm`, `.js`) | 10.0 MB | 3.4 MB |
| The start data (`.data`) | 3.6 MB | 2.9 MB |
| **3D models (60 `.glb`)**, each downloaded when it is needed | 39.8 MB | **26.5 MB** |
| Pictures (`.webp`, `.jpg`, `.ktxz`) | 15.6 MB | 15.5 MB |
| Music and sounds (`.ogg`) | 1.7 MB | 1.7 MB |

Gzip does nothing for pictures and music, which are already compressed. In a model it does little for the numbers of its shape, which are stored far more exactly than anyone can see.

## 2. What can be saved

### A. Pack the 3D models better (biggest saving)

| Part of the models | Now | After | How |
|---|---|---|---|
| Shapes, bones, animations | 13.7 MB | 6.3 MB | store each number in 1–2 bytes instead of 4, and only its difference from the one before; then gzip |
| Colour pictures | 6.5 MB | 4.3 MB | WebP instead of JPEG |
| Bump pictures (small dents and folds) | 6.1 MB | 3.2 MB, or **1.2 MB at half size** | WebP; half size needs a look first |
| **Sum** | **26.5 MB** | **about 12 MB** (14 MB with full-size bump pictures) | |

| What a player waits for | Now | After |
|---|---|---|
| The hero with all weapons and movements | 1.9 MB | 0.75 MB |
| One boss (average) | 0.59 MB | 0.26 MB |
| One of the new small monsters | 0.17 MB | 0.08 MB |

- The build makes the small files from the full ones, as `tools/web/pack_glb.py` does today. The files in the project and the Windows version do not change.
- The game unpacks a model once, when it loads. How long that takes is not measured; it is simple arithmetic on small files.

### B. Brotli for the program and the start data

| | Gzip now | Brotli |
|---|---|---|
| Program (`.wasm`) | 3.34 MB | 2.39 MB |
| Start data | 2.88 MB | 2.75 MB |
| `.js` | 0.10 MB | 0.09 MB |
| **Sum** | **6.3 MB** | **5.2 MB** |

This is your idea exactly: compress, upload, download, unpack. GitHub Pages cannot send Brotli itself, so our page would unpack it. The drawbacks: the page needs a small unpacker of its own,
and the browser can no longer prepare the program while it downloads, so a fast line may start **later** than today. A server that sends Brotli by itself has neither problem.

### C. A smaller program (built 2026-12-25)

Building the `.wasm` for size (`-Os`) instead of speed. (The browser's own exception handling, the other usual saving, is already used since 2026-12-03.)

| | Built for speed (before) | Built for size (now) |
|---|---|---|
| Program over the network (gzip) | 3.33 MB | 2.63 MB (21 % less) |
| A 3D fight in Chrome on the owner's PC, one frame | 1.87 ms | 1.84 ms (the same) |
| The same with the CPU slowed 4 times | 9.9 ms | 10.3 ms (4 % slower) |

A frame at 60 pictures a second has 16.7 ms. Not tried on a phone. **In use since 2026-12-25** (the owner, Q272): the three web release presets in `CMakePresets.json`. Debug and desktop builds are unchanged.

## 3. The order I recommend

1. **A**, before the 74 new monsters go on the web: they then add about 6 MB to the server instead of 13 MB, and each fight downloads half as much.
2. **C** as a trial: measure size and frame rate, then decide.
3. **B** only if the first download is still too large, or when the game moves to a server that sends Brotli.

## 4. Decisions

| Question | Default | Yours | Answer |
|---|---|---|---|
| **Q270** Pack the 3D models better (A)? | not built | yes, before the new monsters are published | **Yes** (2026-12-25), and ASTC on a device that reads it, but only where it is smaller; 8×8 preferred, 6×6 where the picture needs it. Built: §6 |
| **Q271** Bump pictures at half size on the web? | full size | yes, after you have seen before and after pictures | **Yes** (2026-12-25), as one of two qualities: asked before the first download, changed in the game, files already here are used again. Built: §7 |
| **Q272** A trial build for a smaller program (C)? | not built | yes, after A | **Yes** (2026-12-25), after it was measured with the smaller data. Built: §2C |
| **Q273** Brotli unpacked by our page (B)? | not built | not now | **Later** (2026-12-25) |

## 5. What it saves

Measured on 2026-12-25 on the files a build makes, as they go over the network (gzip where it helps), for a device that reads WebP only. All 74 new monsters are in it; version 41 had none of them.

| Downloaded when needed, all of it | Version 41 | High quality | Small files |
|---|---:|---:|---:|
| 3D fighters: hero, bosses, monsters, people | 22.0 MB | 19.8 MB | 13.2 MB |
| (of it the common monsters) | (3 models) | 8.3 MB | 4.6 MB |
| Floor pictures | 5.1 MB | 5.1 MB | 1.8 MB |
| Atlas pages (2D figures, effects) | 4.0 MB | 4.0 MB | 2.6 MB |
| The town's buildings, the 3D battle stage | 4.6 MB | 1.6 MB | 1.2 MB |
| Music and sounds | 1.7 MB | 1.7 MB | 1.7 MB |
| 2D animations | 0.2 MB | 0.2 MB | 0.2 MB |
| **Sum** | **37.5 MB** | **32.4 MB** | **20.7 MB** |

- A device that reads ASTC downloads a little less: 31.9 MB and 20.6 MB.
- Before gzip, on the server, the sums are 54.4, 36.1 and 24.3 MB. The game's own question and Settings show these last two.
- Nobody downloads all of it at once: a floor, a fight or the town asks for its own files.

## 6. How a file is packed

**Models** (`tools/web/pack_glb.py`; read by `src/core/engine/gltf/packed_model.cpp`). Every `.glb` of the fighters, the town and the battle stage becomes a packed file:

- whole numbers (which points make a triangle, which bones pull a point) are kept exactly; positions to 14 bits of the model's box, turns to 14, normals and weights to 8;
- each list is stored as the difference from the number before, one byte column at a time, and all of it with zlib;
- pictures are WebP. The game unpacks the file to the plain `.glb` in memory when it loads it, so nothing after that is new.

The files in the project and the Windows version do not change.

**ASTC** (`tools/web/pictures.py`). For a device whose graphics chip reads it, each picture is also tried as ASTC, and used **only when that file is smaller than the WebP**: 8×8 first; 6×6 where
8×8 loses too much of the picture (measured against the source; what is see-through does not count); else the WebP stays. The result:

| | High quality | Small files |
|---|---|---|
| Atlas pages (figures cut out of a see-through page) | 18 of 29 are ASTC | 11 of 29 are ASTC |
| Models' colours | WebP is smaller almost everywhere | the same |
| Bump pictures | never ASTC: blocks lose the shape, and are larger | the same |
| What ASTC saves here | 0.4 MB | 0.1 MB |

So ASTC now saves little download, because WebP improved with the qualities. Its other gain stays: an ASTC page takes 4 to 16 times less graphics memory.

## 7. The qualities

**Three since 2026-12-28** (the owner: the web in the PC's quality). The question and the settings row are now **Graphics quality**: High, Medium, Low. The choice also sets how the game draws
([27](27_GRAPHICS_OPTIONS.md) §1.2).

| | High (`full`, new) | Medium (`high`) | Low (`small`) |
|---|---|---|---|
| Everything there is to download | 109 MB | 59 MB | 43 MB |
| Models' pictures | the PC's own size, up to 2048 | up to 512; the hero and the Thicketoad 1024 | up to 512 |
| Bump pictures | the PC's size | the same size as the pictures | half |

- A file comes only when the game needs it, as before; nobody downloads the whole sum at the start. The sums grew since §6 because the town and more 3D models were added.
- `pack_glb.py` writes `.full.glb` from the PC's own model, only where it differs from the Medium file; `"variants"` names it `full.webp`, `full.astc`. Files that are the same are shared.
- A choice saved before (`high`, `small`) stays, as Medium and Low, and is not asked again.
- Tried in Chrome on the PC: the question, High chosen, the PC's files downloaded. The stream tests were updated but not run.

The rest of this section describes the first two qualities, as built on 2026-12-25; "high quality" there is today's Medium, "small files" today's Low.

`tools/web/web_parts.json` `"quality"` holds both; the numbers can be changed there.

| | High quality | Small files |
|---|---|---|
| Models' pictures | up to 512 pixels, the hero and the Thicketoad 1024 | up to 512 |
| Bump pictures | the same size | half the size |
| WebP quality: models / atlas pages / floors | 85 / 90 / the JPEG as it is | 75 / 70 / 72 |

- **The first download asks.** New Game or a save slot, with no quality chosen yet, opens "Which download would you like?" with the size of each. Until it is answered the title downloads nothing
  beyond the start data (`cDownloads::f_Hold`); the first floor's files are then asked for in the chosen quality. On a phone the small one is
  marked, on a computer the high one. The title itself asks nothing, so the language can be changed first. Esc goes back.
- **It asks only once** (the owner, 2026-12-27): the settings are read again when the browser's saved files arrive, so an answer already given is
  found. Built with the Windows version; not tried on the web yet.
- **Settings > Graphics quality**, in the game and on the title, changes it. The rows show only the names: the sizes went away on 2026-12-28 (the owner: a player only needs the size of the download that is running, which the download box shows). The game saves, restarts, and downloads only what is missing, and only of the quality in use.
- **The saved quality is read after the title is up** on the web. Whoever waits for files by then waits for the files of that quality (`cFileGate::f_UseQuality`); until 2026-12-28 the first floor went on waiting for the other quality's files, for ever. Files waited for that nobody fetches are asked for again. Test: `stream.late_quality`.
- **Files already here are kept.** Each quality's files have their own names, and the cache checks every one by its md5. Changing back and forth downloads nothing twice; a file whose content changed in a
  new version is replaced.
- **ASTC or WebP is not asked:** the game sees what the device reads. This replaces the old "Download format" choice ([26](26_WEB_DOWNLOAD_ON_DEMAND.md) §4.6).
![High quality on the left, small files on the right](models_3d/download_qualities.jpg)

- In the list the web build writes (`web_files.json`), the named files are the high ones; `"variants"` names the copies: `small.webp`, `small.astc`, `high.astc`.

**Tests:** `tools.file_plan` (packing, the choice of ASTC, the copies), `unit.gltf_model_test` (two packed models against their sources; a model whose picture is kept under another name, 2026-12-26: the small download's ground was white), `unit.downloads_test` (changing the quality back and forth),
`unit.title_screen_test`, and the stream tests `first_quality`, `format_switch`, `title_format`, `format_hidden`, `astc_battle`, `small_battle`. Not tried on a real phone yet.
