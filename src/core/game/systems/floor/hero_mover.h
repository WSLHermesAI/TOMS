// hero_mover.h -- moving the hero on the floor by the player's input, an object of its own (the owner, 2026-12-07: "could
// it be an InputSystem or a PlayerMovingSystem to do all update and render instead [of] put all code in cGame";
// docs/project/12 §8).
//
// Two ways to walk:
//   - held arrows (the keys, the screen's pad): a fresh press steps at once, a held one repeats after m_iInitialDelayMs,
//     then every m_iRepeatMs; each axis on its own, so a held diagonal keeps going;
//   - click-to-move: a tap on a tile plans the shortest route over plain floor (4-way, like the arrows) and walks it, a
//     step every m_iRepeatMs; the clicked tile itself may be anything (the last step goes into it like an arrow: a
//     monster fights, a door opens). The world moves between steps (roamers): a blocked next tile plans again.
//
// A floor whose camera is turned (f_SetView; docs/gameplay/38_DUNGEON_TOWER.md §2) is walked in 8 directions: an arrow
// goes the way it points on the screen, two arrows together the way between them. A slanted step needs both tiles beside
// it open; against a wall he slides along it (f_SlideStep).
//
// Made once (the stage node owns it). It never moves the hero itself and knows nothing of doors, monsters or stairs: the
// game hands it the floor as it is now (sMoveGrid, through a function, so it is made only when needed). It talks to the
// game by signals on the game's bus (f_Connect; event_bus.h, game_events.h): it sends sHeroStepAsked (an arrow's step or
// a route's step), the game moves the hero by its rules (cGame::f_MoveByArrow, f_MovePlayer); it waits for sFloorLeft and
// drops its route. It draws the route's target (f_DrawTarget).
#pragma once

#include "render_iface.h"   // cIRenderer, sQuad
#include "event_bus.h"      // toms::cEventBus, cSubscription

#include <functional>
#include <utility>
#include <vector>

namespace toms {

// The mover's signal: move the hero one step. arrow: an arrow's (the first-person view turns it by his facing); else a
// click-to-move route's (on the map as it is).
struct sHeroStepAsked { int m_iDx = 0, m_iDy = 0; bool m_bArrow = false; };

// The floor as the mover needs it, made by the game when asked
struct sMoveGrid {
    int m_iWidth = 0, m_iHeight = 0;
    int m_iHeroX = 0, m_iHeroY = 0;
    std::function<bool(int, int)> m_fnWall;       // a wall: never a route's target
    std::function<bool(int, int)> m_fnPassable;   // a route may cross it (plain floor, nothing on it)
    bool m_bEightWay = false;                     // a route may take slanted steps
};

// One held axis: its way (-1, 0, +1), how long it has been held since its last step, whether it repeats already
struct sMoveHoldAxis { int m_iDir = 0; int m_iHoldMs = 0; bool m_bRepeating = false; };

class cHeroMover {
public:
    using tGrid = std::function<sMoveGrid()>;
    using tWhere = std::function<std::pair<int, int>()>;   // where a moving target stands now
    static constexpr int m_iInitialDelayMs = 220;   // after a press's first step, before it repeats (a quick tap never steps twice)
    static constexpr int m_iRepeatMs = 110;         // a held arrow's and a route's pace
    static constexpr int m_iSlantMs = 155;          // the wait after a slanted step: it is 1.4 times as long
    static constexpr int m_iPairMs = 45;            // 8 directions: a fresh arrow waits this long for a second one

    // ---- signals: sent and heard on this bus (sHeroStepAsked out; sFloorLeft in). Without one it moves nothing.
    void f_Connect(cEventBus& l_oBus);

    // ---- the floor's view: 4 directions (as before), or 8 with the camera turned so many eighths clockwise from north
    void f_SetView(bool l_bEightWay, int l_iEighths);
    bool f_EightWay() const { return m_bEightWay; }

    // ---- held arrows (every frame from the host; 0 = not held)
    void f_SetHeldX(int l_iDir);
    void f_SetHeldY(int l_iDir);
    void f_StopHeld() { f_SetHeldX(0); f_SetHeldY(0); }
    const sMoveHoldAxis& f_HeldX() const { return m_oHoldX; }
    const sMoveHoldAxis& f_HeldY() const { return m_oHoldY; }

    // ---- click-to-move
    // Its first step at once; false: no route. l_fnWhere: the target moves (a wandering monster): the route follows it.
    bool f_WalkTo(const tGrid& l_fnGrid, int l_iTx, int l_iTy, tWhere l_fnWhere = {});
    void f_Cancel() { m_vPath.clear(); m_fnWhere = nullptr; m_iTargetX = m_iTargetY = -1; m_iTimerMs = 0; }
    bool f_Walking() const { return !m_vPath.empty(); }
    int f_TargetX() const { return m_iTargetX; }
    int f_TargetY() const { return m_iTargetY; }
    const std::vector<std::pair<int, int>>& f_Path() const { return m_vPath; }

    // ---- time: the held arrows repeat; the route takes its next step (anything modal ends it)
    void f_Update(int l_iDtMs, bool l_bModal, const tGrid& l_fnGrid);

    // ---- drawing: a soft gold plate on the route's target, on the map's pixels (origin, tile size)
    void f_DrawTarget(cIRenderer* l_pRen, float l_fOx, float l_fOy, float l_fTs) const;

    // ---- rules, without a mover
    // The shortest route from the hero to (tx, ty), first = the next tile (4-way, or 8-way by the grid); false: none
    static bool f_PlanPath(const sMoveGrid& l_oG, int l_iTx, int l_iTy, std::vector<std::pair<int, int>>& l_vOut);
    // The first-person view: an arrow by the way he faces (0 north, 1 east, 2 south, 3 west) -> a step on the map. Up /
    // down: forward / back; left / right: a step aside (the camera never turns on a step).
    static void f_FirstPersonStep(int l_iFacing, int l_iDx, int l_iDy, int& l_iOutDx, int& l_iOutDy);
    // 8 directions: an arrow on the screen (dx, dy) -> a step on the map, the camera turned so many eighths clockwise
    static void f_ScreenStep(int l_iEighths, int l_iDx, int l_iDy, int& l_iOutDx, int& l_iOutDy);
    // A step a wall stops, along that wall instead: a slanted one loses the way that is blocked, a straight one takes the
    // side its way goes on. False: nowhere to go (the step is left as it was)
    static bool f_SlideStep(const sMoveGrid& l_oG, int& l_iDx, int& l_iDy);

private:
    void f_UpdateEight(int l_iDtMs, const tGrid& l_fnGrid);
    void f_StepEight(int l_iX, int l_iY, const tGrid& l_fnGrid);
    void f_PressAxis(sMoveHoldAxis& l_oA, int l_iDir, int l_iDx, int l_iDy);
    void f_TickAxis(sMoveHoldAxis& l_oA, int l_iDtMs, int l_iDx, int l_iDy);
    void f_RouteStep(const tGrid& l_fnGrid);
    void f_Ask(int l_iDx, int l_iDy, bool l_bArrow) { if (m_pBus) m_pBus->f_Publish(sHeroStepAsked{l_iDx, l_iDy, l_bArrow}); }

    sMoveHoldAxis m_oHoldX, m_oHoldY;
    std::vector<std::pair<int, int>> m_vPath;   // the route's tiles still to walk, first = next
    int m_iTargetX = -1, m_iTargetY = -1;
    tWhere m_fnWhere;                           // the target's tile as it moves (none: it stays)
    int m_iTimerMs = 0, m_iPaceMs = m_iRepeatMs;   // the route's: since its last step, and how long that step takes
    bool m_bEightWay = false;
    int m_iEighths = 0;
    bool m_bFresh = false, m_bRepeating = false;   // 8 directions: an arrow just pressed, not stepped yet; stepped already
    int m_iTapX = 0, m_iTapY = 0;                  // ... the arrows it was pressed with (let go before its step: still a step)
    int m_iHoldMs = 0, m_iHoldPaceMs = m_iInitialDelayMs;
    cEventBus* m_pBus = nullptr;
    cSubscription m_oOnFloorLeft;               // leaves the bus with the mover
};

}  // namespace toms
