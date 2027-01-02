# 35. Recording a run's performance (2027-01-02)

The owner: check the whole game's performance while auto-play tests the balance: FPS, RAM, video memory, draw calls, triangles,
each file over 100 KB when it is loaded or let go, and a video, so a report read by its timeline shows where the trouble is.

**Status: built on Windows.** The F4 window ([25](25_PERFORMANCE.md)) shows the last seconds; this keeps a whole run.

## 1. Using it

1. Battle editor, **Auto-play (F7)**, step 1: any choice that starts runs (hidden, in windows, every ready-made player).
2. Step 2: tick **Record performance**. Length of each run: 10 minutes of game time (0: the whole run, about an hour for a climb at
   ×1). Speed: ×1, which is what a player gets.
3. **Start.** The runs play in their own window, one after another. When one ends, its page opens in the browser.
4. **Performance page** in the results makes the selected run's page again. **■ Stop all runs** ends the run and the ones waiting; the
   stopped run's page shows all up to there.

The video needs ffmpeg: `tools\get_ffmpeg.cmd`, once. Without it everything else is recorded and the page says so.

By hand: `toms_game --autoplay-quit --autoplay=<profile.json> --autoplay-out=<folder> --perf-record=<folder>`, then
`python tools/balance/make_perf_report.py <folder>`. `--perf-record` also works on a game you play yourself.

## 2. The page

`perf_report.html` in the run's folder (`log/autoplay/<run>/`), one local file (English / 中文); its video `perf_video.mp4` stays
beside it.

- **Charts on one timeline:** FPS; frame time (slowest frame, the processor's work, the card); files loaded ▲ and let go ▼; video
  memory (all, its textures); RAM; draw calls; triangles. Fights are shaded.
- **The video follows:** click a chart or a table row and it goes there; while it plays, the red line moves. Drag across a chart to
  zoom in, double-click for the whole run.
- **Worst moments:** each slow frame (50 ms or more; those less than a second apart together), its costliest parts (the section names of
  [25](25_PERFORMANCE.md)) and the files loaded in the second before.
- **By place:** each floor and fight: FPS, slowest frame, most draws, triangles and memory, how much was loaded.
- **Every file** loaded and let go, with a search; and **by file**: how many times it was loaded (more than once: let go and needed
  again) and what was still held at the end.

## 3. What the numbers are

- **No waiting for the screen.** A recorded run draws as fast as it can (`--perf-record` turns vsync off), so 600 FPS is normal and
  says how much is left. With vsync on, each of the video's pictures made the game wait about 70 ms, and the card's time read 16 ms
  whatever it did (measured 2027-01-02).
- **The video's cost is taken off.** Ten pictures a second are copied from the card, about 7 ms each (4.3 s of a 60 s run). That
  wait is measured apart and left out of the FPS and frame times; the page says how much it was. The pictures are made smaller and
  compressed on another thread and by ffmpeg at a low priority.
- **The card's clock jumps now and then** and gives a time of minutes for one frame. A time the last frames had no room for is left
  out.
- **Memory** is what Windows says the program uses. A file's size is what it holds in memory (a model's reckoned from its data), so the
  files add up to less than the total: drawing surfaces, the driver and all under 100 KB are the rest.
- Names in brackets, such as "(made: floor)", are what the game makes itself. Single sound effects are not listed; music is.
- **Above ×1** each frame does several frames' work of the game: good only for comparing runs at the same speed.

## 4. How it works

| Part | Where |
|---|---|
| What was loaded and let go | `src/core/engine/resource_log.h`: whoever holds something big keeps a `cResourceMark` beside it; when its owner goes, it notes the release. Costs nothing with no recording on |
| The record | `src/core/engine/perf_record.h`: `perf.jsonl`, a row of numbers each 0.1 s, a line for each change of place, slow frame and file; written as it goes |
| The video | `src/game/src/main_sdl/run_video.h`: 640 wide, 10 pictures a second, H.264. When the game stands still the last picture stays, so the video's time is the run's |
| In the game | `src/game/src/main_sdl/perf_run.h` (`--perf-record`) |
| In the editor | `src/editor/src/bed_perf_runs.h` (the tick box, the runs waiting, the pages), `auto_launch.h` |
| The page | `tools/balance/make_perf_report.py`, `perf_report_page.html` |

**A new kind of big thing** (a new cache, a new kind of file): give what holds it a `cResourceMark` and call `f_Set(file, place, bytes)`
when it is there. Nothing to do at its release.

Tests: `unit.perf_record_test`, `tools.perf_report`, `battle_editor.auto_tab`.
