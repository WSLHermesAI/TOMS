// hero_mover_test.cpp -- hero_mover.h: walking by the player's input as an object of its own (held arrows, click-to-move,
// the first-person step). No game: a small floor of its own, the hero moved by the test when the mover asks. Exits 0 on
// success.
#include "hero_mover.h"
#include "game_events.h"   // sFloorLeft

#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

namespace {

// A floor: '#' a wall, 'M' a monster (not crossed by a route, but a route may end on it), '.' floor
struct sFloor {
    std::vector<std::string> m_vRows;
    int m_iX = 1, m_iY = 1;
    char f_At(int l_iX, int l_iY) const {
        return l_iY < 0 || l_iY >= (int)m_vRows.size() || l_iX < 0 || l_iX >= (int)m_vRows[0].size() ? '#' : m_vRows[(size_t)l_iY][(size_t)l_iX];
    }
    toms::sMoveGrid f_Grid() const {
        toms::sMoveGrid l_oG;
        l_oG.m_iWidth = (int)m_vRows[0].size(); l_oG.m_iHeight = (int)m_vRows.size();
        l_oG.m_iHeroX = m_iX; l_oG.m_iHeroY = m_iY;
        l_oG.m_fnWall = [this](int l_iX, int l_iY) { return f_At(l_iX, l_iY) == '#'; };
        l_oG.m_fnPassable = [this](int l_iX, int l_iY) { return f_At(l_iX, l_iY) == '.'; };
        return l_oG;
    }
    void f_Move(int l_iDx, int l_iDy) {   // the game's rule: a wall or a monster stops the step
        const char l_cC = f_At(m_iX + l_iDx, m_iY + l_iDy);
        if (l_cC == '.') { m_iX += l_iDx; m_iY += l_iDy; }
    }
};

}  // namespace

int main() {
    // ---- the route
    sFloor l_oF;
    l_oF.m_vRows = {"#######",
                    "#..#..#",
                    "#..#..#",
                    "#.....#",
                    "#....M#",
                    "#######"};
    std::vector<std::pair<int, int>> l_vPath;
    CHECK(toms::cHeroMover::f_PlanPath(l_oF.f_Grid(), 5, 1, l_vPath), "a route round the wall");
    CHECK(l_vPath.size() == 8 && l_vPath.back() == std::make_pair(5, 1), "the shortest, ending on the target");
    CHECK(!toms::cHeroMover::f_PlanPath(l_oF.f_Grid(), 3, 1, l_vPath), "a wall is never a target");
    CHECK(!toms::cHeroMover::f_PlanPath(l_oF.f_Grid(), 1, 1, l_vPath), "the hero's own tile is no route");
    CHECK(!toms::cHeroMover::f_PlanPath(l_oF.f_Grid(), 9, 9, l_vPath), "off the floor: none");
    CHECK(toms::cHeroMover::f_PlanPath(l_oF.f_Grid(), 5, 4, l_vPath), "a route may end on a monster");

    // ---- click-to-move: a step now, then one every m_iRepeatMs
    int l_iSteps = 0, l_iArrows = 0;
    toms::cEventBus l_oBus;   // the game's bus: the mover asks for steps on it, the test (as the game) moves the hero
    toms::cHeroMover l_oM;
    l_oM.f_Connect(l_oBus);
    toms::cSubscription l_oSub = l_oBus.f_Listen<toms::sHeroStepAsked>([&](const toms::sHeroStepAsked& l_oE) {
        (l_oE.m_bArrow ? l_iArrows : l_iSteps)++; l_oF.f_Move(l_oE.m_iDx, l_oE.m_iDy);
    });
    const toms::cHeroMover::tGrid l_fnGrid = [&]() { return l_oF.f_Grid(); };
    CHECK(l_oM.f_WalkTo(l_fnGrid, 2, 3), "walk to (2, 3)");
    CHECK(l_iSteps == 1 && l_oM.f_Walking() && l_oM.f_TargetX() == 2 && l_oM.f_TargetY() == 3, "its first step at once, the target kept");
    l_oM.f_Update(toms::cHeroMover::m_iRepeatMs - 1, false, l_fnGrid);
    CHECK(l_iSteps == 1, "no step before its time");
    for (int l_iI = 0; l_iI < 10; l_iI++) l_oM.f_Update(toms::cHeroMover::m_iRepeatMs, false, l_fnGrid);
    CHECK(l_oF.m_iX == 2 && l_oF.m_iY == 3 && !l_oM.f_Walking() && l_oM.f_TargetX() == -1, "arrived: the route ends");

    // a monster at the end: the last step is a bump (the hero stays), and the route ends
    l_iSteps = 0;
    CHECK(l_oM.f_WalkTo(l_fnGrid, 5, 4), "walk into the monster");
    for (int l_iI = 0; l_iI < 10; l_iI++) l_oM.f_Update(toms::cHeroMover::m_iRepeatMs, false, l_fnGrid);
    CHECK(std::abs(l_oF.m_iX - 5) + std::abs(l_oF.m_iY - 4) == 1 && !l_oM.f_Walking(), "stopped beside it");

    // a target that walks: the route follows it to where it is now
    l_oF.m_vRows[4][5] = '.'; l_oF.m_vRows[1][5] = 'M';
    l_oF.m_iX = 1; l_oF.m_iY = 3;
    std::pair<int, int> l_pairAt{5, 1};
    CHECK(l_oM.f_WalkTo(l_fnGrid, 5, 1, [&]() { return l_pairAt; }), "walk to a monster that moves");
    l_oF.m_vRows[1][5] = '.'; l_oF.m_vRows[4][2] = 'M'; l_pairAt = {2, 4};
    for (int l_iI = 0; l_iI < 12; l_iI++) l_oM.f_Update(toms::cHeroMover::m_iRepeatMs, false, l_fnGrid);
    CHECK(std::abs(l_oF.m_iX - 2) + std::abs(l_oF.m_iY - 4) == 1 && !l_oM.f_Walking(), "beside it, where it went");
    l_oF.m_vRows[4][2] = '.'; l_oF.m_vRows[4][5] = 'M';

    // something modal ends a route
    l_oF.m_iX = 1; l_oF.m_iY = 1;
    CHECK(l_oM.f_WalkTo(l_fnGrid, 5, 1), "walk again");
    l_oM.f_Update(toms::cHeroMover::m_iRepeatMs, true, l_fnGrid);
    CHECK(!l_oM.f_Walking(), "a modal box ends the route");

    // the world moved: a blocked next tile plans again
    l_oF.m_iX = 1; l_oF.m_iY = 3;
    CHECK(l_oM.f_WalkTo(l_fnGrid, 5, 3), "walk along the row");
    l_oF.m_vRows[3][3] = 'M';   // a roamer steps in the way
    for (int l_iI = 0; l_iI < 12; l_iI++) l_oM.f_Update(toms::cHeroMover::m_iRepeatMs, false, l_fnGrid);
    CHECK(l_oF.m_iX == 5 && l_oF.m_iY == 3, "round the roamer to the target");
    l_oF.m_vRows[3][3] = '.';

    // a floor left (the game's signal): the route ends
    l_oF.m_iX = 1; l_oF.m_iY = 1;
    CHECK(l_oM.f_WalkTo(l_fnGrid, 5, 1) && l_oM.f_Walking(), "walk once more");
    l_oBus.f_Publish(toms::sFloorLeft{"F01"});
    CHECK(!l_oM.f_Walking() && l_oM.f_TargetX() == -1, "sFloorLeft ends the route");

    // ---- held arrows: a press steps at once, a held one repeats after the first wait, then at the pace
    l_oF.m_iX = 1; l_oF.m_iY = 3; l_iArrows = 0;
    CHECK(l_oM.f_WalkTo(l_fnGrid, 5, 3) && l_oM.f_Walking(), "a route under way");
    l_oM.f_SetHeldX(1);
    CHECK(!l_oM.f_Walking(), "a held arrow takes over from the route");
    CHECK(l_iArrows == 1, "a fresh press: one step now");
    l_oM.f_SetHeldX(1);
    CHECK(l_iArrows == 1, "still held: no second step from the press");
    l_oM.f_Update(toms::cHeroMover::m_iInitialDelayMs - 1, false, l_fnGrid);
    CHECK(l_iArrows == 1, "not before the first wait");
    l_oM.f_Update(1, false, l_fnGrid);
    CHECK(l_iArrows == 2 && l_oM.f_HeldX().m_bRepeating, "after the first wait: it repeats");
    l_oM.f_Update(toms::cHeroMover::m_iRepeatMs, false, l_fnGrid);
    CHECK(l_iArrows == 3, "then at the pace");
    l_oM.f_SetHeldY(-1);
    CHECK(l_iArrows == 4, "the other axis: its own press");
    l_oM.f_StopHeld();
    l_oM.f_Update(1000, false, l_fnGrid);
    CHECK(l_iArrows == 4 && l_oM.f_HeldX().m_iDir == 0 && l_oM.f_HeldY().m_iDir == 0, "let go: nothing more");

    // ---- the first-person step: by the way he faces
    int l_iDx = 0, l_iDy = 0;
    toms::cHeroMover::f_FirstPersonStep(0, 0, -1, l_iDx, l_iDy);
    CHECK(l_iDx == 0 && l_iDy == -1, "facing north, forward: north");
    toms::cHeroMover::f_FirstPersonStep(1, 0, -1, l_iDx, l_iDy);
    CHECK(l_iDx == 1 && l_iDy == 0, "facing east, forward: east");
    toms::cHeroMover::f_FirstPersonStep(1, 0, 1, l_iDx, l_iDy);
    CHECK(l_iDx == -1 && l_iDy == 0, "facing east, back: west");
    toms::cHeroMover::f_FirstPersonStep(0, 1, 0, l_iDx, l_iDy);
    CHECK(l_iDx == 1 && l_iDy == 0, "facing north, right: a step east");
    toms::cHeroMover::f_FirstPersonStep(2, -1, 0, l_iDx, l_iDy);
    CHECK(l_iDx == 1 && l_iDy == 0, "facing south, left: a step east");

    // ---- 8 directions, the camera turned 45 degrees (docs/gameplay/38 §2)
    {
        int l_iDx = 0, l_iDy = 0;
        toms::cHeroMover::f_ScreenStep(1, 0, -1, l_iDx, l_iDy);
        CHECK(l_iDx == 1 && l_iDy == -1, "turned: up on the screen is north-east on the map");
        toms::cHeroMover::f_ScreenStep(1, 1, -1, l_iDx, l_iDy);
        CHECK(l_iDx == 1 && l_iDy == 0, "turned: up and right together is east, along the tiles");
        toms::cHeroMover::f_ScreenStep(1, -1, 0, l_iDx, l_iDy);
        CHECK(l_iDx == -1 && l_iDy == -1, "turned: left is north-west");

        sFloor l_oE;
        l_oE.m_vRows = {"########",
                        "#......#",
                        "#..#...#",
                        "#......#",
                        "#####..#",
                        "########"};
        toms::sMoveGrid l_oG = l_oE.f_Grid();
        l_oG.m_bEightWay = true;
        CHECK(toms::cHeroMover::f_PlanPath(l_oG, 6, 4, l_vPath), "an 8-way route");
        CHECK(l_vPath.size() == 6, "its length: 6 steps, got " + std::to_string(l_vPath.size()));
        int l_iX = 1, l_iY = 1, l_iCut = 0;
        for (const auto& [l_iPx, l_iPy] : l_vPath) {
            if (l_oE.f_At(l_iPx, l_iY) == '#' || l_oE.f_At(l_iX, l_iPy) == '#') l_iCut++;
            l_iX = l_iPx; l_iY = l_iPy;
        }
        CHECK(l_iCut == 0, "it cuts no corner");

        l_oE.m_iX = 2; l_oE.m_iY = 1;   // the wall (3, 2) is to his south-east
        l_iDx = 1; l_iDy = 1;
        CHECK(toms::cHeroMover::f_SlideStep(l_oE.f_Grid(), l_iDx, l_iDy) && l_iDx == 1 && l_iDy == 0, "a corner in the way: along it");
        l_oE.m_iX = 1; l_oE.m_iY = 3; l_iDx = -1; l_iDy = -1;
        CHECK(toms::cHeroMover::f_SlideStep(l_oE.f_Grid(), l_iDx, l_iDy) && l_iDx == 0 && l_iDy == -1, "a slanted step into the west wall: north along it");
        l_oE.m_iX = 4; l_oE.m_iY = 3; l_iDx = 0; l_iDy = 1;
        CHECK(toms::cHeroMover::f_SlideStep(l_oE.f_Grid(), l_iDx, l_iDy) && l_iDx == 1 && l_iDy == 0, "a straight step into a wall that ends beside him: round it");
        l_oE.m_iX = 2; l_oE.m_iY = 3; l_iDx = 0; l_iDy = 1;
        CHECK(!toms::cHeroMover::f_SlideStep(l_oE.f_Grid(), l_iDx, l_iDy) && l_iDx == 0 && l_iDy == 1, "a wall that goes on: nowhere");

        // held arrows: one press, one step; two pressed almost together, one step their way
        std::vector<std::pair<int, int>> l_vAsked;
        toms::cEventBus l_oBus8;
        toms::cHeroMover l_oM8;
        l_oM8.f_Connect(l_oBus8);
        toms::cSubscription l_oOn8 = l_oBus8.f_Listen<toms::sHeroStepAsked>([&](const toms::sHeroStepAsked& l_oS) { l_vAsked.emplace_back(l_oS.m_iDx, l_oS.m_iDy); });
        sFloor l_oOpen;
        l_oOpen.m_vRows = {"#######", "#.....#", "#.....#", "#.....#", "#.....#", "#.....#", "#######"};
        l_oOpen.m_iX = l_oOpen.m_iY = 3;
        auto l_fnOpenGrid = [&]() { return l_oOpen.f_Grid(); };
        l_oM8.f_SetView(true, 1);
        l_oM8.f_SetHeldY(-1);
        CHECK(l_vAsked.empty(), "a fresh arrow waits a moment for a second one");
        l_oM8.f_Update(16, false, l_fnOpenGrid);
        l_oM8.f_SetHeldX(1);
        l_oM8.f_Update(16, false, l_fnOpenGrid);
        CHECK(l_vAsked.size() == 1 && l_vAsked[0] == std::make_pair(1, 0), "up, then right 16 ms later: one step east");
        l_oM8.f_StopHeld();
        l_oM8.f_Update(16, false, l_fnOpenGrid);
        l_oM8.f_SetHeldX(-1);
        l_oM8.f_SetHeldX(0);
        l_oM8.f_Update(16, false, l_fnOpenGrid);
        CHECK(l_vAsked.size() == 2 && l_vAsked[1] == std::make_pair(-1, -1), "a tap let go at once is still a step");
        l_vAsked.clear();
        l_oM8.f_SetHeldY(1);
        for (int l_iK = 0; l_iK < 60; l_iK++) l_oM8.f_Update(16, false, l_fnOpenGrid);   // 960 ms held: a slanted way
        CHECK(l_vAsked.size() == 6 && l_vAsked.back() == std::make_pair(-1, 1), "held down: 1 step, then 5 more at a slanted step's pace, got " + std::to_string(l_vAsked.size()));
        l_oM8.f_SetView(false, 0);
        l_vAsked.clear();
        l_oM8.f_SetHeldX(1);
        CHECK(l_vAsked.size() == 1 && l_vAsked[0] == std::make_pair(1, 0), "back to 4 directions: a step at once, as before");
    }

    // ---- nothing to draw without a route or a renderer
    l_oM.f_DrawTarget(nullptr, 0, 0, 32);

    if (g_iFail == 0) std::printf("hero_mover_test: all passed\n");
    return g_iFail == 0 ? 0 : 1;
}
