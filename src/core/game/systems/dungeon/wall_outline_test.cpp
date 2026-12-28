// wall_outline_test.cpp -- wall_outline.h: the smooth walls of small hand-made floors and of 60 mazes of each shape: no
// wall near an open tile's middle, none across a step the hero can take, every wall closed, the tops covering exactly
// the walls, the grounds all the rest. Exits 0 on success.
#include "maze_maker.h"
#include "wall_outline.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

namespace {

float f_Cross(const glm::vec2& l_v2A, const glm::vec2& l_v2B) { return l_v2A.x * l_v2B.y - l_v2A.y * l_v2B.x; }

float f_Distance(const glm::vec2& l_v2P, const glm::vec2& l_v2A, const glm::vec2& l_v2B) {
    const glm::vec2 l_v2D = l_v2B - l_v2A;
    const float l_fT = std::clamp(glm::dot(l_v2P - l_v2A, l_v2D) / std::max(1e-9f, glm::dot(l_v2D, l_v2D)), 0.0f, 1.0f);
    return glm::length(l_v2P - l_v2A - l_v2D * l_fT);
}

bool f_Meet(const glm::vec2& l_v2A, const glm::vec2& l_v2B, const glm::vec2& l_v2C, const glm::vec2& l_v2D) {
    const float l_fU = f_Cross(l_v2B - l_v2A, l_v2C - l_v2A), l_fV = f_Cross(l_v2B - l_v2A, l_v2D - l_v2A);
    const float l_fS = f_Cross(l_v2D - l_v2C, l_v2A - l_v2C), l_fT = f_Cross(l_v2D - l_v2C, l_v2B - l_v2C);
    return l_fU * l_fV < 0.0f && l_fS * l_fT < 0.0f;
}

// Every rule of a floor's walls; the nearest a wall comes to an open tile's middle
float f_CheckFloor(const std::vector<std::string>& l_vRows, const std::string& l_strWho) {
    const toms::sWallOutline l_oOut = toms::f_WallOutline(l_vRows);
    auto l_fnOpen = [&](int l_iX, int l_iY) { return l_iY >= 0 && l_iX >= 0 && l_iY < (int)l_vRows.size() && l_iX < (int)l_vRows[0].size() && l_vRows[(size_t)l_iY][(size_t)l_iX] != '#'; };
    float l_fNear = 1e9f;
    int l_iAcross = 0, l_iWrongSide = 0, l_iGaps = 0;
    glm::vec2 l_v2Start = l_oOut.m_vFaces.empty() ? glm::vec2(0.0f) : l_oOut.m_vFaces[0].m_v2A;
    float l_fInside = 0.0f;   // the open ground's area inside the lines (open on their left: each adds with its sign)
    for (size_t l_nF = 0; l_nF < l_oOut.m_vFaces.size(); l_nF++) {
        const toms::sWallFace& l_oF = l_oOut.m_vFaces[l_nF];
        const bool l_bLast = l_nF + 1 == l_oOut.m_vFaces.size() || l_oOut.m_vFaces[l_nF + 1].m_fFrom == 0.0f;
        const glm::vec2 l_v2Next = l_bLast ? l_v2Start : l_oOut.m_vFaces[l_nF + 1].m_v2A;
        if (glm::length(l_v2Next - l_oF.m_v2B) > 1e-4f) l_iGaps++;
        if (l_bLast && l_nF + 1 < l_oOut.m_vFaces.size()) l_v2Start = l_oOut.m_vFaces[l_nF + 1].m_v2A;
        l_fInside += 0.5f * f_Cross(l_oF.m_v2A, l_oF.m_v2B);
        const glm::vec2 l_v2Mid = (l_oF.m_v2A + l_oF.m_v2B) * 0.5f;
        const int l_iCx = (int)std::floor(l_v2Mid.x), l_iCy = (int)std::floor(l_v2Mid.y);
        for (int l_iY = l_iCy - 2; l_iY <= l_iCy + 2; l_iY++)
            for (int l_iX = l_iCx - 2; l_iX <= l_iCx + 2; l_iX++) {
                const glm::vec2 l_v2P((float)l_iX + 0.5f, (float)l_iY + 0.5f);
                if (!l_fnOpen(l_iX, l_iY)) continue;
                l_fNear = std::min(l_fNear, f_Distance(l_v2P, l_oF.m_v2A, l_oF.m_v2B));
                // the four steps from this tile to a later one
                static const int l_arrW[4][2] = {{1, 0}, {0, 1}, {1, 1}, {-1, 1}};
                for (const auto& l_arrS : l_arrW) {
                    if (!l_fnOpen(l_iX + l_arrS[0], l_iY + l_arrS[1]) || !l_fnOpen(l_iX + l_arrS[0], l_iY) || !l_fnOpen(l_iX, l_iY + l_arrS[1])) continue;
                    if (f_Meet(l_v2P, l_v2P + glm::vec2((float)l_arrS[0], (float)l_arrS[1]), l_oF.m_v2A, l_oF.m_v2B)) l_iAcross++;
                }
            }
        const glm::vec2 l_v2D = l_oF.m_v2B - l_oF.m_v2A;
        if (glm::dot(l_oF.m_v2NormalA + l_oF.m_v2NormalB, glm::vec2(-l_v2D.y, l_v2D.x)) <= 0.0f) l_iWrongSide++;
    }
    float l_fTops = 0.0f;
    for (const auto& l_arrT : l_oOut.m_vTops) l_fTops += 0.5f * std::fabs(f_Cross(l_arrT[1] - l_arrT[0], l_arrT[2] - l_arrT[0]));
    const float l_fAll = (float)(l_vRows[0].size() + 1) * (float)(l_vRows.size() + 1);   // from the outer tiles' middles
    float l_fGrounds = 0.0f;
    for (const auto& l_arrT : l_oOut.m_vGrounds) l_fGrounds += 0.5f * std::fabs(f_Cross(l_arrT[1] - l_arrT[0], l_arrT[2] - l_arrT[0]));
    CHECK(std::fabs(l_fGrounds - std::fabs(l_fInside)) < l_fAll * 0.001f + 0.05f, l_strWho + ": the ground's triangles " + std::to_string(l_fGrounds) + ", not the open ground's " + std::to_string(l_fInside));
    CHECK(l_iGaps == 0, l_strWho + ": " + std::to_string(l_iGaps) + " gaps in the walls");
    CHECK(l_iAcross == 0, l_strWho + ": " + std::to_string(l_iAcross) + " steps go through a wall");
    CHECK(l_iWrongSide == 0, l_strWho + ": " + std::to_string(l_iWrongSide) + " faces look into the wall");
    CHECK(l_fNear >= toms::sWallOutline::m_fKeep, l_strWho + ": a wall " + std::to_string(l_fNear) + " from an open tile's middle");
    CHECK(std::fabs(l_fTops + std::fabs(l_fInside) - l_fAll) < l_fAll * 0.001f + 0.05f,
          l_strWho + ": tops " + std::to_string(l_fTops) + " + open " + std::to_string(l_fInside) + " is not " + std::to_string(l_fAll));
    return l_fNear;
}

}  // namespace

int main() {
    f_CheckFloor({"#####", "#...#", "#...#", "#...#", "#####"}, "a small room");
    f_CheckFloor({"#######", "#.....#", "#..#..#", "#.....#", "#######"}, "a pillar");
    f_CheckFloor({"########", "#...####", "##...###", "###...##", "####...#", "########"}, "a stepped passage");
    f_CheckFloor({"......", "......", "......"}, "open to the map's edge");
    {   // two rooms that touch only at a corner stay apart (the hero cannot step across it)
        const toms::sWallOutline l_oOut = toms::f_WallOutline({"######", "#..###", "#..###", "###..#", "###..#", "######"});
        int l_iLoops = 0;
        for (const toms::sWallFace& l_oF : l_oOut.m_vFaces) l_iLoops += l_oF.m_fFrom == 0.0f;
        CHECK(l_iLoops == 2, "rooms touching at a corner: " + std::to_string(l_iLoops) + " walls, not 2");
    }
    std::ifstream l_oIn("data/dungeon.json", std::ios::binary);
    toms::cMazeMaker l_oMaker;
    CHECK(l_oMaker.f_Load(nlohmann::json::parse(l_oIn, nullptr, false)), "data/dungeon.json");
    for (const toms::sMazeShape& l_oShape : l_oMaker.f_Shapes()) {
        float l_fNear = 1e9f;
        for (uint32_t l_uSeed = 0; l_uSeed < 60 && g_iFail < 10; l_uSeed++)
            l_fNear = std::min(l_fNear, f_CheckFloor(l_oMaker.f_Make(l_oShape, l_uSeed).m_vRows, l_oShape.m_strId + " seed " + std::to_string(l_uSeed)));
        std::printf("%s: no wall nearer than %.2f m to an open tile's middle\n", l_oShape.m_strId.c_str(), l_fNear);
    }
    std::printf(g_iFail ? "wall_outline_test: %d failed\n" : "wall_outline_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
