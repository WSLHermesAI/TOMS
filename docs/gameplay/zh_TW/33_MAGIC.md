> 英文原文：[33_MAGIC.md](../33_MAGIC.md)

# 33 — 魔法：四種屬性、五個等級，主角和怪物都會用

2026-12-12 依負責人要求完成（"according DQ reference please add magic ... 4 types of magic thunder/light/dark/poison and each
types of magic has 5 levels ... magic attack effect from player attack monster and monster attack player"）。玩法像老式主機 RPG，
但名稱和外觀都是我們自己的：

- 依**主角等級學會**咒文，
- 用新的 **MP 條**付費，
- **每隻怪物**對各屬性有抗性或弱點，
- **INT 高**的怪物對每個咒文都能擋掉一部分。

動工前負責人的回答：

| 問題 | 回答 |
|---|---|
| 怎麼施法？ | 魔法指令（[41](41_BATTLE_COMMANDS.md)；2026-12-24 之前是魔法按鈕）。選屬性，再選等級，然後**畫出它的符號**。每個咒文都顯示 MP 消耗。MP 不夠的不能選。 |
| 怎麼學會？ | 依主角等級。 |
| 用什麼付費？ | 新的主角 MP 條。 |
| 屬性？ | 每隻怪物對每種屬性有抗性。有些 INT 高的不怕魔法，有些弱某一種屬性。 |

## 1. 咒文

名稱全部是本專案原創。每種屬性有自己的符號，畫出來就施法。

| 屬性 | 符號 | Lv 1 | Lv 2 | Lv 3（全體） | Lv 4 | Lv 5（全體） |
|---|---|---|---|---|---|---|
| 雷 | 閃電 | 雷針 | 雷槍 | 鎖雷 | 天雷鎚 | 萬雷審判 |
| 光 | 菱形 | 微光彈 | 光矢 | 光環爆 | 日輪槍 | 曙光降臨 |
| 暗 | 新月 | 暗影彈 | 夜牙 | 虛空裂隙 | 深淵之口 | 日蝕 |
| 毒 | 蛇形 S | 毒針 | 毒霧 | 腐花綻放 | 瘟蛇 | 瘴氣之海 |

學會各咒文的主角等級：

| 屬性 | Lv 1 | Lv 2 | Lv 3 | Lv 4 | Lv 5 |
|---|---|---|---|---|---|
| 雷 | 2 | 8 | 14 | 22 | 32 |
| 毒 | 3 | 9 | 16 | 24 | 34 |
| 光 | 4 | 11 | 18 | 27 | 38 |
| 暗 | 5 | 12 | 20 | 30 | 40 |

升級學會咒文時，遊戲會提示（「學會了雷針！」）。

各屬性依咒文等級共用同一組數字，再乘上屬性的倍率（見下）：

| | Lv 1 | Lv 2 | Lv 3 | Lv 4 | Lv 5 |
|---|---|---|---|---|---|
| 主角 MP 消耗 | 4 | 8 | 14 | 22 | 36 |
| 主角威力 | 12–18 | 28–38 | 40–55 | 90–120 | 130–170 |
| 擊數 | 1 | 2 | 3 | 4 | 6 |
| 怪物威力 | 8–12 | 16–22 | 24–32 | 40–52 | 60–76 |
| 怪物 MP 消耗 | 8 | 14 | 22 | 32 | 45 |

各屬性的威力倍率與特性：

- **雷**（×1）：普通。
- **光**（×0.85）：較弱，但不死系弱光。
- **暗**（×1.05）：很多怪物抗暗。
- **毒**（×0.7）：較低，但會持續中毒（§5）。

雷和光從天而降打在目標上；暗和毒從施法者飛出。

## 2. MP

- **最大 MP** = 10 + 每升一級 3，再加 INT 的 `maxmp` 效果（`data/stats.json`，INT 超過基礎值每點 +1）。INT 的 `magicPower`（每點 +2 %）提高主角的咒文傷害。
- **存檔：** 只存剩下的 MP（`"mp"`；−1 表示全滿，所以舊存檔一開始是滿的）。
- **回復：**
  - 升級時回滿，
  - 走路每 10 步回 1 MP，**只有裝備法杖或魔杖時**才會回（`magic.json` `hero.walkRegen` 的 `"weapons"`）。
  - **魔力藥水**（`potion_mp`）回復 30 MP。道具商店有賣（5 金幣，和其他藥水一樣每買一次加倍），會施法的怪物也可能掉落（15 %）。
  - **魔力泉**（`mana_spring`）是在關卡編輯器擺放的地板格（道具群組）。不會用掉：每踩上去一次，MP 就回滿。它的道具種類是
    `"spring"`，所以任何泉水每踩一次都會給它的 `"stats"`。
  - 事件或村民的 `"restoreMp"` 動作會把 MP 補滿，收 `"cost"` 金幣（和 `"heal"` 一樣）。
- **畫面上：** 主角 HP 下方一條細藍條，旁邊寫「MP 119/127」。學會第一個咒文後才出現。

## 3. 施法：魔法書與符號

1. **魔法**按鈕（在必殺技按鈕上方）打開魔法書。主角不能行動時它是灰色的，理由和必殺技按鈕一樣（自己攻擊中、被怪物攻擊或節拍、等待中）。**魔法書打開時戰鬥暫停。**
2. **第一頁：** 四種屬性，各自顯示學會幾個（「2/5」）。一個都沒學會的屬性是灰色，並顯示第一個咒文的學會等級。
3. **第二頁：** 該屬性的五個咒文，各自顯示 MP（「MP 8」）。
   - 還沒學會的是灰色，顯示學會等級。
   - MP 不夠的是灰色，寫「MP 不足」，不能選。
   - 「返回」回上一頁，或關閉魔法書。
4. **選了咒文**就扣 MP，當作特殊技能播放（`special_moves.json` 格式，產生在 `magic.json` 的 `"shows"`）：
   1. 先用粒子示範符號，然後在畫面中央**約 4 秒內畫出**。至少要碰到一半的角，否則**失敗**：MP 照扣，顯示落空字樣，之後什麼都不發生。
   2. **登場（1.7 秒）：** 特殊攻擊的共用流程。戰鬥暫停，鏡頭低角度靠近主角，橫幅顯示「魔法詠唱！」和咒文名稱，接著是施法特效和音效。
   3. **攻擊：** 咒文的每一擊都是一發飛行物加命中特效。只畫出一部分符號，就只打出那個比例的傷害。

符號在 `gesture.cpp`：

- `bolt`：四個角，不封閉。
- `diamond`：封閉。
- `moon`：新月，封閉。
- `snake`：S 形，不封閉。

## 4. 傷害、抗性、INT

**主角的咒文：** 在威力範圍內擲骰，加上 INT 的 `magicPower` %，乘以畫出的比例，再平分到每一擊。不看 ATK、武器或怪物的 DEF。

**每個目標**受到的傷害再乘上它對該屬性的抗性（`enemies.json` `"magic"` `"resist"`，沒寫就是 1）× (1 − INT 抵擋)。

- **INT 抵擋：** INT 超過 10 的部分每點減 1 %，最多 60 %（`magic.json` `"intGuard"`）。
- **INT 低的怕魔法**（負責人，2027-01-01）：低於 10 的部分每點多受 5 %（`"lowPer"`），所以 INT 0 是 ×1.5。沒寫 `"int"` 的怪物是一般值（10）。這些是皮厚的怪物，武器難打、咒文好打（`tools/make_magic.py` `LOW_INT`）：thorn_boar、cave_troll、lava_golem、ore_golem、ice_golem、mammoth、minotaur、armored_ogre（0）；stone_lizard、salamander、cinder_beetle、yeti（3）；horn_beetle、rock_crab、fire_drake、chimera（4）；mole_miner、skeleton、mummy（5）。×1.2 以上的，主角選指令時會標「怕魔法」。
- **抗性為 0：** 顯示「無效」。
- **總倍率 ≥ 1.2：** 顯示「弱點！」。
- **總倍率 ≤ 0.6：** 顯示「抵抗」。
- **金屬怪物：** 原本的傷害上限照樣有效。
- **第 3、5 級**打所有還站著的怪物。被打倒的怪物立刻倒下，最後一隻倒下就獲勝。

怪物的主題（`tools/make_magic.py` 寫進 74 隻怪物的 `"magic"` 行）：

| 類別 | 抗性 | 例子 |
|---|---|---|
| 不死系 | 光 ×1.5、暗 ×0.25、毒 0 | skeleton、lich、banshee、grimoox |
| 惡魔 | 暗 ×0.5、光 ×1.25 | demon、dark_mage、demon_general、Vorkath（暗 ×0.25） |
| 岩石與金屬 | 毒 0、雷 ×1.25（gearjaw、ice_golem ×1.5） | golem、ore_golem、cragtortle |
| 冰與水 | 雷 ×1.5 | frost_wolf、yeti、glacibear |
| 植物與菇類 | 毒 ×0.25–0.5 | toadstool、vine_snake、fungolem |
| 史萊姆 | 毒 ×0.5 | slime、gem_slime |
| 神聖 | 光 ×0.25、暗 ×1.25 | sanctum_warden、sphinxie |
| 施法者（高 INT） | INT 25–60 | lich 40、dark_mage 45、hexwhisker 40、Vorkath 50/60 |

## 5. 中毒

毒系咒文打中並造成傷害後，會讓目標中毒：

| 咒文等級 | 每次（最大 HP 的 %） | 次數 |
|---|---|---|
| 1 | 4 % | 4 |
| 2 | 5 % | 5 |
| 3 | 5 % | 6 |
| 4 | 6 % | 7 |
| 5 | 7 % | 8 |

- **節奏：** 每秒一次，按戰鬥自己的時間計算（會跟著暫停）。
- **減輕：** 頭目 ×0.4，主角 ×0.5。
- **不疊加：** 中毒期間再中一次毒不會加上去。
- **誰都可能被毒倒：** 一次毒傷比剩下的 HP 多，目標就倒下。主角倒下就是輸掉戰鬥，和被打倒一樣（每場一次的聖所回音仍會留 1 HP）。
- 中毒時顯示「中毒」，每次扣血用綠字顯示。

## 6. 怪物的咒文

- 怪物的 `"magic"` `"spells"`（`[{"id": "magic_dark_2", "chance": 25}]`）會加入它的招式表。`chance` 是該咒文佔所有選招的百分比，其他招式分剩下的部分。
- 每個咒文都是 `moves.json` 形式的 `spell` 招式，產生在 `magic.json` 的 `"foeMoves"`：
  - 蓄力時間隨等級變長，
  - 消耗怪物的 MP，
  - 連擊可以打斷，
  - 防禦只能減半，
  - 意圖顯示咒文名稱。
- 傷害用咒文的怪物威力，不看它的 ATK。毒系咒文會讓主角中毒。
- 它的效果屬於該怪物（2026-11-13 規則）：施法特效和音效透過 `f_PlayBattleFx(name, foe)` 和 `f_PlayFoeSound` 播放。飛行物從天上落到主角身上（雷、光），或從怪物飛出（暗、毒）。第 3 級以上會在主角周圍多落幾發小的。

## 7. 特效與音效

- **特效：** `tools/make_magic_fx.py` 在 `assets/media/fx/battle.particle` 寫入 116 個特效，用 fx 圖集現有的圖（不需要新美術）。每種屬性、每個等級各有：
  - `magic_<el>_cast_<lv>`：施法者周圍的光環和上升的屬性粒子，
  - `magic_<el>_bolt_<lv>`：飛行物（`_small`：額外的小發），
  - `magic_<el>_hit_<lv>`：命中（`_small`：額外的小發），
  - `magic_<el>_trail`、`_corner`、`_step`：示範和畫符號，
  - `magic_<el>_finale`：第 5 級的最後一擊。

  各屬性的樣子：
  - **雷：** 鋸齒狀的黃白火花和光柱。
  - **光：** 筆直的光束、星星和光芒。
  - **暗：** 暗影彗星，光環向內收，然後冒煙。
  - **毒：** 滴落的綠色毒球，然後是飛濺、毒雲和氣泡。
- **音效：** `tools/make_magic_sfx.py` 合成八個音效 `sfx.magic_<el>_cast` 和 `sfx.magic_<el>_hit`（OGG，登記在 `resources.json`）。

## 8. 資料、程式、測試

| 種類 | 位置 |
|---|---|
| 資料 | `assets/data/magic.json`，由 `tools/make_magic.py` 產生：規則、屬性、咒文、施法演出、怪物招式。同一個腳本也寫 `magic.*` 文字（6 種語言）和怪物的 `"magic"` 行。改完再跑一次，然後跑 `tools/make_text_keys.py`。 |
| 規則物件 | `toms::cMagicBook`（`systems/battle/magic_book.h`）：載入、學會、最大 MP、傷害、抗性、中毒、選招。單元測試 `unit.magic_book_test`。 |
| 戰鬥 | `battle_system_magic.cpp`（`cBattleSystem`）：魔法書、咒文命中、怪物咒文、中毒。掛在 `battle_system_skills.cpp`（結尾的咒文傷害、命中、從主角飛出）和 `battle_system_foes.cpp` / `battle_system_fx.cpp`（怪物的咒文）。 |
| 介面 | `game_ui_system/battle_ui_controls.cpp`（`cBattleUi`）、`battle.rml` / `battle.rcss`（`#magic-btn`、`#player-mp`、`#magic-book`）。 |
| 主角 | `cHeroProgress`（MP、升級回滿與學會提示）；走路回復靠樓層的 `sHeroStepped` 訊號。 |
| MP 回復 | `make_magic.py` 也寫藥水和泉水（`items.json`）、商店那一行（`store.json`）、施法怪物的掉落和兩張圖（`art_raw/sprites/`；之後跑 `atlaspack refs ... --import new` 和 `build --all-variants`）。踩泉水：`cItemObject::f_OnTouch`（`map_objects.cpp`）；`"restoreMp"`：`story_system.cpp`。 |
| 情境測試 | `magic_cast_thunder`：Lv 40，魔法 → 雷 → 雷槍，畫出閃電，2 擊，MP 127 → 119。`magic_foe_poison`：毒菇怪施放腐花綻放，主角中毒扣 3 次。`magic_mana_spring`：撿起藥水，踩泉水 MP 2 → 37。`magic_walk_mp_staff` / `_bow`：走 11 步，拿法杖回 1 MP，拿弓不回。 |

## 9. 擁有者的回答（2026-12-12）

- **Q178：** 魔法書打開時戰鬥暫停。
- **Q179：** 失敗照樣扣 MP。
- **Q180：** 中毒可以讓任何人倒下，主角也一樣（§5）。
- **Q181：** MP 從升級、拿法杖或魔杖走路、魔力藥水、魔力泉和 `"restoreMp"` 事件回復（§2）。
- **Q182：** 數字先維持 `tools/make_magic.py` 的第一版，玩過之後再調。
- **Q183：** 第 3、5 級打全體，第 1、2、4 級打單體。
- **Q184：** 回復和輔助咒文之後再做（可能做成第五系），現在沒有。
