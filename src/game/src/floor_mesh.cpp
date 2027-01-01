// floor_mesh.cpp -- see floor_mesh.h.
#include "field_keys.h"    // toms::field: every data field by its constant
#include "floor_mesh.h"
#include "floor_glb.h"
#include "floor_relief.h"
#include "wall_outline.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cstdint>
#include <algorithm>
#include <cmath>

namespace toms::next {
namespace {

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
                           float l_fStairShade, bool l_bInstancedWalls, bool l_bSmoothWalls, const sFloorRelief& l_oRelief) {
    const int l_iH = (int)l_vWalls.size();
    int l_iW = 0;
    for (const std::string& l_strRow : l_vWalls) l_iW = std::max(l_iW, (int)l_strRow.size());
    auto l_fnWall = [&](int l_iX, int l_iZ) {
        return l_iZ >= 0 && l_iZ < l_iH && l_iX >= 0 && l_iX < (int)l_vWalls[(size_t)l_iZ].size() && l_vWalls[(size_t)l_iZ][(size_t)l_iX] == '#';
    };
    const bool l_bShore = l_bSmoothWalls && l_oRelief.m_bOn && l_oRelief.m_fShoreDrop > 0.0f;   // no walls: the sea instead (floor_shore.h)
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
    sPart l_oLiquid, l_oTallTop;   // an uneven floor's pools and its taller walls' tops (floor_relief.h)
    if (l_oRelief.m_bOn) f_AddRelief(l_vWalls, l_oRelief, l_fWh, l_fR, l_bSmoothWalls, {l_oGround, *l_pStairSide, l_oTallTop, l_oLiquid});
    for (int l_iZ = 0; l_iZ < l_iH && !l_oRelief.m_bOn; l_iZ++)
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
                    if (l_fnCell((int)std::floor(l_v3N.x), (int)std::floor(l_v3N.z)) == '#' && !l_bShore) continue;
                    const float l_fV = 0.5f * (float)l_iS;
                    glm::vec3 l_arrP[4] = {l_fnP(l_fU0, l_fV, 0.0f), l_fnP(l_fU1, l_fV, 0.0f), l_fnP(l_fU1, l_fV, l_fTop), l_fnP(l_fU0, l_fV, l_fTop)};
                    glm::vec2 l_arrUv[4] = {{l_fU0, 0.0f}, {l_fU1, 0.0f}, {l_fU1, -l_fTop}, {l_fU0, -l_fTop}};
                    l_pStairSide->f_Quad(l_arrP, l_v3Out, -l_v3In, l_arrUv);
                }
        }
        if (l_bUp) {   // its back, where the cell behind is open
            const glm::vec3 l_v3B = l_v3Mid - l_v3In;
            if (l_bShore || l_fnCell((int)std::floor(l_v3B.x), (int)std::floor(l_v3B.z)) != '#') {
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
    if (l_bSmoothWalls && !l_bShore) f_AddSmoothWalls(l_vWalls, l_fWh, l_oSide, l_oTop);
    const sBoardLook& l_oBoards = l_oRelief.m_oBoards;
    const bool l_bBoards = l_oRelief.m_bOn && l_oBoards.m_bOn && !l_bSmoothWalls;   // (its walls are made already)
    for (int l_iZ = 0; l_iZ < l_iH && !l_bInstancedWalls && !l_bSmoothWalls && !l_bBoards; l_iZ++)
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

    if (l_oRelief.m_oSideRock.f_On())   // (its picture covers 2 m)
        for (sPart* l_pP : {&l_oSide, &l_oTop, &l_oStairSide, &l_oTallTop}) for (glm::vec2& l_v2Uv : l_pP->m_vUv) l_v2Uv *= 0.5f;
    // merged: one mesh (node "floor"); instanced: the walls' face and top each their own mesh and node (their instances)
    const int l_iWallMesh = l_bInstancedWalls ? 1 : 0, l_iTopMesh = l_bInstancedWalls ? 2 : 0;
    const std::string l_strDir = "looks/" + l_strLook + "/";
    auto l_fnPart = [&](const sPart& l_oPart, const char* l_pszName, const char* l_pszTex, const glm::vec3& l_v3Color, float l_fRough, int l_iMesh) {
        if (l_bBoards) return sPartOut{&l_oPart, l_strLook + "_" + l_pszName, l_oBoards.m_strColorFile, l_oBoards.m_strNormalFile, l_v3Color, glm::vec3(0.0f), 1.0f, l_iMesh, l_oBoards.m_strRoughFile};
        const sRockLook& l_oRock = l_pszTex[0] == 'g' ? l_oRelief.m_oRock : l_oRelief.m_oSideRock;   // ("ground", else its sides)
        if (l_oRock.f_On()) return sPartOut{&l_oPart, l_strLook + "_" + l_pszName, l_oRock.m_strColorFile, l_oRock.m_strNormalFile, l_v3Color, glm::vec3(0.0f), 1.0f, l_iMesh, l_oRock.m_strRoughFile};
        return sPartOut{&l_oPart, l_strLook + "_" + l_pszName, l_strDir + l_pszTex + "_c.jpg", l_strDir + l_pszTex + "_n.jpg", l_v3Color, glm::vec3(0.0f), l_fRough, l_iMesh};
    };
    const glm::vec3 l_v3Ground = l_oRelief.m_v3Ground, l_v3Wall = l_oRelief.m_v3Wall;   // (white: a floor without relief)
    const float l_fTopShade = l_bSmoothWalls ? g_fSmoothTopShade : 1.0f;
    const sLiquid& l_oL = l_oRelief.m_oLiquid;
    return f_WriteGlb({l_fnPart(l_oGround, "ground", "ground", l_v3Ground, 0.85f, 0), l_fnPart(l_oSide, "wall", "wall", l_v3Wall, 0.85f, l_iWallMesh),
                       l_fnPart(l_oTop, "top", "top", l_v3Wall * l_fTopShade, 0.95f, l_iTopMesh),
                       l_fnPart(l_oStair, "stair", "ground", l_v3Ground * std::clamp(l_fStairShade, 0.05f, 1.0f), 0.85f, 0),   // the ground's boards, darkened
                       l_fnPart(l_oStairSide, "wall", "wall", l_v3Wall, 0.85f, 0),   // (instanced only: else empty)
                       l_fnPart(l_oTallTop, "top", "top", l_v3Wall, 0.95f, 0),
                       {&l_oLiquid, g_pszLiquidMaterial, l_oL.m_strColorFile, l_oL.m_strNormalFile, glm::vec3(1.0f), l_oL.m_v3Glow, l_oL.m_fRoughness, 0, l_oL.m_strRoughFile}},
                      {toms::field::g_pszFloor, g_pszWallNode, g_pszTopNode});
}

}  // namespace toms::next
