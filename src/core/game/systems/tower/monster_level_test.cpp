// monster_level_test.cpp -- monsters that follow a strong hero (monster_level.h; docs/gameplay/49 §6.2), with the shipped level table and
// tower_run.json. Exits 0 on success. Runs in assets/ (tests/CMakeLists.txt).
#include "monster_level.h"
#include "tower_run.h"

#include <json.hpp>
#include <cmath>
#include <cstdio>
#include <fstream>

using namespace toms;

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

int main() {
    // the table of docs/gameplay/49 §6.2
    CHECK(f_MonsterLevel(28, 25, 0.7f, 99) == 28, "a hero under the chapter's level: the chapter's level");
    CHECK(f_MonsterLevel(28, 28, 0.7f, 99) == 28, "Lv 28: even");
    CHECK(f_MonsterLevel(28, 40, 0.7f, 99) == 36, "Lv 40: Lv 36");
    CHECK(f_MonsterLevel(28, 60, 0.7f, 99) == 50, "Lv 60: Lv 50");
    CHECK(f_MonsterLevel(28, 38, 0.7f, 99) == 35, "10 levels above: exactly 7 more");
    CHECK(f_MonsterLevel(90, 99, 1.0f, 95) == 95, "never past the last level");

    std::ifstream l_oIn("data/stats.json");
    const nlohmann::json l_jTable = nlohmann::json::parse(l_oIn, nullptr, false)["levelUp"]["table"];   // name-ok
    std::vector<sLevelRow> l_vT;
    for (const auto& l_jR : l_jTable) l_vT.push_back({l_jR.value("next", 0), l_jR.value("atk", 0), l_jR.value("def", 0), l_jR.value("maxhp", 0)});   // name-ok
    CHECK(l_vT.size() == 99, "the shipped level table has 99 rows");
    const auto l_fnFor = [&](int l_iFrom, int l_iHero) { return f_MonsterGrowth(l_vT, {l_iFrom, 28, f_MonsterLevel(28, l_iHero, 0.7f, 99), l_iHero, 0.7f}); };
    const auto l_fnAtk = [&](int l_iLv) { return (float)l_vT[(size_t)l_iLv - 1].m_iAtk; };
    const auto l_fnHp = [&](int l_iLv) { return (float)l_vT[(size_t)l_iLv - 1].m_iMaxhp; };
    const sMonsterGrowth l_oSame = l_fnFor(28, 28);
    CHECK(l_oSame.m_fHpX == 1.0f && l_oSame.m_fAtkX == 1.0f && l_oSame.m_fExpX == 1.0f, "the same level: unchanged");
    const sMonsterGrowth l_oG = l_fnFor(25, 20);
    CHECK(std::fabs(l_oG.m_fHpX - l_fnAtk(28) / l_fnAtk(25)) < 0.001f && l_oG.m_fDefX == l_oG.m_fHpX, "a weak hero: the chapter's level; HP and DEF as the hero's ATK");
    CHECK(std::fabs(l_oG.m_fAtkX - l_fnHp(28) / l_fnHp(25)) < 0.001f, "ATK as his HP");
    CHECK(l_fnFor(28, 60).m_fHpX > 2.0f, "a strong hero meets stronger monsters");
    CHECK(f_MonsterGrowth(l_vT, {28, 28, 99, 99, 1.0f}).m_fExpX == 1.0f, "the last level costs nothing: EXP not multiplied by 0");
    CHECK(f_MonsterGrowth({}, {28, 28, 40, 45, 0.7f}).m_fHpX == 1.0f, "no table: unchanged");
    for (int l_iLv = 29; l_iLv <= 99; ++l_iLv) {   // growing always pays: 30 % of what he gained is his, at every level of the uneven table
        const float l_fHis = l_fnAtk(l_iLv) / l_fnAtk(28), l_fHisHp = l_fnHp(l_iLv) / l_fnHp(28);
        const sMonsterGrowth l_oAt = l_fnFor(28, l_iLv);
        CHECK(l_oAt.m_fHpX <= 1.0f + 0.7f * (l_fHis - 1.0f) + 0.001f && l_oAt.m_fAtkX <= 1.0f + 0.7f * (l_fHisHp - 1.0f) + 0.001f, "at most 70 % of what the hero gained");
    }

    std::ifstream l_oRun("data/tower_run.json");
    const sTowerRunRules l_oR = f_TowerRunFromJson(nlohmann::json::parse(l_oRun, nullptr, false));
    const sTowerStory* l_pSt = nullptr;
    const sTowerChapter* l_pC = f_FindChapter(l_oR, "n_01", &l_pSt);
    CHECK(l_oR.m_fMonsterFollow == 0.7f, "the owner's 70 %");
    CHECK(l_pC && l_pC->m_iLevel == 28 && l_pC->m_strAfter == "ch_07" && l_pSt->m_bDeveloperOpen, "Ten Years Later: Lv 28, after the orphan's last chapter, open at once for a developer");
    // who climbs along (docs/gameplay/49 §6.4): Nia, on the last two chapters' floors, once she chose to
    const auto l_fnYes = [](const std::string& l_strFlag) { return l_strFlag == "n3.nia_climbs"; };
    const auto l_fnNo = [](const std::string&) { return false; };
    const sTowerFriend* l_pF = f_FriendOnFloor(l_oR, "N16", l_fnYes);
    CHECK(l_pF && l_pF->m_strId == "nia" && l_pF->m_iEarlyMs > 0 && !l_pF->m_strActor.empty(), "Nia is there on N16");
    CHECK(f_FriendOnFloor(l_oR, "N25", l_fnYes) && !f_FriendOnFloor(l_oR, "N15", l_fnYes) && !f_FriendOnFloor(l_oR, "F01", l_fnYes), "up to N25; not before N16, not in the first story");
    CHECK(!f_FriendOnFloor(l_oR, "N16", l_fnNo), "she went home: nobody");
    CHECK(f_ChapterOfFloor(l_oR, "N03", &l_pSt) && l_pSt->m_strId == "later" && !f_ChapterOfFloor(l_oR, "F03"), "a floor's story");
    if (g_iFail) { std::printf("%d check(s) failed\n", g_iFail); return 1; }
    std::printf("monster_level_test: all checks passed\n");
    return 0;
}
