// wall_outline.cpp -- see wall_outline.h.
//
// Marching squares over the tiles' middles: the map is cut into squares whose corners are four tiles' middles; the line
// crosses a square's side where one of its tiles is open and the other is not, halfway. Those points, joined, are closed
// loops (open ground on one side all along). The points are then smoothed along their loop, never far from where they
// began, and a curve is drawn through them. A square's own part of the walls' top is the rest of the square.
#include "wall_outline.h"

#include <algorithm>
#include <cmath>

namespace toms {
namespace {

constexpr int g_iPieces = 3;           // a curve's straight pieces, from one point to the next
constexpr float g_fMostMoved = 0.16f;  // a smoothed point stays this near its place (metres)
constexpr float g_fMostIn = 0.07f;     // and moves at most this much toward its open tile's middle (walls keep away from the hero)

struct sPoint { glm::vec2 m_v2At{0.0f}, m_v2First{0.0f}, m_v2Normal{0.0f}, m_v2Open{0.0f}; int m_iNext = -1, m_iPrev = -1; };   // (m_v2Open: the way to its open tile)

glm::vec2 f_Curve(const glm::vec2& l_v2A, const glm::vec2& l_v2B, const glm::vec2& l_v2C, const glm::vec2& l_v2D, float l_fT) {   // Catmull-Rom, b to c
    return 0.5f * (2.0f * l_v2B + (l_v2C - l_v2A) * l_fT + (2.0f * l_v2A - 5.0f * l_v2B + 4.0f * l_v2C - l_v2D) * l_fT * l_fT +
                   (3.0f * l_v2B - l_v2A - 3.0f * l_v2C + l_v2D) * l_fT * l_fT * l_fT);
}

glm::vec2 f_Unit(const glm::vec2& l_v2V) { const float l_fL = glm::length(l_v2V); return l_fL > 1e-6f ? l_v2V / l_fL : glm::vec2(1.0f, 0.0f); }

class cOutliner {
public:
    explicit cOutliner(const std::vector<std::string>& l_vRows) : m_vRows(l_vRows), m_iH((int)l_vRows.size()) {
        for (const std::string& l_strR : l_vRows) m_iW = std::max(m_iW, (int)l_strR.size());
        m_vPointOf.assign((size_t)(m_iW + 2) * (size_t)(m_iH + 2) * 2, -1);
    }

    sWallOutline f_Make() {
        // the squares: (x, y) has the middles of tiles x..x+1, y..y+1 at its corners
        for (int l_iY = -1; l_iY < m_iH; l_iY++) for (int l_iX = -1; l_iX < m_iW; l_iX++) f_Join(l_iX, l_iY);
        f_Smooth();
        f_Faces();
        for (int l_iY = -1; l_iY < m_iH; l_iY++) for (int l_iX = -1; l_iX < m_iW; l_iX++) { f_Top(l_iX, l_iY); f_Ground(l_iX, l_iY); }
        return std::move(m_oOut);
    }

private:
    bool f_Open(int l_iX, int l_iY) const {
        return l_iY >= 0 && l_iY < m_iH && l_iX >= 0 && l_iX < (int)m_vRows[(size_t)l_iY].size() && m_vRows[(size_t)l_iY][(size_t)l_iX] != '#';
    }
    // a square's corner, round it: 0 (x, y), 1 (x + 1, y), 2 (x + 1, y + 1), 3 (x, y + 1)
    static glm::ivec2 f_Corner(int l_iX, int l_iY, int l_iC) { return {l_iX + ((l_iC & 3) == 1 || (l_iC & 3) == 2 ? 1 : 0), l_iY + ((l_iC & 3) >= 2 ? 1 : 0)}; }
    bool f_CornerOpen(int l_iX, int l_iY, int l_iC) const { const glm::ivec2 l_v2C = f_Corner(l_iX, l_iY, l_iC); return f_Open(l_v2C.x, l_v2C.y); }
    static glm::vec2 f_Middle(const glm::ivec2& l_v2T) { return glm::vec2(l_v2T) + 0.5f; }

    // The point on a square's side, from corner c to the next one (made when first asked)
    int f_Point(int l_iX, int l_iY, int l_iC) {
        const glm::ivec2 l_v2A = f_Corner(l_iX, l_iY, l_iC), l_v2B = f_Corner(l_iX, l_iY, l_iC + 1), l_v2L = glm::min(l_v2A, l_v2B);
        int& l_iP = m_vPointOf[((size_t)(l_v2L.y + 1) * (size_t)(m_iW + 2) + (size_t)(l_v2L.x + 1)) * 2 + (l_v2A.x == l_v2B.x ? 1 : 0)];
        if (l_iP < 0) {
            l_iP = (int)m_vPoints.size();
            sPoint l_oP;
            l_oP.m_v2At = l_oP.m_v2First = (f_Middle(l_v2A) + f_Middle(l_v2B)) * 0.5f;
            l_oP.m_v2Open = f_Open(l_v2A.x, l_v2A.y) ? glm::vec2(l_v2A - l_v2B) : glm::vec2(l_v2B - l_v2A);
            m_vPoints.push_back(l_oP);
        }
        return l_iP;
    }

    // The line through a square: past each run of open corners, from the side after it to the side before it. Two open
    // corners across from each other are two runs (he cannot step between them), so the walls between them are joined.
    void f_Join(int l_iX, int l_iY) {
        for (int l_iC = 0; l_iC < 4; l_iC++) {
            if (!f_CornerOpen(l_iX, l_iY, l_iC) || f_CornerOpen(l_iX, l_iY, l_iC + 3)) continue;   // (a run's first corner)
            int l_iLast = l_iC;
            while (f_CornerOpen(l_iX, l_iY, l_iLast + 1)) l_iLast++;
            const int l_iFrom = f_Point(l_iX, l_iY, l_iLast & 3), l_iTo = f_Point(l_iX, l_iY, (l_iC + 3) & 3);
            m_vPoints[(size_t)l_iFrom].m_iNext = l_iTo;
            m_vPoints[(size_t)l_iTo].m_iPrev = l_iFrom;
        }
    }

    const sPoint& f_Next(const sPoint& l_oP) const { return m_vPoints[(size_t)l_oP.m_iNext]; }
    const sPoint& f_Prev(const sPoint& l_oP) const { return m_vPoints[(size_t)l_oP.m_iPrev]; }

    void f_Smooth() {
        std::vector<glm::vec2> l_vTo(m_vPoints.size());
        for (int l_iPass = 0; l_iPass < 5; l_iPass++) {
            for (size_t l_nI = 0; l_nI < m_vPoints.size(); l_nI++) {
                const sPoint& l_oP = m_vPoints[l_nI];
                glm::vec2 l_v2Off = l_oP.m_v2At * 0.5f + (f_Prev(l_oP).m_v2At + f_Next(l_oP).m_v2At) * 0.25f - l_oP.m_v2First;
                const float l_fL = glm::length(l_v2Off);
                if (l_fL > g_fMostMoved) l_v2Off *= g_fMostMoved / l_fL;
                l_v2Off -= l_oP.m_v2Open * std::max(0.0f, glm::dot(l_v2Off, l_oP.m_v2Open) - g_fMostIn);
                l_vTo[l_nI] = l_oP.m_v2First + l_v2Off;
            }
            for (size_t l_nI = 0; l_nI < m_vPoints.size(); l_nI++) m_vPoints[l_nI].m_v2At = l_vTo[l_nI];
        }
        for (sPoint& l_oP : m_vPoints) {
            const glm::vec2 l_v2Way = f_Unit(f_Next(l_oP).m_v2At - f_Prev(l_oP).m_v2At);
            l_oP.m_v2Normal = {-l_v2Way.y, l_v2Way.x};   // toward the open ground
        }
    }

    glm::vec2 f_At(const sPoint& l_oP, int l_iPiece) const {   // along the curve from a point to its next
        const sPoint& l_oN = f_Next(l_oP);
        if (l_iPiece <= 0) return l_oP.m_v2At;
        if (l_iPiece >= g_iPieces) return l_oN.m_v2At;
        return f_Curve(f_Prev(l_oP).m_v2At, l_oP.m_v2At, l_oN.m_v2At, f_Next(l_oN).m_v2At, (float)l_iPiece / (float)g_iPieces);
    }

    void f_Faces() {
        std::vector<char> l_vDone(m_vPoints.size(), 0);
        for (size_t l_nS = 0; l_nS < m_vPoints.size(); l_nS++) {
            if (l_vDone[l_nS]) continue;
            const size_t l_nFirst = m_oOut.m_vFaces.size();
            float l_fAlong = 0.0f;
            for (size_t l_nP = l_nS; !l_vDone[l_nP]; l_nP = (size_t)m_vPoints[l_nP].m_iNext) {
                l_vDone[l_nP] = 1;
                const sPoint &l_oP = m_vPoints[l_nP], &l_oN = f_Next(l_oP);
                for (int l_iK = 0; l_iK < g_iPieces; l_iK++) {
                    sWallFace l_oF;
                    l_oF.m_v2A = f_At(l_oP, l_iK);
                    l_oF.m_v2B = f_At(l_oP, l_iK + 1);
                    l_oF.m_v2NormalA = f_Unit(glm::mix(l_oP.m_v2Normal, l_oN.m_v2Normal, (float)l_iK / (float)g_iPieces));
                    l_oF.m_v2NormalB = f_Unit(glm::mix(l_oP.m_v2Normal, l_oN.m_v2Normal, (float)(l_iK + 1) / (float)g_iPieces));
                    l_oF.m_fFrom = l_fAlong;
                    l_fAlong += glm::length(l_oF.m_v2B - l_oF.m_v2A);
                    l_oF.m_fTo = l_fAlong;
                    m_oOut.m_vFaces.push_back(l_oF);
                }
            }
            const float l_fScale = std::max(1.0f, std::round(l_fAlong)) / std::max(1e-4f, l_fAlong);   // a whole number round
            for (size_t l_nF = l_nFirst; l_nF < m_oOut.m_vFaces.size(); l_nF++) { m_oOut.m_vFaces[l_nF].m_fFrom *= l_fScale; m_oOut.m_vFaces[l_nF].m_fTo *= l_fScale; }
        }
    }

    // A square's part of the walls' top: its wall corners and the line, as a fan from a point that sees all of it
    void f_Top(int l_iX, int l_iY) {
        std::vector<glm::vec2> l_vRound;
        glm::vec2 l_v2Sum(0.0f), l_v2Apart(0.0f);
        int l_iWalls = 0;
        for (int l_iC = 0; l_iC < 4; l_iC++) {
            const glm::vec2 l_v2C = f_Middle(f_Corner(l_iX, l_iY, l_iC));
            if (!f_CornerOpen(l_iX, l_iY, l_iC)) {
                l_vRound.push_back(l_v2C);
                l_v2Sum += l_v2C;
                l_iWalls++;
                if (!f_CornerOpen(l_iX, l_iY, l_iC + 1) && !f_CornerOpen(l_iX, l_iY, l_iC + 3)) l_v2Apart = l_v2C;   // (3 walls: the one across from the open tile)
                continue;
            }
            if (f_CornerOpen(l_iX, l_iY, l_iC + 1)) continue;   // the run's last corner has its line
            const sPoint& l_oP = m_vPoints[(size_t)f_Point(l_iX, l_iY, l_iC)];
            for (int l_iK = g_iPieces; l_iK >= 0; l_iK--) l_vRound.push_back(f_At(l_oP, l_iK));
        }
        if (l_iWalls == 0) return;
        const glm::vec2 l_v2From = l_iWalls == 3 ? l_v2Apart : l_v2Sum / (float)l_iWalls;
        for (size_t l_nI = 0; l_nI < l_vRound.size(); l_nI++) {
            const glm::vec2 &l_v2A = l_vRound[l_nI], &l_v2B = l_vRound[(l_nI + 1) % l_vRound.size()];
            const float l_fArea = (l_v2A.x - l_v2From.x) * (l_v2B.y - l_v2From.y) - (l_v2A.y - l_v2From.y) * (l_v2B.x - l_v2From.x);
            if (std::fabs(l_fArea) > 1e-6f) m_oOut.m_vTops.push_back({l_v2From, l_v2A, l_v2B});
        }
    }

    // A square's part of the open ground: each run of open corners and the line past it (one fan a run)
    void f_Ground(int l_iX, int l_iY) {
        int l_iOpen = 0;
        for (int l_iC = 0; l_iC < 4; l_iC++) l_iOpen += f_CornerOpen(l_iX, l_iY, l_iC) ? 1 : 0;
        auto l_fnFan = [&](const glm::vec2& l_v2From, const std::vector<glm::vec2>& l_vRound) {
            for (size_t l_nI = 0; l_nI < l_vRound.size(); l_nI++) {
                const glm::vec2 &l_v2A = l_vRound[l_nI], &l_v2B = l_vRound[(l_nI + 1) % l_vRound.size()];
                const float l_fArea = (l_v2A.x - l_v2From.x) * (l_v2B.y - l_v2From.y) - (l_v2A.y - l_v2From.y) * (l_v2B.x - l_v2From.x);
                if (std::fabs(l_fArea) > 1e-6f) m_oOut.m_vGrounds.push_back({l_v2From, l_v2A, l_v2B});
            }
        };
        if (l_iOpen == 4) {
            std::vector<glm::vec2> l_vRound;
            for (int l_iC = 0; l_iC < 4; l_iC++) l_vRound.push_back(f_Middle(f_Corner(l_iX, l_iY, l_iC)));
            l_fnFan(l_vRound[0], l_vRound);
            return;
        }
        for (int l_iC = 0; l_iC < 4; l_iC++) {
            if (!f_CornerOpen(l_iX, l_iY, l_iC) || f_CornerOpen(l_iX, l_iY, l_iC + 3)) continue;   // (a run's first corner)
            std::vector<glm::vec2> l_vRound;
            int l_iLast = l_iC;
            for (;; l_iLast++) {
                l_vRound.push_back(f_Middle(f_Corner(l_iX, l_iY, l_iLast)));
                if (!f_CornerOpen(l_iX, l_iY, l_iLast + 1)) break;
            }
            glm::vec2 l_v2From(0.0f);   // sees all of it: its corners' middle (of three, the middle one)
            for (const glm::vec2& l_v2C : l_vRound) l_v2From += l_v2C / (float)l_vRound.size();
            if (l_vRound.size() == 3) l_v2From = l_vRound[1];
            const sPoint& l_oP = m_vPoints[(size_t)f_Point(l_iX, l_iY, l_iLast & 3)];
            for (int l_iK = 0; l_iK <= g_iPieces; l_iK++) l_vRound.push_back(f_At(l_oP, l_iK));
            l_fnFan(l_v2From, l_vRound);
        }
    }

    const std::vector<std::string>& m_vRows;
    int m_iW = 0, m_iH = 0;
    std::vector<int> m_vPointOf;     // a tile's side to the right (0) or below (1) -> its point
    std::vector<sPoint> m_vPoints;
    sWallOutline m_oOut;
};

}  // namespace

sWallOutline f_WallOutline(const std::vector<std::string>& l_vRows) { return cOutliner(l_vRows).f_Make(); }

}  // namespace toms
