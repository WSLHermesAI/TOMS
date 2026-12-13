// level_table_test.cpp -- player_stats.h with a level table (stats.json levelUp.table, docs/gameplay/34 §2): the EXP each
// level needs, what a level adds, the new game's stats, and the old flat rule when there is no table. Exits 0 on success.
#include "player_stats.h"

#include <cstdio>
#include <map>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    {   // the rule alone: Lv 1 needs 10, Lv 2 needs 20; past the table L x 30
        int l_iExp = 25, l_iLv = 1;
        CHECK(toms::f_LevelUpsTable(l_iExp, l_iLv, {10, 20}, 30) == 1 && l_iLv == 2 && l_iExp == 15, "25 EXP: one level, 15 over");
        l_iExp = 20 + 90;
        CHECK(toms::f_LevelUpsTable(l_iExp, l_iLv, {10, 20}, 30) == 2 && l_iLv == 4 && l_iExp == 0, "past the table: L x expPerLevel");
        l_iExp = 1000; l_iLv = 4;
        CHECK(toms::f_LevelUpsTable(l_iExp, l_iLv, {10, 20}, 30, 5) == 1 && l_iLv == 5, "maxLevel caps it");
    }
    {   // the stats with a table
        toms::cPlayerStats l_oS;
        l_oS.f_LevelUp().m_vTable = {{10, 20, 8, 150}, {20, 26, 11, 175}, {40, 33, 15, 205}};
        const toms::sStartStats l_oStart = l_oS.f_Start({12, 4, 120});
        CHECK(l_oStart.m_iAtk == 20 && l_oStart.m_iDef == 8 && l_oStart.m_iMaxhp == 150, "a new game: the table's Lv 1 row");
        int l_iExp = 0, l_iLv = 1;
        std::map<std::string, int> l_mapAttrs;
        const toms::sLevelGains l_oG = l_oS.f_GainExp(30, l_iExp, l_iLv, l_mapAttrs);
        CHECK(l_oG.m_iLevels == 2 && l_iLv == 3 && l_iExp == 0, "30 EXP: Lv 1 -> 3");
        CHECK(l_oG.m_iAtk == 13 && l_oG.m_iDef == 7 && l_oG.m_iMaxhp == 55, "the gains: row 3 minus row 1");
        const toms::sLevelGains l_oPast = l_oS.f_GainExp(40 + 4 * 30, l_iExp, l_iLv, l_mapAttrs);
        CHECK(l_oPast.m_iLevels == 2 && l_oPast.m_iAtk == 2 * 2, "past the table: the flat gains (+2 ATK a level)");
    }
    {   // no table: as before
        toms::cPlayerStats l_oS;
        const toms::sStartStats l_oStart = l_oS.f_Start({12, 4, 120});
        CHECK(l_oStart.m_iAtk == 12 && l_oStart.m_iMaxhp == 120, "no table: the defaults");
        int l_iExp = 0, l_iLv = 1;
        std::map<std::string, int> l_mapAttrs;
        const toms::sLevelGains l_oG = l_oS.f_GainExp(30, l_iExp, l_iLv, l_mapAttrs);
        CHECK(l_oG.m_iLevels == 1 && l_oG.m_iAtk == 2 && l_oG.m_iMaxhp == 10, "no table: 30 EXP a level, +2 ATK, +10 HP");
    }
    if (g_iFail == 0) std::printf("level_table_test: all passed\n");
    return g_iFail == 0 ? 0 : 1;
}
