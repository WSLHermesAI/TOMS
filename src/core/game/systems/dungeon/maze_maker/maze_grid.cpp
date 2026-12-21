// maze_grid.cpp -- see maze_grid.h.
#include "maze_grid.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <numeric>
#include <tuple>
#include <utility>

namespace toms {
namespace {

// cos and sin of 256 angles, times 4096
const std::array<std::pair<int, int>, 256>& f_Turns() {
    static const std::array<std::pair<int, int>, 256> l_arrT = [] {
        std::array<std::pair<int, int>, 256> l_arrOut{};
        for (int l_iA = 0; l_iA < 256; l_iA++) {
            const double l_dA = (double)l_iA * 6.283185307179586 / 256.0;
            l_arrOut[(size_t)l_iA] = {(int)std::lround(std::cos(l_dA) * 4096.0), (int)std::lround(std::sin(l_dA) * 4096.0)};
        }
        return l_arrOut;
    }();
    return l_arrT;
}

// The angle (0..255) of a way: its quarter, then halving within it
int f_AngleOf(int l_iDx, int l_iDy) {
    int l_iQuarter = 0;
    while (!(l_iDx > 0 && l_iDy >= 0) && l_iQuarter < 4) {   // turned a quarter back until it lies in the first
        const int l_iT = l_iDx;
        l_iDx = l_iDy;
        l_iDy = -l_iT;
        l_iQuarter++;
    }
    int l_iLow = 0, l_iHigh = 64;
    while (l_iHigh - l_iLow > 1) {
        const int l_iMid = (l_iLow + l_iHigh) / 2;
        const auto& [l_iCos, l_iSin] = f_Turns()[(size_t)l_iMid];
        if ((int64_t)l_iCos * l_iDy - (int64_t)l_iSin * l_iDx >= 0) l_iLow = l_iMid;
        else l_iHigh = l_iMid;
    }
    return (l_iLow + l_iQuarter * 64) % 256;
}

int f_PassageRadius(const sMazeShape& l_oS) { return std::max(sMazeGrid::m_iOne * 3 / 4, (int)std::lround(l_oS.m_fPassageWidth * (float)sMazeGrid::m_iOne) / 2); }
int f_Wander(const sMazeShape& l_oS) { return std::max(0, (int)std::lround(l_oS.m_fWander * 326.0f)); }   // half of it, radians -> 4096ths of a turn

}  // namespace

uint32_t sMazeRandom::f_Next() {
    const uint64_t l_u64Old = m_u64State;
    m_u64State = l_u64Old * 6364136223846793005ull + 1442695040888963407ull;
    const uint32_t l_uX = (uint32_t)(((l_u64Old >> 18u) ^ l_u64Old) >> 27u), l_uRot = (uint32_t)(l_u64Old >> 59u);
    return (l_uX >> l_uRot) | (l_uX << ((32u - l_uRot) & 31u));
}

void sMazeGrid::f_Disk(int l_iX, int l_iY, int l_iR) {   // a tile's place is its middle
    const int64_t l_i64R2 = (int64_t)l_iR * l_iR;
    for (int l_iTy = (l_iY - l_iR) / m_iOne - 1; l_iTy <= (l_iY + l_iR) / m_iOne + 1; l_iTy++)
        for (int l_iTx = (l_iX - l_iR) / m_iOne - 1; l_iTx <= (l_iX + l_iR) / m_iOne + 1; l_iTx++) {
            const int64_t l_i64Dx = l_iTx * m_iOne - l_iX, l_i64Dy = l_iTy * m_iOne - l_iY;
            if (f_Inside(l_iTx, l_iTy) && l_i64Dx * l_i64Dx + l_i64Dy * l_i64Dy <= l_i64R2) f_At(l_iTx, l_iTy) = 1;
        }
}

void sMazeGrid::f_Room(const sMazeRoom& l_oR, eRoomShape l_eShape) {
    for (int l_iTy = (l_oR.m_iY - l_oR.m_iHh) / m_iOne; l_iTy <= (l_oR.m_iY + l_oR.m_iHh) / m_iOne; l_iTy++)
        for (int l_iTx = (l_oR.m_iX - l_oR.m_iHw) / m_iOne; l_iTx <= (l_oR.m_iX + l_oR.m_iHw) / m_iOne; l_iTx++) {
            if (!f_Inside(l_iTx, l_iTy)) continue;
            // how far out of the middle, 0..1000 at the room's edge
            const int l_iU = std::abs(l_iTx * m_iOne - l_oR.m_iX) * 1000 / std::max(1, l_oR.m_iHw), l_iV = std::abs(l_iTy * m_iOne - l_oR.m_iY) * 1000 / std::max(1, l_oR.m_iHh);
            if (l_iU > 1000 || l_iV > 1000) continue;
            bool l_bIn = false;
            switch (l_eShape) {
                case eRoomShape::Cut:     l_bIn = l_iU + l_iV <= 1450; break;
                case eRoomShape::Round:   l_bIn = l_iU * l_iU + l_iV * l_iV <= 1000000; break;
                case eRoomShape::Diamond: l_bIn = l_iU + l_iV <= 1050; break;
                case eRoomShape::Cross:   l_bIn = l_iU < 450 || l_iV < 450; break;
            }
            if (l_bIn) f_At(l_iTx, l_iTy) = 1;
        }
}

void sMazeGrid::f_Passage(sMazeRandom& l_oRnd, int l_iX, int l_iY, int l_iToX, int l_iToY, int l_iR, int l_iWander) {
    int l_iAngle = f_AngleOf(l_iToX - l_iX, l_iToY - l_iY) * 16;   // 4096 to a turn
    for (int l_iK = 0; l_iK < 900; l_iK++) {
        const int64_t l_i64Dx = l_iToX - l_iX, l_i64Dy = l_iToY - l_iY, l_i64D2 = l_i64Dx * l_i64Dx + l_i64Dy * l_i64Dy;
        if (l_i64D2 < (int64_t)(m_iOne * 6 / 5) * (m_iOne * 6 / 5)) break;
        l_iAngle += l_oRnd.f_Range(-l_iWander, l_iWander);
        int l_iOff = (f_AngleOf((int)l_i64Dx, (int)l_i64Dy) * 16 - l_iAngle) % 4096;
        if (l_iOff > 2048) l_iOff -= 4096;
        if (l_iOff < -2048) l_iOff += 4096;
        l_iAngle += l_i64D2 > (int64_t)(6 * m_iOne) * (6 * m_iOne) ? l_iOff / 4 : l_iOff * 4 / 5;
        const auto& [l_iCos, l_iSin] = f_Turns()[(size_t)((((l_iAngle / 16) % 256) + 256) % 256)];
        l_iX += l_iCos * 179 / 4096;   // 0.7 of a tile a step
        l_iY += l_iSin * 179 / 4096;
        f_Disk(l_iX, l_iY, l_iR);
    }
    f_Disk(l_iToX, l_iToY, l_iR);
}

std::vector<std::vector<int>> sMazeGrid::f_Regions() const {
    std::vector<std::vector<int>> l_vOut;
    std::vector<uint8_t> l_vDone(m_vOpen.size(), 0);
    static const int l_arrWays[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (int l_iS = 0; l_iS < (int)m_vOpen.size(); l_iS++) {
        if (!m_vOpen[(size_t)l_iS] || l_vDone[(size_t)l_iS]) continue;
        std::vector<int> l_vR{l_iS};
        l_vDone[(size_t)l_iS] = 1;
        for (size_t l_nI = 0; l_nI < l_vR.size(); l_nI++) {
            const int l_iX = l_vR[l_nI] % m_iW, l_iY = l_vR[l_nI] / m_iW;
            for (const auto& l_arrW : l_arrWays) {
                if (!f_Is(l_iX + l_arrW[0], l_iY + l_arrW[1])) continue;
                const int l_iN = (l_iY + l_arrW[1]) * m_iW + l_iX + l_arrW[0];
                if (!l_vDone[(size_t)l_iN]) { l_vDone[(size_t)l_iN] = 1; l_vR.push_back(l_iN); }
            }
        }
        l_vOut.push_back(std::move(l_vR));
    }
    std::stable_sort(l_vOut.begin(), l_vOut.end(), [](const std::vector<int>& l_vA, const std::vector<int>& l_vB) { return l_vA.size() > l_vB.size(); });
    return l_vOut;
}

void sMazeGrid::f_Tidy() {
    for (int l_iPass = 0; l_iPass < 2; l_iPass++) {
        const sMazeGrid l_oWas = *this;
        for (int l_iY = m_iEdge; l_iY < m_iH - m_iEdge; l_iY++)
            for (int l_iX = m_iEdge; l_iX < m_iW - m_iEdge; l_iX++) {
                const int l_iN = (int)l_oWas.f_Is(l_iX + 1, l_iY) + (int)l_oWas.f_Is(l_iX - 1, l_iY) + (int)l_oWas.f_Is(l_iX, l_iY + 1) + (int)l_oWas.f_Is(l_iX, l_iY - 1);
                if (!l_oWas.f_Is(l_iX, l_iY) && l_iN >= 3) f_At(l_iX, l_iY) = 1;
                else if (l_oWas.f_Is(l_iX, l_iY) && l_iN <= 1) f_At(l_iX, l_iY) = 0;
            }
    }
}

bool sMazeGrid::f_Clear3x3(int l_iX, int l_iY) const {
    for (int l_iDy = -1; l_iDy <= 1; l_iDy++)
        for (int l_iDx = -1; l_iDx <= 1; l_iDx++)
            if (!f_Is(l_iX + l_iDx, l_iY + l_iDy)) return false;
    return true;
}

void sMazeGrid::f_MakeRooms(const sMazeShape& l_oS, sMazeRandom& l_oRnd, std::vector<sMazeRoom>& l_vRooms) {
    const int l_iWant = l_oRnd.f_Range(l_oS.m_oRooms.m_iLow, l_oS.m_oRooms.m_iHigh);
    const int l_iLow = l_oS.m_oRoomSize.m_iLow * m_iOne / 2, l_iHigh = l_oS.m_oRoomSize.m_iHigh * m_iOne / 2, l_iMargin = 3 * m_iOne;
    for (int l_iK = 0; l_iK < 1500 && (int)l_vRooms.size() < l_iWant; l_iK++) {
        sMazeRoom l_oR{0, 0, 0, 0};
        l_oR.m_iHw = l_oRnd.f_Range(l_iLow, l_iHigh);
        l_oR.m_iHh = l_oRnd.f_Range(l_iLow, l_iHigh);
        l_oR.m_iX = l_oRnd.f_Range(l_oR.m_iHw + l_iMargin, m_iW * m_iOne - l_oR.m_iHw - l_iMargin - m_iOne);
        l_oR.m_iY = l_oRnd.f_Range(l_oR.m_iHh + l_iMargin, m_iH * m_iOne - l_oR.m_iHh - l_iMargin - m_iOne);
        const bool l_bFree = std::none_of(l_vRooms.begin(), l_vRooms.end(), [&](const sMazeRoom& l_oO) {
            const int64_t l_i64Dx = l_oR.m_iX - l_oO.m_iX, l_i64Dy = l_oR.m_iY - l_oO.m_iY;
            const int64_t l_i64Far = std::max(l_oR.m_iHw, l_oR.m_iHh) + std::max(l_oO.m_iHw, l_oO.m_iHh) + m_iOne * 3 / 2;
            return l_i64Dx * l_i64Dx + l_i64Dy * l_i64Dy <= l_i64Far * l_i64Far;
        });
        if (l_bFree) l_vRooms.push_back(l_oR);
    }
    for (const sMazeRoom& l_oR : l_vRooms)
        f_Room(l_oR, l_oS.m_vRoomShapes.empty() ? eRoomShape::Cut : l_oS.m_vRoomShapes[(size_t)l_oRnd.f_Range(0, (int)l_oS.m_vRoomShapes.size() - 1)]);
    std::vector<std::tuple<int64_t, int, int>> l_vWays;
    for (int l_iI = 0; l_iI < (int)l_vRooms.size(); l_iI++)
        for (int l_iJ = 0; l_iJ < l_iI; l_iJ++) {
            const int64_t l_i64Dx = l_vRooms[(size_t)l_iI].m_iX - l_vRooms[(size_t)l_iJ].m_iX, l_i64Dy = l_vRooms[(size_t)l_iI].m_iY - l_vRooms[(size_t)l_iJ].m_iY;
            l_vWays.emplace_back(l_i64Dx * l_i64Dx + l_i64Dy * l_i64Dy, l_iI, l_iJ);
        }
    std::sort(l_vWays.begin(), l_vWays.end());
    std::vector<int> l_vGroup(l_vRooms.size());
    std::iota(l_vGroup.begin(), l_vGroup.end(), 0);
    auto l_fnGroup = [&](int l_iA) { while (l_vGroup[(size_t)l_iA] != l_iA) l_iA = l_vGroup[(size_t)l_iA]; return l_iA; };
    int l_iMore = 0;
    for (const auto& [l_i64D, l_iI, l_iJ] : l_vWays) {
        const int l_iGi = l_fnGroup(l_iI), l_iGj = l_fnGroup(l_iJ);
        if (l_iGi != l_iGj) l_vGroup[(size_t)l_iGi] = l_iGj;
        else if (l_iMore < l_oS.m_iLoops && l_oRnd.f_Range(0, 3) == 0) l_iMore++;
        else continue;
        const sMazeRoom &l_oA = l_vRooms[(size_t)l_iI], &l_oB = l_vRooms[(size_t)l_iJ];
        f_Passage(l_oRnd, l_oA.m_iX, l_oA.m_iY, l_oB.m_iX, l_oB.m_iY, f_PassageRadius(l_oS), f_Wander(l_oS));
    }
}

void sMazeGrid::f_MakeCave(const sMazeShape& l_oS, sMazeRandom& l_oRnd) {
    const int l_iRock = (int)std::lround(l_oS.m_fRock * 10000.0f);
    const int64_t l_i64Rx = m_iW - 2 * m_iEdge, l_i64Ry = m_iH - 2 * m_iEdge;
    for (int l_iY = 0; l_iY < m_iH; l_iY++)
        for (int l_iX = 0; l_iX < m_iW; l_iX++) {
            const bool l_bOpen = l_oRnd.f_Range(0, 9999) >= l_iRock;
            const int64_t l_i64Dx = 2 * l_iX + 1 - m_iW, l_i64Dy = 2 * l_iY + 1 - m_iH;
            const bool l_bIn = l_i64Dx * l_i64Dx * l_i64Ry * l_i64Ry + l_i64Dy * l_i64Dy * l_i64Rx * l_i64Rx <= l_i64Rx * l_i64Rx * l_i64Ry * l_i64Ry;
            if (f_Inside(l_iX, l_iY)) f_At(l_iX, l_iY) = l_bOpen && l_bIn ? 1 : 0;
        }
    for (int l_iK = 0; l_iK < l_oS.m_iSmooth; l_iK++) {
        const sMazeGrid l_oWas = *this;
        for (int l_iY = m_iEdge; l_iY < m_iH - m_iEdge; l_iY++)
            for (int l_iX = m_iEdge; l_iX < m_iW - m_iEdge; l_iX++) {
                int l_iN = 0;
                for (int l_iDy = -1; l_iDy <= 1; l_iDy++) for (int l_iDx = -1; l_iDx <= 1; l_iDx++) l_iN += l_oWas.f_Is(l_iX + l_iDx, l_iY + l_iDy) ? 1 : 0;
                f_At(l_iX, l_iY) = l_iN >= 5 ? 1 : 0;
            }
    }
    const std::vector<std::vector<int>> l_vRegions = f_Regions();
    for (size_t l_nR = 1; l_nR < l_vRegions.size(); l_nR++) {
        const std::vector<int>& l_vR = l_vRegions[l_nR];
        if (l_vR.size() < 14) {   // too small to be a cave: closed
            for (int l_iT : l_vR) m_vOpen[(size_t)l_iT] = 0;
            continue;
        }
        const int l_iFrom = l_vR[l_vR.size() / 2], l_iX = l_iFrom % m_iW, l_iY = l_iFrom / m_iW;
        int l_iBest = l_vRegions[0][0], l_iNear = 1 << 30;   // the nearest tile of the biggest cave
        for (int l_iT : l_vRegions[0]) {
            const int l_iD = std::abs(l_iT % m_iW - l_iX) + std::abs(l_iT / m_iW - l_iY);
            if (l_iD < l_iNear) { l_iNear = l_iD; l_iBest = l_iT; }
        }
        f_Passage(l_oRnd, l_iX * m_iOne, l_iY * m_iOne, (l_iBest % m_iW) * m_iOne, (l_iBest / m_iW) * m_iOne, f_PassageRadius(l_oS), f_Wander(l_oS));
    }
}

}  // namespace toms
