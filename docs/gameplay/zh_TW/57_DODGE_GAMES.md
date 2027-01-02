> 英文原文：[57_DODGE_GAMES.md](../57_DODGE_GAMES.md)

# 57. 避開大絕招：三種小遊戲（2027-01-01 完成）

**狀態：Windows 版已完成，網頁版還沒有，還沒有真人試玩。**

您的要求（2027-01-01）：怪物的必殺技都不同了，但閃避方式還是一樣。應該要有不同的閃避方式，例如快速連點 30 次以上、畫星星，或操控英雄跑到岩石後面躲魔法的小遊戲。

## 1. 玩家看到什麼

頭目的大絕招（[56](56_BOSS_ULTIMATES.md)）改用小遊戲閃避，不再用危險格子。玩的時候戰鬥暫停。說明文字先出現 1.3 秒，才開始計時。

| 遊戲 | 用在 | 怎麼玩 | 鍵盤與手把 |
|---|---|---|---|
| **連點** | 重擊 | 點畫面任何地方 45 到 54 下，護盾會越來越大 | 確認鍵，或防禦鈕 |
| **描圖** | 法術 | 照號碼順序描過每個角，可以一筆畫完，也可以分幾筆；有些法術要描兩三個圖 | 確認鍵：到下一個角 |
| **躲岩石** | 遠處射來的魔法 | 點一塊岩石，或按住左右，英雄就跑過去。每一波都會打碎擋住他的岩石，要再換一塊。最後一波就是大絕招本身 | 左、右，或搖桿 |

「draw the 5 stars」我理解成「畫五角星」。有十一個大絕招用到五角星，其中一個要畫兩次。

**結果：**

- 完成：避開，沒有傷害。
- **連點、描圖：** 時間內沒做完，依完成的比例減傷，最多減 55 %。
- **躲岩石：** 前兩波各占傷害的四分之一，大絕招本身占一半，只算打中他的部分，在大絕招命中時一起扣。

接著大絕招馬上帶著名字和演出出現。躲岩石時，英雄在演出中會站在最後那塊岩石後面，岩石被打碎。

**2027-01-02 起更難（專案負責人）：** 同樣的時間內要多點一半，岩石每波的間隔縮短一半。英雄跑得更快（每秒 5.5 公尺，原本 3.6），不然會來不及：最遠的一段約跑 0.7 秒，每波有 1.15 到 1.35 秒。

**仍然用危險格子的：** 頭目的其他特殊攻擊（`boss_near`、`boss_line`），以及教學會教的苔蛙特殊攻擊。

## 2. 哪個大絕招用哪一種

| 大絕招 | 招式 | 遊戲 | 份量 |
|---|---|---|---|
| 千斤崩岩拳 | `ult_golem` | 連點 | 7 秒內 45 下 |
| 水晶龜甲旋 | `ult_cragtortle` | 連點 | 7 秒內 45 下 |
| 地心崛起 | `ult_buried_colossus` | 連點 | 7.5 秒內 51 下 |
| 爐心烈焰撲 | `ult_hearthound` | 連點 | 7 秒內 45 下 |
| 極寒裂爪 | `ult_glacibear` | 連點 | 7 秒內 48 下 |
| 王者大壓扁 | `ult_slime_king` | 連點 | 7 秒內 45 下 |
| 冰火雙生崩 | `ult_twin_golem` | 連點 | 7.5 秒內 51 下 |
| 背誓十字斬 | `ult_traitor_captain` | 連點 | 7 秒內 48 下 |
| 什一吞金口 | `ult_tithemaw` | 連點 | 7 秒內 48 下 |
| 鏽齒絞碎機 | `ult_rustjaw` | 連點 | 7 秒內 45 下 |
| 篡王隕落 | `ult_usurper_maul` | 連點 | 7.5 秒內 51 下 |
| 熔爐齊射 | `gearjaw_overheat` | 連點 | 7 秒內 45 下 |
| 荊棘處刑 | `thornveil_bramble` | 連點 | 7 秒內 45 下 |
| 崩岩震擊 | `cragmaul_quake` | 連點 | 7 秒內 48 下 |
| 金幣雪崩 | `hoardmaw_avalanche` | 連點 | 7 秒內 48 下 |
| 吞噬 | `hollow_devour` | 連點 | 7.5 秒內 54 下 |
| 警鐘大火 | `fire_night_bell` | 連點 | 7 秒內 48 下 |
| 無面的判決 | `faceless_verdict` | 連點 | 7 秒內 51 下 |
| 魔王降臨・紅蓮漩渦 | `ult_demonlord` | 描圖 | 五角星、三角形；9.5 秒 |
| 禁書朗誦 | `ult_grimoox` | 描圖 | 五角星；7.5 秒 |
| 終章・藏書閣衝鋒 | `ult_grimoox_warden` | 描圖 | 菱形、五角星；9.5 秒 |
| 終極謎題 | `ult_sphinxie` | 描圖 | 三角形、方形、菱形；9.5 秒 |
| 星河傾瀉 | `ult_astrowl` | 描圖 | 五角星；7 秒 |
| 停時一刺 | `ult_chronoknight` | 描圖 | 圓、閃電；9 秒 |
| 最後一堂課 | `ult_skeleton_scholar` | 描圖 | 三角形、五角星；9.5 秒 |
| 亡靈大合唱 | `ult_wraith_choir` | 描圖 | 彎月、蛇形；9 秒 |
| 心魔・一閃青霄 | `ult_inner_qingxiao` | 描圖 | 六角星；8.5 秒 |
| 夜蜃雙影殺 | `ult_night_mirage` | 描圖 | 彎月、閃電；8.5 秒 |
| 空洞擁抱 | `ult_hollow_true` | 描圖 | 六角星、五角星；11.5 秒 |
| 荊棘牢籠 | `thornveil_cage` | 描圖 | 方形、菱形；8.5 秒 |
| 鏡影咒縛 | `hexwhisker_mirror` | 描圖 | 五角星；7 秒 |
| 群星墜落 | `sanctum_starfall` | 描圖 | 五角星、五角星；10.5 秒 |
| 元素浩劫 | `vorkath_cataclysm` | 描圖 | 閃電、菱形、五角星；11.5 秒 |
| 寂靜降臨 | `hollow_silence` | 描圖 | 圓、五角星；10.5 秒 |
| 來得太晚 | `faceless_too_late` | 描圖 | 圓、六角星；11 秒 |
| 跟上次一樣 | `boy_last_time` | 描圖 | 彎月、五角星；9.5 秒 |
| 萬蜂狂襲 | `ult_hivebear` | 躲岩石 | 3 波，每波 1.35 秒 |
| 孢子大爆發 | `ult_fungolem` | 躲岩石 | 3 波，每波 1.35 秒 |
| 引魂冥火 | `ult_gravewarden` | 躲岩石 | 3 波，每波 1.3 秒 |
| 灰影謝幕 | `ult_grey_mask` | 躲岩石 | 3 波，每波 1.25 秒 |
| 血月蝠群 | `ult_bat_matron` | 躲岩石 | 3 波，每波 1.25 秒 |
| 喪鐘迴響 | `ult_bell_warden` | 躲岩石 | 3 波，每波 1.25 秒 |
| 千面賭局 | `ult_masked_cutpurse` | 躲岩石 | 3 波，每波 1.35 秒 |
| 流沙之眼 | `ult_dune_seer` | 躲岩石 | 3 波，每波 1.3 秒 |
| 少年雷誓 | `ult_young_vorkath` | 躲岩石 | 3 波，每波 1.2 秒 |
| 連弩掃射 | `gearjaw_barrage` | 躲岩石 | 3 波，每波 1.35 秒 |
| 謊言假面 | `hexwhisker_masque` | 躲岩石 | 3 波，每波 1.3 秒 |
| 落岩如雨 | `cragmaul_rockfall` | 躲岩石 | 3 波，每波 1.25 秒 |
| 黃金暴雨 | `hoardmaw_goldrain` | 躲岩石 | 3 波，每波 1.25 秒 |
| 聖域審判 | `sanctum_judgement` | 躲岩石 | 3 波，每波 1.2 秒 |
| 王之詔令 | `vorkath_decree` | 躲岩石 | 3 波，每波 1.2 秒 |
| 萬物終結 | `hollow_end` | 躲岩石 | 3 波，每波 1.15 秒 |
| 火牆 | `fire_night_wall` | 躲岩石 | 3 波，每波 1.3 秒 |
| 十年一個人 | `boy_alone` | 躲岩石 | 3 波，每波 1.2 秒 |

## 3. 怎麼修改

- 表格是 `tools/battle3d/ultimates.py` 的 `DODGES`；執行 `python tools/battle3d/ultimates.py` 會寫進 `assets/data/boss_ultimates.json`。
- 該檔案的 `"dodgeRules"` 是手寫的：`readMs`（看說明的時間）、`resultMs`、`failShare`（差一點就完成時剩下的傷害）、`runSpeed`（每秒幾公尺）、`cover`（岩石中心往左右各幾公尺算躲好）。
- 圖形可以用 `f_ShapeCorners`（`src/core/game/systems/plays/gesture.cpp`）裡的任何一個。
- 岩石是 `actors3d.json` 的 `prop_cover_rock_a/b/c`，由 `tools/model3d/make_cover_rocks.py` 從戰鬥場景的掃描岩石做成。

## 4. 程式

| 檔案 | 內容 |
|---|---|
| `systems/battle/dodge_game.h`、`.cpp` | `cDodgeGame`：三種遊戲的規則，純邏輯 |
| `systems/battle/dodge_game_ui.cpp` | 畫面上的標記 |
| `systems/battle/battle_system/battle_system_dodge.cpp` | 戰鬥這一邊：開始、特效、聲音、岩石、鏡頭、結束 |
| `sBattleFoe::m_fDodgeShare` | 剩下的傷害比例，大絕招命中時使用（`f_ResolveEnemyClockFire`） |

自動遊玩依成功率回答小遊戲，和回答怪物的普通攻擊一樣；以前是走離危險格子。平衡還沒有重跑。

測試：`unit.dodge_game_test`、`scenario.battle_dodge_mash`、`scenario.battle_dodge_draw`、`scenario.battle_dodge_hide`。
