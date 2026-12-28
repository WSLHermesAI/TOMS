> 英文原文：[18_FIGHTER_VIEWS.md](../18_FIGHTER_VIEWS.md)

# 18 — 不開視窗錄製畫面

這份文件原本說明 2D 與 3D 戰鬥者共用的介面（`FighterView`）。**2D 戰鬥已在 2026-12-28 移除**（擁有者：「不要再有 2D 戰鬥的檔案和資源」）：所有戰鬥都是 3D（[engine/29](../../engine/zh_TW/29_3D_HERO.md)）。
該介面也一併移除。仍然有效的是不開視窗錄製遊戲畫面的方法：

```
toms_game.exe --scenario=tests/scenarios/battle_bow --scenario-test --fixed-dt=33 --design=1024x768 ^
              --frames=150 --record=<資料夾> --record-from=20 --record-step=2
python tools/frames_to_gif.py <資料夾> out.gif --fps 15 [--crop x,y,w,h] [--width 640] [--keep]
```

- `--record=<資料夾>` 存成 `frame_00000.png`、`frame_00001.png`……（從 `--record-from` 起每一格，或每 `--record-step` 格，
  直到 `--frames`）。
- 帶 `--screenshot` 或 `--record` 的執行畫在**隱藏的視窗**：桌面上不會閃爍。`gltf_viewer --screenshot` 也一樣。
- `tools/frames_to_gif.py` 合併畫面（之後刪除，除非 `--keep`）。用 `--fixed-dt=33` 與 `--record-step=2` 時 GIF 為 15 fps。
