// tower_run.h -- the tower in climbs (the owner, 2026-11-28; docs/gameplay/27_ATTACK_MOMENT_AND_TOWER_RUN.md §3):
// the stamina a fight costs and its real-time clock, the stories and their chapters on the main screen, and a climb's
// score and rank. Pure logic: no Game, so it is unit-tested (tower_run_test.cpp). data/tower_run.json.
#pragma once
#include "json_fwd.h"
#include <algorithm>
#include <string>
#include <vector>

namespace toms {

// Stamina (體力, Q137, the owner): each fight costs perFight; one point comes back every everySec, also while the game is
// closed (the clock is real time); full: no clock.
struct sStaminaRules {
    int m_iMax = 60;
    int m_iEverySec = 300;
    int m_iPerFight = 1;
};

// What the stamina file keeps (the owner: "a file with how much stamina now and the next recovery time"): the points now
// and when the next comes (seconds since 1970; 0: full, no timer).
struct sStaminaClock {
    int m_iNow = 60;
    long long m_llNextAt = 0;
    // The time passed (since the last look, or while the game was closed) brings its points; the next timer after them.
    // True: something changed (write the file).
    bool f_Catch(const sStaminaRules& l_oR, long long l_llNow);
    // Pay for a fight: false (and nothing paid) when there is not enough. Spending from full starts the timer.
    bool f_Spend(const sStaminaRules& l_oR, long long l_llNow, int l_iCost);
    int f_SecondsToNext(long long l_llNow) const { return m_llNextAt <= 0 ? 0 : (int)std::max(0LL, m_llNextAt - l_llNow); }
};
nlohmann::json f_StaminaToJson(const sStaminaClock& l_oC);
sStaminaClock f_StaminaFromJson(const nlohmann::json& l_jJ, const sStaminaRules& l_oR);   // a missing file: full

// One chapter on the main screen: a story chapter (story/chapters/<id>.json) or a challenge on its floors.
struct sTowerChapter {
    std::string m_strId;                 // "ch_01", or a challenge's own id ("c_01")
    std::string m_strFloorsOf;           // a challenge: the chapter whose floors it climbs ("ch_01"); a story chapter: itself
    std::string m_strAfter;              // opens when this chapter is cleared ("": the first)
    std::string m_strTitle;              // a text key ("": the chapter file's)
    float m_fHpX = 1.0f, m_fAtkX = 1.0f, m_fGoldX = 1.0f;   // a challenge's monsters: stronger, and they pay more
    std::vector<std::string> m_vFloors;  // "list": its floors by id, instead of a chapter file's (the dungeon tower's story map; docs/gameplay/38 §5b)
    int m_iFromFloor = 0;                // "fromFloor": the dungeon tower climbed from this floor up (0: a chapter)
    int m_iCrystals = 0;                 // a challenge cleared: crystals on top of the rank's
};
struct sTowerStory {
    std::string m_strId;                 // "orphan", "challenge"
    std::string m_strTitle;              // a text key
    bool m_bChallenge = false;           // its chapters are challenges (no story)
    std::vector<sTowerChapter> m_vChapters;
};

// A climb's numbers for its score (Q139).
struct sClimbStats {
    int m_iFloors = 0, m_iMonsters = 0, m_iBestCombo = 0, m_iPerfects = 0, m_iDamageTaken = 0, m_iSeconds = 0;
};
struct sRankRule {
    std::string m_strRank;               // "S", "A", ...
    int m_iMinScore = 0;
    int m_iCrystals = 0;                 // what the rank gives (Q139)
};

struct sTowerRunRules {
    bool m_bOn = true;                   // the main screen after the title, climbs by chapter ("off": the old one long run)
    sStaminaRules m_oStamina;
    float m_fKeepGoldOnDeath = 0.5f;     // a death: this share of the climb's gold and crystals is kept (Q134, Q143)
    float m_fKeepCrystalsOnDeath = 0.5f;
    // the score: each floor, monster, combo step, perfect (dodge or parry) adds; each damage point and second takes
    int m_iPerFloor = 100, m_iPerMonster = 10, m_iPerCombo = 5, m_iPerPerfect = 20;
    float m_fPerDamage = 0.1f, m_fPerSecond = 0.05f;
    std::vector<sRankRule> m_vRanks;      // best first
    std::vector<sTowerStory> m_vStories;
};
sTowerRunRules f_TowerRunFromJson(const nlohmann::json& l_jJ);

int f_ClimbScore(const sClimbStats& l_oS, const sTowerRunRules& l_oR);
const sRankRule* f_RankFor(int l_iScore, const sTowerRunRules& l_oR);   // null: no ranks
const sTowerChapter* f_FindChapter(const sTowerRunRules& l_oR, const std::string& l_strId, const sTowerStory** l_ppStory = nullptr);

}  // namespace toms
