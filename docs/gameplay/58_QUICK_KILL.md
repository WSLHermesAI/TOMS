中文：[zh_TW/58_QUICK_KILL.md](zh_TW/58_QUICK_KILL.md)

# 58. A weak monster is cut down on the map (built 2027-01-02)

**State: built on Windows. Not on the web, not yet played by a person.**

The owner (2027-01-02): when the levels are too far apart, the game asks on coming near whether to settle it quickly. Yes plays an animation on the
map, the monster is cut down, and the hero gets the experience.

## 1. What the player sees

1. He walks into a far weaker monster. A dialog asks: **Quick kill** or **Normal battle** (Enter: quick; Esc: the battle).
2. Quick: he steps forward and strikes, a slash crosses the monster, it flashes, sinks and fades. No battle screen.
3. The map shows the experience and gold. The win is the same as a battle's: experience, gold, drops, cards, events. Only the S grade is not given.

The climb's stamina is paid as for any fight.

## 2. Which monsters

Monsters have no level, so their strength is compared:

| Rule | Value (`battle.json` `"quickKill"`) |
|---|---|
| Normal hits needed to beat it and its whole company | at most `hits`: 1.5 |
| The hardest hit of any of them | at most `hurt`: 3 % of his full HP |

**Always a real battle:** bosses and the fights before them, stair guards, metal monsters, echoes, monsters with a story in their battle or a talk before it,
the arena, and auto-play. `"on": false` turns the question off.

## 3. The code

| File | What |
|---|---|
| `systems/floor/quick_kill.h` | `cQuickKill`: whether the fight is easy enough, and the animation's clock |
| `core/game_quick_kill.cpp` | the question, the win, the sounds |
| `cBattleSystem::f_QuickFoe`, `f_WinAtOnce` | the numbers compared, and the win |

Tests: `unit.quick_kill_test`, `scenario.walk_quick_kill`, `scenario.walk_quick_kill_no`.
