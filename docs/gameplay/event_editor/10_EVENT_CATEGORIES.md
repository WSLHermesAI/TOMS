# 10 — Every event and its categories (125 events)

中文：[../zh_TW/event_editor/10_EVENT_CATEGORIES.md](../zh_TW/event_editor/10_EVENT_CATEGORIES.md)

**Status:** agreed by the owner (Q233, 2026-12-23). 89 events that did nothing or told the old story were removed; these 125 are left, one file each
([09](09_STORY_LINES.md) §4). An event can have several categories. **Story** is in the event's file (`"categories"`), chosen from its
text; everything else is worked out from the data (what it gives, how it starts, where it is on the maps), so it cannot be mistyped.

## 1. The categories

### Story

| Category | Events | Id | Means |
|---|---|---|---|
| **Main story** | 23 | `main` | the ending needs it, or it tells the main story |
| **Side story** | 44 | `side` | a small story of its own; also has its story's name below |
| **Liora** | 7 | `liora` | her letters and mirror |
| **Kai** | 2 | `kai` |  |
| **Sir Wobbles and the Slime King** | 4 | `slime_king` |  |
| **The hungry soldier** | 2 | `soldier` |  |
| **The clerk** | 2 | `clerk` |  |
| **Pip's deals** | 4 | `pip` |  |
| **The people taken** | 7 | `villagers` |  |
| **The weapon master** | 1 | `weapon_master` |  |
| **The bell** | 6 | `bell` | F02–F06 |
| **The elder** | 7 | `elder` | talk with him |
| **The dungeon tower** | 6 | `dungeon` |  |
| **A line of text only** | 21 | `lore` | no story, no action |

### What it gives

| Category | Events | Id | Means |
|---|---|---|---|
| **New weapon** | 6 | `weapon` | the store can build it |
| **Upgrade** | 14 | `upgrade` | a gem, or ATK / DEF / HP for good |
| **Chest** | 14 | `chest` |  |
| **Shop or villager** | 7 | `shop` | someone comes home to the village |
| **Item** | 13 | `item` | potions |
| **Key** | 4 | `key` | opens a gate or a cell |
| **Gold** | 16 | `gold` |  |
| **Heals** | 13 | `heal` |  |
| **Memory shard** | 7 | `shard` |  |
| **Costs HP** | 9 | `hurt` |  |

### What happens

| Category | Events | Id | Means |
|---|---|---|---|
| **Choice** | 13 | `choice` |  |
| **Rescue** | 7 | `rescue` |  |
| **Quest** | 8 | `quest` |  |
| **Comic** | 7 | `comic` |  |
| **Changes the ending** | 16 | `ending` |  |

### How the player finds it

| Category | Events | Id | Means |
|---|---|---|---|
| **Easy to miss** | 16 | `easy_to_miss` | happens once, and needs a talk or something done before |
| **Only once, one place** | 83 | `once` |  |
| **Needs something first** | 15 | `needs_first` |  |
| **By talking** | 8 | `talk` |  |
| **By itself** | 3 | `automatic` | when a value changes |
| **Beat a monster** | 6 | `monster_kill` |  |
| **Beat the floor's boss** | 14 | `boss_kill` |  |
| **Random** | 3 | `random` | on a dungeon floor |
| **Can repeat** | 4 | `repeat` |  |
| **On many floors** | 38 | `many_floors` |  |

### To clean up

| Category | Events | Id | Means |
|---|---|---|---|

## 2. Main story (23)

| Where | Event | Categories |
|---|---|---|
| F01 | Mom's Hairpin `ev_c1_hairpin` | Main story |
| F01 | The Blacksmith Taken `ev_c1_smith_news` | Main story |
| F01 | The Collectors' Order `ev_c1_collector_order` | Main story |
| F05 | Grey Mask on the Stairs `ev_c1_greymask` | Main story, Changes the ending |
| F06 | Mom's Scarf `ev_c2_scarf` | Main story |
| F11 | Ledger, Page One `ev_c3_page1` | Main story, Quest |
| F12 | Ledger, Page Two `ev_c3_page2` | Main story, Quest |
| F14 | The Talking Book `ev_c3_riddle` | Main story, Quest |
| by itself | The Whole Ledger `ev_c3_ledger_whole` | Main story, Upgrade, By itself, Needs something first, Easy to miss |
| F16 | The Voice in the Wall `ev_c4_whisper` | Main story |
| F18 | The Stone Wyrm `ev_c4_wyrm` | Main story, Quest |
| F19 | A Snowy Night, Twelve Years Ago `ev_c4_vision` | Main story, Upgrade, Needs something first, Easy to miss |
| F20 | The Mural `ev_c4_mural` | Main story |
| F21 | The Ambush at the Gate `ev_c5_ambush` | Main story, The hungry soldier, Item, Costs HP, Choice |
| F23 | The Villagers in the Cells `ev_c5_cells` | Main story, Sir Wobbles and the Slime King, The people taken, Shop or villager, Rescue |
| F24 | The Collectors' Captain `ev_c5_captain` | Main story, The clerk, Item, Costs HP, Choice, Changes the ending |
| F25 | The Wooden Horse `ev_c5_horse` | Main story |
| F25 | Beneath the Mask `ev_c5_unmask` | Main story, Upgrade, Shop or villager, Rescue, Choice, Changes the ending |
| F29 | The Old Voice `ev_c6_god_voice` | Main story, Choice, Changes the ending |
| F30 | Mom and Dad `ev_c6_family` | Main story, Shop or villager, Rescue, Changes the ending |
| F33 | Vorkath's Truth `ev_c7_vorkath` | Main story, Choice, Changes the ending |
| F34 | The Last Temptation `ev_c7_temptation` | Main story, Upgrade, Choice, Changes the ending |
| F35 | The Star of Peace `ev_c7_star` | Main story, Choice, Changes the ending |

## 3. Side stories (44)

| Where | Event | Categories |
|---|---|---|
| F10 | L's Letter `ev_c2_liora_letter` | Side story, Liora |
| F15 | L's Second Letter `ev_c3_letter2` | Side story, Liora |
| F26 | The Girl in the Mirror `ev_c6_mirror_voice` | Side story, Liora, Quest |
| F27 | The Second Shard `ev_c6_shard2` | Side story, Liora, Memory shard, Quest |
| F29 | The Last Shard `ev_c6_shard3` | Side story, Liora, Memory shard, Quest |
| by itself | The Whole Mirror `ev_c6_mirror_whole` | Side story, Liora, Upgrade, Changes the ending, By itself, Needs something first, Easy to miss |
| F32 | Liora Behind the Door `ev_c7_liora_door` | Side story, Liora |
| F10 | Kai in the Snare `ev_c2_kai_snare` | Side story, Kai, Choice |
| F31 | Kai Holds the Door `ev_c7_kai` | Side story, Kai, Item |
| F02 | Sir Wobbles `ev_c1_sir_wobbles` | Side story, Sir Wobbles and the Slime King, Key, Item, Comic |
| F09 | The Toasted Knight `ev_c2_wobbles` | Side story, Sir Wobbles and the Slime King, Comic |
| F17 | The Slime King in Chains `ev_c4_slime_king` | Side story, Sir Wobbles and the Slime King, Item, Comic, Changes the ending |
| F04 | The Hungry Soldier `ev_c1_hungry_soldier` | Side story, The hungry soldier, Choice, Changes the ending |
| F13 | The Clerk Who Wrote the Names `ev_c3_clerk` | Side story, The clerk, Choice, Changes the ending |
| F12 | The 99% Map `ev_c3_pip_map` | Side story, Pip's deals, Item, Comic |
| F21 | A Barely Worn Uniform `ev_c5_pip_uniform` | Side story, Pip's deals, Comic |
| F27 | Sanctum Holy Water `ev_c6_pip_holywater` | Side story, Pip's deals, Item, Comic |
| F31 | Pip's Dividend `ev_c7_pip_final` | Side story, Pip's deals, Item, Gold, Comic |
| F03 | The Baker, Tied Up `ev_c1_rescue_baker` | Side story, The people taken, Shop or villager, Rescue, Changes the ending |
| talk: shepherd_girl | The Shepherd Girl's Key `ev_c1_shepherd_key` | Side story, The people taken, Key, By talking, Needs something first, Easy to miss |
| F05 | The Healer in the Orchard `ev_c1_rescue_healer` | Side story, The people taken, Shop or villager, Rescue, Changes the ending |
| talk: town_guard | The Sleeping Guard `ev_c5_guard_key` | Side story, The people taken, Key, By talking, Needs something first, Easy to miss |
| F24 | Mira `ev_c5_mira` | Side story, The people taken, Shop or villager, Rescue, Changes the ending |
| F28 | The Crystal Cradles `ev_c6_cradles` | Side story, The people taken, Shop or villager, Rescue, Changes the ending |
| F04 | The Whetstone `ev_c1_whetstone` | Side story, The weapon master, Upgrade, Quest |
| F03 | The Cracked Bell `ev_bell_cracked` | Side story, The bell |
| F05 | The Bell-ringer's Key `ev_bell_ringer_key` | Side story, The bell, Key, Needs something first, Easy to miss |
| F04 | The Bell-ringer's Room `ev_bell_ringer_room` | Side story, The bell, Needs something first, Easy to miss |
| F06 | The Frayed Bell Rope `ev_bell_rope` | Side story, The bell, Needs something first, Easy to miss |
| F02 | The Lost Clapper `ev_bell_clapper` | Side story, The bell, Needs something first, Easy to miss |
| F03 | The Bell Rings Again `ev_bell_rings` | Side story, The bell, Upgrade, Needs something first, Easy to miss |
| talk: villager | The Road North `ev_elder_north_road` | Side story, The elder, Item, By talking, Easy to miss |
| talk: villager | The Well at Night `ev_elder_well_night` | Side story, The elder, Upgrade, Gold, By talking, Easy to miss |
| talk: villager | The Missing Ledger `ev_elder_ledger` | Side story, The elder, Upgrade, By talking, Needs something first, Easy to miss |
| talk: villager | A Bell With No Sound `ev_elder_bell_rumour` | Side story, The elder, Upgrade, By talking, Needs something first, Easy to miss |
| talk: villager | The Elder's Last Wish `ev_elder_last_wish` | Side story, The elder, Upgrade, By talking, Needs something first, Easy to miss |
| talk: villager | Buy a Potion `ev_elder_potion` | Side story, The elder, Item, By talking, Needs something first, Can repeat |
| by itself | The Elder Trusts You `ev_elder_trusted` | Side story, The elder, By itself, Needs something first, Easy to miss |
| dungeon | A Blood Altar `ev_d_altar` | Side story, The dungeon tower, Upgrade, Heals, Costs HP, Choice, Random, Can repeat |
| dungeon | A Wounded Traveller `ev_d_traveller` | Side story, The dungeon tower, Upgrade, Gold, Costs HP, Choice, Random, Can repeat |
| dungeon | An Old Pack `ev_d_pack` | Side story, The dungeon tower, Item, Gold, Choice, Random, Can repeat |
| M01 | The Girl by the Stairs `ev_d_sister` | Side story, The dungeon tower, Item |
| M01 | A Cold Campfire `ev_d_camp` | Side story, The dungeon tower, Item |
| M01 | The Light of a Lantern `ev_d_brother` | Side story, The dungeon tower, Upgrade |

## 4. New weapons and chests (20)

| Where | Event | Categories |
|---|---|---|
| F09 | Beat the monster with the material `SwordBuildMonsterDiedEvent` | New weapon, Beat a monster |
| F11 | Beat the monster with the material `StaffBuildMonsterDiedEvent` | New weapon, Beat a monster |
| F16 | Beat the monster with the material `MemoryBladeBuildMonsterDiedEvent` | New weapon, Beat a monster |
| F19 | Beat the monster with the material `LongBowBuildMonsterDiedEvent` | New weapon, Beat a monster |
| F24 | Beat the monster with the material `WarHammerBuildMonsterDiedEvent` | New weapon, Beat a monster |
| F31 | Beat the monster with the material `GreatswordBuildMonsterDiedEvent` | New weapon, Beat a monster |
| F05 | A Chest Appears `Level5MonsterBossDiedEvent` | Chest, Beat the floor's boss |
| F10 | A Chest Appears `Level10MonsterBossDiedEvent` | Chest, Beat the floor's boss |
| F15 | A Chest Appears `Level15MonsterBossDiedEvent` | Chest, Beat the floor's boss |
| F20 | A Chest Appears `Level20MonsterBossDiedEvent` | Chest, Beat the floor's boss |
| F25 | A Chest Appears `Level25MonsterBossDiedEvent` | Chest, Beat the floor's boss |
| F30 | A Chest Appears `Level30MonsterBossDiedEvent` | Chest, Beat the floor's boss |
| F35 | A Chest Appears `Level35MonsterBossDiedEvent` | Chest, Beat the floor's boss |
| F40 | A Chest Appears `Level40MonsterBossDiedEvent` | Chest, Beat the floor's boss |
| F45 | A Chest Appears `Level45MonsterBossDiedEvent` | Chest, Beat the floor's boss |
| F50 | A Chest Appears `Level50MonsterBossDiedEvent` | Chest, Beat the floor's boss |
| F55 | A Chest Appears `Level55MonsterBossDiedEvent` | Chest, Beat the floor's boss |
| F60 | A Chest Appears `Level60MonsterBossDiedEvent` | Chest, Beat the floor's boss |
| F65 | A Chest Appears `Level65MonsterBossDiedEvent` | Chest, Beat the floor's boss |
| F70 | A Chest Appears `Level70MonsterBossDiedEvent` | Chest, Beat the floor's boss |

## 5. Small finds and lines of text on the floors (38)

| Where | Event | Categories |
|---|---|---|
| F01–F70 (19) | Supplies in the Wall `ev_common_cache_wall` | Gold, Heals, On many floors |
| F04–F19 (6) | A Coin in the Rat Nest `ev_common_cache_rat_nest` | Gold, Heals, On many floors |
| F07–F57 (8) | The Soldier Under the Beam `ev_common_rescue_lost_soldier` | A line of text only, On many floors |
| F08–F66 (14) | Sword Marks by the Road `ev_common_relic_road` | Gold, Heals, On many floors |
| F08–F66 (10) | Falling Rubble `ev_common_trap_rubble` | Costs HP, On many floors |
| F09, F17, F20 | The Chipped Blade `ev_common_relic_chipped_blade` | Gold, Heals, On many floors |
| F14–F67 (11) | Whispers on the Old Road `ev_common_whisper_old_road` | A line of text only, On many floors |
| F21–F68 (5) | The Merchant in the Ash `ev_common_merchant_echo_ash` | A line of text only, On many floors |
| F21–F68 (7) | A Wandering Memory Shard `ev_common_shard_wandering` | Memory shard, A line of text only, On many floors |
| F06–F21 (6) | An Old Song `ev_common_whisper_old_song` | A line of text only, On many floors |
| F22–F62 (10) | The Worn Seal `ev_common_relic_road_v3` | Gold, Heals, On many floors |
| F22–F70 (17) | The Oilpaper Parcel `ev_common_cache_wall_v3` | Gold, Heals, On many floors |
| F22–F70 (13) | Fresh Dust `ev_common_cache_wall_v5` | Gold, Heals, On many floors |
| F23, F42, F45, F67 | The Dry Stone Lantern `ev_common_relic_road_v5` | Gold, Heals, On many floors |
| F24–F70 (15) | The Marked Nail `ev_common_cache_wall_v4` | Gold, Heals, On many floors |
| F25–F65 (8) | The Defaced Milestone `ev_common_relic_road_v4` | Gold, Heals, On many floors |
| F25–F68 (5) | Pulled Supports `ev_common_trap_rubble_v2` | Costs HP, On many floors |
| F28–F70 (8) | Those Who Wait Above `ev_common_whisper_old_road_v5` | A line of text only, On many floors |
| F29–F67 (14) | The Hollow Brick `ev_common_cache_wall_v2` | Gold, Heals, On many floors |
| F35–F69 (8) | Empty Crates `ev_common_merchant_echo_ash_v5` | A line of text only, On many floors |
| F36–F67 (6) | Tripwire in the Dust `ev_common_trap_rubble_v5` | Costs HP, On many floors |
| F36–F69 (9) | A Borrowed Memory `ev_common_shard_wandering_v4` | Memory shard, A line of text only, On many floors |
| F37–F64 (10) | One More Ware `ev_common_merchant_echo_ash_v2` | A line of text only, On many floors |
| F37–F69 (12) | Prices in Ash `ev_common_merchant_echo_ash_v3` | A line of text only, On many floors |
| F37–F70 (9) | The Low Shard `ev_common_shard_wandering_v3` | Memory shard, A line of text only, On many floors |
| F37–F68 (5) | The Fading Shard `ev_common_shard_wandering_v5` | Memory shard, A line of text only, On many floors |
| F38–F67 (11) | A Warning Unfinished `ev_common_whisper_old_road_v4` | A line of text only, On many floors |
| F38–F70 (6) | The Unclaimed Shard `ev_common_shard_wandering_v2` | Memory shard, A line of text only, On many floors |
| F39–F67 (8) | Cart Ruts in Stone `ev_common_relic_road_v2` | Gold, Heals, On many floors |
| F40–F69 (11) | Relief at the Wall `ev_common_rescue_lost_soldier_v4` | A line of text only, On many floors |
| F41–F69 (10) | Footsteps Ahead `ev_common_whisper_old_road_v2` | A line of text only, On many floors |
| F42–F70 (7) | Whose Side? `ev_common_rescue_lost_soldier_v3` | A line of text only, On many floors |
| F42, F48, F51, F66 | The Haggling Echo `ev_common_merchant_echo_ash_v4` | A line of text only, On many floors |
| F43–F67 (8) | Loose Ceiling `ev_common_trap_rubble_v3` | Costs HP, On many floors |
| F46, F56, F63 | The Road Remembers `ev_common_whisper_old_road_v3` | A line of text only, On many floors |
| F46–F63 (6) | The Last Ration `ev_common_rescue_lost_soldier_v5` | A line of text only, On many floors |
| F49, F64, F65, F70 | The Soldier Without a Squad `ev_common_rescue_lost_soldier_v2` | A line of text only, On many floors |
| F51–F68 (7) | The Widening Crack `ev_common_trap_rubble_v4` | Costs HP, On many floors |

"Only once, one place" is left out of the lists above, because most events have it.
