// monster_level.h -- monsters that follow a strong hero (docs/gameplay/49_TEN_YEARS_LATER.md §6.2; the owner, 2026-12-28, Q314).
// A chapter has a level of its own. When a climb starts, its monsters get that level plus a share ("follow", 70 %) of the levels the
// hero has above it, and keep it for that climb. How much stronger a level is comes from the hero's own level table
// (stats.json levelUp.table), so a fight stays the same length and hurts the same share of the HP at every level. His weapons, points
// and gear are not counted: those are his to keep. Pure logic: no game (monster_level_test.cpp).
#pragma once
#include "player_stats.h"   // toms::sLevelRow
#include <vector>

namespace toms {

// The numbers of a monster made for one level, times these, are its numbers at another
struct sMonsterGrowth {
    float m_fHpX = 1.0f, m_fAtkX = 1.0f, m_fDefX = 1.0f, m_fExpX = 1.0f;
};

// The monsters' level: never under the chapter's, never above the hero's when he is above it; at most the table's last
int f_MonsterLevel(int l_iChapterLv, int l_iHeroLv, float l_fFollow, int l_iMaxLv);
// The numbers of a chapter's monsters for a hero. HP and DEF grow as the hero's ATK, ATK as his HP, EXP as what a level costs him.
// The level table is uneven (almost flat after Lv 60), so past the chapter's level they never get more than that same share of what the
// hero himself gained: a level is never lost to the monsters.
struct sMonsterGrowthIn {
    int m_iFromLv = 0;      // the level their numbers were made for
    int m_iChapterLv = 0;
    int m_iMonsterLv = 0;   // f_MonsterLevel's
    int m_iHeroLv = 0;
    float m_fFollow = 0.7f;
};
sMonsterGrowth f_MonsterGrowth(const std::vector<sLevelRow>& l_vTable, const sMonsterGrowthIn& l_oIn);

}  // namespace toms
