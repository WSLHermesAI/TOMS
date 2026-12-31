> 英文原文：[28_AI_3D_MODELS.md](../28_AI_3D_MODELS.md)

# 28. 用 AI 製作 3D 模型

在這台電腦上把一張圖變成 3D 模型，再做出手機畫得動的輕量版。不會上傳任何東西，也不會改動遊戲，要有人複製進去才會用到。使用這些
模型的計畫在 [gameplay/39_TOWN_3D.md](../../gameplay/zh_TW/39_TOWN_3D.md)。

```
python tools/model3d/make_model.py picture.png --name house --kind building
```

| 步驟 | 工具 | 放在 `Build/art_out/models/` 的結果 | 時間 |
|---|---|---|---|
| 1. 圖 | 任何繪圖工具，例如 ComfyUI 的 Z-Image | 你的圖 | 幾秒 |
| 2. 完整模型 | `tools/model3d/make_model.py`（ComfyUI 的 TRELLIS.2） | `house.glb`：60,000 個三角形，16 到 26 MB | 3 到 7 分鐘 |
| 3. 輕量版 | 同一個指令，透過 `tools/model3d/lighten.py`（Blender） | `house_6000.glb`：6,000 個三角形，約 1.5 MB | 約 10 秒 |

![完整模型和輕量版](../models_3d/full_and_light.jpg)

## 1. 圖

- **一個物件，整個都在圖裡，** 背景是單純的白色，邊緣不能被切掉。
- **建築從轉角、稍微由上往下看，** 才看得到兩面牆和屋頂。怪物從正面看，
  **手臂要離開身體**：碰在一起的部分會變成同一層皮，無法分開動（§7）。
- **背面是 AI 猜的。** 它只知道畫出來的那一面，所以每個模型都要檢查背面。
- **不要畫發光效果。** 霓虹招牌和燈條做出來只是一般顏色；發光的零件之後在遊戲裡另外加。
- **用文字產生：** 先用文字畫一張圖。做 3D 之前就能先看圖、重畫。

## 2. 模型檔

雙擊 `AIGamestyle/_pipeline/tools/DownloadModels/download_models.cmd`，輸入 ComfyUI 的模型資料夾（這台電腦是
`D:\Work\AI\models`），選 **1 Download**，再選下面的檔案。不需要登入。

| 檔案 | 大小 | 用途 |
|---|---|---|
| `diffusion_models/trellis_2_int8_convrot.safetensors` | 5.3 GB | TRELLIS.2 |
| `vae/trellis_2_shape_vae_bf16.safetensors` | 1.1 GB | 兩者 |
| `vae/trellis_2_texture_vae_bf16.safetensors` | 0.9 GB | 兩者 |
| `clip_vision/dino_v3_L_naf_fp32.safetensors` | 1.2 GB | 兩者 |
| `background_removal/birefnet.safetensors` | 0.4 GB | 兩者 |
| `diffusion_models/pixal3d_int8_convrot.safetensors` | 5.6 GB | 只有 Pixal3D |
| `geometry_estimation/moge_2_vitl_normal_fp16.safetensors` | 0.7 GB | 只有 Pixal3D |

- **我們的 `extra_model_paths.yaml` 沒有 `geometry_estimation`。** 所以這台電腦把那個檔案放在 ComfyUI 自己的資料夾
  （`AIGamestyle/_comfyui/ComfyUI/models/geometry_estimation/`），下載工具會說 `D:\Work\AI\models` 裡缺少它，不用再下載。
  在別的電腦上，也放進 ComfyUI 自己的資料夾，或在那個設定檔加一行 `geometry_estimation: geometry_estimation`。
- **還需要：** 有 TRELLIS.2 節點的 ComfyUI（0.44.2 有）、12 GB 的顯示卡，以及
  [Blender](https://www.blender.org/download/)（這裡用 5.2）。
- **授權：** 七個檔案的下載頁面都標示 MIT。

## 3. 完整模型：`make_model.py`

| 選項 | 意思 |
|---|---|
| `--kind building` 或 `creature` | 輕量版的做法（§4），一定要寫 |
| `--name` | 檔名 |
| `--seed` | 換一個數字，就用同一張圖再試一次 |
| `--triangles`、`--texture` | 輕量版的三角形數量和貼圖大小（1024） |
| `--tool pixal` | 改用 Pixal3D，不用 TRELLIS.2 |
| `--resolution` | 形狀的細緻度（1024）。用 1536 做苔蛙時，ComfyUI 記憶體不足而停止 |

- ComfyUI 沒有執行時會在背景啟動，做完後讓它繼續執行。
- 它使用 ComfyUI 內建的流程 *3d_pixal3d_trellis2_image_to_model*。想手動調整更多設定，可以在 ComfyUI 的網頁打開同一個流程。
- **選哪個工具：** TRELLIS.2 會直立，背面也完整。Pixal3D 比較快，正面比較像原圖，但模型會傾斜，苔蛙的背面也做錯了
  （圖在 [39](../../gameplay/zh_TW/39_TOWN_3D.md) §4.5）。

## 4. 輕量版：`lighten.py`

```
python tools/model3d/lighten.py Build/art_out/models/toad.glb --kind creature --triangles 3000
```

| | `building`（建築） | `creature`（生物） |
|---|---|---|
| 做法 | 刪掉從外面看不到的面，再合併三角形 | 在模型外面包一層完整的皮，把顏色和小細節烘焙到貼圖上 |
| 適合 | 薄牆、招牌、銳利的邊 | 圓的身體、青苔、毛 |
| 最少到多少還好看 | **6,000** 個；遠看可用 3,000；1,500 會破掉 | **3,000** 個 |
| 會失去 | 6,000 時幾乎沒有 | 細草和花莖 |
| 裝上骨架後能不能彎曲 | 不是為了彎曲而做 | 身體可以；手臂要在圖片中沒有碰到身體才行（§7） |

- **為什麼不能直接減少：** AI 也會做出模型裡面的牆，房子的 60,000 個三角形裡有 28,000 個是這種。直接減少時，房子在 7,000 個就出現縫隙。
- **選錯會弄壞模型：** `creature` 會讓房子的薄牆破洞；`building` 無法合併苔蛙身上幾千片分開的青苔。
- **魔王和特別的東西保留較多三角形**（負責人，2026-12-23）。自己指定數量，例如 `--kind creature --triangles 20000 --texture 2048`，
  或直接用完整模型。畫面上一次只有一隻魔王。
- **薄布和臉：** `--detail 420` 讓薄布保持完整，`--detail 800` 用於裙子和長外套；布只有一層、會整片消失時加上 `--thin`；`--face` 把重畫的正面圖放到臉上（[29](29_3D_HERO.md) §2）。
- **檔案要更小：** 輕量版大部分是貼圖。用 `--texture 512`，房子從 1.5 MB 變成 0.7 MB。

## 5. 檢查模型

```
Build\windows-release\bin\gltf_viewer.exe Build\art_out\models\house.glb Build\art_out\models\house_6000.glb
```

檢視器會把兩個並排顯示，用 *Add...* 可以再加（[08_GLTF.md](08_GLTF.md) §4）。轉一圈，檢查背面、屋簷下面、細的零件和破洞。

## 6. 給手機用

- **三角形：** 城鎮的 17 個地點各 6,000 個，約 102,000 個；城鎮的上限是 60,000 個（[39](../../gameplay/zh_TW/39_TOWN_3D.md) §4.5）。
  靠近鏡頭的三個用 6,000、較遠的十四個用 3,000，剛好 60,000。
- **下載：** 每個等級上限 3 MB，所以同一等級的零件要共用貼圖，或用更小的貼圖。
- **還沒量過：** 這些模型都還沒有在手機上畫過。

## 7. 骨架：UniRig

UniRig（MIT；在專案外的 `D:\Work\AI\UniRig`）大約一分鐘就能替輕量版加上骨頭。先在它自己的資料夾執行，再到 TOMS 資料夾修正手臂：

```
.venv\Scripts\python.exe local\rig.py model.glb rigged.glb
python tools/model3d/arm_weights.py rigged.glb fixed.glb --arms bone_7,bone_26 --spine bone_3,bone_4,bone_5,bone_6
```

**骨架的好壞由圖片決定**（苔蛙，2026-12-23）：

| 圖片 | 骨頭 | 結果 |
|---|---|---|
| 手放在肚子上 | 14 根，沒有腿 | 手臂會拉動肚子 |
| 手臂離開身體 | 53 根，有手指和腿 | 手臂可以單獨動，能出拳、抬腳 |

- **為什麼要修正手臂：** UniRig 讓肩膀的骨頭也拉動領口和背部，所以舉手時背部會裂開。`arm_weights.py` 把這部分交還給脊椎。
  上面的骨頭名稱和尺寸是苔蛙的，別的怪物要用自己的。
- **還看得出來的：** 動作很大時，一小塊領口會跟著手臂走，藍色墜子會被拉長。
- **還沒解決：** 鼓肚子幾乎看不出來。
- **怎麼重畫圖片：** 在 ComfyUI 用 Qwen Image 修改原畫（「手臂離開身體」），臉和顏色都保留。

![手臂張開的苔蛙，用骨架彎曲](../models_3d/skeleton_arms_apart.jpg)

第一次的測試（手放在肚子上）：[skeleton_bend_test.jpg](../models_3d/skeleton_bend_test.jpg)。

### 7.1 試用 SkinTokens（2026-12-26）

![戰鬥中的沃卡司：上排是 UniRig，下排是 SkinTokens](../models_3d/vorkath_skeleton_before_after.jpg)

SkinTokens（Rust 版，`github.com/chris-straka/skintokens`）做同樣的工作只要 7 到 18 秒，約用 5 GB 顯示卡記憶體。它在 WSL2 的 Ubuntu 22.04 裡執行，
安裝在 `~/skintokens-try`（11 GB）。程式的授權是 GPL-3：只能當成獨立工具使用，不可以把它的程式碼連結進遊戲。**遊戲裡只有沃卡司使用它。**

- **比 UniRig 好：** 和遊戲現有模型比較的 6 個之中有 5 個較好，嚴重拉扯的外皮減少 37 到 44%（沃卡司 3.12 -> 1.74%）。森林狼稍差（1.52 -> 1.92%）。
  數字在 [DAILY_2026-12-26.md](../../project/zh_TW/progress_report/DAILY_2026-12-26.md)。
- **水晶蜘蛛失敗：** 種子 0 到 3 得到的骨頭都太少，`person_blender.py` 無法使用。還沒試過有翅膀的怪物。

**用它替模型製作骨架：**

1. 在 Ubuntu 執行 `skintokens rig light.glb rigged.glb --class humanoid --seed 0`。類別有 `humanoid`、`quadruped`、`custom`。
2. 先保留舊檔案，再把結果存成 `Build/art_out/models/boss_<name>_rigged.glb`。
3. 照舊執行 `python tools/model3d/make_actors_3d.py <name>`。保留 `head` 設定：沒有它時平均稍好，但最差的姿勢更差。
4. 重新設定 `actors3d.json` 的 `"scale"`：印出的數字乘以 0.88。新骨架的髖部高度不同。

沃卡司的 UniRig 檔案保留在 `Build/art_out/models/unirig_kept/`，只在專案擁有者的電腦上。

## 8. 還沒做的

- **建築離鏡頭遠時，換成更輕的版本。**
- **同一等級的城鎮零件共用一張貼圖。**

## 9. 用文字產生動作：Kimodo 試用（2026-12-30）

NVIDIA 的 Kimodo 能用一句話產生人的動作。`kimodo.cpp`（localai-org，Apache-2.0）不需要 Python 或 CUDA 就能執行。同一天起，主角的揮劍和被打中用了其中兩段（[29](29_3D_HERO.md) §3c）；業主認為新的比較好。

- **位置：** `D:\Work\AI\kimodo.cpp`，含模型共 9.1 GB；用裡面的 `build_windows.cmd` 建置。為 Windows 改了 `src/ggml_weights.cpp`（`setenv`）和
  `CMakeLists.txt`（程式庫改為靜態）。要把 `GGML_VK_DISABLE_COOPMAT`、`GGML_VK_DISABLE_COOPMAT2`、`GGML_VK_DISABLE_F16` 設為 1：程式只在 Linux 上會自己設定。
- **在 RTX 4070 上的花費：** 2 到 4 秒的動作要 10 到 15 秒；只做一個約用 2 GB 顯示記憶體，連續做 16 個最多 3.9 GB（`KIMODO_TEXT_LAYER_CHUNK=8`）。
- **授權：** 只用 SOMA 模型（NVIDIA Open Model License，可商用）；絕不用 SMPL-X 模型（僅限研究）。文字模型適用 Meta 的 Llama 3 條款。
- **試用內容：** 走路、揮劍（兩種句子）、被打中，各試四次，在 Blender 裡從它的 30 個關節骨架轉到主角的骨架。
- **真正使用前還要做：** 依遊戲的命中時間剪接每段動作、頭尾接上遊戲的站姿、讓走路能循環、去掉他移動的距離。它不知道武器的存在：武器只跟著手動，
  有的嘗試還會用錯手揮。弓、法杖、村民和怪物都還沒試。

## 10. 更精細的模型：Direct3D-V3 1.1，已採用（2026-12-31）

Direct3D-V3 1.1（DreamTechAI，MIT；讀圖用的是 Meta 的 DINOv3，適用 Meta 自己的授權）不會從零做出模型。它拿 TRELLIS.2 的模型和同一張正面圖，
把形狀和顏色重做得更細。2026-12-30 先試了主角和 Cragmaul，業主決定採用，
主角、22 歲的里歐和全部 25 個頭目都用它重做了。低多邊形怪物和鎮民沒有重做。

先執行 `python tools/model3d/refine_model.py <名稱>`，再執行 `metal_parts.py` 和 `make_actors_3d.py`。新模型站在和舊模型完全相同的位置，用同一副骨架，
所以動作和設定都不用改。被換掉的檔案在 `Build/art_out/models/before_refine/`。

- **位置：** 獨立的一份 ComfyUI，`D:\Work\AI\ComfyUI-d3d`（0.50.0，連接埠 8190）；平常用的那份從 2026-12-31 起也是 0.50.0，但沒有上色步驟。模型在 `D:\Work\AI\models`。
  ComfyUI 還沒有上色步驟：只在這一份裡套用了 pull request #18720（仍是草稿）。
- **在 RTX 4070 上的花費：** 主角 161 到 172 秒，Cragmaul 431 秒，另外還要先花 TRELLIS.2 的 66 到 77 秒。顯示記憶體用到 11 到 11.9 GB（共 12 GB，
  含其他程式），所以先關掉其他會用顯示卡的程式。
- **變好的地方：** 主角的臉是真正的立體形狀（TRELLIS.2 的臉幾乎是空白的，所以 §4 用 `--face` 畫上去）；布的皺褶、皮帶扣、徽章、下襬花邊；
  Cragmaul 的毛、眉、牙齒、水晶和鎖鏈。
- **它很忠於圖片。** 第一個主角皺著眉，因為 `a_2.png` 就是這樣；要先把友善的臉放進圖裡。畫在圖上的光也會留下來：圖上的藍色邊光讓
  Cragmaul 的背面變成亮藍色。請用光線平均的圖。
- **側面和背面：** 會給它舊模型背面、左面和右面的圖，顏色先配合正面的畫。有七個頭目（程式裡的 `BY_HISTOGRAM`）因此在背面出現錯的顏色，
  例如史萊姆王的白毛變黃；它們改用較溫和的配色方式（直方圖，一半強度）。
- **外皮要封閉，而且要夠細。** 直接輸出的模型有縫隙，`lighten.py --detail 700` 會因此弄丟身體。ComfyUI 的「Remesh」步驟（`solid`）可以封閉它，
  但用範本的 384 時臉會不見：請用 1024。
- **輕量版：** 直接從精細形狀減到 30,000 個三角形，再把細節烘焙成法線貼圖，比 `lighten.py` 的結果好看。
- **遊戲裡的大小：** 主角和里歐 30,000 個三角形，頭目 20,000 個（以前 14,000）。27 個檔案共 86.0 MB，以前是 83.1 MB。
- **換了新模型就要重新烘焙金屬。** 有 18 個頭目一開始用了舊排列的金屬貼圖：荊幕騎士臉上有灰色金屬斑塊、盔甲的金屬破碎、鐘樓守衛變成青銅色（業主在 2026-12-31 發現）。
  現在輕量版比烘焙檔新時，`make_metal.py` 會自動重新烘焙。要檢查臉，就單獨看它的金屬貼圖。
- **顏色有變的：** 蜂巢熊的帽子（橘變黃）、星辰梟法師的翅膀（更藍）、沃卡司的臉（更白）。
