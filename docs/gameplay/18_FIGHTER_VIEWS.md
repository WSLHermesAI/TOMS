# 18 — Recording frames without a window

中文：[zh_TW/18_FIGHTER_VIEWS.md](zh_TW/18_FIGHTER_VIEWS.md).

This document described one interface for 2D and 3D fighters (`FighterView`). **The 2D battle was removed on 2026-12-28** (the owner: "no more 2D battle file and resources"): every fight is in 3D ([engine/29](../engine/29_3D_HERO.md)).
The interface went with it. How the game records its picture without a window stays:

```
toms_game.exe --scenario=tests/scenarios/battle_bow --scenario-test --fixed-dt=33 --design=1024x768 ^
              --frames=150 --record=<folder> --record-from=20 --record-step=2
python tools/frames_to_gif.py <folder> out.gif --fps 15 [--crop x,y,w,h] [--width 640] [--keep]
```

- `--record=<folder>` saves `frame_00000.png`, `frame_00001.png`, ... (every frame from `--record-from`, or every
  `--record-step`th, up to `--frames`).
- A run with `--screenshot` or `--record` draws into a **hidden window**: nothing flashes on the desktop. The same
  holds for `gltf_viewer --screenshot`.
- `tools/frames_to_gif.py` merges the frames (deleted afterwards unless `--keep`). With `--fixed-dt=33` and
  `--record-step=2` the GIF runs at 15 fps.
