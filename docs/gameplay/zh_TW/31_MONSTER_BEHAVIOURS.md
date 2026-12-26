> 英文原文：[31_MONSTER_BEHAVIOURS.md](../31_MONSTER_BEHAVIOURS.md)

# 31 — 樓層上的怪物行為：會逃跑的搬寶怪

擁有者，2026-12-03：「為樓層上怪物的 AI 行為（現在只有待著不動）做一個逃跑行為。我想讓一隻怪物搬著寶箱，往遠離玩家的地方走，
讓玩家可能在小地圖上看到「?」；怪物有時隨機從 A 走到 B，玩家一靠近就遠離玩家，讓玩家想追牠。在一個範圍內隨機走動、逃跑速度與
時機都是怪物行為檔裡可調的參數；怪物有這個行為，就在 behavior 欄位填它的名字。」

同一天在 Windows 上完成。

## 1. 玩家看到的

- **搬寶小鬼**（`loot_runner`）站在 F02 的開闊大廳，**頭上舉著一個寶箱**。
- **牠會閒晃。** 不時從所在處走到範圍內隨機的一格（以家為中心各方向 3 格），停一下，再走。
- **牠會逃。** 主角離牠 4 步以內（繞牆走的步數，不是直線）時，牠就逃，比閒晃快。每一步都走旁邊空格中離主角最遠的一格，
  從不往主角靠近；一樣遠時選出路較多的一格，比較不會跑進死路。
- **牠抓得到。** 主角按住方向鍵的一步（110 ms）比牠逃的一步（190 ms）快。牠也會累：連續跑 5 秒會停 1.4 秒喘口氣。
  被逼進死路時牠只能停在原地。撞上牠就開始戰鬥，跟其他怪物一樣。
- **牠會冷靜下來。** 主角超過 7 步遠，而且牠至少已經跑了 1.5 秒，牠就不跑了，之後的範圍改成停下的地方附近（`newHome`）。
- **小地圖上看得到。** 牠跟其他怪物一樣是交叉的劍，但牠的行為設定是 `"miniMap": "always"`：在小地圖範圍內，就算是主角還沒看過的
  格子也會顯示，提示玩家去追。
- **牠的寶物。** 牠很弱（HP 30），掉落很豐富：攻擊寶石與紅藥水（機率 1.0）、星塵（0.5），以及 40 金幣。
- **3D 中移動平順。** 在格子間平滑移動，每一步輕輕跳一下，影子跟著走，寶箱也跟著晃。
- **戰鬥、對話或選單開著時，一切都會暫停。**

## 2. 資料

### 2.1 怪物用名字指定行為

- 在 `enemies.json` 的紀錄：`"behavior": "runAway"`。
- 單一擺放的怪物，在關卡檔的物件：`objects."x,y".behavior`，優先於紀錄。
- 兩者都沒有的怪物像以前一樣站著不動。
- 行為檔沒有的名字會寫進記錄，怪物站著不動。

### 2.2 `assets/data/monster_behaviors.json`

資源鍵是 `data.monster_behaviors`。`"behaviors"` 下每一項是一個名字和它的數字；`"type"` 說用哪種大腦：`"runAway"`（下表）或 `"chase"`（§2.3）。
同一種可以有幾個名字、各自的數字（例如較快的 `"runAwayQuick"`）。

| 欄位 | 檔案裡的值 | 作用 |
|---|---|---|
| `areaRadius` | 3 | 以家為中心各方向閒晃幾格；0：只會等 |
| `wanderStepMs` | 650 | 閒晃時走一格的時間 |
| `pauseMs` | [1200, 3500] | 兩次閒晃之間等多久，在兩數之間隨機；一個數字 = 固定 |
| `fleeWithin` | 4 | 主角在這麼多步以內：逃 |
| `fleeStepMs` | 190 | 逃跑時走一格的時間（主角按住是 110） |
| `fleeAtLeastMs` | 1500 | 開始逃後至少逃這麼久 |
| `calmBeyond` | 7 | 之後主角超過這麼多步就冷靜（不會小於 `fleeWithin`） |
| `tiredAfterMs` | 5000 | 不停地跑這麼久就休息；0：不會累 |
| `restMs` | 1400 | 休息多久（站著不動：抓牠的時機） |
| `newHome` | true | 逃完後範圍改在停下的地方；false：走回原本的範圍 |
| `miniMap` | `"always"` | `"always"`：在小地圖範圍內，沒看過的格子也明亮地顯示圖示；`"seen"`：跟其他怪物一樣 |
| `carry` | `"chest"` | `"chest"`：頭上的寶箱，用平面色塊畫；`""`：不拿東西 |
| `hop` | 0.12 | 每一步跳多高（格） |

### 2.3 類型 `"chase"`：追擊（2026-12-21）

第二座塔迷宮裡的怪物群（[38](38_DUNGEON_TOWER.md) §4）。平常照上面的方式閒晃（`areaRadius`、`wanderStepMs`、`pauseMs`、`miniMap`、
`hop`），看到主角會追過來：

| 欄位 | `packChase` | 作用 |
|---|---|---|
| `chaseWithin` | 5 | 主角在這麼多步以內：追過來；追到就開打 |
| `chaseStepMs` | 280 | 追的時候走一格的時間 |
| `giveUpBeyond` | 9 | 主角超過這麼多步：放棄 |
| `restMs` | 1500 | 放棄後多久不理主角 |

### 2.4 給什麼

抓到時給的東西是牠在 `enemies.json` 紀錄裡的 `drops` 與 `gold`，跟其他怪物一樣。

## 3. 程式

- `src/core/game/systems/floor/run_away.h/.cpp`：大腦，純邏輯。
  - `RunAwayParams` 存數字，`f_RunAwayBehaviorsFromJson` 讀檔。
  - `RunAway` 是大腦：模式有等待、閒晃、逃跑、休息。`f_Update(dt, grid, player)` 依時間執行。
  - 樓層透過 `BehaviorGrid` 傳入：`f_Open` 是主角能走的格子（兩者之間的步數），`f_Free` 是怪物能踏的格子。
    主角所在的格子、樓梯、門，或有其他東西站著的格子都不能踏。
  - 種子取自樓層 id 與實體，所以同一層在測試和重播中走法相同。
  - 由 `unit.run_away_test` 測試。
- `src/core/game/core/game_behaviors.cpp`：遊戲這一側。
  - `Game::f_LoadBehaviors` 在載入資源時讀檔；`f_StartBehaviors` 在載入樓層時為每隻怪物建立大腦。
  - `f_UpdateBehaviors` 每一幀執行（有任何對話框或選單開著時不動），實體跟著大腦移動。
  - 繪製用的有 `f_BehaviorDrawOffset`、`f_BehaviorHop` 與 `f_DrawCarried`（寶箱）。
- 繪製：
  - `MonsterObject::f_Rect` / `f_Render`（`map_objects.cpp`）畫平滑的位置、跳動與寶箱。
  - `Game::f_Walk3DShadows` 讓影子跟著牠。
  - `Game::f_DrawMiniMap` 處理 `"miniMap": "always"`。
- **3D 中沒有貼圖的方塊：** `GltfRenderer` 現在用它自己的顏色、**不打光**來畫沒有貼圖的平面色塊。打光時，圖片的自發光（沒有貼圖
  限定形狀的發光）會把所有顏色都洗成同一種灰。
- **存檔的狀態：** 移動過的怪物保留牠家那一格的狀態鍵（`Entity::m_iHomeX/Y`、`Game::f_StatusKeyAt`），所以逃跑後被打倒的怪物
  會一直是打倒的。搬寶小鬼也有關卡編輯器的 uid（`o19`）。
- **牠的位置不存檔。** 讀檔或重新進入樓層時，牠從家那一格開始，跟回合制的徘徊怪（`roamer.h`）一樣。
- 大型怪物（2 × 2）不適用：牠們有徘徊怪的行為。
- 名稱：欄位在 `field_keys.h`。`game_names.h` 有 `toms::behavior`、`behavior_mode`、`mini_map_show`、`carry` 與
  `key_prefix::g_pszMonster`；程式裡原有的 `"monster:"` 字串改用這個常數。

## 4. 測試

- `unit.run_away_test`：
  - 讀檔（預設值、未知的種類略過）；
  - 閒晃：留在範圍內，不站在牆上，以 `wanderStepMs` 走；
  - 繪製在格子間平滑移動；
  - 逃跑：以 `fleeStepMs` 跑，遠了就冷靜；
  - 走廊追逐：牠從不往主角走，主角在死路抓到牠；
  - 休息：休息時不動，持續 `restMs`；
  - 同樣的種子走法相同。
- `scenario.walk_run_away`：F02，主角離搬寶小鬼 3 步。70 幀後牠在逃，走了 3 步以上，離主角超過 3 步
  （`"expect": {"runAway": {"mode", "minSteps", "fartherThan"}}`）。
- `tools/test_select.py` 在 `run_away*`、`game_behaviors.cpp`、`monster_behaviors.json` 與這個情境改動時選這兩個測試。

## 5. 未決

- 只有 F02 有搬寶小鬼。請告訴我哪些樓層要放（或在關卡檔的物件上給任何怪物 `"behavior": "runAway"`）。
- 牠暫時用芽苗小鬼的圖；牠自己的圖（背著袋子的小偷）還沒做。
