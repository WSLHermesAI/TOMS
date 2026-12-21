// run_away.cpp -- see run_away.h (docs/gameplay/31_MONSTER_BEHAVIOURS.md).
#include "run_away.h"

#include "field_keys.h"   // toms::field
#include "game_names.h"   // toms::behavior, toms::behavior_mode, toms::mini_map_show

#include <json.hpp>
#include <algorithm>
#include <cstdio>

namespace toms {

namespace {
const int g_arrDx[8] = {1, -1, 0, 0, 1, 1, -1, -1};   // the last four: slanted (an 8-direction floor)
const int g_arrDy[8] = {0, 0, 1, -1, 1, -1, 1, -1};
int f_Ways(const cBehaviorGrid& l_oGrid) { return l_oGrid.f_EightWay() ? 8 : 4; }
// No corner is cut: a slanted step needs both tiles beside it open
bool f_CornersOpen(const cBehaviorGrid& l_oGrid, int l_iX, int l_iY, int l_iDir) {
    return l_iDir < 4 || (l_oGrid.f_Open(l_iX + g_arrDx[l_iDir], l_iY) && l_oGrid.f_Open(l_iX, l_iY + g_arrDy[l_iDir]));
}
const int g_iFar = 1 << 20;   // no way to the player within the steps looked at: as far as can be
}  // namespace

std::map<std::string, sRunAwayParams> f_RunAwayBehaviorsFromJson(const nlohmann::json& l_jJ) {
    std::map<std::string, sRunAwayParams> l_mapOut;
    if (!l_jJ.is_object() || !l_jJ.contains(field::g_pszBehaviors) || !l_jJ[field::g_pszBehaviors].is_object()) return l_mapOut;
    for (const auto& [l_strName, l_jB] : l_jJ[field::g_pszBehaviors].items()) {
        if (l_strName.empty() || l_strName[0] == '_' || !l_jB.is_object()) continue;
        const std::string l_strType = l_jB.value(field::g_pszType, std::string(behavior::g_pszRunAway));
        const bool l_bChase = l_strType == behavior::g_pszChase;
        if (l_strType != behavior::g_pszRunAway && !l_bChase) {
            std::fprintf(stderr, "[behavior] %s: unknown type \"%s\" (skipped)\n", l_strName.c_str(), l_strType.c_str());
            continue;
        }
        sRunAwayParams l_oP;
        if (l_bChase) { l_oP.m_iFleeWithin = 0; l_oP.m_iChaseWithin = 5; l_oP.m_bNewHome = false; }
        auto l_fnInt = [&](const char* l_pszK, int& l_iOut, int l_iMin) {
            if (l_jB.contains(l_pszK) && l_jB[l_pszK].is_number()) l_iOut = std::max(l_iMin, (int)l_jB[l_pszK].get<double>());
        };
        l_fnInt(field::g_pszAreaRadius, l_oP.m_iAreaRadius, 0);
        l_fnInt(field::g_pszWanderStepMs, l_oP.m_iWanderStepMs, 16);
        l_fnInt(field::g_pszFleeWithin, l_oP.m_iFleeWithin, 0);
        l_fnInt(field::g_pszFleeStepMs, l_oP.m_iFleeStepMs, 16);
        l_fnInt(field::g_pszFleeAtLeastMs, l_oP.m_iFleeAtLeastMs, 0);
        l_fnInt(field::g_pszCalmBeyond, l_oP.m_iCalmBeyond, 0);
        l_fnInt(field::g_pszTiredAfterMs, l_oP.m_iTiredAfterMs, 0);
        l_fnInt(field::g_pszRestMs, l_oP.m_iRestMs, 0);
        l_fnInt(field::g_pszChaseWithin, l_oP.m_iChaseWithin, 0);
        l_fnInt(field::g_pszChaseStepMs, l_oP.m_iChaseStepMs, 16);
        l_fnInt(field::g_pszGiveUpBeyond, l_oP.m_iGiveUpBeyond, 0);
        l_oP.m_iGiveUpBeyond = std::max(l_oP.m_iGiveUpBeyond, l_oP.m_iChaseWithin);
        if (l_jB.contains(field::g_pszPauseMs)) {   // [min, max], or one number
            const nlohmann::json& l_jPm = l_jB[field::g_pszPauseMs];
            if (l_jPm.is_number()) l_oP.m_iPauseMinMs = l_oP.m_iPauseMaxMs = std::max(0, (int)l_jPm.get<double>());
            else if (l_jPm.is_array() && l_jPm.size() >= 2 && l_jPm[0].is_number() && l_jPm[1].is_number()) {
                l_oP.m_iPauseMinMs = std::max(0, (int)l_jPm[0].get<double>());
                l_oP.m_iPauseMaxMs = std::max(l_oP.m_iPauseMinMs, (int)l_jPm[1].get<double>());
            }
        }
        l_oP.m_iCalmBeyond = std::max(l_oP.m_iCalmBeyond, l_oP.m_iFleeWithin);   // it never calms down nearer than it starts running
        if (l_jB.contains(field::g_pszNewHome) && l_jB[field::g_pszNewHome].is_boolean()) l_oP.m_bNewHome = l_jB[field::g_pszNewHome].get<bool>();
        if (l_jB.contains(field::g_pszMiniMap) && l_jB[field::g_pszMiniMap].is_string())
            l_oP.m_bMiniMapAlways = l_jB[field::g_pszMiniMap].get<std::string>() == mini_map_show::g_pszAlways;
        if (l_jB.contains(field::g_pszCarry) && l_jB[field::g_pszCarry].is_string()) l_oP.m_strCarry = l_jB[field::g_pszCarry].get<std::string>();
        if (l_jB.contains(field::g_pszHop) && l_jB[field::g_pszHop].is_number()) l_oP.m_fHop = std::max(0.0f, l_jB[field::g_pszHop].get<float>());
        l_mapOut[l_strName] = l_oP;
    }
    return l_mapOut;
}

cRunAway::cRunAway(int l_iX, int l_iY, const sRunAwayParams& l_oP, uint32_t l_uSeed)
    : m_oP(l_oP), m_iX(l_iX), m_iY(l_iY), m_iFromX(l_iX), m_iFromY(l_iY), m_iHomeX(l_iX), m_iHomeY(l_iY), m_uRng(l_uSeed ? l_uSeed : 1u) {
    m_eMode = eMode::Pause;
    m_iWaitMs = f_RndRange(0, m_oP.m_iPauseMaxMs);   // not every one of them sets off at once
}

const char* cRunAway::f_ModeName(eMode l_eM) {
    switch (l_eM) {
        case eMode::Wander: return behavior_mode::g_pszWander;
        case eMode::Flee:   return behavior_mode::g_pszFlee;
        case eMode::Rest:   return behavior_mode::g_pszRest;
        case eMode::Chase:  return behavior_mode::g_pszChase;
        default:           return behavior_mode::g_pszPause;
    }
}

float cRunAway::f_StepT() const {
    if (m_iStepLeftMs <= 0 || m_iStepMs <= 0) return 1.0f;
    return 1.0f - (float)m_iStepLeftMs / (float)m_iStepMs;
}
float cRunAway::f_DrawX() const { return (float)m_iFromX + (float)(m_iX - m_iFromX) * f_StepT(); }
float cRunAway::f_DrawY() const { return (float)m_iFromY + (float)(m_iY - m_iFromY) * f_StepT(); }

std::vector<int> cRunAway::f_StepsFrom(const cBehaviorGrid& l_oGrid, int l_iPx, int l_iPy, int l_iMost) {
    const int l_iW = l_oGrid.f_Width(), l_iH = l_oGrid.f_Height(), l_iWays = f_Ways(l_oGrid);
    std::vector<int> l_vD((size_t)std::max(0, l_iW * l_iH), -1);
    if (l_iPx < 0 || l_iPy < 0 || l_iPx >= l_iW || l_iPy >= l_iH) return l_vD;
    std::vector<int> l_vQ;
    l_vQ.reserve(l_vD.size());
    l_vD[(size_t)(l_iPy * l_iW + l_iPx)] = 0;
    l_vQ.push_back(l_iPy * l_iW + l_iPx);
    for (size_t l_nHead = 0; l_nHead < l_vQ.size(); ++l_nHead) {
        const int l_iC = l_vQ[l_nHead], l_iCx = l_iC % l_iW, l_iCy = l_iC / l_iW;
        if (l_iMost > 0 && l_vD[(size_t)l_iC] >= l_iMost) break;
        for (int l_iDir = 0; l_iDir < l_iWays; ++l_iDir) {
            const int l_iNx = l_iCx + g_arrDx[l_iDir], l_iNy = l_iCy + g_arrDy[l_iDir];
            if (l_iNx < 0 || l_iNy < 0 || l_iNx >= l_iW || l_iNy >= l_iH) continue;
            const int l_iN = l_iNy * l_iW + l_iNx;
            if (l_vD[(size_t)l_iN] >= 0 || !l_oGrid.f_Open(l_iNx, l_iNy) || !f_CornersOpen(l_oGrid, l_iCx, l_iCy, l_iDir)) continue;
            l_vD[(size_t)l_iN] = l_vD[(size_t)l_iC] + 1;
            l_vQ.push_back(l_iN);
        }
    }
    return l_vD;
}

bool cRunAway::f_Update(int l_iDtMs, const cBehaviorGrid& l_oGrid, int l_iPlayerX, int l_iPlayerY) {
    l_iDtMs = std::max(0, l_iDtMs);
    if (m_eMode == eMode::Flee) { m_iFleeMs += l_iDtMs; m_iRunMs += l_iDtMs; }
    if (m_eMode == eMode::Pause || m_eMode == eMode::Rest) m_iWaitMs -= l_iDtMs;
    if (m_iStepLeftMs > 0) {
        m_iStepLeftMs -= l_iDtMs;
        if (m_iStepLeftMs > 0) return false;   // still on its way to its tile
        m_iStepLeftMs = 0;
        m_iFromX = m_iX; m_iFromY = m_iY;
    }
    return f_Decide(l_oGrid, l_iPlayerX, l_iPlayerY);
}

bool cRunAway::f_Decide(const cBehaviorGrid& l_oGrid, int l_iPx, int l_iPy) {
    const int l_iW = l_oGrid.f_Width();
    // (one that never runs needs no look; a chaser looks only when he is near, and no further than it would follow him)
    std::vector<int> l_vDist;
    m_bReached = false;
    if (m_oP.m_iFleeWithin > 0) l_vDist = f_StepsFrom(l_oGrid, l_iPx, l_iPy);
    else if (m_oP.m_iChaseWithin > 0 && std::max(std::abs(l_iPx - m_iX), std::abs(l_iPy - m_iY)) <= m_oP.m_iGiveUpBeyond)
        l_vDist = f_StepsFrom(l_oGrid, l_iPx, l_iPy, m_oP.m_iGiveUpBeyond);
    const size_t l_nHere = (size_t)(m_iY * l_iW + m_iX);
    const int l_iD = l_nHere < l_vDist.size() ? l_vDist[l_nHere] : -1;
    m_iLastDist = l_iD;
    const bool l_bNear = l_iD >= 0 && l_iD <= m_oP.m_iFleeWithin;
    const bool l_bHunt = m_oP.m_iChaseWithin > 0 && l_iD >= 0 && l_iD <= (m_eMode == eMode::Chase ? m_oP.m_iGiveUpBeyond : m_oP.m_iChaseWithin);
    switch (m_eMode) {
        case eMode::Rest:   // catching its breath: the player can catch it now
            if (m_iWaitMs > 0) return false;
            m_iRunMs = 0;
            if (!l_bNear) { f_StartPause(); return false; }
            m_eMode = eMode::Flee;   // still on its heels: off again
            break;
        case eMode::Flee:
            if (m_oP.m_iTiredAfterMs > 0 && m_iRunMs >= m_oP.m_iTiredAfterMs) {
                m_eMode = eMode::Rest;
                m_iWaitMs = m_oP.m_iRestMs;
                return false;
            }
            if (m_iFleeMs >= m_oP.m_iFleeAtLeastMs && (l_iD < 0 || l_iD > m_oP.m_iCalmBeyond)) {   // far enough: calm again
                if (m_oP.m_bNewHome) { m_iHomeX = m_iX; m_iHomeY = m_iY; }
                m_iRunMs = 0;
                f_StartPause();
                return false;
            }
            break;
        case eMode::Pause:
        case eMode::Wander:
            if (l_bNear) {   // seen him: run
                m_eMode = eMode::Flee;
                m_iFleeMs = 0;
                m_vPath.clear();
            } else if (l_bHunt) {
                m_eMode = eMode::Chase;
                m_vPath.clear();
            }
            break;
        case eMode::Chase:
            if (l_bHunt) break;
            f_StartPause();   // he got away: back to its place, by and by
            return false;
    }
    if (m_eMode == eMode::Chase) {
        m_bReached = l_iD <= 1;
        return !m_bReached && f_ChaseStep(l_oGrid, l_vDist);
    }
    if (m_eMode == eMode::Flee) return f_FleeStep(l_oGrid, l_vDist);
    if (m_eMode == eMode::Pause) {
        if (m_iWaitMs > 0) return false;
        if (!f_PlanWalk(l_oGrid)) { f_StartPause(); return false; }
        m_eMode = eMode::Wander;
    }
    // Wander: the next tile of its way, unless something now stands there
    if (m_vPath.empty()) { f_StartPause(); return false; }
    const auto [l_iNx, l_iNy] = m_vPath.front();
    if (!l_oGrid.f_Free(l_iNx, l_iNy)) { m_vPath.clear(); f_StartPause(); return false; }
    m_vPath.erase(m_vPath.begin());
    return f_StartStep(l_iNx, l_iNy, m_oP.m_iWanderStepMs);
}

// The free tile beside it farthest from the player (in his steps); among equals the one with more ways on (not a dead
// end), then straight on, then by chance. It does not step nearer to him: cornered, it stays.
bool cRunAway::f_FleeStep(const cBehaviorGrid& l_oGrid, const std::vector<int>& l_vDist) {
    const int l_iW = l_oGrid.f_Width(), l_iH = l_oGrid.f_Height();
    auto l_fnDist = [&](int l_iX, int l_iY) {
        const int l_iV = l_vDist[(size_t)(l_iY * l_iW + l_iX)];
        return l_iV < 0 ? g_iFar : l_iV;
    };
    const int l_iHere = l_fnDist(m_iX, m_iY);
    int l_iBest = -1, l_iBestScore = 0;
    const int l_iStart = (int)(f_Rnd() % 4u);
    for (int l_iK = 0; l_iK < 4; ++l_iK) {
        const int l_iDir = (l_iStart + l_iK) % 4;
        const int l_iNx = m_iX + g_arrDx[l_iDir], l_iNy = m_iY + g_arrDy[l_iDir];
        if (l_iNx < 0 || l_iNy < 0 || l_iNx >= l_iW || l_iNy >= l_iH || !l_oGrid.f_Free(l_iNx, l_iNy)) continue;
        const int l_iV = l_fnDist(l_iNx, l_iNy);
        if (l_iV < l_iHere) continue;   // toward him: never
        int l_iWays = 0;
        for (int l_iJ = 0; l_iJ < 4; ++l_iJ) {
            const int l_iMx = l_iNx + g_arrDx[l_iJ], l_iMy = l_iNy + g_arrDy[l_iJ];
            if ((l_iMx != m_iX || l_iMy != m_iY) && l_iMx >= 0 && l_iMy >= 0 && l_iMx < l_iW && l_iMy < l_iH && l_oGrid.f_Free(l_iMx, l_iMy)) ++l_iWays;
        }
        const int l_iScore = (std::min(l_iV, l_iHere + 2) - l_iHere + 1) * 16 + l_iWays * 4 + (l_iDir == m_iLastDir ? 2 : 0);
        if (l_iBest < 0 || l_iScore > l_iBestScore) { l_iBest = l_iDir; l_iBestScore = l_iScore; }
    }
    if (l_iBest < 0) return false;   // cornered
    return f_StartStep(m_iX + g_arrDx[l_iBest], m_iY + g_arrDy[l_iBest], m_oP.m_iFleeStepMs);
}

// The free tile beside it nearest to the player, straight on first; never further from him (something in the way: it waits).
bool cRunAway::f_ChaseStep(const cBehaviorGrid& l_oGrid, const std::vector<int>& l_vDist) {
    const int l_iW = l_oGrid.f_Width(), l_iH = l_oGrid.f_Height();
    const int l_iHere = l_vDist[(size_t)(m_iY * l_iW + m_iX)];
    int l_iBest = -1, l_iBestSteps = l_iHere;
    for (int l_iDir = 0; l_iDir < f_Ways(l_oGrid); ++l_iDir) {
        const int l_iNx = m_iX + g_arrDx[l_iDir], l_iNy = m_iY + g_arrDy[l_iDir];
        if (l_iNx < 0 || l_iNy < 0 || l_iNx >= l_iW || l_iNy >= l_iH || !l_oGrid.f_Free(l_iNx, l_iNy) || !f_CornersOpen(l_oGrid, m_iX, m_iY, l_iDir)) continue;
        const int l_iSteps = l_vDist[(size_t)(l_iNy * l_iW + l_iNx)];
        if (l_iSteps < 0 || l_iSteps >= l_iHere) continue;
        if (l_iBest >= 0 && (l_iSteps > l_iBestSteps || l_iDir != m_iLastDir)) continue;
        l_iBest = l_iDir;
        l_iBestSteps = l_iSteps;
    }
    return l_iBest >= 0 && f_StartStep(m_iX + g_arrDx[l_iBest], m_iY + g_arrDy[l_iBest], m_oP.m_iChaseStepMs);
}

void cRunAway::f_LetGo() {
    m_bReached = false;
    m_eMode = eMode::Rest;
    m_iWaitMs = m_oP.m_iRestMs;
}

// A random free tile of its area it can walk to, and the shortest way there (round what stands in the way).
bool cRunAway::f_PlanWalk(const cBehaviorGrid& l_oGrid) {
    const int l_iW = l_oGrid.f_Width(), l_iH = l_oGrid.f_Height();
    const int l_iR = m_oP.m_iAreaRadius;
    if (l_iR <= 0) return false;   // a home of one tile: it only waits there
    std::vector<int> l_vPrev((size_t)(l_iW * l_iH), -1);
    std::vector<int> l_vQ;
    const int l_iStart = m_iY * l_iW + m_iX;
    l_vPrev[(size_t)l_iStart] = l_iStart;
    l_vQ.push_back(l_iStart);
    std::vector<int> l_vGoals;
    for (size_t l_nHead = 0; l_nHead < l_vQ.size(); ++l_nHead) {
        const int l_iC = l_vQ[l_nHead], l_iCx = l_iC % l_iW, l_iCy = l_iC / l_iW;
        if (l_iC != l_iStart && std::abs(l_iCx - m_iHomeX) <= l_iR && std::abs(l_iCy - m_iHomeY) <= l_iR) l_vGoals.push_back(l_iC);
        for (int l_iDir = 0; l_iDir < 4; ++l_iDir) {
            const int l_iNx = l_iCx + g_arrDx[l_iDir], l_iNy = l_iCy + g_arrDy[l_iDir];
            if (l_iNx < 0 || l_iNy < 0 || l_iNx >= l_iW || l_iNy >= l_iH) continue;
            const int l_iN = l_iNy * l_iW + l_iNx;
            if (l_vPrev[(size_t)l_iN] >= 0 || !l_oGrid.f_Free(l_iNx, l_iNy)) continue;
            l_vPrev[(size_t)l_iN] = l_iC;
            l_vQ.push_back(l_iN);
        }
    }
    if (l_vGoals.empty()) return false;
    const int l_iGoal = l_vGoals[f_Rnd() % (uint32_t)l_vGoals.size()];
    m_vPath.clear();
    for (int l_iN = l_iGoal; l_iN != l_iStart; l_iN = l_vPrev[(size_t)l_iN]) m_vPath.emplace_back(l_iN % l_iW, l_iN / l_iW);
    std::reverse(m_vPath.begin(), m_vPath.end());
    return !m_vPath.empty();
}

bool cRunAway::f_StartStep(int l_iNx, int l_iNy, int l_iMs) {
    for (int l_iDir = 0; l_iDir < 8; ++l_iDir)
        if (l_iNx - m_iX == g_arrDx[l_iDir] && l_iNy - m_iY == g_arrDy[l_iDir]) m_iLastDir = l_iDir;
    if (l_iNx != m_iX) m_iFaceX = l_iNx < m_iX ? -1 : 1;
    m_iFromX = m_iX; m_iFromY = m_iY;
    m_iX = l_iNx; m_iY = l_iNy;
    m_iStepMs = m_iStepLeftMs = std::max(1, l_iMs);
    ++m_iSteps;
    return true;
}

void cRunAway::f_StartPause() {
    m_eMode = eMode::Pause;
    m_vPath.clear();
    m_iWaitMs = f_RndRange(m_oP.m_iPauseMinMs, m_oP.m_iPauseMaxMs);
}

nlohmann::json cRunAway::f_StateJson() const {
    nlohmann::json l_jPath = nlohmann::json::array();
    for (const auto& [l_iX, l_iY] : m_vPath) l_jPath.push_back({l_iX, l_iY});
    return {{state_key::g_pszX, m_iX}, {state_key::g_pszY, m_iY}, {state_key::g_pszFrom, {m_iFromX, m_iFromY}}, {state_key::g_pszHome, {m_iHomeX, m_iHomeY}},
            {state_key::g_pszMode, (int)m_eMode}, {state_key::g_pszClocks, {m_iStepMs, m_iStepLeftMs, m_iWaitMs, m_iFleeMs, m_iRunMs}},
            {state_key::g_pszLastDir, m_iLastDir}, {state_key::g_pszFaceX, m_iFaceX}, {state_key::g_pszSteps, m_iSteps},
            {state_key::g_pszLastDist, m_iLastDist}, {state_key::g_pszPath, l_jPath}, {state_key::g_pszRng, m_uRng}};
}

void cRunAway::f_SetState(const nlohmann::json& l_jS) {
    if (!l_jS.is_object()) return;
    auto f_Pair = [&](const char* l_pszK, int& l_iA, int& l_iB) {
        const auto l_it = l_jS.find(l_pszK);
        if (l_it != l_jS.end() && l_it->is_array() && l_it->size() == 2) { l_iA = (*l_it)[0].get<int>(); l_iB = (*l_it)[1].get<int>(); }
    };
    m_iX = l_jS.value(state_key::g_pszX, m_iX);
    m_iY = l_jS.value(state_key::g_pszY, m_iY);
    f_Pair(state_key::g_pszFrom, m_iFromX, m_iFromY);
    f_Pair(state_key::g_pszHome, m_iHomeX, m_iHomeY);
    m_eMode = (eMode)l_jS.value(state_key::g_pszMode, (int)m_eMode);
    if (const auto l_it = l_jS.find(state_key::g_pszClocks); l_it != l_jS.end() && l_it->is_array() && l_it->size() == 5) {
        m_iStepMs = (*l_it)[0].get<int>(); m_iStepLeftMs = (*l_it)[1].get<int>(); m_iWaitMs = (*l_it)[2].get<int>();
        m_iFleeMs = (*l_it)[3].get<int>(); m_iRunMs = (*l_it)[4].get<int>();
    }
    m_iLastDir = l_jS.value(state_key::g_pszLastDir, m_iLastDir);
    m_iFaceX = l_jS.value(state_key::g_pszFaceX, m_iFaceX);
    m_iSteps = l_jS.value(state_key::g_pszSteps, m_iSteps);
    m_iLastDist = l_jS.value(state_key::g_pszLastDist, m_iLastDist);
    m_vPath.clear();
    if (const auto l_it = l_jS.find(state_key::g_pszPath); l_it != l_jS.end() && l_it->is_array())
        for (const nlohmann::json& l_jP : *l_it) if (l_jP.is_array() && l_jP.size() == 2) m_vPath.emplace_back(l_jP[0].get<int>(), l_jP[1].get<int>());
    m_uRng = l_jS.value(state_key::g_pszRng, m_uRng);
}

}  // namespace toms
