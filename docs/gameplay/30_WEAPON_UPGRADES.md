# 30. The smith's weapon upgrades, drops, selling, the chapter confirm, giving up (2026-12-02)

The owner, 2026-12-02:

- "in main UI 選章節時要先跳確認，章節中間隨時可以放棄挑戰回到主UI" (a chapter picked on the main screen asks first;
  during a chapter you can give up at any time and go back to the main screen);
- "第一張解救鐵匠、等級夠還要找鐵匠給錢才能將武器升級" (chapter 1 frees the blacksmith; when the level is enough, you
  still pay the smith to raise the weapon);
- "指定等級還要特殊物品才能升級" (some levels also need special items);
- weapon EXP alone no longer raises the weapon, so it no longer adds combo points (the "extend command") on its own: the
  smith must be rescued and paid first.

Their answers (decision table in the chat, 2026-12-02): levels **3, 5, 7, 9, 10** need materials; **monsters drop items
by chance**, each monster with its own list, some items for a weapon family's upgrades, some junk that only sells;
**EXP past the next level is thrown away**, switchable in the file; the rest as proposed (below).

## 1. The rule: EXP makes a weapon ready, the smith raises it

- A weapon's **level** is stored per weapon (`m_mapWeaponLevel`, saved as `player.weaponLevel`); with no entry it is Lv 1.
  The level sets the combo points, the stats and the effects, as before (`Game::f_WeaponLevel`).
- Its **EXP** still comes from the monsters beaten (`enemies.json` `weaponExp`). When the EXP reaches what the next
  level needs, the weapon is **ready** (`cWeaponLevels::f_Ready`): the result screen says "{name} 可以升到 Lv{n}：到鐵匠鋪升級",
  and the gear menu shows it on the "to next" line.
- **EXP past the next level's need is thrown away** (`f_GainWeaponExp`; training is capped too).
  `data/weapon_upgrade.json` `"keepExtraExp": true` keeps it instead.
- **The smith** raises a ready weapon by one level for:
  - **gold**: `goldPerLevel` (30) × the level reached (Lv 2: 60, Lv 10: 300);
  - **at Lv 3, 5, 7, 9 and 10, its family's materials** (`needs`):

    | Level | Common | Rare |
    |---|---|---|
    | 3 | 1 | – |
    | 5 | 2 | – |
    | 7 | 2 | 1 |
    | 9 | 3 | 1 |
    | 10 | – | 2 |

    | Family | Weapons | Common | Rare |
    |---|---|---|---|
    | bow | bow, long_bow | 弓弦 `mat_bowstring` | 鷹羽 `mat_eagle_feather` |
    | blade | sword, qingxiao_blade, memory_blade, twin_daggers, war_hammer, unarmed, default | 鐵礦石 `mat_iron_ore` | 精鋼錠 `mat_steel_ingot` |
    | staff | staff, wand | 魔力碎片 `mat_mana_shard` | 星塵 `mat_star_dust` |

  A weapon of no family pays gold only.
- **Old saves** (no `weaponLevel`) keep the levels their EXP had reached (`f_ApplyLoadedRun`).
- A scenario's `player.weaponLevel` sets the level (and the EXP at its start); `weaponExp` after it may add more.

## 1b. Every level in the Equipment tab

The owner, 2026-12-02: "in equipment UI, please list weapon full level requirement and what each level can do, if
description is too long please use scroll". A weapon's detail lists **every level**, Lv 1 to its top
(`UiPlayer::m_vDLevels`, filled in `game_player_menu.cpp`):

- **needs:** the total weapon EXP (`f_WeaponExpForLevel`), the smith's gold and its family's materials (Lv 1: the start);
- **gives:** its combo points, its stats, and where the weapon has them, the long bow's aim speed and the memory blade's
  kinds of command;
- the levels reached in green, the level now highlighted.

The whole detail (icon, text, lines, levels) scrolls above its buttons (`#d-scroll`, `player.rml` / `player.rcss`).

## 1c. A weapon's details: the Info button

The owner, 2026-12-27: "in item menu, the weapon equipment selection it should have a info button, while click it should
show weapon detail, for example the upgrade condition and the skills and other information". A weapon marked in the
**Equipment** or **Items** tab has an **Info** button (詳情). It opens a popup over the menu:

- **the weapon:** ATK, top power, combo points, how he attacks (at range / jumps up to the monster), how it is played;
- **to reach the next level:** each need as "have / asked", green when there is enough, red when not: weapon EXP, gold, the
  materials, the blacksmith rescued;
- **ultimates and abilities:** the same moves as the battle's Attack list (`cBattleSystem::f_WeaponMoves`), their damage and
  play, and "Opens at weapon Lv3" for one not open yet; a worn piece's ability by its name (`actives.json`);
- **every level** (the list of §1b);
- **the magic that hits every monster** (levels 3 and 5 of each element, any weapon), learned or at which hero level.

| | Open | Scroll | Close |
|---|---|---|---|
| Touch, mouse | Info | drag, wheel | ×, Close, or outside the popup |
| Keyboard | F (Enter too, on the weapon worn) | up / down | F, Enter, Esc |
| Gamepad | X (A too, on the weapon worn) | the cross, up / down | X, A, B |

Code: `cWeaponInfo` (`systems/ui/weapon_info.h`; `weapon_info_test`), filled by `cPlayerMenuUi::f_WeaponInfo`, `sUiWeaponInfo`,
`player.rml` `#weapon-info`; the key is `keymap.json` `"menu"` `"info"`. Scenario: `menu_weapon_info` (`"expect": {"weaponInfo": true}`).

## 2. The blacksmith and where to upgrade

- **The rescue is chapter 1's, on F01 and F02** (the owner, 2026-12-02: "once beat the first level it will pop up a
  talking scene, find a key, maybe someone needs help, then use the key to open the cage"):
  1. **F01's boss (the hivebear, tile 11, 4) beaten:** its linked event `ev_c1_smith_news` plays Tobi's scene
     (`dialogue/c1_smith_news.json`): the blacksmith was locked in an iron cage and dragged up to F02; a slime with a
     bucket on its head grabbed the key and is stuck (flag `c1.smith_news`).
  2. **F02, Sir Wobbles** (`c1_sir_wobbles.json`): his bucket is stuck; pulling it off, he gives **the cage key**
     (`key_cage`, a story item) and a potion.
  3. **F02, the cage:** a 3 × 1 iron cage at tiles (5..7, 1): `K B K`, legend `"K": "cage:blacksmith"`,
     `"B": "npc:blacksmith"`. Neither the cage nor the smith inside can be stepped on; bumping either talks to him
     (`CageObject`, map_objects.cpp). Without the key he says who has it; with it, "（用鑰匙打開籠子）" or "「等一下。」".
     **Since 2026-12-31 opening it plays a scene** (`cinematics/ch01/c1_rescue_blacksmith`, doc 48 §9): the key jams, a
     skeleton guard comes, and the smith bends his own bars during the fight. Auto-play and replays use the short talk
     `dialogue/c2_blacksmith_free.json` instead, with the same result.
  4. **Opened:** the key is used, the bars rise and fade (1.2 s), he thanks Leo and goes home: the run flag
     `home.blacksmith` (`toms::flag::g_pszSmithHome`), the notice "鐵匠鋪開張：主畫面的「鐵匠」可以升級武器".
  - The cage is drawn in 3D (`Game::f_DrawWalk3DCages`): bars on its four sides, three rails, a padlock on the south
    side, a little taller than a villager. A floor can have a cage round any villager: `"cage:<npc>"` tiles round
    its `"npc:<npc>"` tile; the rescue (`f_RescueNpc`) opens it.
  - Earlier the cage was on F08 (chapter 2), then briefly on F05; both are plain ground now.
- After that the **main screen** has a **鐵匠** button (under 村莊). It opens the smith's panel (panel 4): one row per
  weapon owned (the worn one first): "{name} Lv{n} → Lv{m}" with the cost and each material "×n（有 m）", or the EXP
  still missing, or "最高等級". A row lit gold can be paid now; tapping a row upgrades it, or a notice says what is short.
- In the village, the blacksmith's dialogue (`dialogue/blacksmith.json`) has 「幫我升級武器。」 (`openSmith`): it opens
  the same panel.
- Before the rescue the button is hidden; the event says "先救出鐵匠，才能升級武器".

## 3. Drops and selling

- Each monster in `enemies.json` has `"drops": [{"item", "chance"}]`. On a win each entry is rolled on its own
  (`m_oDropRng`, fixed seed so scripted runs repeat), the items go into the bag, and the result screen says "掉落：…".
  - Ordinary monsters: a junk item (by kind) at 0.35 and a common material at 0.12.
  - Bosses (`bossTier`): their family's common material at 1.0 and its rare one at 0.5.
- **New items** (`items.json`): six materials (type `material`) and four junk items (type `junk`: 獸骨, 史萊姆黏液,
  蝙蝠翼, 生鏽銅幣), each with `price` and `sell`. Neither type can be "used" in the bag.
- **The store's fifth tab, 賣出**, lists the materials and junk carried, with the count and the price (`sell`, or half the
  `price`); the button sells one.

## 4. A chapter asks first

Picking a chapter (a band of the tower, or a row of the chapter list) opens "挑戰「{name}」？" with 是 / 否 before the
climb starts (`m_strMainConfirm`). A locked chapter only says no, as before.
Once the map maker's cottage stands again, the box also asks where to start (doc 27 §3.6).

## 5. Back to town

During a climb the menu's System list has **回到城鎮** (above 回標題; until 2026-12-31 it was 放棄挑戰). It asks first,
then the climb ends where it is: **everything found is kept**, HP is full, and the tally shows 結束這次挑戰 with its only
button, **回到城鎮**, which opens the town (`f_ClimbGiveUp`, `f_TallyHome`). Where a story has no town, the button is
回主畫面 as before.

## 6. Code, data, tests

- Rules: `src/core/game/systems/hero/weapon_upgrade.h` (costs, shortfall, paying, the EXP cap, drops), its test
  `weapon_upgrade_test.cpp` (also checks the shipped data: levels 3/5/7/9/10, every material and drop is an item).
- Data: `assets/data/weapon_upgrade.json` (`data.weaponUpgrade`), `items.json`, `enemies.json` `drops`, `text.json`.
- Game: `game_tower.cpp` (smith panel, confirm, give up), `game_inventory.cpp` (levels, EXP cap), `game_combat.cpp`
  (the win: EXP, ready, drops), `game_store.cpp` (Sell tab), `save_system.*`, `game_title_glue.cpp`.
- UI: `main.rml` (鐵匠 button, the confirm box, the tally without "continue" when given up), `battle.rml` (the drops line).
- Scenarios can send UI events by frame: `"test": {"acts": "main_smith@5,main_pick:0@10"}`; new expectations
  `weaponReady`, `weaponExp`, `gold`, `tower.mainConfirm`, `tower.mainPanel`, `tower.end: "gaveUp"`; `climb.end: "gaveUp"`.
- Tests: `unit.weapon_upgrade_test`, `scenario.smith_upgrade`, `smith_materials`, `smith_no_material`, `smith_locked`,
  `battle_drops`, `store_sell`, `main_chapter_confirm`, `climb_give_up`; changed: `battle_weapon_exp` (ready, still Lv 1),
  `battle_weapon_level` (the EXP cap), `main_pick_chapter` (clicks 是).
