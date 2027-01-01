> 英文原文：[05_SAVE_SYSTEM.md](../05_SAVE_SYSTEM.md)

# 05 — 存檔系統

遊戲如何保存玩家的進度：三個存檔格、存檔檔案的內容、何時寫入、如何防止遺失、遊戲改版後舊存檔如何繼續讀取，以及樓層
物件在存檔中如何識別。程式碼：`src/core/game/save/`（`save_system.*`：格式與檔案讀寫；`save_slots.*`：存檔格），遊戲端在
`src/core/game/core/game_title_glue.cpp`。

**2027-01-01 起，每個存檔格是一個資料夾，每個類別一個檔。** 檔案如何寫入、保持一致與讀取，見
[55_SAVE_FOLDERS.md](55_SAVE_FOLDERS.md)；本頁說明存檔的內容。

## 1. 存檔格與檔案

| 平台 | 位置 |
|---|---|
| 桌面 | 啟動遊戲的位置下的資料夾 `save/slot1/` … `slot3/`（可用 `TOMS_SAVE_DIR` 改） |
| 網頁 | 瀏覽器 IndexedDB 中的 `/save/`（IDBFS） |
| Android | App 的私有資料夾（`SDL_GetPrefPath`） |

每個資料夾裡有 `SlotHero.json`、`SlotEvent_orphan.json`……和 `SlotIndex.json`，各有自己的 `.backup.json`（文件 55 §2）。設定另外存放
（`save/settings.json`），開新遊戲也會保留。

**繼續遊戲**列出各存檔格；選一個就讀取它（`Game::continueFromSlot`），之後自動存檔都寫入這一格。空的存檔格會詢問是否在
那裡開新遊戲。

## 2. 存檔格的內容

這是遊戲資料的全貌。在磁碟上會拆成各類別的檔案（`save_parts.cpp`），`saveVersion` … `stageName` 則放在索引。測試情境的存檔仍使用這種
單一檔案的格式（`f_ReadSaveFile`）。

```json
{
  "saveVersion": 1, "savedAt": "2026-10-18 10:00:00", "playTimeSec": 3725, "stageName": "...",
  "meta": { "schemaVersion": 3, "storyFlags": [], "cycleIndex": 1, "endingsSeen": [], "forgeRecipesKnown": [] },
  "run": {
    "schemaVersion": 3, "currentStageId": "F03", "floor": "F03",
    "player": { "hp": 210, "atk": 18, "key_yellow": 2, "inv": ["treasure_map"], "weapon": "iron_sword" },
    "entityStatus": { "F03#o12": "Defeated", "F03#o7": "Collected", "F02#o3": "Opened" },
    "vars": { "elder_trust": 2 }, "flags": { "met_elder": true },
    "eventsStarted": ["e_lost_key"], "eventsFinished": ["e_intro"], "eventCounts": { "e_daily_gift": 3 },
    "npcTalk": { "elder": [1, 4, 0] }, "choices": {}, "counters": { "humanity": 1 }, "sideStories": {}
  }
}
```

- `meta`：轉生後仍保留的進度（劇情旗標、看過的結局、永久加成、鍛造配方）。
- `run`：這一輪。**擊敗的怪物、撿起的道具、打開的門與閘門、完成的地圖事件**在 `entityStatus`（第 5 節）。
  **事件變數**在 `vars`（只存有變動的；其餘是 `story/vars.json` 的預設值），另有 `flags`、事件記錄、重複次數與每位 NPC
  的對話進度。

## 3. 何時寫入，以及防止遺失的措施

- **自動存檔：** 有變動就標記為「待存」。連續 30 秒沒有新的變動才寫入，最久等 120 秒（`assets/data/save.json`），並在背景寫
  （`save_writer.h`）。換樓層、離開商店、開新遊戲、一輪結束、領取任務獎勵、救出村民和打倒頭目會立即存檔。
- **關閉與切到背景時**（`Game::flushSave`）：關閉視窗（`SDL_EVENT_QUIT`）、Android 把 App 切到背景、網頁被隱藏或關閉
  （`pagehide`、`visibilitychange`）時立即寫入，不會遺失自動存檔最後幾秒的進度。
- **不會新舊混雜：** 每個檔先寫在舊檔旁邊、確實寫到磁碟並讀回檢查，再改名就位；索引最後才寫，這時存檔才算數（文件 55 §3）。
  斷電後留下的是新的存檔，或是上一次的存檔。
- **備份：** 最後一次存檔損毀時，讀取上一次的；繼續遊戲頁面標示「使用備份」，並顯示訊息。
- **損毀不等於空：** 兩次存檔都讀不了時，存檔格顯示「存檔損毀」。不會讀取，也不會提供在那裡開新遊戲（那會覆蓋也許還能
  手動救回的檔案）；遊戲內的存檔頁仍可刻意存到那一格。
- **較新版本遊戲的存檔**（`saveVersion` 較高）仍可讀取，但絕不覆蓋：遊玩時不會寫入那一格，繼續遊戲
  頁面標示「較新版本的存檔」，並顯示訊息；存檔頁不提供那一格。它不認得的欄位會保留。
- **刪除存檔格**時連同備份一起刪除。

## 4. 修改存檔格式（版本與遷移）

**正式推出之前，舊存檔不轉換**（擁有者，2027-01-01；文件 55 §5）：`saveVersion`（索引裡的 `g_iSlotSaveVersion`）較低的存檔，或單一檔案的
`slotN.json`，會在標題畫面跳出對話框，按下確定後刪除。

- **新增欄位**只需要預設值，不需要新版本：檔案沒有這個欄位時，讀取端就用預設值。在 `f_ToJson` 寫入，用 `.value(名稱, 預設值)` 讀取。
- **改名、刪除、拆分欄位，或改變欄位的意義**要提高 `g_iSlotSaveVersion`。正式推出之後，還需要加上轉換步驟。
- `meta` 和 `run` 仍有自己的 `schemaVersion` 和遷移步驟（`save_system.cpp`）：測試情境的舊存檔靠它讀取。

## 5. 存檔中的樓層物件：穩定 id

會存狀態的樓層物件（怪物、道具、鑰匙、事件、閘門、門）在關卡檔中有穩定 id：`"objects": { "5,3": { "uid": "o12" } }`。
存檔以它作為狀態的鍵：`"F03#o12": "Defeated"`。

- **原因：** 以位置作鍵（`"F03|5,3"`，舊方式）的話，玩家已有存檔後在關卡編輯器移動敵人，存檔會標錯格子——那一格的新敵人
  一開始就被擊敗，而被移動的敵人又會出現。
- **關卡編輯器**在每次確認編輯時替每個這類物件給 uid（`o1`、`o2`……在樓層內唯一）；uid 跟著物件移動，新物件得到新的
  uid，複製出來的會重新編號。物件設定視窗會保留它。
- **`tools/add_stage_uids.py`** 替已出貨的關卡檔加上 uid（`--check` 列出缺少的檔案）。
- **舊存檔：** 樓層載入時，以物件舊位置鍵存的狀態會移到它的 uid 鍵（`Game::migrateStatusKeys`）。沒有 uid 的物件（舊的
  或手寫的關卡檔）仍以位置作鍵。

已發佈的樓層不要手動重新編號 uid：玩家的存檔參照的就是它們。

## 6. 為什麼用 JSON（而不是 SQLite 或 MongoDB）

- **MongoDB** 是資料庫伺服器：用於遊戲伺服器後面的雲端存檔，不適合本機存檔檔案。
- **SQLite** 可行（內建交易），但存檔是一整棵狀態樹，多半只會存一個 JSON 字串；格式變更一樣需要版本與遷移
  （`PRAGMA user_version`），還會多一個相依套件，網頁版也要另外建置 wasm。
- **有版本、原子寫入、備份與遷移的 JSON** 是單機遊戲的常見做法，也就是目前的做法。若在意檔案大小，nlohmann/json 可以把
  同樣的結構寫成 MessagePack 或 CBOR。

## 7. 測試

`save_store_test`（單元測試）：類別的拆分與合併；在存檔的每一步之前斷電，再於下一次存檔中斷電一次；損毀的檔案和索引；較新與舊的存檔；
背景寫入；自動存檔的時機。`save_test`（單元測試）：格式、版本 1 檔案以預設值讀取、uid 鍵。
`stage_core_test`：uid 存在、移動時保留、新物件有新的、且唯一。
