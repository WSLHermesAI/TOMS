> 英文原文：[08_TEST_SCENARIOS.md](../08_TEST_SCENARIOS.md)

# 08 — 測試情境：用設定檔直接開始任何場景

**情境（scenario）**讓遊戲依設定檔直接開始在某一個場景，所以遊戲的每個部分都能單獨測試：一場戰鬥、一段對話、商店、存檔
當下的某一層樓。不必從標題畫面一路走過迷宮。每個情境同時也是一個自動測試。

```
toms_game --scenario=tests/scenarios/battle_slime          # 玩這個情境（資料夾代表其中的 scenario.json）
toms_game --scenario=tests/scenarios/battle_slime --scenario-test   # 執行它的測試：它的畫格與按鍵，然後檢查
toms_game --arena=slime,bat:wand                           # 武器測試場：依序和這些敵人戰鬥，使用魔杖
tools\test.cmd -L scenario                                  # 所有情境測試
tools\test.cmd -R scenario.store_buy                        # 單一個
```

腳本執行（`--scenario-test`、`--frames`、`--fixed-dt`、`--screenshot`、`--record`）不會顯示視窗，不會被不小心關掉（擁有者，2026-12-24）；想看時加上 `--show-window`。

情境在 `toms_game` 中執行（`--scenario=<資料夾>`，見上方），或從**戰鬥編輯器的「情境」分頁**執行（[13](13_BATTLE_EDITOR.md)）：
列出 `tests/scenarios/`（與 `_cloud/`）的每個情境與它的場景，`_comment` 是提示文字；按兩下在編輯器的遊戲畫面中遊玩；按右鍵開啟它的
資料夾或編輯它的 `scenario.json`；**Open scenario folder...** 加入另一個情境資料夾。（2026-10-31 以前這是 toms_editor 的情境面板。）

情境**從不寫入存檔**：它的遊戲沒有存檔欄位，作為起點的存檔是從情境資料夾讀取的。

## 1. 資料夾

每個情境是 `tests/scenarios/` 底下的一個資料夾，放 `scenario.json` 以及它用到的其他檔案：存檔、對話、關卡。新資料夾在下次
CMake configure 之後就成為新的測試 `scenario.<資料夾名稱>`。多個情境共用的檔案放在 `tests/scenarios/_shared/`，情境用
`"include"` 引入。

```
tests/scenarios/
  _shared/mid_game.json         共用："save": "save_mid_game.json"
  _shared/save_mid_game.json    一個存檔（遊戲本身的存檔格式）
  stage_from_save/scenario.json
  stage_from_save/save.json     這個情境自己的存檔
  dialogue_from_file/scenario.json
  dialogue_from_file/dialogue.json
  ...
```

## 2. 設定檔

除了 `scene` 之外都可以省略。遊戲依以下順序套用各欄位：

```json
{
  "_comment": "這個情境顯示什麼",
  "include": ["../_shared/mid_game.json"],
  "scene": "battle",
  "save": "save.json",
  "stage": "F04",
  "stairLocks": [ { "floor": "F01", "event": "ev_common_whisper_old_song" } ],
  "flags": ["hub.village"],
  "eventsDone": ["ev_elder_north_road"],
  "player": { "x": 3, "y": 5, "hp": 200, "maxhp": 300, "atk": 30, "def": 20, "gold": 500, "exp": 0, "lv": 8,
              "keys": { "yellow": 2, "blue": 1, "red": 0 }, "attrs": { "str": 3, "agi": 2 }, "attrPoints": 3,
              "inventory": ["potion_red"], "give": ["wand"], "equip": ["wand"] },
  "battle": { "enemy": "slime", "hp": 300 },
  "test": { "frames": 60, "keys": "enter@20" },
  "expect": { "scene": "store", "inventoryHas": ["potion_red"] }
}
```

| 欄位 | 作用 |
|---|---|
| `include` | 先讀取的其他設定檔。這個檔案的欄位蓋在上面：物件逐一合併鍵值，其他的直接取代。被引入的檔案也可以再引入別的。 |
| `scene` | 要開啟的場景（第 3 節）。 |
| `save` | 從這個存檔開始，使用遊戲的存檔格式（複製 `save/slotN.json` 即可）。沒有就是新遊戲。 |
| `stage` | 前往這個樓層（`F04`）、關卡 id（`stage02`）或關卡檔（`my_floor.stage.json`，放在設定檔旁邊）。 |
| `stairLocks` | 把某層第一個上樓梯鎖在事件之後：`{ "floor": "F01", "event": "ev_a" }`，或多個事件用 `"events": [...]`（全部完成才打開，W38）。 |
| `flags` | 要設定的流程旗標（例如 `hub.village` 解鎖村莊）。 |
| `eventsDone` | 像玩家一樣完成的事件。它們的獎勵、解鎖與通知都會發生。 |
| `graphicsLevel` | 畫面品質（[27](../../engine/zh_TW/27_GRAPHICS_OPTIONS.md) §1.2）：0 高、1 中、2 低、3 自動。 |
| `cards` | 持有的怪物卡片：`{ "slime": 2 }`（練習場，[16](16_SKILLS_AND_PLAYS.md) §5）。 |
| `player` | 新遊戲開始時裝備著弓（初始武器）；`"unarmed": true` 會卸下它。接著 `give` 與 `equip`（依 `items.json` 的 id 給道具與裝備；`give` 中也可以用 `gold:<n>`、`exp:<n>`、`points:<n>`），再套用給定的數值。`inventory` 會取代背包內容。`weaponExp`（`{ "<武器 id>": <經驗> }`）或 `weaponLevel`（`{ "<武器 id>": <等級> }`）設定武器等級。 |
| `test` | 自動測試用：場景開啟後執行幾個畫格，以及要按的鍵（`鍵@畫格`，從場景的第一個畫格算起；鍵名和 `--keys` 相同），以及 `clicks`：在設計座標上按滑鼠左鍵（`x:y@畫格`，以預設畫布為準（[12](12_UI_LAYOUT.md) §2.1），同 `--clicks`；點在畫布外測試會失敗；一次點擊先懸停 2 畫格、按下 2 畫格，再放開）。 |
| `expect` | 測試結束時檢查什麼（第 4 節）。沒有的話只檢查場景是否正在顯示。 |

設定檔中的檔名是相對於**該檔案**本身。共用檔案指定的存檔，會在共用檔案旁邊尋找。

## 3. 場景

| `scene` | 開啟的畫面 | 專屬欄位 | 範例資料夾 |
|---|---|---|---|
| `title` | 遊戲啟動時的標題畫面 | — | `title` |
| `stage` | 行走場景：玩家在樓層中，處於存檔或給定的時刻 | — | `stage_new_game`、`stage_from_save`、`stage_from_events` |
| `battle` | 與 `enemies.json` 中某個敵人的戰鬥（敵人不在地圖上） | `battle`：`enemy`，可選擇覆寫 `hp`、`atk`、`def`、`atk_interval_ms`、`moves`、`look`、`break`、`events`；`party`：最多再兩隻（id，或 `{ "enemy": id, ...覆寫 }`）；`pace`：`cooldown` / `stamina`；`super`：`true` 填滿絕招能量（絕招可用；[16](16_SKILLS_AND_PLAYS.md) §6）；`play`：攻擊的玩法，`track`（情境中的預設）、`bow`、`slice`、`circles` 或 `weapon`（身上武器自己的玩法，`weapon_play.json` 的 `"play"`；[15](15_BATTLE_REVAMP.md) §3.3）；`command`：測試每回合在指令選單選什麼，`attack` 或 `wait`（放棄這一回合），沒寫就等測試自己操作（[41](41_BATTLE_COMMANDS.md)）；`rules`：這場戰鬥用的 `data/battle.json` 數值（`{ "stamina": {...}, "break": {...} }`）（[13](13_BATTLE_EDITOR.md)） | `battle_slime`、`battle_strong_player`、`battle_bow`（弓的戰鬥片段；另有 `battle_bow_charge`、`battle_bow_idle`）；`battle_party`、`battle_party_target`（三隻怪物）；`battle_parry`、`battle_jabs`、`battle_spell_break`、`battle_break`、`battle_transform`、`battle_stamina`、`battle_stamina_short`、`battle_attack_in_combo`、`battle_combo_holds`（戰鬥規則）；`battle_guard_early`、`battle_guard_bar`、`battle_result`（改版：防禦的時機、結算的評等）；`battle_play_bow`、`battle_play_slice`、`battle_play_circles`（每把武器自己的玩法）；`battle_guard_warn`、`battle_guard_warn_early`、`battle_rhythm`、`battle_special_guard`、`battle_ultimate_star`（16：「!」防禦、怪物的節奏、特殊防禦玩法、武器的招式） |
| `battleWon` | 那場戰鬥之後的勝利畫面 | 同 `battle` | `battle_won` |
| `arena` | **武器測試場**（[07](07_GAMEPLAY_PLAN.md) 第 0 階段）：依序和列出的敵人一場接一場地戰鬥，每場都是滿血，沒有獎勵，也不影響故事。勝利後按 Enter 開始下一場；落敗後自動開始。武器是玩家的：初始的弓，用 `player.equip` 換別的，用 `player.unarmed` 則空手。`toms_game --arena=<敵人,...>[:<武器>]` 不用檔案也能開啟（沒寫武器：空手） | `battle`：`enemies`（或 `enemy`），以及和 `battle` 相同的覆寫值，套用到每一場 | `arena_unarmed`、`arena_wand`、`arena_restart` |
| `weaponTrial` | **開場故事**（[07](07_GAMEPLAY_PLAN.md) 第 15 節）：老武師的對話（`dialogue/weapon_master.json`），就像標題畫面的新遊戲開啟它一樣；它的選項在試用戰鬥（武器測試場）中試用武器並留下一把 | — | `trial_start`、`trial_try_sword`、`trial_choose_staff` |
| `miniGame` | **獎勵事件**（[07](07_GAMEPLAY_PLAN.md) 第 16 節）：`"miniGame": "<data/minigames.json 中的 id>"` 開啟它；Enter 開始並點擊各點 | — | `minigame_chest`、`minigame_crystal` |
| `dialogue` | 一段對話：遊戲內的（`id`），或設定檔旁邊的檔案（`file`）；可用 `node` 指定起始節點 | `dialogue`：`id` 或 `file`、`node` | `dialogue_by_id`、`dialogue_from_file` |
| `talk` | 和 NPC 交談：依已完成的事件出現閒聊、話題或話題選單 | `talk`：`npc`（`npcs/` 的 id） | `talk_elder` |
| `store` | 商店（情境中直接解鎖） | — | `store_buy`、`store_from_save` |
| `menu` | 玩家選單的某個分頁 | `menu`：`tab` = `status`、`gear`、`items`、`events`、`cards` 或 `system` | `menu_status` … `menu_system`、`menu_cards`、`events_stairs_where` |
| `saveLoad` | 存檔／讀檔畫面 | `saveLoad`：`mode` = `save` 或 `load` | `save_load` |
| `menu` + `cards` | 練習場（[16](16_SKILLS_AND_PLAYS.md) §5）：在卡片分頁按 Enter，用選中的卡片特訓 | — | `training_cards` |
| `stageSelect` | 關卡選擇（已到過的樓層） | — | `stage_select` |
| `stairsConfirm` | 樓梯上的「要上樓／下樓嗎？」詢問 | `stairs`：`to`（樓層）、`up`（true／false） | `stairs_confirm` |
| `notice` | 由設定產生的通知，例如鎖住的樓梯的事件完成後的「樓梯已解鎖」 | — | `notice_stair_unlock` |
| `ending` | 結局畫面 | `ending`：`id`（`story/endings.json` 中的 `e_01` …） | `ending` |
| `hub` | 村莊大廳的某個地點（它的對話）；解鎖旗標要放在 `flags` | `hub`：`location` | `hub_village` |
| `main` | 主畫面（[27](27_ATTACK_MOMENT_AND_TOWER_RUN.md) 第 6 節） | — | `main_screen`、`main_pick_chapter` |
| `climb` | 爬一章（[27](27_ATTACK_MOMENT_AND_TOWER_RUN.md) 第 3 節）：第一層、滿 HP；要求時立刻結束 | `climb`：`chapter`、`stamina`、`cleared`（先前通過的章）、`end`（`died` 或 `cleared`） | `climb_died`、`climb_cleared` |

節點動畫與粒子預覽已經有自己的選項（`--anim=<檔案>#<片段>`、`--fx=<檔案>#<特效>`；[05](../../engine/zh_TW/05_ANIMATION.md)、
[07](../../engine/zh_TW/07_PARTICLES.md)）。

**玩法規劃（[07](07_GAMEPLAY_PLAN.md)）中的新場景**做好時會在這裡加上場景名稱：
- 武器測試場：已完成（上面的 `arena`）。每種新武器的玩法都先在那裡試；
- 卡片收集頁：`menu` 的 `cards` 分頁；
- 其他模式，各自是一個場景。

計畫的每個階段完成時都附上它的情境。

場景 `weaponTrial` 開始新遊戲的武器試煉（先是序章）；加上 `"battle": {"tryWeapon": "<武器>"}` 則直接用該武器進入試煉戰鬥（2026-11-27；情境
`tutorial_staff`）。`expect` 的 `tutorialStep`：試煉戰鬥的教學步驟（0 為第一步）；`tutorialTextHas`：教學框的文字包含這段；給 text.json 的 key
時，比對它在目前語言的文字；`tutorialHowTo`：`true` 表示教學框在教目前武器的玩法（data/weapon_trial.json 的 `howTo`）。

## 4. 測試檢查什麼

在 `test` 的畫格結束時：
- **場景**：`expect.scene`（預設是 `scene`）必須正在顯示。例如 `battle` 表示戰鬥仍在進行，`stage` 表示樓層上沒有任何
  視窗。
- **可選的數值：**

  | 欄位 | 檢查 |
  |---|---|
  | `menuTab` | 玩家選單所在的分頁 |
  | `gold`、`hp`、`lv` | 玩家的數值 |
  | `arenaFights`、`arenaWins` | 測試場中開始的場數／勝利的場數 |
  | `enemyAnim` | 戰鬥畫面上怪物的狀態：`idle`、`attack`、`hurt`、`die`（[05](../../engine/zh_TW/05_ANIMATION.md)「戰鬥中的怪物」） |
  | `foesDown`、`target` | 戰鬥中倒下的怪物數；攻擊打向的怪物（0 = 第一隻） |
  | `battleEvents` | `{ "parry": 1, "hit": 0 }`：紀錄中每種戰鬥事件的數量（`toms_game --battle-log` 會印出） |
  | `pace` | 戰鬥的節奏：`cooldown` 或 `stamina` |
  | `grade` | 勝利後結算畫面的評等：`S`、`A`、`B` 或 `C`（[15](15_BATTLE_REVAMP.md) §3.6） |
  | `enemyClip` | 它為那個狀態播放的片段（`attack`，或某隻怪物自己的 `attack_<id>`） |
  | `battleAnim` | （需要 `"battle3d": true`）3D 主角顯示的片段：`charge`、`attack`、`miss` 或 `idle`（[05](../../engine/zh_TW/05_ANIMATION.md)〈角色〉） |
  | `crystals` | 玩家擁有的水晶（[07](07_GAMEPLAY_PLAN.md) 第 16 節；`give` 也接受 `crystals:<n>`） |
  | `equipped` | 裝備中武器的 id（沒有則為 ""） |
  | `gearOwned` | `["<id>", ...]`：擁有的裝備正好是這些，順序不限 |
  | `dialogueNode` | 對話開著，且在這個節點 |
  | `heroAt` | `"atMonster"`：主角已跳過去，站在目標面前；`"atHome"`：他在自己的位置（[41](41_BATTLE_COMMANDS.md) §4） |
  | `shot` | `true`：鏡頭正對著攻擊（在主角身後，或跳過去後在他側邊）；`false`：已回到平常的畫面 |
  | `battleClip` | （需要 `"battle3d": true`）3D 主角在該狀態播放的片段 |
  | `weaponLevel` | `{ "<武器 id>": <等級> }`：每把武器由勝場得到的等級（[07](07_GAMEPLAY_PLAN.md) 第 13 節） |
  | `cards` | `{ "slime": 1 }`：每種怪物持有的卡片張數 |
  | `stairUpLocked`、`stairUpMarked` | 目前樓層第一個上樓梯：鎖住或打開；有金色箭頭標記（剛打開） |
  | `stage` | 目前的樓層 |
  | `inventoryHas` | 背包中的道具 |
  | `flags` | 必須已設定的流程旗標 |
  | `drawn` | `{ "monster": 1, "item": 1 }`：最後一個畫格在 3D 樓層上，每種東西（`monster`、`item`、`npc`、`event`）至少畫出這麼多個；因為大小、視野或霧而略過的，或沒有圖的，都不算（2026-12-16） |
  | `condition` | 遊戲本身格式的任何條件，和事件的 `requires` 相同 |

檢查失敗時會印出例如 `[scenario] <name>: FAILED  gold is 350, expected 999`，遊戲以代碼 3 結束，測試失敗。設定檔無法讀取，
或指定了不存在的敵人、對話、道具、大廳地點，也會在開始時同樣失敗。

測試會把最後一個畫格存成 `Build/<preset>/test-run/scenario/<name>/<name>.png` 供查看。它不和參考圖比較，所以畫面的改變不會讓
情境失敗；那是截圖測試（`smoke.*`）的工作。

## 5. 變更會執行哪些情境

`tools\test.cmd`（只測變更，[08](../../project/zh_TW/08_TESTS.md)）挑選情境的方式和截圖測試相同：
- `tests/scenarios/<name>/` 中的變更執行 `scenario.<name>`；
- `_shared/` 或執行腳本的變更執行所有情境；
- 遊戲程式依檔名縮小範圍：`game_combat.cpp` 執行 `scenario.battle_*`，`game_store.cpp` 執行 `scenario.store_*`，對話檔執行
  `scenario.dialogue_*` 與 `scenario.talk_*`，依此類推；
- 檔名都不符合的遊戲程式執行所有情境。

程式在 `src/core/game/core/game_scenario.cpp`（`Game::startScenario`、`Game::scenarioCheck`）、`toms::readSaveFile`
（`save_slots.h`）、`src/game/src/main_sdl.cpp` 的 `--scenario`，以及 `tests/scenarios/run_scenario.cmake`。


**十年後**（2026-12-28）：場景 `main` 和 `climb` 加上 `"developer": true`，就當作開發者執行；`"tower"` 裡的 `monsterLevel`（這次爬塔的怪物等級）；`"foeHp"`：戰鬥中第一隻怪物的最大生命。`"battleEvents"` 的 `seen`：被回憶怪物看穿的指令。直接到某一層的爬塔也會開始那一層的 `floorEntered` 事件；不要的話寫進 `"eventsDone"`。

**魔塔**（2026-11-28）：預期 `"tower"`：`main`（主畫面開著）、`climb`（正在爬塔）、`end`（結算：`death` 或 `cleared`）、`cleared`（章節 id）、`stamina`（目前體力）。

**過場演出**（2026-12-27）：`"scene": "cinematic"` 加上 `"cinematic": { "event": "<事件 id>" }` 會開始該事件的場景（[48](48_CINEMATIC_STORY.md)）。動作：`cin_skip_now`
（跳到下一個選擇或戰鬥）、`cin_choose:<n>`、`cin_press`，以及戰鬥的 `winFight`／`loseFight`。預期：`"cinematic"`（正在播放的段落 id，沒有時為 `""`）
和 `"eventsFinished"`（事件 id）。結束時在樓層上的測試，`expect` 要寫 `"scene": "stage"`。
