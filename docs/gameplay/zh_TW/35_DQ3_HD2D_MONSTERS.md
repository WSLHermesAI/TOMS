# 35 — 勇者鬥惡龍 III HD-2D 怪物，由弱到強

> 英文原文：[35_DQ3_HD2D_MONSTERS.md](../35_DQ3_HD2D_MONSTERS.md)

由 `tools/balance/make_dq3_doc.py` 從 `DQReference` 產生（不要手改）。擁有者要求（docs/gameplay/34，Q185：「HD2D……做成文件，依等級排出怪物」）。我們的怪物只依排名取這些**數值**（docs/gameplay/34 §2），名字、外觀與美術都是我們自己的。

**來源與授權：** Dragon Quest Wiki（經由 `DQReference`），**CC BY-SA 3.0**（<http://creativecommons.org/licenses/by-sa/3.0/>）。每列連到它的檔案，檔案再連到 wiki 頁面。

## 1. 一般怪物，依經驗值（140）

| # | 序 | 名稱 | 日文 | HP | MP | 攻擊 | 防禦 | 敏捷 | 經驗 | 金幣 | 系 | 出現地 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 1 | [Slime](../../../DQReference/monsters/slime.json) | スライム | 8 | 0 | 9 | 5 | 4 | 4 | 2 | None | South Aliahan region. |
| 5 | 2 | [Batterfly](../../../DQReference/monsters/batterfly.json) | じんめんちょう | 13 | 10 | 16 | 27 | 10 | 6 | 1 | Bug & Floating | Dreamer’s Tower; Path of Promise |
| 107 | 3 | [She-slime](../../../DQReference/monsters/she_slime.json) | スライムべス | 8 | 9 | 18 | 21 | 8 | 8 | 3 | None | Tantegel region; Damdara region |
| 3 | 4 | [Bunicorn](../../../DQReference/monsters/bunicorn.json) | いっかくウサギ | 10 | 4 | 15 | 24 | 14 | 8 | 1 | Beast | Aliahan region; Reeve region |
| 2 | 5 | [Stark raven](../../../DQReference/monsters/stark_raven.json) | おおがらす | 12 | 3 | 14 | 23 | 9 | 8 | 2 | Floating | Aliahan region; Promontory Passage |
| 4 | 6 | [Antnibbler](../../../DQReference/monsters/antnibbler.json) | おおありくい | 14 | 6 | 17 | 35 | 8 | 16 | 3 | Beast | Aliahan region; Dreamer's Tower |
| 7 | 7 | [Bubble slime](../../../DQReference/monsters/bubble_slime.json) | バブルスライム | 14 | 7 | 19 | 34 | 19 | 16 | 2 | None | Dreamer’s Tower; Reeve region |
| 9 | 8 | [Waspion](../../../DQReference/monsters/waspion.json) | さそりばち | 18 | 5 | 24 | 33 | 21 | 16 | 2 | Bug & Floating | Dreamer’s Tower; Reeve region |
| 11 | 9 | [Spiked hare](../../../DQReference/monsters/spiked_hare.json) | アルミラージ | 27 | 6 | 27 | 44 | 22 | 16 | 3 | Beast | Reeve region; Path of Promise |
| 98 | 10 | [Goodybag](../../../DQReference/monsters/goodybag.json) | おどるほうせき | 90 | 765 | 164 | 400 | 118 | 19 | 404 | None | Maw of the Necrogond |
| 6 | 11 | [Toady](../../../DQReference/monsters/toady.json) | フロッガー | 18 | 8 | 21 | 38 | 14 | 20 | 3 | None | Dreamer’s Tower; Reeve region |
| 12 | 12 | [Antgobbler](../../../DQReference/monsters/antgobbler.json) | おばけありくい | 37 | 6 | 30 | 48 | 15 | 20 | 4 | Beast | Path of Promise |
| 10 | 13 | [Healslime](../../../DQReference/monsters/healslime.json) | ホイミスライム | 30 | 14 | 20 | 38 | 17 | 22 | 5 | Floating | Reeve region; Asham region |
| 8 | 14 | [Prestidigitator](../../../DQReference/monsters/prestidigitator_dragon_quest_iii.json) | まほうつかい | 27 | 8 | 23 | 40 | 18 | 24 | 5 | None | Dreamer’s Tower; Path of Promise |
| 14 | 15 | [Toxic toad](../../../DQReference/monsters/toxic_toad.json) | ポイズントード | 41 | 8 | 33 | 50 | 20 | 24 | 5 | None | Romaria region; Khoryv region |
| 13 | 16 | [Killerpillar](../../../DQReference/monsters/killerpillar.json) | キャタピラー | 44 | 14 | 38 | 58 | 18 | 28 | 7 | Bug | Path of Promise; Romaria region; Khoryv region |
| 18 | 17 | [Crabid](../../../DQReference/monsters/crabid.json) | ぐんたいガニ | 35 | 8 | 37 | 77 | 23 | 32 | 6 | None | Khoryv region; Skyfell Tower |
| 25 | 18 | [Shade](../../../DQReference/monsters/shade.json) | あやしいかげ | 38 | 20 | 40 | 100 | 33 | 40 | 18 | Floating | Norvik region; Pyramid |
| 35 | 19 | [Bag o' laughs](../../../DQReference/monsters/bag_o_laughs.json) | わらいぶくろ | 50 | 255 | 61 | 100 | 64 | 40 | 121 | None | Pyramid; Kidnapper's Cave |
| 17 | 20 | [Scornet](../../../DQReference/monsters/scornet.json) | キラービー | 37 | 10 | 40 | 56 | 28 | 44 | 5 | Bug & Floating | Romaria region; Khoryv region; Skyfell Tower |
| 15 | 21 | [Vladdy](../../../DQReference/monsters/vladdy.json) | こうもりおとこ | 43 | 10 | 38 | 60 | 25 | 48 | 8 | Floating | Romaria region; Khoryv region; Skyfell Tower |
| 16 | 22 | [Putrefido](../../../DQReference/monsters/putrefido.json) | アニマルゾンビ | 46 | 30 | 42 | 62 | 27 | 52 | 9 | Beast & Zombie | Romaria region; Khoryv region; Norvik region |
| 21 | 23 | [Funghoul](../../../DQReference/monsters/funghoul.json) | おばけキノコ | 48 | 9 | 44 | 62 | 26 | 56 | 7 | None | Skyfell Tower |
| 20 | 24 | [Cumaulus](../../../DQReference/monsters/cumaulus.json) | ギズモ | 50 | 18 | 42 | 60 | 33 | 64 | 5 | Floating | Norvik region; Skyfell Tower |
| 28 | 25 | [Betterfly](../../../DQReference/monsters/betterfly.json) | ひとくいが | 40 | 12 | 54 | 62 | 29 | 72 | 7 | Bug & Floating | Underground Lake; Ibis region |
| 32 | 26 | [Mummy boy](../../../DQReference/monsters/mummy_boy.json) | ミイラおとこ | 60 | 4 | 73 | 80 | 41 | 100 | 8 | Zombie | Ibis region; Pyramid |
| 22 | 27 | [Illerpillar](../../../DQReference/monsters/illerpillar.json) | どくイモムシ | 64 | 12 | 54 | 69 | 25 | 102 | 10 | Bug | Norvik region; Skyfell Tower |
| 26 | 28 | [Morphean mushroom](../../../DQReference/monsters/morphean_mushroom.json) | マタンゴ | 50 | 41 | 53 | 66 | 37 | 106 | 9 | None | Underground Lake; Portoga region |
| 23 | 29 | [Raven lunatic](../../../DQReference/monsters/raven_lunatic.json) | デスフラッター | 48 | 20 | 46 | 64 | 32 | 110 | 10 | Floating | Norvik region; Underground Lake |
| 29 | 30 | [Vampire cat](../../../DQReference/monsters/vampire_cat.json) | キャットフライ | 56 | 10 | 55 | 70 | 41 | 110 | 9 | Beast & Floating | Asham region; Pyramid region |
| 24 | 31 | [Bullmustiff](../../../DQReference/monsters/bullmustiff.json) | バリイドドッグ | 58 | 11 | 58 | 67 | 40 | 116 | 12 | Beast & Zombie | Norvik region; Underground Lake |
| 27 | 32 | [Drac the Vlad](../../../DQReference/monsters/drac_the_vlad.json) | バンパイア | 62 | 12 | 56 | 68 | 26 | 120 | 11 | Floating | Underground Lake; Portoga region |
| 19 | 33 | [Restless armour](../../../DQReference/monsters/restless_armour.json) | さまようよろい | 56 | 14 | 53 | 81 | 34 | 124 | 16 | None | Khoryv region; Skyfell Tower |
| 36 | 34 | [Mummy](../../../DQReference/monsters/mummy.json) | マミー | 73 | 30 | 77 | 87 | 41 | 124 | 9 | Zombie | Pyramid |
| 34 | 35 | [Overtoad](../../../DQReference/monsters/overtoad.json) | だいおうガマ | 70 | 30 | 75 | 88 | 55 | 140 | 16 | None | Pyramid; Jipang region |
| 30 | 36 | [Jackanape](../../../DQReference/monsters/jackanape.json) | あばれザル | 77 | 8 | 69 | 75 | 35 | 140 | 13 | Beast | Asham region |
| 33 | 37 | [Grillerpillar](../../../DQReference/monsters/grillerpillar.json) | かえんムカデ | 68 | 22 | 65 | 102 | 38 | 144 | 14 | Bug | Ibis region; Pyramid region |
| 31 | 38 | [Crabber dabber doo](../../../DQReference/monsters/crabber_dabber_doo.json) | じごくのハサミ | 60 | 30 | 67 | 146 | 36 | 152 | 26 | None | Ibis region; Pyramid region |
| 38 | 39 | [Lump wizard](../../../DQReference/monsters/lump_wizard.json) | ドルイド | 69 | 20 | 70 | 102 | 51 | 202 | 12 | Humanoid | Portoga region |
| 73 | 40 | [Imp](../../../DQReference/monsters/imp.json) | ベビーサタン | 112 | 3 | 101 | 156 | 70 | 212 | 14 | None | Mur region; Gaia's Navel |
| 39 | 41 | [Mushroom mage](../../../DQReference/monsters/mushroom_mage.json) | マージマタンゴ | 74 | 30 | 75 | 140 | 48 | 218 | 12 | None | Baharata region |
| 40 | 42 | [Rumble bee](../../../DQReference/monsters/rumble_bee.json) | ハンターフライ | 73 | 30 | 85 | 153 | 51 | 226 | 10 | Bug & Floating | Baharata region; Tower of Transcendence |
| 46 | 43 | [Catula](../../../DQReference/monsters/catula.json) | キャットバット | 89 | 19 | 92 | 130 | 55 | 254 | 11 | Beast & Floating | Kidnapper's Cave |
| 116 | 44 | [Chimaera](../../../DQReference/monsters/chimaera.json) | キメラ | 80 | 16 | 120 | 180 | 68 | 257 | 16 | Beast & Floating | Damdara region; Kol region |
| 55 | 45 | [Dread admiral](../../../DQReference/monsters/dread_admiral.json) | しびれあげは | 84 | 13 | 101 | 128 | 66 | 263 | 13 | Bug & Floating | Tower of Transcendence; Sea; Desert Shrine region; Theddo... |
| 41 | 46 | [Rottenweiler](../../../DQReference/monsters/rottenweiler.json) | デスジャッカル | 92 | 15 | 92 | 134 | 45 | 264 | 15 | Zombie | Baharata region |
| 44 | 47 | [Antguzzler](../../../DQReference/monsters/antguzzler.json) | アントベア | 93 | 21 | 98 | 131 | 49 | 278 | 13 | Beast | Baharata region |
| 43 | 48 | [Hell niño](../../../DQReference/monsters/hell_ni_o.json) | ヒートギズモ | 76 | 16 | 75 | 151 | 48 | 282 | 19 | Floating | Baharata region |
| 74 | 49 | [Shell slime](../../../DQReference/monsters/shell_slime.json) | スライムつむり | 32 | 45 | 90 | 250 | 62 | 288 | 11 | None | Mur region |
| 49 | 50 | [Man o' War](../../../DQReference/monsters/man_o_war.json) | しびれくらげ | 64 | 12 | 102 | 140 | 62 | 298 | 12 | Floating | The sea; Ghost Ship |
| 77 | 51 | [Cureslime](../../../DQReference/monsters/cureslime.json) | ベホマスライム | 93 | 765 | 118 | 170 | 45 | 308 | 18 | Floating | Edina region; Near Baramos's Lair |
| 48 | 52 | [Seaslime](../../../DQReference/monsters/seaslime.json) | マリンスライム | 51 | 18 | 91 | 240 | 59 | 322 | 15 | None | The sea |
| 42 | 53 | [Lump mage](../../../DQReference/monsters/lump_mage.json) | げんじゅつし | 82 | 30 | 78 | 144 | 60 | 323 | 16 | Humanoid | Kidnapper's Cave |
| 45 | 54 | [Walking corpse](../../../DQReference/monsters/walking_corpse.json) | くさったしたい | 128 | 9 | 104 | 130 | 48 | 324 | 22 | Undead | Baharata region; Orochi's Lair |
| 63 | 55 | [Beakon](../../../DQReference/monsters/beakon.json) | おおくちばし | 99 | 19 | 102 | 144 | 62 | 328 | 15 | Beast | Tower of Transcendence |
| 47 | 56 | [Hoodie](../../../DQReference/monsters/hoodie.json) | さつじんき | 113 | 21 | 106 | 160 | 45 | 328 | 26 | Humanoid | Kidnapper's Cave |
| 58 | 57 | [Ram raider](../../../DQReference/monsters/ram_raider.json) | マッドオックス | 95 | 36 | 95 | 144 | 58 | 347 | 17 | Beast | Tower of Transcendence |
| 59 | 58 | [Whackanape](../../../DQReference/monsters/whackanape.json) | キラーエイプ | 118 | 18 | 111 | 164 | 59 | 361 | 22 | Beast | Tower of Transcendence |
| 83 | 59 | [Crone](../../../DQReference/monsters/crone.json) | まじょ | 86 | 72 | 106 | 160 | 77 | 392 | 14 | Floating | Near the Wayfarer's Shrine; Edina region |
| 62 | 60 | [Garuda](../../../DQReference/monsters/garuda.json) | ガルーダ | 116 | 36 | 105 | 174 | 70 | 396 | 19 | Floating | Tower of Transcendence; Mur region |
| 50 | 61 | [Merman](../../../DQReference/monsters/merman.json) | マーマン | 86 | 22 | 94 | 146 | 64 | 404 | 19 | Beast & Floating | The sea |
| 84 | 62 | [Weaken beakon](../../../DQReference/monsters/weaken_beakon.json) | デッドペッカー | 108 | 24 | 107 | 172 | 73 | 420 | 21 | Beast | Near the Wayfarer's Shrine; Mur region |
| 119 | 63 | [Hocus chimaera](../../../DQReference/monsters/hocus_chimaera.json) | メイジキメラ | 160 | 159 | 136 | 224 | 159 | 421 | 22 | Beast & Floating | Rimuldar region; Tower of Rubiss |
| 65 | 64 | [Lump shaman](../../../DQReference/monsters/lump_shaman.json) | きめんどうし | 96 | 66 | 98 | 160 | 78 | 426 | 27 | Humanoid | Persistence region; Orochi's Lair |
| 78 | 65 | [Vladiator](../../../DQReference/monsters/vladiator.json) | バーナバス | 93 | 36 | 123 | 188 | 116 | 471 | 21 | Floating | Edina region; Fifer's Spire |
| 82 | 66 | [Rampage](../../../DQReference/monsters/rampage_monster.json) | ゴートドン | 112 | 19 | 123 | 167 | 73 | 485 | 23 | Beast | Near the Wayfarer's Shrine; Lanson region |
| 79 | 67 | [Heedoo voodoo](../../../DQReference/monsters/heedoo_voodoo.json) | シャーマン | 148 | 54 | 119 | 156 | 75 | 510 | 25 | Undead | Theddon region; Lanson region |
| 67 | 68 | [Toxic zombie](../../../DQReference/monsters/toxic_zombie.json) | どくどくゾンビ | 128 | 11 | 134 | 190 | 95 | 522 | 23 | Undead | Persistence region; Fifer's Spire |
| 85 | 69 | [Infernal armour](../../../DQReference/monsters/infernal_armour.json) | じごくのよろい | 96 | 13 | 127 | 248 | 69 | 525 | 18 | None | Near the Wayfarer's Shrine; Edina region |
| 70 | 70 | [Hoodlum](../../../DQReference/monsters/hoodlum.json) | エリミネーター | 192 | 18 | 148 | 170 | 86 | 530 | 30 | Humanoid | Fifer's Spire |
| 52 | 71 | [Handsome crab](../../../DQReference/monsters/handsome_crab.json) | ガニラス | 90 | 11 | 118 | 268 | 75 | 596 | 26 | None | The sea |
| 86 | 72 | [Crone ranger](../../../DQReference/monsters/crone_ranger.json) | まほうおばば | 112 | 300 | 104 | 200 | 119 | 601 | 26 | Floating | Manoza region; Near the Shrine of the Dwarf |
| 53 | 73 | [Mermainiac](../../../DQReference/monsters/mermaniac.json) | マーマンダイン | 106 | 42 | 123 | 171 | 77 | 604 | 24 | Beast & Floating | The sea |
| 93 | 74 | [Minidemon](../../../DQReference/monsters/minidemon.json) | ミニデーモン | 128 | 72 | 151 | 225 | 77 | 614 | 21 | None | Ghost Ship; Maw of the Necrogond |
| 87 | 75 | [Smackanape](../../../DQReference/monsters/smackanape.json) | コング | 172 | 45 | 147 | 212 | 110 | 620 | 24 | Beast | Manoza region; Near the Pirates' Den |
| 68 | 76 | [Belisha beakon](../../../DQReference/monsters/belisha_beakon.json) | アカイライ | 96 | 48 | 118 | 186 | 110 | 633 | 29 | Beast | Persistence region; Near the Pirate's Den |
| 71 | 77 | [Lethal armour](../../../DQReference/monsters/lethal_armour.json) | キラーアーマー | 112 | 15 | 140 | 310 | 106 | 656 | 23 | None | Fifer's Spire; Manoza region |
| 66 | 78 | [Battering ram](../../../DQReference/monsters/battering_ram_recurring.json) | ビッグホーン | 120 | 24 | 138 | 204 | 100 | 672 | 26 | Beast | Persistence region; Near Fifer's Spire |
| 81 | 79 | [Magmalice](../../../DQReference/monsters/magmalice.json) | ようがんまじん | 188 | 38 | 135 | 190 | 70 | 698 | 11 | None | Orochi's Lair |
| 89 | 80 | [Shadow](../../../DQReference/monsters/shadow.json) | シャドー | 118 | 54 | 111 | 232 | 106 | 704 | 12 | Floating | Manoza Cave |
| 61 | 81 | [Ursa minor](../../../DQReference/monsters/ursa_minor.json) | ごうけつぐま | 148 | 21 | 124 | 152 | 75 | 731 | 25 | Beast | Jipang region |
| 56 | 82 | [Wyrtle](../../../DQReference/monsters/wyrtle.json) | ガメゴン | 159 | 30 | 116 | 360 | 95 | 736 | 37 | Dragon | Manoza Cave |
| 121 | 83 | [Gold digger](../../../DQReference/monsters/gold_digger.json) | ゴールドマン | 336 | 63 | 284 | 378 | 148 | 737 | 3072 | None | Rimuldar region; Zoma's Citadel; Cloudsgate Citadel 3 |
| 70 | 84 | [Hades' condor](../../../DQReference/monsters/hades_condor.json) | ヘルコンドル | 160 | 84 | 119 | 168 | 86 | 739 | 36 | Floating | Fifer's Spire; Persistence region |
| 51 | 85 | [King squid](../../../DQReference/monsters/king_squid.json) | だいおうイカ | 216 | 23 | 134 | 192 | 50 | 832 | 118 | None | The sea |
| 72 | 86 | [Voodoogooder](../../../DQReference/monsters/voodoogooder.json) | ゾンビマスター | 192 | 60 | 167 | 168 | 102 | 874 | 29 | Undead | Manoza Cave; Manoza region |
| 91 | 87 | [Firn fiend](../../../DQReference/monsters/firn_fiend.json) | ひょうがまじん | 244 | 48 | 141 | 276 | 105 | 880 | 31 | None | Grimland; Rimland region |
| 108 | 88 | [Muddy hand](../../../DQReference/monsters/muddy_hand.json) | マドハンド | 112 | 19 | 161 | 240 | 143 | 912 | 17 | None | Tantegel region; Kol region |
| 97 | 89 | [Freezing fog](../../../DQReference/monsters/freezing_fog.json) | フロストギズモ | 128 | 54 | 163 | 244 | 147 | 920 | 21 | Floating | Near Mt. Necrogond; Maw of the Necrogond |
| 100 | 90 | [Silhouette](../../../DQReference/monsters/silhouette.json) | ホロゴースト | 136 | 60 | 167 | 262 | 126 | 980 | 18 | Floating | Maw of the Necrogond |
| 88 | 91 | [Ursa major](../../../DQReference/monsters/ursa_major.json) | グリズリー | 196 | 28 | 182 | 252 | 121 | 986 | 45 | Beast | Manoza region; Near the Shrine of the Dwarf |
| 76 | 92 | [Rockbomb](../../../DQReference/monsters/rockbomb.json) | ばくだんいわ | 700 | 12 | 106 | 220 | 80 | 1023 | 13 | None | Near the Shrine of the Dwarf |
| 90 | 93 | [Skeleton swordsman](../../../DQReference/monsters/skeleton_swordsman_recurring.json) | がいこつけんし | 140 | 54 | 164 | 182 | 106 | 1092 | 28 | Undead | Manoza Cave; Ghost Ship |
| 96 | 94 | [Troll](../../../DQReference/monsters/troll.json) | トロル | 400 | 25 | 212 | 220 | 121 | 1151 | 29 | None | Near Mt. Necrogond; Maw of the Necrogond |
| 75 | 95 | [Heavy hood](../../../DQReference/monsters/heavy_hood.json) | デスストーカー | 184 | 20 | 171 | 242 | 116 | 1176 | 51 | Humanoid | Near the Shrine of the Dwarf |
| 99 | 96 | [Armful](../../../DQReference/monsters/armful.json) | じごくのきし | 206 | 22 | 202 | 272 | 140 | 1196 | 31 | Undead | Maw of the Necrogond; Baramos's Lair |
| 102 | 97 | [Leger-de-man](../../../DQReference/monsters/leger_de_man.json) | エビルマージ | 152 | 765 | 179 | 288 | 137 | 1206 | 38 | None | Baramos' Lair |
| 37 | 98 | [Cannibox](../../../DQReference/monsters/cannibox.json) | ひとくいばこ | 220 | 35 | 110 | 160 | 73 | 1212 | 92 | None | Pyramid |
| 94 | 99 | [Elysium bird](../../../DQReference/monsters/elysium_bird.json) | ごくらくちょう | 144 | 60 | 164 | 242 | 132 | 1247 | 33 | Floating | Near Baramos's Lair; Near the Castle of the Dragon Queen |
| 101 | 100 | [Infanticore](../../../DQReference/monsters/infanticore.json) | ライオンヘッド | 184 | 90 | 223 | 284 | 132 | 1287 | 39 | Beast | Maw of the Necrogond; Baramos' Lair |
| 95 | 101 | [Wyrtoise](../../../DQReference/monsters/wyrtoise.json) | ガメゴンロード | 192 | 45 | 177 | 388 | 148 | 1307 | 42 | Dragon | Maw of the Necrogond; Near Baramos's Lair |
| 64 | 102 | [Ethereal serpent](../../../DQReference/monsters/ethereal_serpent.json) | スカイドラゴン | 168 | 29 | 124 | 179 | 58 | 1350 | 72 | Dragon & Floating | Tower of Transcendence; Mur region |
| 92 | 103 | [Boreal serpent](../../../DQReference/monsters/boreal_serpent.json) | スノードラゴン | 216 | 34 | 181 | 248 | 130 | 1602 | 57 | Dragon & Floating | Grimland; Near Baramos's Lair |
| 109 | 104 | [Ghoul](../../../DQReference/monsters/ghoul.json) | グール | 272 | 26 | 235 | 262 | 93 | 1873 | 29 | Undead | Tantegel region; Kol region |
| 115 | 105 | [Umbra](../../../DQReference/monsters/umbra.json) | まおうのかげ | 208 | 90 | 187 | 318 | 148 | 1886 | 38 | Floating | Damdara region; Tower of Rubiss |
| 103 | 106 | [Living statue](../../../DQReference/monsters/living_statue_recurring.json) | うごくせきぞう | 312 | 14 | 242 | 282 | 122 | 1992 | 26 | None | Baramos' Lair |
| 104 | 107 | [Merking](../../../DQReference/monsters/merking.json) | キングマーマン | 292 | 36 | 253 | 309 | 151 | 2146 | 51 | Beast & Floating | Sea of Alefgard; Cloudsgate Citadel 3 |
| 57 | 108 | [Squidzilla](../../../DQReference/monsters/squidzilla.json) | テンタクルス | 320 | 17 | 174 | 260 | 132 | 2162 | 246 | None | The sea |
| 80 | 109 | [Mimic](../../../DQReference/monsters/mimic.json) | ミミック | 384 | 50 | 152 | 288 | 170 | 2180 | 47 | None | Gaia's Navel; Manoza Cave |
| 114 | 110 | [Ursa mega](../../../DQReference/monsters/ursa_mega.json) | ダースリカント | 240 | 16 | 274 | 331 | 166 | 2202 | 34 | Beast | Craggy Cave; Kol region; Rimuldar region; Tower of Rubiss |
| 117 | 111 | [Troobloovoodoo](../../../DQReference/monsters/troobloovoodoo.json) | マクロベータ | 240 | 765 | 214 | 308 | 154 | 2216 | 27 | Undead | Damdara region; Near Zoma's Citadel |
| 118 | 112 | [Skelegon](../../../DQReference/monsters/skelegon.json) | スカルゴン | 320 | 42 | 259 | 336 | 143 | 2340 | 41 | Dragon & Undead | Damdara region; Kol region |
| 110 | 113 | [Hocus-poker](../../../DQReference/monsters/hocus_poker.json) | アークマージ | 208 | 300 | 197 | 311 | 175 | 2368 | 43 | None | Talontear Tunnel; Zoma's Citadel |
| 124 | 114 | [Soaring scourger](../../../DQReference/monsters/soaring_scourger.json) | バルログ | 209 | 63 | 260 | 320 | 187 | 2409 | 44 | None | Zoma's Citadel; Cloudsgate Citadel |
| 111 | 115 | [Flying flayer](../../../DQReference/monsters/flying_flayer.json) | サタンパピー | 200 | 144 | 240 | 314 | 170 | 2470 | 36 | None | Talontear Tunnel; Tower of Rubiss |
| 120 | 116 | [Manticore](../../../DQReference/monsters/manticore.json) | ラゴンヌ | 224 | 72 | 270 | 321 | 178 | 2653 | 38 | Beast | Tower of Rubiss |
| 122 | 117 | [Green dragon](../../../DQReference/monsters/green_dragon.json) | ドラゴン | 309 | 34 | 292 | 358 | 167 | 2724 | 30 | Dragon | Tower of Rubiss; Zoma's Citadel; Cloudsgate Citadel 3 |
| 126 | 118 | [Franticore](../../../DQReference/monsters/franticore.json) | マントゴーア | 358 | 150 | 289 | 338 | 184 | 2766 | 48 | Beast | Zoma's Citadel; Cloudsgate Citadel |
| 127 | 119 | [One-man army](../../../DQReference/monsters/one_man_army.json) | ソードイド | 381 | 93 | 285 | 382 | 180 | 2850 | 57 | Undead | Zoma's Citadel |
| 106 | 120 | [Infernal serpent](../../../DQReference/monsters/infernal_serpent.json) | サラマンダー | 320 | 31 | 270 | 346 | 170 | 3102 | 86 | Dragon & Floating | Tantegel region; Talontear Tunnel; Tower of Rubiss; Zoma'... |
| 125 | 121 | [Dragon zombie](../../../DQReference/monsters/dragon_zombie.json) | ドラゴンゾンビ | 660 | 49 | 311 | 326 | 160 | 3136 | 21 | Dragon & Undead | Zoma's Citadel; Cloudsgate Citadel |
| 112 | 122 | [Hydra](../../../DQReference/monsters/hydra.json) | ヒドラ | 320 | 26 | 258 | 366 | 156 | 3222 | 25 | Dragon | Talontear Tunnel; Near Zoma's Citadel |
| 130 | 123 | [King crab](../../../DQReference/monsters/king_crab.json) | キラークラブ | 330 | 255 | 301 | 804 | 233 | 3245 | 54 | None | Cloudsgate Citadel (Maw of the Necrogond section) |
| 113 | 124 | [Great troll](../../../DQReference/monsters/great_troll.json) | トロルキング | 400 | 81 | 278 | 310 | 164 | 3310 | 49 | None | Talontear Tunnel; Near Zoma's Citadel |
| 129 | 125 | [Abracadabrer](../../../DQReference/monsters/abracadabrer.json) | デビルウィザード | 580 | 345 | 305 | 508 | 239 | 3405 | 67 | None | Cloudsgate Citadel 3 |
| 105 | 126 | [Tentacular](../../../DQReference/monsters/tentacular.json) | クラーゴン | 720 | 17 | 265 | 318 | 133 | 3596 | 324 | None | Sea of Alefgard |
| 134 | 127 | [Phoenix](../../../DQReference/monsters/phoenix.json) | ほうおう | 520 | 255 | 341 | 568 | 272 | 3819 | 72 | Floating | Cloudsgate Citadel 3; Temple of Trials |
| 132 | 128 | [Grievous bodily arm](../../../DQReference/monsters/grievous_bodily_arm.json) | デーモンソード | 740 | 71 | 310 | 571 | 245 | 3938 | 70 | Undead | Cloudsgate Citadel 3 |
| 123 | 129 | [Stone guardian](../../../DQReference/monsters/stone_guardian.json) | だいまじん | 560 | 27 | 310 | 374 | 150 | 4018 | 281 | None | Zoma's Citadel |
| 139 | 130 | [Ursa argentum](../../../DQReference/monsters/ursa_argentum.json) | シルバーベア | 1120 | 67 | 426 | 540 | 285 | 4075 | 117 | Beast | Temple of Trials |
| 131 | 131 | [Terror troll](../../../DQReference/monsters/terror_troll.json) | ダークトロル | 1300 | 32 | 315 | 495 | 220 | 4819 | 85 | None | Cloudsgate Citadel 3 |
| 135 | 132 | [Great keeper](../../../DQReference/monsters/great_keeper.json) | てんのもんばん | 1200 | 60 | 355 | 696 | 205 | 4913 | 47 | None | Cloudsgate Citadel 3 |
| 136 | 133 | [Golden gloom](../../../DQReference/monsters/golden_gloom.json) | ダースギズモ | 767 | 120 | 382 | 510 | 345 | 5056 | 86 | Floating | Temple of Trials |
| 137 | 134 | [Iron knight](../../../DQReference/monsters/iron_knight.json) | アイアンナイト | 824 | 60 | 410 | 780 | 360 | 5379 | 102 | None | Temple of Trials |
| 133 | 135 | [Baramonster](../../../DQReference/monsters/baramonster.json) | バラモスエビル | 1360 | 450 | 328 | 572 | 259 | 5939 | 242 | None | Cloudsgate Citadel 3; Temple of Trials |
| 142 | 136 | [Artcicore](../../../DQReference/monsters/arcticore.json) | ホワイトライオン | 1280 | 100 | 450 | 472 | 415 | 6020 | 122 | Beast | Temple of Trials |
| 140 | 137 | [Steely statue](../../../DQReference/monsters/steely_statue.json) | はがねのきょぞう | 2020 | 35 | 492 | 790 | 180 | 6595 | 187 | None | Temple of Trials |
| 143 | 138 | [Blue dragon](../../../DQReference/monsters/blue_dragon.json) | キースドラゴン | 1320 | 67 | 454 | 510 | 300 | 7224 | 166 | Dragon | Temple of Trials |
| 144 | 139 | [Dread dragon](../../../DQReference/monsters/dread_dragon.json) | ダースドラゴン | 1680 | 89 | 443 | 578 | 330 | 7335 | 198 | Dragon | Temple of Trials |
| 138 | 140 | [Pandora's box](../../../DQReference/monsters/pandora_s_box.json) | パンドラボックス | 3600 | 360 | 482 | 712 | 555 | 10320 | 1976 | None | Temple of Trials |

## 2. 頭目，依攻擊力（20）

| # | 序 | 名稱 | 日文 | HP | MP | 攻擊 | 防禦 | 敏捷 | 經驗 | 金幣 | 系 | 出現地 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 146 | 1 | [Robbin' 'Oodlum (first fight)](../../../DQReference/monsters/robbin_oodlum.json) | カンダタこぶん | 106 | 10 | 51 | 70 | 35 | 400 | 159 | None | Skyfell Tower |
| 147 | 2 | [Kylla](../../../DQReference/monsters/kylla.json) | マミーズアイ | 314 | 240 | 70 | 97 | 41 | 2800 | 32 | Floating | Pyramid |
| 145 | 3 | [RobbinOod (first battle)](../../../DQReference/monsters/robbin_ood.json) | カンダタ | 510 | 0 | 70 | 64 | 30 | 2228 | 294 | Humanoid | Skyfell Tower |
| 148 | 4 | [Ripper of the Rift](../../../DQReference/monsters/ripper_of_the_rift.json) | ナイルのあくま | 880 | 110 | 86 | 112 | 62 | 12520 | 430 | None | Pyramid |
| 146 | 5 | [Robbin' 'Oodlum (second fight)](../../../DQReference/monsters/robbin_oodlum.json) | カンダタこぶん | 256 | 60 | 88 | 182 | 52 | 1244 | 181 | None | Kidnapper's Cave |
| 149 | 6 | [Phantasm](../../../DQReference/monsters/phantasm.json) | ファントム | 340 | 230 | 108 | 198 | 74 | 1060 | 32 | Floating | Theddon, at night |
| 145 | 7 | [RobbinOod (second fight)](../../../DQReference/monsters/robbin_ood.json) | カンダタ | 1120 | 0 | 123 | 156 | 53 | 9600 | 543 | Humanoid | Kidnapper's Cave |
| 151 | 8 | [Chiromancer](../../../DQReference/monsters/chiromancer.json) | ウォーロック | 940 | 710 | 124 | 224 | 99 | 4960 | 1546 | None | Gaia's Navel |
| 150 | 9 | [Dying fire](../../../DQReference/monsters/dying_fire.json) | よみのばんにん | 559 | 180 | 125 | 176 | 79 | 1990 | 145 | None | Theddon, at night |
| 151 | 10 | [Madvlad](../../../DQReference/monsters/madvlad.json) | リリアック | 176 | 360 | 126 | 188 | 195 | 2760 | 755 | Floating | Gia's Navel |
| 153 | 11 | [Orochi (first fight)](../../../DQReference/monsters/orochi.json) | やまたのおろち | 2300 | 24 | 134 | 198 | 80 | 21200 | 0 | Dragon | Orochi's Lair |
| 153 | 12 | [Orochi II](../../../DQReference/monsters/orochi.json) | やまたのおろち | 3300 | 36 | 142 | 198 | 92 | 58800 | 3656 | Dragon | Orochi's Lair |
| 155 | 13 | [Garboyle](../../../DQReference/monsters/garboyle.json) | レヴナント | 5200 | 424 | 213 | 320 | 134 | 97200 | 7260 | None | Mt. Necrogond |
| 154 | 14 | [Boss troll (pretender to the throne)](../../../DQReference/monsters/boss_troll.json) | ボストロール | 5500 | 255 | 226 | 290 | 120 | 87200 | 6559 | None | Manoza |
| 157 | 15 | [Ashdemon](../../../DQReference/monsters/ashdemon.json) | デーモンアミゴ | 1010 | 999 | 272 | 354 | 202 | 3110 | 290 | None | Tower of Rubiss |
| 159 | 16 | [Soul of Baramos (first fight)](../../../DQReference/monsters/soul_of_baramos.json) | バラモスブロス | 4300 | 500 | 310 | 340 | 168 | 54000 | 0 | None | Tower of Rubiss |
| 159 | 17 | [Soul of Baramos (second fight)](../../../DQReference/monsters/soul_of_baramos.json) | バラモスブロス | 6100 | 920 | 310 | 340 | 175 | 108000 | 0 | None | Zoma's Citadel |
| 158 | 18 | [King Hydra](../../../DQReference/monsters/king_hydra.json) | キングヒドラ | 5800 | 660 | 393 | 384 | 184 | 97600 | 0 | Dragon | Zoma's Citadel; Cloudsgate Citadel 3 |
| 162 | 19 | [Xenlon](../../../DQReference/monsters/xenlon.json) | しんりゅう | 22700 | 999 | 542 | 677 | 255 | 41204 | 7 | Dragon & Floating | Citadel Tower |
| 160 | 20 | [Bones of Baramos](../../../DQReference/monsters/bones_of_baramos.json) | バラモスゾンビ | 2960 | 97 | 545 | 392 | 171 | 114400 | 0 | None | Zoma's Citadel |

## 3. 不放進曲線的（5）

金屬系（HP 極低、經驗極高：是獎勵，不是強度的一階）與不給經驗的頭目。

| # | 序 | 名稱 | 日文 | HP | MP | 攻擊 | 防禦 | 敏捷 | 經驗 | 金幣 | 系 | 出現地 | 原因 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 60 | 1 | [Metal slime](../../../DQReference/monsters/metal_slime.json) | メタルスライム | 4 | 12 | 40 | 1536 | 316 | 4140 | 6 | Metal | Tower of Transcendence; Orochi's Lair  metal |
| 69 | 2 | [Liquid metal slime](../../../DQReference/monsters/liquid_metal_slime.json) | はぐれメタル | 6 | 255 | 55 | 1536 | 636 | 49848 | 17 | Metal | Near Fifer's Spire; Maw of the Necrogond; Baramos' Lair; ...  metal |
| 128 | 3 | [Metal chimaera](../../../DQReference/monsters/metal_chimaera.json) | メタルキメラ | 240 | 222 | 307 | 861 | 281 | 7602 | 26 | Metal, Beast, & Floating | Cloudsgate Citadel (pyramid section)  metal |
| 141 | 4 | [Hardy hand](../../../DQReference/monsters/hardy_hand.json) | メタルハンド | 320 | 42 | 394 | 901 | 255 | 3200 | 18 | Metal | Temple of Trials  metal |
| 163 | 5 | [Grand Dragon](../../../DQReference/monsters/grand_dragon.json) | グランドラゴーン | 33866 | 888 | 888 | 818 | 619 | 0 | 39373 | Dragon | Temple of Trials  no EXP |

## 4. 我們塔裡的怪物，依遇到的順序（98）

目前的數值（assets/data/enemies.json，由 `tools/balance/apply_dq3_curve.py` 寫入）。「DQ3 位置」：它的數值落在哪兩列 DQ3 之間（第 1、2 節）。「Lv」：設計玩家（普通 Average）平滑攻略中第一次遇到時的主角等級（docs/gameplay/balance/expected_run.html）。

| 順序 | 怪物 | 類型 | 首見 | DQ3 位置 | HP | 攻擊 | 防禦 | 經驗 | 金幣 | Lv |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 暗影蝙蝠 Shadow Bat (`bat`) | 一般 | F01 | Slime / Batterfly | 8 | 9 | 5 | 4 | 1 | 1 |
| 2 | 蘑菇仔 Capling (`capling`) | 一般 | F01 | Batterfly / She-slime | 8 | 18 | 22 | 8 | 1 | 1 |
| 3 | 苔蘚球 Mossling (`mossling`) | 一般 | F01 | Bunicorn / Stark raven | 12 | 14 | 23 | 8 | 1 | 1 |
| 4 | 蜂巢熊 Hivebear (`hivebear`) | 頭目 | F01 | Robbin' 'Oodlum (first fight) (scaled to F01) | 34 | 21 | 18 | 140 | 4 | 1 |
| 5 | 嗡嗡蜂 Buzzlet (`buzzlet`) | 一般 | F02 | Antnibbler / Bubble slime | 14 | 18 | 34 | 16 | 1 | 3 |
| 6 | 芽苗小鬼 Sprout Imp (`sprout_imp`) | 一般 | F02 | Waspion / Spiked hare | 23 | 26 | 39 | 16 | 1 | 3 |
| 7 | 蕈菇巨像 Fungolem (`fungolem`) | 頭目 | F02 | Robbin' 'Oodlum (first fight) (scaled to F02) | 55 | 27 | 28 | 253 | 4 | 3 |
| 8 | 莓果塔塔 Tartling (`tartling`) | 一般 | F03 | Goodybag / Toady | 39 | 56 | 86 | 20 | 5 | 4 |
| 9 | 毒蕈怪 Toadstool (`toadstool`) | 一般 | F03 | Antgobbler / Healslime | 34 | 25 | 43 | 21 | 1 | 4 |
| 10 | 晶岩龜 Cragtortle (`cragtortle`) | 頭目 | F03 | Robbin' 'Oodlum (first fight) / Kylla | 106 | 51 | 70 | 400 | 24 | 4 |
| 11 | 暴躁小熊 Bear Cub (`bear_cub`) | 一般 | F04 | Prestidigitator / Toxic toad | 31 | 26 | 43 | 24 | 1 | 5 |
| 12 | 泡泡水母 Bubbloon (`bubbloon`) | 一般 | F04 | Killerpillar / Crabid | 42 | 38 | 62 | 29 | 1 | 5 |
| 13 | 魔典牛 Grimoox (`grimoox`) | 頭目 | F04 | Robbin' 'Oodlum (first fight) / Kylla | 124 | 53 | 73 | 528 | 19 | 5 |
| 14 | 圍巾企鵝 Mittenpip (`mittenpip`) | 一般 | F05 | Shade / Bag o' laughs | 39 | 42 | 100 | 40 | 3 | 6 |
| 15 | 藤蔓蛇 Vine Snake (`vine_snake`) | 一般 | F05 | Scornet / Vladdy | 37 | 40 | 56 | 44 | 1 | 6 |
| 16 | 齒顎哨兵 Gearjaw Sentinel (`gearjaw`) | 頭目 | F05 | Robbin' 'Oodlum (first fight) / Kylla | 145 | 56 | 77 | 697 | 15 | 6 |
| 17 | 骷髏貓 Bonekit (`bonekit`) | 一般 | F06 | Vladdy / Putrefido | 46 | 42 | 62 | 52 | 1 | 7 |
| 18 | 惡作劇妖精 Trickster Pixie (`pixie`) | 一般 | F06 | Funghoul / Cumaulus | 50 | 42 | 60 | 63 | 1 | 7 |
| 19 | 爐火狐 Hearthound (`hearthound`) | 頭目 | F06 | Robbin' 'Oodlum (first fight) / Kylla | 169 | 58 | 81 | 921 | 12 | 7 |
| 20 | 史萊姆 Slime (`slime`) | 一般 | F07 | Betterfly / Mummy boy | 54 | 68 | 75 | 92 | 1 | 8 |
| 21 | 史萊姆王 The Slime King (`slime_king`) | 頭目 | F07 | Robbin' 'Oodlum (first fight) / Kylla | 197 | 61 | 84 | 1216 | 10 | 8 |
| 22 | 森林狼 Forest Wolf (`forest_wolf`) | 一般 | F08 | Illerpillar / Morphean mushroom | 54 | 53 | 67 | 105 | 1 | 9 |
| 23 | 雷雲羊 Stormlet (`stormlet`) | 一般 | F08 | Raven lunatic / Vampire cat | 52 | 51 | 67 | 110 | 1 | 9 |
| 24 | 冰晶熊 Glacibear (`glacibear`) | 頭目 | F08 | Robbin' 'Oodlum (first fight) / Kylla | 230 | 64 | 88 | 1606 | 8 | 10 |
| 25 | 荊棘野豬 Thorn Boar (`thorn_boar`) | 一般 | F09 | Bullmustiff / Drac the Vlad | 60 | 57 | 67 | 118 | 2 | 10 |
| 26 | 書頁蝙蝠 Tomebat (`tomebat`) | 一般 | F09 | Restless armour / Mummy | 62 | 61 | 83 | 124 | 2 | 10 |
| 27 | 星辰梟法師 Astrowl (`astrowl`) | 頭目 | F09 | Robbin' 'Oodlum (first fight) / Kylla | 269 | 67 | 93 | 2120 | 6 | 10 |
| 28 | 角甲蟲 Horn Beetle (`horn_beetle`) | 一般 | F10 | Overtoad / Jackanape | 72 | 73 | 84 | 140 | 2 | 11 |
| 29 | 夜影貓 Murkitten (`murkitten`) | 一般 | F10 | Grillerpillar / Crabber dabber doo | 67 | 65 | 109 | 145 | 2 | 11 |
| 30 | 荊幕騎士 Thornveil Knight (`thornveil`) | 頭目 | F10 | RobbinOod (first battle) / Ripper of the Rift | 510 | 70 | 64 | 2228 | 44 | 11 |
| 31 | 森林盜賊 Forest Bandit (`bandit`) | 一般 | F11 | Lump wizard / Imp | 72 | 72 | 106 | 203 | 2 | 12 |
| 32 | 狗頭人斥候 Kobold Scout (`kobold`) | 一般 | F12 | Imp / Mushroom mage | 74 | 75 | 140 | 218 | 2 | 12 |
| 33 | 赤洞蝙蝠 Red Cave Bat (`red_bat`) | 一般 | F13 | Rumble bee / Catula | 87 | 91 | 132 | 251 | 2 | 13 |
| 34 | 蝠群之母 The Bat Matron (`bat_matron`) | 頭目 | F14 | Robbin' 'Oodlum (second fight) / Phantasm | 271 | 71 | 185 | 1205 | 19 | 13 |
| 35 | 岩殼蟹 Rock Crab (`rock_crab`) | 一般 | F15 | Chimaera / Dread admiral | 83 | 105 | 137 | 262 | 2 | 13 |
| 36 | 石巨人 Stone Golem (`golem`) | 頭目 | F15 | Robbin' 'Oodlum (second fight) / Phantasm | 287 | 96 | 188 | 1167 | 14 | 14 |
| 37 | 咒鬚術士 Hexwhisker (`hexwhisker`) | 頭目 | F15 | Robbin' 'Oodlum (second fight) / Phantasm | 287 | 91 | 188 | 1167 | 14 | 15 |
| 38 | 鼴鼠礦工 Mole Miner (`mole_miner`) | 一般 | F16 | Rottenweiler / Antguzzler | 93 | 96 | 132 | 274 | 2 | 15 |
| 39 | 寶石史萊姆 Gem Slime (`gem_slime`) | 一般 | F17 | Hell niño / Shell slime | 45 | 84 | 205 | 286 | 2 | 16 |
| 40 | 水晶蜘蛛 Crystal Spider (`crystal_spider`) | 一般 | F18 | Man o' War / Cureslime | 77 | 110 | 154 | 303 | 2 | 17 |
| 41 | 石鱗蜥蜴 Stone Lizard (`stone_lizard`) | 一般 | F19 | Seaslime / Lump mage | 62 | 85 | 195 | 322 | 2 | 17 |
| 42 | 洞穴巨魔 Cave Troll (`cave_troll`) | 一般 | F20 | Walking corpse / Beakon | 118 | 103 | 134 | 325 | 3 | 18 |
| 43 | 碎岩巨鬼 Cragmaul (`cragmaul`) | 頭目 | F20 | Phantasm / RobbinOod (second fight) | 458 | 99 | 187 | 1839 | 10 | 18 |
| 44 | 墓穴巨鼠 Grave Rat (`grave_rat`) | 一般 | F22 | Hoodie / Ram raider | 109 | 103 | 156 | 332 | 4 | 19 |
| 45 | 骷髏兵 Skeleton Soldier (`skeleton`) | 一般 | F22 | Whackanape / Crone | 113 | 110 | 164 | 365 | 3 | 20 |
| 46 | 螢光蠕蟲 Glow Worm (`glow_worm`) | 一般 | F23 | Garuda / Merman | 115 | 105 | 173 | 396 | 3 | 20 |
| 47 | 殭屍 Zombie (`zombie`) | 一般 | F24 | Merman / Weaken beakon | 106 | 106 | 170 | 419 | 3 | 21 |
| 48 | 木乃伊 Mummy (`mummy`) | 一般 | F25 | Hocus chimaera / Lump shaman | 104 | 103 | 169 | 425 | 4 | 22 |
| 49 | 貪寶獸 Hoardmaw (`hoardmaw`) | 頭目 | F25 | Phantasm / RobbinOod (second fight) | 965 | 104 | 161 | 7289 | 57 | 22 |
| 50 | 骸骨弓手 Bone Archer (`bone_archer`) | 一般 | F26 | Vladiator / Rampage | 107 | 123 | 172 | 481 | 3 | 23 |
| 51 | 食屍鬼 Ghoul (`ghoul`) | 一般 | F27 | Heedoo voodoo / Toxic zombie | 135 | 128 | 177 | 518 | 4 | 23 |
| 52 | 骸骨學者 The Skeleton Scholar (`skeleton_scholar_boss`) | 頭目 | F28 | Madvlad / Orochi (first fight) | 636 | 130 | 193 | 7649 | 56 | 23 |
| 53 | 幽魂少女 Ghost Maiden (`ghost_maiden`) | 一般 | F29 | Infernal armour / Hoodlum | 140 | 138 | 202 | 528 | 4 | 24 |
| 54 | 怨靈 Wraith (`wraith`) | 一般 | F29 | Handsome crab / Crone ranger | 99 | 111 | 235 | 598 | 4 | 25 |
| 55 | 吸血蝙蝠 Vampire Bat (`vampire_bat`) | 一般 | F30 | Mermainiac / Minidemon | 113 | 132 | 189 | 608 | 3 | 25 |
| 56 | 神殿守衛 The Sanctum Warden (`sanctum_warden`) | 頭目 | F30 | Orochi (first fight) / Orochi II | 2422 | 111 | 88 | 24526 | 78 | 25 |
| 57 | 暗影刺客 Shadow Assassin (`shadow_assassin`) | 一般 | F31 | Smackanape / Belisha beakon | 148 | 139 | 205 | 623 | 4 | 26 |
| 58 | 報喪女妖 Banshee (`banshee`) | 一般 | F32 | Lethal armour / Battering ram | 113 | 140 | 289 | 659 | 3 | 26 |
| 59 | 骷髏騎士 Skull Knight (`skull_knight`) | 一般 | F33 | Magmalice / Shadow | 182 | 133 | 193 | 698 | 2 | 27 |
| 60 | 巫師王沃卡司 Vorkath, the Sorcerer King (`vorkath_king`) | 頭目 | F33 | Orochi (first fight) / Orochi II | 2827 | 135 | 146 | 37975 | 311 | 27 |
| 61 | 巫妖學徒 Lich Apprentice (`lich`) | 一般 | F34 | Shadow / Ursa minor | 147 | 124 | 154 | 730 | 4 | 28 |
| 62 | 怨靈詩班 The Wraith Choir (`wraith_choir`) | 頭目 | F35 | Orochi (first fight) / Orochi II | 3134 | 134 | 170 | 50826 | 466 | 28 |
| 63 | 火蜥蜴 Fire Salamander (`salamander`) | 一般 | F36 | Wyrtle / Gold digger | 306 | 254 | 376 | 737 | 265 | 29 |
| 64 | 熔岩史萊姆 Magma Slime (`magma_slime`) | 一般 | F37 | Hades' condor / King squid | 202 | 131 | 186 | 811 | 14 | 29 |
| 65 | 火焰小鬼 Fire Imp (`fire_imp`) | 一般 | F38 | Voodoogooder / Firn fiend | 226 | 149 | 236 | 878 | 4 | 30 |
| 66 | 餘燼狼 Ember Wolf (`ember_wolf`) | 一般 | F39 | Muddy hand / Freezing fog | 121 | 162 | 242 | 917 | 3 | 30 |
| 67 | 熔岩魔像 Lava Golem (`lava_golem`) | 一般 | F40 | Silhouette / Ursa major | 163 | 174 | 257 | 983 | 4 | 30 |
| 68 | 火焰精靈 Flame Spirit (`flame_spirit`) | 一般 | F41 | Rockbomb / Skeleton swordsman | 369 | 126 | 204 | 1050 | 3 | 31 |
| 69 | 雙生巨像 The Twin Golem (`twin_golem`) | 頭目 | F42 | Boss troll (pretender to the throne) / Ashdemon | 3221 | 178 | 309 | 30432 | 364 | 31 |
| 70 | 灰燼甲蟲 Cinder Beetle (`cinder_beetle`) | 一般 | F43 | Troll / Heavy hood | 317 | 199 | 226 | 1158 | 5 | 31 |
| 71 | 小惡魔 Imp (`demon`) | 一般 | F43 | Armful / Leger-de-man | 194 | 197 | 275 | 1198 | 5 | 32 |
| 72 | 灰燼怨靈 Ash Wraith (`ash_wraith`) | 一般 | F44 | Cannibox / Elysium bird | 210 | 115 | 167 | 1216 | 12 | 32 |
| 73 | 雛鳳凰 Phoenix Chick (`phoenix_chick`) | 一般 | F45 | Infanticore / Wyrtoise | 184 | 222 | 285 | 1287 | 6 | 32 |
| 74 | 火焰飛龍 Fire Drake (`fire_drake`) | 一般 | F46 | Wyrtoise / Ethereal serpent | 170 | 128 | 191 | 1346 | 10 | 33 |
| 75 | 礦石魔像 Ore Golem (`ore_golem`) | 一般 | F47 | Boreal serpent / Ghoul | 261 | 224 | 259 | 1822 | 5 | 33 |
| 76 | 石像鬼 Gargoyle (`gargoyle`) | 一般 | F48 | Umbra / Living statue | 279 | 225 | 291 | 1962 | 4 | 34 |
| 77 | 叛徒隊長 The Traitor Captain (`traitor_captain`) | 頭目 | F49 | Boss troll (pretender to the throne) / Ashdemon | 1725 | 257 | 332 | 8911 | 115 | 34 |
| 78 | 冰史萊姆 Ice Slime (`ice_slime`) | 一般 | F50 | Merking / Squidzilla | 309 | 200 | 277 | 2156 | 20 | 35 |
| 79 | 霜狼 Frost Wolf (`frost_wolf`) | 一般 | F51 | Mimic / Ursa mega | 299 | 208 | 310 | 2192 | 6 | 36 |
| 80 | 企鵝騎士 Penguin Knight (`penguin_knight`) | 一般 | F52 | Troobloovoodoo / Skelegon | 272 | 233 | 320 | 2270 | 5 | 36 |
| 81 | 霜之妖精 Frost Fairy (`frost_fairy`) | 一般 | F53 | Hocus-poker / Soaring scourger | 208 | 217 | 314 | 2382 | 6 | 37 |
| 82 | 雪怪 Yeti (`yeti`) | 一般 | F54 | Flying flayer / Manticore | 206 | 247 | 316 | 2514 | 5 | 38 |
| 83 | 冰魔像 Ice Golem (`ice_golem`) | 一般 | F55 | Green dragon / Franticore | 316 | 292 | 355 | 2730 | 5 | 39 |
| 84 | 鐘樓守衛 The Bell Warden (`bell_warden`) | 頭目 | F56 | Ashdemon / Soul of Baramos (first fight) | 1286 | 278 | 352 | 5005 | 36 | 39 |
| 85 | 暴雪貓頭鷹 Blizzard Owl (`blizzard_owl`) | 一般 | F57 | One-man army / Infernal serpent | 377 | 284 | 380 | 2863 | 9 | 40 |
| 86 | 冰之怨靈 Ice Wraith (`ice_wraith`) | 一般 | F58 | Infernal serpent / Dragon zombie | 641 | 309 | 327 | 3135 | 3 | 41 |
| 87 | 冰晶巨蛇 Crystal Serpent (`crystal_serpent`) | 一般 | F59 | Hydra / King crab | 329 | 295 | 722 | 3242 | 7 | 41 |
| 88 | 小長毛象 Mammoth Calf (`mammoth`) | 一般 | F60 | Great troll / Abracadabrer | 532 | 298 | 453 | 3383 | 9 | 42 |
| 89 | 黑暗法師 Dark Mage (`dark_mage`) | 一般 | F61 | Tentacular / Phoenix | 579 | 314 | 469 | 3744 | 18 | 43 |
| 90 | 奇美拉 Chimera (`chimera`) | 一般 | F62 | Grievous bodily arm / Stone guardian | 630 | 310 | 448 | 3984 | 23 | 44 |
| 91 | 心魔・青霄 Qingxiao, the Inner Demon (`inner_qingxiao`) | 頭目 | F63 | Soul of Baramos (second fight) / King Hydra | 5998 | 331 | 354 | 104416 | 0 | 44 |
| 92 | 黑暗騎士 Dark Knight (`dark_knight`) | 一般 | F64 | Ursa argentum / Terror troll | 1203 | 369 | 518 | 4416 | 15 | 45 |
| 93 | 惡魔守衛 Demon Guard (`demon_guard`) | 一般 | F65 | Great keeper / Golden gloom | 1011 | 365 | 618 | 4967 | 9 | 46 |
| 94 | 牛頭人 Minotaur (`minotaur`) | 一般 | F66 | Iron knight / Baramonster | 952 | 385 | 713 | 5534 | 19 | 46 |
| 95 | 地獄犬 Hellhound (`hellhound`) | 一般 | F67 | Artcicore / Steely statue | 1397 | 458 | 521 | 6126 | 20 | 47 |
| 96 | 鐵甲食人魔 Armored Ogre (`armored_ogre`) | 一般 | F68 | Blue dragon / Dread dragon | 1351 | 453 | 516 | 7235 | 25 | 47 |
| 97 | 惡魔將軍 Demon General (`demon_general`) | 一般 | F69 | Dread dragon / Pandora's box | 3600 | 482 | 182 | 10320 | 294 | 48 |
| 98 | Vorkath 沃卡司 Vorkath (`demonlord_vorkath`) | 頭目 | F70 | Bones of Baramos | 2960 | 545 | 392 | 114400 | 0 | 48 |
