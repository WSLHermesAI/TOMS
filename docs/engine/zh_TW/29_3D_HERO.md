> 英文原文：[29_3D_HERO.md](../29_3D_HERO.md)

# 29. 3D 戰鬥者：主角、苔蛙和頭目

**狀態（2026-12-24）：** Windows 版已經放進遊戲，網頁版也有（§8）。主角（劍、弓、法杖）和苔蛙以 3D 戰鬥，而且面對面；主角在樓層走動時也是 3D。
2026-12-24 起，頭目在 Windows 版也是 3D（§10）。2026-12-25 起所有怪物都是 3D（[31](31_LOW_POLY_MONSTERS.md)）；2026-12-28 起不再有 2D 戰鬥，它的程式、動畫、圖片和工具都已刪除。

![遊戲裡的 3D 主角和苔蛙](../models_3d/battle_3d_fighters.jpg)

**負責人的回答（2026-12-23）：**

| 問題 | 回答 |
|---|---|
| Q246 3D 主角 | 目前夠好了。要兩個模型：戰鬥一個、在關卡走動一個，因為鏡頭看到的東西不同。模型和動畫分開，換模型不會影響動畫 |
| Q247 3D 戰鬥 | 要：兩個都放進戰鬥，主角面向怪物，不是面向鏡頭 |
| 武器怎麼綁定 | 武器有自己的模型和動畫，主角每種武器有自己的動畫。箭的安裝、移動和特效由程式控制。用編輯器綁定 |

## 1. 怎麼看

- **在遊戲裡：** 照常玩就看得到。沒有東西要切換：2D 圖和 `--actors-3d` 已移除（2026-12-28）。
- **在編輯器裡：** 按兩下 `Editor\ActorEditor.cmd`（§4.3）。
- **每把武器都有 3D 外觀：** 戰錘有自己的模型（`tools/model3d/make_war_hammer.py`、`weapon_war_hammer.glb`），沒拿武器時主角用拳頭打
  （`actors3d.json` `hero_unarmed`）。兩者都用原有的動畫。
- **自動測試**只有在要求時才畫 3D 戰鬥（情境檔的 `"battle3d": true`）；沒有要求時，戰鬥沒有人物，只有規則和畫面介面。觀看重播時會畫；隱藏的快速執行
  （`--sim`）不畫，除非加上 `--sim-draw`。2026-12-28 以前錄的重播不再吻合。

## 2. 檔案

全部在 `assets/media/actors3d/`。**模型檔裡沒有動畫，動畫檔裡沒有模型。**

| 檔案 | 內容 | 三角形 | 大小 |
|---|---|---|---|
| `hero_battle.glb` | 近鏡頭用的主角：戰鬥和 3D 城鎮 | 30,000 | 3.2 MB |
| `hero_walk.glb` | 走動用的主角：從遠處看，所以比較輕，頭比較大 | 10,000 | 1.1 MB |
| `hero_sword_clips.glb`、`hero_bow_clips.glb`、`hero_staff_clips.glb` | 主角拿該武器的 11 個動畫（劍有 14 個），兩個模型共用 | 無 | 各 0.3–0.4 MB |
| `weapon_sword.glb`、`weapon_staff.glb`、`weapon_bow.glb` | 單獨的武器 | 1,500 | 0.3–0.7 MB |
| `weapon_bow_clips.glb` | 弓自己的動畫：弓弦 | 無 | 12 KB |
| `arrow.glb` | 一支箭 | 很少 | 4 KB |
| `thicketoad.glb`、`thicketoad_clips.glb` | 苔蛙和牠的 13 個動畫 | 3,000 | 1.0 + 0.4 MB |

**主角的動畫：** `idle`、`charge`、`attack`、`attack_big`、`miss`、`hurt`、`hurt_big`、`die`、`win`、`walk`、`run`。劍另外有三個，用在跳向怪物：`jump_in`、`land`、`jump_back`
（[41](../../gameplay/zh_TW/41_BATTLE_COMMANDS.md) §4）。

**多種武器共用三個模型：** 各種劍用劍，魔杖用法杖，長弓用弓。雙短刀是兩把縮小的劍，左手反握，動作和劍相同（2026-12-24）。沒有設定的武器會用 2D 顯示，現在只剩戰鎚。

## 3. 怎麼做的

**2026-12-26 重新製作了主角，** 因為負責人覺得原來的很難看。問題有兩個：第一張圖的頭髮細而毛躁，又有鬆脫的帶子，做成模型就變得破碎；走動用的輕量版
則是裂開的（第 5 點）。

![上：城鎮裡原來的主角；下：新主角](../models_3d/hero_before_after.jpg)

1. **圖片：** 在 ComfyUI 用 Qwen Image 重畫主角：幾束大而清楚的頭髮、厚實而沒有垂掛物的衣服、手腳張開、握拳、沒有披風。提示文字在 `tools/model3d/make_hero.py`。
2. **模型：** TRELLIS.2（[28](28_AI_3D_MODELS.md)），150,000 個三角形。
3. **臉和輕量版**（第 1 到 3 點就是這些指令；每一步之間先看圖再挑選）：
   ```
   python tools/model3d/make_hero.py paint
   python tools/model3d/make_hero.py model m2:a_2:7
   python tools/model3d/make_hero.py face m2
   copy Build/art_out/hero4/m2.glb Build/art_out/models/hero_v2.glb
   python tools/model3d/lighten.py Build/art_out/models/hero_v2.glb --kind creature --triangles 30000 --texture 2048 --detail 700 --face Build/art_out/hero4/face_a_1.png 0 0.38 0.26
   ```
   - `--detail 700` 做出更細的外皮，衣服才不會破。
   - `--face` 把一張正面圖畫到臉上。TRELLIS.2 會把眼睛做糊，所以先算出模型自己的正面圖，重畫臉部，再放回同一個位置。
4. **骨架：** UniRig（[28](28_AI_3D_MODELS.md) §7），存成 `hero_v2_rigged.glb`。鎮民、頭目和怪物繼續使用舊主角（`hero_boy`）的骨架，因為他們的動畫是依它製作的。
5. **遊戲用的檔案：** `python tools/model3d/make_actors_3d.py` 會產生 §2 的所有檔案。走動用的版本由戰鬥版減少三角形而來。2026-12-26 起會先把分開的頂點接合；
   以前沒有接合，減少三角形時兩邊會分開，臉和衣服就出現裂縫。

**修改動作：** 姿勢是 `tools/model3d/hero_poses.py` 和 `toad_poses.py` 裡的數字：拳頭和腳在哪裡、武器指向哪裡、身體怎麼轉、在第幾秒。
改一個數字，執行 `make_actors_3d.py`，再到編輯器裡看。

**更換模型：** 只要骨頭名稱相同，任何模型都能用同一組動畫。少了骨頭時，單元測試會指出來。

### 3b. 走路和跑步（2026-12-30）

主角和鎮民的 `walk`、`run` 由 `tools/model3d/gait.py` 逐步算出，每一格都有一個姿勢。以前各只有四個姿勢，膝蓋彎著、拳頭舉高，
而且不管地面移動多快都用同一個速度播放，所以腳會滑。

- **腳：** 腳跟先著地，再放平，然後由腳掌滾到腳尖離地。踩在地上時，腳往後移動的速度和地面相同。
- **髖部：** 腳剛著地時最低，經過支撐腿時最高，並移到支撐腿上方。肩膀往相反方向轉。
- **手臂：** 自然下垂擺動，跑步時才彎曲。拿武器的手擺動較小：劍朝前放低，弓平放在身側，法杖直立當手杖
  （`hero_poses.py` 的 `sword_arm`、`staff_arm`、`bow_arm`）。
- **速度：** `actors3d.json` 的 `"pace"` 是動畫每秒前進幾個身高（走 0.95、跑 2.25，也就是 `gait.py` 的 `PACE`）。`cActor3D::f_PaceTo`
  依它加快或放慢動畫，用在城鎮、樓層和過場動畫。改了 `gait.py` 的步幅或時間後，要把新的 `PACE` 寫進去。
- 從走變成跑時，接著同一隻腳繼續。
- 頭目保留自己沉重的走法（`hero_poses.py` 的 `step`、`boss_poses.py` 的 `stomp`）。

### 3c. 兩段用文字產生的劍動作（2026-12-30）

主角拿劍時的 `attack` 和 `hurt`（小刀、戰鎚、雙匕首和空手共用同一個檔案，也一樣）來自 Kimodo（[28](28_AI_3D_MODELS.md) §9），不是關鍵姿勢。
他的弓和法杖，以及 Leo 的所有動作都和以前一樣。

- **動作資料：** `tools/model3d/motions/hero_slash.json` 和 `hero_hit.json`，各是一次嘗試中挑出的片段。重新製作動作時不需要 Kimodo。
- **調整：** `make_actors_3d.py` 裡主角的 `"motions"`；每個數字的意思寫在 `motion.py`。揮劍加快，讓劍刃在 0.18 秒（遊戲的命中時間）到達前方，
  兩段都回到持劍的站姿。`hurt` 的雙手用站姿的手，再加上原動作手部移動的 45%。
- **改回關鍵姿勢：** 拿掉 `"motions"`，再執行 `make_actors_3d.py hero`。
- **站著的主角被打中時，現在會播放 `hurt`，** 每種武器都一樣（`battle_system_fx.cpp` 的 `f_ShowDamage`）。以前被打中從不播放它，他只會被推一下。
  他自己的攻擊、瞄準、跳躍和倒下不會被打斷。由 `scenario.battle_hero_hurt` 檢查。
- **不是每次都看得到：** 小型怪物出現點擊提示時，鏡頭靠近怪物，主角被打中時不在畫面裡。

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
| `smooth`、`rim`、`soft` | 讓角色更好看：載入時變圓（0 到 2）、輪廓的亮光、柔和光線（0 到 1）（[30](30_LOW_POLY_LOOK.md) §8） |
| `shine` | 光滑和金屬部位反射的燈有多亮，0 到 4（[gameplay/42](../../gameplay/zh_TW/42_MODERN_BATTLE.md) §5.1） |
| `shot` | 箭：拿在哪裡、飛多久、弧度、尾跡、命中時的特效和音效 |

全部欄位見 `src/core/game/systems/actors/actor_book.h`。

- 特效名稱寫 **`@release`**，表示「這把武器在目前等級的特效」（`weapon_play.json`）。
- **位置**可以是骨頭（`hand_r`）、武器（`weapon`），或武器上的一點（`weapon:string`）。

### 4.2 箭

箭由程式控制：*上弦* 把箭放到弦上並對準弓，*射出* 讓它飛出去，在打中的那一刻落在怪物的皮膚上。飛行時間、弧度和特效都是資料裡的數字。

### 4.3 編輯器

`Editor\ActorEditor.cmd`，或 Visual Studio 的 `actor_editor` 項目（F5）。2026-12-28 起改用 Qt 視窗，有中文和英文：右上角的按鈕切換語言，
其他編輯器也會跟著改變。

![角色編輯器：弓的攻擊，箭在空中](../models_3d/actor_editor_zh.jpg)

1. **選角色**（左上），再選目標：練習木樁或任何怪物。輸入名稱的一部分就能找到。
2. **選動畫。** 它會在戰鬥場景裡重複播放，包含武器、箭、特效和音效。
3. **修改時間：** 拖動時間軸上的標記。紅色是打中的時間。
4. **修改綁定的東西**（右邊）：新增特效或音效，選擇位置，移動、轉動、縮放。武器的握法和箭在下方。數字可以直接輸入，也可以左右拖動它的名稱來調整。
5. **看仔細：** 拖動滑鼠轉鏡頭、滾輪拉近，或按 「戰鬥鏡頭」、「側面」、「正面」、「背面」。「速度」最慢可以到 0.05。「顯示所有位置點」會標出所有
   可以綁定的位置。
6. **存檔**（Ctrl+S）會寫入 `actors3d.json`。Ctrl+Z 復原，Ctrl+Y 重做。空白鍵播放或暫停，左右方向鍵後退或前進一格。遊戲啟動時會讀取這個檔案。

編輯器用的是遊戲自己的程式，所以看到的和遊戲裡相同。

**不開視窗，把每個動畫存成圖片：**
```
Build\windows-release\bin\actor_editor.exe --actor=hero_bow --target=1 --pictures=<資料夾>
```

**程式**（`tools/actor_editor/`）：`cActorEditor` 是場景與播放，不認識視窗；`cActorView` 顯示它的畫面；`cActorLine` 是時間軸，
`cActorForm` 是右側，`cActorWindow` 是其餘部分。中文字在 `tools/studio_common/i18n/zh_TW/actor_editor.json`；
`actor_editor --self-test` 會播放每個動作，並檢查右側欄位、時間軸和兩種語言。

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

前四個在 `src/core/game/systems/actors/`，最後一個在 `systems/floor/`。戰鬥的部分是
`battle_system_actors.cpp`（2D 與 3D 共用的 `cFighterView` 介面已隨 2D 戰鬥移除）。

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
- **還沒在手機上測量。** 網頁版見 §8。

## 7. 苔蛙

- 牠的圖片重畫過，手臂離開身體（[28](28_AI_3D_MODELS.md) §7），所以手臂動的時候不會拉到肚子。
- **13 個動畫：** `idle`、`charge`、`attack`、`attack_lunge`、`attack_sweep_low`、`attack_sweep_high`、`attack_slam`、`attack_cast`、`power`、`special`、
  `transform`、`hurt`、`die`。
- **下一隻 3D 怪物**需要：`actors3d/` 裡的模型和動畫、`actors` 裡一筆、`monsters` 裡一筆。不用寫程式。

## 8. 網頁版（2026-12-23）

![Chrome 裡的網頁版：三種武器對苔蛙，以及第 1 層的英雄](../models_3d/web_3d_fighters.jpg)

在這台電腦的 Chrome 裡測試過，**已發佈為第 39 版**。網頁版和 Windows 一樣開啟 3D 角色。它們的檔案在第一次需要時才下載
（[26](26_WEB_DOWNLOAD_ON_DEMAND.md) §3）：英雄和他裝備的武器一起，苔蛙和它的戰鬥一起。

**第 39 版之後**（負責人 2026-12-23，Q249、Q250 都同意），已建置並測試，第 40 版起上線：第一場戰鬥開始時的停頓消失了，模型的圖片也變小了。

| 大小 | 第 38 版（2D） | 第 39 版 | 第 39 版之後 |
|---|---|---|---|
| 標題畫面之前（`.wasm` + `.data` + `.js`），伺服器壓縮後 | 5.9 MB | 5.9 MB | 5.9 MB |
| 到第一場戰鬥為止，需要時下載的檔案 | 7.2 MB | 12.5 MB | 11.0 MB |
| 所有需要時才下載的檔案（WebP 圖頁） | 15.0 MB | 22.0 MB | 19.9 MB |

| 速度，RTX 4070 上的 Chrome | 關閉 3D | 開啟 3D（第 39 版） |
|---|---|---|
| 戰鬥，不限制幀率 | 770 fps | 808 fps |
| 樓層，不限制幀率 | 1,385 fps | 1,442 fps |
| 戰鬥，處理器放慢 4 倍、手機版面：每幀處理器時間 | 5.7 ms | 7.1 ms |
| 新遊戲，第一場戰鬥開始時的停頓 | 398 ms | 397 + 164 + 94 ms；第 39 版之後：沒有超過 40 ms 的 |
| 同上，多執行緒版本 | 未測量 | 402 + 106 ms |

- **玩的時候，3D 沒有看得出來的負擔。** RTX 4070 上的 fps 差別只是誤差。
- **第一場戰鬥的開始：** 第 39 版在這台電腦上比 2D 多停約 0.26 秒。現在檔案在故事對話時就下載並讀取，每幀一個
  （`cActorCast::f_Ahead`、`f_StepAhead`；對話用 `sFightSoon` 預告戰鬥），2D 角色和手繪背景只在要顯示時才讀取
  （2D 戰鬥與背景圖已在 2026-12-28 移除）。樓層上的怪物也用同樣方式提前讀取。
- **還有一個舊的停頓：** 故事對話開始時約 0.2 秒，第 38 版也一樣。
- **還沒測量：真正的手機。** 放慢電腦的處理器，並不能說明手機的繪圖晶片。
- **只有網頁版的模型圖片變小**（`tools/web/pack_glb.py`，建置網頁版時執行；大小在 `web_parts.json` 的 `pictures`）：戰鬥主角從
  2048 變 1024 像素，走路的主角和武器從 1024 變 512，苔蛙仍是 1024、只重新儲存。戰鬥畫面看不出差別。桌面版和編輯器仍讀完整的圖。

## 9. 3D 的城鎮居民：共用一套動畫（2026-12-24）

![麵包師、小托和米菈做出每一個共用的動畫](../models_3d/town_people_clips.jpg)

從 2026-12-27 起，21 個居民全部以 3D 模型在城鎮裡走動（[文件 40](../../gameplay/zh_TW/40_TOWN_PEOPLE.md)）。**他們都播放同一個檔案
`folk_clips.glb`**（0.3 MB）。每個人自己的檔案只有模型：4,000 到 6,000 個三角形、1024 的貼圖、0.8 到 1.0 MB。

| 動畫 | 什麼時候播放 |
|---|---|
| `idle`、`walk` | 站著、走路；走路動畫的快慢跟著實際速度 |
| `look` | 走到一半停下來 |
| `talk` | 頭上有台詞 |
| `nod`、`sway`、`hop` | 工作：挖或敲打；掃地或揉麵；叫賣、玩耍 |

**為什麼一套動畫能用在所有身材。** UniRig 給每個模型一副自己的骨架。`person_blender.py` 把它換成主角的：

1. 依位置找出髖部、脊椎、手臂和腿，改成主角的骨頭名稱。手指等多餘的骨頭併入手掌。
2. 把手臂和腿彎成主角的靜止姿勢。
3. 縮放模型，讓髖部和主角一樣高。真正的身高由 `actors3d.json` 的 `"scale"` 和 `town_people.json` 的 `"height"` 決定。
4. 身體寬的人，可以在所有動畫裡把手臂張開一點（`arms_out`，麵包師是 14 度）。
5. 圍裙底下還藏著一層布，動起來會穿出來；`make_actors_3d.py` 的 `apron`（從下襬到腰帶）會把那一層拿掉。

**新增一個人：**

1. 在 `paint_people.py` 寫好圖片的描述，執行 `python tools/model3d/paint_people.py <名字>`，選一張圖。
2. 用那張圖執行 `make_model.py`，再執行 `lighten.py --kind creature --triangles 6000 --detail 420`。圍裙或裙子出現深色破洞時，改用
   `--triangles 14000`（麵包師就是這樣）；裙子破掉或消失時用 `--detail 800` 或 `--thin`（[28](28_AI_3D_MODELS.md) §4）。
3. UniRig（[28](28_AI_3D_MODELS.md) §7），在 `make_actors_3d.py` 的 `PEOPLE` 加一筆，再執行 `python tools/model3d/make_actors_3d.py <名字>`。
   它會印出 `"scale"`。
4. `actors3d.json` 加一行（`"base": "folk"`），`town_people.json` 加上 `"actor"`。不用寫程式。

**要改所有人的動作：** 改 `folk_poses.py` 的數字，再執行 `make_actors_3d.py folk`。

**還不夠好的地方：** 和主角一樣，臉不會動、手永遠是拳頭；也沒有人拿工具。

## 10. 3D 頭目：也共用一套動畫（2026-12-24）

![16 個 3D 頭目](models_3d/bosses.jpg)

有彩繪外觀的頭目現在都是 3D：25 種外觀、37 隻怪物，另外還有苔蛙。**牠們都播放同一個檔案 `boss_clips.glb`**（0.3 MB，動畫名稱和命中時間
與苔蛙的 13 個動畫相同）。每個頭目自己的檔案只有模型：20,000 個三角形（2026-12-31 之前是 14,000，見 [28](28_AI_3D_MODELS.md) §10）、2048 的貼圖，因為頭目離鏡頭很近。

| 3D 模型 | 使用它的怪物 |
|---|---|
| `boss_gearjaw` | 齒顎哨兵；鏽顎守門者 |
| `boss_thornveil` | 荊幕騎士（拿長矛） |
| `boss_hexwhisker` | 咒鬚術士（拿法杖）；蒙面竊賊貓（空手） |
| `boss_cragmaul` | 碎岩巨鬼；篡位巨鎚王 |
| `boss_hoardmaw` | 貪寶獸；千牙供奉獸 |
| `boss_vorkath` | 沃卡司；巫師王沃卡司 |
| `boss_astrowl` | 星辰梟法師；神殿守衛 |
| `boss_gravewarden` | 守墓骷髏騎士（拿火炬）；空洞之神（空手） |
| `boss_chronoknight` | 時計騎士（拿盾）；灰面、夜之幻影騎士 |
| `boss_glacibear`、`boss_sphinxie`、`boss_hearthound`、`boss_grimoox`、`boss_cragtortle`、`boss_fungolem`、`boss_hivebear` | 同名的頭目；沙帷先知（小斯芬克斯）、魔典守衛（魔典牛）、沉睡的巨像（晶岩龜） |

- **借用別人外觀的怪物，仍有自己的顏色**（`enemies.json` 的 `"tint"`），和 2D 一樣。
- **武器是獨立的檔案**（`boss_thornveil_spear.glb` 等），由 `actors3d.json` 的 `attach` 放到手上。
- **和原圖不同的地方：** 全部改成兩腳站立、雙手空出來。所以貪寶獸沒有寶箱，蜂巢熊沒有蜂巢和翅膀，魔典牛把書穿在胸前。
- **原本沒有彩繪圖的九個頭目**（Q257，2026-12-24，由 Claude 代選）：每個畫了兩種設計。選 A 的是石巨人、史萊姆王、蝠群之母、骸骨學者、雙生巨像；
  選 B 的是怨靈詩班、叛徒隊長、鐘樓守衛、心魔・青霄。檔案是 `boss_golem`、`boss_slime_king` 等。2D 模式和樓層地圖上仍是原來的小圖。
- **眼睛** 要畫成明亮、不反光的：又黑又亮的眼睛，TRELLIS.2 會做成洞。**很薄的布**（蕾絲、第二層裙子）會不見，所以蝠群之母改穿一件厚外套，不是圖裡的洋裝。

![九個頭目在戰鬥中](../models_3d/nine_bosses_fight.jpg)

![九個頭目各有 A、B 兩種設計](../models_3d/nine_bosses.jpg)

**製作或修改一個頭目：**

1. `paint_bosses.py <名字>`：把概念圖重畫成站直、手臂張開、雙手空著。武器另外畫一張。
2. `make_bosses.py <名字>`：做出模型、較輕的版本和骨架，顯示卡約需 3 分鐘。
3. `make_actors_3d.py <名字>`：換成共用的骨架，並印出 `"scale"`；乘上 0.88 就和原來的 2D 圖一樣高。設定在 `BOSSES`：`head` 讓大頭或頭盔整塊一起動，`arms_out` 讓手臂離開寬的身體。
   圓滾滾的身體，UniRig 給的骨頭比較少，缺的會自動補上。
4. `actors3d.json` 的 `actors` 加一行（`"base": "boss"`），`monsters` 加一行。不用寫程式。

**要改所有頭目的動作：** 改 `boss_poses.py` 的數字，再執行 `make_actors_3d.py boss`。

**大小：** 每個頭目 1.6 到 3.9 MB，全部 66 MB；一場戰鬥只讀取自己的頭目。**網頁版從第 40 版起也有**（2026-12-24），圖片較小。

**三隻普通怪物也用同一組動畫**，每隻 800 個三角形：[31](31_LOW_POLY_MONSTERS.md)。

**還不夠好的地方：** 臉不會動，所有頭目的動作都一樣。最大的三隻（篡位巨鎚王、千牙供奉獸、夜之幻影騎士）頭頂仍會被名稱列擋住，和 2D 時一樣。
