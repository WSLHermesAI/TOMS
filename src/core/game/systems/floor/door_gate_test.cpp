// door_gate_test.cpp -- door_gate.h: which door tiles are one gate. Exits 0 on success.
#include "door_gate.h"
#include "stage.h"

#include <cstdio>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

int main() {
    sStage l_oSt;
    l_oSt.m_iWidth = 8; l_oSt.m_iHeight = 6;
    l_oSt.m_vTiles = {"########", "#.yy#r##", "#...#r.#", "#b..yb.#", "#......#", "########"};
    for (int l_iX : {2, 3}) {
        const toms::sDoorGate l_oG = toms::f_DoorGateAt(l_oSt, l_iX, 1);
        CHECK(l_oG.m_iX == 2 && l_oG.m_iY == 1 && l_oG.m_iLength == 2 && l_oG.m_bAlongX, "2 x 1: one gate, from either tile");
    }
    for (int l_iY : {1, 2}) {
        const toms::sDoorGate l_oG = toms::f_DoorGateAt(l_oSt, 5, l_iY);
        CHECK(l_oG.m_iX == 5 && l_oG.m_iY == 1 && l_oG.m_iLength == 2 && !l_oG.m_bAlongX && l_oG.f_TileX(1) == 5 && l_oG.f_TileY(1) == 2, "1 x 2: one gate, from either tile");
    }
    CHECK(toms::f_DoorGateAt(l_oSt, 1, 3).m_iLength == 1, "a door alone: one tile");
    CHECK(toms::f_DoorGateAt(l_oSt, 4, 3).m_iLength == 1 && toms::f_DoorGateAt(l_oSt, 5, 3).m_iLength == 1, "two colours side by side: two gates");
    CHECK(toms::f_DoorGateAt(l_oSt, 1, 1).m_iLength == 0 && toms::f_DoorGateAt(l_oSt, 0, 0).m_iLength == 0, "no door");
    std::printf(g_iFail ? "door_gate_test: %d failed\n" : "door_gate_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
