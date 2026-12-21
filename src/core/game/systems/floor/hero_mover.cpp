// hero_mover.cpp -- see hero_mover.h.
#include "hero_mover.h"
#include "game_events.h"   // sFloorLeft

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <queue>

namespace toms {

void cHeroMover::f_Connect(cEventBus& l_oBus) {
    m_pBus = &l_oBus;
    m_oOnFloorLeft = l_oBus.f_Listen<sFloorLeft>([this](const sFloorLeft&) { f_Cancel(); });   // a route belongs to its floor
}

void cHeroMover::f_PressAxis(sMoveHoldAxis& l_oA, int l_iDir, int l_iDx, int l_iDy) {
    if (l_iDir != 0) f_Cancel();   // steering by hand takes over from click-to-move
    if (l_iDir == l_oA.m_iDir) return;
    if (m_bEightWay && l_iDir != 0 && m_oHoldX.m_iDir == 0 && m_oHoldY.m_iDir == 0) {   // from standing: f_UpdateEight steps
        m_bFresh = true;
        m_iTapX = m_iTapY = m_iHoldMs = 0;
    }
    l_oA.m_iDir = l_iDir; l_oA.m_iHoldMs = 0; l_oA.m_bRepeating = false;
    if (m_bEightWay) {
        if (l_iDir != 0 && m_bFresh) { (&l_oA == &m_oHoldX ? m_iTapX : m_iTapY) = l_iDir; }
        return;
    }
    if (l_iDir != 0) f_Ask(l_iDx, l_iDy, true);   // a fresh press (or a new way): one step now
}

// 8 directions: two arrows are one way, so a press waits a moment for the other (f_UpdateEight steps)
void cHeroMover::f_SetView(bool l_bEightWay, int l_iEighths) {
    m_iEighths = l_iEighths;
    if (l_bEightWay == m_bEightWay) return;
    m_bEightWay = l_bEightWay;
    f_Cancel();
    m_oHoldX = m_oHoldY = sMoveHoldAxis{};
    m_bFresh = m_bRepeating = false;
    m_iHoldMs = 0;
}

void cHeroMover::f_ScreenStep(int l_iEighths, int l_iDx, int l_iDy, int& l_iOutDx, int& l_iOutDy) {
    static const int l_arrX[8] = {0, 1, 1, 1, 0, -1, -1, -1}, l_arrY[8] = {-1, -1, 0, 1, 1, 1, 0, -1};   // clockwise from up
    l_iOutDx = l_iOutDy = 0;
    for (int l_iK = 0; l_iK < 8; l_iK++)
        if (l_arrX[l_iK] == l_iDx && l_arrY[l_iK] == l_iDy) {
            const int l_iW = (((l_iK + l_iEighths) % 8) + 8) % 8;
            l_iOutDx = l_arrX[l_iW];
            l_iOutDy = l_arrY[l_iW];
        }
}

bool cHeroMover::f_SlideStep(const sMoveGrid& l_oG, int& l_iDx, int& l_iDy) {
    auto l_fnOpen = [&](int l_iX, int l_iY) {
        const int l_iTx = l_oG.m_iHeroX + l_iX, l_iTy = l_oG.m_iHeroY + l_iY;
        return l_iTx >= 0 && l_iTy >= 0 && l_iTx < l_oG.m_iWidth && l_iTy < l_oG.m_iHeight && !(l_oG.m_fnWall && l_oG.m_fnWall(l_iTx, l_iTy));
    };
    if (l_iDx != 0 && l_iDy != 0) {
        const bool l_bX = l_fnOpen(l_iDx, 0), l_bY = l_fnOpen(0, l_iDy);
        if (l_bX && l_bY && l_fnOpen(l_iDx, l_iDy)) return true;
        if (!l_bX && !l_bY) return false;
        if (l_bX) l_iDy = 0;   // (both open and the corner not: east or west first)
        else l_iDx = 0;
        return true;
    }
    if (l_fnOpen(l_iDx, l_iDy)) return true;
    for (int l_iSide = -1; l_iSide <= 1; l_iSide += 2) {   // past the wall's step: the tile beside, if his way goes on from it
        const int l_iSx = l_iDx != 0 ? 0 : l_iSide, l_iSy = l_iDx != 0 ? l_iSide : 0;
        if (!l_fnOpen(l_iSx, l_iSy) || !l_fnOpen(l_iDx + l_iSx, l_iDy + l_iSy)) continue;
        l_iDx = l_iSx;
        l_iDy = l_iSy;
        return true;
    }
    return false;
}

void cHeroMover::f_StepEight(int l_iX, int l_iY, const tGrid& l_fnGrid) {
    int l_iDx = 0, l_iDy = 0;
    f_ScreenStep(m_iEighths, l_iX, l_iY, l_iDx, l_iDy);
    if (l_iDx == 0 && l_iDy == 0) return;
    f_SlideStep(l_fnGrid(), l_iDx, l_iDy);
    m_iHoldPaceMs = l_iDx != 0 && l_iDy != 0 ? m_iSlantMs : m_iRepeatMs;
    f_Ask(l_iDx, l_iDy, true);
}

void cHeroMover::f_UpdateEight(int l_iDtMs, const tGrid& l_fnGrid) {
    const int l_iX = m_oHoldX.m_iDir, l_iY = m_oHoldY.m_iDir;
    m_iHoldMs += l_iDtMs;
    if (m_bFresh) {
        if (l_iX != 0) m_iTapX = l_iX;
        if (l_iY != 0) m_iTapY = l_iY;
        const bool l_bLetGo = l_iX == 0 && l_iY == 0;
        if (!l_bLetGo && !(m_iTapX != 0 && m_iTapY != 0) && m_iHoldMs < m_iPairMs) return;
        f_StepEight(m_iTapX, m_iTapY, l_fnGrid);
        m_bFresh = m_bRepeating = false;
        m_iHoldMs = 0;
        return;
    }
    if (l_iX == 0 && l_iY == 0) { m_iHoldMs = 0; m_bRepeating = false; return; }
    if (m_iHoldMs < (m_bRepeating ? m_iHoldPaceMs : m_iInitialDelayMs)) return;
    m_iHoldMs = 0;
    m_bRepeating = true;
    f_StepEight(l_iX, l_iY, l_fnGrid);
}

void cHeroMover::f_SetHeldX(int l_iDir) { f_PressAxis(m_oHoldX, l_iDir, l_iDir, 0); }
void cHeroMover::f_SetHeldY(int l_iDir) { f_PressAxis(m_oHoldY, l_iDir, 0, l_iDir); }

void cHeroMover::f_TickAxis(sMoveHoldAxis& l_oA, int l_iDtMs, int l_iDx, int l_iDy) {
    if (l_oA.m_iDir == 0) return;
    l_oA.m_iHoldMs += l_iDtMs;
    const int l_iThreshold = l_oA.m_bRepeating ? m_iRepeatMs : m_iInitialDelayMs;
    if (l_oA.m_iHoldMs >= l_iThreshold) {
        l_oA.m_iHoldMs -= l_iThreshold;
        l_oA.m_bRepeating = true;
        f_Ask(l_iDx, l_iDy, true);
    }
}

void cHeroMover::f_Update(int l_iDtMs, bool l_bModal, const tGrid& l_fnGrid) {
    // The held arrows tick even while something modal is open: the game's step is a no-op then (as before).
    if (m_bEightWay) f_UpdateEight(l_iDtMs, l_fnGrid);
    else {
        f_TickAxis(m_oHoldX, l_iDtMs, m_oHoldX.m_iDir, 0);
        f_TickAxis(m_oHoldY, l_iDtMs, 0, m_oHoldY.m_iDir);
    }
    if (m_vPath.empty()) return;
    if (l_bModal) { f_Cancel(); return; }
    m_iTimerMs += l_iDtMs;
    if (m_iTimerMs >= m_iPaceMs) { m_iTimerMs -= m_iPaceMs; f_RouteStep(l_fnGrid); }
}

namespace {

// The same route in 8 directions: the shortest by length (a straight step 10, a slanted one 14)
bool f_PlanEight(const sMoveGrid& l_oG, int l_iTx, int l_iTy, std::vector<int>& l_vPrev, std::vector<std::pair<int, int>>& l_vOut) {
    const int l_iGw = l_oG.m_iWidth, l_iGh = l_oG.m_iHeight;
    const int l_iStart = l_oG.m_iHeroY * l_iGw + l_oG.m_iHeroX, l_iGoal = l_iTy * l_iGw + l_iTx;
    auto l_fnWall = [&](int l_iX, int l_iY) { return l_iX < 0 || l_iY < 0 || l_iX >= l_iGw || l_iY >= l_iGh || (l_oG.m_fnWall && l_oG.m_fnWall(l_iX, l_iY)); };
    std::vector<int> l_vCost(l_vPrev.size(), -1);
    std::priority_queue<std::pair<int, int>, std::vector<std::pair<int, int>>, std::greater<>> l_oQueue;   // cost, tile
    l_vCost[(size_t)l_iStart] = 0;
    l_vPrev[(size_t)l_iStart] = l_iStart;
    l_oQueue.emplace(0, l_iStart);
    static const int l_arrDx[8] = {0, 0, -1, 1, -1, 1, -1, 1}, l_arrDy[8] = {-1, 1, 0, 0, -1, -1, 1, 1};
    while (!l_oQueue.empty()) {
        const auto [l_iCost, l_iC] = l_oQueue.top();
        l_oQueue.pop();
        if (l_iC == l_iGoal) break;
        if (l_iCost > l_vCost[(size_t)l_iC]) continue;
        const int l_iCx = l_iC % l_iGw, l_iCy = l_iC / l_iGw;
        for (int l_iD = 0; l_iD < 8; l_iD++) {
            const int l_iNx = l_iCx + l_arrDx[l_iD], l_iNy = l_iCy + l_arrDy[l_iD], l_iN = l_iNy * l_iGw + l_iNx;
            if (l_fnWall(l_iNx, l_iNy) || (l_iD >= 4 && (l_fnWall(l_iNx, l_iCy) || l_fnWall(l_iCx, l_iNy)))) continue;
            if (l_iN != l_iGoal && !(l_oG.m_fnPassable && l_oG.m_fnPassable(l_iNx, l_iNy))) continue;   // the target itself may be anything
            const int l_iNew = l_iCost + (l_iD >= 4 ? 14 : 10);
            if (l_vCost[(size_t)l_iN] >= 0 && l_vCost[(size_t)l_iN] <= l_iNew) continue;
            l_vCost[(size_t)l_iN] = l_iNew;
            l_vPrev[(size_t)l_iN] = l_iC;
            l_oQueue.emplace(l_iNew, l_iN);
        }
    }
    if (l_vPrev[(size_t)l_iGoal] < 0) return false;
    for (int l_iN = l_iGoal; l_iN != l_iStart; l_iN = l_vPrev[(size_t)l_iN]) l_vOut.emplace_back(l_iN % l_iGw, l_iN / l_iGw);
    std::reverse(l_vOut.begin(), l_vOut.end());
    return true;
}

}  // namespace

bool cHeroMover::f_PlanPath(const sMoveGrid& l_oG, int l_iTx, int l_iTy, std::vector<std::pair<int, int>>& l_vOut) {
    l_vOut.clear();
    const int l_iGw = l_oG.m_iWidth, l_iGh = l_oG.m_iHeight;
    if (l_iTx < 0 || l_iTy < 0 || l_iTx >= l_iGw || l_iTy >= l_iGh) return false;
    if (l_oG.m_fnWall && l_oG.m_fnWall(l_iTx, l_iTy)) return false;
    if (l_iTx == l_oG.m_iHeroX && l_iTy == l_oG.m_iHeroY) return false;
    if (l_oG.m_iHeroX < 0 || l_oG.m_iHeroY < 0 || l_oG.m_iHeroX >= l_iGw || l_oG.m_iHeroY >= l_iGh) return false;
    std::vector<int> l_vPrev((size_t)l_iGw * l_iGh, -1);
    if (l_oG.m_bEightWay) return f_PlanEight(l_oG, l_iTx, l_iTy, l_vPrev, l_vOut);
    std::vector<int> l_vQueue;
    const int l_iStart = l_oG.m_iHeroY * l_iGw + l_oG.m_iHeroX, l_iGoal = l_iTy * l_iGw + l_iTx;
    l_vPrev[l_iStart] = l_iStart;
    l_vQueue.push_back(l_iStart);
    static const int l_arrDx[4] = {0, 0, -1, 1}, l_arrDy[4] = {-1, 1, 0, 0};
    for (size_t l_nHead = 0; l_nHead < l_vQueue.size() && l_vPrev[l_iGoal] < 0; ++l_nHead) {
        const int l_iCx = l_vQueue[l_nHead] % l_iGw, l_iCy = l_vQueue[l_nHead] / l_iGw;
        for (int l_iD = 0; l_iD < 4; ++l_iD) {
            const int l_iNx = l_iCx + l_arrDx[l_iD], l_iNy = l_iCy + l_arrDy[l_iD];
            if (l_iNx < 0 || l_iNy < 0 || l_iNx >= l_iGw || l_iNy >= l_iGh) continue;
            const int l_iN = l_iNy * l_iGw + l_iNx;
            if (l_vPrev[l_iN] >= 0) continue;
            if (l_iN != l_iGoal && !(l_oG.m_fnPassable && l_oG.m_fnPassable(l_iNx, l_iNy))) continue;   // the target itself may be anything
            l_vPrev[l_iN] = l_vQueue[l_nHead];
            l_vQueue.push_back(l_iN);
        }
    }
    if (l_vPrev[l_iGoal] < 0) return false;
    for (int l_iN = l_iGoal; l_iN != l_iStart; l_iN = l_vPrev[l_iN]) l_vOut.emplace_back(l_iN % l_iGw, l_iN / l_iGw);
    std::reverse(l_vOut.begin(), l_vOut.end());
    return true;
}

bool cHeroMover::f_WalkTo(const tGrid& l_fnGrid, int l_iTx, int l_iTy, tWhere l_fnWhere) {
    f_Cancel();
    std::vector<std::pair<int, int>> l_vPath;
    if (!f_PlanPath(l_fnGrid(), l_iTx, l_iTy, l_vPath)) return false;
    m_vPath = std::move(l_vPath);
    m_iTargetX = l_iTx; m_iTargetY = l_iTy;
    m_fnWhere = std::move(l_fnWhere);
    f_RouteStep(l_fnGrid);   // the first step right away, like a key press; f_Update paces the rest
    return true;
}

void cHeroMover::f_RouteStep(const tGrid& l_fnGrid) {
    if (m_vPath.empty()) return;
    const sMoveGrid l_oG = l_fnGrid();
    bool l_bMoved = false;
    if (m_fnWhere) {   // the monster he goes to has walked on: after it
        const auto [l_iX, l_iY] = m_fnWhere();
        l_bMoved = l_iX != m_iTargetX || l_iY != m_iTargetY;
        m_iTargetX = l_iX; m_iTargetY = l_iY;
    }
    // The world moves between steps (roamers): if the next tile is no longer free, plan again.
    if (l_bMoved || (m_vPath.size() > 1 && !(l_oG.m_fnPassable && l_oG.m_fnPassable(m_vPath.front().first, m_vPath.front().second)))) {
        std::vector<std::pair<int, int>> l_vPath;
        if (!f_PlanPath(l_oG, m_iTargetX, m_iTargetY, l_vPath)) { f_Cancel(); return; }
        m_vPath = std::move(l_vPath);
    }
    const auto [l_iNx, l_iNy] = m_vPath.front();
    const int l_iAx = std::abs(l_iNx - l_oG.m_iHeroX), l_iAy = std::abs(l_iNy - l_oG.m_iHeroY);
    if (l_oG.m_bEightWay ? std::max(l_iAx, l_iAy) != 1 : l_iAx + l_iAy != 1) { f_Cancel(); return; }
    m_iPaceMs = l_iAx + l_iAy == 2 ? m_iSlantMs : m_iRepeatMs;
    m_vPath.erase(m_vPath.begin());
    f_Ask(l_iNx - l_oG.m_iHeroX, l_iNy - l_oG.m_iHeroY, false);
    // Didn't get there (a locked door, a bumped monster) or arrived: stop. A battle, a dialogue or the stairs' box it
    // may have opened is caught by f_Update's modal check.
    const sMoveGrid l_oAfter = l_fnGrid();
    if (l_oAfter.m_iHeroX != l_iNx || l_oAfter.m_iHeroY != l_iNy || m_vPath.empty()) f_Cancel();
}

void cHeroMover::f_FirstPersonStep(int l_iFacing, int l_iDx, int l_iDy, int& l_iOutDx, int& l_iOutDy) {
    static const int l_arrFx[4] = {0, 1, 0, -1}, l_arrFy[4] = {-1, 0, 1, 0};
    const int l_iFace = ((l_iFacing % 4) + 4) % 4;
    if (l_iDx != 0) {   // a step aside, the way he faces kept
        const int l_iSide = (l_iFace + (l_iDx > 0 ? 1 : 3)) % 4;
        l_iOutDx = l_arrFx[l_iSide]; l_iOutDy = l_arrFy[l_iSide];
        return;
    }
    const int l_iSign = l_iDy < 0 ? 1 : (l_iDy > 0 ? -1 : 0);   // up: forward, down: back
    l_iOutDx = l_arrFx[l_iFace] * l_iSign; l_iOutDy = l_arrFy[l_iFace] * l_iSign;
}

void cHeroMover::f_DrawTarget(cIRenderer* l_pRen, float l_fOx, float l_fOy, float l_fTs) const {
    if (!l_pRen || !f_Walking() || m_iTargetX < 0) return;
    const float l_fM = l_fTs * 0.12f;
    sQuad l_oQ;
    l_oQ.m_arrRect[0] = l_fOx + m_iTargetX * l_fTs + l_fM; l_oQ.m_arrRect[1] = l_fOy + m_iTargetY * l_fTs + l_fM;
    l_oQ.m_arrRect[2] = l_fTs - 2 * l_fM; l_oQ.m_arrRect[3] = l_fTs - 2 * l_fM;
    l_oQ.m_arrUv[0] = 0; l_oQ.m_arrUv[1] = 0; l_oQ.m_arrUv[2] = 1; l_oQ.m_arrUv[3] = 1; l_oQ.m_bSolid = true;
    l_oQ.m_arrTint[0] = 1.0f; l_oQ.m_arrTint[1] = 0.85f; l_oQ.m_arrTint[2] = 0.3f; l_oQ.m_arrTint[3] = 0.35f;
    l_pRen->f_DrawSprite(l_oQ);
}

}  // namespace toms
