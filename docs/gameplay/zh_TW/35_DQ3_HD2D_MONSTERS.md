# 35 — 勇者鬥惡龍 III HD-2D 怪物，由弱到強

> 英文原文：[35_DQ3_HD2D_MONSTERS.md](../35_DQ3_HD2D_MONSTERS.md)

由 `tools/balance/make_dq3_doc.py` 從 `DQReference` 產生（不要手改）。擁有者要求（docs/gameplay/34，Q185：「HD2D……做成文件，依等級排出怪物」）。我們的怪物只依排名取這些**數值**（docs/gameplay/34 §2），名字、外觀與美術都是我們自己的。

**來源與授權：** Dragon Quest Wiki（經由 `DQReference`），**CC BY-SA 3.0**（<http://creativecommons.org/licenses/by-sa/3.0/>）。每列連到它的檔案，檔案再連到 wiki 頁面。

## 1. 一般怪物，依強度（140）

**強度** = HP^0.5 × 攻擊^0.3 × 防禦^0.1 × 敏捷^0.1（`tools/balance/model.json` `mapping.strength`；擁有者 2026-12-18：HP 最重，其他屬性也加強）。它最符合 DQ3 自己的經驗值順序（Spearman 0.963；只看 HP 為 0.951）。頭目放在我們一般怪物攻擊力達到它的樓層（docs/gameplay/34 §2）。

| # | 序 | 名稱 | 日文 | 強度 | HP | MP | 攻擊 | 防禦 | 敏捷 | 經驗 | 金幣 | 系 | 出現地 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 1 | [Slime](../../../DQReference/monsters/slime.json) | スライム | 7 | 8 | 0 | 9 | 5 | 4 | 4 | 2 | None | South Aliahan region. |
| 107 | 2 | [She-slime](../../../DQReference/monsters/she_slime.json) | スライムべス | 11 | 8 | 9 | 18 | 21 | 8 | 8 | 3 | None | Tantegel region; Damdara region |
| 3 | 3 | [Bunicorn](../../../DQReference/monsters/bunicorn.json) | いっかくウサギ | 13 | 10 | 4 | 15 | 24 | 14 | 8 | 1 | Beast | Aliahan region; Reeve region |
| 2 | 4 | [Stark raven](../../../DQReference/monsters/stark_raven.json) | おおがらす | 13 | 12 | 3 | 14 | 23 | 9 | 8 | 2 | Floating | Aliahan region; Promontory Passage |
| 5 | 5 | [Batterfly](../../../DQReference/monsters/batterfly.json) | じんめんちょう | 14 | 13 | 10 | 16 | 27 | 10 | 6 | 1 | Bug & Floating | Dreamer’s Tower; Path of Promise |
| 4 | 6 | [Antnibbler](../../../DQReference/monsters/antnibbler.json) | おおありくい | 15 | 14 | 6 | 17 | 35 | 8 | 16 | 3 | Beast | Aliahan region; Dreamer's Tower |
| 7 | 7 | [Bubble slime](../../../DQReference/monsters/bubble_slime.json) | バブルスライム | 17 | 14 | 7 | 19 | 34 | 19 | 16 | 2 | None | Dreamer’s Tower; Reeve region |
| 6 | 8 | [Toady](../../../DQReference/monsters/toady.json) | フロッガー | 20 | 18 | 8 | 21 | 38 | 14 | 20 | 3 | None | Dreamer’s Tower; Reeve region |
| 9 | 9 | [Waspion](../../../DQReference/monsters/waspion.json) | さそりばち | 21 | 18 | 5 | 24 | 33 | 21 | 16 | 2 | Bug & Floating | Dreamer’s Tower; Reeve region |
| 10 | 10 | [Healslime](../../../DQReference/monsters/healslime.json) | ホイミスライム | 26 | 30 | 14 | 20 | 38 | 17 | 22 | 5 | Floating | Reeve region; Asham region |
| 8 | 11 | [Prestidigitator](../../../DQReference/monsters/prestidigitator_dragon_quest_iii.json) | まほうつかい | 26 | 27 | 8 | 23 | 40 | 18 | 24 | 5 | None | Dreamer’s Tower; Path of Promise |
| 11 | 12 | [Spiked hare](../../../DQReference/monsters/spiked_hare.json) | アルミラージ | 28 | 27 | 6 | 27 | 44 | 22 | 16 | 3 | Beast | Reeve region; Path of Promise |
| 12 | 13 | [Antgobbler](../../../DQReference/monsters/antgobbler.json) | おばけありくい | 33 | 37 | 6 | 30 | 48 | 15 | 20 | 4 | Beast | Path of Promise |
| 14 | 14 | [Toxic toad](../../../DQReference/monsters/toxic_toad.json) | ポイズントード | 36 | 41 | 8 | 33 | 50 | 20 | 24 | 5 | None | Romaria region; Khoryv region |
| 18 | 15 | [Crabid](../../../DQReference/monsters/crabid.json) | ぐんたいガニ | 37 | 35 | 8 | 37 | 77 | 23 | 32 | 6 | None | Khoryv region; Skyfell Tower |
| 17 | 16 | [Scornet](../../../DQReference/monsters/scornet.json) | キラービー | 38 | 37 | 10 | 40 | 56 | 28 | 44 | 5 | Bug & Floating | Romaria region; Khoryv region; Skyfell Tower |
| 13 | 17 | [Killerpillar](../../../DQReference/monsters/killerpillar.json) | キャタピラー | 40 | 44 | 14 | 38 | 58 | 18 | 28 | 7 | Bug | Path of Promise; Romaria region; Khoryv region |
| 15 | 18 | [Vladdy](../../../DQReference/monsters/vladdy.json) | こうもりおとこ | 41 | 43 | 10 | 38 | 60 | 25 | 48 | 8 | Floating | Romaria region; Khoryv region; Skyfell Tower |
| 25 | 19 | [Shade](../../../DQReference/monsters/shade.json) | あやしいかげ | 42 | 38 | 20 | 40 | 100 | 33 | 40 | 18 | Floating | Norvik region; Pyramid |
| 16 | 20 | [Putrefido](../../../DQReference/monsters/putrefido.json) | アニマルゾンビ | 44 | 46 | 30 | 42 | 62 | 27 | 52 | 9 | Beast & Zombie | Romaria region; Khoryv region; Norvik region |
| 28 | 21 | [Betterfly](../../../DQReference/monsters/betterfly.json) | ひとくいが | 44 | 40 | 12 | 54 | 62 | 29 | 72 | 7 | Bug & Floating | Underground Lake; Ibis region |
| 21 | 22 | [Funghoul](../../../DQReference/monsters/funghoul.json) | おばけキノコ | 45 | 48 | 9 | 44 | 62 | 26 | 56 | 7 | None | Skyfell Tower |
| 20 | 23 | [Cumaulus](../../../DQReference/monsters/cumaulus.json) | ギズモ | 46 | 50 | 18 | 42 | 60 | 33 | 64 | 5 | Floating | Norvik region; Skyfell Tower |
| 23 | 24 | [Raven lunatic](../../../DQReference/monsters/raven_lunatic.json) | デスフラッター | 47 | 48 | 20 | 46 | 64 | 32 | 110 | 10 | Floating | Norvik region; Underground Lake |
| 26 | 25 | [Morphean mushroom](../../../DQReference/monsters/morphean_mushroom.json) | マタンゴ | 51 | 50 | 41 | 53 | 66 | 37 | 106 | 9 | None | Underground Lake; Portoga region |
| 19 | 26 | [Restless armour](../../../DQReference/monsters/restless_armour.json) | さまようよろい | 54 | 56 | 14 | 53 | 81 | 34 | 124 | 16 | None | Khoryv region; Skyfell Tower |
| 29 | 27 | [Vampire cat](../../../DQReference/monsters/vampire_cat.json) | キャットフライ | 55 | 56 | 10 | 55 | 70 | 41 | 110 | 9 | Beast & Floating | Asham region; Pyramid region |
| 27 | 28 | [Drac the Vlad](../../../DQReference/monsters/drac_the_vlad.json) | バンパイア | 56 | 62 | 12 | 56 | 68 | 26 | 120 | 11 | Floating | Underground Lake; Portoga region |
| 22 | 29 | [Illerpillar](../../../DQReference/monsters/illerpillar.json) | どくイモムシ | 56 | 64 | 12 | 54 | 69 | 25 | 102 | 10 | Bug | Norvik region; Skyfell Tower |
| 24 | 30 | [Bullmustiff](../../../DQReference/monsters/bullmustiff.json) | バリイドドッグ | 57 | 58 | 11 | 58 | 67 | 40 | 116 | 12 | Beast & Zombie | Norvik region; Underground Lake |
| 74 | 31 | [Shell slime](../../../DQReference/monsters/shell_slime.json) | スライムつむり | 57 | 32 | 45 | 90 | 250 | 62 | 288 | 11 | None | Mur region |
| 35 | 32 | [Bag o' laughs](../../../DQReference/monsters/bag_o_laughs.json) | わらいぶくろ | 58 | 50 | 255 | 61 | 100 | 64 | 40 | 121 | None | Pyramid; Kidnapper's Cave |
| 32 | 33 | [Mummy boy](../../../DQReference/monsters/mummy_boy.json) | ミイラおとこ | 63 | 60 | 4 | 73 | 80 | 41 | 100 | 8 | Zombie | Ibis region; Pyramid |
| 31 | 34 | [Crabber dabber doo](../../../DQReference/monsters/crabber_dabber_doo.json) | じごくのハサミ | 64 | 60 | 30 | 67 | 146 | 36 | 152 | 26 | None | Ibis region; Pyramid region |
| 33 | 35 | [Grillerpillar](../../../DQReference/monsters/grillerpillar.json) | かえんムカデ | 66 | 68 | 22 | 65 | 102 | 38 | 144 | 14 | Bug | Ibis region; Pyramid region |
| 30 | 36 | [Jackanape](../../../DQReference/monsters/jackanape.json) | あばれザル | 69 | 77 | 8 | 69 | 75 | 35 | 140 | 13 | Beast | Asham region |
| 38 | 37 | [Lump wizard](../../../DQReference/monsters/lump_wizard.json) | ドルイド | 70 | 69 | 20 | 70 | 102 | 51 | 202 | 12 | Humanoid | Portoga region |
| 36 | 38 | [Mummy](../../../DQReference/monsters/mummy.json) | マミー | 71 | 73 | 30 | 77 | 87 | 41 | 124 | 9 | Zombie | Pyramid |
| 34 | 39 | [Overtoad](../../../DQReference/monsters/overtoad.json) | だいおうガマ | 71 | 70 | 30 | 75 | 88 | 55 | 140 | 16 | None | Pyramid; Jipang region |
| 48 | 40 | [Seaslime](../../../DQReference/monsters/seaslime.json) | マリンスライム | 72 | 51 | 18 | 91 | 240 | 59 | 322 | 15 | None | The sea |
| 39 | 41 | [Mushroom mage](../../../DQReference/monsters/mushroom_mage.json) | マージマタンゴ | 76 | 74 | 30 | 75 | 140 | 48 | 218 | 12 | None | Baharata region |
| 43 | 42 | [Hell niño](../../../DQReference/monsters/hell_ni_o.json) | ヒートギズモ | 77 | 76 | 16 | 75 | 151 | 48 | 282 | 19 | Floating | Baharata region |
| 49 | 43 | [Man o' War](../../../DQReference/monsters/man_o_war.json) | しびれくらげ | 79 | 64 | 12 | 102 | 140 | 62 | 298 | 12 | Floating | The sea; Ghost Ship |
| 40 | 44 | [Rumble bee](../../../DQReference/monsters/rumble_bee.json) | ハンターフライ | 79 | 73 | 30 | 85 | 153 | 51 | 226 | 10 | Bug & Floating | Baharata region; Tower of Transcendence |
| 42 | 45 | [Lump mage](../../../DQReference/monsters/lump_mage.json) | げんじゅつし | 83 | 82 | 30 | 78 | 144 | 60 | 323 | 16 | Humanoid | Kidnapper's Cave |
| 41 | 46 | [Rottenweiler](../../../DQReference/monsters/rottenweiler.json) | デスジャッカル | 89 | 92 | 15 | 92 | 134 | 45 | 264 | 15 | Zombie | Baharata region |
| 46 | 47 | [Catula](../../../DQReference/monsters/catula.json) | キャットバット | 89 | 89 | 19 | 92 | 130 | 55 | 254 | 11 | Beast & Floating | Kidnapper's Cave |
| 55 | 48 | [Dread admiral](../../../DQReference/monsters/dread_admiral.json) | しびれあげは | 90 | 84 | 13 | 101 | 128 | 66 | 263 | 13 | Bug & Floating | Tower of Transcendence; Sea; Desert Shrine region; Theddo... |
| 50 | 49 | [Merman](../../../DQReference/monsters/merman.json) | マーマン | 90 | 86 | 22 | 94 | 146 | 64 | 404 | 19 | Beast & Floating | The sea |
| 44 | 50 | [Antguzzler](../../../DQReference/monsters/antguzzler.json) | アントベア | 92 | 93 | 21 | 98 | 131 | 49 | 278 | 13 | Beast | Baharata region |
| 58 | 51 | [Ram raider](../../../DQReference/monsters/ram_raider.json) | マッドオックス | 94 | 95 | 36 | 95 | 144 | 58 | 347 | 17 | Beast | Tower of Transcendence |
| 83 | 52 | [Crone](../../../DQReference/monsters/crone.json) | まじょ | 96 | 86 | 72 | 106 | 160 | 77 | 392 | 14 | Floating | Near the Wayfarer's Shrine; Edina region |
| 116 | 53 | [Chimaera](../../../DQReference/monsters/chimaera.json) | キメラ | 96 | 80 | 16 | 120 | 180 | 68 | 257 | 16 | Beast & Floating | Damdara region; Kol region |
| 77 | 54 | [Cureslime](../../../DQReference/monsters/cureslime.json) | ベホマスライム | 99 | 93 | 765 | 118 | 170 | 45 | 308 | 18 | Floating | Edina region; Near Baramos's Lair |
| 63 | 55 | [Beakon](../../../DQReference/monsters/beakon.json) | おおくちばし | 99 | 99 | 19 | 102 | 144 | 62 | 328 | 15 | Beast | Tower of Transcendence |
| 65 | 56 | [Lump shaman](../../../DQReference/monsters/lump_shaman.json) | きめんどうし | 100 | 96 | 66 | 98 | 160 | 78 | 426 | 27 | Humanoid | Persistence region; Orochi's Lair |
| 47 | 57 | [Hoodie](../../../DQReference/monsters/hoodie.json) | さつじんき | 105 | 113 | 21 | 106 | 160 | 45 | 328 | 26 | Humanoid | Kidnapper's Cave |
| 52 | 58 | [Handsome crab](../../../DQReference/monsters/handsome_crab.json) | ガニラス | 107 | 90 | 11 | 118 | 268 | 75 | 596 | 26 | None | The sea |
| 73 | 59 | [Imp](../../../DQReference/monsters/imp.json) | ベビーサタン | 107 | 112 | 3 | 101 | 156 | 70 | 212 | 14 | None | Mur region; Gaia's Navel |
| 84 | 60 | [Weaken beakon](../../../DQReference/monsters/weaken_beakon.json) | デッドペッカー | 108 | 108 | 24 | 107 | 172 | 73 | 420 | 21 | Beast | Near the Wayfarer's Shrine; Mur region |
| 45 | 61 | [Walking corpse](../../../DQReference/monsters/walking_corpse.json) | くさったしたい | 109 | 128 | 9 | 104 | 130 | 48 | 324 | 22 | Undead | Baharata region; Orochi's Lair |
| 68 | 62 | [Belisha beakon](../../../DQReference/monsters/belisha_beakon.json) | アカイライ | 111 | 96 | 48 | 118 | 186 | 110 | 633 | 29 | Beast | Persistence region; Near the Pirate's Den |
| 78 | 63 | [Vladiator](../../../DQReference/monsters/vladiator.json) | バーナバス | 111 | 93 | 36 | 123 | 188 | 116 | 471 | 21 | Floating | Edina region; Fifer's Spire |
| 85 | 64 | [Infernal armour](../../../DQReference/monsters/infernal_armour.json) | じごくのよろい | 111 | 96 | 13 | 127 | 248 | 69 | 525 | 18 | None | Near the Wayfarer's Shrine; Edina region |
| 62 | 65 | [Garuda](../../../DQReference/monsters/garuda.json) | ガルーダ | 111 | 116 | 36 | 105 | 174 | 70 | 396 | 19 | Floating | Tower of Transcendence; Mur region |
| 59 | 66 | [Whackanape](../../../DQReference/monsters/whackanape.json) | キラーエイプ | 112 | 118 | 18 | 111 | 164 | 59 | 361 | 22 | Beast | Tower of Transcendence |
| 53 | 67 | [Mermainiac](../../../DQReference/monsters/mermaniac.json) | マーマンダイン | 113 | 106 | 42 | 123 | 171 | 77 | 604 | 24 | Beast & Floating | The sea |
| 82 | 68 | [Rampage](../../../DQReference/monsters/rampage_monster.json) | ゴートドン | 115 | 112 | 19 | 123 | 167 | 73 | 485 | 23 | Beast | Near the Wayfarer's Shrine; Lanson region |
| 86 | 69 | [Crone ranger](../../../DQReference/monsters/crone_ranger.json) | まほうおばば | 117 | 112 | 300 | 104 | 200 | 119 | 601 | 26 | Floating | Manoza region; Near the Shrine of the Dwarf |
| 89 | 70 | [Shadow](../../../DQReference/monsters/shadow.json) | シャドー | 123 | 118 | 54 | 111 | 232 | 106 | 704 | 12 | Floating | Manoza Cave |
| 98 | 71 | [Goodybag](../../../DQReference/monsters/goodybag.json) | おどるほうせき | 129 | 90 | 765 | 164 | 400 | 118 | 19 | 404 | None | Maw of the Necrogond |
| 66 | 72 | [Battering ram](../../../DQReference/monsters/battering_ram_recurring.json) | ビッグホーン | 130 | 120 | 24 | 138 | 204 | 100 | 672 | 26 | Beast | Persistence region; Near Fifer's Spire |
| 79 | 73 | [Heedoo voodoo](../../../DQReference/monsters/heedoo_voodoo.json) | シャーマン | 130 | 148 | 54 | 119 | 156 | 75 | 510 | 25 | Undead | Theddon region; Lanson region |
| 67 | 74 | [Toxic zombie](../../../DQReference/monsters/toxic_zombie.json) | どくどくゾンビ | 131 | 128 | 11 | 134 | 190 | 95 | 522 | 23 | Undead | Persistence region; Fifer's Spire |
| 61 | 75 | [Ursa minor](../../../DQReference/monsters/ursa_minor.json) | ごうけつぐま | 131 | 148 | 21 | 124 | 152 | 75 | 731 | 25 | Beast | Jipang region |
| 71 | 76 | [Lethal armour](../../../DQReference/monsters/lethal_armour.json) | キラーアーマー | 132 | 112 | 15 | 140 | 310 | 106 | 656 | 23 | None | Fifer's Spire; Manoza region |
| 93 | 77 | [Minidemon](../../../DQReference/monsters/minidemon.json) | ミニデーモン | 135 | 128 | 72 | 151 | 225 | 77 | 614 | 21 | None | Ghost Ship; Maw of the Necrogond |
| 108 | 78 | [Muddy hand](../../../DQReference/monsters/muddy_hand.json) | マドハンド | 138 | 112 | 19 | 161 | 240 | 143 | 912 | 17 | None | Tantegel region; Kol region |
| 70 | 79 | [Hades' condor](../../../DQReference/monsters/hades_condor.json) | ヘルコンドル | 138 | 160 | 84 | 119 | 168 | 86 | 739 | 36 | Floating | Fifer's Spire; Persistence region |
| 64 | 80 | [Ethereal serpent](../../../DQReference/monsters/ethereal_serpent.json) | スカイドラゴン | 139 | 168 | 29 | 124 | 179 | 58 | 1350 | 72 | Dragon & Floating | Tower of Transcendence; Mur region |
| 90 | 81 | [Skeleton swordsman](../../../DQReference/monsters/skeleton_swordsman_recurring.json) | がいこつけんし | 147 | 140 | 54 | 164 | 182 | 106 | 1092 | 28 | Undead | Manoza Cave; Ghost Ship |
| 97 | 82 | [Freezing fog](../../../DQReference/monsters/freezing_fog.json) | フロストギズモ | 149 | 128 | 54 | 163 | 244 | 147 | 920 | 21 | Floating | Near Mt. Necrogond; Maw of the Necrogond |
| 56 | 83 | [Wyrtle](../../../DQReference/monsters/wyrtle.json) | ガメゴン | 149 | 159 | 30 | 116 | 360 | 95 | 736 | 37 | Dragon | Manoza Cave |
| 100 | 84 | [Silhouette](../../../DQReference/monsters/silhouette.json) | ホロゴースト | 153 | 136 | 60 | 167 | 262 | 126 | 980 | 18 | Floating | Maw of the Necrogond |
| 81 | 85 | [Magmalice](../../../DQReference/monsters/magmalice.json) | ようがんまじん | 154 | 188 | 38 | 135 | 190 | 70 | 698 | 11 | None | Orochi's Lair |
| 37 | 86 | [Cannibox](../../../DQReference/monsters/cannibox.json) | ひとくいばこ | 155 | 220 | 35 | 110 | 160 | 73 | 1212 | 92 | None | Pyramid |
| 94 | 87 | [Elysium bird](../../../DQReference/monsters/elysium_bird.json) | ごくらくちょう | 156 | 144 | 60 | 164 | 242 | 132 | 1247 | 33 | Floating | Near Baramos's Lair; Near the Castle of the Dragon Queen |
| 119 | 88 | [Hocus chimaera](../../../DQReference/monsters/hocus_chimaera.json) | メイジキメラ | 158 | 160 | 159 | 136 | 224 | 159 | 421 | 22 | Beast & Floating | Rimuldar region; Tower of Rubiss |
| 51 | 89 | [King squid](../../../DQReference/monsters/king_squid.json) | だいおうイカ | 160 | 216 | 23 | 134 | 192 | 50 | 832 | 118 | None | The sea |
| 87 | 90 | [Smackanape](../../../DQReference/monsters/smackanape.json) | コング | 160 | 172 | 45 | 147 | 212 | 110 | 620 | 24 | Beast | Manoza region; Near the Pirates' Den |
| 70 | 91 | [Hoodlum](../../../DQReference/monsters/hoodlum.json) | エリミネーター | 162 | 192 | 18 | 148 | 170 | 86 | 530 | 30 | Humanoid | Fifer's Spire |
| 102 | 92 | [Leger-de-man](../../../DQReference/monsters/leger_de_man.json) | エビルマージ | 168 | 152 | 765 | 179 | 288 | 137 | 1206 | 38 | None | Baramos' Lair |
| 72 | 93 | [Voodoogooder](../../../DQReference/monsters/voodoogooder.json) | ゾンビマスター | 171 | 192 | 60 | 167 | 168 | 102 | 874 | 29 | Undead | Manoza Cave; Manoza region |
| 75 | 94 | [Heavy hood](../../../DQReference/monsters/heavy_hood.json) | デスストーカー | 177 | 184 | 20 | 171 | 242 | 116 | 1176 | 51 | Humanoid | Near the Shrine of the Dwarf |
| 88 | 95 | [Ursa major](../../../DQReference/monsters/ursa_major.json) | グリズリー | 187 | 196 | 28 | 182 | 252 | 121 | 986 | 45 | Beast | Manoza region; Near the Shrine of the Dwarf |
| 91 | 96 | [Firn fiend](../../../DQReference/monsters/firn_fiend.json) | ひょうがまじん | 193 | 244 | 48 | 141 | 276 | 105 | 880 | 31 | None | Grimland; Rimland region |
| 95 | 97 | [Wyrtoise](../../../DQReference/monsters/wyrtoise.json) | ガメゴンロード | 196 | 192 | 45 | 177 | 388 | 148 | 1307 | 42 | Dragon | Maw of the Necrogond; Near Baramos's Lair |
| 101 | 98 | [Infanticore](../../../DQReference/monsters/infanticore.json) | ライオンヘッド | 197 | 184 | 90 | 223 | 284 | 132 | 1287 | 39 | Beast | Maw of the Necrogond; Baramos' Lair |
| 92 | 99 | [Boreal serpent](../../../DQReference/monsters/boreal_serpent.json) | スノードラゴン | 197 | 216 | 34 | 181 | 248 | 130 | 1602 | 57 | Dragon & Floating | Grimland; Near Baramos's Lair |
| 99 | 100 | [Armful](../../../DQReference/monsters/armful.json) | じごくのきし | 203 | 206 | 22 | 202 | 272 | 140 | 1196 | 31 | Undead | Maw of the Necrogond; Baramos's Lair |
| 115 | 101 | [Umbra](../../../DQReference/monsters/umbra.json) | まおうのかげ | 203 | 208 | 90 | 187 | 318 | 148 | 1886 | 38 | Floating | Damdara region; Tower of Rubiss |
| 110 | 102 | [Hocus-poker](../../../DQReference/monsters/hocus_poker.json) | アークマージ | 209 | 208 | 300 | 197 | 311 | 175 | 2368 | 43 | None | Talontear Tunnel; Zoma's Citadel |
| 111 | 103 | [Flying flayer](../../../DQReference/monsters/flying_flayer.json) | サタンパピー | 217 | 200 | 144 | 240 | 314 | 170 | 2470 | 36 | None | Talontear Tunnel; Tower of Rubiss |
| 117 | 104 | [Troobloovoodoo](../../../DQReference/monsters/troobloovoodoo.json) | マクロベータ | 227 | 240 | 765 | 214 | 308 | 154 | 2216 | 27 | Undead | Damdara region; Near Zoma's Citadel |
| 124 | 105 | [Soaring scourger](../../../DQReference/monsters/soaring_scourger.json) | バルログ | 230 | 209 | 63 | 260 | 320 | 187 | 2409 | 44 | None | Zoma's Citadel; Cloudsgate Citadel |
| 109 | 106 | [Ghoul](../../../DQReference/monsters/ghoul.json) | グール | 233 | 272 | 26 | 235 | 262 | 93 | 1873 | 29 | Undead | Tantegel region; Kol region |
| 57 | 107 | [Squidzilla](../../../DQReference/monsters/squidzilla.json) | テンタクルス | 239 | 320 | 17 | 174 | 260 | 132 | 2162 | 246 | None | The sea |
| 120 | 108 | [Manticore](../../../DQReference/monsters/manticore.json) | ラゴンヌ | 240 | 224 | 72 | 270 | 321 | 178 | 2653 | 38 | Beast | Tower of Rubiss |
| 114 | 109 | [Ursa mega](../../../DQReference/monsters/ursa_mega.json) | ダースリカント | 249 | 240 | 16 | 274 | 331 | 166 | 2202 | 34 | Beast | Craggy Cave; Kol region; Rimuldar region; Tower of Rubiss |
| 80 | 110 | [Mimic](../../../DQReference/monsters/mimic.json) | ミミック | 260 | 384 | 50 | 152 | 288 | 170 | 2180 | 47 | None | Gaia's Navel; Manoza Cave |
| 103 | 111 | [Living statue](../../../DQReference/monsters/living_statue_recurring.json) | うごくせきぞう | 261 | 312 | 14 | 242 | 282 | 122 | 1992 | 26 | None | Baramos' Lair |
| 104 | 112 | [Merking](../../../DQReference/monsters/merking.json) | キングマーマン | 263 | 292 | 36 | 253 | 309 | 151 | 2146 | 51 | Beast & Floating | Sea of Alefgard; Cloudsgate Citadel 3 |
| 96 | 113 | [Troll](../../../DQReference/monsters/troll.json) | トロル | 276 | 400 | 25 | 212 | 220 | 121 | 1151 | 29 | None | Near Mt. Necrogond; Maw of the Necrogond |
| 118 | 114 | [Skelegon](../../../DQReference/monsters/skelegon.json) | スカルゴン | 278 | 320 | 42 | 259 | 336 | 143 | 2340 | 41 | Dragon & Undead | Damdara region; Kol region |
| 112 | 115 | [Hydra](../../../DQReference/monsters/hydra.json) | ヒドラ | 283 | 320 | 26 | 258 | 366 | 156 | 3222 | 25 | Dragon | Talontear Tunnel; Near Zoma's Citadel |
| 76 | 116 | [Rockbomb](../../../DQReference/monsters/rockbomb.json) | ばくだんいわ | 285 | 700 | 12 | 106 | 220 | 80 | 1023 | 13 | None | Near the Shrine of the Dwarf |
| 106 | 117 | [Infernal serpent](../../../DQReference/monsters/infernal_serpent.json) | サラマンダー | 288 | 320 | 31 | 270 | 346 | 170 | 3102 | 86 | Dragon & Floating | Tantegel region; Talontear Tunnel; Tower of Rubiss; Zoma'... |
| 122 | 118 | [Green dragon](../../../DQReference/monsters/green_dragon.json) | ドラゴン | 290 | 309 | 34 | 292 | 358 | 167 | 2724 | 30 | Dragon | Tower of Rubiss; Zoma's Citadel; Cloudsgate Citadel 3 |
| 121 | 119 | [Gold digger](../../../DQReference/monsters/gold_digger.json) | ゴールドマン | 298 | 336 | 63 | 284 | 378 | 148 | 737 | 3072 | None | Rimuldar region; Zoma's Citadel; Cloudsgate Citadel 3 |
| 126 | 120 | [Franticore](../../../DQReference/monsters/franticore.json) | マントゴーア | 312 | 358 | 150 | 289 | 338 | 184 | 2766 | 48 | Beast | Zoma's Citadel; Cloudsgate Citadel |
| 113 | 121 | [Great troll](../../../DQReference/monsters/great_troll.json) | トロルキング | 320 | 400 | 81 | 278 | 310 | 164 | 3310 | 49 | None | Talontear Tunnel; Near Zoma's Citadel |
| 127 | 122 | [One-man army](../../../DQReference/monsters/one_man_army.json) | ソードイド | 324 | 381 | 93 | 285 | 382 | 180 | 2850 | 57 | Undead | Zoma's Citadel |
| 130 | 123 | [King crab](../../../DQReference/monsters/king_crab.json) | キラークラブ | 339 | 330 | 255 | 301 | 804 | 233 | 3245 | 54 | None | Cloudsgate Citadel (Maw of the Necrogond section) |
| 123 | 124 | [Stone guardian](../../../DQReference/monsters/stone_guardian.json) | だいまじん | 395 | 560 | 27 | 310 | 374 | 150 | 4018 | 281 | None | Zoma's Citadel |
| 105 | 125 | [Tentacular](../../../DQReference/monsters/tentacular.json) | クラーゴン | 415 | 720 | 17 | 265 | 318 | 133 | 3596 | 324 | None | Sea of Alefgard |
| 125 | 126 | [Dragon zombie](../../../DQReference/monsters/dragon_zombie.json) | ドラゴンゾンビ | 426 | 660 | 49 | 311 | 326 | 160 | 3136 | 21 | Dragon & Undead | Zoma's Citadel; Cloudsgate Citadel |
| 129 | 127 | [Abracadabrer](../../../DQReference/monsters/abracadabrer.json) | デビルウィザード | 432 | 580 | 345 | 305 | 508 | 239 | 3405 | 67 | None | Cloudsgate Citadel 3 |
| 134 | 128 | [Phoenix](../../../DQReference/monsters/phoenix.json) | ほうおう | 433 | 520 | 255 | 341 | 568 | 272 | 3819 | 72 | Floating | Cloudsgate Citadel 3; Temple of Trials |
| 132 | 129 | [Grievous bodily arm](../../../DQReference/monsters/grievous_bodily_arm.json) | デーモンソード | 497 | 740 | 71 | 310 | 571 | 245 | 3938 | 70 | Undead | Cloudsgate Citadel 3 |
| 136 | 130 | [Golden gloom](../../../DQReference/monsters/golden_gloom.json) | ダースギズモ | 552 | 767 | 120 | 382 | 510 | 345 | 5056 | 86 | Floating | Temple of Trials |
| 137 | 131 | [Iron knight](../../../DQReference/monsters/iron_knight.json) | アイアンナイト | 612 | 824 | 60 | 410 | 780 | 360 | 5379 | 102 | None | Temple of Trials |
| 131 | 132 | [Terror troll](../../../DQReference/monsters/terror_troll.json) | ダークトロル | 646 | 1300 | 32 | 315 | 495 | 220 | 4819 | 85 | None | Cloudsgate Citadel 3 |
| 135 | 133 | [Great keeper](../../../DQReference/monsters/great_keeper.json) | てんのもんばん | 661 | 1200 | 60 | 355 | 696 | 205 | 4913 | 47 | None | Cloudsgate Citadel 3 |
| 139 | 134 | [Ursa argentum](../../../DQReference/monsters/ursa_argentum.json) | シルバーベア | 679 | 1120 | 67 | 426 | 540 | 285 | 4075 | 117 | Beast | Temple of Trials |
| 133 | 135 | [Baramonster](../../../DQReference/monsters/baramonster.json) | バラモスエビル | 690 | 1360 | 450 | 328 | 572 | 259 | 5939 | 242 | None | Cloudsgate Citadel 3; Temple of Trials |
| 143 | 136 | [Blue dragon](../../../DQReference/monsters/blue_dragon.json) | キースドラゴン | 751 | 1320 | 67 | 454 | 510 | 300 | 7224 | 166 | Dragon | Temple of Trials |
| 142 | 137 | [Artcicore](../../../DQReference/monsters/arcticore.json) | ホワイトライオン | 756 | 1280 | 100 | 450 | 472 | 415 | 6020 | 122 | Beast | Temple of Trials |
| 144 | 138 | [Dread dragon](../../../DQReference/monsters/dread_dragon.json) | ダースドラゴン | 860 | 1680 | 89 | 443 | 578 | 330 | 7335 | 198 | Dragon | Temple of Trials |
| 140 | 139 | [Steely statue](../../../DQReference/monsters/steely_statue.json) | はがねのきょぞう | 945 | 2020 | 35 | 492 | 790 | 180 | 6595 | 187 | None | Temple of Trials |
| 138 | 140 | [Pandora's box](../../../DQReference/monsters/pandora_s_box.json) | パンドラボックス | 1389 | 3600 | 360 | 482 | 712 | 555 | 10320 | 1976 | None | Temple of Trials |

## 2. 頭目，依強度（20）

| # | 序 | 名稱 | 日文 | 強度 | HP | MP | 攻擊 | 防禦 | 敏捷 | 經驗 | 金幣 | 系 | 出現地 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 146 | 1 | [Robbin' 'Oodlum (first fight)](../../../DQReference/monsters/robbin_oodlum.json) | カンダタこぶん | 73 | 106 | 10 | 51 | 70 | 35 | 400 | 159 | None | Skyfell Tower |
| 147 | 2 | [Kylla](../../../DQReference/monsters/kylla.json) | マミーズアイ | 145 | 314 | 240 | 70 | 97 | 41 | 2800 | 32 | Floating | Pyramid |
| 146 | 3 | [Robbin' 'Oodlum (second fight)](../../../DQReference/monsters/robbin_oodlum.json) | カンダタこぶん | 153 | 256 | 60 | 88 | 182 | 52 | 1244 | 181 | None | Kidnapper's Cave |
| 151 | 4 | [Madvlad](../../../DQReference/monsters/madvlad.json) | リリアック | 162 | 176 | 360 | 126 | 188 | 195 | 2760 | 755 | Floating | Gia's Navel |
| 145 | 5 | [RobbinOod (first battle)](../../../DQReference/monsters/robbin_ood.json) | カンダタ | 172 | 510 | 0 | 70 | 64 | 30 | 2228 | 294 | Humanoid | Skyfell Tower |
| 149 | 6 | [Phantasm](../../../DQReference/monsters/phantasm.json) | ファントム | 196 | 340 | 230 | 108 | 198 | 74 | 1060 | 32 | Floating | Theddon, at night |
| 150 | 7 | [Dying fire](../../../DQReference/monsters/dying_fire.json) | よみのばんにん | 261 | 559 | 180 | 125 | 176 | 79 | 1990 | 145 | None | Theddon, at night |
| 148 | 8 | [Ripper of the Rift](../../../DQReference/monsters/ripper_of_the_rift.json) | ナイルのあくま | 273 | 880 | 110 | 86 | 112 | 62 | 12520 | 430 | None | Pyramid |
| 145 | 9 | [RobbinOod (second fight)](../../../DQReference/monsters/robbin_ood.json) | カンダタ | 349 | 1120 | 0 | 123 | 156 | 53 | 9600 | 543 | Humanoid | Kidnapper's Cave |
| 151 | 10 | [Chiromancer](../../../DQReference/monsters/chiromancer.json) | ウォーロック | 354 | 940 | 710 | 124 | 224 | 99 | 4960 | 1546 | None | Gaia's Navel |
| 157 | 11 | [Ashdemon](../../../DQReference/monsters/ashdemon.json) | デーモンアミゴ | 522 | 1010 | 999 | 272 | 354 | 202 | 3110 | 290 | None | Tower of Rubiss |
| 153 | 12 | [Orochi (first fight)](../../../DQReference/monsters/orochi.json) | やまたのおろち | 548 | 2300 | 24 | 134 | 198 | 80 | 21200 | 0 | Dragon | Orochi's Lair |
| 153 | 13 | [Orochi II](../../../DQReference/monsters/orochi.json) | やまたのおろち | 678 | 3300 | 36 | 142 | 198 | 92 | 58800 | 3656 | Dragon | Orochi's Lair |
| 155 | 14 | [Garboyle](../../../DQReference/monsters/garboyle.json) | レヴナント | 1047 | 5200 | 424 | 213 | 320 | 134 | 97200 | 7260 | None | Mt. Necrogond |
| 154 | 15 | [Boss troll (pretender to the throne)](../../../DQReference/monsters/boss_troll.json) | ボストロール | 1073 | 5500 | 255 | 226 | 290 | 120 | 87200 | 6559 | None | Manoza |
| 160 | 16 | [Bones of Baramos](../../../DQReference/monsters/bones_of_baramos.json) | バラモスゾンビ | 1094 | 2960 | 97 | 545 | 392 | 171 | 114400 | 0 | None | Zoma's Citadel |
| 159 | 17 | [Soul of Baramos (first fight)](../../../DQReference/monsters/soul_of_baramos.json) | バラモスブロス | 1096 | 4300 | 500 | 310 | 340 | 168 | 54000 | 0 | None | Tower of Rubiss |
| 159 | 18 | [Soul of Baramos (second fight)](../../../DQReference/monsters/soul_of_baramos.json) | バラモスブロス | 1311 | 6100 | 920 | 310 | 340 | 175 | 108000 | 0 | None | Zoma's Citadel |
| 158 | 19 | [King Hydra](../../../DQReference/monsters/king_hydra.json) | キングヒドラ | 1396 | 5800 | 660 | 393 | 384 | 184 | 97600 | 0 | Dragon | Zoma's Citadel; Cloudsgate Citadel 3 |
| 162 | 20 | [Xenlon](../../../DQReference/monsters/xenlon.json) | しんりゅう | 3326 | 22700 | 999 | 542 | 677 | 255 | 41204 | 7 | Dragon & Floating | Citadel Tower |

## 3. 不放進曲線的（5）

金屬系（HP 極低、經驗極高：是獎勵，不是強度的一階）與不給經驗的頭目。

| # | 序 | 名稱 | 日文 | 強度 | HP | MP | 攻擊 | 防禦 | 敏捷 | 經驗 | 金幣 | 系 | 出現地 | 原因 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 60 | 1 | [Metal slime](../../../DQReference/monsters/metal_slime.json) | メタルスライム | 22 | 4 | 12 | 40 | 1536 | 316 | 4140 | 6 | Metal | Tower of Transcendence; Orochi's Lair  metal |
| 69 | 2 | [Liquid metal slime](../../../DQReference/monsters/liquid_metal_slime.json) | はぐれメタル | 32 | 6 | 255 | 55 | 1536 | 636 | 49848 | 17 | Metal | Near Fifer's Spire; Maw of the Necrogond; Baramos' Lair; ...  metal |
| 128 | 3 | [Metal chimaera](../../../DQReference/monsters/metal_chimaera.json) | メタルキメラ | 298 | 240 | 222 | 307 | 861 | 281 | 7602 | 26 | Metal, Beast, & Floating | Cloudsgate Citadel (pyramid section)  metal |
| 141 | 4 | [Hardy hand](../../../DQReference/monsters/hardy_hand.json) | メタルハンド | 369 | 320 | 42 | 394 | 901 | 255 | 3200 | 18 | Metal | Temple of Trials  metal |
| 163 | 5 | [Grand Dragon](../../../DQReference/monsters/grand_dragon.json) | グランドラゴーン | 5246 | 33866 | 888 | 888 | 818 | 619 | 0 | 39373 | Dragon | Temple of Trials  no EXP |

## 4. 我們塔裡的怪物，依遇到的順序（104）

目前的數值（assets/data/enemies.json，由 `tools/balance/apply_dq3_curve.py` 寫入）。「DQ3 位置」：它的數值落在哪兩列 DQ3 之間（第 1、2 節）。「Lv」：設計玩家（普通 Average）平滑攻略中第一次遇到時的主角等級（docs/gameplay/balance/expected_run.html）。

| 順序 | 怪物 | 類型 | 首見 | DQ3 位置 | HP | 攻擊 | 防禦 | 經驗 | 金幣 | Lv |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 暗影蝙蝠 Shadow Bat (`bat`) | 一般 | F01 | Slime / She-slime | 8 | 9 | 5 | 4 | 1 | 1 |
| 2 | 蘑菇仔 Capling (`capling`) | 一般 | F01 | She-slime / Bunicorn | 10 | 15 | 24 | 8 | 1 | 1 |
| 3 | 苔蘚球 Mossling (`mossling`) | 一般 | F01 | Stark raven / Batterfly | 13 | 16 | 26 | 6 | 1 | 1 |
| 4 | 蜂巢熊 Hivebear (`hivebear`) | 頭目 | F01 | Robbin' 'Oodlum (first fight) (scaled to F01) | 22 | 14 | 19 | 26 | 3 | 2 |
| 5 | 嗡嗡蜂 Buzzlet (`buzzlet`) | 一般 | F02 | Antnibbler / Bubble slime | 14 | 18 | 34 | 16 | 1 | 3 |
| 6 | 芽苗小鬼 Sprout Imp (`sprout_imp`) | 一般 | F02 | Toady / Waspion | 18 | 23 | 35 | 17 | 1 | 3 |
| 7 | 蕈菇巨像 Fungolem (`fungolem`) | 頭目 | F02 | Robbin' 'Oodlum (first fight) (scaled to F02) | 28 | 18 | 26 | 53 | 5 | 3 |
| 8 | 莓果塔塔 Tartling (`tartling`) | 一般 | F03 | Healslime / Prestidigitator | 28 | 22 | 39 | 23 | 1 | 4 |
| 9 | 毒蕈怪 Toadstool (`toadstool`) | 一般 | F03 | Spiked hare / Antgobbler | 31 | 28 | 46 | 18 | 1 | 4 |
| 10 | 晶岩龜 Cragtortle (`cragtortle`) | 頭目 | F03 | Robbin' 'Oodlum (first fight) (scaled to F03) | 52 | 24 | 41 | 82 | 8 | 5 |
| 11 | 暴躁小熊 Bear Cub (`bear_cub`) | 一般 | F04 | Toxic toad / Crabid | 39 | 34 | 58 | 26 | 1 | 5 |
| 12 | 泡泡水母 Bubbloon (`bubbloon`) | 一般 | F04 | Scornet / Killerpillar | 39 | 40 | 56 | 40 | 1 | 5 |
| 13 | 魔典牛 Grimoox (`grimoox`) | 頭目 | F04 | Robbin' 'Oodlum (first fight) (scaled to F04) | 75 | 34 | 53 | 129 | 12 | 6 |
| 14 | 圍巾企鵝 Mittenpip (`mittenpip`) | 一般 | F05 | Vladdy / Shade | 42 | 38 | 64 | 47 | 1 | 6 |
| 15 | 藤蔓蛇 Vine Snake (`vine_snake`) | 一般 | F05 | Putrefido / Betterfly | 46 | 42 | 62 | 53 | 1 | 6 |
| 16 | 齒顎哨兵 Gearjaw Sentinel (`gearjaw`) | 頭目 | F05 | Robbin' 'Oodlum (first fight) (scaled to F05) | 90 | 41 | 64 | 182 | 18 | 7 |
| 17 | 骷髏貓 Bonekit (`bonekit`) | 一般 | F06 | Betterfly / Funghoul | 48 | 44 | 62 | 57 | 1 | 7 |
| 18 | 惡作劇妖精 Trickster Pixie (`pixie`) | 一般 | F06 | Cumaulus / Raven lunatic | 48 | 45 | 63 | 101 | 1 | 7 |
| 19 | 爐火狐 Hearthound (`hearthound`) | 頭目 | F06 | Robbin' 'Oodlum (first fight) (scaled to F06) | 98 | 46 | 65 | 296 | 20 | 8 |
| 20 | 史萊姆 Slime (`slime`) | 一般 | F07 | Morphean mushroom / Restless armour | 54 | 53 | 77 | 119 | 2 | 8 |
| 21 | 史萊姆王 The Slime King (`slime_king`) | 頭目 | F07 | Robbin' 'Oodlum (first fight) / Kylla | 106 | 51 | 70 | 400 | 24 | 9 |
| 22 | 森林狼 Forest Wolf (`forest_wolf`) | 一般 | F08 | Vampire cat / Drac the Vlad | 60 | 56 | 69 | 116 | 1 | 9 |
| 23 | 雷雲羊 Stormlet (`stormlet`) | 一般 | F08 | Illerpillar / Bullmustiff | 61 | 56 | 68 | 110 | 2 | 9 |
| 24 | 冰晶熊 Glacibear (`glacibear`) | 頭目 | F08 | Robbin' 'Oodlum (first fight) / Kylla | 182 | 60 | 82 | 1058 | 11 | 10 |
| 25 | 荊棘野豬 Thorn Boar (`thorn_boar`) | 一般 | F09 | Shell slime / Bag o' laughs | 39 | 75 | 163 | 115 | 5 | 10 |
| 26 | 書頁蝙蝠 Tomebat (`tomebat`) | 一般 | F09 | Mummy boy / Crabber dabber doo | 60 | 71 | 100 | 117 | 2 | 10 |
| 27 | 蒙面竊賊貓 Masked Cutpurse (`masked_cutpurse`) | 頭目 | F09 | RobbinOod (first battle) / Robbin' 'Oodlum (second fight) | 240 | 82 | 110 | 702 | 108 | 10 |
| 28 | 星辰梟法師 Astrowl (`astrowl`) | 頭目 | F09 | RobbinOod (first battle) / Robbin' 'Oodlum (second fight) | 510 | 68 | 64 | 2228 | 44 | 11 |
| 29 | 角甲蟲 Horn Beetle (`horn_beetle`) | 一般 | F10 | Grillerpillar / Jackanape | 70 | 66 | 94 | 143 | 2 | 11 |
| 30 | 夜影貓 Murkitten (`murkitten`) | 一般 | F10 | Lump wizard / Mummy | 70 | 71 | 99 | 185 | 2 | 11 |
| 31 | 荊幕騎士 Thornveil Knight (`thornveil`) | 頭目 | F10 | RobbinOod (first battle) / Robbin' 'Oodlum (second fight) | 429 | 74 | 83 | 1926 | 39 | 12 |
| 32 | 森林盜賊 Forest Bandit (`bandit`) | 一般 | F11 | Overtoad / Seaslime | 68 | 76 | 96 | 150 | 2 | 12 |
| 33 | 沙帷先知 Dune Seer (`dune_seer`) | 頭目 | F11 | RobbinOod (first battle) / Robbin' 'Oodlum (second fight) | 280 | 76 | 103 | 858 | 132 | 12 |
| 34 | 狗頭人斥候 Kobold Scout (`kobold`) | 一般 | F12 | Seaslime / Mushroom mage | 74 | 75 | 141 | 219 | 2 | 13 |
| 35 | 赤洞蝙蝠 Red Cave Bat (`red_bat`) | 一般 | F13 | Hell niño / Man o' War | 65 | 99 | 141 | 296 | 2 | 13 |
| 36 | 蝠群之母 The Bat Matron (`bat_matron`) | 頭目 | F14 | Ripper of the Rift / Phantasm | 751 | 69 | 123 | 8296 | 41 | 13 |
| 37 | 岩殼蟹 Rock Crab (`rock_crab`) | 一般 | F15 | Rumble bee / Lump mage | 80 | 79 | 146 | 300 | 2 | 15 |
| 38 | 石巨人 Stone Golem (`golem`) | 頭目 | F15 | Ripper of the Rift / Phantasm | 641 | 93 | 135 | 5498 | 27 | 15 |
| 39 | 咒鬚術士 Hexwhisker (`hexwhisker`) | 頭目 | F15 | Ripper of the Rift / Phantasm | 641 | 93 | 135 | 5498 | 27 | 16 |
| 40 | 鼴鼠礦工 Mole Miner (`mole_miner`) | 一般 | F16 | Rottenweiler / Catula | 90 | 92 | 131 | 257 | 2 | 16 |
| 41 | 夜之幻影騎士 Night Mirage (`night_mirage`) | 頭目 | F16 | Ripper of the Rift / Phantasm | 360 | 106 | 144 | 1542 | 192 | 16 |
| 42 | 寶石史萊姆 Gem Slime (`gem_slime`) | 一般 | F17 | Dread admiral / Merman | 85 | 97 | 139 | 341 | 2 | 17 |
| 43 | 水晶蜘蛛 Crystal Spider (`crystal_spider`) | 一般 | F18 | Antguzzler / Ram raider | 94 | 96 | 137 | 311 | 2 | 17 |
| 44 | 石鱗蜥蜴 Stone Lizard (`stone_lizard`) | 一般 | F19 | Crone / Chimaera | 83 | 112 | 168 | 330 | 2 | 18 |
| 45 | 千牙供奉獸 Tithemaw (`tithemaw`) | 頭目 | F19 | Phantasm / Madvlad | 376 | 110 | 151 | 1866 | 228 | 18 |
| 46 | 洞穴巨魔 Cave Troll (`cave_troll`) | 一般 | F20 | Cureslime / Beakon | 95 | 113 | 161 | 314 | 3 | 18 |
| 47 | 碎岩巨鬼 Cragmaul (`cragmaul`) | 頭目 | F20 | Phantasm / Madvlad | 305 | 111 | 196 | 1243 | 8 | 19 |
| 48 | 墓穴巨鼠 Grave Rat (`grave_rat`) | 一般 | F22 | Lump shaman / Hoodie | 198 | 100 | 160 | 402 | 4 | 20 |
| 49 | 骷髏兵 Skeleton Soldier (`skeleton`) | 一般 | F22 | Handsome crab / Imp | 184 | 116 | 251 | 525 | 4 | 20 |
| 50 | 螢光蠕蟲 Glow Worm (`glow_worm`) | 一般 | F23 | Weaken beakon / Walking corpse | 218 | 107 | 171 | 417 | 3 | 20 |
| 51 | 殭屍 Zombie (`zombie`) | 一般 | F24 | Walking corpse / Belisha beakon | 196 | 117 | 181 | 605 | 4 | 20 |
| 52 | 鏽顎守門者 Rustjaw Warden (`rustjaw_warden`) | 頭目 | F24 | Phantasm / Madvlad | 436 | 123 | 188 | 2502 | 288 | 20 |
| 53 | 木乃伊 Mummy (`mummy`) | 一般 | F25 | Vladiator / Infernal armour | 192 | 126 | 237 | 516 | 3 | 21 |
| 54 | 貪寶獸 Hoardmaw (`hoardmaw`) | 頭目 | F25 | Chiromancer / Orochi (first fight) | 940 | 102 | 224 | 4960 | 230 | 21 |
| 55 | 骸骨弓手 Bone Archer (`bone_archer`) | 一般 | F26 | Garuda / Whackanape | 234 | 109 | 167 | 370 | 3 | 21 |
| 56 | 食屍鬼 Ghoul (`ghoul`) | 一般 | F27 | Mermainiac / Rampage | 220 | 123 | 168 | 524 | 3 | 21 |
| 57 | 骸骨學者 The Skeleton Scholar (`skeleton_scholar_boss`) | 頭目 | F28 | Chiromancer / Orochi (first fight) | 1839 | 93 | 198 | 14744 | 57 | 21 |
| 58 | 幽魂少女 Ghost Maiden (`ghost_maiden`) | 一般 | F29 | Crone ranger / Shadow | 230 | 108 | 217 | 655 | 3 | 22 |
| 59 | 怨靈 Wraith (`wraith`) | 一般 | F29 | Goodybag / Battering ram | 204 | 152 | 295 | 95 | 17 | 22 |
| 60 | 吸血蝙蝠 Vampire Bat (`vampire_bat`) | 一般 | F30 | Heedoo voodoo / Toxic zombie | 141 | 124 | 167 | 514 | 4 | 22 |
| 61 | 神殿守衛 The Sanctum Warden (`sanctum_warden`) | 頭目 | F30 | Orochi II / Garboyle | 3248 | 97 | 0 | 60804 | 569 | 23 |
| 62 | 暗影刺客 Shadow Assassin (`shadow_assassin`) | 一般 | F31 | Ursa minor / Lethal armour | 276 | 128 | 183 | 711 | 4 | 25 |
| 63 | 篡位巨鎚王 Usurper Maul (`usurper_maul`) | 頭目 | F31 | Orochi II / Garboyle | 552 | 147 | 201 | 4266 | 372 | 25 |
| 64 | 報喪女妖 Banshee (`banshee`) | 一般 | F32 | Minidemon / Muddy hand | 250 | 153 | 227 | 655 | 3 | 26 |
| 65 | 骷髏騎士 Skull Knight (`skull_knight`) | 一般 | F33 | Hades' condor / Ethereal serpent | 322 | 119 | 169 | 770 | 6 | 26 |
| 66 | 巫師王沃卡司 Vorkath, the Sorcerer King (`vorkath_king`) | 頭目 | F33 | Orochi II / Garboyle | 3725 | 118 | 198 | 67234 | 653 | 26 |
| 67 | 巫妖學徒 Lich Apprentice (`lich`) | 一般 | F34 | Ethereal serpent / Skeleton swordsman | 282 | 163 | 182 | 1098 | 4 | 27 |
| 68 | 怨靈詩班 The Wraith Choir (`wraith_choir`) | 頭目 | F35 | Orochi II / Garboyle | 3958 | 114 | 240 | 71894 | 715 | 27 |
| 69 | 火蜥蜴 Fire Salamander (`salamander`) | 一般 | F36 | Freezing fog / Wyrtle | 310 | 121 | 343 | 757 | 5 | 28 |
| 70 | 熔岩史萊姆 Magma Slime (`magma_slime`) | 一般 | F37 | Silhouette / Magmalice | 350 | 141 | 204 | 752 | 2 | 28 |
| 71 | 火焰小鬼 Fire Imp (`fire_imp`) | 一般 | F38 | Cannibox / Elysium bird | 330 | 145 | 212 | 1236 | 7 | 28 |
| 72 | 餘燼狼 Ember Wolf (`ember_wolf`) | 一般 | F39 | Hocus chimaera / King squid | 382 | 135 | 205 | 629 | 9 | 29 |
| 73 | 熔岩魔像 Lava Golem (`lava_golem`) | 一般 | F40 | Smackanape / Hoodlum | 364 | 147 | 190 | 574 | 4 | 29 |
| 74 | 火焰精靈 Flame Spirit (`flame_spirit`) | 一般 | F41 | Leger-de-man / Voodoogooder | 334 | 174 | 232 | 1061 | 5 | 30 |
| 75 | 雙生巨像 The Twin Golem (`twin_golem`) | 頭目 | F42 | Orochi II / Garboyle | 4894 | 145 | 300 | 90899 | 985 | 30 |
| 76 | 灰燼甲蟲 Cinder Beetle (`cinder_beetle`) | 一般 | F43 | Heavy hood / Ursa major | 376 | 174 | 245 | 1115 | 7 | 31 |
| 77 | 小惡魔 Imp (`demon`) | 一般 | F43 | Firn fiend / Wyrtoise | 464 | 148 | 296 | 955 | 5 | 31 |
| 78 | 灰燼怨靈 Ash Wraith (`ash_wraith`) | 一般 | F44 | Infanticore / Boreal serpent | 374 | 218 | 280 | 1318 | 6 | 32 |
| 79 | 雛鳳凰 Phoenix Chick (`phoenix_chick`) | 一般 | F45 | Armful / Umbra | 412 | 202 | 273 | 1203 | 5 | 32 |
| 80 | 火焰飛龍 Fire Drake (`fire_drake`) | 一般 | F46 | Umbra / Hocus-poker | 416 | 196 | 312 | 2324 | 6 | 32 |
| 81 | 礦石魔像 Ore Golem (`ore_golem`) | 一般 | F47 | Flying flayer / Troobloovoodoo | 464 | 218 | 309 | 2259 | 4 | 32 |
| 82 | 石像鬼 Gargoyle (`gargoyle`) | 一般 | F48 | Soaring scourger / Ghoul | 506 | 242 | 277 | 2007 | 5 | 33 |
| 83 | 叛徒隊長 The Traitor Captain (`traitor_captain`) | 頭目 | F49 | Boss troll (pretender to the throne) / Ashdemon | 4317 | 205 | 298 | 54162 | 625 | 33 |
| 84 | 冰史萊姆 Ice Slime (`ice_slime`) | 一般 | F50 | Squidzilla / Manticore | 512 | 230 | 297 | 2460 | 11 | 34 |
| 85 | 霜狼 Frost Wolf (`frost_wolf`) | 一般 | F51 | Ursa mega / Mimic | 618 | 200 | 307 | 2190 | 6 | 34 |
| 86 | 企鵝騎士 Penguin Knight (`penguin_knight`) | 一般 | F52 | Living statue / Merking | 606 | 247 | 294 | 2058 | 5 | 35 |
| 87 | 霜之妖精 Frost Fairy (`frost_fairy`) | 一般 | F53 | Troll / Skelegon | 742 | 227 | 254 | 1468 | 5 | 35 |
| 88 | 雪怪 Yeti (`yeti`) | 一般 | F54 | Hydra / Rockbomb | 776 | 207 | 323 | 2428 | 3 | 36 |
| 89 | 冰魔像 Ice Golem (`ice_golem`) | 一般 | F55 | Infernal serpent / Green dragon | 636 | 273 | 348 | 3042 | 11 | 36 |
| 90 | 鐘樓守衛 The Bell Warden (`bell_warden`) | 頭目 | F56 | Ashdemon / Soul of Baramos (first fight) | 1242 | 277 | 352 | 4676 | 37 | 37 |
| 91 | 暴雪貓頭鷹 Blizzard Owl (`blizzard_owl`) | 一般 | F57 | Gold digger / Franticore | 674 | 284 | 376 | 792 | 364 | 37 |
| 92 | 冰之怨靈 Ice Wraith (`ice_wraith`) | 一般 | F58 | Franticore / Great troll | 796 | 278 | 311 | 3286 | 7 | 37 |
| 93 | 冰晶巨蛇 Crystal Serpent (`crystal_serpent`) | 一般 | F59 | One-man army / King crab | 674 | 299 | 726 | 3188 | 8 | 38 |
| 94 | 小長毛象 Mammoth Calf (`mammoth`) | 一般 | F60 | Stone guardian / Tentacular | 1358 | 275 | 330 | 3690 | 47 | 38 |
| 95 | 黑暗法師 Dark Mage (`dark_mage`) | 一般 | F61 | Dragon zombie / Abracadabrer | 1210 | 307 | 439 | 3314 | 7 | 39 |
| 96 | 奇美拉 Chimera (`chimera`) | 一般 | F62 | Phoenix / Grievous bodily arm | 1274 | 323 | 570 | 3887 | 11 | 40 |
| 97 | 心魔・青霄 Qingxiao, the Inner Demon (`inner_qingxiao`) | 頭目 | F63 | Soul of Baramos (second fight) / King Hydra | 5948 | 284 | 361 | 102668 | 0 | 40 |
| 98 | 黑暗騎士 Dark Knight (`dark_knight`) | 一般 | F64 | Golden gloom / Iron knight | 1588 | 395 | 625 | 5208 | 14 | 41 |
| 99 | 惡魔守衛 Demon Guard (`demon_guard`) | 一般 | F65 | Terror troll / Great keeper | 2522 | 330 | 564 | 4855 | 10 | 43 |
| 100 | 牛頭人 Minotaur (`minotaur`) | 一般 | F66 | Ursa argentum / Baramonster | 2368 | 395 | 549 | 4541 | 21 | 44 |
| 101 | 地獄犬 Hellhound (`hellhound`) | 一般 | F67 | Blue dragon / Artcicore | 2624 | 453 | 502 | 6976 | 23 | 45 |
| 102 | 鐵甲食人魔 Armored Ogre (`armored_ogre`) | 一般 | F68 | Dread dragon / Steely statue | 3420 | 447 | 596 | 7261 | 29 | 46 |
| 103 | 惡魔將軍 Demon General (`demon_general`) | 一般 | F69 | Steely statue / Pandora's box | 7200 | 482 | 712 | 10320 | 294 | 46 |
| 104 | Vorkath 沃卡司 Vorkath (`demonlord_vorkath`) | 頭目 | F70 | Xenlon | 22700 | 311 | 381 | 41204 | 1 | 47 |
