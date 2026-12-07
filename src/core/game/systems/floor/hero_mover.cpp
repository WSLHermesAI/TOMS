// hero_mover.cpp -- see hero_mover.h.
#include "hero_mover.h"
#include "game_events.h"   // sFloorLeft

#include <algorithm>
#include <cstdlib>

namespace toms {

void cHeroMover::f_Connect(cEventBus& l_oBus) {
    m_pBus = &l_oBus;
    m_oOnFloorLeft = l_oBus.f_Listen<sFloorLeft>([this](const sFloorLeft&) { f_Cancel(); });   // a route belongs to its floor
}

void cHeroMover::f_PressAxis(sMoveHoldAxis& l_oA, int l_iDir, int l_iDx, int l_iDy) {
    if (l_iDir != 0) f_Cancel();   // steering by hand takes over from click-to-move
    if (l_iDir == l_oA.m_iDir) return;
    l_oA.m_iDir = l_iDir; l_oA.m_iHoldMs = 0; l_oA.m_bRepeating = false;
    if (l_iDir != 0) f_Ask(l_iDx, l_iDy, true);   // a fresh press (or a new way): one step now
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
    f_TickAxis(m_oHoldX, l_iDtMs, m_oHoldX.m_iDir, 0);
    f_TickAxis(m_oHoldY, l_iDtMs, 0, m_oHoldY.m_iDir);
    if (m_vPath.empty()) return;
    if (l_bModal) { f_Cancel(); return; }
    m_iTimerMs += l_iDtMs;
    if (m_iTimerMs >= m_iRepeatMs) { m_iTimerMs -= m_iRepeatMs; f_RouteStep(l_fnGrid); }
}

bool cHeroMover::f_PlanPath(const sMoveGrid& l_oG, int l_iTx, int l_iTy, std::vector<std::pair<int, int>>& l_vOut) {
    l_vOut.clear();
    const int l_iGw = l_oG.m_iWidth, l_iGh = l_oG.m_iHeight;
    if (l_iTx < 0 || l_iTy < 0 || l_iTx >= l_iGw || l_iTy >= l_iGh) return false;
    if (l_oG.m_fnWall && l_oG.m_fnWall(l_iTx, l_iTy)) return false;
    if (l_iTx == l_oG.m_iHeroX && l_iTy == l_oG.m_iHeroY) return false;
    if (l_oG.m_iHeroX < 0 || l_oG.m_iHeroY < 0 || l_oG.m_iHeroX >= l_iGw || l_oG.m_iHeroY >= l_iGh) return false;
    std::vector<int> l_vPrev((size_t)l_iGw * l_iGh, -1);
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

bool cHeroMover::f_WalkTo(const tGrid& l_fnGrid, int l_iTx, int l_iTy) {
    f_Cancel();
    std::vector<std::pair<int, int>> l_vPath;
    if (!f_PlanPath(l_fnGrid(), l_iTx, l_iTy, l_vPath)) return false;
    m_vPath = std::move(l_vPath);
    m_iTargetX = l_iTx; m_iTargetY = l_iTy;
    f_RouteStep(l_fnGrid);   // the first step right away, like a key press; f_Update paces the rest
    return true;
}

void cHeroMover::f_RouteStep(const tGrid& l_fnGrid) {
    if (m_vPath.empty()) return;
    const sMoveGrid l_oG = l_fnGrid();
    // The world moves between steps (roamers): if the next tile is no longer free, plan again.
    if (m_vPath.size() > 1 && !(l_oG.m_fnPassable && l_oG.m_fnPassable(m_vPath.front().first, m_vPath.front().second))) {
        std::vector<std::pair<int, int>> l_vPath;
        if (!f_PlanPath(l_oG, m_iTargetX, m_iTargetY, l_vPath)) { f_Cancel(); return; }
        m_vPath = std::move(l_vPath);
    }
    const auto [l_iNx, l_iNy] = m_vPath.front();
    if (std::abs(l_iNx - l_oG.m_iHeroX) + std::abs(l_iNy - l_oG.m_iHeroY) != 1) { f_Cancel(); return; }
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
