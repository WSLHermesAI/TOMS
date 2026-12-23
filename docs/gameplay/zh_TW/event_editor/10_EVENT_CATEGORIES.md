# 10 — 所有事件與它們的分類（125 個）

> 英文原文：[10_EVENT_CATEGORIES.md](../../event_editor/10_EVENT_CATEGORIES.md)

**狀態：** 擁有者已同意（Q233，2026-12-23）。沒有作用或屬於舊故事的 89 個事件已移除，剩下這 125 個，每個一個檔案（[09](09_STORY_LINES.md) §4）。
一個事件可以有多個分類。**故事**寫在事件檔裡（`"categories"`），依事件的文字選定；其他都由資料推算（給什麼、怎麼開始、放在地圖哪裡），所以不會打錯。

## 1. 分類一覽

### 故事

| 分類 | 事件數 | 代號 | 意思 |
|---|---|---|---|
| **主線** | 23 | `main` | 到達結局必經，或敘述主線故事 |
| **支線** | 44 | `side` | 自成一個小故事；另外還有下面的故事名稱 |
| **莉歐拉** | 7 | `liora` | 她的信與鏡子 |
| **凱** | 2 | `kai` |  |
| **晃晃爵士與史萊姆王** | 4 | `slime_king` |  |
| **飢餓的士兵** | 2 | `soldier` |  |
| **書記** | 2 | `clerk` |  |
| **皮普的生意** | 4 | `pip` |  |
| **被抓走的人** | 7 | `villagers` |  |
| **武師** | 1 | `weapon_master` |  |
| **鐘** | 6 | `bell` | F02–F06 |
| **村長** | 7 | `elder` | 和他交談 |
| **地下城塔** | 6 | `dungeon` |  |
| **只有一段文字** | 21 | `lore` | 沒有故事，也沒有動作 |

### 給玩家什麼

| 分類 | 事件數 | 代號 | 意思 |
|---|---|---|---|
| **新武器** | 6 | `weapon` | 商店可以打造 |
| **強化** | 14 | `upgrade` | 寶石，或永久提升攻擊／防禦／生命 |
| **寶箱** | 14 | `chest` |  |
| **商店或村民** | 7 | `shop` | 有人回到村莊 |
| **道具** | 13 | `item` | 藥水 |
| **鑰匙** | 4 | `key` | 打開門或牢房 |
| **金幣** | 16 | `gold` |  |
| **回復生命** | 13 | `heal` |  |
| **記憶碎片** | 7 | `shard` |  |
| **損失生命** | 9 | `hurt` |  |

### 發生什麼

| 分類 | 事件數 | 代號 | 意思 |
|---|---|---|---|
| **選擇** | 13 | `choice` |  |
| **救援** | 7 | `rescue` |  |
| **任務** | 8 | `quest` |  |
| **搞笑** | 7 | `comic` |  |
| **影響結局** | 16 | `ending` |  |

### 怎麼遇到

| 分類 | 事件數 | 代號 | 意思 |
|---|---|---|---|
| **容易錯過** | 16 | `easy_to_miss` | 只發生一次，而且要先交談或完成其他事 |
| **只有一次、只在一處** | 83 | `once` |  |
| **需要先完成某事** | 15 | `needs_first` |  |
| **透過交談** | 8 | `talk` |  |
| **自動發生** | 3 | `automatic` | 某個數值改變時 |
| **打倒怪物** | 6 | `monster_kill` |  |
| **打倒該層頭目** | 14 | `boss_kill` |  |
| **隨機** | 3 | `random` | 在地下城樓層 |
| **可重複** | 4 | `repeat` |  |
| **出現在多層** | 38 | `many_floors` |  |

### 待整理

| 分類 | 事件數 | 代號 | 意思 |
|---|---|---|---|

## 2. 主線 (23)

| 位置 | 事件 | 分類 |
|---|---|---|
| F01 | 媽媽的髮簪 `ev_c1_hairpin` | 主線 |
| F01 | 鐵匠被抓走了 `ev_c1_smith_news` | 主線 |
| F01 | 收集者的命令 `ev_c1_collector_order` | 主線 |
| F05 | 樓梯上的灰面 `ev_c1_greymask` | 主線, 影響結局 |
| F06 | 媽媽的圍巾 `ev_c2_scarf` | 主線 |
| F11 | 名冊第一頁 `ev_c3_page1` | 主線, 任務 |
| F12 | 名冊第二頁 `ev_c3_page2` | 主線, 任務 |
| F14 | 會說話的書 `ev_c3_riddle` | 主線, 任務 |
| 自動 | 完整的名冊 `ev_c3_ledger_whole` | 主線, 強化, 自動發生, 需要先完成某事, 容易錯過 |
| F16 | 牆裡的聲音 `ev_c4_whisper` | 主線 |
| F18 | 石龍 `ev_c4_wyrm` | 主線, 任務 |
| F19 | 十二年前的雪夜 `ev_c4_vision` | 主線, 強化, 需要先完成某事, 容易錯過 |
| F20 | 壁畫 `ev_c4_mural` | 主線 |
| F21 | 大門的埋伏 `ev_c5_ambush` | 主線, 飢餓的士兵, 道具, 損失生命, 選擇 |
| F23 | 牢房裡的村民 `ev_c5_cells` | 主線, 晃晃爵士與史萊姆王, 被抓走的人, 商店或村民, 救援 |
| F24 | 收集者的隊長 `ev_c5_captain` | 主線, 書記, 道具, 損失生命, 選擇, 影響結局 |
| F25 | 小木馬 `ev_c5_horse` | 主線 |
| F25 | 面具底下 `ev_c5_unmask` | 主線, 強化, 商店或村民, 救援, 選擇, 影響結局 |
| F29 | 古老的聲音 `ev_c6_god_voice` | 主線, 選擇, 影響結局 |
| F30 | 爹娘 `ev_c6_family` | 主線, 商店或村民, 救援, 影響結局 |
| F33 | 沃卡司的真相 `ev_c7_vorkath` | 主線, 選擇, 影響結局 |
| F34 | 最後的誘惑 `ev_c7_temptation` | 主線, 強化, 選擇, 影響結局 |
| F35 | 安穩之星 `ev_c7_star` | 主線, 選擇, 影響結局 |

## 3. 支線 (44)

| 位置 | 事件 | 分類 |
|---|---|---|
| F10 | L 的信 `ev_c2_liora_letter` | 支線, 莉歐拉 |
| F15 | L 的第二封信 `ev_c3_letter2` | 支線, 莉歐拉 |
| F26 | 鏡子裡的女孩 `ev_c6_mirror_voice` | 支線, 莉歐拉, 任務 |
| F27 | 第二片碎鏡 `ev_c6_shard2` | 支線, 莉歐拉, 記憶碎片, 任務 |
| F29 | 最後一片碎鏡 `ev_c6_shard3` | 支線, 莉歐拉, 記憶碎片, 任務 |
| 自動 | 完整的鏡子 `ev_c6_mirror_whole` | 支線, 莉歐拉, 強化, 影響結局, 自動發生, 需要先完成某事, 容易錯過 |
| F32 | 門後的莉歐拉 `ev_c7_liora_door` | 支線, 莉歐拉 |
| F10 | 捕獸夾裡的凱 `ev_c2_kai_snare` | 支線, 凱, 選擇 |
| F31 | 凱守住大門 `ev_c7_kai` | 支線, 凱, 道具 |
| F02 | 晃晃爵士 `ev_c1_sir_wobbles` | 支線, 晃晃爵士與史萊姆王, 鑰匙, 道具, 搞笑 |
| F09 | 被烤的爵士 `ev_c2_wobbles` | 支線, 晃晃爵士與史萊姆王, 搞笑 |
| F17 | 被綁的史萊姆王 `ev_c4_slime_king` | 支線, 晃晃爵士與史萊姆王, 道具, 搞笑, 影響結局 |
| F04 | 飢餓的士兵 `ev_c1_hungry_soldier` | 支線, 飢餓的士兵, 選擇, 影響結局 |
| F13 | 寫名字的書記 `ev_c3_clerk` | 支線, 書記, 選擇, 影響結局 |
| F12 | 百分之九十九的地圖 `ev_c3_pip_map` | 支線, 皮普的生意, 道具, 搞笑 |
| F21 | 九成新的制服 `ev_c5_pip_uniform` | 支線, 皮普的生意, 搞笑 |
| F27 | 神殿聖水 `ev_c6_pip_holywater` | 支線, 皮普的生意, 道具, 搞笑 |
| F31 | 皮普的分紅 `ev_c7_pip_final` | 支線, 皮普的生意, 道具, 金幣, 搞笑 |
| F03 | 被綁的麵包師 `ev_c1_rescue_baker` | 支線, 被抓走的人, 商店或村民, 救援, 影響結局 |
| 交談：shepherd_girl | 牧羊女的鑰匙 `ev_c1_shepherd_key` | 支線, 被抓走的人, 鑰匙, 透過交談, 需要先完成某事, 容易錯過 |
| F05 | 舊果園的治療師 `ev_c1_rescue_healer` | 支線, 被抓走的人, 商店或村民, 救援, 影響結局 |
| 交談：town_guard | 打瞌睡的衛兵 `ev_c5_guard_key` | 支線, 被抓走的人, 鑰匙, 透過交談, 需要先完成某事, 容易錯過 |
| F24 | 米菈 `ev_c5_mira` | 支線, 被抓走的人, 商店或村民, 救援, 影響結局 |
| F28 | 水晶搖籃 `ev_c6_cradles` | 支線, 被抓走的人, 商店或村民, 救援, 影響結局 |
| F04 | 磨刀石 `ev_c1_whetstone` | 支線, 武師, 強化, 任務 |
| F03 | 裂開的鐘 `ev_bell_cracked` | 支線, 鐘 |
| F05 | 敲鐘人的鑰匙 `ev_bell_ringer_key` | 支線, 鐘, 鑰匙, 需要先完成某事, 容易錯過 |
| F04 | 敲鐘人的小屋 `ev_bell_ringer_room` | 支線, 鐘, 需要先完成某事, 容易錯過 |
| F06 | 磨斷的鐘繩 `ev_bell_rope` | 支線, 鐘, 需要先完成某事, 容易錯過 |
| F02 | 失落的鐘舌 `ev_bell_clapper` | 支線, 鐘, 需要先完成某事, 容易錯過 |
| F03 | 鐘聲再響 `ev_bell_rings` | 支線, 鐘, 強化, 需要先完成某事, 容易錯過 |
| 交談：villager | 北邊的路 `ev_elder_north_road` | 支線, 村長, 道具, 透過交談, 容易錯過 |
| 交談：villager | 夜裡的井 `ev_elder_well_night` | 支線, 村長, 強化, 金幣, 透過交談, 容易錯過 |
| 交談：villager | 失蹤的帳本 `ev_elder_ledger` | 支線, 村長, 強化, 透過交談, 需要先完成某事, 容易錯過 |
| 交談：villager | 不會響的鐘 `ev_elder_bell_rumour` | 支線, 村長, 強化, 透過交談, 需要先完成某事, 容易錯過 |
| 交談：villager | 村長最後的心願 `ev_elder_last_wish` | 支線, 村長, 強化, 透過交談, 需要先完成某事, 容易錯過 |
| 交談：villager | 向村長買藥 `ev_elder_potion` | 支線, 村長, 道具, 透過交談, 需要先完成某事, 可重複 |
| 自動 | 村長信任你了 `ev_elder_trusted` | 支線, 村長, 自動發生, 需要先完成某事, 容易錯過 |
| 地下城 | 血之祭壇 `ev_d_altar` | 支線, 地下城塔, 強化, 回復生命, 損失生命, 選擇, 隨機, 可重複 |
| 地下城 | 受傷的旅人 `ev_d_traveller` | 支線, 地下城塔, 強化, 金幣, 損失生命, 選擇, 隨機, 可重複 |
| 地下城 | 舊背包 `ev_d_pack` | 支線, 地下城塔, 道具, 金幣, 選擇, 隨機, 可重複 |
| M01 | 樓梯口的女孩 `ev_d_sister` | 支線, 地下城塔, 道具 |
| M01 | 熄滅的營火 `ev_d_camp` | 支線, 地下城塔, 道具 |
| M01 | 提燈的光 `ev_d_brother` | 支線, 地下城塔, 強化 |

## 4. 新武器與寶箱 (20)

| 位置 | 事件 | 分類 |
|---|---|---|
| F09 | 打倒持有材料的怪物 `SwordBuildMonsterDiedEvent` | 新武器, 打倒怪物 |
| F11 | 打倒持有材料的怪物 `StaffBuildMonsterDiedEvent` | 新武器, 打倒怪物 |
| F16 | 打倒持有材料的怪物 `MemoryBladeBuildMonsterDiedEvent` | 新武器, 打倒怪物 |
| F19 | 打倒持有材料的怪物 `LongBowBuildMonsterDiedEvent` | 新武器, 打倒怪物 |
| F24 | 打倒持有材料的怪物 `WarHammerBuildMonsterDiedEvent` | 新武器, 打倒怪物 |
| F31 | 打倒持有材料的怪物 `GreatswordBuildMonsterDiedEvent` | 新武器, 打倒怪物 |
| F05 | 寶箱出現 `Level5MonsterBossDiedEvent` | 寶箱, 打倒該層頭目 |
| F10 | 寶箱出現 `Level10MonsterBossDiedEvent` | 寶箱, 打倒該層頭目 |
| F15 | 寶箱出現 `Level15MonsterBossDiedEvent` | 寶箱, 打倒該層頭目 |
| F20 | 寶箱出現 `Level20MonsterBossDiedEvent` | 寶箱, 打倒該層頭目 |
| F25 | 寶箱出現 `Level25MonsterBossDiedEvent` | 寶箱, 打倒該層頭目 |
| F30 | 寶箱出現 `Level30MonsterBossDiedEvent` | 寶箱, 打倒該層頭目 |
| F35 | 寶箱出現 `Level35MonsterBossDiedEvent` | 寶箱, 打倒該層頭目 |
| F40 | 寶箱出現 `Level40MonsterBossDiedEvent` | 寶箱, 打倒該層頭目 |
| F45 | 寶箱出現 `Level45MonsterBossDiedEvent` | 寶箱, 打倒該層頭目 |
| F50 | 寶箱出現 `Level50MonsterBossDiedEvent` | 寶箱, 打倒該層頭目 |
| F55 | 寶箱出現 `Level55MonsterBossDiedEvent` | 寶箱, 打倒該層頭目 |
| F60 | 寶箱出現 `Level60MonsterBossDiedEvent` | 寶箱, 打倒該層頭目 |
| F65 | 寶箱出現 `Level65MonsterBossDiedEvent` | 寶箱, 打倒該層頭目 |
| F70 | 寶箱出現 `Level70MonsterBossDiedEvent` | 寶箱, 打倒該層頭目 |

## 5. 樓層上的小收穫與文字 (38)

| 位置 | 事件 | 分類 |
|---|---|---|
| F01–F70 (19) | 牆縫裡的補給 `ev_common_cache_wall` | 金幣, 回復生命, 出現在多層 |
| F04–F19 (6) | 鼠窩裡的金幣 `ev_common_cache_rat_nest` | 金幣, 回復生命, 出現在多層 |
| F07–F57 (8) | 壓在梁下的士兵 `ev_common_rescue_lost_soldier` | 只有一段文字, 出現在多層 |
| F08–F66 (14) | 路邊的劍痕 `ev_common_relic_road` | 金幣, 回復生命, 出現在多層 |
| F08–F66 (10) | 落石 `ev_common_trap_rubble` | 損失生命, 出現在多層 |
| F09, F17, F20 | 缺口的劍 `ev_common_relic_chipped_blade` | 金幣, 回復生命, 出現在多層 |
| F14–F67 (11) | 舊路上的耳語 `ev_common_whisper_old_road` | 只有一段文字, 出現在多層 |
| F21–F68 (5) | 灰中的商人 `ev_common_merchant_echo_ash` | 只有一段文字, 出現在多層 |
| F21–F68 (7) | 飄蕩的記憶碎片 `ev_common_shard_wandering` | 記憶碎片, 只有一段文字, 出現在多層 |
| F06–F21 (6) | 舊曲 `ev_common_whisper_old_song` | 只有一段文字, 出現在多層 |
| F22–F62 (10) | 磨平的印章 `ev_common_relic_road_v3` | 金幣, 回復生命, 出現在多層 |
| F22–F70 (17) | 油紙包 `ev_common_cache_wall_v3` | 金幣, 回復生命, 出現在多層 |
| F22–F70 (13) | 新的灰 `ev_common_cache_wall_v5` | 金幣, 回復生命, 出現在多層 |
| F23, F42, F45, F67 | 乾涸的石燈 `ev_common_relic_road_v5` | 金幣, 回復生命, 出現在多層 |
| F24–F70 (15) | 有記號的銅釘 `ev_common_cache_wall_v4` | 金幣, 回復生命, 出現在多層 |
| F25–F65 (8) | 被鑿掉的路碑 `ev_common_relic_road_v4` | 金幣, 回復生命, 出現在多層 |
| F25–F68 (5) | 被抽走的木樁 `ev_common_trap_rubble_v2` | 損失生命, 出現在多層 |
| F28–F70 (8) | 在上面等的人 `ev_common_whisper_old_road_v5` | 只有一段文字, 出現在多層 |
| F29–F67 (14) | 空心的磚 `ev_common_cache_wall_v2` | 金幣, 回復生命, 出現在多層 |
| F35–F69 (8) | 空貨箱 `ev_common_merchant_echo_ash_v5` | 只有一段文字, 出現在多層 |
| F36–F67 (6) | 灰塵中的絆線 `ev_common_trap_rubble_v5` | 損失生命, 出現在多層 |
| F36–F69 (9) | 借來的記憶 `ev_common_shard_wandering_v4` | 記憶碎片, 只有一段文字, 出現在多層 |
| F37–F64 (10) | 多了一件貨 `ev_common_merchant_echo_ash_v2` | 只有一段文字, 出現在多層 |
| F37–F69 (12) | 灰燼裡的價錢 `ev_common_merchant_echo_ash_v3` | 只有一段文字, 出現在多層 |
| F37–F70 (9) | 低飛的碎片 `ev_common_shard_wandering_v3` | 記憶碎片, 只有一段文字, 出現在多層 |
| F37–F68 (5) | 褪色的碎片 `ev_common_shard_wandering_v5` | 記憶碎片, 只有一段文字, 出現在多層 |
| F38–F67 (11) | 沒說完的警告 `ev_common_whisper_old_road_v4` | 只有一段文字, 出現在多層 |
| F38–F70 (6) | 無人認領的碎片 `ev_common_shard_wandering_v2` | 記憶碎片, 只有一段文字, 出現在多層 |
| F39–F67 (8) | 石上的車痕 `ev_common_relic_road_v2` | 金幣, 回復生命, 出現在多層 |
| F40–F69 (11) | 牆邊的安心 `ev_common_rescue_lost_soldier_v4` | 只有一段文字, 出現在多層 |
| F41–F69 (10) | 前面的腳步聲 `ev_common_whisper_old_road_v2` | 只有一段文字, 出現在多層 |
| F42–F70 (7) | 哪一邊的？ `ev_common_rescue_lost_soldier_v3` | 只有一段文字, 出現在多層 |
| F42, F48, F51, F66 | 討價還價的殘影 `ev_common_merchant_echo_ash_v4` | 只有一段文字, 出現在多層 |
| F43–F67 (8) | 鬆動的天花板 `ev_common_trap_rubble_v3` | 損失生命, 出現在多層 |
| F46, F56, F63 | 路還記得 `ev_common_whisper_old_road_v3` | 只有一段文字, 出現在多層 |
| F46–F63 (6) | 最後的口糧 `ev_common_rescue_lost_soldier_v5` | 只有一段文字, 出現在多層 |
| F49, F64, F65, F70 | 脫隊的士兵 `ev_common_rescue_lost_soldier_v2` | 只有一段文字, 出現在多層 |
| F51–F68 (7) | 擴大的裂縫 `ev_common_trap_rubble_v4` | 損失生命, 出現在多層 |

上面各表省略了「只有一次、只在一處」，因為大多數事件都有。
