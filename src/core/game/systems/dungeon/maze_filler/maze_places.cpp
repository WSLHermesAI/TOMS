// maze_places.cpp -- see maze_places.h.
#include "maze_places.h"

#include "maze_maker/maze_grid.h"   // sMazeRandom

#include <algorithm>
#include <cstdlib>

namespace toms {
namespace {

bool f_OpenRound(const sMaze& l_oM, int l_iX, int l_iY) {   // plain ground all round: he can walk past it
    for (int l_iDy = -1; l_iDy <= 1; l_iDy++)
        for (int l_iDx = -1; l_iDx <= 1; l_iDx++)
            if (!l_oM.f_Open(l_iX + l_iDx, l_iY + l_iDy) || l_oM.m_vRows[(size_t)(l_iY + l_iDy)][(size_t)(l_iX + l_iDx)] != '.') return false;
    return true;
}

constexpr int g_iVaultHalf = 2, g_iVaultDeep = 3, g_iVaultWay = 3, g_iVaultDoor = 2;   // half its width (5 across), its depth, its door's passage, the door's tile in it (the first is where the smooth walls round off)

}  // namespace

cMazePlaces::cMazePlaces(const sMaze& l_oM) {
    const std::vector<int> l_vSteps = cMazeMaker::f_Steps(l_oM, l_oM.m_iStartX, l_oM.m_iStartY), l_vToUp = cMazeMaker::f_Steps(l_oM, l_oM.m_iUpX, l_oM.m_iUpY);
    const int l_iShortest = l_oM.f_Open(l_oM.m_iUpX, l_oM.m_iUpY) ? l_vSteps[(size_t)(l_oM.m_iUpY * l_oM.m_iWidth + l_oM.m_iUpX)] : 0;   // (sMaze::m_iSteps is from the way back, a tile beside the start)
    for (int l_iT = 0; l_iT < (int)l_vSteps.size(); l_iT++) {
        const int l_iX = l_iT % l_oM.m_iWidth, l_iY = l_iT / l_oM.m_iWidth;
        if (l_vSteps[(size_t)l_iT] < 0 || l_vToUp[(size_t)l_iT] < 0 || !f_OpenRound(l_oM, l_iX, l_iY)) continue;
        m_vPlaces.push_back({l_iX, l_iY, l_vSteps[(size_t)l_iT], l_vSteps[(size_t)l_iT] + l_vToUp[(size_t)l_iT] - l_iShortest, l_vToUp[(size_t)l_iT], false, false,
                             l_oM.m_iHall > 0 && std::max(std::abs(l_iX - l_oM.m_iUpX), std::abs(l_iY - l_oM.m_iUpY)) <= l_oM.m_iHall + 1});
    }
}

bool cMazePlaces::f_Take(sMazeRandom& l_oRnd, int l_iOffWay, int l_iWithin, int l_iFromStart, int l_iApart, int& l_iX, int& l_iY) {
    const auto l_fnFree = [&](const sPlace& l_oP) { return !l_oP.m_bNear && !l_oP.m_bTaken && !l_oP.m_bHall && l_oP.m_iSteps >= l_iFromStart; };
    int l_iFurthest = -1;
    for (const sPlace& l_oP : m_vPlaces) if (l_fnFree(l_oP)) l_iFurthest = std::max(l_iFurthest, l_oP.m_iDetour);
    if (l_iFurthest < 0) return false;
    const int l_iLeast = std::min(l_iOffWay, l_iFurthest * 3 / 4);
    std::vector<size_t> l_vMay;
    for (size_t l_nI = 0; l_nI < m_vPlaces.size(); l_nI++)
        if (l_fnFree(m_vPlaces[l_nI]) && m_vPlaces[l_nI].m_iDetour >= l_iLeast && (l_iWithin < 0 || m_vPlaces[l_nI].m_iDetour <= l_iWithin)) l_vMay.push_back(l_nI);
    if (l_vMay.empty()) return l_iWithin >= 0 && f_Take(l_oRnd, l_iOffWay, -1, l_iFromStart, l_iApart, l_iX, l_iY);
    sPlace& l_oTaken = m_vPlaces[l_vMay[(size_t)l_oRnd.f_Range(0, (int)l_vMay.size() - 1)]];
    l_iX = l_oTaken.m_iX;
    l_iY = l_oTaken.m_iY;
    f_Mark(l_iX, l_iY, l_iApart);
    return true;
}

bool cMazePlaces::f_TakeBeforeUp(int l_iBefore, int& l_iX, int& l_iY) {
    const sPlace* l_pBest = nullptr;
    for (const sPlace& l_oP : m_vPlaces)
        if (!l_oP.m_bTaken && l_oP.m_iToUp >= l_iBefore && (!l_pBest || std::make_pair(l_oP.m_iToUp, l_oP.m_iDetour) < std::make_pair(l_pBest->m_iToUp, l_pBest->m_iDetour))) l_pBest = &l_oP;
    if (!l_pBest) return false;
    l_iX = l_pBest->m_iX;
    l_iY = l_pBest->m_iY;
    f_Mark(l_iX, l_iY, 1);
    return true;
}

void cMazePlaces::f_Mark(int l_iX, int l_iY, int l_iApart) {
    for (sPlace& l_oP : m_vPlaces) {
        const int l_iFar = std::max(std::abs(l_oP.m_iX - l_iX), std::abs(l_oP.m_iY - l_iY));
        l_oP.m_bNear = l_oP.m_bNear || l_iFar < l_iApart;
        l_oP.m_bTaken = l_oP.m_bTaken || l_iFar <= 1;   // (two things side by side could close a way)
    }
}

void cMazePlaces::f_Fresh() {
    for (sPlace& l_oP : m_vPlaces) l_oP.m_bNear = false;
}

bool f_CutVault(sMaze& l_oM, sMazeRandom& l_oRnd, sMazeVault& l_oOut) {
    static const int l_arrDx[4] = {0, 1, 0, -1}, l_arrDy[4] = {-1, 0, 1, 0};
    struct sWay { int m_iX, m_iY, m_iDir; };   // the open tile before the door, the way in
    // a tile of the room's own measure: l_iIn tiles in from the open tile, l_iSide beside the middle
    const auto l_fnAt = [&](const sWay& l_oW, int l_iIn, int l_iSide) {
        return std::make_pair(l_oW.m_iX + l_arrDx[l_oW.m_iDir] * l_iIn - l_arrDy[l_oW.m_iDir] * l_iSide, l_oW.m_iY + l_arrDy[l_oW.m_iDir] * l_iIn + l_arrDx[l_oW.m_iDir] * l_iSide);
    };
    const auto l_fnRock = [&](const sWay& l_oW, int l_iIn, int l_iSide) {   // rock, and not the map's edge
        const auto [l_iX, l_iY] = l_fnAt(l_oW, l_iIn, l_iSide);
        return l_iX >= 1 && l_iY >= 1 && l_iX < l_oM.m_iWidth - 1 && l_iY < l_oM.m_iHeight - 1 && l_oM.m_vRows[(size_t)l_iY][(size_t)l_iX] == '#';
    };
    const auto l_fnFits = [&](const sWay& l_oW) {
        for (int l_iIn = 1; l_iIn <= g_iVaultWay; l_iIn++)
            for (int l_iSide = -1; l_iSide <= 1; l_iSide++) if (!l_fnRock(l_oW, l_iIn, l_iSide)) return false;
        for (int l_iIn = g_iVaultWay; l_iIn <= g_iVaultWay + g_iVaultDeep + 1; l_iIn++)   // the room with a tile of rock round it
            for (int l_iSide = -g_iVaultHalf - 1; l_iSide <= g_iVaultHalf + 1; l_iSide++) if (!l_fnRock(l_oW, l_iIn, l_iSide)) return false;
        return true;
    };
    std::vector<sWay> l_vWays;
    for (int l_iY = 1; l_iY < l_oM.m_iHeight - 1; l_iY++)
        for (int l_iX = 1; l_iX < l_oM.m_iWidth - 1; l_iX++) {
            if (l_oM.m_vRows[(size_t)l_iY][(size_t)l_iX] != '.') continue;
            for (int l_iDir = 0; l_iDir < 4; l_iDir++) {
                const sWay l_oW{l_iX, l_iY, l_iDir};
                const auto [l_iLx, l_iLy] = l_fnAt(l_oW, 0, -1);   // the wall is straight there: open ground on both sides of the tile before the door
                const auto [l_iRx, l_iRy] = l_fnAt(l_oW, 0, 1);
                if (l_oM.f_Open(l_iLx, l_iLy) && l_oM.f_Open(l_iRx, l_iRy) && l_fnFits(l_oW)) l_vWays.push_back(l_oW);
            }
        }
    if (l_vWays.empty()) return false;
    const sWay l_oW = l_vWays[(size_t)l_oRnd.f_Range(0, (int)l_vWays.size() - 1)];
    const auto l_fnCut = [&](int l_iIn, int l_iSide) {
        const auto [l_iX, l_iY] = l_fnAt(l_oW, l_iIn, l_iSide);
        l_oM.m_vRows[(size_t)l_iY][(size_t)l_iX] = '.';
        l_oM.m_iOpen++;
    };
    for (int l_iIn = 1; l_iIn <= g_iVaultWay; l_iIn++) l_fnCut(l_iIn, 0);
    for (int l_iIn = g_iVaultWay + 1; l_iIn <= g_iVaultWay + g_iVaultDeep; l_iIn++)
        for (int l_iSide = -g_iVaultHalf; l_iSide <= g_iVaultHalf; l_iSide++) l_fnCut(l_iIn, l_iSide);
    const auto [l_iDx, l_iDy] = l_fnAt(l_oW, g_iVaultDoor, 0);
    l_oOut.m_iDoorX = l_iDx;
    l_oOut.m_iDoorY = l_iDy;
    for (int l_iSide : {-1, 1, 0}) l_oOut.m_vChests.push_back(l_fnAt(l_oW, g_iVaultWay + g_iVaultDeep, l_iSide * 2));
    return true;
}

}  // namespace toms
