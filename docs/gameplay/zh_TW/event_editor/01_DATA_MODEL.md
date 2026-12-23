# 01 — 資料模型

> 英文原文：[01_DATA_MODEL.md](../../event_editor/01_DATA_MODEL.md)

事件編輯器沒有自己的檔案格式，讀寫的就是遊戲使用的檔案。遊戲的載入程式是
`src/core/game/systems/story/event_files.h`，編輯器的是 `tools/stage_event_editor/core/event_store.h`，Python 工具的是
`tools/event_files.py`。

## 1. 檔案

### 事件：`assets/data/events/<資料夾>/<eventId>.json`

**每個事件一個檔案**（自 2026-12-23 起；之前是 21 個 `pool_*.json`）。檔名就是事件的代號，文字也在檔案裡。
資料夾只是把相關的事件放在一起，不決定它們出現在哪裡；決定的是每個樓層自己的 `events` 清單與地圖。

```json
{
  "eventId": "ev_c1_hungry_soldier",
  "kind": "choice",
  "categories": ["side", "soldier"],
  "title": { "zh_TW": "飢餓的士兵", "en": "The Hungry Soldier" },
  "desc":  { "zh_TW": "...", "en": "..." },
  "text":  { "zh_TW": "...", "en": "..." },
  "actions": [ { "type": "startDialogue", "dialogue": "c1_soldier" } ]
}
```

| 欄位 | 意義 |
|---|---|
| `eventId` | 和檔名相同，在所有資料夾中唯一。慣例是 `ev_<地點>_<名稱>`，但任何名稱都可以，包括繁體中文；因為是檔名，不能有 `" ' < > & \| \ / : * ?` |
| `kind` | `assets/data/events/kinds.json` 中的一個類型：地圖與紀錄上的圖示；在 **類型** 分頁中編輯（[06](06_EVENT_LOGIC.md)） |
| `categories` | 它屬於哪些故事，由人設定。其他分類由資料推算，不會寫入（[09](09_STORY_LINES.md) §3） |
| `title`、`desc`、`text` | 事件紀錄中的名稱與說明，以及地圖上顯示的那行字：每種語言一段。若是一個字串，就是 `text.json` 中由多個事件共用的一行（寶箱、商店武器） |
| `pickup` | 每次踩到它的格子會得到什麼：`{"hp": 10, "gold": 12}`、`{"hp": -8}`、`{"shard": true}`。2026-12-23 之前，遊戲是從代號裡的字猜的 |
| `trigger`、`requires`、`actions`、`next` | 何時觸發、什麼條件、做什麼（[06](06_EVENT_LOGIC.md)）。`actions` 每個事件只執行一次，`pickup` 每一格都給 |
| `inLog` | 選用。`false` 讓這個事件不進事件紀錄；預設值來自它的類型 |

### 資料夾與分類：`assets/data/events/categories.json`

`folders` 依閱讀順序列出資料夾。**新資料夾一定要加在這裡**（編輯器會自動加），因為 Android 無法列出資料夾裡的檔案。
`groups` 列出分類、名稱與顏色。

| 資料夾 | 內容 | 事件數 |
|---|---|---|
| `village/` | 村莊：鐘與村長 | 13 |
| `ch01/` | 第一章 | 10 |
| `ch02/` | 第二章 | 4 |
| `ch03/` | 第三章 | 7 |
| `ch04/` | 第四章 | 5 |
| `ch05/` | 第五章 | 8 |
| `ch06/` | 第六章 | 8 |
| `ch07/` | 第七章 | 6 |
| `chests/` | 頭目寶箱 | 14 |
| `common/` | 多層共用的小收穫 | 38 |
| `dungeon/` | 地下城塔 | 6 |
| `weapons/` | 商店可打造的武器 | 6 |

### 樓層：`assets/data/story/floors/F01.json` … `F70.json`

每個樓層設定在 `"events"` 中列出它能抽到的事件，另外還有它的 `act`（`ch_01` …
`ch_10`）、迷宮、敵人和劇情。旁邊的 `F01.stage.json` 是產生出來的地圖格；裡面沒有
事件，編輯器會略過它。

```json
{ "id": "F01", "act": "ch_01", "events": ["ev_c1_hairpin", "ev_c1_hungry_soldier"], ... }
```

### 文字：`assets/data/text.json`

遊戲其他部分的文字，以及少數由多個事件共用的句子。事件自己的文字在事件檔裡。

## 2. 它們如何連結

```
樓層 ──列出／放置──▶ 事件（文字、動作、pickup） ──startDialogue──▶ dialogue/<id>.json
```

## 3. 問題規則

載入器會回報三種問題。每一種都是遊戲在執行時會碰到、或永遠不會顯示的東西：

| 規則 | 意義 | 在遊戲中會怎樣 |
|---|---|---|
| **孤立事件** | 踩到才觸發的事件，不在任何地圖上（塔的樓層、地下城塔），也沒有樓層列出它 | 永遠不會出現 |
| **缺少的事件 ID** | 樓層列出了一個沒有任何事件池定義的 ID | 抽到那一格時什麼也找不到 |
| **缺少文字鍵** | 事件的 `text` 鍵在 `text.json` 中沒有對應項目 | 玩家會看到原始的鍵名 |

值得在編輯器中加入的規則（`event_graph.cpp` 還沒有）：

- **未翻譯的文字：** 每種語言都是同一個字串，或字串帶有 `"_todo": true`。
- **重複的 ID：** 同一個 `eventId` 出現在兩個事件池。目前第二個會被默默略過。
- **事件池組合：** 某層樓的事件違反產生器的規則：至少一個 relic 或 whisper，
  且至少一個 cache（`pool_common.json` 註解中記載的限制）。

## 4. 目前資料的狀況

*本節是歷史紀錄：數量與事件池名稱是 2026-12-23 之前的。現在上面的資料夾共有 125 個事件，`floor_index.json` 由原生編輯器寫入；
手動更新請執行 `node tools/web_editors/sync_floor_index.mjs`。*

2026-10-05 對 repo 執行的結果：

- **4 個孤立事件：** `ev_village_grave_new`、`ev_village_dog_bowl`、`ev_village_bell_rope`、
  `ev_gate_broken_ram`。
- **376 個缺少的事件引用，指向 92 個不同的 ID，分布在 49 層樓（F22–F70，第 ch_04 到
  ch_10 章）。** 第 3 幕之後沒有任何事件池檔。這些 ID 已經命名好了，例如
  `ev_cavern_echo_wall` 和 `ev_common_relic_road_v3`，而且每個在 `text.json` 中都有一個佔位文字，
  放在不帶 `.text` 後綴的 ID 底下，標記為 `"_todo": true`，內容就是 ID 本身。
- **在事件池中的事件，缺少文字鍵 0 個。**
- **還沒有翻譯：** 現有的事件字串在每種語言中都是同一段中文。

所以編輯器的第一個真正工作，是用樓層已經使用的 ID 建立 `pool_act04` … `pool_act10`，
並撰寫它們的文字。

**2026-10-12 完成（負責人對 Q10 的答覆「a」）：** 這 92 個 ID 現在都是獨立的事件，各有事件池紀錄，以及自己的英文標題、
說明與文字：`pool_act04` … `pool_act10`（第 4–10 章的種子 ID 與它們的變體），另外 `pool_common` 多了 28 筆
`ev_common_*_v2` … `_v5`。`_v2` … `_v5` 不再是同一個事件的複本，每個講的內容都不同。事件池現在共有 126 個事件，
沒有任何樓層列出未定義的 ID（`unit.player_menu_test` 會檢查）。目前只有英文；其他語言在要求翻譯之前會改用英文。

**每層的事件索引**（`assets/data/events/floor_index.json`，Q10）：一個產生出來的檔案，列出每層列出或放置的事件
（id、類型、英文標題、事件池、格子）、該章在此層的劇情節點，以及樓梯鎖，並把每個事件對應回它所在的樓層。
由 HTML 編輯器寫出（`tools/web_editors/floor_index.js`）：關卡或事件編輯器開啟專案資料夾時，以及每次存進資料夾後。
索引與樓層不符時，`unit.floor_index_test` 會失敗（手動改過 JSON 後：用編輯器開啟資料夾即可）。
