> 英文原文：[29_3D_HERO.md](../29_3D_HERO.md)

# 29. 3D 戰鬥者：主角和苔蛙

**狀態（2026-12-23）：** Windows 版已經放進遊戲。主角（劍、弓、法杖）和苔蛙以 3D 戰鬥，而且面對面；主角在樓層走動時也是 3D。
其他怪物還是 2D，可以和 3D 角色出現在同一場戰鬥。

![遊戲裡的 3D 主角和苔蛙](../models_3d/battle_3d_fighters.jpg)

**負責人的回答（2026-12-23）：**

| 問題 | 回答 |
|---|---|
| Q246 3D 主角 | 目前夠好了。要兩個模型：戰鬥一個、在關卡走動一個，因為鏡頭看到的東西不同。模型和動畫分開，換模型不會影響動畫 |
| Q247 3D 戰鬥 | 要：兩個都放進戰鬥，主角面向怪物，不是面向鏡頭 |
| 武器怎麼綁定 | 武器有自己的模型和動畫，主角每種武器有自己的動畫。箭的安裝、移動和特效由程式控制。用編輯器綁定 |

## 1. 怎麼看

- **在遊戲裡：** 照常玩就看得到。*系統 > Debug: gameplay > 3D hero and monsters* 可以換回 2D 圖。`toms_game.exe --actors-3d=off` 只在那一次
  執行用 2D。
- **在編輯器裡：** 按兩下 `Editor\ActorEditor.cmd`（§4.3）。
- 自動遊玩和重播使用 2D 角色，這樣每次結果都相同。

## 2. 檔案

全部在 `assets/media/actors3d/`。**模型檔裡沒有動畫，動畫檔裡沒有模型。**

| 檔案 | 內容 | 三角形 | 大小 |
|---|---|---|---|
| `hero_battle.glb` | 戰鬥用的主角，鏡頭很近 | 14,000 | 2.5 MB |
| `hero_walk.glb` | 走動用的主角：從遠處看，所以比較輕，頭比較大 | 4,000 | 0.9 MB |
| `hero_sword_clips.glb`、`hero_bow_clips.glb`、`hero_staff_clips.glb` | 主角拿該武器的 11 個動畫，兩個模型共用 | 無 | 各 0.3 MB |
| `weapon_sword.glb`、`weapon_staff.glb`、`weapon_bow.glb` | 單獨的武器 | 1,500 | 0.3–0.7 MB |
| `weapon_bow_clips.glb` | 弓自己的動畫：弓弦 | 無 | 12 KB |
| `arrow.glb` | 一支箭 | 很少 | 4 KB |
| `thicketoad.glb`、`thicketoad_clips.glb` | 苔蛙和牠的 13 個動畫 | 3,000 | 1.0 + 0.4 MB |

**主角的動畫：** `idle`、`charge`、`attack`、`attack_big`、`miss`、`hurt`、`hurt_big`、`die`、`win`、`walk`、`run`。

**多種武器共用三個模型：** 各種劍用劍，魔杖用法杖，長弓用弓。沒有設定的武器會用 2D 顯示。

## 3. 怎麼做的

1. **圖片：** 在 ComfyUI 用 Qwen Image 重畫主角的設計（概念圖 606）：手腳張開、握拳、沒有長披風。披風是 11 月那次不好看的原因之一
   （[20](20_CHARACTER_ART.md) §4）。
2. **模型：** `make_model.py`，使用 TRELLIS.2（[28](28_AI_3D_MODELS.md)）。
3. **主角的輕量版：**
   ```
   python tools/model3d/lighten.py Build/art_out/models/hero_boy.glb --kind creature --triangles 14000 --texture 2048 --detail 420 --face Build/art_out/hero3/pictures/hero_face.png 0.01 0.36 0.26
   ```
   - `--detail 420` 做出更細的外皮，薄薄的上衣才不會破（用 220 會破）。
   - `--face` 把一張正面圖畫到臉上。TRELLIS.2 把眼睛做糊了，所以先算出模型自己的正面圖，用 Qwen Image 重畫眼睛，再放回同一個位置。
4. **骨架：** UniRig（[28](28_AI_3D_MODELS.md) §7）。
5. **遊戲用的檔案：** `python tools/model3d/make_actors_3d.py` 會產生 §2 的所有檔案。

**修改動作：** 姿勢是 `tools/model3d/hero_poses.py` 和 `toad_poses.py` 裡的數字：拳頭和腳在哪裡、武器指向哪裡、身體怎麼轉、在第幾秒。
改一個數字，執行 `make_actors_3d.py`，再到編輯器裡看。

**更換模型：** 只要骨頭名稱相同，任何模型都能用同一組動畫。少了骨頭時，單元測試會指出來。

## 4. 怎麼把它們綁在一起

### 4.1 資料：`assets/data/actors3d.json`

這個檔案說明哪個模型、動畫和武器是一組，以及動畫進行中會發生什麼。模型檔裡都沒有這些資料。

| 欄位 | 內容 |
|---|---|
| `hero` | 每種武器：戰鬥用哪個角色、走動用哪個角色 |
| `monsters` | 有 3D 角色的怪物 |
| `actors` | 所有角色。可以從另一個角色開始（`"base"`），只寫不同的地方 |
| `attach` | 武器：哪個模型、裝在哪根骨頭、移動和轉動多少 |
| `hitMs`、`stepM` | 動畫的哪一刻打中，以及為了打中會往目標走多遠 |
| `events` | 動畫的某個時間：特效、音效、箭上弦、箭射出 |
| `shot` | 箭：拿在哪裡、飛多久、弧度、尾跡、命中時的特效和音效 |

全部欄位見 `src/core/game/systems/actors/actor_book.h`。

- 特效名稱寫 **`@release`**，表示「這把武器在目前等級的特效」（`weapon_play.json`）。
- **位置**可以是骨頭（`hand_r`）、武器（`weapon`），或武器上的一點（`weapon:string`）。

### 4.2 箭

箭由程式控制：*上弦* 把箭放到弦上並對準弓，*射出* 讓它飛出去，在打中的那一刻落在怪物的皮膚上。飛行時間、弧度和特效都是資料裡的數字。

### 4.3 編輯器

`Editor\ActorEditor.cmd`，或 Visual Studio 的 `actor_editor` 項目（F5）。

![角色編輯器：弓的攻擊，箭在空中](../models_3d/actor_editor.jpg)

1. **選角色**（左上），再選目標：練習木樁或苔蛙。
2. **選動畫。** 它會在戰鬥場景裡重複播放，包含武器、箭、特效和音效。
3. **修改時間：** 拖動時間軸上的標記。紅色是打中的時間。
4. **修改綁定的東西**（右邊）：新增特效或音效，選擇位置，移動、轉動、縮放。武器的握法和箭在下方。
5. **看仔細：** 拖動滑鼠轉鏡頭、滾輪拉近，或按 *Battle*、*Side*、*Front*、*Back*。*speed* 最慢可以到 0.05。*show the places* 會標出所有
   可以綁定的位置。
6. **存檔**（Ctrl+S）會寫入 `actors3d.json`。Ctrl+Z 復原，Ctrl+Y 重做。遊戲啟動時會讀取這個檔案。

編輯器用的是遊戲自己的程式，所以看到的和遊戲裡相同。

**不開視窗，把每個動畫存成圖片：**
```
Build\windows-release\bin\actor_editor.exe --actor=hero_bow --target=1 --pictures=<資料夾>
```

### 4.4 在戰鬥裡

- **面向：** 不管站在哪裡，雙方都會轉向敵人。
- **打中的時刻：** 傷害數字、命中特效和怪物後仰，都在動畫打中的那一刻出現。長的動畫會從中間開始，所以打中不會晚於點擊後 0.45 秒。
- **怪物的攻擊**會提早開始，讓動作和傷害同時發生。
- **特效**從真正的 3D 位置開始。它們畫得比較靠近鏡頭，所以不會被身體切掉。
- **在樓層上，** 主角會轉向走動的方向，只有移動時腳才會動。

### 4.5 程式

| 類別 | 工作 |
|---|---|
| `cActorBook` | 資料：讀取、修改、寫入 |
| `cActorModels` | 檔案，每個只讀一次，在背景讀取 |
| `cActor3D` | 一個正在表演的角色：動畫、武器、箭、事件 |
| `cActorCast` | 現在誰是 3D，以及開關 |
| `cWalkHero3D` | 在樓層走動的主角 |

前四個在 `src/core/game/systems/actors/`，最後一個在 `systems/floor/`。戰鬥的部分是 `battle_system_actors.cpp`。3D 角色是另一種
`cFighterView`（[gameplay/18](../../gameplay/zh_TW/18_FIGHTER_VIEWS.md)）。

## 5. 已檢查

- `unit.actor3d_test`：正式的資料和檔案、箭和打中同時發生、劍打得到目標、武器握在手上、存檔。
- `tools.actor_editor_selftest`：在隱藏視窗裡播放每個角色的每個動畫。
- `scenario.battle_actors_3d`：雙方都是 3D 而且面對面的戰鬥。
- 46 個動畫都看過圖片，每種武器的戰鬥也看過錄下的畫面。

## 6. 還不夠好的地方

- **臉不會動。** 眼睛和嘴巴沒有骨頭。
- **手一直是拳頭，** 拉弓弦時也一樣。
- **頭髮和上衣不會自己擺動。**
- **苔蛙消失時，** 會稍微看到身體內部。
- **網頁版沒有這些檔案，** 也還沒在手機上測量。

## 7. 苔蛙

- 牠的圖片重畫過，手臂離開身體（[28](28_AI_3D_MODELS.md) §7），所以手臂動的時候不會拉到肚子。
- **13 個動畫：** `idle`、`charge`、`attack`、`attack_lunge`、`attack_sweep_low`、`attack_sweep_high`、`attack_slam`、`attack_cast`、`power`、`special`、
  `transform`、`hurt`、`die`。
- **下一隻 3D 怪物**需要：`actors3d/` 裡的模型和動畫、`actors` 裡一筆、`monsters` 裡一筆。不用寫程式。
