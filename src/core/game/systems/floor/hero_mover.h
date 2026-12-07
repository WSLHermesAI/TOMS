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
};

// One held axis: its way (-1, 0, +1), how long it has been held since its last step, whether it repeats already
struct sMoveHoldAxis { int m_iDir = 0; int m_iHoldMs = 0; bool m_bRepeating = false; };

class cHeroMover {
public:
    using tGrid = std::function<sMoveGrid()>;
    static constexpr int m_iInitialDelayMs = 220;   // after a press's first step, before it repeats (a quick tap never steps twice)
    static constexpr int m_iRepeatMs = 110;         // a held arrow's and a route's pace

    // ---- signals: sent and heard on this bus (sHeroStepAsked out; sFloorLeft in). Without one it moves nothing.
    void f_Connect(cEventBus& l_oBus);

    // ---- held arrows (every frame from the host; 0 = not held)
    void f_SetHeldX(int l_iDir);
    void f_SetHeldY(int l_iDir);
    void f_StopHeld() { f_SetHeldX(0); f_SetHeldY(0); }
    const sMoveHoldAxis& f_HeldX() const { return m_oHoldX; }
    const sMoveHoldAxis& f_HeldY() const { return m_oHoldY; }

    // ---- click-to-move
    bool f_WalkTo(const tGrid& l_fnGrid, int l_iTx, int l_iTy);   // its first step at once; false: no route
    void f_Cancel() { m_vPath.clear(); m_iTargetX = m_iTargetY = -1; m_iTimerMs = 0; }
    bool f_Walking() const { return !m_vPath.empty(); }
    int f_TargetX() const { return m_iTargetX; }
    int f_TargetY() const { return m_iTargetY; }
    const std::vector<std::pair<int, int>>& f_Path() const { return m_vPath; }

    // ---- time: the held arrows repeat; the route takes its next step (anything modal ends it)
    void f_Update(int l_iDtMs, bool l_bModal, const tGrid& l_fnGrid);

    // ---- drawing: a soft gold plate on the route's target, on the map's pixels (origin, tile size)
    void f_DrawTarget(cIRenderer* l_pRen, float l_fOx, float l_fOy, float l_fTs) const;

    // ---- rules, without a mover
    // The shortest route from the hero to (tx, ty), first = the next tile (breadth-first, 4-way); false: none
    static bool f_PlanPath(const sMoveGrid& l_oG, int l_iTx, int l_iTy, std::vector<std::pair<int, int>>& l_vOut);
    // The first-person view: an arrow by the way he faces (0 north, 1 east, 2 south, 3 west) -> a step on the map. Up /
    // down: forward / back; left / right: a step aside (the camera never turns on a step).
    static void f_FirstPersonStep(int l_iFacing, int l_iDx, int l_iDy, int& l_iOutDx, int& l_iOutDy);

private:
    void f_PressAxis(sMoveHoldAxis& l_oA, int l_iDir, int l_iDx, int l_iDy);
    void f_TickAxis(sMoveHoldAxis& l_oA, int l_iDtMs, int l_iDx, int l_iDy);
    void f_RouteStep(const tGrid& l_fnGrid);
    void f_Ask(int l_iDx, int l_iDy, bool l_bArrow) { if (m_pBus) m_pBus->f_Publish(sHeroStepAsked{l_iDx, l_iDy, l_bArrow}); }

    sMoveHoldAxis m_oHoldX, m_oHoldY;
    std::vector<std::pair<int, int>> m_vPath;   // the route's tiles still to walk, first = next
    int m_iTargetX = -1, m_iTargetY = -1;
    int m_iTimerMs = 0;
    cEventBus* m_pBus = nullptr;
    cSubscription m_oOnFloorLeft;               // leaves the bus with the mover
};

}  // namespace toms
