> 英文原文：[37_WEAPONS_BUILT_FROM_MATERIALS.md](../37_WEAPONS_BUILT_FROM_MATERIALS.md)

# 37. 商店用材料打造的武器（2026-12-19）

擁有者，2026-12-19：「in store show the weapons cannt buy, while click buy it will show this weapon lack of some
material to build, please defeat the specific monster to get ooxx item to build this weapon, once the monster is down
popup a dialog show now store unlock the ooxx weapon, now please add new monsters and events for unlock purchase
weapon」，以及「the new monster please check DQReference's DQ3 boss monsters, make design from dq3」。之後的回答：
「217 B / 218 B / 219 ... B / 220 C」（§5）。

**狀態：** 已做，Windows 桌面版。Q221 已於 2026-12-20 回答：金幣加上多種道具（§1、§5）。

## 1. 在商店裡

- **武器**分頁一開始就列出六把武器，變暗，下面寫著 **「需要：<材料>」**：鐵劍、橡木法杖、憶刃、長弓、戰爭巨鎚和雙手大劍。獵人弓、魔杖和雙短劍照舊可以直接買（Q217）。這個分頁每列 4 張卡片、自動換行，更多列可以捲動。
- 對鎖住的武器按 **購買** 不會扣錢，而是跳出對話框（`sAnnounce`，按確定關閉）：「打造「鐵劍」需要「被偷走的劍鋼」。打倒出現在第 9 層的「蒙面竊賊貓」就能得到它。」
- **價格（Q221，擁有者，2026-12-20：「make buy weapon need multi items, ex gold and some item form monster」）：**
  金幣、被追捕的怪物給的材料，再加上兩種在之前樓層遇到的一般怪物會掉的道具（`store.json` `"build"` `"needs"`）：

  | 武器 | 材料 | 另外需要 |
  |---|---|---|
  | 鐵劍 | 被偷走的劍鋼 | 鐵礦石 ×3（森林狼，F08）、獸骨 ×2（荊棘野豬，F09） |
  | 橡木法杖 | 日木杖芯 | 魔力碎片 ×3（角甲蟲，F11）、蝙蝠翼 ×2（暗影蝙蝠，F11） |
  | 憶刃 | 回憶水晶 | 魔力碎片 ×3（岩殼蟹，F16）、鐵礦石 ×2（鼴鼠礦工，F16） |
  | 長弓 | 供奉獸之筋 | 弓弦 ×3（寶石史萊姆，F18）、史萊姆黏液 ×3（寶石史萊姆，F18） |
  | 戰爭巨鎚 | 守門者鐵砧石 | 鐵礦石 ×4（墓穴巨鼠，F24）、獸骨 ×3（殭屍，F24） |
  | 雙手大劍 | 巨人鋼錠 | 鐵礦石 ×4（墓穴巨鼠，F27）、獸骨 ×4（怨靈，F31） |

  全部都在背包裡之前，卡片一直是鎖住的；卡片上寫第一個還缺的道具和缺幾種（「需要：鐵礦石 等 2 種」）。按購買會列出每個還缺的
  道具、現有幾個、哪一層的哪隻怪物會掉。買下時付金幣並全部用掉。怪物的解鎖對話框會加一行還要收集什麼。
- 已經擁有的武器（武器試煉選的那把）不會被鎖。

**開發者免費取得（2026-12-30）：** 從 Visual Studio 啟動遊戲時，按下任何不能買的東西（缺材料或金幣不足），會問「除錯：免費取得？」並列出缺少的東西。按「是」就拿到，不扣金幣也不扣材料。一般玩家不會看到。

**取得材料的第二個方法（2026-12-30）：** 六種特殊材料也能從城鎮的任務取得，見 [50](50_TOWN_WORK.md) §4。

## 2. 怪物

每一隻都是我們自己的設計，各自扮演勇者鬥惡龍 III 一個頭目的**角色**（`DQReference/dq3_by_strength.md`：只參考角色和數值的比例，不用名字也不用圖）。DQ3 的頭目 HP 大約是周圍怪物的 4 倍，攻擊和防禦高一點，經驗是好幾倍，金幣多很多。所以每一隻都是那層最強的一般怪物（不是頭目、沒有 `behavior`）乘上 **HP ×4、攻擊 ×1.15、防禦 ×1.1、經驗 ×6、武器經驗 ×3**，金幣為樓層 × 12。`bossTier` 為 "mini"（它的戰鬥音樂），沒有頭目連戰、沒有掉落：它給的就是材料。

大約每 4 層一隻，照試煉武器出現的順序（Q218）：

| 樓層 | 怪物 | DQ3 的角色 | 外觀 | 顏色（Q219） | 大小 | HP / 攻 / 防 | 給的材料 | 打造 |
|---|---|---|---|---|---|---|---|---|
| F09 | 蒙面竊賊貓 | 搶走寶物的蒙面盜賊頭目（Robbin' 'oodlum） | hexwhisker | 綠 | ×0.9 | 240 / 82 / 110 | 被偷走的劍鋼 | 鐵劍 |
| F11 | 沙帷先知 | 金字塔裡漂浮的術士（Kylla） | sphinxie | 沙金 | ×1.0 | 280 / 76 / 103 | 日木杖芯 | 橡木法杖 |
| F16 | 夜之幻影騎士 | 受詛咒城鎮夜裡的幻影（Phantasm） | chronoknight | 紫、半透明 | ×1.1 | 360 / 106 / 144 | 回憶水晶 | 憶刃 |
| F19 | 千牙供奉獸 | 吃供品的多頭巨獸（Orochi） | hoardmaw | 沼澤綠 | ×1.25 | 376 / 110 / 151 | 供奉獸之筋 | 長弓 |
| F24 | 鏽顎守門者 | 守門的石像守衛（Garboyle） | gearjaw | 鏽橘 | ×1.15 | 436 / 123 / 188 | 守門者鐵砧石 | 戰爭巨鎚 |
| F31 | 篡位巨鎚王 | 坐在搶來王座上的巨漢（Boss troll） | cragmaul | 紅 | ×1.3 | 552 / 147 / 201 | 巨人鋼錠 | 雙手大劍 |

每一隻都站在自己樓層的一格：死路或房間的角落，離主角到達的地方很遠，而且不會擋住任何通路。

**外觀（Q219 B）。** 還沒有新圖：每一隻借用一隻怪物的圖，用自己的顏色和大小來分辨。`enemies.json` 的 `"tint"`（[r, g, b] 或 [r, g, b, a]，乘在圖上）和 `"scale3d"`。顏色在戰鬥裡（2D 和 3D：`cFighterView::f_SetTint`）、2D 地圖和 3D 行走地圖上都看得到（3D 地圖上，圖的光暈也跟著上色：`fs_mesh.sc`，只對圖片）。圖本身絕不照抄 DQ3 的怪物。

## 3. 事件

每隻怪物的物件連結 `<Weapon>BuildMonsterDiedEvent`（`events/weapons/`）：觸發為 `"monsterDied"`（和寶箱的頭目一樣：離開戰鬥後才執行），沒有條件，動作 `{"type": "unlockWeapon", "weapon": "<id>"}`。它播放提示音，然後：

- **還沒有那把武器：** 材料放進背包、商店的新消息點亮起，並跳出對話框：**「商店可以打造新武器了！ 得到了「被偷走的劍鋼」！道具商店現在可以打造「鐵劍」了。」**
- **已經有那把武器**（試煉選的那把，Q220 C）：鐵匠把材料換成那個武器系列的稀有升級材料 **×2**（`store.json` `"build"` 的 `"ownedGives"`，取自 `weapon_upgrade.json` 的系列），有自己的對話框：**「鐵匠幫你強化武器 / 你已經有「鐵劍」了。鐵匠把「被偷走的劍鋼」換成了升級用的材料：精鋼錠 x2。」**
- 背包裡已經有材料：什麼都不做。

## 4. 程式、資料、測試

- 規則：`src/core/game/systems/ui/store_build.h`（商店項目的 `"build"`、是否鎖住、獎勵、用掉材料）；它的測試 `unit.store_build_test` 也檢查出貨的資料（每個材料都是保留的道具、怪物存在、`ownedGives` 的道具存在、一個 `unlockWeapon` 事件由那層的那隻怪物連結、至少 6 個）。
- 遊戲：`store.cpp`（`f_StoreLocked`、購買的對話框、`f_UnlockStoreWeapon`）、`screens_ui.cpp`（卡片的狀態）、`story_system.cpp`（動作送出 `sWeaponBuildAsked`，`story_signals.h`）、`game_input.cpp`（回應）。
- 外觀：`fighter_view.h/.cpp`（`f_SetTint`）、`battle_system_rig.cpp`（讀顏色）、`map_builder.cpp`（地圖上的怪物）、`src/engine/shaders/fs_mesh.sc`（圖的光暈跟著上色）。
- 介面：`store.rml`（`data-class-locked`）、`store.rcss`（每列 4 張、鎖住的卡片）。
- 資料全部由 **`python tools/make_weapon_unlocks.py`** 寫出（`--check` 只顯示不寫；已存在的怪物或道具保留它的數值；它只會加，所以要移動怪物得先從舊樓層拿掉）：`enemies.json`、`items.json`（材料：`type` story、`important`：保留、不能賣）、`text.json`（`store.build_*`、材料）、`store.json`（`"build": {"material", "monster", "floor", "ownedGives"}`）、事件檔，以及六個樓層的地圖檔。
- 劇本測試：`store_build_locked`（對鐵劍按購買：對話框、不扣錢）、`store_build_unlock`（打倒竊賊貓：材料和對話框）、`store_build_owned`（同樣，但已經有鐵劍：精鋼錠 ×2）。

## 5. 問題

2026-12-19 已回答：

- **Q217** 哪些武器要用材料打造？**B：** 鐵劍、橡木法杖、憶刃、長弓、戰爭巨鎚和雙手大劍；獵人弓、魔杖和雙短劍照舊可以買。
- **Q218** 牠們的樓層？**B：** F09、F11、F16、F19、F24、F31。
- **Q219** 牠們的外觀？**B：** 借用的圖加上每隻自己的顏色和大小（擁有者問借用的外觀像不像 DQ3 的怪物：不像，而且不可以照抄 DQ3）。
- **Q220** 已經有那把武器時，牠的怪物給什麼？**C：** 那個武器系列的稀有升級材料 ×2，有自己的對話框。

| 問題 | 預設 | 建議 | 回答 |
|---|---|---|---|
- **Q221** 購買時用掉材料？2026-12-20 回答：要金幣**加上多種**怪物的道具：材料和兩種一般掉落物，全部用掉（§1）。
