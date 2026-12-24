# 14. 遊戲是一棵節點樹

> 英文原文：[14_GAME_NODES.md](../14_GAME_NODES.md)

擁有者（2026-12-07）：「game.h 太長……讓每個物件控制自己的東西，例如 battle manager 裡面有 combat system 和畫面上顯示的資源……
主 UI 是一個節點，這個節點要載入所有需要的資源，換節點之後，這個節點要知道丟掉所有資源，或者如果常常切換就保留；走樓層也
應該是一個節點，這個節點有 2D 和 3D 的行為，2D 與 3D 視角共用玩家和怪物……戰鬥系統和 UI 系統都應該有自己的節點，節點可以
是父或兄弟，依遊戲玩法而定。」

這份文件是這次搬移的計畫與記錄。它延伸 [12_CPP_NAMING.md](12_CPP_NAMING.md) §8（功能是自己的物件）：一段玩法是一個
**節點**，擁有自己的系統、狀態與資源。

## 1. 樹

```
game                    cGame：根。玩家、這一輪、存檔、每個節點都會讀的資料表。
  title                 標題畫面
  main                  塔外的主畫面                                             cMainScreenNode（已完成）
  stage                 走一層樓：樓層、主角、它的怪物，由 2D 視角與 3D 視角共用   cStageNode（它的狀態；程式碼仍在 cGame）
    battle              這層樓上的一場戰鬥：combat system、戰鬥者、攻擊節拍、      cBattleNode（它的狀態與圖；程式碼仍在 cGame）
                        戰鬥 UI 與圖
    （選單、對話、商店：疊加層，是 battle 的兄弟）                               （之後）
```

- **父或兄弟：** battle 是 stage 的**子節點**：戰鬥時樓層仍載入在下面，戰鬥結束回到樓層。title、main 與 stage 是
  **兄弟**：切換到其中一個會關掉其他的。疊加層（玩家選單、對話、商店）是 stage 底下 battle 的兄弟：兩者可同時開著。
- **根是 cGame：** 每個節點都需要的東西（玩家數值、這一輪的旗標、音效、文字、道具與怪物資料表）留在那裡，交給節點。
  所有節點都完成後，cGame 只負責建立它們、餵資料、回應它們。

## 2. 節點的一生

`toms::cGameNode`（`src/core/game/nodes/game_node.h`）；`toms::cNodeTree` 打開與關閉它們。

| 步驟 | 發生什麼 |
|---|---|
| 建立 | 一次，跟著遊戲，由父節點建立；不會每層樓或每場戰鬥重建 |
| 進入 | 第一次（或放掉資源之後）：`f_OnLoad` 取得它的資源並持有每一個（`f_Hold`）；然後 `f_OnEnter` |
| 更新 | 每幀 `f_OnUpdate`，然後是每個開著的子節點 |
| 離開 | 開著的子節點先離開；`f_OnLeave`；**Discard** 節點接著放掉資源，**Keep** 節點保留 |
| 卸載 | 依要求（換樓層、記憶體不足），Keep 節點也放掉 |

- **丟掉或保留：** 每個節點自己說明（`eNodeKeep`）。主畫面丟掉（整趟攀塔都不會回來）；stage 與 battle 保留（一層樓上
  戰鬥會來來去去很多次）。
- **資源是持有，不是複製：** 節點持有資源管理器的 `shared_ptr`（[engine 12](../../engine/zh_TW/12_RESOURCE_MANAGER.md)）。
  節點放掉資源時，樹會呼叫遊戲的釋放（`cResourceManager::f_ReleaseUnused`）：沒有任何節點（或其他持有者）保留的，立刻
  釋放。兩個節點共用的資源（主角的圖集，在 stage 與 battle 都用）只要有一方持有就留著。
- **切換、打開、關閉：** `f_Switch(節點)` 只讓從根到該節點的那條線開著（title → main → stage）；`f_Open(節點)` 打開它
  與它的父節點，兄弟不動（疊加層、戰鬥）；`f_Close(節點)` 關掉它與它底下的節點。

## 3. 資料進，事件出

節點不碰 cGame（12 §8）。它顯示與判斷所需的資料用參數傳入，玩家要求的事用事件傳出，由遊戲回應：

```cpp
m_oMain.f_Event(l_strName, l_iArg, f_MainFrame());   // 一個按鈕，加上畫面現在顯示的資料
m_oMain.f_BuildUi(f_MainFrame(), l_oUi.m_oMain);
// 它的動作：StartClimb(章節)、OpenBag、OpenQuests、OpenShop、Village(列)、Upgrade(列)、Notice、Sound
m_oMain.f_SetOnAction([this](const toms::sMainAction& l_oA) { f_OnMainAction(l_oA); });
```

### 3b. 遊戲匯流排上的訊號

系統也可以等訊號，而不是被呼叫（擁有者，2026-12-07：「有些系統只需要等訊號再處理資料，不必把所有需要的目標物件設成
friend class」）。遊戲有自己的匯流排 `cGame::m_oBus`（`toms::cEventBus`，`event_bus.h`），宣告在節點之前，所以比每個
系統的訂閱活得久。它不是 `f_GlobalEventBus()`：編輯器會同時保留多個遊戲，一個遊戲的訊號不可傳到另一個遊戲的系統。遊戲
本身的訊號放在 `src/core/game/core/game_events.h`；系統自己的訊號放在它的標頭檔。

第一個這樣運作的系統是 `toms::cHeroMover`（`systems/floor/hero_mover.h`，由關卡節點擁有）。它依按住的方向鍵和點擊移動
來移動主角：

```cpp
m_oMover.f_Connect(m_oBus);   // 它送出 sHeroStepAsked，並等待 sFloorLeft
m_oOnHeroStep = m_oBus.f_Listen<toms::sHeroStepAsked>([this](const toms::sHeroStepAsked& l_oE) {
    if (l_oE.m_bArrow) f_MoveByArrow(l_oE.m_iDx, l_oE.m_iDy); else f_MovePlayer(l_oE.m_iDx, l_oE.m_iDy);
});
m_oBus.f_Publish(toms::sFloorLeft{l_strFromStage});   // f_LoadStageNow：屬於舊樓層的東西都結束
```

監聽者保留它的 `cSubscription`，監聽者被銷毀時，它會從匯流排移除。移動器完全不認識 cGame。它的單元測試
（`unit.hero_mover_test`）用自己的匯流排來驅動它。

## 4. 已完成（2026-12-07）

| 部分 | 位置 | 搬了什麼 |
|---|---|---|
| 節點與樹 | `nodes/game_node.h/.cpp`、`unit.game_node_test` | 進入／離開／更新、Discard 或 Keep、持有的資源、切換／打開／關閉、開著的路徑 |
| 主畫面 | `nodes/main_screen_node.h/.cpp`、`unit.main_screen_node_test` | 它的面板（故事、章節、村莊、鐵匠）、顯示的故事、「挑戰這一章？」、按鈕、UI；移出 cGame 的：`m_bMainOpen`、`m_iMainPanel`、`m_strMainConfirm`、`m_strMainStory`、`f_MainStory`，以及 `f_MainEvent`／`f_FillMainUi` 的大部分 |
| 戰鬥，第 1 步：狀態與圖 | `nodes/battle_node.h/.cpp`、`nodes/battle_state.h`、`unit.battle_node_test` | 節點擁有 `sCombatState`（以及 `sEnemyInst`，從 game.h 切到 battle_state.h）、combat system、攻擊節拍、特殊招式、格子規則、觸控設定；並持有它的圖：戰鬥的粒子檔（`f_LoadFx`：只要一次，下載後再要一次，`f_RetryFx`）與背景（`f_SetBackdrop`），卸載時放掉 |
| 樓層，第 1 步：狀態 | `nodes/stage_node.h/.cpp`、`unit.stage_node_test` | 節點擁有樓層（`sStage`）、它的地圖物件（`cMapFloor`）、遊蕩與逃跑的怪物、這一輪每層樓的迷霧與走過的格子、3D 視角的設定（`sStage3DView`，原本是 `cGame::sStage3DView`）、小地圖與第一人稱方向鍵 |
| cGame 裡的樹 | `game.h`（`m_oNodes`、`m_oTitleNode`、`m_oMain`、`m_oStage`、`m_oBattle`）、`game_tower.cpp` | 跟著遊戲建立，是 cGame 最前面的成員；`f_OpenMainScreen` 切換到主畫面；title、stage 與 battle 每幀跟著遊戲狀態開關（`f_SyncNodes`） |

攀塔的結算與體力不足框留在攀塔（它們也會顯示在樓層上）。村莊與鐵匠的列由遊戲建立（`f_VillageRows`、`f_SmithRows`）
再交給節點；鐵匠在下次修改時變成自己的物件。

**第 1 步與第 2 步。** 第 1 步（已完成）由節點擁有狀態、系統與圖；cGame 對每一個保留一個沿用舊名的參考
（`sCombatState& m_oCs = m_oBattle.f_State();`），所以 game_combat*.cpp 與 game_walk3d.cpp 裡戰鬥與樓層的函式不用改就能用。
game.h 從 2,250 行變成 1,943 行。第 2 步（§5）把這些函式搬進節點，參考就拿掉。

## 5. 接下來，依序

第 1、2 項已做完它們的第 1 步（§4：狀態）；剩下的是它們的函式。每一步把一個節點的狀態與函式移出 cGame，附上單元測試並跑它的情境，建置成功後才做下一步。

| # | 節點 | 搬進去的 | 目前在 cGame 的大小 |
|---|---|---|---|
| 1 | **battle**（`cBattleNode`） | `sCombatState`、combat system、攻擊節拍、戰鬥者（2D／3D）、戰鬥規則與圖（背景、怪物骨架：持有，戰鬥之間保留）、觸控操作、技能、戰鬥 UI（`f_TouchPlayUi`、`f_BuildUiState` 的戰鬥部分） | game_combat*.cpp、game_skills、game_moment、game_gauntlet：約 3,000 行 |
| 2 | **stage**（`cStageNode`） | 樓層（`m_oSt`、它的地圖物件）、主角位置與怪物，由 2D 視角與 3D 視角共用（`cWalkView2D`、`cWalkView3D`）、迷霧、小地圖、行為、樓層的資源 | game_walk3d、game_scene_draw、game_behaviors、map_objects：約 1,700 行 |
| 3 | **title**（`cTitleNode`） | `cTitleScreen` 與它的銜接 | game_title_glue：約 220 行 |
| 4 | **疊加層** | 玩家選單、商店、對話：各是 stage 底下的節點 | game_player_menu、game_store、game_story：約 2,200 行 |
| 5 | **UI** | 拆開 `f_BuildUiState`（677 行）：每個節點建立自己那部分的 `sUiState` | game_ui |

樓層物件（`cMapObject` 與各種類）目前是 cGame 的 friend，會直接碰 cGame；第 2 步改為取得 stage 節點的資料。

## 6. 問題

| 問題 | 預設 | 我的建議 | 回答 |
|---|---|---|---|
| **搬移的順序（§5）：** 先 battle，再 stage？ | battle、stage、title、疊加層、UI | 先 battle：最大，也是你點名的；stage 第二，連同它的 2D 與 3D 視角 |  |
| **立刻釋放或依預算：** Discard 節點的資源一離開就釋放（現在），或交給快取的預算（64 MB，滿了才釋放）？ | 立刻 | Discard 節點立刻；battle 與 stage 保留自己的，所以戰鬥不會重新載入 |  |

## 7. 目前所有的節點與系統（2026-12-07）

### 7.1 樹

```
game   （cGame：根，src/core/game/core/game.h）
├── title    標題畫面：新遊戲／繼續／設定                    [只有名稱]
├── main     塔外的主畫面                                   [真正的節點：cMainScreenNode]
└── stage    走一層樓，2D 或 3D                              [cStageNode：擁有它的狀態]
    └── battle   這層樓上的一場戰鬥                           [cBattleNode：擁有它的狀態與圖]
```

| 節點 | 用途 | 程式碼位置 | 離開時 |
|---|---|---|---|
| **game**（根） | 每個節點都需要的：玩家、這一輪、存檔、資料表、音效、文字；它建立節點、餵資料、回應它們 | [game.h](../../../src/core/game/core/game.h) | 一直開著 |
| **title** | 第一個畫面 | 在 game.h 命名；程式碼在 `game_title_glue.cpp` | Discard |
| **main** | 主角、金錢、體力、章節之塔、各面板（故事、章節、村莊、鐵匠） | [main_screen_node.h](../../../src/core/game/nodes/main_screen_node.h) | Discard（一趟攀塔很長） |
| **stage** | 一層樓、它的主角與怪物，由 2D 與 3D 視角共用 | [stage_node.h](../../../src/core/game/nodes/stage_node.h)（它的狀態）；函式仍在 `game_walk3d.cpp`、`game_scene_draw.cpp`、`map_objects.cpp` | Keep |
| **battle** | 一場戰鬥；是 stage 的子節點，所以戰鬥時樓層仍載入在下面 | [battle_node.h](../../../src/core/game/nodes/battle_node.h)、[battle_state.h](../../../src/core/game/nodes/battle_state.h)（它的狀態與圖）；函式仍在 `game_combat*.cpp` | Keep（戰鬥常常發生） |

機制：`cGameNode` 與 `cNodeTree`，在 [game_node.h](../../../src/core/game/nodes/game_node.h)。

### 7.2 它們如何一起運作

1. **只建立一次：** 遊戲啟動時 `cGame` 建立整棵樹；節點不會重建。
2. **切換／打開／關閉：** `f_Switch(main)` 關掉它的兄弟（title、stage 與它底下的 battle）再打開 main；`f_Open(battle)`
   打開戰鬥，stage 在下面保持開著；`f_Close` 關掉一個節點與它底下的節點，子節點先關。
3. **資源：** 節點進入時載入並持有它需要的。離開時，Discard 節點放掉，遊戲釋放沒人持有的；Keep 節點留著下次用。兩個
   節點可以共用一個資源（主角的圖在 stage 與 battle）：只要有一方持有就留著。
4. **資料進，事件出：** 遊戲用參數把資料交給節點（`m_oMain.f_Event(按鈕, 參數, f_MainFrame())`）；節點回一個動作（「開始
   攀 ch1」、「打開商店」、「播這個音效」）；遊戲去做（載入樓層、播音效）。節點不碰 cGame。

### 7.3 系統（`src/core/game/systems/` 共 42 個），依將來所屬的節點

在磁碟上依類別分資料夾：`battle/`、`plays/`、`hero/`、`floor/`、`story/`、`tower/`、`ui/`（[project 12](12_CPP_NAMING.md) §8）。

目前每個系統仍由 cGame 擁有。每個節點完成時（§5），它的系統就搬進去。

**自己的物件（2026-12-07）：** 只建立一次，資料進、事件出，各有單元測試。

| 系統 | 檔案 | 做什麼 |
|---|---|---|
| `cAttackMoment` | attack_moment.h | 怪物攻擊的節拍：鏡頭拉近、防禦或閃避、命中 |
| `cMiniMap` | mini_map.h | 3D 樓層的小地圖 |
| `cFpPad` | fp_pad.h | 第一人稱的畫面箭頭 |
| `cGameplayDebug` | gameplay_debug.h | 系統 > Debug：gameplay 的設定視窗 |
| `cItemBook` | item_book.h | 道具：種類、價格、數值、名稱 |
| `cPlayerStats` | player_stats.h | 屬性、升級、狀態頁的點數 |
| `cWeaponLevels` | weapon_levels.h | 每把武器的等級與經驗 |
| `cOwnedGear` | owned_gear.h | 擁有與穿戴的裝備 |
| `cPerfWindow` | `src/core/engine/perf_window.h` | F4 效能視窗（引擎的物件，不算在 42 個裡） |

**battle：** 戰鬥的規則與操作

| 系統 | 檔案 | 做什麼 |
|---|---|---|
| combat system | combat_system.h | 每隻怪物何時可以攻擊；攻擊的停頓 |
| 戰鬥規則 | battle_rules.h | 外觀、招式、節奏、破防（battle.json） |
| 戰鬥隊伍 | battle_party.h | 1 到 3 隻怪物、目標、戰鬥記錄 |
| 戰鬥格子 | battle_cells.h | 主角的格子；閃避必殺技 |
| 連擊操作 | combo_play.h | 以點為主的連擊操作 |
| 觸控操作 | touch_play.h | 每種武器自己的操作（弓、斬、圓） |
| 提示、手勢 | cue_track.h、gesture.h | 組成操作的積木：提示、畫的形狀 |
| 特殊招式 | special_moves.h | 必殺技與特殊防禦，以資料表示 |
| 圓的符號 | circle_symbols.h | 法杖的圓排成符號 |
| 操作種類、武器操作 | play_type.h、weapon_play.h | 操作的種類；每把武器的操作設定 |
| 技能、裝備主動技 | skill_system.h、equipment_actives.h | 技能樹；裝備的主動技能 |
| 小遊戲 | mini_game.h | 給獎勵的短時機遊戲 |

**stage：** 樓層

| 系統 | 檔案 | 做什麼 |
|---|---|---|
| 樓層表 | floor_table.h | 70 層依序排列 |
| 樓梯 | stair_links.h | 樓層的樓梯，有些被事件鎖住 |
| 佔格 | footprint.h | 佔 2 或 4 格的怪物 |
| 遊蕩、逃跑 | roamer.h、run_away.h | 怪物在樓層上的行為（追、逃） |
| 對話、劇情動作 | talk_system.h、story_actions.h | NPC 的對話與它觸發的事 |

**main：** 塔外

| 系統 | 檔案 | 做什麼 |
|---|---|---|
| 攀塔 | tower_run.h | 攀塔、章節、體力、分數與評等 |
| 武器升級 | weapon_upgrade.h | 鐵匠的升級、怪物的掉落 |
| 村莊 | hub_system.h | 村莊的地點 |
| 鍛造 | forge_system.h | 鍛造配方 |

**game（根）：** 整輪遊戲

| 系統 | 檔案 | 做什麼 |
|---|---|---|
| 這一輪、劇情 | run_state.h、story_controller.h | 這一輪的旗標、劇情進度與選擇 |
| 任務 | mission_system.h | 支線、每日、一次性任務 |
| 卡片 | card_collection.h | 怪物卡片 |
| 結局、輪迴 | ending_system.h、cycle_system.h | 結局；新遊戲+ |
| 裝備 | equipment_system.h | 裝備的定義與它對數值的加成 |
| 玩家選單規則 | player_menu_rules.h | 玩家選單的小規則 |

### 7.4 完成與未完成

- **完成：** 節點機制、主畫面節點、上面 8 個物件（以及 F4 視窗）。
- **完成，戰鬥與樓層的第 1 步（§4）：** `cBattleNode` 擁有戰鬥的狀態與系統（combat system、攻擊節拍、特殊招式、格子規則、
  觸控設定），並在戰鬥之間持有粒子檔與背景；`cStageNode` 擁有樓層、它的物件與怪物、這一輪的迷霧與走過的格子、3D 視角的
  設定、小地圖與第一人稱方向鍵。cGame 透過沿用舊名的參考使用它們。
- **未完成：**
  - 第 2 步：戰鬥的函式（game_combat*.cpp、game_skills、game_moment、game_gauntlet：約 3,000 行）搬進 `cBattleNode`，
    走路的函式（game_walk3d、game_scene_draw、game_behaviors、map_objects：約 1,700 行）搬進 `cStageNode`，一層樓上有 2D
    與 3D 兩個視角；怪物骨架由戰鬥節點持有；
  - title 節點（`cTitleNode`，仍只有名稱）；
  - 疊加層（選單、商店、對話）成為 stage 底下的節點；
  - 拆開 `f_BuildUiState`，每個節點建立自己那部分（§5；順序在 doc 13 §1b）。
## 8. cGame 的狀態，分組（2026-12-07）

擁有者（2026-12-07）：「game.h is just too huge ... make same thing bind together」。在函式搬進節點（§5）之前，cGame
中屬於同一區塊的零散成員，先各自收進一個 struct，每個一個標頭檔，放在
[src/core/game/core/state/](../../../src/core/game/core/state/)。cGame 各擁有一個；程式用群組的名稱取用它們
（`m_oShop.m_bStoreOpen`、`m_oData.m_mapEnemyTpl`、`m_oWalk.m_bFirstPerson`）。game.h 從 1,928 行減為約 1,580 行。

| 成員 | Struct（標頭檔） | 內容 |
|---|---|---|
| `m_oData` | `sGameContent`（game_content.h） | 只讀一次的內容表：怪物、裝備、技能、鍛造、村莊、主動技、結局、輪迴、任務、行為、佔格、NPC、事件、樓梯鎖、塔的規則與章節、stage3d / keymap / debug / character_fit |
| `m_oTuning` | `sBattleTuning`（battle_tuning.h） | data/battle.json 的調整與規則、looks、moves、武器玩法、法陣符號、武器試煉 |
| `m_oBView` | `sBattleViewState`（battle_view_state.h） | 戰鬥畫面：3D 舞台的視角、戰鬥者的框、主角與怪物的骨架、背景、戰鬥粒子 |
| `m_oWalk` | `sWalkState`（walk_state.h） | 走路：按住的方向鍵、點擊移動、3D 樓層的視角、迷霧的緩動、手繪主角、第一人稱、地圖上的動畫 |
| `m_oTravel` | `sTravelState`（travel_state.h） | 樓層之間：故事文字、章節卡、關卡選擇、樓梯確認、通知 |
| `m_oTower` | `sTowerState`（tower_state.h） | 爬塔：體力、這次爬塔、結算、掉落 |
| `m_oDlg` | `sDialogueState`（dialogue_state.h） | 開著的對話（以及 `sDialogueChoice`） |
| `m_oShop` | `sShopState`（shop_state.h） | 商店（以及 `sStoreItemDef`） |
| `m_oMenuState` | `sMenuState`（menu_state.h） | 玩家選單的分頁、存檔 / 讀檔、系統分頁的頁面與對話框、新消息點、全螢幕 |
| `m_oSave` | `sSaveState`（save_state.h） | 使用中的存檔格、遊玩時間、自動存檔 |
| `m_oScenario` | `sScenarioState`（scenario_state.h） | 測試情境：它的預期與覆寫 |
| `m_oPreviews` | `sPreviewState`（preview_state.h） | 開發用預覽（--anim、--fx、--mesh-test） |
| `m_oSprites` | `sSpriteSheet`（sprite_sheet.h） | 圖層、預先打包的圖集、美術風格 |

- **新的成員放進它的群組**，不要零散放進 cGame。新的區塊在這裡新增一個 struct。
- 這些群組用到的型別在 cGame 內保留舊名（`using sFoeRig = toms::sFoeRig;`、`cGame::eMenuTab`）。
- 這些只是狀態。第 2 步（§5）搬移函式：屆時 `m_oBView` 進 `cBattleNode`，`m_oWalk` 進 `cStageNode`。

## 9. 把 game.h 拆成物件（2026-12-07 規劃，2026-12-08 完成：§9.1）

擁有者，2026-12-07：「game.h 還是太大……UI、戰鬥、走路、事件和系統的東西不該全放在 game.h」。這是這項工作；它**尚未完成**，
擁有者下次繼續。

**現況：** game.h 有 1,584 行，約 645 個函式宣告。它的狀態已分組（§8），移動器已是遊戲匯流排上的獨立物件（§3b），節點也已
存在（§4）。剩下的是函式：24 個 .cpp 檔中約 520 個 `cGame::f_...`（約 13,000 行）。

**目標：** game.h 只保留建立物件、餵資料給它們、回應它們訊號的部分：節點、匯流排、宿主的進入點（`f_Update`、`f_Draw`、
`f_HandleKey`、`f_UiEvent`……），以及各狀態群組（直到它們搬進各自的物件）。下面每個區塊都是獨立物件（12 §8）：只建立一次、
資料傳入、訊號從 `m_oBus` 傳出（`game_events.h`），並有單元測試。

| 區塊 | 會變成的物件 | 從 cGame 搬出（.cpp 檔） | 目前大小 |
|---|---|---|---|
| **戰鬥** | `cBattleNode` 擁有整場戰鬥：`cBattleFx`（綁定怪物的特效與音效）、`cFoeRigs`（怪物的骨架）、`cBattle3D`（舞台、鏡頭與閃光）、`cHeroAttack`（玩法、技能與絕招）、`cGauntlet`（頭目的護衛依序出場） | game_combat.cpp、_foes、_hero、_fx、_rig、_3d、game_skills、game_moment、game_gauntlet；狀態 `m_oBView`、`m_oTuning` | 約 3,600 行、約 160 個函式 |
| **走路** | `cStageNode` 擁有樓層：`cHeroMover`（已完成）、`cWalkView2D` 與 `cWalkView3D`（畫樓層）、`cFog`、`cFloorBehaviors`（遊蕩者、逃跑者）；樓層物件改拿關卡的資料並送出訊號，不再是 cGame 的 friend | game_input、game_walk3d、game_scene_draw、game_behaviors、map_objects.cpp；狀態 `m_oWalk`、`m_oTravel` | 約 2,700 行、約 100 個函式 |
| **UI** | 每個節點建立自己那部分的 `sUiState`；`cPlayerMenu`、`cStore`、`cDialogueBox` 成為關卡下的疊加節點；`cTitleNode`；`cDevWindows`（ImGui 視窗） | game_ui（`f_BuildUiState`，677 行）、game_player_menu、game_store、game_title_glue；狀態 `m_oMenuState`、`m_oShop`、`m_oDlg`、`m_oPreviews` | 約 3,100 行、約 70 個函式 |
| **事件與劇情** | `cStoryEvents`（樓層的事件、旗標、任務、結局）、`cInventory`（道具、卡片、獎勵）、`cTowerClimbs`（爬塔、體力、主畫面的資料）；它們等待樓層的訊號（`sFloorLeft`、打倒怪物、拿到道具） | game_story、game_inventory、game_tower；狀態 `m_oData`（事件）、`m_oTower` | 約 1,600 行、約 105 個函式 |
| **系統** | `cGameAssets`（載入資料與美術）、`cSaveSystem`（存檔與讀檔）、`cDownloads`（網頁版的隨需下載）、`cScenarioRunner`（測試情境） | game_assets、game_downloads、game_scenario、game.cpp 中的存檔部分；狀態 `m_oSave`、`m_oScenario`、`m_oSprites` | 約 1,700 行、約 50 個函式 |

**每個區塊的搬法（每次相同的步驟）：**

1. 在 `game_events.h` 給這個區塊它的訊號（它告訴遊戲什麼、它等待什麼）。
2. 在它的資料夾（`systems/<區塊>/` 或 `nodes/`）建立物件，把該區塊的狀態群組當成它的成員。
3. 把函式搬進去，名稱去掉 `cGame::`；它們從別的區塊讀的東西用資料傳入或透過訊號取得，絕不經過 `cGame`。
4. cGame 只留下建立物件的那一行，以及回應它訊號的處理函式。
5. 物件的單元測試與 `tools/test_select.py` 的規則；建置；執行該區塊的情境。

**順序：** 先走路（移動器已經開頭，而樓層物件對 cGame 的 176 處使用是最大的 friend 問題），再來戰鬥、事件與劇情、UI、系統。
順序與 friend 的問題列在 [13](13_OPEN_DECISIONS.md) §1b 待決定。

**繼續搬之前：** 狀態分組（§8）與移動器（§3b）之後情境都還沒執行，因為它們被關閉了。先跑一次走路、戰鬥、選單與商店的情境，
讓之後每一步都能與一個確定玩起來相同的遊戲比較。

### 9.1 已完成（2026-12-08）

擁有者，2026-12-08：「請實作你為 game.h 做的計畫，讓它有系統，不要全部放在一個檔案」。cGame 的函式搬進十個系統。每個都是
`src/core/game/systems/<區塊>/` 中的獨立類別，隨遊戲建立一次（cGame 最後的成員），建立時交給它資料：`toms::cX::sData` 列出它
所用狀態的參考（§8 的狀態群組、玩家、本局、節點的狀態、它下層的系統）。函式內容保留原本的成員名稱，所以讀起來和以前一樣。
沒有系統 include game.h 或認識 cGame：它們只 include 自己用到的型別的標頭檔
（2026-12-16 起；之前由一個 `core/game_types.h` 帶來全部；[15_FILE_SIZE_AND_HEADERS.md](15_FILE_SIZE_AND_HEADERS.md)）。

| 層 | 系統 | 檔案 | 做什麼 |
|---|---|---|---|
| 1 | `cGameArt` | art/game_art.* | 精靈圖層與四邊形、各種類的外觀與精靈、配合精靈的片段、戰鬥者的視圖、依鍵值取得檔案路徑 |
| 1 | `cHeroProgress` | hero/hero_progress.* | 經驗與等級、武器經驗、含裝備的屬性、實際 HP / ATK / DEF、攻擊條的數值、擁有與穿戴的裝備 |
| 1 | `cOverlays` | ui/overlays.h | 世界上方開著什麼（`f_ModalActive`、`f_EndingActive`、`f_MainOpen`……） |
| 1 | `cFileGate` | ui/file_gate.* | 網頁版的下載：樓層與戰鬥的檔案閘門、下載框、下載格式、debug.json 開關 |
| 2 | `cFloorRules` | floor/floor_rules*.cpp | 踏上一格、門、樓梯與其鎖、閘門、遊蕩者、怪物行為、由資料建立怪物 |
| 3 | `cBattleSystem` | battle/battle_system*.cpp | 整場戰鬥：開始、時鐘、條、主角的玩法與技能、怪物的招式、攻擊節拍、頭目連戰、骨架、特效、3D 舞台 |
| 4 | `cWalkView3D` | floor/walk_view3d*.cpp | 3D 樓層：給宿主的舞台、鏡頭、站在其中的物件、樓梯標示、迷霧、第一人稱、小地圖的框 |
| 5 | `cStorySystem` | story/story_system*.cpp | 事件與連鎖、對話、NPC、任務、每日任務、結局、轉生、使用與獲得道具、小遊戲、爬塔與體力 |
| 6 | `cGameUi` | ui/game_ui_system*.cpp | 所有 RmlUi 畫面：`f_BuildUiState`、`f_UiEvent`、玩家選單、商店、關卡選擇、標題的頁面、主畫面的列 |
| - | `cPreviews` | art/previews.* | `--anim`、`--fx`、`--mesh-test`、styling spike |

系統可以持有下層的系統（戰鬥拿到樓層規則、成長與美術）。它需要上層或 cGame 做的事，是 **`cGame::m_oBus` 上的訊號**：它發出，
cGame 回應。共用的訊號在 `core/game_events.h`（`sProgressChanged`、`sNotify`、`sSaveAsked`、`sFlushSaveAsked`、`sTitleAsked`、
`sStagePathAsked`、`sFloorLeft`）；系統自己的在它的標頭檔（floor_rules.h：`sFightAsked`、`sGauntletAsked`、`sStairsAsked`、
`sLinkedEventsAsked`、`sDialogueAsked`……；battle_system.h：`sFilesNeeded`、`sClimbFightOver`、`sEndingAsked`、`sFloorAsked`……；
story_system.h：`sStoreAsked`、`sMainScreenAsked`……；game_ui_system.h：`sArtStyleAsked`、`sStairsAnswered`）。需要回答的訊號帶著
放回答的指標（`sFightPayAsked{&l_bPaid}`、`sStagePathAsked{id, &l_strPath}`）。cGame 的回應隨遊戲建立（game_input.cpp 的
`f_AnswerGame`、`f_AnswerFloor`、`f_AnswerBattle`、`f_AnswerStory`），所以從第一幀就聽得到。

大的系統保持一個類別，程式碼依原本的區塊分成多個檔案（battle_system.cpp、_foes、_hero、_fx、_rig、_3d、_skills、_moment、
_gauntlet；game_ui_system.cpp、_menu、_store、_title、_tower；……）。

**cGame 保留的：** 宿主的進入點（`f_Update`、`f_Draw`、`f_HandleTouch`、宿主與編輯器呼叫的轉接函式：`f_BuildUiState`、
`f_Battle3DCamera`……）、載入（game_assets.cpp）、測試情境與競技場（game_scenario.cpp）、每幀與樓梯的轉換（game.cpp）、節點樹與
主畫面的開啟、訊號的回應、除錯覆蓋層。game.h：上次 commit 時 1,584 行，現在 822 行；cGame 的 .cpp 程式碼從約 13,000 行減為
2,369 行（48 個函式）。

**現在怎麼加程式碼：**
- 某區塊的新程式碼放進它的系統（它的標頭檔與該區塊的 .cpp），絕不放進 cGame。
- 需要系統沒有的狀態：在它的 `sData` 加一個參考（以及 game.h 中建立它的那一行）。
- 需要上層系統或 cGame 做的事：加一個訊號（放在系統的標頭檔，多個系統都會發的就放 game_events.h），並在 cGame 的
  `f_Answer...` 加上回應。
- 新的區塊：用同樣方式建立新的系統（它所在的層決定它能持有什麼）。

### 9.2 還沒做的

- **樓層物件仍是 cGame 的 friend**（`cMapObject` 與它的種類會碰 cGame；[13](13_OPEN_DECISIONS.md) §1b）。
- **戰鬥與 UI 各是一個類別**（分散在多個檔案）：它們的部分（`cBattleFx`、`cFoeRigs`、`cBattle3D`、`cHeroAttack`、`cGauntlet`；
  選單、商店、標題）可以在其中變成各自的物件。
- **系統拿到的是共用狀態的參考**，不是自己的一份：兩個系統仍可改同一個狀態（戰鬥與劇情都會寫玩家）。讓每個狀態只屬於一個
  系統是下一步。
- **只有 `cOverlays` 有單元測試**（`unit.overlays_test`）：其他系統都需要遊戲大部分的狀態才能建立。它們由情境測試。
- **載入、存檔與情境執行器仍在 cGame**（計畫中的 `cGameAssets`、`cSaveSystem`、`cScenarioRunner`）。

測試：Release 與 Debug 建置成功；changed-only 415 中選 2，全部通過（其一為 `unit.overlays_test`；其餘 267 個選中的測試在 `tests/test_switches.json` 中關閉）。walk、battle、menu、store、stage、stairs 情境（120 個，手動執行）搬移前後結果相同：77 通過，失敗的 43 個名稱完全相同（40 個 battle、`stage_from_save`、`stairs_multi_arrow`、`stairs_multi_open`；上一個 commit 時就已失敗）。`check_names.py` 0、`rename_types.py` 0。

## 2026-12-24 的決定

來自決定規劃（[project 16](16_DECISION_PLAN.md)）。

| 問題 | 答案 | 決定者 |
|---|---|---|
| **節點的順序：** 先搬 battle，再 stage（連同它的 2D 與 3D 視角），然後 title、疊加層、UI？ | 戰鬥、樓層、標題、疊加層、UI。戰鬥、樓層和主畫面已有節點；下一個是標題 | Claude |
| **離開的節點的資源：** Discard 節點一離開就釋放（現在），或交給快取的預算（64 MB）？ | 立刻釋放；戰鬥和樓層的保留，戰鬥就不用重新載入 | Claude |
| **樓層物件是 cGame 的 friend：** `cMapObject` 與它的種類碰 cGame 176 次。改成在 `m_oBus` 上送訊號（接戰怪物、拿到道具、踏上樓梯），並改拿關卡的資料？ | 要，一次一種：物品和樓梯、門、人物、怪物；每次做完跑走路的測試 | Claude |
