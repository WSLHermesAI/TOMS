// run_away.h -- a monster's "runAway" behaviour on the floor (docs/gameplay/31_MONSTER_BEHAVIOURS.md).
//
// The owner, 2026-12-03: a monster that carries a treasure box walks from A to B round its area now and then, and once
// the player comes close it runs away from him, so the player wants to chase it. Its area, its speeds and its timing
// are numbers in data/monster_behaviors.json; a monster takes one by its "behavior" field (enemies.json, or the stage
// file's object).
//
// The other way round, type "chase" (docs/gameplay/38 §4): a pack in the dungeon tower wanders near its place, comes for
// the player once he is within chaseWithin steps and starts the fight when it reaches him; it gives up when he is more than
// giveUpBeyond steps away. On a floor walked in 8 directions it chases in 8.
//
// Unlike the turn-based roamer (roamer.h), it runs on the clock: one tile every wanderStepMs / fleeStepMs, whatever the
// player does. Pure logic: the floor arrives through BehaviorGrid, so it is unit-tested on a hand-written maze
// (run_away_test.cpp) with no Stage, renderer or game loop.
#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "json_fwd.h"

namespace toms {

// One "runAway" entry of data/monster_behaviors.json. Every number can be set there; these are the defaults.
struct sRunAwayParams {
    int m_iAreaRadius = 4;          // "areaRadius": tiles from its home (each way) it wanders in
    int m_iWanderStepMs = 650;      // "wanderStepMs": a tile's time walking round its area
    int m_iPauseMinMs = 1200;       // "pauseMs": [min, max] it waits between two walks (random between)
    int m_iPauseMaxMs = 3500;
    int m_iFleeWithin = 4;          // "fleeWithin": the player this many steps away (or nearer) -> it runs
    int m_iFleeStepMs = 190;        // "fleeStepMs": a tile's time running away (the player's held step is 110 ms)
    int m_iFleeAtLeastMs = 1500;    // "fleeAtLeastMs": once running, it runs at least this long
    int m_iCalmBeyond = 7;          // "calmBeyond": then it calms down once the player is more steps away than this
    int m_iTiredAfterMs = 5000;     // "tiredAfterMs": running this long without a stop, it stops to catch its breath (0: never)
    int m_iRestMs = 1400;           // "restMs": how long it rests
    bool m_bNewHome = true;         // "newHome": after running, its area is round where it stopped (false: it walks back)
    bool m_bMiniMapAlways = true;   // "miniMap": "always" -- its question mark shows in the mini map's range even on tiles not seen yet; "seen": as any monster
    std::string m_strCarry;         // "carry": what it holds up ("chest": a treasure box drawn over its head; "": nothing; else an atlas sprite)
    int m_iChaseWithin = 0;         // "chaseWithin": the player this many steps away (or nearer) -> it comes for him (0: never)
    int m_iChaseStepMs = 260;       // "chaseStepMs": a tile's time coming for him
    int m_iGiveUpBeyond = 9;        // "giveUpBeyond": it lets him go once he is more steps away than this
    float m_fHop = 0.12f;           // "hop": how high it bounces at each step, in tiles
};

// data/monster_behaviors.json: "behaviors": {name: {"type": "runAway" or "chase", ...}}. Unknown types are skipped (logged).
std::map<std::string, sRunAwayParams> f_RunAwayBehaviorsFromJson(const nlohmann::json& l_jJ);

// What the brain may ask about the floor.
class cBehaviorGrid {
public:
    virtual ~cBehaviorGrid() = default;
    virtual int f_Width() const = 0;
    virtual int f_Height() const = 0;
    // The player could walk here (not a wall or a closed door): the steps between him and the monster go through these.
    virtual bool f_Open(int l_iX, int l_iY) const = 0;
    // The monster may step here: open, nothing else on it, not the player's tile, not a stair.
    virtual bool f_Free(int l_iX, int l_iY) const = 0;
    // The floor is walked in 8 directions (a slanted step needs both tiles beside it open)
    virtual bool f_EightWay() const { return false; }
};

class cRunAway {
public:
    enum class eMode { Pause = 0, Wander = 1, Flee = 2, Rest = 3, Chase = 4 };

    cRunAway() = default;
    cRunAway(int l_iX, int l_iY, const sRunAwayParams& l_oP, uint32_t l_uSeed);

    // Moves the clock on by dtMs; a step finished starts the next. True when it started a step to a new tile this call.
    bool f_Update(int l_iDtMs, const cBehaviorGrid& l_oGrid, int l_iPlayerX, int l_iPlayerY);

    // A chaser stands beside the player: whoever moves it starts the fight, and calls f_LetGo first (it rests a moment, so
    // a fight not started, or run from, is not started again at once).
    bool f_Reached() const { return m_bReached; }
    void f_LetGo();

    int f_X() const { return m_iX; }   // the tile it is on (it takes the tile it steps to at the step's start)
    int f_Y() const { return m_iY; }
    int f_HomeX() const { return m_iHomeX; }
    int f_HomeY() const { return m_iHomeY; }
    eMode f_Mode() const { return m_eMode; }
    const sRunAwayParams& f_Params() const { return m_oP; }
    // Where it is drawn, in tiles (its tile's corner): eased from the tile it left to the tile it is on.
    float f_DrawX() const;
    float f_DrawY() const;
    float f_StepT() const;               // 0..1 through the step (1: standing)
    int f_FacingX() const { return m_iFaceX; }   // -1 left, 1 right: the way it last moved sideways
    int f_Steps() const { return m_iSteps; }     // tiles moved since it was made
    int f_PlayerSteps() const { return m_iLastDist; }   // steps to the player when it last looked (-1: no way to him)

    // The player's steps to every tile (-1: no way), from (px, py) through open tiles, l_iMost steps at most (0: all).
    static std::vector<int> f_StepsFrom(const cBehaviorGrid& l_oGrid, int l_iPx, int l_iPy, int l_iMost = 0);

    static const char* f_ModeName(eMode l_eM);

    // Where it is and what it does, for an auto-play run's saved state (run_states.h): its params stay the behaviour's
    nlohmann::json f_StateJson() const;
    void f_SetState(const nlohmann::json& l_jS);

private:
    bool f_Decide(const cBehaviorGrid& l_oGrid, int l_iPx, int l_iPy);   // a step done (or standing): what next
    bool f_FleeStep(const cBehaviorGrid& l_oGrid, const std::vector<int>& l_vDist);
    bool f_ChaseStep(const cBehaviorGrid& l_oGrid, const std::vector<int>& l_vDist);
    bool f_PlanWalk(const cBehaviorGrid& l_oGrid);                         // a random tile of its area, the way there
    bool f_StartStep(int l_iNx, int l_iNy, int l_iMs);
    void f_StartPause();
    uint32_t f_Rnd() { m_uRng = m_uRng * 1664525u + 1013904223u; return m_uRng >> 8; }
    int f_RndRange(int l_iLo, int l_iHi) { return l_iHi <= l_iLo ? l_iLo : l_iLo + (int)(f_Rnd() % (uint32_t)(l_iHi - l_iLo + 1)); }

    sRunAwayParams m_oP;
    int m_iX = 0, m_iY = 0;            // its tile
    int m_iFromX = 0, m_iFromY = 0;    // the tile it is stepping from
    int m_iHomeX = 0, m_iHomeY = 0;    // the middle of its area
    eMode m_eMode = eMode::Pause;
    int m_iStepMs = 0, m_iStepLeftMs = 0;   // the step's length and what is left of it (0: standing)
    int m_iWaitMs = 0;                 // Pause / Rest: what is left
    int m_iFleeMs = 0;                 // how long this run has gone on
    int m_iRunMs = 0;                  // running without a rest
    int m_iLastDir = -1;               // 0 +x, 1 -x, 2 +y, 3 -y
    int m_iFaceX = 1;
    bool m_bReached = false;
    int m_iSteps = 0;
    int m_iLastDist = -1;
    std::vector<std::pair<int, int>> m_vPath;   // Wander: the tiles still to walk
    uint32_t m_uRng = 1u;
};

}  // namespace toms
