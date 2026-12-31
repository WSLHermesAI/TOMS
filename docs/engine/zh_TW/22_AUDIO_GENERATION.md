> 英文原文：[22_AUDIO_GENERATION.md](../22_AUDIO_GENERATION.md)

# 22. 製作音樂與音效

**遊戲的所有音效與音樂都使用 OGG Vorbis**（擁有者，2026-11-07）。兩個本機工具為遊戲製作音訊。它們不會上傳任何東西，也不會改動遊戲：檔案會放在 `Build/art_out/audio/`，直到有人把它們複製進去。

語音（一個人說出指定的句子）和 AI 生成的音效（動物、背景、金屬）請看
[23_SPEECH_AND_SOUND_EFFECTS.md](23_SPEECH_AND_SOUND_EFFECTS.md)。

| | 音樂 | 音效 |
|---|---|---|
| 工具 | `tools/audio/make_music.py` | `tools/audio/make_sfx.py` |
| 方式 | ACE-Step 1.5 AI 模型，在本機 ComfyUI 中執行 | 由簡短配方以數學產生，不用 AI |
| 時間 | 30 到 60 秒的音樂約 40 秒（含啟動 ComfyUI） | 不到 1 秒 |
| 輸出 | 48 kHz 立體聲 OGG，160 kbps（26 秒約 0.5 MB） | 44.1 kHz 單聲道 OGG，品質 5，與 `assets/media/sfx/` 相同 |

## 1. 製作音樂

```
python tools/audio/make_music.py --name forest_battle --seconds 30 --bpm 140 --seed 2 --tags "fantasy RPG battle music, instrumental, full orchestra from the first second, taiko drums, fast strings, wooden flute, bright, energetic, constant intensity, no intro, no ending, game loop"
```

這會寫出 `Build/art_out/audio/music/forest_battle_2.ogg`。如果 ComfyUI 沒有在執行，腳本會隱藏啟動它，完成後再關閉。

| 選項 | 意思 |
|---|---|
| `--tags` | 想要的聲音：風格、樂器、情緒 |
| `--seconds` | 想要的長度；模型可能提早一點結束 |
| `--bpm`、`--key`、`--beats` | 速度、調性（例如 `"F# minor"`）、每小節拍數 |
| `--seed` | 同樣文字的另一個版本。多試幾個，留下最好的 |
| `--name` | 檔案名稱 |
| `--no-loop` | 保留原樣，不把結尾交叉淡入開頭 |
| `--lyrics` | 要唱的歌詞；預設是 `[Instrumental]` |

**做出好的循環：** 如果不提示，模型會寫成一首歌，有安靜的前奏和結尾。請在 tags 中加上 `constant intensity, no intro, no ending, game loop`。腳本會切掉兩端的靜音，並用 1.5 秒把結尾交叉淡入開頭。請聽一下循環點：交叉淡入能消除爆音，但無法讓兩段不同的音樂完全接上。

## 2. 製作音效

```
python tools/audio/make_sfx.py --list
python tools/audio/make_sfx.py hit_heavy coin
python tools/audio/make_sfx.py --all
```

這會寫出 `Build/art_out/audio/sfx/<名稱>.ogg`。目前的配方有 `sword_slash`、`bow_release`、`hit_heavy`、`dodge`、`danger_warning`、`coin`、`ui_click` 與 `level_up`。

新音效就是在 `tools/audio/sfx_recipes.json` 加一個項目，內容是一起播放的多個圖層：

```json
"my_zap": [
  { "wave": "saw", "ms": 200, "curve": 2, "gain": 0.6, "pitch": [1800, 200], "low": [6000, 1200] },
  { "wave": "noise", "ms": 80, "curve": 3, "gain": 0.3, "high": 2000 }
]
```

| 欄位 | 意思 |
|---|---|
| `wave` | `noise`（嘶聲、撞擊、揮動）、`sine`（柔和）、`square`（復古）、`saw`（嗡嗡聲） |
| `ms`、`at` | 持續多久；何時開始 |
| `gain` | 這個圖層相對其他圖層的音量 |
| `attack`、`curve` | 到達最大音量的毫秒數；淡出速度（1 為平均，越高越快） |
| `pitch` | `[起, 迄]`，單位 Hz：下降聽起來沉重，上升聽起來明亮 |
| `low`、`high` | 保留低於或高於此 Hz 的聲音；`low` 可以是 `[起, 迄]`，能做出揮動聲 |

`--seed` 可以讓含有 noise 的音效產生另一種變化。

## 3. 放進遊戲

1. 先聽過。
2. 把 OGG 複製到 `assets/media/sfx/`（`make_sfx.py <名稱> --to-game` 會以遊戲的音量寫到那裡）或 `assets/media/music/`。
3. 如果是新檔案，把它的 key 加進 `assets/media/resources.json`，例如 `"sfx.coin": { "type": "file", "path": "sfx/coin.ogg" }`，並執行 `python tools/make_res_keys.py`。
4. 用 key 指名：資料中寫 `"sound": "sfx.coin"`；程式碼中寫 `m_oAudio.f_Play(toms::key::g_pszSfxCoin)`。程式碼中不寫檔名（[12_RESOURCE_MANAGER.md](12_RESOURCE_MANAGER.md) §4.3b）。

所有聲音都經由 `Audio` 引擎播放，所以在背景時會保持靜音。

**遊戲音樂**（擁有者 2026-11-14）：五首循環曲目，都在 `battle.json` 的 `music` 設定：

| 曲目 | Key | 循環 | 何時播放 |
|---|---|---|---|
| 在關卡中行走：輕快、緊張 | `music.stage_walk` | 75 秒 | `"stage"`：在關卡上且沒有戰鬥時（`"stageVolume"`、`"stageFadeInMs"`）；戰鬥與標題畫面會取代它 |
| 一般戰鬥 | `music.battle_normal` | 31 秒 | `"normal"`，或樓層範圍自己的曲目（`backdrops` 的 `"music"`） |
| 小頭目 | `music.boss_mini` | 52 秒 | `"boss"` `"mini"`：`enemies.json` `"bossTier": "mini"`（石巨人、教學的苔蛙） |
| 關卡頭目 | `music.boss_stage` | 54 秒 | `"boss"` `"stage"`：F01-F10 守樓梯的頭目 |
| 最終頭目 | `music.boss_final` | 56 秒 | `"boss"` `"final"`：Vorkath |

戰鬥取怪物中最高的頭目等級，沒有就用樓層的曲目，再沒有就用 `"normal"`。`Audio::f_PlayMusic(key, volume, fadeInMs)` 循環播放並蓋過前一首淡入，戰鬥結束後關卡曲目會回來。曲目由 `make_music.py` 製作（每首 2-6 個版本；遊戲用：stage_walk 版本 1、battle_normal 版本 4、boss_mini 版本 3、boss_stage 版本 1、boss_final 版本 1；所有版本都在 `Build/art_out/audio/music/`）。`music.forest_battle` 留在清單中，未使用。**檔案大小**（擁有者 2026-11-14：約為產生時的 30%）：遊戲中每首曲目都重新編碼為 24 kHz、Vorbis 品質 1（每首約 0.2-0.4 MB，合計 1.6 MB），例如用 `tools/audio/mp3_to_ogg.py` 指定取樣率，或 ffmpeg `-ar 24000 -c:a libvorbis -q:a 1`；`make_music.py` 仍寫出 48 kHz、160 kbps，所以新曲目放進遊戲時要用同樣方式縮小。

**更多戰鬥音樂和音效**（2026-12-25；docs/gameplay/42 §0）：一般戰鬥的曲目現在依樓層外觀選擇（`"music"` 的 `"byLook"`），`music.forest_battle` 也開始使用。新增：七個場景（`music.battle_village`、`_crypt`、`_cave`、`_crystal`、`_shadow`、`_desert`、`_ice`）、`music.boss_chapter` 和第二階段的 `music.boss_chapter_low`、`music.boss_hollow`，以及短曲 `music.battle_win` 和 `music.battle_lose`。全部音樂共 4.1 MB。61 個材質命中聲和怪物叫聲（`sfx.hit_*`、`cry_*`、`die_*`、`roar_*`、`heartbeat`）由 `python tools/audio/make_monster_sfx.py` 產生。

`unit.audio_ogg_test` 測試會檢查每個 `sfx.*` 與 `music.*` key 都能以遊戲播放的方式解碼、這些資料夾中的每個檔案都有 key、資料指名的每個音效都是 key，以及音樂播到結尾後仍繼續播放。遊戲本身遇到有問題的音效時只會印出 `[audio] cannot play`。

**綁定擁有者的聲音：** `Audio::f_PlayOwned(key)` 播放聲音並回傳它的 id；`f_StopOwned(id, fadeMs)` 提前停止（可淡出），`f_OwnedPlaying(id)` 回報是否仍在播放。怪物的聲音都經由它播放（`Game::f_PlayFoeSound`），所以牠死亡時可以停止、淡出或保留（CLAUDE.md「Battle effects belong to their monster」）。

**別處來的 MP3：** `tools\convert_mp3_to_ogg.cmd` 會把一個資料夾及其所有子資料夾中的每個 MP3 轉成旁邊的 OGG（`song.mp3` → `song.ogg`；MP3 會保留，比 MP3 新的 OGG 會跳過）。雙擊它會先選資料夾，再選**目標頻率**（保留、44100、32000、22050、16000 或 11025 Hz：越低檔案越小）、音樂或音效，以及是否重新轉換；最後一個視窗顯示轉了幾個、哪些失敗，以及轉換前後的 MB。從命令列：`tools\convert_mp3_to_ogg.cmd <資料夾>`（音樂品質，160 kbps）、`--rate 22050`（頻率）、`--sfx`（音效品質）、`--force`（重新轉換）、`--no-gui`（不開視窗；有失敗時結束碼為 1）。頻率只會往下降（已經低於它的檔案保留原本的頻率）；指定頻率時，音樂改用品質編碼（Vorbis q 4）而不是 160 kbps：固定位元率下降低頻率不會讓檔案變小（實測：160 kbps 的 22050 Hz 比 44100 Hz 還大），而且 11025 Hz 會失敗。一段 20 秒的音：44100 Hz 57 KB、22050 Hz 37 KB、16000 Hz 28 KB。OGG 沒有比 MP3 小的檔案會列出兩者的大小與大了多少（很短或本來就很小的 MP3 可能變大：8.4 → 10.5 KB）；OGG 仍會保留。無法用 160 kbps 的低取樣率 MP3 會改用品質編碼。它是 `tools/audio/mp3_to_ogg.py`，使用 `ogg.py` 的 `convert`。

**ffmpeg** 用來寫出 OGG 檔案（`tools/audio/ogg.py`）。**在新電腦上，請雙擊一次 `tools\get_ffmpeg.cmd`：** 它會把 [BtbN 的 ffmpeg 9.0 LGPL 版](https://github.com/BtbN/FFmpeg-Builds/releases)（約 170 MB）下載到不在 git 中的 `tools\ffmpeg\`，並用同一個發行版中的 SHA-256 清單檢查。這個版本每天更新，所以兩台電腦可能拿到 9.0 略有不同的建置。工具會依序尋找 `TOMS_FFMPEG`、`tools\ffmpeg\`、PATH。它只用來製作音效，不會隨遊戲發行。遊戲本身不需要它：遊戲用 `stb_vorbis`（`src/third_party/stb/stb_vorbis.c`，v1.22，公有領域）解碼 OGG。

## 4. 授權

- **ACE-Step 1.5：** [官方授權檔](https://raw.githubusercontent.com/ace-step/ACE-Step-1.5/main/LICENSE)是 MIT（2026-11-07 檢查），允許商業使用。發行前請再檢查一次。
- **Stable Audio 3 Medium**（頭目音樂）：Stability AI Community License，年營收 100 萬美元以下可免費商用。發行前請再確認一次。
- **Stable Audio Open 與 TangoFlux** 沒有 Stability AI 的授權就不能商業使用，所以這裡不使用。
- **音效配方** 不使用模型，也不使用外部取樣。
- **stb_vorbis** 可由使用者選擇公有領域或 MIT。

## 5. 第一次設定（只需一次）

音效與音樂都需要先執行 `tools\get_ffmpeg.cmd`。音樂還需要：

把 `tools/audio/make_music.py` 中 `MODELS` 列出的檔案下載到 ComfyUI 同名的模型資料夾（這台電腦是 `D:/Work/AI/models`）：ACE-Step 1.5 XL SFT 四個檔案（15 GB），來自 [Comfy-Org/ace_step_1.5_ComfyUI_files](https://huggingface.co/Comfy-Org/ace_step_1.5_ComfyUI_files)；Stable Audio 3 Medium 兩個檔案（10 GB），來自 [Comfy-Org/stable-audio-3](https://huggingface.co/Comfy-Org/stable-audio-3)。這些檔案不在 git 裡。

## 6. 這裡遇到的問題，以及如何修好

在 ComfyUI 0.21.1 與 PyTorch 2.6（RTX 4070）上，ACE-Step 預設的 16 位元格式只要長度超過短片段就會算出錯誤的數值（NaN）：10 秒正常，31 秒與 60 秒失敗。開啟規劃步驟時，ComfyUI 會**當掉**；關閉時，ComfyUI 會**回報成功，卻存下沒有聲音的平坦訊號**。強制 32 位元（`--force-fp32`）可以運作，但需要約 3 分鐘。

**更新後修好了**（2026-11-07）：

| | 之前 | 現在 |
|---|---|---|
| ComfyUI | 0.21.1 | **0.44.2** |
| PyTorch | 2.6.0（CUDA 12.4） | **2.14.1（CUDA 13.0）**、torchvision 0.29.1、torchaudio 2.11.0 |
| 30 秒音樂，預設設定 | 當掉 | **13 秒** |
| 60 秒音樂，預設設定 | 當掉 | **16 秒** |

2026-12-31 起是 **0.50.0**，PyTorch 不變。ComfyUI 0.44 需要 PyTorch 2.7 以上：使用 2.6 時無法啟動。現在不再使用 `--force-fp32`。

**腳本仍然會做的事：**

- 用 `--disable-all-custom-nodes` 啟動 ComfyUI，因為音樂不需要任何美術外掛，而且外掛啟動較慢。已經在執行的 ComfyUI（含外掛）也可以使用。
- 不會寫出沒有聲音的結果，以防問題再次出現。

**美術方面已檢查：** 所有外掛都能載入，SDXL 圖片加上 `comfyui-inspyrenet-rembg` 去背可以正確產生。**尚未執行：** [20_CHARACTER_ART.md](20_CHARACTER_ART.md) 的完整美術流程（ControlNet 與 IPAdapter）；Hunyuan3D 與 Florence2 的產生。`comfyui-rmbg` 的 SAM3 節點會顯示 `No module named 'triton'`，更新前也是如此。

**如何還原：** 在 `AIGamestyle/_comfyui/ComfyUI` 中執行 `git checkout v0.21.1`，然後執行 `.venv\Scripts\python -m pip install -r requirements.txt` 與 `.venv\Scripts\python -m pip install torch==2.6.0 torchvision==0.21.0 torchaudio==2.6.0 --index-url https://download.pytorch.org/whl/cu124`。之後音樂又會需要 `--force-fp32`。

## 7. 三個音樂模型，以及為什麼有些聲音刺耳（2026-12-26）

負責人覺得聲音不舒服、太尖。以下是測量結果，不是用聽的：

- **用公式合成的音效**是單純的電子音。格擋和水晶命中聲有 80 到 100% 的能量在 2 到 5 kHz。
- **音樂的波峰被削平：** 模型的聲音超過最大音量，存成 FLAC 時被切掉。`make_music.py` 現在存檔時小 9 dB，不再被削平。
- **提示詞本身的問題：** 之前寫的是「明亮、有活力、強度不變」。改用「溫暖柔和、高音柔和」之類的詞，高音就少很多。

| `--model` | 內容 | 做 45 秒所需時間 | 授權 |
|---|---|---|---|
| `xl-sft`（預設） | ACE-Step 1.5 XL SFT，50 步 | 20 秒 | MIT |
| `stable3` | Stable Audio 3 Medium，只有器樂 | 4 秒 | Stability AI Community License：年營收 100 萬美元以下免費 |
| `turbo` | 最早的 ACE-Step 1.5 Turbo | 8 秒 | MIT |

| 2 kHz 以上的能量 | 遊戲現在的 | `turbo`，柔和提示詞 | `xl-sft` | `stable3` |
|---|---|---|---|---|
| battle_village | 2.1% | 0.6% | 0.5% | 0.5% |
| battle_normal | 3.2% | 0.1% | 0.2% | 0.6% |
| boss_chapter | 3.1% | 0.8% | 0.3% | 0.9% |

`python tools/audio/compare_music.py` 會用每個模型做同樣的曲子，音量相同：開啟 `Build/art_out/audio/compare/index.html`。每個模型需要的檔案列在 `make_music.py` 的 `MODELS`，
來源是 [Comfy-Org/ace_step_1.5_ComfyUI_files](https://huggingface.co/Comfy-Org/ace_step_1.5_ComfyUI_files) 和 [Comfy-Org/stable-audio-3](https://huggingface.co/Comfy-Org/stable-audio-3)。

## 8. 遊戲音樂的製作方式（2026-12-26）

這裡寫的模型已在 2026-12-31 換成 ACE-Music-V1-Flash（§9）；工具、轉換方式和音量不變。

負責人聽過後決定：兩個新模型都比舊音樂好。**各地點用 ACE-Step 1.5 XL SFT，頭目用 Stable Audio 3 Medium**（合唱很好），但轉換要更柔和。本節取代第 3 節的曲目、檔案大小和音量。

`tools/audio/game_music.json` 列出每首曲子：模型、速度、調性、提示詞和要試的版本。`python tools/audio/make_game_music.py [名稱]` 會把曲子做到 `Build/art_out/audio/game_music/`，並附上可比較新舊的試聽頁；`--to-game` 會複製到遊戲裡。

| 原本轉換生硬的地方 | 現在 |
|---|---|
| 頭目曲在前 3 秒掉了 11 dB | 緩慢的音量落差都被拉平，循環接點也一樣 |
| 每次重複時，大聲的結尾直接跳到小聲的開頭 | 在結尾和開頭最像的地方重複，淡接 4 秒；如果不像，就由 Stable Audio 3 重做接點前後幾秒 |
| 頭目後半場是另一首曲子，0.4 秒就切換 | 後半場是前半場的變奏，長度相同，從同一個位置接下去，用 3 秒轉換。Vorkath 和 Hollow God 有自己的後半曲（`music.boss_final_low`、`music.boss_hollow_low`） |
| 走路進入戰鬥 0.4 秒，回來 1.2 秒 | 1.2 秒和 2.5 秒 |

時間都在 `battle.json` 的 `"music"`：`"fadeInMs"`、`"secondFadeInMs"`、`"stageFadeInMs"`、`"fadeOutMs"`、`"resultFadeOutMs"`（勝利曲響起時，戰鬥音樂淡出的時間）。

**更快的戰鬥音樂**（負責人同一天的意見：太柔和，要更快、要有節拍，讓玩家緊張）：戰鬥曲從每分鐘 96–120 拍改為 132–156 拍，加上強勁的鼓。`game_music.json` 中每首曲子的 `"style"` 是 `"battle"` 或 `"calm"`（走路、勝利、失敗）。工具會測量節拍的強度並優先選節拍強的版本；鼓聲讓高音變多時，會壓到 2.5%。

**音量和大小：** 每首都是 -18 LUFS，波峰不再被壓住（以前約 -12.5）；`"volume"` 從 0.45 改為 0.95，`"stageVolume"` 從 0.35 改為 0.55，所以走路時和以前差不多大聲，戰鬥時稍大聲一點。檔案是 32 kHz、Vorbis 品質 3：每首循環 0.45 到 0.9 MB，共 10.0 MB（以前 4.2 MB；網頁版會多下載這個差額）。

各版本都是用測量選的。想換版本就改 `"seeds"`。之前的音樂在 `Build/art_out/audio/music_before_20261226/`，柔和版在旁邊的 `music_soft_20261226/`。

## 9. ACE-Music-V1-Flash，已採用（2026-12-31）

較新的音樂模型。試做八首（2026-12-30）之後，業主決定採用，17 首曲子全部用它重做，描述來自 `game_music.json`（`"model": "ace-flash"`）。
頭目曲的後半段和循環接點前後幾秒仍由 Stable Audio 3 製作，因為這個模型不能從一段聲音接下去。之前的音樂在 `Build/art_out/audio/music_before_ace_flash/`。

- **位置：** `D:\Work\AI\models\checkpoints\ace_music_v1_flash_int8_convrot.safetensors`（6.9 GB）。需要 `D:\Work\AI\ComfyUI-d3d` 裡較新的 ComfyUI（連接埠 8190）。
- **在 RTX 4070 上的花費：** 50 到 80 秒的曲子要 26 到 36 秒；顯示記憶體 10.6 到 10.9 GB（含其他程式）。
- **授權：** 自己的社群授權。年收入低於 50 萬美元時，音樂可以用在販售的遊戲裡；超過就要書面授權。音樂本身不需要標示。不可以拿它訓練其他 AI。
- **四首勝利音樂**（2026-12-31，業主覺得要更歡樂，從八首裡選了四首）：英雄號角、村莊慶典、俏皮小曲、盛大慶祝。每次勝利播放其中一首，不會連續兩次相同：
  `battle.json` 的 `"music"` `"result"` `"win"` 可以是一個鍵或一個清單。它們用 `"cheer"` 風格，高音可以多一點（`"high"`，7%），並在主和弦上結束
  （`"chord"`：在哪幾秒之間），因為模型只會在指定的長度直接停下。
- **測量：** 每首都是 -18 LUFS，和以前一樣。2 kHz 以上的能量占 0 到 3.1%，最高的是最終頭目（3.1%）。試做時戰鬥曲在 5 kHz 以上的聲音比舊的多，
  所以如果覺得太尖，先聽這幾首（§7）。後半段和前半段長度完全相同。加上新的勝利音樂共 23 個檔案，11.2 MB（以前 10.0 MB）。

## 10. 有人聲的主題曲（2026-12-31）

`python tools/audio/make_song.py` 依照 `tools/audio/song.json`，用 ACE-Music-V1-Flash 製作標題的主題曲（[gameplay 52](../../gameplay/zh_TW/52_TITLE_SONG.md)）：歌詞、兩種歌聲（女聲、男聲），
每種三個版本，試聽頁在 `Build/art_out/audio/song/index.html`。`--to-game girl_13` 把選好的版本放進遊戲。

- **花費：** 3 分鐘的一個版本要 70 到 110 秒。8188 埠的 ComfyUI 有在執行時就用它。
- **檔案：** 44.1 kHz、品質 4（其他音樂是 32 kHz、品質 3），2.5 到 2.8 MB，同樣是 -18 LUFS。高音不另外壓低。
- **工具沒有檢查的：** 每個字是否唱得清楚，要用耳朵聽。
