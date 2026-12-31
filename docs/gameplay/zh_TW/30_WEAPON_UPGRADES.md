> 英文原文：[30_WEAPON_UPGRADES.md](../30_WEAPON_UPGRADES.md)

# 30. 鐵匠升級武器、掉落、賣出、章節確認、放棄挑戰（2026-12-02）

擁有者 2026-12-02：

- 「在主畫面選章節時要先跳確認，章節中間隨時可以放棄挑戰回到主 UI」；
- 「第一章解救鐵匠、等級夠還要找鐵匠給錢才能將武器升級」；
- 「指定等級還要特殊物品才能升級」；
- 只有武器經驗不再讓武器升級，也就不再單靠經驗增加連擊點（「延伸指令」）：要先救出鐵匠並付錢。

擁有者的回答（對話中的決定表，2026-12-02）：**Lv 3、5、7、9、10** 需要材料；**怪物依機率掉落物品**，每隻怪物有自己的
清單，有些是某類武器升級用的，有些是只能賣給商店的雜物；**超過下一級所需的經驗會丟掉**，可在檔案中開關；其餘照提案（如下）。

## 1. 規則：經驗讓武器「可升級」，鐵匠讓它升級

- 武器的**等級**按武器各自儲存（`m_mapWeaponLevel`，存檔為 `player.weaponLevel`）；沒有記錄就是 Lv 1。等級決定連擊點、
  數值和特效，和以前一樣（`Game::f_WeaponLevel`）。
- **經驗**仍來自打倒的怪物（`enemies.json` `weaponExp`）。經驗達到下一級所需時，武器變成**可升級**（`cWeaponLevels::f_Ready`）：
  結算畫面顯示「{name} 可以升到 Lv{n}：到鐵匠鋪升級」，裝備選單的「到下一級」也會顯示。
- **超過下一級所需的經驗會丟掉**（`f_GainWeaponExp`；訓練也一樣）。`data/weapon_upgrade.json` 的 `"keepExtraExp": true`
  則保留。
- **鐵匠**把可升級的武器升一級，費用：
  - **金幣**：`goldPerLevel`（30）× 升到的等級（Lv 2：60，Lv 10：300）；
  - **Lv 3、5、7、9、10 另需該類武器的材料**（`needs`）：

    | 等級 | 一般 | 稀有 |
    |---|---|---|
    | 3 | 1 | – |
    | 5 | 2 | – |
    | 7 | 2 | 1 |
    | 9 | 3 | 1 |
    | 10 | – | 2 |

    | 類別 | 武器 | 一般 | 稀有 |
    |---|---|---|---|
    | bow | bow、long_bow | 弓弦 `mat_bowstring` | 鷹羽 `mat_eagle_feather` |
    | blade | sword、qingxiao_blade、memory_blade、twin_daggers、war_hammer、unarmed、default | 鐵礦石 `mat_iron_ore` | 精鋼錠 `mat_steel_ingot` |
    | staff | staff、wand | 魔力碎片 `mat_mana_shard` | 星塵 `mat_star_dust` |

  不屬於任何類別的武器只付金幣。
- **舊存檔**（沒有 `weaponLevel`）保留經驗原本達到的等級（`f_ApplyLoadedRun`）。
- 情境的 `player.weaponLevel` 設定等級（和該級開頭的經驗）；之後的 `weaponExp` 可以再加。

## 1b. 裝備分頁列出每個等級

擁有者 2026-12-02：「在裝備介面列出武器每個等級的需求和每級能做什麼，說明太長就用捲動看更多」。武器的詳細資料列出**每個等級**，
從 Lv 1 到最高（`UiPlayer::m_vDLevels`，在 `game_player_menu.cpp` 填入）：

- **需求：**累計武器經驗（`f_WeaponExpForLevel`）、鐵匠的金幣與該類材料（Lv 1：起始等級）；
- **效果：**連擊點數、數值，以及武器有的話，長弓的瞄準速度、記憶之刃的指令種類；
- 已達到的等級是綠色，目前等級反白。

整個詳細資料（圖示、文字、各行、等級）在按鈕上方捲動（`#d-scroll`，`player.rml` / `player.rcss`）。

## 1c. 武器詳情：「詳情」按鈕

擁有者 2026-12-27：道具選單選武器時要有一個 info 按鈕，點下去顯示武器的詳細資料，例如升級條件、技能和其他資訊。
在**裝備**或**道具**分頁選到武器時，會有一個**詳情**按鈕，點了在選單上跳出視窗：

- **武器本身：**ATK、最高倍率、連擊數、攻擊方式（原地遠程／跳到怪物面前）、玩法；
- **升到下一級的條件：**每一項都寫「有／需要」，夠了是綠色，不夠是紅色：武器經驗、金幣、材料、鐵匠是否已救出；
- **絕招與能力：**和戰鬥「攻擊」清單相同的招式（`cBattleSystem::f_WeaponMoves`），寫出傷害和玩法；還沒開放的寫「武器 Lv3 開放」；
  裝備附帶的能力寫出名稱和說明（`actives.json`）；
- **每個等級**的需求與效果（§1b 的清單）；
- **打中所有怪物的魔法**（每個屬性的第 3、5 級，拿什麼武器都能用）：已學會，或主角幾級學會。

| | 打開 | 捲動 | 關閉 |
|---|---|---|---|
| 觸控、滑鼠 | 詳情 | 拖曳、滾輪 | ×、關閉、點視窗外面 |
| 鍵盤 | F（穿戴中的武器也可按 Enter） | 上／下 | F、Enter、Esc |
| 手把 | X（穿戴中的武器也可按 A） | 十字鍵上／下 | X、A、B |

程式：`cWeaponInfo`（`systems/ui/weapon_info.h`；`weapon_info_test`），由 `cPlayerMenuUi::f_WeaponInfo` 填入 `sUiWeaponInfo`，
畫面是 `player.rml` 的 `#weapon-info`；按鍵在 `keymap.json` `"menu"` 的 `"info"`。情境：`menu_weapon_info`（`"expect": {"weaponInfo": true}`）。

## 2. 鐵匠與升級的地方

- **救援是第一章的，在 F01 和 F02**（擁有者 2026-12-02：「打完第一層會跳出對話，找鑰匙，也許有人需要幫忙，再用鑰匙打開籠子」）：
  1. **F01 的魔王（大熊，格子 11, 4）被打倒：**連結的事件 `ev_c1_smith_news` 播放小托的對話（`dialogue/c1_smith_news.json`）：
     鐵匠被關進鐵籠拖上 F02；一隻頂著水桶的史萊姆搶走了鑰匙，而且卡住了（旗標 `c1.smith_news`）。
  2. **F02 的晃晃爵士**（`c1_sir_wobbles.json`）：水桶卡住了；幫牠拔下來，牠給**鐵籠鑰匙**（`key_cage`，故事物品）和一瓶藥水。
  3. **F02 的鐵籠：**3 × 1 的鐵籠在格子 (5..7, 1)：`K B K`，圖例 `"K": "cage:blacksmith"`、`"B": "npc:blacksmith"`。
     籠子和裡面的鐵匠都不能走上去；碰到任一個就和他說話（`CageObject`，map_objects.cpp）。沒有鑰匙他會說鑰匙在誰那裡；
     有鑰匙則是「（用鑰匙打開籠子）」或「「等一下。」」。
     **2026-12-31 起，打開籠子會播放過場**（`cinematics/ch01/c1_rescue_blacksmith`，文件 48 §9）：鑰匙卡住，骷髏守衛出現，
     戰鬥時鐵匠自己把鐵條扳彎。自動遊玩與重播改用簡短對話 `dialogue/c2_blacksmith_free.json`，結果相同。
  4. **打開：**鑰匙用掉，鐵條升起並淡出（1.2 秒），他道謝後回村：旗標 `home.blacksmith`（`toms::flag::g_pszSmithHome`），
     提示「鐵匠鋪開張：主畫面的「鐵匠」可以升級武器」。
  - 鐵籠以 3D 繪製（`Game::f_DrawWalk3DCages`）：四面鐵條、三條橫桿、南面一個鎖頭，比村民略高。任何樓層都能用
    `"cage:<npc>"` 格子圍住 `"npc:<npc>"` 的村民；救援（`f_RescueNpc`）會打開它。
  - 鐵籠原本在 F08（第二章），之後短暫在 F05；兩處現在都是空地。
- 之後**主畫面**多一個**鐵匠**按鈕（在「村莊」下面），打開鐵匠面板（面板 4）：每把擁有的武器一列（身上那把在最前）：
  「{name} Lv{n} → Lv{m}」加上費用和每種材料「×n（有 m）」，或還差的經驗，或「最高等級」。金色的列現在就付得起；點一列
  就升級，不足時會提示缺什麼。
- 村莊裡鐵匠的對話（`dialogue/blacksmith.json`）有「幫我升級武器。」（`openSmith`），打開同一個面板。
- 救出前按鈕不顯示；該事件會說「先救出鐵匠，才能升級武器」。

## 3. 掉落與賣出

- `enemies.json` 每隻怪物有 `"drops": [{"item", "chance"}]`。勝利時每一項各自擲骰（`m_oDropRng`，固定種子，腳本執行可重現），
  物品放進背包，結算畫面顯示「掉落：…」。
  - 一般怪物：一種雜物（依種類）0.35，一種一般材料 0.12。
  - 魔王（`bossTier`）：該類的一般材料 1.0，稀有材料 0.5。
- **新物品**（`items.json`）：六種材料（type `material`）和四種雜物（type `junk`：獸骨、史萊姆黏液、蝙蝠翼、生鏽銅幣），
  都有 `price` 和 `sell`。這兩種在背包中不能「使用」。
- **商店的第五個分頁「賣出」**列出身上的材料和雜物、數量和價格（`sell`，沒有則為 `price` 的一半）；按鈕賣出一個。

## 4. 章節先確認

選章節（塔上的一層，或章節清單的一列）會先跳出「挑戰「{name}」？」與 是／否，才開始挑戰（`m_strMainConfirm`）。
未開放的章節和以前一樣只會拒絕。
製圖師的小屋重建後，確認框也會問從哪一層開始（文件 27 §3.6）。

## 5. 回到城鎮

挑戰中，選單的系統清單有**回到城鎮**（在「回標題」上面；2026-12-31 之前是「放棄挑戰」）。先確認，然後挑戰在原地結束：
**得到的全部保留**，HP 全滿，結算顯示「結束這次挑戰」，只有**回到城鎮**一個按鈕，按下就進入城鎮（`f_ClimbGiveUp`、
`f_TallyHome`）。沒有城鎮的故事，按鈕仍是「回主畫面」。

## 6. 程式、資料、測試

- 規則：`src/core/game/systems/hero/weapon_upgrade.h`（費用、不足、付款、經驗上限、掉落），測試 `weapon_upgrade_test.cpp`
  （也檢查正式資料：3/5/7/9/10 級、每種材料與掉落都是物品）。
- 資料：`assets/data/weapon_upgrade.json`（`data.weaponUpgrade`）、`items.json`、`enemies.json` `drops`、`text.json`。
- 遊戲：`game_tower.cpp`（鐵匠面板、確認、放棄）、`game_inventory.cpp`（等級、經驗上限）、`game_combat.cpp`（勝利：經驗、
  可升級、掉落）、`game_store.cpp`（賣出分頁）、`save_system.*`、`game_title_glue.cpp`。
- UI：`main.rml`（鐵匠按鈕、確認框、放棄時結算沒有「繼續」）、`battle.rml`（掉落那一行）。
- 情境可依格數送出 UI 事件：`"test": {"acts": "main_smith@5,main_pick:0@10"}`；新的檢查 `weaponReady`、`weaponExp`、
  `gold`、`tower.mainConfirm`、`tower.mainPanel`、`tower.end: "gaveUp"`；`climb.end: "gaveUp"`。
- 測試：`unit.weapon_upgrade_test`、`scenario.smith_upgrade`、`smith_materials`、`smith_no_material`、`smith_locked`、
  `battle_drops`、`store_sell`、`main_chapter_confirm`、`climb_give_up`；修改：`battle_weapon_exp`（可升級，仍是 Lv 1）、
  `battle_weapon_level`（經驗上限）、`main_pick_chapter`（點「是」）。
