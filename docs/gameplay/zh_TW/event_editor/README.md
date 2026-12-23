# 事件編輯器

> 英文原文：[README.md](../../event_editor/README.md)

**現況：** 原生的事件編輯器在 `stage_event_editor.exe` 中（[02](../02_STAGE_EDITOR.md) 第 6 節；見下方「下一步」）。
這個資料夾的設計最初規劃成 `toms_editor` 的一個分頁；`toms_editor` 和它唯讀流程圖的程式碼
（`src/editor/src/event_graph.*`、`event_flow_view.*`）已在 2026-10-31 移除。

事件編輯器處理隨機樓層事件：每層樓可能抽到的遺物、低語、
補給、陷阱和救援。它會顯示哪些樓層能抽到哪些事件，讓你在同一個地方編輯事件和它的文字，
並在遊戲碰到之前就列出資料問題。

## 文件

| 檔案 | 內容 |
|---|---|
| [01_DATA_MODEL.md](01_DATA_MODEL.md) | 事件檔、資料夾與分類，它們和樓層如何連結，以及問題規則 |
| [02_EDITOR_DESIGN.md](02_EDITOR_DESIGN.md) | 視窗配置、每個面板、儲存、復原，以及開發階段 |
| [03_USER_GUIDE.md](03_USER_GUIDE.md) | 常見工作怎麼做：今天手動做，以及編輯器推出後怎麼做 |
| [05_FLOOR_LINKS.md](05_FLOOR_LINKS.md) | 一層樓有多個樓梯、樓梯要等某個事件完成才開放：格式、遊戲規則、檢查 |
| [06_EVENT_LOGIC.md](06_EVENT_LOGIC.md) | 事件觸發方式（踩到、交談、變數改變、連結）、條件、動作、直接連結、事件變數，以及節點圖編輯器 |
| [07_KEY_GATES.md](07_KEY_GATES.md) | 專屬鑰匙門（只有一個劇情道具能開的門）、給予該道具的事件動作，以及鐘的事件鏈：跨越 F02–F06 的六個事件 |
| [08_NPC_DIALOGUE.md](08_NPC_DIALOGUE.md) | NPC 與綁定的事件（2026-10-16 已實作）：依交談索引輪替的閒聊台詞、多個事件啟用時的話題選單、有結果的選項（屬性、變數、道具、事件）、已完成話題的處理，以及如何用同樣的元件串起更大的故事 |
| [09_STORY_LINES.md](09_STORY_LINES.md) | 每個事件的分類清單、每個事件一個檔案（2026-12-23 完成）；故事地圖、wiki 頁面的計畫 |
| [10_EVENT_CATEGORIES.md](10_EVENT_CATEGORIES.md) | 全部 125 個事件的樓層與分類 |
| [04_TUTORIAL.md](04_TUTORIAL.md) | 歷史紀錄：已停用的 HTML 版的教學 |

## 儲存

`stage_event_editor.exe` 的 **儲存** 只寫入真正有變更的檔案，並先把每個檔案複製到 `Build/editor_backups/<日期-時間>/`：

| 檔案 | 寫法 |
|---|---|
| `assets/data/events/<資料夾>/<eventId>.json` | 您改過的事件，每個一個檔案，文字也在裡面；改名、搬移或刪除的事件會移除舊檔；編輯器不認識的欄位會保留 |
| `assets/data/events/categories.json` | 只有新增資料夾時 |
| `assets/data/events/kinds.json`、`story/vars.json` | 依類型分頁／事件變數重寫 |
| `assets/data/story/floors/F??.json` | 只改 `events`、`act` 和 `stairs`；樓層設定的其他內容不變 |
| `assets/data/story/flags.json`、`counters.json` | 只改有變更的那幾行，所以手動對齊的排版會保留 |

瀏覽器版的**關卡**編輯器（`tools\web_editors\serve.cmd`）仍可使用，它的事件按鈕會請您到這裡。HTML 版事件編輯器和它的教學已在
2026-12-23 停用（Q238，留在 Git 歷史中）。

## 下一步

分類清單、故事地圖與 wiki 頁面：[09_STORY_LINES.md](09_STORY_LINES.md) §6。更早的計畫：細節在 [02_EDITOR_DESIGN.md](02_EDITOR_DESIGN.md) 第 5 節。
