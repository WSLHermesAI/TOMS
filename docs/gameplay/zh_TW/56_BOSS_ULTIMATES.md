> 英文原文：[56_BOSS_ULTIMATES.md](../56_BOSS_ULTIMATES.md)

# 56. 頭目的大絕招（2027-01-01 完成）

**狀態：Windows 版已完成，網頁版還沒有，還沒有真人試玩。**

您的要求（2027-01-01）：頭目的招式太固定，每個頭目要有不同的大絕招，有自己的動畫、特效和名字；使用時鏡頭要有電影感的運鏡。

## 1. 玩家看到什麼

1. 閃避：每個大絕招有自己的小遊戲，取代危險格子（[57](57_DODGE_GAMES.md)）。
2. **演出，3.4 秒。** 橫幅「必殺技！」在 1.7 秒內打出招式名稱。頭目做出別的頭目沒有的動作，地上亮起專屬圖騰，特效聚集，鏡頭在兩到三個移動的畫面之間切換。
3. **第 2.6 秒命中。** 戰鬥會等到這一刻。不論有沒有閃開，特效都會打在主角的位置。
4. 鏡頭在 0.45 秒內回到戰鬥。

**什麼時候會用：**

- 有登場演出的頭目，一開戰就用。
- HP 剩 45% 以下時，一定會用一次。
- 其他時候是頭目的招式之一，依權重選出，不會連續用兩次。

設定裡的**「減少特效」**會把運鏡換成輕微的拉近，時間不變。

## 2. 大絕招一覽

共 54 招，一招一列。章節頭目不只一招。

| 頭目 | 大絕招 | 招式代號 | 鏡頭 |
|---|---|---|---|
| 石巨人 | 千斤崩岩拳 | `ult_golem` | `creep` |
| Vorkath 沃卡司 | 魔王降臨・紅蓮漩渦 | `ult_demonlord` | `crane` |
| 蜂巢熊 | 萬蜂狂襲 | `ult_hivebear` | `orbit` |
| 蕈菇巨像 | 孢子大爆發 | `ult_fungolem` | `pullback` |
| 晶岩龜 | 水晶龜甲旋 | `ult_cragtortle` | `skim` |
| 沉睡的巨像 | 地心崛起 | `ult_buried_colossus` | `below` |
| 魔典牛 | 禁書朗誦 | `ult_grimoox` | `whip` |
| 魔典守衛 | 終章・藏書閣衝鋒 | `ult_grimoox_warden` | `skim` |
| 守墓骷髏騎士 | 引魂冥火 | `ult_gravewarden` | `creep` |
| 爐火狐 | 爐心烈焰撲 | `ult_hearthound` | `chase` |
| 小斯芬克斯 | 終極謎題 | `ult_sphinxie` | `hero_eye` |
| 冰晶熊 | 極寒裂爪 | `ult_glacibear` | `orbit` |
| 星辰梟法師 | 星河傾瀉 | `ult_astrowl` | `skyfall` |
| 時計騎士 | 停時一刺 | `ult_chronoknight` | `spiral` |
| 灰面 | 灰影謝幕 | `ult_grey_mask` | `whip` |
| 史萊姆王 | 王者大壓扁 | `ult_slime_king` | `dive` |
| 蝠群之母 | 血月蝠群 | `ult_bat_matron` | `behind` |
| 骸骨學者 | 最後一堂課 | `ult_skeleton_scholar` | `pullback` |
| 怨靈詩班 | 亡靈大合唱 | `ult_wraith_choir` | `spiral` |
| 雙生巨像 | 冰火雙生崩 | `ult_twin_golem` | `between` |
| 叛徒隊長 | 背誓十字斬 | `ult_traitor_captain` | `chase` |
| 鐘樓守衛 | 喪鐘迴響 | `ult_bell_warden` | `crane` |
| 心魔・青霄 | 心魔・一閃青霄 | `ult_inner_qingxiao` | `duel` |
| 蒙面竊賊貓 | 千面賭局 | `ult_masked_cutpurse` | `whip （左右相反）` |
| 沙帷先知 | 流沙之眼 | `ult_dune_seer` | `between` |
| 夜之幻影騎士 | 夜蜃雙影殺 | `ult_night_mirage` | `duel` |
| 千牙供奉獸 | 什一吞金口 | `ult_tithemaw` | `chase` |
| 鏽顎守門者 | 鏽齒絞碎機 | `ult_rustjaw` | `below` |
| 篡位巨鎚王 | 篡王隕落 | `ult_usurper_maul` | `dive` |
| 年輕的沃卡司 | 少年雷誓 | `ult_young_vorkath` | `hero_eye` |
| 空洞之神・完整之形 | 空洞擁抱 | `ult_hollow_true` | `void` |
| 齒顎哨兵 | 連弩掃射 | `gearjaw_barrage` | `skim` |
| 齒顎哨兵 | 熔爐齊射 | `gearjaw_overheat` | `creep` |
| 荊幕騎士 | 荊棘處刑 | `thornveil_bramble` | `duel` |
| 荊幕騎士 | 荊棘牢籠 | `thornveil_cage` | `orbit （左右相反）` |
| 咒鬚術士 | 謊言假面 | `hexwhisker_masque` | `spiral` |
| 咒鬚術士 | 鏡影咒縛 | `hexwhisker_mirror` | `between` |
| 碎岩巨鬼 | 崩岩震擊 | `cragmaul_quake` | `dive` |
| 碎岩巨鬼 | 落岩如雨 | `cragmaul_rockfall` | `skyfall` |
| 貪寶獸 | 金幣雪崩 | `hoardmaw_avalanche` | `below` |
| 貪寶獸 | 黃金暴雨 | `hoardmaw_goldrain` | `skyfall` |
| 神殿守衛 | 聖域審判 | `sanctum_judgement` | `crane` |
| 神殿守衛 | 群星墜落 | `sanctum_starfall` | `skyfall （左右相反）` |
| 巫師王沃卡司 | 王之詔令 | `vorkath_decree` | `behind` |
| 巫師王沃卡司 / 年輕的沃卡司 | 元素浩劫 | `vorkath_cataclysm` | `spiral` |
| 空洞之神 | 寂靜降臨 | `hollow_silence` | `void` |
| 空洞之神 / 空洞之神・完整之形 | 吞噬 | `hollow_devour` | `behind` |
| 空洞之神 / 空洞之神・完整之形 | 萬物終結 | `hollow_end` | `void （左右相反）` |
| 大火之夜 | 火牆 | `fire_night_wall` | `pullback` |
| 大火之夜 | 警鐘大火 | `fire_night_bell` | `creep` |
| 無面隊長 | 無面的判決 | `faceless_verdict` | `duel` |
| 無面隊長 | 來得太晚 | `faceless_too_late` | `chase` |
| 星星裡的孩子 | 跟上次一樣 | `boy_last_time` | `hero_eye` |
| 星星裡的孩子 | 十年一個人 | `boy_alone` | `void` |

「星星裡的孩子」的兩招用主角自己的動作，因為他和主角長得一樣。

## 3. 檔案

| 檔案 | 內容 |
|---|---|
| `assets/data/boss_ultimates.json` | `hitMs`、`ms`、16 種 `cameras`，以及每一招的動作、鏡頭、燈光、特效、音效 |
| `assets/media/actors3d/boss_ult_clips.glb` | 52 段動作；`actors3d.json` 的每個 `boss_lord` 用 `"moreClips"` 加進來 |
| `assets/media/fx/ultimates.particle`、`assets/media/atlas/ultimate.*` | 特效和 43 張圖 |
| `assets/data/moves.json`、`text.json`、`enemies.json` | 招式數值、名稱、哪個頭目會用 |

**一個鏡頭：** `at`（毫秒）、`on`（0 頭目，1 主角）、`from` / `to`（環繞角度、距離公尺、高度公尺，以 3 公尺高的頭目為準）、`look` / `lookTo`（0 頭目到 1 主角、身高比例）和 `fov`。28° 是舞台正前方。

## 4. 修改或新增

1. 鏡頭：直接改 `"cameras"` 的數字就好。
2. 其他部分是 `tools/battle3d/ultimates.py` 裡的一列：蓄力和出招動作、鏡頭、特效、兩種顏色、圖騰、音效。
3. 執行 `python tools/battle3d/ultimates.py`，再執行 `python tools/battle3d/make_ultimate_fx.py`。
4. 新姿勢寫在 `tools/model3d/ultimate_poses.py`，再執行 `make_actors_3d.py boss`。新圖片用 `tools/atlas/make_ultimate_sprites.py`。

## 5. 程式和測試

- `cUltimateShow`（`systems/battle/ultimate_show.h`）管理時間、提示點和鏡頭，不認識遊戲其他部分；`battle_system_ultimate.cpp` 負責啟動和回應。
- `unit.ultimate_show_test`：每招都有自己的動作和真正存在的特效；鏡頭不會在角色身體裡、不會被主角的背擋住、命中時不會太近。`scenario.battle_boss_ultimate`：頭目開場用自己的大絕招。
- 特效屬於該頭目，頭目死亡時就停止。

## 6. 還沒檢查的

- **平衡。** 開場攻擊現在用大絕招的傷害（多數是普通攻擊的 1.5 倍，以前共用的開場招是 1.2 倍），低 HP 時必出的大絕招也是新的。還沒有重跑自動遊玩。
- **網頁版。** 特效已列入戰鬥下載清單（`web_parts.json`），但沒有建置網頁版。
- 直式手機畫面上，低角度鏡頭可能會看到天空圖的邊界。
