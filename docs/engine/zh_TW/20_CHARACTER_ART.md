> 英文原文：[20_CHARACTER_ART.md](../20_CHARACTER_ART.md)

# 20 — 戰鬥角色美術：手繪關鍵姿勢（B），以及備案 3D（C）

> **歷史紀錄。** **2D 戰鬥已在 2026-12-28 移除**（擁有者：「不要再有 2D 戰鬥的檔案和資源」）：所有戰鬥都是 3D（[29](29_3D_HERO.md)）。手繪主角、動畫組和產生它們的腳本（`make_hero_anim`、`make_hero_rig2d`、`make_hero_set`、
> `make_hero_poses`、`make_weapon_art`）都已刪除，git 裡仍找得到。`brawler` 檔案保留：那是動畫編輯器的範例，遊戲沒有用到。

**2026-12-23 用更好的工具重新試做 3D：** [29_3D_HERO.md](29_3D_HERO.md)。

擁有者（2026-11-02，[../../gameplay/zh_TW/17_WEAPONS_AND_PLAYS.md](../../gameplay/zh_TW/17_WEAPONS_AND_PLAYS.md) Q58）：
- **玩家的外觀：** hero_m 概念圖 606。
- **做法：** 戰鬥角色要看起來有動感，只用一張圖拆成零件再在動畫編輯器組合不夠。先試 **B（手繪關鍵姿勢）**；不夠好再試
  **C（3D glTF 模型）**。
- **新電腦：** 需要的東西都要能在新電腦上安裝（本頁與 `tools\setup_ai_art.cmd`）。

## 1. 三種做法比較

| | A. 一張圖拆成零件 | B. 手繪關鍵姿勢 | C. 3D glTF 模型 |
|---|---|---|---|
| 怎麼做 | 概念圖 → 零件 → 動畫編輯器（brawler，[18](18_NODE_EFFECTS.md) §5） | 每個姿勢是同一個角色的一張畫，以 sprite key 加上補間與特效播放 | 概念圖 → 3D 網格 → 骨架 → 動畫 → 戰鬥中用 glTF 繪製器 |
| 動態方向 | 只有一個朝向 | 畫出來的任何姿勢 | 完全自由；攝影機特寫 |
| 符合手繪風格 | 是 | 最好：每一格都是畫 | 需要手繪感或卡通著色器 |
| 主要風險 | 平面、紙娃娃感 | 畫與畫之間細節會飄移（IP-Adapter 維持臉與服裝） | AI 網格粗糙（手、臉、背面）；本機無法上貼圖；骨架與動畫需要新工具 |
| 新工具 | 無 | 無 | Hunyuan3D-2 模型、Blender（§4） |

## 2. B：需要什麼

全部由 **`tools\setup_ai_art.cmd`** 安裝（新電腦：`setup_new_pc.bat` 會詢問；見
[../../project/zh_TW/09_NEW_MACHINE_SETUP.md](../../project/zh_TW/09_NEW_MACHINE_SETUP.md)）。

| 部分 | 內容 | 放在哪裡 |
|---|---|---|
| GPU | 8 GB 以上的 NVIDIA 顯示卡（本機：RTX 4070，12 GB；一張圖約 20 秒） | — |
| ComfyUI | 伺服器，由 `AIGamestyle\_pipeline\tools\start_comfyui_with_flags.bat` 啟動（設定 `COMFY_EXTRA_ARGS=--disable-auto-launch` 可略過它的提問） | `AIGamestyle\_comfyui\ComfyUI`，連接埠 8188 |
| 模型資料夾 | ComfyUI 從 `ComfyUI\extra_model_paths.yaml` 設定的資料夾讀取模型（本機：`D:\Work\AI\models`） | — |
| 主模型 | **Juggernaut XL v9** `Juggernaut-XL_v9_RunDiffusionPhoto_v2.safetensors`（7.1 GB，Hugging Face RunDiffusion/Juggernaut-XL-v9） | `checkpoints` |
| ControlNet | ControlNet Union SDXL ProMax `controlnet-union-sdxl-promax.safetensors`（2.5 GB）：OpenPose 骨架讓身體擺出姿勢 | `controlnet` |
| IP-Adapter | `ip-adapter-plus_sdxl_vit-h.safetensors`（0.8 GB）：維持同一個人與同一套服裝 | `ipadapter` |
| CLIP Vision | `CLIP-ViT-H-14-laion2B-s32B-b79K.safetensors`（2.5 GB），IP-Adapter 需要 | `clip_vision` |
| 自訂節點 | ComfyUI_IPAdapter_plus、comfyui_controlnet_aux、ComfyUI-Inspyrenet-Rembg（去背） | `ComfyUI\custom_nodes` |
| Python | 腳本需要 Pillow 與 numpy（`pip install pillow numpy`） | — |

所有模型（含 sprite 工作流程的）共約 20 GB。依專案規則，**下載**模型沒問題；不會上傳任何專案內容。線上 3D 服務（ComfyUI 中的
Meshy、Tripo、Rodin 節點）**不使用**。

## 3. B：怎麼做

1. **選外觀：** `python tools/art/make_brawler_art.py concept --char hero_m --seeds 505,606,707,808`。圖片在
   `Build/art_out/hero_m/`。擁有者選了 606。
2. **畫姿勢：** `python tools/art/make_hero_poses.py --weapon bow --seeds 33,44`。武器的每個姿勢（腳本中的 `POSES`）用為該姿勢
   畫的骨架，加上選定的概念圖作為 IP-Adapter 參考，每個 seed 畫一張。輸出是 `Build/art_out/hero_bow/<姿勢>_<seed>.png`、
   去背的 `_cut.png`，以及 `sheet.png`。
3. **每個姿勢挑最好的 seed**，畫得不好的姿勢用新的 seed 重畫（`--pose attack --seeds 55,66`）。
4. **做出片段：** `python tools/art/make_hero_anim.py --weapon bow --pick idle=55 --pick charge=44 --pick miss=44
   --pick attack_big=44`。每個選用的姿勢用同一個框裁切（腳底保持在同一條線上），打包進 `assets/media/atlas/hero_bow.atlas`，
   並在 `assets/media/anim/hero_bow.anim` 中以 sprite key 加上短補間（擠壓、前衝、後座）播放：idle、charge、attack、miss、
   attack_big、hurt。`items.json` 中弓的 `battleAnim` 是 `{"character": "anim/hero_bow.anim"}`（沒有手持武器：武器是畫上去的）。
   片段可在動畫編輯器中微調；武器特效與受擊閃光照舊由戰鬥提供。
   - 畫不好的姿勢從好的姿勢做出來：放箭 = 滿弓加上彈出與後座；受傷 = 準備姿勢往後傾。
   - 畫的節點**不能叫 `body`**：戰鬥會把玩家的地圖 sprite 放到名為 `body` 的節點上（`Game::fitClipToCharacter`，給任何角色
     都能用的片段），那樣會蓋掉畫。
   - 片段長度依戰鬥的計時，不依美術：`attack_big` 與其他弓的片段一樣是 0.8 秒（`tests/scenarios/battle_bow_idle` 要求那時弓已放下）。

**目前結果（弓，2026-11-02）：**

| 姿勢 | 畫得好 | 選用 |
|---|---|---|
| idle（準備） | 是 | 55 或 66 |
| charge（滿弓） | 是 | 44 |
| miss（踉蹌） | 是 | 44 |
| attack_big（跳躍強力射擊） | 是 | 44 |
| attack（放箭） | 否：三輪後弓仍在錯的手上 | 由 charge 44 做出（步驟 4） |
| hurt（後仰） | 否：角色一直在瞄準 | 由 idle 做出（步驟 4） |

每個姿勢都是同一個人。有些姿勢（放箭、後仰）很難只靠骨架與文字提示畫出來。
在實際戰鬥中（2026-11-02），英雄在弓的每個狀態都會畫出來，battle_bow、battle_bow_charge 與 battle_bow_idle 用這些片段都通過。

## 4. C：需要什麼（如果 B 不夠好）

**模型已於 2026-12-26 移除：** 已經過時，而且授權不包含歐盟、英國和南韓。新的 3D 模型使用 TRELLIS.2（[28_AI_3D_MODELS.md](28_AI_3D_MODELS.md)）。

擁有者判斷 B 不夠好（2026-11-02：「看起來是一張靜態圖加上簡單晃動」），選擇 C。

| 部分 | 內容 | 說明 |
|---|---|---|
| 圖轉 3D | **Hunyuan3D-2** 形狀模型 `hunyuan3d-dit-v2-0.fp16.safetensors`（4.9 GB，Hugging Face tencent/Hunyuan3D-2，騰訊混元社群授權），放在模型資料夾的 `checkpoints`，用 ComfyUI 內建的 Hunyuan3D 節點執行；由 `tools\setup_ai_art.cmd` 安裝 | 從一張圖做出網格；內建節點不產生貼圖 |
| 貼圖 | Hunyuan3D-2 Paint，或把畫烘焙到網格上 | 上色模型需要更多 GPU 記憶體；先在 12 GB 上確認 |
| 骨架與動畫 | **Blender**（免費；`winget install BlenderFoundation.Blender`） | 自動綁骨外掛，然後手作片段或用有授權的本機動畫集 |
| 遊戲中 | 戰鬥用現有的 glTF 繪製器（蒙皮、PBR）畫 glTF 戰鬥者，位於背景與 UI 之間，加上手繪感或卡通著色器 | 標題畫面已經在畫 glTF |

**試做（2026-11-02）：**

```
python tools/art/make_hero_3d.py --seed 1
Build\windows-release\bin\gltf_viewer.exe Build\art_out\hero_3d\hero_1.glb
```

腳本把概念圖 606 的人物置中放在白色正方形上，由 ComfyUI 做出形狀（RTX 4070 約 40 秒：14.2 萬頂點、38.3 萬三角形），
並以從正面看到的概念圖顏色為每個頂點上色（COLOR_0）。

- **形狀：** 好。身體、頭、頭髮、披風、腰帶、腰包與靴子都有厚度；披風是身體後面獨立的一片。
- **顏色（第一次）：** 只有正面正確；側面與背面是條紋。

**每一面都有顏色（2026-11-02，擁有者：「ok do it」）。** 腳本現在用已安裝的模型（不需新下載）畫出其他面：從背面、兩側與左後方
（`VIEWS`）看到的網格深度，讓 ControlNet Union（depth 模式）在同一個身體上畫出那個視角，IP-Adapter（概念圖 606）維持人物與服裝。
每個頂點混合看得到它的視角（正面用概念圖），依各視角看它的正對程度加權；沒有視角看到的頂點取最近鄰的顏色；顏色再與鄰點平均兩次。
畫是 `Build/art_out/hero_3d/view_<名稱>_<seed>.png`；四面的模型圖是 `Build/art_out/hero_3d/views.png`。

過程中解決的問題：
- **披風的顏色：** 畫出的視角會把概念圖的藍色上衣畫在披風上，直到提示詞加權（`CAPE`，`(…brown leather cape…:1.5)`）並把
  IP-Adapter 降到 0.6。畫出棕色披風的 seed 設為預設（`--view-seeds 9,9,9,8`）；右後方視角畫出了臉，所以不用。
- **披風的斑點：** 披風比形狀的網格還薄，surface net 留下兩種方向的面與被 3-4 個面共用的邊。法線不看面的方向（取各面法線的主軸，
  朝外），面再重新排列方向；一個視角看到的薄片兩面都取那個視角的顏色。
- **表面：** 10 輪 Taubin 平滑（`--smooth`）。

仍粗糙的地方：額頭有一塊淺色（正面投影造成）、背面細節較柔（多張畫混合）、38.3 萬個三角形。

**骨架與片段（2026-11-02，擁有者：「yes」）。** 以 `winget install BlenderFoundation.Blender` 安裝 Blender 5.2 LTS
（腳本在 Program Files 下尋找，或設定 `TOMS_BLENDER`）。

```
python tools/art/make_hero_rig.py            （約 15 秒）
Build\windows-release\bin\gltf_viewer.exe Build\art_out\hero_3d\hero_rigged.glb --anim=draw
```

`make_hero_rig.py` 把概念圖的 OpenPose 關節（`make_brawler_art.JOINTS`：概念圖就是照它畫的）放到網格上，x 與 y 取自圖，
深度取自網格，另加一條沿披風背面往下的鏈（`joints.json`）。接著 Blender（`tools/art/hero_rig_blender.py`，無介面）：

1. **清理並減少網格：** voxel remesh（surface net 的網格有被 3-4 個面共用的邊，無法減面）、把顏色複製回來、減到約 3.8 萬面、
   刪除小的分離碎片（有它們時自動權重會失敗）。
2. **把顏色烘焙成貼圖**（2048²，`hero_rigged_colour.png`，打包進 GLB）：減面後的網格展 UV，把完整網格的顏色烘焙上去（Cycles）。
   2 萬個頂點的頂點色會讓臉變糊。
3. **建立骨架**（24 根骨頭：臀、脊椎、胸、頸、頭、手臂、腿、3 根披風骨、弓弦）並以 Blender 的自動權重**蒙皮**。
4. **加上弓**在左手（剛體）與弓弦，拉弓時弦的中段跟著右手。
5. **擺出片段**：以瞄準骨頭（手臂用簡單的兩骨 IK）擺姿勢、烘焙，每個片段匯出為一個 glTF 動畫：`idle`（2 秒，呼吸）、
   `draw`（1.8 秒：舉弓、滿弓、停住、放箭、回到 idle）、`charge`（1.2 秒，停在滿弓並微微顫動）。

弓手胸口朝向攝影機，朝 +x（畫面右方，戰鬥中敵人的位置）射擊。片段的 GIF：`Build/art_out/hero_3d/draw.gif`、`idle.gif`、
`charge.gif`。

仍粗糙的地方：臉偏糊（顏色來自 832 × 1216 的概念圖，臉約 150 像素寬）、滿弓時轉過去的頭多半只看到頭髮、片段由程式擺出
（可以在 Blender 中手動調整：開啟 GLB）。

**尚未做：** 在戰鬥中繪製 glTF 戰鬥者（用現有的 glTF 繪製器，位於背景與 UI 之間）、劍與法杖的片段、更清楚的臉（把概念圖直接
投影到貼圖，或另畫一張臉部特寫）。

**擁有者的判斷（2026-11-02）：** 3D 看起來很差；再試 2D，做法像 Spine。3D 之後可以透過 2D/3D 切換再試
（[../../gameplay/zh_TW/18_FIGHTER_VIEWS.md](../../gameplay/zh_TW/18_FIGHTER_VIEWS.md)）。

## 5. Spine 風格的 2D：同一副骨架上，各部位畫成多個姿勢

```
python tools/art/make_hero_rig2d.py          （弓；§3 畫好的姿勢）
```

`tools/art/make_hero_rig2d.py` 把畫好的關鍵姿勢（§3：idle 55、charge 44、miss 44、attack_big 44）做成骨架動畫，做法同 Spine：

1. **切割：** 每張畫依它自己的骨架（畫它時用的 OpenPose 骨架）切成 11 個部位：頭、軀幹、披風，以及近側／遠側的上臂、前臂、
   大腿與小腿。每個部位因此有四張畫，每個姿勢一張（手臂垂下、伸直對準目標、舉起；頭轉向）。弓與弓弦屬於近側的手（手附近細長
   的東西）；披風掛在身體後方；四肢只保留靠近自己骨頭的部分，所以畫在手臂旁的上衣與披風不會跟著手臂擺動。各姿勢的切割：
   `Build/art_out/hero_bow/parts/labels_<姿勢>.png`。
2. **圖集：** 44 個部位放在 `assets/media/atlas/hero_bow.atlas`，每個都以關節為中心（同一部位的各姿勢畫用同一個樞軸）。
3. **骨架與片段**（`assets/media/anim/hero_bow.anim`，可在動畫編輯器開啟）：臀、胸、頸、肩、肘、髖、膝。換姿勢時：骨頭先把目前
   的畫轉向下一個姿勢的關節角度一部分，接著換成下一個姿勢的畫（sprite key）完成動作。另外加上：呼吸、滿弓時的顫動、披風擺動、
   蹲下、跳起與落地。

| 片段 | 動作 |
|---|---|
| idle（1.6 秒，循環） | 呼吸：胸口前傾，手臂與頭跟著動，披風擺動 |
| charge（1.2 秒，循環） | 停在滿弓，持弓的手臂微微顫動 |
| attack（0.6 秒） | 放箭：拉弦的手往後彈，然後放下回到準備 |
| attack_big（0.8 秒） | 蹲下、跳起進入畫好的強力射擊、空中放箭、落地 |
| miss（0.7 秒） | 踉蹌後回來 |
| hurt（0.5 秒） | 被擊退、手臂揚起、回到準備 |

它取代弓 `battleAnim` 中 §3 的片段（`make_hero_anim.py`，每個狀態一張畫）；battle_bow、battle_bow_charge 與 battle_bow_idle 都
通過。GIF：`Build/art_out/hero_bow/gif/`（每個片段，以及實際戰鬥的 `battle_bow.gif`），用 `--record` 錄製（不開視窗）。

仍粗糙的地方：大幅換姿勢時，部位之間會有一兩格的小縫；換畫時弓的少數碎片會閃；切割依畫圖時的骨架，不是依畫本身，兩者不同處會
不準。下一步：劍與法杖用同樣方式（先畫它們的姿勢），以及弓的更多姿勢（單獨畫的放箭、受傷姿勢）。

### 5.1 劍與法杖：武器是獨立的部位（2026-11-02）

擁有者同意 Spine 的做法；劍與法杖也用同樣方式做，差別在於：**武器是獨立的部位**，不畫在姿勢裡。

- 畫在每個姿勢裡的武器每次都不一樣（一張畫兩把劍、法杖只畫一半），而概念圖的外觀（IP-Adapter）讓手臂一直垂下。所以：
  - **英雄的姿勢**用空著、握拳的手來畫：`make_hero_poses.py --weapon sword --empty-hands --cn 1.3 --ip 0.5`（骨架抓得更緊、
    概念圖複製得少：舉起的手臂現在會照骨架）；
  - **武器**單獨畫一次，直立的物品：`tools/art/make_weapon_art.py --weapon sword`（以及 `staff`）；
  - `make_hero_rig2d.py` 把它放在近側的手上（`WEAPON_PARTS`：長度、拳頭握的位置、每個姿勢的角度）。換姿勢時以直接的差值
    轉動，所以劈砍會從上方往前（舉起 -60° -> 劈下 120°）。畫家仍畫上的刀刃（細、灰、離身體遠）會被去掉。
- 姿勢（seed 在 `DEFAULT_PICKS`）：idle、charge、attack、miss、attack_big、hurt。某姿勢切割中沒有的部位（舉過頭的前臂）
  用準備姿勢的畫。
- **弓**多了畫好的放箭（`attack`，從滿弓的圖以圖生圖：`--from charge_44 --denoise 0.8`）；受傷仍由骨頭做出（沒有一張看起來
  像受傷）。
- `items.json`：劍與法杖的 `battleAnim` 是 `anim/hero_sword.anim` / `anim/hero_staff.anim`（片段以戰鬥狀態命名；舊的
  `fighter_sword` / `caster_staff` 與它們的手持武器不再使用）。`battle_sword` 與 `trial_try_sword` 現在期待片段 `charge`
  （原為 `raise`）。
- 檢查：battle_sword、battle_staff、battle_play_slice、battle_play_circles、trial_try_sword、trial_choose_staff 與
  arena_wand 都通過（直接執行）。GIF：`Build/art_out/hero_<武器>/gif/`（每個片段與 `battle_<武器>.gif`），由
  `Build/art_out/record_clips.sh <武器> <片段>` 製作（隱藏視窗）。

**重畫（2026-11-02，擁有者）：** 強力招式的骨架改為手肘向兩側張開、雙手在頭頂上方會合（手臂框住臉而不是遮住），空手的提示詞改為
「a tightly closed fist, fingers curled around an empty grip」（加權）。新 seed 81-83；每隻手都是拳頭，沒有多畫的刀刃，兩個強力
招式都看得到臉。選用：劍 81/81/83/81/82/81，法杖 81/81/83/83/81/81（idle、charge、attack、miss、attack_big、hurt）。之前的 GIF
保留在 `gif_before/`。

**調整（2026-11-02）：** 武器現在放在**畫出的**拳頭上（`painted_fist`：切出的近側前臂的末端，而不是骨架的猜測，後者偏了 30-50
像素）；揮擊有預備動作、過衝與停住的收招；持劍時劍會微微擺動。法杖的準備姿勢改用 seed 87（沒有白霧）。弓的受傷仍由骨頭做出（又畫
了兩輪，不是兩把弓就是看不出痛），但更強烈：身體往後彈、膝蓋彎下、晃動、回到準備。片段在產生器中調整，所以重新產生時會保留
（在動畫編輯器手動修改的會被下次執行覆蓋）。

## 6. 所有武器同一個主角，武器各自獨立（2026-12-20）

```
python tools/art/make_weapon_art.py --weapon <id> --seeds 11,22,33     （單獨畫一把武器；ComfyUI）
python tools/art/make_hero_set.py                                       （主角、他的動作、武器、動畫組）
```

擁有者（2026-12-20）：「不同武器角色要一樣，武器跟角色不能綁一起，在動畫編輯器裡面 import 角色跟武器弄成一組動畫，不是角色跟武器
做一起」。之前 §5 每把武器各做一個主角（hero_bow / hero_sword / hero_staff），各自畫，所以不完全是同一個人，武器也在他的檔案裡。
這些檔案已刪除。現在（擁有者的答案：用劍的主角；選項 A，同一套部件用骨頭擺姿勢；動畫組檔；雙短刀兩手都拿）：

- **主角：** 劍的那組畫（§5.1，空手拳頭），照原本的方式切，不含武器：`atlas/hero.atlas`。
- **依武器種類的動作：** `anim/hero_swing.anim`（劍的姿勢，用它自己的畫）、`hero_cast.anim`（法杖的姿勢）、`hero_shoot.anim`
  （弓的姿勢），全部用同一個 atlas。法杖和弓的集氣、攻擊、落空、大招**用同一個主角重新畫**（擁有者，2026-12-20，「by draw」；
  `PAINTED`）：`make_hero_poses.py --weapon staff|bow --empty-hands --ref Build/art_out/hero_sword/idle_81.png --ip 0.8`，
  空手拳頭（弓的滿弦拉弓改用不提到弓的描述 `EMPTY_WORDS`，原本的字還是會畫出弓）。選用：法杖集氣 91、攻擊 92、落空 92、大招 92；
  弓四個都是 92。待機和受傷仍是待機那張畫用骨頭轉。畫好的姿勢照畫的用（不套 `POSE_TWEAKS`：移動畫好的舉手會把拳頭扯開）。每個檔都有 `hand` 和 `hand_far`，每個姿勢轉到武器的角度（`FAMILIES`、`FAR`：第二把刀指向
  敵人）。
- **武器：** 每把一張圖，直立，握把在原點：`anim/weapons/<id>.anim` + `atlas/weapon_<id>.atlas`（`WEAPONS`：長度、握點、加寬；
  畫出來刀尖朝下的翻正，弓左右翻轉讓弦朝向他）。劍和法杖的圖取自舊的主角 atlas；其他七把是新畫的（`make_weapon_art.py`；選用：
  弓 22、長弓 22、憶刃 22、雙手劍 22、戰鎚 11、魔杖 22、雙短刀 22）。
- **動畫組：** 九把武器各一個 `anim/sets/<id>.animset`（docs/engine/05「動畫組」），由 `items.json` 指定。揮砍：劍、憶刃、雙手劍、
  戰鎚、雙短刀（兩手）。施法：法杖、魔杖。射擊：弓、長弓。

- **片段中換畫**（劍的攻擊：預備→出擊→預備）：舊的畫往新的畫轉，新的畫從轉回去的角度開始，兩者在換畫那一刻相接。
  「蓄力」舉起的手臂轉一半時會跟拳頭分開（預覽的影格，2026-12-20），所以它轉得少一點（`TURN`：`charge` 0.4 對 1），而且
  骨頭只轉 60%（`SWAP_TURN`），剩下的在換圖時跳過（反正圖會換）。武器轉完整個角度，揮動不會斷。

還不夠好的地方（選項 A）：施法和射擊的姿勢是待機的畫轉過去的，手臂比劍的畫出來的姿勢僵硬；`hand` 上的武器畫在整個身體上面
（握把蓋住拳頭）。需要時可以用同一個主角畫那個姿勢（選項 B），再交給 `make_hero_set.py`。
