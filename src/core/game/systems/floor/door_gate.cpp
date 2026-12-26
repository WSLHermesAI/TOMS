// door_gate.cpp -- see door_gate.h.
#include "door_gate.h"

#include "stage.h"

namespace toms {

bool f_IsDoorTile(char l_cC) { return l_cC == 'y' || l_cC == 'b' || l_cC == 'r'; }   // name-ok: the door tile letters

sDoorGate f_DoorGateAt(const sStage& l_oSt, int l_iX, int l_iY) {
    sDoorGate l_oG;
    const char l_cC = l_oSt.f_At(l_iX, l_iY);
    if (!f_IsDoorTile(l_cC)) return l_oG;
    l_oG.m_iX = l_iX;
    l_oG.m_iY = l_iY;
    l_oG.m_iLength = 1;
    l_oG.m_bAlongX = l_oSt.f_At(l_iX - 1, l_iY) == l_cC || l_oSt.f_At(l_iX + 1, l_iY) == l_cC ||
                     !(l_oSt.f_At(l_iX, l_iY - 1) == l_cC || l_oSt.f_At(l_iX, l_iY + 1) == l_cC);
    const int l_iDx = l_oG.m_bAlongX ? 1 : 0, l_iDy = l_oG.m_bAlongX ? 0 : 1;
    while (l_oSt.f_At(l_oG.m_iX - l_iDx, l_oG.m_iY - l_iDy) == l_cC) { l_oG.m_iX -= l_iDx; l_oG.m_iY -= l_iDy; }
    while (l_oSt.f_At(l_oG.f_TileX(l_oG.m_iLength), l_oG.f_TileY(l_oG.m_iLength)) == l_cC) l_oG.m_iLength++;
    return l_oG;
}

}  // namespace toms
