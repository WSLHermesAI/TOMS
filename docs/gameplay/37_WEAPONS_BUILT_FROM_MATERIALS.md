# 37. Weapons the store builds from a material (2026-12-19)

The owner, 2026-12-19: "in store show the weapons cannt buy, while click buy it will show this weapon lack of some
material to build, please defeat the specific monster to get ooxx item to build this weapon, once the monster is down
popup a dialog show now store unlock the ooxx weapon, now please add new monsters and events for unlock purchase
weapon", and "the new monster please check DQReference's DQ3 boss monsters, make design from dq3". Then the answers
"217 B / 218 B / 219 ... B / 220 C" (§5).

**Status:** built, Windows desktop. Q221 answered 2026-12-20: gold and several items (§1, §5).

## 1. In the store

- Six weapons show on the **Weapons** tab from the start, greyed, with **"需要：<material>"** under them: the Sword,
  the Staff, the Memory Blade, the Long Bow, the War Hammer and the Two-Handed Sword. The Hunter's Bow, the Wand and the
  Twin Daggers stay on sale as before (Q217). The tab wraps its cards in rows of 4, and more rows scroll.
- **Buy** on a locked one takes no gold and opens a dialog (`sAnnounce`, OK to close): "打造「鐵劍」需要「被偷走的劍鋼」。
  打倒出現在第 9 層的「蒙面竊賊貓」就能得到它。"
- **What it costs (Q221, the owner, 2026-12-20: "make buy weapon need multi items, ex gold and some item form
  monster"):** its gold, the hunted monster's material, and two kinds of drops of ordinary monsters met on the floors
  before it (`store.json` `"build"` `"needs"`):

  | Weapon | Material | Also needs |
  |---|---|---|
  | Sword | 被偷走的劍鋼 | Iron Ore ×3 (Forest Wolf, F08), Beast Bone ×2 (Thorn Boar, F09) |
  | Staff | 日木杖芯 | Mana Shard ×3 (Horn Beetle, F11), Bat Wing ×2 (Shadow Bat, F11) |
  | Memory Blade | 回憶水晶 | Mana Shard ×3 (Rock Crab, F16), Iron Ore ×2 (Mole Miner, F16) |
  | Long Bow | 供奉獸之筋 | Bowstring ×3 (Gem Slime, F18), Slime Gel ×3 (Gem Slime, F18) |
  | War Hammer | 守門者鐵砧石 | Iron Ore ×4 (Grave Rat, F24), Beast Bone ×3 (Zombie, F24) |
  | Two-Handed Sword | 巨人鋼錠 | Iron Ore ×4 (Grave Rat, F27), Beast Bone ×4 (Wraith, F31) |

  The card stays locked until everything is in the bag; its line says the first item short and how many kinds are
  short ("需要：鐵礦石 等 2 種"). Buy on it lists each item short, how many there are, and the monster and floor that
  drop it. Buying pays the gold and uses all of them. The monster's unlock dialog adds what is still to collect.
- A weapon already owned (the weapon trial's pick) is never locked.

**Free for a developer (2026-12-30).** When the game is started from Visual Studio, Buy on anything that cannot be bought (a material or gold is
missing) asks "Debug: get it for free?" and lists what is missing. Yes gives the item; no gold and no material is taken. Nobody else sees it.

**A second way to a material (2026-12-30):** each of the six special materials also comes from a quest in the town, [50](50_TOWN_WORK.md) §4.

## 2. The monsters

Each is our own design that takes the **role** of one of Dragon Quest III's bosses (`DQReference/dq3_by_strength.md`:
the role and the shape of the numbers only, never a name or a picture). A DQ3 boss has about 4 times the HP of the
monsters around it, a little more ATK and DEF, and pays several times their EXP and far more gold. So each one is the
floor's strongest ordinary monster (no boss, no `behavior`) times **HP x4, ATK x1.15, DEF x1.1, EXP x6, weapon EXP x3**,
with gold = floor x 12. `bossTier` "mini" (its battle music), no boss sequence, no drops: what it gives is the material.

One floor about every 4, in the order the trial's weapons are met (Q218):

| Floor | Monster | DQ3 role | Look | Tint (Q219) | Size | HP / ATK / DEF | Gives | Builds |
|---|---|---|---|---|---|---|---|---|
| F09 | 蒙面竊賊貓 Masked Cutpurse | the masked thief chief who robs a treasure (Robbin' 'oodlum) | hexwhisker | green | x0.9 | 240 / 82 / 110 | 被偷走的劍鋼 | 鐵劍 Sword |
| F11 | 沙帷先知 Dune Seer | the pyramid's floating sorcerer (Kylla) | sphinxie | sand gold | x1.0 | 280 / 76 / 103 | 日木杖芯 | 橡木法杖 Staff |
| F16 | 夜之幻影騎士 Night Mirage | the night illusion of a cursed town (Phantasm) | chronoknight | violet, see-through | x1.1 | 360 / 106 / 144 | 回憶水晶 | 憶刃 Memory Blade |
| F19 | 千牙供奉獸 Tithemaw | the many-headed beast fed offerings (Orochi) | hoardmaw | swamp green | x1.25 | 376 / 110 / 151 | 供奉獸之筋 | 長弓 Long Bow |
| F24 | 鏽顎守門者 Rustjaw Warden | the gate's stone guardian (Garboyle) | gearjaw | rust orange | x1.15 | 436 / 123 / 188 | 守門者鐵砧石 | 戰爭巨鎚 War Hammer |
| F31 | 篡位巨鎚王 Usurper Maul | the brute on a stolen throne (Boss troll) | cragmaul | red | x1.3 | 552 / 147 / 201 | 巨人鋼錠 | 雙手大劍 Two-Handed Sword |

Each stands on a tile of its own on its floor: a dead end or a room's corner, far from where the hero arrives, never
closing a way through.

**Its look (Q219 B).** No new art yet: each borrows a monster's art and is told apart by its own colour and size.
`enemies.json` `"tint"` ([r, g, b] or [r, g, b, a], multiplied over the art) and `"scale3d"`. The tint shows in the
battle (2D and 3D: `cFighterView::f_SetTint`), on the 2D map and on the 3D walk map (there a sprite's glow takes the
tint too: `fs_mesh.sc`, sprites only). The art itself never copies a DQ3 monster.

## 3. The event

Each monster's object links `<Weapon>BuildMonsterDiedEvent` (`events/weapons/`): trigger
`"monsterDied"` (like the chests' bosses: it runs once the battle is left), no condition, action
`{"type": "unlockWeapon", "weapon": "<id>"}`. It plays the hint sound and:

- **The weapon is not owned:** the material goes in the bag, the store's news dot lights and the dialog opens:
  **"商店可以打造新武器了！ 得到了「被偷走的劍鋼」！道具商店現在可以打造「鐵劍」了。"**
- **The weapon is owned already** (the trial's pick, Q220 C): the smith turns the material into that weapon family's
  rare upgrade material, **x2** (`store.json` `"build"` `"ownedGives"`, from `weapon_upgrade.json`'s families), with its
  own dialog: **"鐵匠幫你強化武器 / 你已經有「鐵劍」了。鐵匠把「被偷走的劍鋼」換成了升級用的材料：精鋼錠 x2。"**
- The material is in the bag already: nothing.

## 4. Code, data, tests

- Rules: `src/core/game/systems/ui/store_build.h` (a store entry's `"build"`, locked, the reward, using the material);
  its test `unit.store_build_test` also checks the shipped data (each build's material is a kept item, its monster is
  real, `ownedGives` names real items, one `unlockWeapon` event linked from that monster on its floor, at least 6).
- Game: `store.cpp` (`f_StoreLocked`, Buy's dialog, `f_UnlockStoreWeapon`), `screens_ui.cpp` (the card's status),
  `story_system.cpp` (the action sends `sWeaponBuildAsked`, `story_signals.h`), `game_input.cpp` (the answer).
- Look: `fighter_view.h/.cpp` (`f_SetTint`), `battle_system_rig.cpp` (reads the tint), `map_builder.cpp` (the map's
  monster), `src/engine/shaders/fs_mesh.sc` (a sprite's glow takes its colour).
- UI: `store.rml` (`data-class-locked`), `store.rcss` (rows of 4, the locked card).
- Data, all written by **`python tools/make_weapon_unlocks.py`** (`--check` only says it; a monster or item already there
  keeps its numbers; it only adds, so moving a monster means taking it off its old floor first): `enemies.json`,
  `items.json` (the materials: `type` story, `important`: kept, never sold), `text.json` (`store.build_*`, the
  materials), `store.json` (`"build": {"material", "monster", "floor", "ownedGives"}`), the event pool, and the six
  floors' stage files.
- Scenarios: `store_build_locked` (Buy on the Sword: the dialog, no gold taken), `store_build_unlock` (the Cutpurse
  beaten: the material and the dialog), `store_build_owned` (the same with the Sword owned: Steel Ingot x2).

## 5. Questions

Answered 2026-12-19:

- **Q217** Which weapons are built from a material? **B:** the Sword, the Staff, the Memory Blade, the Long Bow, the
  War Hammer and the Two-Handed Sword; the Hunter's Bow, the Wand and the Twin Daggers stay on sale.
- **Q218** Their floors? **B:** F09, F11, F16, F19, F24, F31.
- **Q219** Their look? **B:** a tint and a size per monster over borrowed art (the owner asked whether the borrowed
  looks look like DQ3 monsters: they do not, and they must not copy DQ3).
- **Q220** The monster for a weapon already owned? **C:** that weapon family's rare upgrade material x2, with its own
  dialog.

| Question | Default | Yours | Answer |
|---|---|---|---|
- **Q221** Buying uses the material? Answered 2026-12-20: it costs gold **and several items** from monsters: the
  material and two kinds of ordinary drops, all used (§1).
