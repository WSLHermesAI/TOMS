// town_walk_map.cpp -- see town_walk_map.h.
#include "town_walk_map.h"

#include "game_names.h"
#include "town_plan.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <queue>
#include <utility>

namespace toms {
namespace {
constexpr int g_arrDx[8] = {1, -1, 0, 0, 1, 1, -1, -1}, g_arrDy[8] = {0, 0, 1, -1, 1, -1, 1, -1};
// A number 0..1 of a cell and a taste, always the same for the same two
float f_Noise(uint32_t l_uCell, uint32_t l_uTaste) {
    uint32_t l_uH = (l_uCell / 7u) * 2654435761u ^ l_uTaste * 40503u;
    l_uH = (l_uH ^ (l_uH >> 15)) * 2246822519u;
    return (float)((l_uH ^ (l_uH >> 13)) & 1023u) / 1023.0f;
}
}  // namespace

glm::ivec2 cTownWalkMap::f_CellOf(const glm::vec2& l_v2At) const { return glm::ivec2(glm::floor((l_v2At - m_v2From) / m_fCell)); }
glm::vec2 cTownWalkMap::f_Mid(int l_iCell) const { return m_v2From + (glm::vec2((float)(l_iCell % m_iW), (float)(l_iCell / m_iW)) + 0.5f) * m_fCell; }

float cTownWalkMap::f_CostAt(const glm::vec2& l_v2At) const {
    const glm::ivec2 l_v2C = f_CellOf(l_v2At);
    return l_v2C.x < 0 || l_v2C.y < 0 || l_v2C.x >= m_iW || l_v2C.y >= m_iH ? 0.0f : m_vCost[(size_t)f_At(l_v2C.x, l_v2C.y)];
}

void cTownWalkMap::f_Build(const cTownPlan& l_oPlan) {
    m_iVersion++;
    m_v2From = l_oPlan.f_From();
    m_iW = (int)(l_oPlan.f_Size().x / m_fCell);
    m_iH = (int)(l_oPlan.f_Size().y / m_fCell);
    m_vCost.assign((size_t)(m_iW * m_iH), 0.0f);
    m_mapAreas.clear();
    if (m_vCost.empty()) return;
    // only what the start reaches: nobody is ever sent behind a wall
    const int l_iStart = f_At(f_CellOf(l_oPlan.f_Start()).x, f_CellOf(l_oPlan.f_Start()).y);
    std::vector<int> l_vOpen = {l_iStart};
    m_vCost[(size_t)l_iStart] = m_fGrass;
    while (!l_vOpen.empty()) {
        const int l_iC = l_vOpen.back();
        l_vOpen.pop_back();
        for (int l_iD = 0; l_iD < 4; l_iD++) {
            const int l_iX = l_iC % m_iW + g_arrDx[l_iD], l_iY = l_iC / m_iW + g_arrDy[l_iD];
            if (l_iX < 0 || l_iY < 0 || l_iX >= m_iW || l_iY >= m_iH || m_vCost[(size_t)f_At(l_iX, l_iY)] > 0.0f || !l_oPlan.f_Free(f_Mid(f_At(l_iX, l_iY)))) continue;
            m_vCost[(size_t)f_At(l_iX, l_iY)] = m_fGrass;
            l_vOpen.push_back(f_At(l_iX, l_iY));
        }
    }
    for (int l_iC = 0; l_iC < m_iW * m_iH; l_iC++) {
        if (m_vCost[(size_t)l_iC] <= 0.0f) continue;
        const glm::vec2 l_v2P = f_Mid(l_iC);
        if (l_oPlan.f_IsRoad(l_v2P)) { m_vCost[(size_t)l_iC] = m_fRoad; m_mapAreas[town_area::g_pszRoads].push_back(l_iC); }
        m_mapAreas[town_area::g_pszAll].push_back(l_iC);
        for (const sTownArea& l_oA : l_oPlan.f_Areas()) {
            const glm::vec2 l_v2D = glm::abs(l_v2P - l_oA.m_v2At);
            if (l_oA.m_fRadius > 0.0f ? glm::length(l_v2D) <= l_oA.m_fRadius : l_v2D.x <= l_oA.m_v2Half.x && l_v2D.y <= l_oA.m_v2Half.y) m_mapAreas[l_oA.m_strName].push_back(l_iC);
        }
        for (const sTownPlot& l_oP : l_oPlan.f_Plots())
            if (!l_oP.m_strId.empty() && glm::length(l_v2P - l_oP.m_v2Door) <= 2.6f) m_mapAreas[l_oP.m_strId + town_area::g_pszYard].push_back(l_iC);
    }
}

bool cTownWalkMap::f_Spot(const std::string& l_strArea, std::mt19937& l_oRng, glm::vec2& l_v2Out) const {
    const auto l_itA = m_mapAreas.find(l_strArea);
    if (l_itA == m_mapAreas.end() || l_itA->second.empty()) return false;
    l_v2Out = f_Mid(l_itA->second[l_oRng() % l_itA->second.size()]);
    return true;
}

int cTownWalkMap::f_NearFree(const glm::vec2& l_v2At) const {
    const glm::ivec2 l_v2C = f_CellOf(l_v2At);
    int l_iBest = -1;
    float l_fBest = 1e9f;
    for (int l_iY = std::max(0, l_v2C.y - 3); l_iY <= std::min(m_iH - 1, l_v2C.y + 3); l_iY++)
        for (int l_iX = std::max(0, l_v2C.x - 3); l_iX <= std::min(m_iW - 1, l_v2C.x + 3); l_iX++) {
            const float l_fFar = glm::length(f_Mid(f_At(l_iX, l_iY)) - l_v2At);
            if (m_vCost[(size_t)f_At(l_iX, l_iY)] > 0.0f && l_fFar < l_fBest) { l_fBest = l_fFar; l_iBest = f_At(l_iX, l_iY); }
        }
    return l_iBest;
}

float cTownWalkMap::f_LineCost(const glm::vec2& l_v2A, const glm::vec2& l_v2B) const {
    const float l_fLong = glm::length(l_v2B - l_v2A);
    const int l_iParts = std::max(1, (int)std::ceil(l_fLong / (m_fCell * 0.4f)));
    float l_fSum = 0.0f;
    for (int l_iI = 0; l_iI <= l_iParts; l_iI++) {
        const float l_fC = f_CostAt(glm::mix(l_v2A, l_v2B, (float)l_iI / (float)l_iParts));
        if (l_fC <= 0.0f) return -1.0f;
        l_fSum += l_fC;
    }
    return l_fSum / (float)(l_iParts + 1) * l_fLong;
}

std::vector<glm::vec2> cTownWalkMap::f_Way(const glm::vec2& l_v2From, const glm::vec2& l_v2To, uint32_t l_uTaste) const {
    if (m_vCost.empty()) return {};
    const int l_iFrom = f_NearFree(l_v2From), l_iTo = f_NearFree(l_v2To);
    if (l_iFrom < 0 || l_iTo < 0) return {};
    // A* over the cells; a little noise in the cost, so two people do not walk in one line
    std::vector<float> l_vBest(m_vCost.size(), 1e9f);
    std::vector<int> l_vBack(m_vCost.size(), -1);
    using tOpen = std::pair<float, int>;
    std::priority_queue<tOpen, std::vector<tOpen>, std::greater<tOpen>> l_oOpen;
    const glm::vec2 l_v2Goal = f_Mid(l_iTo);
    l_vBest[(size_t)l_iFrom] = 0.0f;
    l_oOpen.push({0.0f, l_iFrom});
    while (!l_oOpen.empty()) {
        const int l_iC = l_oOpen.top().second;
        const float l_fF = l_oOpen.top().first;
        l_oOpen.pop();
        if (l_iC == l_iTo) break;
        if (l_fF > l_vBest[(size_t)l_iC] + glm::length(f_Mid(l_iC) - l_v2Goal) * m_fRoad + 1e-3f) continue;   // an older entry
        const int l_iX = l_iC % m_iW, l_iY = l_iC / m_iW;
        for (int l_iD = 0; l_iD < 8; l_iD++) {
            const int l_iNx = l_iX + g_arrDx[l_iD], l_iNy = l_iY + g_arrDy[l_iD];
            if (l_iNx < 0 || l_iNy < 0 || l_iNx >= m_iW || l_iNy >= m_iH) continue;
            const int l_iN = f_At(l_iNx, l_iNy);
            if (m_vCost[(size_t)l_iN] <= 0.0f || (l_iD >= 4 && (m_vCost[(size_t)f_At(l_iNx, l_iY)] <= 0.0f || m_vCost[(size_t)f_At(l_iX, l_iNy)] <= 0.0f))) continue;   // (no cut corner)
            const float l_fG = l_vBest[(size_t)l_iC] + m_fCell * (l_iD >= 4 ? 1.4142f : 1.0f) * m_vCost[(size_t)l_iN] * (1.0f + 0.5f * f_Noise((uint32_t)l_iN, l_uTaste));
            if (l_fG >= l_vBest[(size_t)l_iN]) continue;
            l_vBest[(size_t)l_iN] = l_fG;
            l_vBack[(size_t)l_iN] = l_iC;
            l_oOpen.push({l_fG + glm::length(f_Mid(l_iN) - l_v2Goal) * m_fRoad, l_iN});
        }
    }
    if (l_iTo != l_iFrom && l_vBack[(size_t)l_iTo] < 0) return {};
    std::vector<glm::vec2> l_vAll;
    for (int l_iC = l_iTo; l_iC >= 0 && l_iC != l_iFrom; l_iC = l_vBack[(size_t)l_iC]) l_vAll.push_back(f_Mid(l_iC));
    std::reverse(l_vAll.begin(), l_vAll.end());
    if (f_CostAt(l_v2To) > 0.0f) { if (l_vAll.empty()) l_vAll.push_back(l_v2To); else l_vAll.back() = l_v2To; }
    // only the corners that are needed: straight on while that costs no more than the cells did (not over the grass)
    std::vector<glm::vec2> l_vWay;
    glm::vec2 l_v2At = f_CostAt(l_v2From) > 0.0f ? l_v2From : f_Mid(l_iFrom);
    if (f_CostAt(l_v2From) <= 0.0f) l_vWay.push_back(l_v2At);
    for (size_t l_nI = 0; l_nI < l_vAll.size();) {
        size_t l_nFar = l_nI;
        float l_fSum = 0.0f;
        glm::vec2 l_v2Prev = l_v2At;
        for (size_t l_nK = l_nI; l_nK < l_vAll.size() && l_nK < l_nI + 60; l_nK++) {
            l_fSum += glm::length(l_vAll[l_nK] - l_v2Prev) * f_CostAt(l_vAll[l_nK]);
            l_v2Prev = l_vAll[l_nK];
            const float l_fLine = f_LineCost(l_v2At, l_vAll[l_nK]);
            if (l_fLine >= 0.0f && l_fLine <= l_fSum * 1.05f + 0.1f) l_nFar = l_nK;
        }
        l_v2At = l_vAll[l_nFar];
        l_vWay.push_back(l_v2At);
        l_nI = l_nFar + 1;
    }
    return l_vWay;
}

}  // namespace toms
