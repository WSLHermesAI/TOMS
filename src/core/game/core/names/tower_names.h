// tower_names.h -- the names of the new story's climbs (docs/gameplay/49). Small headers by area: docs/project/17.
#pragma once

namespace toms::field {   // (with field_keys.h's)
inline constexpr const char g_pszMonsterLevel[]  = "monsterLevel";    // tower_run.json: { "follow" }; a scenario's "expect" "tower": the climb's monsters
inline constexpr const char g_pszFromLevel[]     = "fromLevel";       // a chapter: the level its monsters' numbers in enemies.json were made for
inline constexpr const char g_pszDefX[]          = "defX";
inline constexpr const char g_pszExpX[]          = "expX";
inline constexpr const char g_pszDeveloperOpen[] = "developerOpen";   // a story: open at once in a developer's run (Q313)
inline constexpr const char g_pszDeveloper[]     = "developer";       // a scenario: as if run by a developer
inline constexpr const char g_pszFoeHp[]         = "foeHp";           // a scenario's "expect": the first monster's full HP in this fight
inline constexpr const char g_pszEchoes[]        = "echoes";          // a stage: its remembered monsters (memory_echo.h)
inline constexpr const char g_pszAs[]            = "as";              // an echo: the monster whose numbers it has
inline constexpr const char g_pszMore[]          = "more";            // weapon_play.json "levelExp": the last levels' own needs
inline constexpr const char g_pszWonDo[]         = "wonDo";           // minigames.json: story actions once it is closed, every point hit
inline constexpr const char g_pszLostDo[]        = "lostDo";          // ... and when not
inline constexpr const char g_pszStar[]          = "star";            // weapon_upgrade.json "needs": how many star shards; and which item they are
inline constexpr const char g_pszAwakening[]     = "awakening";       // ... { "level", "damage", "fx" }: a weapon of that level (docs/gameplay/49 §6.3)
inline constexpr const char g_pszFriend[]        = "friend";          // a chapter: who may climb along (docs/gameplay/49 §6.4)
inline constexpr const char g_pszFriends[]       = "friends";         // tower_run.json: { "nia": { "actor", "flag", "height", "earlyMs", "word" } }
inline constexpr const char g_pszWord[]          = "word";
inline constexpr const char g_pszHeroOfStory[]   = "heroOfStory";     // actors3d.json: { story id: as "hero" }: another figure of him in that story
inline constexpr const char g_pszBossNumbers[]   = "bossNumbers";     // a floor of the dungeon tower, and its stage: its boss's own hp, atk, def, exp, gold (docs/gameplay/38 §8f)
inline constexpr const char g_pszMemory[]        = "memory";          // battle.json: { "after", "damage" }: the same command seen through
}  // namespace toms::field

namespace toms::download_part {
inline constexpr const char g_pszStory[] = "story/";                  // + a story of tower_run.json: its own figure of the hero, who climbs along
}  // namespace toms::download_part

namespace toms::battle_fx {
inline constexpr const char g_pszEchoStars[] = "echo_stars";          // starlight out of a remembered monster's cracks
}  // namespace toms::battle_fx

namespace toms::battle_event {
inline constexpr const char g_pszFriendSees[] = "friend";                 // who climbs along saw the special attack early
}  // namespace toms::battle_event

namespace toms::state {   // clips of the people's (docs/engine/29 §9)
inline constexpr const char g_pszCheer[] = "cheer";
inline constexpr const char g_pszHopClip[] = "hop";
}  // namespace toms::state
