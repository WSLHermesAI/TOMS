// gesture.cpp -- see gesture.h.
#include "game_names.h"    // toms::state, toms::battle_event, ... (no hard-coded name)
#include "gesture.h"

#include <algorithm>
#include <cmath>

namespace toms {

namespace {
constexpr float g_fPi = 3.14159265f;

std::vector<glm::vec2> f_Ring(int l_iN, float l_fStartDeg, int l_iStep) {   // n points on a circle, every `step`th, closed
    std::vector<glm::vec2> l_vV;
    for (int l_iK = 0; l_iK <= l_iN; l_iK++) {
        const float l_fA = (l_fStartDeg + 360.0f * (float)((l_iK * l_iStep) % l_iN) / (float)l_iN) * g_fPi / 180.0f;
        l_vV.push_back({0.5f + 0.5f * std::cos(l_fA), 0.5f + 0.5f * std::sin(l_fA)});
    }
    return l_vV;
}
// The stroke's corners: Douglas-Peucker, the points further than `tol` from the straight line between two kept ones.
void f_Simplify(const std::vector<glm::vec2>& l_vS, size_t l_nA, size_t l_nB, float l_fTol, std::vector<size_t>& l_vKeep) {
    if (l_nB <= l_nA + 1) return;
    const glm::vec2 l_v2D = l_vS[l_nB] - l_vS[l_nA];
    const float l_fLen = glm::length(l_v2D);
    float l_fFar = -1.0f;
    size_t l_nFar = l_nA;
    for (size_t l_nI = l_nA + 1; l_nI < l_nB; l_nI++) {
        const glm::vec2 l_v2P = l_vS[l_nI] - l_vS[l_nA];
        const float l_fDist = l_fLen > 0.001f ? std::fabs(l_v2P.x * l_v2D.y - l_v2P.y * l_v2D.x) / l_fLen : glm::length(l_v2P);
        if (l_fDist > l_fFar) { l_fFar = l_fDist; l_nFar = l_nI; }
    }
    if (l_fFar <= l_fTol) return;
    f_Simplify(l_vS, l_nA, l_nFar, l_fTol, l_vKeep);
    l_vKeep.push_back(l_nFar);
    f_Simplify(l_vS, l_nFar, l_nB, l_fTol, l_vKeep);
}

// The stroke's straight parts, a part much shorter than the rest (a shake at a corner) melted into its neighbours.
std::vector<glm::vec2> f_StrokeParts(const std::vector<glm::vec2>& l_vS) {
    glm::vec2 l_v2Lo = l_vS[0], l_v2Hi = l_vS[0];
    for (glm::vec2 l_v2P : l_vS) { l_v2Lo = glm::min(l_v2Lo, l_v2P); l_v2Hi = glm::max(l_v2Hi, l_v2P); }
    const float l_fSide = std::max(l_v2Hi.x - l_v2Lo.x, l_v2Hi.y - l_v2Lo.y);
    std::vector<size_t> l_vKeep{0};
    f_Simplify(l_vS, 0, l_vS.size() - 1, l_fSide * 0.14f, l_vKeep);
    l_vKeep.push_back(l_vS.size() - 1);
    std::vector<glm::vec2> l_vParts;
    for (size_t l_nK = 1; l_nK < l_vKeep.size(); l_nK++) {
        const glm::vec2 l_v2D = l_vS[l_vKeep[l_nK]] - l_vS[l_vKeep[l_nK - 1]];
        if (glm::length(l_v2D) < l_fSide * 0.12f && !l_vParts.empty()) { l_vParts.back() += l_v2D; continue; }
        l_vParts.push_back(l_v2D);
    }
    return l_vParts;
}

// The turn from one part to the next in degrees, -180..180.
float f_TurnDeg(glm::vec2 l_v2A, glm::vec2 l_v2B) {
    return std::atan2(l_v2A.x * l_v2B.y - l_v2A.y * l_v2B.x, l_v2A.x * l_v2B.x + l_v2A.y * l_v2B.y) * 180.0f / g_fPi;
}
}  // namespace

std::vector<glm::vec2> f_ShapeCorners(const std::string& l_strName) {
    if (l_strName == toms::gesture::g_pszPentagram) return f_Ring(5, -90.0f, 2);   // the top, then every second point: a star in one stroke
    if (l_strName == toms::gesture::g_pszHexagram) {   // a six-pointed star in one stroke: long sides through it, two short ones
        const std::vector<glm::vec2> l_vRing = f_Ring(6, -90.0f, 1);
        return {l_vRing[0], l_vRing[2], l_vRing[5], l_vRing[3], l_vRing[1], l_vRing[4], l_vRing[0]};
    }
    if (l_strName == toms::gesture::g_pszTriangle) return {{0.5f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}, {0.5f, 0.0f}};
    if (l_strName == toms::gesture::g_pszSquare) return {{0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}, {0.0f, 0.0f}};
    if (l_strName == toms::gesture::g_pszCircle) return f_Ring(8, -90.0f, 1);
    if (l_strName == toms::gesture::g_pszLine) return {{0.0f, 0.5f}, {1.0f, 0.5f}};
    if (l_strName == toms::gesture::g_pszV) return {{0.0f, 0.45f}, {0.35f, 1.0f}, {1.0f, 0.0f}};
    if (l_strName == toms::gesture::g_pszM) return {{0.0f, 1.0f}, {0.2f, 0.0f}, {0.5f, 0.7f}, {0.8f, 0.0f}, {1.0f, 1.0f}};
    // the magic signs (docs/gameplay/33 §3): thunder, light, dark, poison
    if (l_strName == toms::gesture::g_pszBolt) return {{0.7f, 0.0f}, {0.25f, 0.55f}, {0.7f, 0.45f}, {0.3f, 1.0f}};
    if (l_strName == toms::gesture::g_pszDiamond) return {{0.5f, 0.0f}, {1.0f, 0.5f}, {0.5f, 1.0f}, {0.0f, 0.5f}, {0.5f, 0.0f}};
    if (l_strName == toms::gesture::g_pszMoon) return {{0.6f, 0.0f}, {0.08f, 0.3f}, {0.08f, 0.7f}, {0.6f, 1.0f}, {0.35f, 0.5f}, {0.6f, 0.0f}};
    if (l_strName == toms::gesture::g_pszSnake) return {{0.85f, 0.05f}, {0.15f, 0.3f}, {0.85f, 0.65f}, {0.15f, 0.95f}};
    return {};
}

std::vector<glm::vec2> f_ThinStroke(const std::vector<glm::vec2>& l_vStroke, size_t l_nMost) {
    if (l_nMost == 0 || l_vStroke.size() <= l_nMost + 1) return l_vStroke;
    std::vector<glm::vec2> l_vOut;
    l_vOut.reserve(l_nMost + 1);
    for (size_t l_nI = 0; l_nI <= l_nMost; l_nI++) l_vOut.push_back(l_vStroke[l_nI * (l_vStroke.size() - 1) / l_nMost]);
    return l_vOut;
}

int f_GestureTier(const std::string& l_strCue) {
    if (l_strCue == toms::gesture::g_pszWay) return 1;
    if (l_strCue == toms::gesture::g_pszV) return 2;
    if (l_strCue == toms::gesture::g_pszM) return 3;
    if (l_strCue == toms::gesture::g_pszSquare) return 4;
    return 0;
}

bool f_MatchGesture(const std::vector<glm::vec2>& l_vStroke, const std::string& l_strCue, float l_fExtraDeg) {
    if (l_vStroke.size() < 3) return false;
    const std::vector<glm::vec2> l_vP = f_StrokeParts(l_vStroke);
    std::vector<float> l_vT;
    for (size_t l_nK = 1; l_nK < l_vP.size(); l_nK++) l_vT.push_back(f_TurnDeg(l_vP[l_nK - 1], l_vP[l_nK]));
    if (l_strCue == toms::gesture::g_pszV) {   // not a straight line, and not straight back along itself
        return l_vP.size() == 2 && std::fabs(l_vT[0]) >= 50.0f - l_fExtraDeg && std::fabs(l_vT[0]) <= 172.0f + std::max(0.0f, l_fExtraDeg);
    }
    if (l_strCue == toms::gesture::g_pszM) {
        if (l_vP.size() != 4) return false;
        for (float l_fT : l_vT) if (std::fabs(l_fT) < 60.0f - l_fExtraDeg) return false;
        return l_vT[0] * l_vT[1] < 0.0f && l_vT[1] * l_vT[2] < 0.0f;
    }
    if (l_strCue == toms::gesture::g_pszSquare) {
        if (l_vP.size() != 4) return false;
        for (float l_fT : l_vT) if (std::fabs(std::fabs(l_fT) - 90.0f) > 35.0f + l_fExtraDeg) return false;
        if (l_vT[0] * l_vT[1] < 0.0f || l_vT[1] * l_vT[2] < 0.0f) return false;
        float l_fLen = 0.0f;
        for (glm::vec2 l_v2D : l_vP) l_fLen += glm::length(l_v2D);
        return glm::length(l_vStroke.back() - l_vStroke.front()) <= l_fLen * 0.15f;   // a quarter of it is one side: back near the start
    }
    return false;
}

bool f_ShapeClosed(const std::string& l_strName) { return l_strName == toms::gesture::g_pszPentagram || l_strName == toms::gesture::g_pszHexagram || l_strName == toms::gesture::g_pszTriangle || l_strName == toms::gesture::g_pszSquare || l_strName == toms::gesture::g_pszCircle ||
                                                       l_strName == toms::gesture::g_pszDiamond || l_strName == toms::gesture::g_pszMoon; }

glm::vec2 f_ShapePoint(const std::string& l_strName, glm::vec2 l_v2Centre, float l_fSize, float l_fT) {
    const std::vector<glm::vec2> l_vC = f_ShapeCorners(l_strName);
    if (l_vC.empty()) return l_v2Centre;
    auto l_fnAt = [&](glm::vec2 l_v2P) { return l_v2Centre + (l_v2P - glm::vec2(0.5f)) * l_fSize; };
    if (l_vC.size() == 1) return l_fnAt(l_vC[0]);
    float l_fTotal = 0.0f;
    for (size_t l_nK = 1; l_nK < l_vC.size(); l_nK++) l_fTotal += glm::length(l_vC[l_nK] - l_vC[l_nK - 1]);
    float l_fWant = std::clamp(l_fT, 0.0f, 1.0f) * l_fTotal;
    for (size_t l_nK = 1; l_nK < l_vC.size(); l_nK++) {
        const float l_fLen = glm::length(l_vC[l_nK] - l_vC[l_nK - 1]);
        if (l_fWant <= l_fLen || l_nK + 1 == l_vC.size()) return l_fnAt(l_vC[l_nK - 1] + (l_vC[l_nK] - l_vC[l_nK - 1]) * (l_fLen > 0.0f ? std::min(1.0f, l_fWant / l_fLen) : 1.0f));
        l_fWant -= l_fLen;
    }
    return l_fnAt(l_vC.back());
}

void cShapeTrace::f_Start(const std::string& l_strShape, glm::vec2 l_v2Centre, float l_fSize, float l_fCornerRadius, bool l_bEveryPoint) {
    *this = cShapeTrace{};
    for (glm::vec2 l_v2P : f_ShapeCorners(l_strShape)) m_vPts.push_back(l_v2Centre + (l_v2P - glm::vec2(0.5f)) * l_fSize);
    m_fRadius = l_fCornerRadius;
    m_bEveryPoint = l_bEveryPoint && f_ShapeClosed(l_strShape);
}

int cShapeTrace::f_Pointer(int l_iPhase, float l_fX, float l_fY) {
    if (l_iPhase == 0) m_bDown = true;
    if (!m_bDown) return 0;
    if (l_iPhase == 2) m_bDown = false;
    m_v2Last = {l_fX, l_fY};
    const int l_iBefore = f_Steps();
    while (!f_Done() && glm::length(m_v2Last - m_vPts[(size_t)m_iReached]) <= m_fRadius) m_iReached++;   // (a closed shape's end is its start again)
    if (m_bEveryPoint && m_iReached == f_StepCount()) m_iReached++;   // every point lit: the last side closes by itself
    return f_Steps() - l_iBefore;
}

bool f_MatchStroke(const std::vector<glm::vec2>& l_vStroke, const std::string& l_strShape, float l_fTolerance) {
    std::vector<glm::vec2> l_vC = f_ShapeCorners(l_strShape);
    if (l_vC.empty() || l_vStroke.size() < 2) return false;
    glm::vec2 l_v2Lo = l_vStroke[0], l_v2Hi = l_vStroke[0];
    for (glm::vec2 l_v2P : l_vStroke) { l_v2Lo = glm::min(l_v2Lo, l_v2P); l_v2Hi = glm::max(l_v2Hi, l_v2P); }
    const float l_fSide = std::max(l_v2Hi.x - l_v2Lo.x, l_v2Hi.y - l_v2Lo.y);
    if (l_fSide < 1.0f) return false;
    // the stroke in its own box: the longer side 1, the shorter kept in proportion and centred (a thin line stays thin)
    const glm::vec2 l_v2Off = (glm::vec2(l_fSide) - (l_v2Hi - l_v2Lo)) * 0.5f;
    std::vector<glm::vec2> l_vS;
    for (glm::vec2 l_v2P : l_vStroke) l_vS.push_back((l_v2P - l_v2Lo + l_v2Off) / l_fSide);
    auto l_fnPasses = [&](const std::vector<glm::vec2>& l_vCorners) {   // each corner, in order, near a later point
        size_t l_nFrom = 0;
        for (glm::vec2 l_v2K : l_vCorners) {
            size_t l_nHit = l_vS.size();
            for (size_t l_nI = l_nFrom; l_nI < l_vS.size(); l_nI++)
                if (glm::length(l_vS[l_nI] - l_v2K) <= l_fTolerance) { l_nHit = l_nI; break; }
            if (l_nHit == l_vS.size()) return false;
            l_nFrom = l_nHit;
        }
        return true;
    };
    if (l_strShape == toms::gesture::g_pszCircle)   // round: every point about as far from the middle (a triangle's corners stick out)
        for (glm::vec2 l_v2P : l_vS)
            if (glm::length(l_v2P - glm::vec2(0.5f)) > 0.5f + l_fTolerance || glm::length(l_v2P - glm::vec2(0.5f)) < 0.5f - 1.5f * l_fTolerance) return false;
    if (!f_ShapeClosed(l_strShape)) {
        std::vector<glm::vec2> l_vBack(l_vC.rbegin(), l_vC.rend());
        return l_fnPasses(l_vC) || l_fnPasses(l_vBack);
    }
    l_vC.pop_back();   // a closed shape: try each corner as the start, both ways round
    const size_t l_nN = l_vC.size();
    for (size_t l_nFirst = 0; l_nFirst < l_nN; l_nFirst++)
        for (int l_iDir : {1, -1}) {
            std::vector<glm::vec2> l_vOrder;
            for (size_t l_nK = 0; l_nK <= l_nN; l_nK++) {
                const int l_iIdx = (((int)l_nFirst + l_iDir * (int)l_nK) % (int)l_nN + (int)l_nN) % (int)l_nN;
                l_vOrder.push_back(l_vC[(size_t)l_iIdx]);
            }
            if (l_fnPasses(l_vOrder)) return true;
        }
    return false;
}

} // namespace toms
