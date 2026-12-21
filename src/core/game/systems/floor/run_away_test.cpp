// run_away_test.cpp -- run_away.h: a monster that wanders round its area and runs from the player
// (docs/gameplay/31_MONSTER_BEHAVIOURS.md). Hand-written mazes, no game. Exits 0 on success.
#include "run_away.h"

#include <json.hpp>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

namespace {
// '#' wall, '.' floor, 'P' the player's tile (blocks the monster), anything else floor.
struct sMaze : toms::cBehaviorGrid {
    std::vector<std::string> m_vRows;
    int m_iPx = -1, m_iPy = -1;
    explicit sMaze(std::vector<std::string> l_vRows) : m_vRows(std::move(l_vRows)) {}
    int f_Width() const override { return (int)m_vRows[0].size(); }
    int f_Height() const override { return (int)m_vRows.size(); }
    bool f_Open(int l_iX, int l_iY) const override {
        return l_iX >= 0 && l_iY >= 0 && l_iX < f_Width() && l_iY < f_Height() && m_vRows[(size_t)l_iY][(size_t)l_iX] != '#';
    }
    bool f_Free(int l_iX, int l_iY) const override { return f_Open(l_iX, l_iY) && !(l_iX == m_iPx && l_iY == m_iPy); }
};

const std::vector<std::string> g_vRoom = {
    "####################",
    "#..................#",
    "#..................#",
    "#..................#",
    "#..................#",
    "#..................#",
    "#..................#",
    "#..................#",
    "####################",
};
}  // namespace

int main() {
    // ---- the data ----
    {
        const nlohmann::json l_jJ = nlohmann::json::parse(R"({"behaviors": {
            "runAway": {"type": "runAway", "areaRadius": 2, "wanderStepMs": 500, "pauseMs": [100, 200], "fleeWithin": 3,
                        "fleeStepMs": 150, "fleeAtLeastMs": 900, "calmBeyond": 6, "tiredAfterMs": 2000, "restMs": 700,
                        "newHome": false, "miniMap": "seen", "carry": "chest", "hop": 0.2},
            "slowOne": {"fleeStepMs": 400, "calmBeyond": 1, "fleeWithin": 5, "pauseMs": 300},
            "dancer": {"type": "dance"},
            "_note": {"type": "runAway"}}})");
        const auto l_mapB = toms::f_RunAwayBehaviorsFromJson(l_jJ);
        CHECK(l_mapB.size() == 2, "two behaviours read (an unknown type and a _note skipped)");
        const toms::sRunAwayParams& l_oP = l_mapB.at("runAway");
        CHECK(l_oP.m_iAreaRadius == 2 && l_oP.m_iWanderStepMs == 500 && l_oP.m_iPauseMinMs == 100 && l_oP.m_iPauseMaxMs == 200,
              "areaRadius, wanderStepMs, pauseMs");
        CHECK(l_oP.m_iFleeWithin == 3 && l_oP.m_iFleeStepMs == 150 && l_oP.m_iFleeAtLeastMs == 900 && l_oP.m_iCalmBeyond == 6,
              "fleeWithin, fleeStepMs, fleeAtLeastMs, calmBeyond");
        CHECK(l_oP.m_iTiredAfterMs == 2000 && l_oP.m_iRestMs == 700 && !l_oP.m_bNewHome && !l_oP.m_bMiniMapAlways &&
              l_oP.m_strCarry == "chest" && l_oP.m_fHop > 0.19f, "tiredAfterMs, restMs, newHome, miniMap, carry, hop");
        const toms::sRunAwayParams& l_oS = l_mapB.at("slowOne");
        CHECK(l_oS.m_iFleeStepMs == 400 && l_oS.m_iPauseMinMs == 300 && l_oS.m_iPauseMaxMs == 300, "a type left out is runAway; one pause number");
        CHECK(l_oS.m_iCalmBeyond == 5, "calmBeyond is never nearer than fleeWithin");
        CHECK(l_oS.m_bMiniMapAlways && l_oS.m_iRestMs == toms::sRunAwayParams{}.m_iRestMs, "what is not given keeps its default");
    }

    toms::sRunAwayParams l_oP;
    l_oP.m_iAreaRadius = 2; l_oP.m_iWanderStepMs = 400; l_oP.m_iPauseMinMs = 100; l_oP.m_iPauseMaxMs = 300;
    l_oP.m_iFleeWithin = 3; l_oP.m_iFleeStepMs = 150; l_oP.m_iFleeAtLeastMs = 600; l_oP.m_iCalmBeyond = 6;
    l_oP.m_iTiredAfterMs = 0; l_oP.m_iRestMs = 500; l_oP.m_bNewHome = false;

    // ---- wandering: from A to B round its area, never on a wall, never out of the area, at its pace ----
    {
        sMaze l_oM(g_vRoom);
        l_oM.m_iPx = 1; l_oM.m_iPy = 1;   // the player far away in the corner
        toms::cRunAway l_oR(12, 4, l_oP, 7u);
        bool l_bInArea = true, l_bWall = false, l_bFled = false;
        int l_iMoves = 0, l_iLastMoveMs = -100000, l_iShortest = 100000;
        for (int l_iMs = 0; l_iMs < 30000; l_iMs += 16) {
            if (l_oR.f_Update(16, l_oM, l_oM.m_iPx, l_oM.m_iPy)) {
                ++l_iMoves;
                if (l_iMs - l_iLastMoveMs < l_iShortest) l_iShortest = l_iMs - l_iLastMoveMs;
                l_iLastMoveMs = l_iMs;
            }
            if (std::abs(l_oR.f_X() - 12) > 2 || std::abs(l_oR.f_Y() - 4) > 2) l_bInArea = false;
            if (!l_oM.f_Open(l_oR.f_X(), l_oR.f_Y())) l_bWall = true;
            if (l_oR.f_Mode() == toms::cRunAway::eMode::Flee) l_bFled = true;
        }
        CHECK(l_iMoves >= 10, "it walks round its area now and then (" + std::to_string(l_iMoves) + " steps in 30 s)");
        CHECK(l_bInArea, "it stays inside its area (areaRadius 2 round its home)");
        CHECK(!l_bWall, "it never stands on a wall");
        CHECK(!l_bFled, "the player far away: it never runs");
        CHECK(l_iShortest >= 400 - 16, "a wandering step takes wanderStepMs (" + std::to_string(l_iShortest) + " ms at least)");
    }

    // ---- the draw position eases from the tile it left to the tile it is on ----
    {
        sMaze l_oM(g_vRoom);
        toms::cRunAway l_oR(10, 4, l_oP, 3u);
        int l_iMs = 0;
        while (!l_oR.f_Update(16, l_oM, 1, 1) && l_iMs < 10000) l_iMs += 16;
        CHECK(l_oR.f_StepT() < 0.2f, "a step just started: near its start");
        const float l_fDx = l_oR.f_DrawX() - (float)l_oR.f_X(), l_fDy = l_oR.f_DrawY() - (float)l_oR.f_Y();
        CHECK(std::abs(l_fDx) + std::abs(l_fDy) > 0.8f, "drawn on the tile it left at first");
        for (int l_iK = 0; l_iK < 400 / 16 + 1; ++l_iK) l_oR.f_Update(16, l_oM, 1, 1);
        CHECK(std::abs(l_oR.f_DrawX() - (float)l_oR.f_X()) + std::abs(l_oR.f_DrawY() - (float)l_oR.f_Y()) < 0.3f || l_oR.f_Steps() > 1,
              "after its step's time it is drawn on its tile (or already on its next step)");
    }

    // ---- the player comes near: it runs away from him, faster, and keeps away ----
    {
        sMaze l_oM(g_vRoom);
        toms::cRunAway l_oR(10, 4, l_oP, 11u);
        l_oM.m_iPx = 8; l_oM.m_iPy = 4;   // two steps from it
        bool l_bRan = false;
        int l_iStepsAtStart = l_oR.f_Steps();
        for (int l_iMs = 0; l_iMs < 600; l_iMs += 16) l_oR.f_Update(16, l_oM, l_oM.m_iPx, l_oM.m_iPy);
        l_bRan = l_oR.f_Mode() == toms::cRunAway::eMode::Flee;
        CHECK(l_bRan, "the player two steps away: it runs");
        CHECK(l_oR.f_Steps() - l_iStepsAtStart >= 3, "in 600 ms it ran 3 tiles or more (fleeStepMs 150)");
        CHECK(std::abs(l_oR.f_X() - 8) + std::abs(l_oR.f_Y() - 4) > 2, "and it is farther from him than it was");
        // he stands still: once more than calmBeyond away and fleeAtLeastMs over, it calms down
        for (int l_iMs = 0; l_iMs < 4000; l_iMs += 16) l_oR.f_Update(16, l_oM, l_oM.m_iPx, l_oM.m_iPy);
        CHECK(l_oR.f_Mode() != toms::cRunAway::eMode::Flee, "far enough and long enough: it stops running");
        CHECK(l_oR.f_PlayerSteps() > 3, "it stays out of his reach (" + std::to_string(l_oR.f_PlayerSteps()) + " steps)");
    }

    // ---- a chase: it never steps toward the player; cornered in a dead end it stays and can be caught ----
    {
        sMaze l_oM({
            "#########",
            "#.......#",
            "#########",
        });
        toms::cRunAway l_oR(4, 1, l_oP, 5u);
        int l_iPx = 1;   // he walks east along the corridor, one tile every 110 ms (the held key's pace)
        bool l_bTowardHim = false, l_bCaught = false;
        int l_iPrevDist = l_oR.f_X() - l_iPx;
        for (int l_iMs = 0, l_iStepClock = 0; l_iMs < 5000 && !l_bCaught; l_iMs += 16, l_iStepClock += 16) {
            if (l_iStepClock >= 110) {
                l_iStepClock -= 110;
                if (l_iPx + 1 == l_oR.f_X()) l_bCaught = true;   // he bumps it: the fight starts
                else if (l_iPx + 1 < 8) l_iPx++;
            }
            l_oM.m_iPx = l_iPx; l_oM.m_iPy = 1;
            const int l_iOldX = l_oR.f_X();
            l_oR.f_Update(16, l_oM, l_iPx, 1);
            if (l_oR.f_X() < l_iOldX) l_bTowardHim = true;
            l_iPrevDist = l_oR.f_X() - l_iPx;
        }
        (void)l_iPrevDist;
        CHECK(!l_bTowardHim, "running, it never steps toward him");
        CHECK(l_bCaught, "a dead end: he catches it");
        CHECK(l_oR.f_X() == 7, "it ran to the corridor's end before he caught it");
    }

    // ---- it tires: after tiredAfterMs of running it rests restMs, standing still ----
    {
        toms::sRunAwayParams l_oT = l_oP;
        l_oT.m_iTiredAfterMs = 900; l_oT.m_iRestMs = 600; l_oT.m_iCalmBeyond = 30; l_oT.m_iFleeWithin = 30;
        sMaze l_oM(g_vRoom);
        toms::cRunAway l_oR(10, 4, l_oT, 9u);
        l_oM.m_iPx = 9; l_oM.m_iPy = 4;
        bool l_bRested = false, l_bWasResting = false, l_bMovedResting = false;
        int l_iRestStart = -1, l_iStepsAtRest = 0, l_iRestMs = 0, l_iRests = 0;
        for (int l_iMs = 0; l_iMs < 3000; l_iMs += 16) {
            l_oR.f_Update(16, l_oM, l_oM.m_iPx, l_oM.m_iPy);
            const bool l_bResting = l_oR.f_Mode() == toms::cRunAway::eMode::Rest;
            if (l_bResting && !l_bWasResting) {   // a rest starts (it can rest more than once in 3 s)
                ++l_iRests;
                l_iStepsAtRest = l_oR.f_Steps();
                if (!l_bRested) { l_bRested = true; l_iRestStart = l_iMs; }
            }
            if (l_bResting) {
                if (l_iRests == 1) l_iRestMs = l_iMs - l_iRestStart;
                if (l_oR.f_Steps() != l_iStepsAtRest) l_bMovedResting = true;
            }
            l_bWasResting = l_bResting;
        }
        CHECK(!l_bMovedResting, "resting, it does not move");
        CHECK(l_bRested, "after running tiredAfterMs it rests");
        CHECK(l_iRestStart >= 900 - 16 && l_iRestStart < 900 + 200, "it rests at tiredAfterMs (" + std::to_string(l_iRestStart) + " ms)");
        CHECK(l_iRestMs >= 600 - 32, "for restMs (" + std::to_string(l_iRestMs) + " ms)");
    }

    // ---- a chaser: comes for him once he is near, starts the fight beside him, gives up when he is far off ----
    {
        const auto l_mapB = toms::f_RunAwayBehaviorsFromJson(nlohmann::json::parse(R"({"behaviors": {"pack": {"type": "chase", "areaRadius": 1, "pauseMs": 5000,
            "chaseWithin": 5, "chaseStepMs": 200, "giveUpBeyond": 7, "restMs": 800}}})"));
        CHECK(l_mapB.size() == 1 && l_mapB.at("pack").m_iFleeWithin == 0 && l_mapB.at("pack").m_iChaseWithin == 5 && l_mapB.at("pack").m_iGiveUpBeyond == 7, "a \"chase\" behaviour read");
        const toms::sRunAwayParams l_oC = l_mapB.at("pack");
        struct sEight : sMaze { using sMaze::sMaze; bool f_EightWay() const override { return true; } } l_oM(g_vRoom);
        toms::cRunAway l_oR(10, 1, l_oC, 5u);
        l_oM.m_iPx = 3; l_oM.m_iPy = 1;   // 7 steps off: not near enough to notice him
        for (int l_iMs = 0; l_iMs < 3000; l_iMs += 16) l_oR.f_Update(16, l_oM, l_oM.m_iPx, l_oM.m_iPy);
        CHECK(l_oR.f_Mode() != toms::cRunAway::eMode::Chase && !l_oR.f_Reached(), "7 steps away: it does not come");
        l_oM.m_iPx = l_oR.f_X() - 4; l_oM.m_iPy = l_oR.f_Y() + 4;   // 4 slanted steps
        const int l_iSteps = l_oR.f_Steps();
        int l_iMs = 0;
        while (l_iMs < 3000 && !l_oR.f_Reached()) { l_oR.f_Update(16, l_oM, l_oM.m_iPx, l_oM.m_iPy); l_iMs += 16; }
        CHECK(l_oR.f_Reached() && l_oR.f_Mode() == toms::cRunAway::eMode::Chase, "4 steps away: it comes and reaches him");
        CHECK(l_oR.f_Steps() - l_iSteps == 3, "slanted, the straight way: " + std::to_string(l_oR.f_Steps() - l_iSteps) + " steps");
        CHECK(l_iMs >= 600 && l_iMs < 900, "at chaseStepMs a step: " + std::to_string(l_iMs) + " ms");
        l_oR.f_LetGo();
        bool l_bAgain = false;
        for (int l_iT = 0; l_iT < 700; l_iT += 16) { l_oR.f_Update(16, l_oM, l_oM.m_iPx, l_oM.m_iPy); l_bAgain = l_bAgain || l_oR.f_Reached(); }
        CHECK(!l_bAgain, "let go: it leaves him alone for restMs");
        for (int l_iT = 0; l_iT < 6000 && !l_oR.f_Reached(); l_iT += 16) l_oR.f_Update(16, l_oM, l_oM.m_iPx, l_oM.m_iPy);
        CHECK(l_oR.f_Reached(), "then it comes again");
        l_oM.m_iPx = l_oR.f_X() + 8; l_oM.m_iPy = l_oR.f_Y();   // far off at once
        l_oR.f_Update(16, l_oM, l_oM.m_iPx, l_oM.m_iPy);
        CHECK(!l_oR.f_Reached() && l_oR.f_Mode() == toms::cRunAway::eMode::Pause, "more than giveUpBeyond away: it gives up");
    }
    // ---- a wall between: the steps on foot count, not the distance; no corner is cut ----
    {
        struct sEight : sMaze { using sMaze::sMaze; bool f_EightWay() const override { return true; } } l_oM({
            "#########",
            "#...#...#",
            "#...#...#",
            "#...#...#",
            "#.......#",
            "#########"});
        const std::vector<int> l_vD = toms::cRunAway::f_StepsFrom(l_oM, 3, 1), l_vNear = toms::cRunAway::f_StepsFrom(l_oM, 3, 1, 4);
        CHECK(l_vD[1 * 9 + 5] == 8, "round the wall, no corner cut: " + std::to_string(l_vD[1 * 9 + 5]) + " steps");
        CHECK(l_vNear[1 * 9 + 5] == -1 && l_vNear[4 * 9 + 3] == 3, "looked at within 4 steps only");
        toms::sRunAwayParams l_oC;
        l_oC.m_iFleeWithin = 0; l_oC.m_iChaseWithin = 5;
        l_oM.m_iPx = 3; l_oM.m_iPy = 1;
        toms::cRunAway l_oR(5, 1, l_oC, 3u);
        l_oR.f_Update(16, l_oM, 3, 1);
        CHECK(l_oR.f_Mode() != toms::cRunAway::eMode::Chase, "behind the wall it does not come for him");
    }

    // ---- the same seed walks the same way (a floor reloaded, a test) ----
    {
        sMaze l_oM(g_vRoom);
        toms::cRunAway l_oA(10, 4, l_oP, 42u), l_oB(10, 4, l_oP, 42u);
        bool l_bSame = true;
        for (int l_iMs = 0; l_iMs < 10000; l_iMs += 16) {
            l_oA.f_Update(16, l_oM, 1, 1); l_oB.f_Update(16, l_oM, 1, 1);
            if (l_oA.f_X() != l_oB.f_X() || l_oA.f_Y() != l_oB.f_Y()) l_bSame = false;
        }
        CHECK(l_bSame, "the same seed: the same walk");
    }

    if (g_iFail) { std::printf("run_away_test: %d FAILED\n", g_iFail); return 1; }
    std::printf("run_away_test: all passed\n");
    return 0;
}
