# Qingxiao, the magic knife

Built 2026-12-27 (Windows). The owner: the bar and its points were too hard to hit; the weapon should look like a magic knife; its skill
should be a star with six points, not a straight line; its look, hit timing and effects should be new.

## 1. The bar

| | Before | Now |
|---|---|---|
| The marker crosses the bar in | 1.4 s, up to twice as fast with a full charge | 2.6 s, at most a quarter faster |
| At the end of the bar | the attack ends | it turns back, 4 passes |
| A miss takes back | every point (Lv 1) | the last point only |
| After a miss, taps wait | 1.2 s | 0.2 s |
| The attack fails after | 2 misses in a row | 4 misses in a row |
| A tap counts | about 0.2 s round a point | at least a third of a second, at every level |

- **Each point cuts at once.** Before, nothing happened until the bar was over. The points share half a normal hit; the end of the bar
  deals the rest, so the whole attack is as strong as before (all points: x1.2, as the sword's).
- The points and the marker on the bar are drawn bigger for every weapon that uses the bar. The easier timing in the table is also the same for all of
  them: wand, twin daggers, war hammer, bare hands (the owner, 2026-12-27: "for now make them all the same"). Only this weapon cuts at each point.
  Since 2026-12-31 the twin daggers have a bar of their own ([54](54_TWIN_DAGGERS.md)).
- Data: `weapon_play.json` `qingxiao_blade`. New keys any bar weapon can use: `tapHits` (cut at each point), `slash` (the cut's effect),
  `missFail` (misses in a row that fail, 2 without it). Code: `cBattleSystem::f_TrackCut`.

## 2. The ultimate: Azure Hexagram

A six-pointed star in the middle of the screen, its points numbered 1 to 6, the next one orange. Light them in order in 9 s, by **tapping
them one by one** or by drawing through them; the last side closes by itself.

| Points lit | What happens |
|---|---|
| 6 | his introduction, six cuts that each leave a small star, then a great star; as strong as the other ultimates (x10) |
| 3 to 5 | his introduction, three cuts |
| 0 to 2 | nothing |

Data: `special_moves.json` `azure_hexagram`; the shape is `"hexagram"` (`gesture.h`). `"everyPoint": true` makes every point a step, so it
can be tapped; it works with any closed shape. The equipment's ability (one sure critical hit x1.8) works as before and is now called
青霄星芒 (Azure Starlight), not 青霄一線.

## 3. Its look

- **In the hand:** `actors3d/weapon_magic_knife.glb` (1,372 triangles, 51 KB), built by `tools/model3d/make_magic_knife.py`: a curved dark
  blade, a glowing jade edge, six runes, a gold crescent guard. The actors are `hero_knife` and `hero_knife_walk`; he moves as with the sword.
- **In the bag:** `item_magic_knife.png` (`tools/make_weapon_icons.py`), no longer the red attack gem. If he is drawn in 2D, he uses the sword's pictures.
- **Effects:** 15 jade effects `qingxiao_*` in `battle.particle`, made by `tools/make_qingxiao_fx.py`.

## 4. Checked by

`unit.magic_knife_test` (the star, misses, and the third of a second at every level), `scenario.battle_magic_knife_bar` (3 cuts and the end) and
`scenario.battle_ultimate_hexagram` (six taps, six hits).
