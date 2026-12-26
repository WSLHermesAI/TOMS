// door_gate.h -- a key door as wide as its way (the owner, 2026-12-26: "a 2x1 gate only spend[s] 1 key, then [the] 2x1 gate
// should disappear at [the] same time"): door tiles of one colour side by side in a line are one gate. It takes one key,
// opens whole, and is drawn as one door. The rules (floor_rules.cpp), the 3D floor, the mini map and the saves ask here.
#pragma once

struct sStage;

namespace toms {

struct sDoorGate {
    int m_iX = 0, m_iY = 0;        // its first tile (the west one, or the north one)
    int m_iLength = 0;             // how many tiles (0: no door here)
    bool m_bAlongX = true;         // they lie west to east; false: north to south
    int f_TileX(int l_iK) const { return m_iX + (m_bAlongX ? l_iK : 0); }
    int f_TileY(int l_iK) const { return m_iY + (m_bAlongX ? 0 : l_iK); }
};

bool f_IsDoorTile(char l_cC);                                      // a key door's letter
sDoorGate f_DoorGateAt(const sStage& l_oSt, int l_iX, int l_iY);   // the gate this tile is a part of

}  // namespace toms
