# 33 — Magic: four elements, five levels, the hero's and the monsters'

中文：[zh_TW/33_MAGIC.md](zh_TW/33_MAGIC.md).

Built 2026-12-12 at the owner's request ("according DQ reference please add magic ... 4 types of magic thunder/light/dark/poison and
each types of magic has 5 levels ... magic attack effect from player attack monster and monster attack player"). It works like the
old console RPGs, but with our own names and looks:

- spells are **learned by hero level**,
- they **cost MP** from a new MP bar,
- **each monster resists or fears** some elements,
- a monster with **high INT** shrugs off part of every spell.

The owner's answers before it was built:

| Question | Answer |
|---|---|
| How is a spell cast? | The Magic command ([41](41_BATTLE_COMMANDS.md); before 2026-12-24 a Magic button). Pick an element, then a level, then **draw its sign**. Each spell shows its MP cost. A spell without enough MP cannot be picked. |
| How are spells learned? | By hero level. |
| What do they cost? | A new hero MP bar. |
| Elements? | Each monster has a resistance per element. Some with high INT are not afraid of magic, and some are weak to one element. |

## 1. The spells

All names are the project's own. Each element has its own sign, drawn to cast it.

| Element | Sign | Lv 1 | Lv 2 | Lv 3 (all) | Lv 4 | Lv 5 (all) |
|---|---|---|---|---|---|---|
| Thunder 雷 | a lightning bolt | 雷針 Spark Needle | 雷槍 Thunder Lance | 鎖雷 Chain Storm | 天雷鎚 Sky Hammer | 萬雷審判 Thousand-Bolt Verdict |
| Light 光 | a diamond | 微光彈 Glimmer Shot | 光矢 Radiant Arrow | 光環爆 Halo Burst | 日輪槍 Sunwheel Lance | 曙光降臨 Dawnfall |
| Dark 暗 | a crescent moon | 暗影彈 Shade Bolt | 夜牙 Night Fang | 虛空裂隙 Void Rift | 深淵之口 Abyss Maw | 日蝕 Eclipse |
| Poison 毒 | a serpent's S | 毒針 Venom Needle | 毒霧 Toxic Mist | 腐花綻放 Blight Bloom | 瘟蛇 Plague Serpent | 瘴氣之海 Miasma Sea |

Hero level at which each spell is learned:

| Element | Lv 1 | Lv 2 | Lv 3 | Lv 4 | Lv 5 |
|---|---|---|---|---|---|
| Thunder | 2 | 8 | 14 | 22 | 32 |
| Poison | 3 | 9 | 16 | 24 | 34 |
| Light | 4 | 11 | 18 | 27 | 38 |
| Dark | 5 | 12 | 20 | 30 | 40 |

When a level-up teaches a spell, the game says so ("學會了雷針！").

The same numbers for each element, by spell level. The element's factor then changes the power (see below).

| | Lv 1 | Lv 2 | Lv 3 | Lv 4 | Lv 5 |
|---|---|---|---|---|---|
| Hero MP cost | 4 | 8 | 14 | 22 | 36 |
| Hero power | 12–18 | 28–38 | 40–55 | 90–120 | 130–170 |
| Bolts (hits) | 1 | 2 | 3 | 4 | 6 |
| Monster power | 8–12 | 16–22 | 24–32 | 40–52 | 60–76 |
| Monster MP cost | 8 | 14 | 22 | 32 | 45 |

Each element's factor on power, and its character:

- **Thunder** (×1): plain.
- **Light** (×0.85): weaker, but the undead are weak to it.
- **Dark** (×1.05): many monsters resist it.
- **Poison** (×0.7): lower, plus a poison that keeps hurting (§5).

Thunder and light fall from the sky onto the target. Dark and poison fly from the caster.

## 2. MP

- **Max MP** = 10 + 3 per level above 1, plus INT's `maxmp` effect (`data/stats.json`, +1 per INT point above base). INT's `magicPower` (+2 % a point) adds to the hero's spell damage.
- **Saved:** only the MP left is saved (`"mp"`; −1 means full, so older saves start full).
- **Refills:**
  - a level-up fills it,
  - walking gives 1 MP back every 10 steps, **only with a staff or wand equipped** (`magic.json` `hero.walkRegen`, its
    `"weapons"`),
  - the **Mana Potion** (魔力藥水, `potion_mp`) gives 30 MP back. The item shop sells it (5 gold, doubling like the other
    potions), and every monster that casts spells may drop it (15 %),
  - the **Mana Spring** (魔力泉, `mana_spring`) is a floor tile placed in the stage editor (Items group). It is never used
    up: each step on it fills the MP. Its item type is `"spring"`, so any spring's `"stats"` are given on each step,
  - an event or a villager's `"restoreMp"` action fills it, for its `"cost"` in gold (like `"heal"`).
- **On screen:** a thin blue bar under the hero's HP, with "MP 119/127" next to it. Both show only once a spell is learned.

## 3. Casting: the spellbook and the sign

1. **Magic** (魔法, above the ultimate's button) opens the spellbook. It is gray when the hero cannot act, for the same reasons as the ultimate's button (his attack, a monster's hit or beat, a wait). **The fight waits while the book is open.**
2. **Page one:** the four elements, each with how many of its spells are learned ("2/5"). An element with none learned is gray and says the level its first spell comes at.
3. **Page two:** the element's five spells, each with its MP ("MP 8").
   - A spell not learned yet is gray and says the level it comes at.
   - A spell the hero cannot pay for is gray and says "MP 不足". It cannot be picked.
   - "返回" goes back a page, or closes the book.
4. **Picking a spell** spends its MP and plays it as a special move (`special_moves.json` format, generated into `magic.json` `"shows"`):
   1. The sign is shown by particles, then **drawn in about 4 s**, in the middle of the screen. At least half its corners must be reached, or it **fizzles**: the MP is spent, a miss word shows, and nothing else happens.
   2. **The introduction (1.7 s):** the special-attack rundown. The fight waits, the camera comes low and close on the hero, and the banner shows "魔法詠唱！" and the spell's name. Then come the cast effect and sound.
   3. **The bolts:** the spell's hits, each a projectile and its impact. Drawing only part of the sign gives that share of the damage.

The signs are in `gesture.cpp`:

- `bolt`: four corners, open.
- `diamond`: closed.
- `moon`: a crescent, closed.
- `snake`: an S, open.

## 4. Damage, resistance, INT

**The hero's spell:** a roll in its power range, plus INT's `magicPower` %, times the share drawn, split over its bolts. It does not use ATK, the weapon or the monster's DEF.

**Each target** takes that × its resistance for the element (`enemies.json` `"magic"` `"resist"`, 1 when not given) × (1 − its INT guard).

- **INT guard:** INT above 10 takes 1 % off a point, at most 60 % (`magic.json` `"intGuard"`).
- **Low INT fears magic** (the owner, 2027-01-01): each point below 10 adds 5 % (`"lowPer"`), so INT 0 takes ×1.5. A monster with no `"int"` has a plain one (10). These are the thick hides, hard for a weapon and easy for a spell (`tools/make_magic.py` `LOW_INT`): thorn_boar, cave_troll, lava_golem, ore_golem, ice_golem, mammoth, minotaur, armored_ogre (0); stone_lizard, salamander, cinder_beetle, yeti (3); horn_beetle, rock_crab, fire_drake, chimera (4); mole_miner, skeleton, mummy (5). From ×1.2 they are marked "Fears magic" while the hero chooses.
- **Resistance 0:** "無效" (no effect).
- **Resistance at or above 1.2 overall:** "弱點！" (weak).
- **Resistance at or below 0.6:** "抵抗" (resisted).
- **Metal monsters:** their damage cap still applies.
- **Levels 3 and 5** strike every monster standing. A monster that falls to them falls at once. The last one falling wins the fight.

Monster themes (written by `tools/make_magic.py` into 74 monsters' `"magic"` lines):

| Kind | Resistances | Examples |
|---|---|---|
| Undead | light ×1.5, dark ×0.25, poison 0 | skeleton, lich, banshee, grimoox |
| Demons | dark ×0.5, light ×1.25 | demon, dark_mage, demon_general, Vorkath (dark ×0.25) |
| Stone and metal | poison 0, thunder ×1.25 (gearjaw, ice_golem ×1.5) | golem, ore_golem, cragtortle |
| Ice and water | thunder ×1.5 | frost_wolf, yeti, glacibear |
| Plants and fungi | poison ×0.25–0.5 | toadstool, vine_snake, fungolem |
| Slimes | poison ×0.5 | slime, gem_slime |
| Holy | light ×0.25, dark ×1.25 | sanctum_warden, sphinxie |
| Casters (high INT) | INT 25–60 | lich 40, dark_mage 45, hexwhisker 40, Vorkath 50/60 |

## 5. Poison

A poison spell leaves its sickness on a target that took damage:

| Spell level | Each tick (% of max HP) | Ticks |
|---|---|---|
| 1 | 4 % | 4 |
| 2 | 5 % | 5 |
| 3 | 5 % | 6 |
| 4 | 6 % | 7 |
| 5 | 7 % | 8 |

- **Timing:** one tick a second, on the fight's own time (it waits with the clocks).
- **Weaker poison:** a boss takes ×0.4, the hero ×0.5.
- **No stacking:** a second dose while poisoned adds nothing.
- **Anyone** can fall to poison: a tick bigger than the HP left knocks the target out. For the hero that is a lost fight,
  as from a hit (the once-a-battle sanctuary echo still leaves 1 HP).
- "中毒" shows when it takes hold, and each tick shows in green.

## 6. The monsters' spells

- A monster's `"magic"` `"spells"` (`[{"id": "magic_dark_2", "chance": 25}]`) joins its move list. `chance` is that spell's share of its picks, in %, and its other moves share the rest.
- Each spell is a `moves.json`-style move of kind `spell`, generated into `magic.json` `"foeMoves"`:
  - its wind-up grows with its level,
  - it costs the monster's MP,
  - a combo can break it,
  - a guard halves it,
  - its intent shows the spell's name.
- Its damage is the spell's monster power, not its ATK. A poison spell leaves its poison on the hero.
- Its looks belong to the monster (the 2026-11-13 rule): the cast effect on it and its sound go through `f_PlayBattleFx(name, foe)` and `f_PlayFoeSound`. The bolt falls on the hero (thunder, light) or flies from the monster (dark, poison). Levels 3+ send more, smaller bolts round him.

## 7. Effects and sounds

- **Effects:** `tools/make_magic_fx.py` writes 116 effects into `assets/media/fx/battle.particle`, made from the fx atlas's existing sprites (no new art). For each element and level:
  - `magic_<el>_cast_<lv>`: a ring and the element rising round the caster,
  - `magic_<el>_bolt_<lv>`: the flying bolt (`_small`: the extra ones),
  - `magic_<el>_hit_<lv>`: the impact (`_small`: the extra ones),
  - `magic_<el>_trail`, `_corner`, `_step`: the sign shown and drawn,
  - `magic_<el>_finale`: level 5's last blow.

  How each element looks:
  - **Thunder:** jagged yellow-white sparks and a pillar.
  - **Light:** a clean beam, stars and rays.
  - **Dark:** a shadow comet, a ring closing in, then smoke.
  - **Poison:** a green blob dripping, then a splash, a cloud and bubbles.
- **Sounds:** `tools/make_magic_sfx.py` synthesises the eight sounds `sfx.magic_<el>_cast` and `sfx.magic_<el>_hit` (OGG, in `resources.json`).

## 8. Data, code, tests

| Kind | Where |
|---|---|
| Data | `assets/data/magic.json`, generated by `tools/make_magic.py`: rules, elements, spells, shows, monster moves. The same script writes the `magic.*` text (6 languages) and the monsters' `"magic"` lines. Run it again after a change, then `tools/make_text_keys.py`. |
| Rules object | `toms::cMagicBook` (`systems/battle/magic_book.h`): loading, learning, max MP, damage, resistance, poison ticks, spell choices. Unit test `unit.magic_book_test`. |
| Battle | `battle_system_magic.cpp` (`cBattleSystem`): the spellbook, a spell's hits, the monsters' spells, the poison. Hooks in `battle_system_skills.cpp` (the spell's damage at the finish, its hits, bolts from the hero) and `battle_system_foes.cpp` / `battle_system_fx.cpp` (a monster's spell). |
| UI | `game_ui_system/battle_ui_controls.cpp` (`cBattleUi`), `battle.rml` / `battle.rcss` (`#magic-btn`, `#player-mp`, `#magic-book`). |
| Hero | `cHeroProgress` (MP, the level-up refill and the spell-learned notice); the walk refill by the floor's `sHeroStepped` signal. |
| MP back | `make_magic.py` also writes the potion and the spring (`items.json`), the shop line (`store.json`), the casters' drops and the two pictures (`art_raw/sprites/`; then `atlaspack refs ... --import new` and `build --all-variants`). The spring's step: `cItemObject::f_OnTouch` (`map_objects.cpp`); `"restoreMp"`: `story_system.cpp`. |
| Scenarios | `magic_cast_thunder`: Lv 40, Magic → Thunder → Thunder Lance, the bolt drawn, 2 hits, MP 127 → 119. `magic_foe_poison`: a toadstool casting Blight Bloom, 3 poison ticks on the hero. `magic_mana_spring`: the potion picked up, the spring fills MP 2 → 37. `magic_walk_mp_staff` / `_bow`: 11 steps give 1 MP with a staff, none with the bow. |

## 9. The owner's answers (2026-12-12)

- **Q178:** the fight waits while the spellbook is open.
- **Q179:** a fizzle still costs its MP.
- **Q180:** poison can knock out anyone, the hero too (§5).
- **Q181:** MP comes back from a level-up, from walking with a staff or wand, from the Mana Potion, from the Mana Spring
  and from a `"restoreMp"` event (§2).
- **Q182:** the numbers stay the first pass in `tools/make_magic.py` until the game has been played; then they are tuned.
- **Q183:** levels 3 and 5 strike every monster; 1, 2 and 4 strike one.
- **Q184:** healing and support spells come later (perhaps as a fifth school); none for now.
