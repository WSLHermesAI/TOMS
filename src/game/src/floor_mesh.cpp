// floor_mesh.cpp -- see floor_mesh.h.
#include "field_keys.h"    // toms::field: every data field by its constant
#include "floor_mesh.h"
#include "wall_outline.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <json.hpp>

#include <cstdint>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace toms::next {
namespace {

struct sPart {
    std::vector<glm::vec3> m_vPos, m_vNor;
    std::vector<glm::vec4> m_vTan;
    std::vector<glm::vec2> m_vUv;
    std::vector<uint32_t> m_vIdx;

    // Four corners round a quad facing `normal` (turned so its triangles face it: glTF fronts are counter-clockwise).
    void f_Quad(glm::vec3 l_arrP[4], const glm::vec3& l_v3N, const glm::vec3& l_v3T, glm::vec2 l_arrUv[4]) {
        if (glm::dot(glm::cross(l_arrP[1] - l_arrP[0], l_arrP[2] - l_arrP[0]), l_v3N) < 0.0f) {
            std::swap(l_arrP[1], l_arrP[3]);
            std::swap(l_arrUv[1], l_arrUv[3]);
        }
        const uint32_t l_uBase = (uint32_t)m_vPos.size();
        for (int l_iI = 0; l_iI < 4; l_iI++) {
            m_vPos.push_back(l_arrP[l_iI]);
            m_vNor.push_back(l_v3N);
            m_vTan.push_back(glm::vec4(l_v3T, 1.0f));
            m_vUv.push_back(l_arrUv[l_iI]);
        }
        for (uint32_t l_uI : {0u, 1u, 2u, 0u, 2u, 3u}) m_vIdx.push_back(l_uBase + l_uI);
    }
    uint32_t f_Point(const glm::vec3& l_v3P, const glm::vec3& l_v3N, const glm::vec3& l_v3T, const glm::vec2& l_v2Uv) {
        m_vPos.push_back(l_v3P);
        m_vNor.push_back(l_v3N);
        m_vTan.push_back(glm::vec4(l_v3T, 1.0f));
        m_vUv.push_back(l_v2Uv);
        return (uint32_t)m_vPos.size() - 1;
    }
    void f_Triangle(uint32_t l_uA, uint32_t l_uB, uint32_t l_uC, const glm::vec3& l_v3Facing) {
        if (glm::dot(glm::cross(m_vPos[l_uB] - m_vPos[l_uA], m_vPos[l_uC] - m_vPos[l_uA]), l_v3Facing) < 0.0f) std::swap(l_uB, l_uC);
        for (uint32_t l_uI : {l_uA, l_uB, l_uC}) m_vIdx.push_back(l_uI);
    }
};

// The smooth walls' tops are dark: seen from a corner they would be taken for ground (a wall whose face looks away)
constexpr float g_fSmoothTopShade = 0.4f;

// The smooth walls (wall_outline.h): their faces, lit round the bends, and their tops
void f_AddSmoothWalls(const std::vector<std::string>& l_vWalls, float l_fHeight, sPart& l_oSide, sPart& l_oTop) {
    const sWallOutline l_oOut = f_WallOutline(l_vWalls);
    const glm::vec3 l_v3Up(0.0f, 1.0f, 0.0f);
    for (const sWallFace& l_oF : l_oOut.m_vFaces) {
        const glm::vec2 l_v2Along = l_oF.m_v2B - l_oF.m_v2A;
        const glm::vec3 l_v3Along = glm::normalize(glm::vec3(l_v2Along.x, 0.0f, l_v2Along.y));
        const glm::vec3 l_v3Na(l_oF.m_v2NormalA.x, 0.0f, l_oF.m_v2NormalA.y), l_v3Nb(l_oF.m_v2NormalB.x, 0.0f, l_oF.m_v2NormalB.y);
        const uint32_t l_uA0 = l_oSide.f_Point({l_oF.m_v2A.x, 0.0f, l_oF.m_v2A.y}, l_v3Na, l_v3Along, {l_oF.m_fFrom, l_fHeight});
        const uint32_t l_uB0 = l_oSide.f_Point({l_oF.m_v2B.x, 0.0f, l_oF.m_v2B.y}, l_v3Nb, l_v3Along, {l_oF.m_fTo, l_fHeight});
        const uint32_t l_uB1 = l_oSide.f_Point({l_oF.m_v2B.x, l_fHeight, l_oF.m_v2B.y}, l_v3Nb, l_v3Along, {l_oF.m_fTo, 0.0f});
        const uint32_t l_uA1 = l_oSide.f_Point({l_oF.m_v2A.x, l_fHeight, l_oF.m_v2A.y}, l_v3Na, l_v3Along, {l_oF.m_fFrom, 0.0f});
        l_oSide.f_Triangle(l_uA0, l_uB0, l_uB1, l_v3Na + l_v3Nb);
        l_oSide.f_Triangle(l_uA0, l_uB1, l_uA1, l_v3Na + l_v3Nb);
    }
    for (const std::array<glm::vec2, 3>& l_arrT : l_oOut.m_vTops) {
        uint32_t l_arrU[3];
        for (int l_iK = 0; l_iK < 3; l_iK++) l_arrU[l_iK] = l_oTop.f_Point({l_arrT[(size_t)l_iK].x, l_fHeight, l_arrT[(size_t)l_iK].y}, l_v3Up, {1.0f, 0.0f, 0.0f}, l_arrT[(size_t)l_iK]);
        l_oTop.f_Triangle(l_arrU[0], l_arrU[1], l_arrU[2], l_v3Up);
    }
}

}  // namespace

std::vector<sWallPiece> f_FloorWallPieces(const std::vector<std::string>& l_vWalls, float l_fWallHeight) {
    std::vector<sWallPiece> l_vOut;
    const int l_iH = (int)l_vWalls.size();
    auto l_fnWall = [&](int l_iX, int l_iZ) {
        return l_iZ >= 0 && l_iZ < l_iH && l_iX >= 0 && l_iX < (int)l_vWalls[(size_t)l_iZ].size() && l_vWalls[(size_t)l_iZ][(size_t)l_iX] == '#';
    };
    const glm::vec3 l_v3Up(0.0f, 1.0f, 0.0f);
    // a face: the unit face (facing +z, from its origin 1 m along +x) turned about y and put at its start corner
    auto l_fnFace = [&](float l_fX, float l_fZ, float l_fDeg, const glm::vec3& l_v3A, const glm::vec3& l_v3B) {
        sWallPiece l_oP;
        l_oP.m_mat4Place = glm::rotate(glm::translate(glm::mat4(1.0f), glm::vec3(l_fX, 0.0f, l_fZ)), glm::radians(l_fDeg), l_v3Up);
        l_oP.m_v3Min = glm::min(l_v3A, l_v3B);
        l_oP.m_v3Max = glm::max(l_v3A, l_v3B) + glm::vec3(0.0f, l_fWallHeight, 0.0f);
        l_vOut.push_back(l_oP);
    };
    for (int l_iZ = 0; l_iZ < l_iH; l_iZ++)
        for (int l_iX = 0; l_iX < (int)l_vWalls[(size_t)l_iZ].size(); l_iX++) {
            if (!l_fnWall(l_iX, l_iZ)) continue;
            const float l_fX = (float)l_iX, l_fZ = (float)l_iZ;
            sWallPiece l_oTop;
            l_oTop.m_mat4Place = glm::translate(glm::mat4(1.0f), glm::vec3(l_fX, 0.0f, l_fZ));
            l_oTop.m_v3Min = glm::vec3(l_fX, l_fWallHeight, l_fZ);
            l_oTop.m_v3Max = glm::vec3(l_fX + 1.0f, l_fWallHeight, l_fZ + 1.0f);
            l_oTop.m_bTop = true;
            l_vOut.push_back(l_oTop);
            // (as the merged model's faces: the same corners, the same UVs a metre apart)
            if (!l_fnWall(l_iX, l_iZ - 1)) l_fnFace(l_fX + 1, l_fZ, 180.0f, {l_fX, 0, l_fZ}, {l_fX + 1, 0, l_fZ});            // north
            if (!l_fnWall(l_iX, l_iZ + 1)) l_fnFace(l_fX, l_fZ + 1, 0.0f, {l_fX, 0, l_fZ + 1}, {l_fX + 1, 0, l_fZ + 1});      // south
            if (!l_fnWall(l_iX - 1, l_iZ)) l_fnFace(l_fX, l_fZ, -90.0f, {l_fX, 0, l_fZ}, {l_fX, 0, l_fZ + 1});                // west
            if (!l_fnWall(l_iX + 1, l_iZ)) l_fnFace(l_fX + 1, l_fZ + 1, 90.0f, {l_fX + 1, 0, l_fZ}, {l_fX + 1, 0, l_fZ + 1}); // east
        }
    return l_vOut;
}

std::string f_MakeFloorGlb(const std::vector<std::string>& l_vWalls, const std::string& l_strLook, float l_fWallHeight, float l_fGroundRepeat,
                           float l_fStairShade, bool l_bInstancedWalls, bool l_bSmoothWalls) {
    const int l_iH = (int)l_vWalls.size();
    int l_iW = 0;
    for (const std::string& l_strRow : l_vWalls) l_iW = std::max(l_iW, (int)l_strRow.size());
    auto l_fnWall = [&](int l_iX, int l_iZ) {
        return l_iZ >= 0 && l_iZ < l_iH && l_iX >= 0 && l_iX < (int)l_vWalls[(size_t)l_iZ].size() && l_vWalls[(size_t)l_iZ][(size_t)l_iX] == '#';
    };
    sPart l_oGround, l_oSide, l_oTop, l_oStair;
    // the stairs' risers and pit walls: with the walls' faces when merged; their own merged part when the walls are
    // instances (else every instance would carry them)
    sPart l_oStairSide;
    sPart* const l_pStairSide = l_bInstancedWalls ? &l_oStairSide : &l_oSide;
    const float l_fW = (float)l_iW, l_fD = (float)l_iH, l_fR = std::max(0.1f, l_fGroundRepeat), l_fWh = l_fWallHeight;
    auto l_fnCell = [&](int l_iX, int l_iZ) {
        return l_iZ >= 0 && l_iZ < l_iH && l_iX >= 0 && l_iX < (int)l_vWalls[(size_t)l_iZ].size() ? l_vWalls[(size_t)l_iZ][(size_t)l_iX] : '#';
    };
    // the ground: a square a cell, but not under the walls nor where stairs go down (their pit)
    (void)l_fW; (void)l_fD;
    for (int l_iZ = 0; l_iZ < l_iH; l_iZ++)
        for (int l_iX = 0; l_iX < l_iW; l_iX++) {
            const char l_cC = l_fnCell(l_iX, l_iZ);
            if (l_cC == 'D') continue;
            if (l_cC == '#') {   // a smooth wall leaves part of the wall tiles beside it bare
                bool l_bBeside = false;
                for (int l_iK = 0; l_bSmoothWalls && l_iK < 9; l_iK++) l_bBeside = l_bBeside || l_fnCell(l_iX + l_iK % 3 - 1, l_iZ + l_iK / 3 - 1) != '#';
                if (!l_bBeside) continue;
            }
            const float l_fX = (float)l_iX, l_fZ = (float)l_iZ;
            glm::vec3 l_arrP[4] = {{l_fX, 0, l_fZ}, {l_fX + 1, 0, l_fZ}, {l_fX + 1, 0, l_fZ + 1}, {l_fX, 0, l_fZ + 1}};
            glm::vec2 l_arrUv[4] = {{l_fX / l_fR, l_fZ / l_fR}, {(l_fX + 1) / l_fR, l_fZ / l_fR}, {(l_fX + 1) / l_fR, (l_fZ + 1) / l_fR}, {l_fX / l_fR, (l_fZ + 1) / l_fR}};
            l_oGround.f_Quad(l_arrP, {0, 1, 0}, {1, 0, 0}, l_arrUv);
        }
    // the stairs ('U' up, 'D' down): four steps, walked onto from an open side (south first: it faces the camera); up
    // climbs to the walls' top, down goes into a pit as deep. Treads in the look's ground, risers and the pit in its wall.
    const int l_iSteps = 4;
    auto l_fnStairs = [&](int l_iX, int l_iZ, bool l_bUp) {
        static const int l_arrDir[4][2] = {{0, 1}, {-1, 0}, {1, 0}, {0, -1}};   // south, west, east, north
        int l_iDx = 0, l_iDz = 1;
        for (const auto& l_arrD : l_arrDir) {
            const char l_cN = l_fnCell(l_iX + l_arrD[0], l_iZ + l_arrD[1]);
            if (l_cN != '#' && l_cN != 'U' && l_cN != 'D') { l_iDx = l_arrD[0]; l_iDz = l_arrD[1]; break; }
        }
        const glm::vec3 l_v3In((float)l_iDx, 0.0f, (float)l_iDz);        // toward the side it is walked onto from
        const glm::vec3 l_v3Side(-l_v3In.z, 0.0f, l_v3In.x);              // across the steps
        const glm::vec3 l_v3Mid((float)l_iX + 0.5f, 0.0f, (float)l_iZ + 0.5f);
        // a point of the cell: u from its open edge (0) to its far edge (1), v across (-0.5..0.5), y up
        auto l_fnP = [&](float l_fU, float l_fV, float l_fY) { return l_v3Mid + l_v3In * (0.5f - l_fU) + l_v3Side * l_fV + glm::vec3(0.0f, l_fY, 0.0f); };
        const float l_fStepD = 1.0f / (float)l_iSteps, l_fStepH = l_fWh / (float)l_iSteps;
        for (int l_iK = 0; l_iK < l_iSteps; l_iK++) {
            const float l_fU0 = l_iK * l_fStepD, l_fU1 = l_fU0 + l_fStepD;
            const float l_fTop = l_bUp ? (l_iK + 1) * l_fStepH : -(l_iK + 1) * l_fStepH;   // this step's tread
            const float l_fPrev = l_bUp ? l_iK * l_fStepH : -l_iK * l_fStepH;              // the one before it
            {   // the tread
                glm::vec3 l_arrP[4] = {l_fnP(l_fU0, -0.5f, l_fTop), l_fnP(l_fU0, 0.5f, l_fTop), l_fnP(l_fU1, 0.5f, l_fTop), l_fnP(l_fU1, -0.5f, l_fTop)};
                glm::vec2 l_arrUv[4];   // the floor's own boards / slabs, darkened (stairShade): they stand out from the ground
                for (int l_iC = 0; l_iC < 4; l_iC++) l_arrUv[l_iC] = glm::vec2(l_arrP[l_iC].x, l_arrP[l_iC].z) / l_fR;
                l_oStair.f_Quad(l_arrP, {0, 1, 0}, l_v3Side, l_arrUv);
            }
            {   // the riser at its front edge: from the step before up to it (up), or down to it (down)
                glm::vec3 l_arrP[4] = {l_fnP(l_fU0, -0.5f, l_fPrev), l_fnP(l_fU0, 0.5f, l_fPrev), l_fnP(l_fU0, 0.5f, l_fTop), l_fnP(l_fU0, -0.5f, l_fTop)};
                glm::vec2 l_arrUv[4] = {{-0.5f, -l_fPrev}, {0.5f, -l_fPrev}, {0.5f, -l_fTop}, {-0.5f, -l_fTop}};
                l_pStairSide->f_Quad(l_arrP, l_bUp ? l_v3In : -l_v3In, l_v3Side, l_arrUv);
            }
            if (l_bUp)   // its two sides, where the cell beside is open (a wall beside hides them)
                for (int l_iS = -1; l_iS <= 1; l_iS += 2) {
                    const glm::vec3 l_v3Out = l_v3Side * (float)l_iS;
                    const glm::vec3 l_v3N = l_v3Mid + l_v3Out;
                    if (l_fnCell((int)std::floor(l_v3N.x), (int)std::floor(l_v3N.z)) == '#') continue;
                    const float l_fV = 0.5f * (float)l_iS;
                    glm::vec3 l_arrP[4] = {l_fnP(l_fU0, l_fV, 0.0f), l_fnP(l_fU1, l_fV, 0.0f), l_fnP(l_fU1, l_fV, l_fTop), l_fnP(l_fU0, l_fV, l_fTop)};
                    glm::vec2 l_arrUv[4] = {{l_fU0, 0.0f}, {l_fU1, 0.0f}, {l_fU1, -l_fTop}, {l_fU0, -l_fTop}};
                    l_pStairSide->f_Quad(l_arrP, l_v3Out, -l_v3In, l_arrUv);
                }
        }
        if (l_bUp) {   // its back, where the cell behind is open
            const glm::vec3 l_v3B = l_v3Mid - l_v3In;
            if (l_fnCell((int)std::floor(l_v3B.x), (int)std::floor(l_v3B.z)) != '#') {
                glm::vec3 l_arrP[4] = {l_fnP(1.0f, -0.5f, 0.0f), l_fnP(1.0f, 0.5f, 0.0f), l_fnP(1.0f, 0.5f, l_fWh), l_fnP(1.0f, -0.5f, l_fWh)};
                glm::vec2 l_arrUv[4] = {{-0.5f, 0.0f}, {0.5f, 0.0f}, {0.5f, -l_fWh}, {-0.5f, -l_fWh}};
                l_pStairSide->f_Quad(l_arrP, -l_v3In, l_v3Side, l_arrUv);
            }
        } else {   // the pit's three walls (the sides and the back), from the ground down to its bottom
            const float l_fBottom = -l_fWh;
            for (int l_iS = -1; l_iS <= 1; l_iS += 2) {
                const float l_fV = 0.5f * (float)l_iS;
                glm::vec3 l_arrP[4] = {l_fnP(0.0f, l_fV, 0.0f), l_fnP(1.0f, l_fV, 0.0f), l_fnP(1.0f, l_fV, l_fBottom), l_fnP(0.0f, l_fV, l_fBottom)};
                glm::vec2 l_arrUv[4] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, -l_fBottom}, {0.0f, -l_fBottom}};
                l_pStairSide->f_Quad(l_arrP, -l_v3Side * (float)l_iS, l_v3In, l_arrUv);
            }
            glm::vec3 l_arrP[4] = {l_fnP(1.0f, -0.5f, 0.0f), l_fnP(1.0f, 0.5f, 0.0f), l_fnP(1.0f, 0.5f, l_fBottom), l_fnP(1.0f, -0.5f, l_fBottom)};
            glm::vec2 l_arrUv[4] = {{-0.5f, 0.0f}, {0.5f, 0.0f}, {0.5f, -l_fBottom}, {-0.5f, -l_fBottom}};
            l_pStairSide->f_Quad(l_arrP, l_v3In, l_v3Side, l_arrUv);
        }
    };
    for (int l_iZ = 0; l_iZ < l_iH; l_iZ++)
        for (int l_iX = 0; l_iX < l_iW; l_iX++) {
            const char l_cC = l_fnCell(l_iX, l_iZ);
            if (l_cC == 'U' || l_cC == 'D') l_fnStairs(l_iX, l_iZ, l_cC == 'U');
        }
    if (l_bInstancedWalls) {   // one face (south: facing +z, x 0..1) and one top, a metre each: the instances place them
        glm::vec3 l_arrF[4] = {{0, 0, 0}, {1, 0, 0}, {1, l_fWh, 0}, {0, l_fWh, 0}};
        glm::vec2 l_arrFuv[4] = {{0, l_fWh}, {1, l_fWh}, {1, 0}, {0, 0}};
        l_oSide.f_Quad(l_arrF, {0, 0, 1}, {1, 0, 0}, l_arrFuv);
        glm::vec3 l_arrT[4] = {{0, l_fWh, 0}, {1, l_fWh, 0}, {1, l_fWh, 1}, {0, l_fWh, 1}};
        glm::vec2 l_arrTuv[4] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
        l_oTop.f_Quad(l_arrT, {0, 1, 0}, {1, 0, 0}, l_arrTuv);
    }
    if (l_bSmoothWalls) f_AddSmoothWalls(l_vWalls, l_fWh, l_oSide, l_oTop);
    for (int l_iZ = 0; l_iZ < l_iH && !l_bInstancedWalls && !l_bSmoothWalls; l_iZ++)
        for (int l_iX = 0; l_iX < l_iW; l_iX++) {
            if (!l_fnWall(l_iX, l_iZ)) continue;
            const float l_fX = (float)l_iX, l_fZ = (float)l_iZ;
            {
                glm::vec3 l_arrP[4] = {{l_fX, l_fWh, l_fZ}, {l_fX + 1, l_fWh, l_fZ}, {l_fX + 1, l_fWh, l_fZ + 1}, {l_fX, l_fWh, l_fZ + 1}};
                glm::vec2 l_arrUv[4] = {{l_fX, l_fZ}, {l_fX + 1, l_fZ}, {l_fX + 1, l_fZ + 1}, {l_fX, l_fZ + 1}};
                l_oTop.f_Quad(l_arrP, {0, 1, 0}, {1, 0, 0}, l_arrUv);
            }
            if (!l_fnWall(l_iX, l_iZ - 1)) {   // north, facing -z
                glm::vec3 l_arrP[4] = {{l_fX + 1, 0, l_fZ}, {l_fX, 0, l_fZ}, {l_fX, l_fWh, l_fZ}, {l_fX + 1, l_fWh, l_fZ}};
                glm::vec2 l_arrUv[4] = {{-(l_fX + 1), l_fWh}, {-l_fX, l_fWh}, {-l_fX, 0}, {-(l_fX + 1), 0}};
                l_oSide.f_Quad(l_arrP, {0, 0, -1}, {-1, 0, 0}, l_arrUv);
            }
            if (!l_fnWall(l_iX, l_iZ + 1)) {   // south, facing +z (toward the camera)
                glm::vec3 l_arrP[4] = {{l_fX, 0, l_fZ + 1}, {l_fX + 1, 0, l_fZ + 1}, {l_fX + 1, l_fWh, l_fZ + 1}, {l_fX, l_fWh, l_fZ + 1}};
                glm::vec2 l_arrUv[4] = {{l_fX, l_fWh}, {l_fX + 1, l_fWh}, {l_fX + 1, 0}, {l_fX, 0}};
                l_oSide.f_Quad(l_arrP, {0, 0, 1}, {1, 0, 0}, l_arrUv);
            }
            if (!l_fnWall(l_iX - 1, l_iZ)) {   // west, facing -x
                glm::vec3 l_arrP[4] = {{l_fX, 0, l_fZ}, {l_fX, 0, l_fZ + 1}, {l_fX, l_fWh, l_fZ + 1}, {l_fX, l_fWh, l_fZ}};
                glm::vec2 l_arrUv[4] = {{l_fZ, l_fWh}, {l_fZ + 1, l_fWh}, {l_fZ + 1, 0}, {l_fZ, 0}};
                l_oSide.f_Quad(l_arrP, {-1, 0, 0}, {0, 0, 1}, l_arrUv);
            }
            if (!l_fnWall(l_iX + 1, l_iZ)) {   // east, facing +x
                glm::vec3 l_arrP[4] = {{l_fX + 1, 0, l_fZ + 1}, {l_fX + 1, 0, l_fZ}, {l_fX + 1, l_fWh, l_fZ}, {l_fX + 1, l_fWh, l_fZ + 1}};
                glm::vec2 l_arrUv[4] = {{-(l_fZ + 1), l_fWh}, {-l_fZ, l_fWh}, {-l_fZ, 0}, {-(l_fZ + 1), 0}};
                l_oSide.f_Quad(l_arrP, {1, 0, 0}, {0, 0, -1}, l_arrUv);
            }
        }

    // ---- the glTF: one buffer, a primitive per part, the look's textures by file ----
    std::string l_strBin;
    // merged: one mesh (node "floor"); instanced: the walls' face and top each their own mesh and node (their instances)
    nlohmann::json l_arrPrims[3] = {nlohmann::json::array(), nlohmann::json::array(), nlohmann::json::array()};
    nlohmann::json l_jViews = nlohmann::json::array(), l_jAcc = nlohmann::json::array(),
                   l_jMats = nlohmann::json::array(), l_jImages = nlohmann::json::array(), l_jTex = nlohmann::json::array();
    auto l_fnAdd = [&](const void* l_pData, size_t l_nBytes, int l_iTarget, size_t l_nCount, const char* l_pszType, int l_iComp) {
        while (l_strBin.size() % 4) l_strBin.push_back('\0');
        l_jViews.push_back({{toms::field::g_pszBuffer, 0}, {toms::field::g_pszByteOffset, l_strBin.size()}, {toms::field::g_pszByteLength, l_nBytes}, {toms::field::g_pszTarget, l_iTarget}});
        l_strBin.append((const char*)l_pData, l_nBytes);
        l_jAcc.push_back({{toms::field::g_pszBufferView, l_jViews.size() - 1}, {toms::field::g_pszComponentType, l_iComp}, {toms::field::g_pszCount, l_nCount}, {toms::field::g_pszType, l_pszType}});
        return (int)l_jAcc.size() - 1;
    };
    // (name, its texture, its part, its colour's shade): the stairs' treads are the ground's boards, darkened
    struct sPartOut { const char* m_pszName; const char* m_pszTex; const sPart* m_pPart; float m_fShade; int m_iMesh; };
    const int l_iWallMesh = l_bInstancedWalls ? 1 : 0, l_iTopMesh = l_bInstancedWalls ? 2 : 0;
    const sPartOut l_arrParts[5] = {{toms::field::g_pszGround, "ground", &l_oGround, 1.0f, 0}, {toms::field::g_pszWall, "wall", &l_oSide, 1.0f, l_iWallMesh},
                                   {toms::field::g_pszTop, "top", &l_oTop, l_bSmoothWalls ? g_fSmoothTopShade : 1.0f, l_iTopMesh},
                                   {toms::field::g_pszStair, "ground", &l_oStair, std::clamp(l_fStairShade, 0.05f, 1.0f), 0},
                                   {toms::field::g_pszWall, "wall", &l_oStairSide, 1.0f, 0}};   // (instanced only: else empty)
    for (const sPartOut& l_oPart : l_arrParts) {
        const char* const l_pszName = l_oPart.m_pszName;
        const sPart* const l_pPart = l_oPart.m_pPart;
        if (l_pPart->m_vIdx.empty()) continue;
        glm::vec3 l_v3Min(1e30f), l_v3Max(-1e30f);
        for (const glm::vec3& l_v3P : l_pPart->m_vPos) { l_v3Min = glm::min(l_v3Min, l_v3P); l_v3Max = glm::max(l_v3Max, l_v3P); }
        const size_t l_nN = l_pPart->m_vPos.size();
        const int l_iPos = l_fnAdd(l_pPart->m_vPos.data(), l_nN * sizeof(glm::vec3), 34962, l_nN, "VEC3", 5126);
        l_jAcc[(size_t)l_iPos][toms::field::g_pszMin] = {l_v3Min.x, l_v3Min.y, l_v3Min.z};
        l_jAcc[(size_t)l_iPos][toms::field::g_pszMax] = {l_v3Max.x, l_v3Max.y, l_v3Max.z};
        const int l_iNor = l_fnAdd(l_pPart->m_vNor.data(), l_nN * sizeof(glm::vec3), 34962, l_nN, "VEC3", 5126);
        const int l_iTan = l_fnAdd(l_pPart->m_vTan.data(), l_nN * sizeof(glm::vec4), 34962, l_nN, "VEC4", 5126);
        const int l_iUv = l_fnAdd(l_pPart->m_vUv.data(), l_nN * sizeof(glm::vec2), 34962, l_nN, "VEC2", 5126);
        const int l_iIdx = l_fnAdd(l_pPart->m_vIdx.data(), l_pPart->m_vIdx.size() * 4, 34963, l_pPart->m_vIdx.size(), "SCALAR", 5125);
        const size_t l_nImg = l_jImages.size();
        l_jImages.push_back({{toms::field::g_pszUri, "looks/" + l_strLook + "/" + l_oPart.m_pszTex + "_c.jpg"}});
        l_jImages.push_back({{toms::field::g_pszUri, "looks/" + l_strLook + "/" + l_oPart.m_pszTex + "_n.jpg"}});
        l_jTex.push_back({{toms::field::g_pszSource, l_nImg}, {toms::field::g_pszSampler, 0}});
        l_jTex.push_back({{toms::field::g_pszSource, l_nImg + 1}, {toms::field::g_pszSampler, 0}});
        const float l_fS = l_oPart.m_fShade;
        l_jMats.push_back({{toms::field::g_pszName, l_strLook + "_" + l_pszName},
                           {toms::field::g_pszPbrMetallicRoughness, {{toms::field::g_pszBaseColorTexture, {{toms::field::g_pszIndex, l_nImg}}}, {toms::field::g_pszBaseColorFactor, {l_fS, l_fS, l_fS, 1.0f}}, {toms::field::g_pszMetallicFactor, 0.0},
                                                     {toms::field::g_pszRoughnessFactor, std::strcmp(l_pszName, "top") == 0 ? 0.95 : 0.85}}},
                           {toms::field::g_pszNormalTexture, {{toms::field::g_pszIndex, l_nImg + 1}}}});
        l_arrPrims[l_oPart.m_iMesh].push_back({{toms::field::g_pszAttributes, {{toms::field::g_pszPOSITION, l_iPos}, {toms::field::g_pszNORMAL, l_iNor}, {toms::field::g_pszTANGENT, l_iTan}, {toms::field::g_pszTEXCOORD0, l_iUv}}},
                            {toms::field::g_pszIndices, l_iIdx}, {toms::field::g_pszMaterial, l_jMats.size() - 1}});
    }
    while (l_strBin.size() % 4) l_strBin.push_back('\0');
    nlohmann::json l_jNodes = nlohmann::json::array(), l_jMeshes = nlohmann::json::array(), l_jRoots = nlohmann::json::array();
    const char* const l_arrNames[3] = {"floor", g_pszWallNode, g_pszTopNode};
    for (int l_iM = 0; l_iM < 3; l_iM++) {
        if (l_arrPrims[l_iM].empty()) continue;
        l_jMeshes.push_back({{toms::field::g_pszName, l_arrNames[l_iM]}, {toms::field::g_pszPrimitives, l_arrPrims[l_iM]}});
        l_jNodes.push_back({{toms::field::g_pszMesh, l_jMeshes.size() - 1}, {toms::field::g_pszName, l_arrNames[l_iM]}});
        l_jRoots.push_back(l_jNodes.size() - 1);
    }
    const nlohmann::json l_jG = {
        {toms::field::g_pszAsset, {{toms::field::g_pszVersion, "2.0"}, {toms::field::g_pszGenerator, "TOMS floor_mesh.cpp"}}},
        {toms::field::g_pszScene, 0}, {toms::field::g_pszScenes, {{{toms::field::g_pszNodes, l_jRoots}}}}, {toms::field::g_pszNodes, l_jNodes},
        {toms::field::g_pszMeshes, l_jMeshes},
        {toms::field::g_pszBuffers, {{{toms::field::g_pszByteLength, l_strBin.size()}}}},
        {toms::field::g_pszBufferViews, l_jViews}, {toms::field::g_pszAccessors, l_jAcc}, {toms::field::g_pszMaterials, l_jMats},
        {toms::field::g_pszSamplers, {{{toms::field::g_pszMagFilter, 9729}, {toms::field::g_pszMinFilter, 9987}, {toms::field::g_pszWrapS, 10497}, {toms::field::g_pszWrapT, 10497}}}},
        {toms::field::g_pszImages, l_jImages}, {toms::field::g_pszTextures, l_jTex}};
    std::string l_strJson = l_jG.dump();
    while (l_strJson.size() % 4) l_strJson.push_back(' ');
    // .glb: the header, the JSON chunk, the BIN chunk (little-endian)
    std::string l_strOut;
    auto l_fnU32 = [&](uint32_t l_uV) { l_strOut.append((const char*)&l_uV, 4); };
    l_fnU32(0x46546C67u);   // "glTF"
    l_fnU32(2u);
    l_fnU32((uint32_t)(12 + 8 + l_strJson.size() + 8 + l_strBin.size()));
    l_fnU32((uint32_t)l_strJson.size());
    l_fnU32(0x4E4F534Au);   // "JSON"
    l_strOut += l_strJson;
    l_fnU32((uint32_t)l_strBin.size());
    l_fnU32(0x004E4942u);   // "BIN"
    l_strOut += l_strBin;
    return l_strOut;
}

}  // namespace toms::next
