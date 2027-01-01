// floor_shore.cpp -- see floor_shore.h.
#include "floor_shore.h"

#include "floor_relief.h"
#include "wall_outline.h"

#include <algorithm>
#include <cmath>

namespace toms::next {
namespace {

constexpr float g_fUnder = 0.3f;        // the cliff goes on so far under the sea
constexpr float g_fFootShade = 0.45f;   // and is so much darker there
constexpr float g_fShoreLight = 0.8f;   // metres from the edge where the sea has its own colour

char f_At(const std::vector<std::string>& l_vRows, int l_iX, int l_iZ, char l_cElse) {
    return l_iZ >= 0 && l_iZ < (int)l_vRows.size() && l_iX >= 0 && l_iX < (int)l_vRows[(size_t)l_iZ].size() ? l_vRows[(size_t)l_iZ][(size_t)l_iX] : l_cElse;
}
bool f_Stair(char l_cC) { return l_cC == 'U' || l_cC == 'D'; }

// The part of a flat shape on one side of a line across an axis (0: x, 1: z)
std::vector<glm::vec2> f_Cut(const std::vector<glm::vec2>& l_vP, int l_iAxis, float l_fAt, bool l_bBelow) {
    std::vector<glm::vec2> l_vOut;
    for (size_t l_nI = 0; l_nI < l_vP.size(); l_nI++) {
        const glm::vec2 &l_v2A = l_vP[l_nI], &l_v2B = l_vP[(l_nI + 1) % l_vP.size()];
        const float l_fA = (l_v2A[l_iAxis] - l_fAt) * (l_bBelow ? -1.0f : 1.0f), l_fB = (l_v2B[l_iAxis] - l_fAt) * (l_bBelow ? -1.0f : 1.0f);
        if (l_fA >= 0.0f) l_vOut.push_back(l_v2A);
        if ((l_fA > 0.0f && l_fB < 0.0f) || (l_fA < 0.0f && l_fB > 0.0f)) l_vOut.push_back(glm::mix(l_v2A, l_v2B, l_fA / (l_fA - l_fB)));
    }
    return l_vOut;
}

// A cliff from a to b: from the ground down into the sea, darker toward its foot
void f_Cliff(sPart& l_oSide, const glm::vec2& l_v2A, const glm::vec2& l_v2B, const glm::vec2& l_v2Na, const glm::vec2& l_v2Nb, float l_fFrom, float l_fTo, float l_fDown) {
    const glm::vec3 l_v3Along = glm::normalize(glm::vec3(l_v2B.x - l_v2A.x, 0.0f, l_v2B.y - l_v2A.y)), l_v3Na(l_v2Na.x, 0.0f, l_v2Na.y), l_v3Nb(l_v2Nb.x, 0.0f, l_v2Nb.y);
    const glm::vec3 l_v3Foot(g_fFootShade);
    const uint32_t l_uA0 = l_oSide.f_Point({l_v2A.x, -l_fDown, l_v2A.y}, l_v3Na, l_v3Along, {l_fFrom, l_fDown}, l_v3Foot);
    const uint32_t l_uB0 = l_oSide.f_Point({l_v2B.x, -l_fDown, l_v2B.y}, l_v3Nb, l_v3Along, {l_fTo, l_fDown}, l_v3Foot);
    const uint32_t l_uB1 = l_oSide.f_Point({l_v2B.x, 0.0f, l_v2B.y}, l_v3Nb, l_v3Along, {l_fTo, 0.0f});
    const uint32_t l_uA1 = l_oSide.f_Point({l_v2A.x, 0.0f, l_v2A.y}, l_v3Na, l_v3Along, {l_fFrom, 0.0f});
    l_oSide.f_Triangle(l_uA0, l_uB0, l_uB1, l_v3Na + l_v3Nb);
    l_oSide.f_Triangle(l_uA0, l_uB1, l_uA1, l_v3Na + l_v3Nb);
}

// A number 0..1 for a place, smooth between lumps of 1
float f_Lump(const glm::vec3& l_v3P) {
    const glm::vec3 l_v3I = glm::floor(l_v3P), l_v3F = l_v3P - l_v3I, l_v3S = l_v3F * l_v3F * (3.0f - 2.0f * l_v3F);
    const auto l_fnAt = [&](int l_iK) {
        const uint32_t l_uH = (uint32_t)((int)l_v3I.x + (l_iK & 1)) * 73856093u ^ (uint32_t)((int)l_v3I.y + (l_iK >> 1 & 1)) * 19349663u ^ (uint32_t)((int)l_v3I.z + (l_iK >> 2)) * 83492791u;
        const uint32_t l_uM = (l_uH ^ (l_uH >> 15)) * 2246822519u;
        return (float)((l_uM ^ (l_uM >> 13)) & 0xffffu) / 65535.0f;
    };
    float l_arrX[4];
    for (int l_iK = 0; l_iK < 4; l_iK++) l_arrX[l_iK] = glm::mix(l_fnAt(l_iK * 2), l_fnAt(l_iK * 2 + 1), l_v3S.x);
    return glm::mix(glm::mix(l_arrX[0], l_arrX[1], l_v3S.y), glm::mix(l_arrX[2], l_arrX[3], l_v3S.y), l_v3S.z);
}

// The same cliff as broken rock: it starts a little inside the edge, a little high, hangs out over the sea and goes down in lumps
void f_BrokenCliff(sPart& l_oSide, const glm::vec2& l_v2A, const glm::vec2& l_v2B, const glm::vec2& l_v2Na, const glm::vec2& l_v2Nb, float l_fFrom, float l_fTo, float l_fDown, float l_fOut) {
    static const float l_arrRow[][3] = {{-0.80f, -0.012f, 0.0f}, {0.0f, 0.022f, 0.35f}, {0.35f, 0.012f, 0.8f}, {0.75f, -0.05f, 1.0f}, {0.85f, -0.14f, 1.0f},   // out (x l_fOut; the first lies under the ground, so no gap shows), height, how rough
                                         {0.55f, -0.24f, 1.0f}, {0.75f, -0.36f, 1.0f}, {0.9f, -0.5f, 1.0f}, {1.0f, -1.0f, 0.6f}};
    constexpr int l_iRows = (int)(sizeof(l_arrRow) / sizeof(l_arrRow[0]));
    const int l_iParts = std::max(1, (int)std::ceil(glm::length(l_v2B - l_v2A) / 0.055f));
    const auto l_fnPoint = [&](float l_fT, float l_fR) {
        const int l_iR = std::min((int)l_fR, l_iRows - 2);
        const float l_fK = l_fR - (float)l_iR;
        const auto l_fnRow = [&](int l_iOf) { return glm::mix(l_arrRow[l_iR][l_iOf], l_arrRow[l_iR + 1][l_iOf], l_fK); };
        const glm::vec2 l_v2P = glm::mix(l_v2A, l_v2B, l_fT), l_v2N = glm::normalize(glm::mix(l_v2Na, l_v2Nb, l_fT) + glm::vec2(1e-6f));
        const float l_fY = l_fnRow(1) < 0.0f ? std::max(l_fnRow(1), -1.0f) * (l_fnRow(1) <= -0.5f ? l_fDown : 1.0f) : l_fnRow(1);
        const glm::vec3 l_v3At(l_v2P.x, l_fY, l_v2P.y);
        const float l_fBig = f_Lump(l_v3At * glm::vec3(3.1f, 5.0f, 3.1f) + 11.0f), l_fSmall = f_Lump(l_v3At * 9.0f + 5.0f), l_fFine = f_Lump(l_v3At * 23.0f);
        const float l_fBreak = std::floor(l_fBig * 4.0f) / 4.0f * 0.5f + l_fBig * 0.5f;   // (half of it in steps: ledges)
        const float l_fFar = l_fOut * (l_fnRow(0) * (0.25f + 1.25f * l_fBreak) + l_fnRow(2) * ((l_fSmall - 0.5f) * 0.55f + (l_fFine - 0.5f) * 0.22f));
        return glm::vec3(l_v2P.x + l_v2N.x * l_fFar, l_fY + l_fnRow(2) * ((l_fSmall - 0.5f) * 0.05f + (l_fFine - 0.5f) * 0.025f), l_v2P.y + l_v2N.y * l_fFar);
    };
    const glm::vec3 l_v3Out(l_v2Na.x + l_v2Nb.x, 0.6f, l_v2Na.y + l_v2Nb.y);
    const float l_fLong = (l_fTo - l_fFrom) / (float)l_iParts;
    std::vector<uint32_t> l_vU;
    for (int l_iR = 0; l_iR < l_iRows; l_iR++)
        for (int l_iP = 0; l_iP <= l_iParts; l_iP++) {
            const float l_fT = (float)l_iP / (float)l_iParts, l_fR = (float)l_iR, l_fE = 0.25f / (float)l_iParts;
            const glm::vec3 l_v3P = l_fnPoint(l_fT, l_fR), l_v3Du = l_fnPoint(l_fT + l_fE, l_fR) - l_fnPoint(l_fT - l_fE, l_fR);
            const glm::vec3 l_v3Dv = l_fnPoint(l_fT, std::min(l_fR + 0.3f, (float)l_iRows - 1.0f)) - l_fnPoint(l_fT, std::max(l_fR - 0.3f, 0.0f));
            glm::vec3 l_v3N = glm::normalize(glm::cross(l_v3Du, l_v3Dv) + glm::vec3(0.0f, 1e-7f, 0.0f));
            if (glm::dot(l_v3N, l_v3Out) < 0.0f) l_v3N = -l_v3N;
            const float l_fUnder = glm::smoothstep(0.1f, 0.5f, -l_v3P.y);
            l_vU.push_back(l_oSide.f_Point(l_v3P, l_v3N, glm::normalize(l_v3Du), {l_fFrom + l_fLong * (float)l_iP, l_fR * 0.17f}, glm::vec3(0.8f + 0.4f * f_Lump(l_v3P * 2.3f)) * (1.0f - 0.35f * l_fUnder)));
        }
    for (int l_iR = 0; l_iR + 1 < l_iRows; l_iR++)
        for (int l_iP = 0; l_iP < l_iParts; l_iP++) {
            const uint32_t l_uA = l_vU[(size_t)(l_iR * (l_iParts + 1) + l_iP)], l_uB = l_uA + 1, l_uC = l_uA + (uint32_t)l_iParts + 1, l_uD = l_uC + 1;
            l_oSide.f_Triangle(l_uA, l_uB, l_uD, l_v3Out);
            l_oSide.f_Triangle(l_uA, l_uD, l_uC, l_v3Out);
        }
}

float f_ToPiece(const glm::vec2& l_v2P, const glm::vec2& l_v2A, const glm::vec2& l_v2B) {   // how far a point is from a line's piece
    const glm::vec2 l_v2W = l_v2B - l_v2A;
    const float l_fT = std::clamp(glm::dot(l_v2P - l_v2A, l_v2W) / std::max(1e-8f, glm::dot(l_v2W, l_v2W)), 0.0f, 1.0f);
    return glm::length(l_v2P - l_v2A - l_v2W * l_fT);
}

}  // namespace

bool f_OnShore(const std::vector<std::string>& l_vRows, int l_iX, int l_iZ) {
    const char l_cC = f_At(l_vRows, l_iX, l_iZ, '#');
    if (f_Stair(l_cC)) return false;
    for (int l_iK = 0; l_iK < 9; l_iK++) if (f_At(l_vRows, l_iX + l_iK % 3 - 1, l_iZ + l_iK / 3 - 1, '#') == '#') return true;
    return false;
}

void f_AddShore(const std::vector<std::string>& l_vRows, const sFloorRelief& l_oR, float l_fGroundRepeat, sPart& l_oGround, sPart& l_oSide) {
    const sWallOutline l_oOut = f_WallOutline(l_vRows);
    const glm::vec3 l_v3Up(0.0f, 1.0f, 0.0f), l_v3East(1.0f, 0.0f, 0.0f);
    const float l_fDown = l_oR.m_fShoreDrop + g_fUnder;
    const auto l_fnCliff = [&](const glm::vec2& l_v2A, const glm::vec2& l_v2B, const glm::vec2& l_v2Na, const glm::vec2& l_v2Nb, float l_fFrom, float l_fTo) {
        if (l_oR.m_fJagged > 0.0f) f_BrokenCliff(l_oSide, l_v2A, l_v2B, l_v2Na, l_v2Nb, l_fFrom, l_fTo, l_fDown, l_oR.m_fJagged);
        else f_Cliff(l_oSide, l_v2A, l_v2B, l_v2Na, l_v2Nb, l_fFrom, l_fTo, l_fDown);
    };
    for (const std::array<glm::vec2, 3>& l_arrT : l_oOut.m_vGrounds) {   // (each lies in the four tiles round a corner: cut there, a tile's part has its tint)
        const glm::vec2 l_v2Min = glm::min(l_arrT[0], glm::min(l_arrT[1], l_arrT[2]));
        const glm::vec2 l_v2Line = glm::floor(l_v2Min - 0.5f + 1e-4f) + 1.0f;
        for (int l_iQ = 0; l_iQ < 4; l_iQ++) {
            const std::vector<glm::vec2> l_vP = f_Cut(f_Cut({l_arrT[0], l_arrT[1], l_arrT[2]}, 0, l_v2Line.x, (l_iQ & 1) == 0), 1, l_v2Line.y, (l_iQ & 2) == 0);
            if (l_vP.size() < 3) continue;
            const int l_iX = (int)l_v2Line.x - ((l_iQ & 1) == 0 ? 1 : 0), l_iZ = (int)l_v2Line.y - ((l_iQ & 2) == 0 ? 1 : 0);
            if (!f_OnShore(l_vRows, l_iX, l_iZ)) continue;   // (a whole tile: drawn as one)
            const int l_iTint = f_At(l_oR.m_vTints, l_iX, l_iZ, '0') - '1';
            const glm::vec3 l_v3C = l_iTint >= 0 && l_iTint < (int)l_oR.m_vPatches.size() ? l_oR.m_vPatches[(size_t)l_iTint] : glm::vec3(1.0f);
            std::vector<uint32_t> l_vU;
            for (const glm::vec2& l_v2P : l_vP) l_vU.push_back(l_oGround.f_Point({l_v2P.x, 0.0f, l_v2P.y}, l_v3Up, l_v3East, l_v2P / l_fGroundRepeat, l_v3C));
            for (size_t l_nI = 2; l_nI < l_vU.size(); l_nI++) l_oGround.f_Triangle(l_vU[0], l_vU[l_nI - 1], l_vU[l_nI], l_v3Up);
        }
    }
    for (const toms::sWallFace& l_oF : l_oOut.m_vFaces) {   // (it faces the ground: here the other way. None through the stairs' tiles: they are whole)
        const glm::vec2 l_v2M = (l_oF.m_v2A + l_oF.m_v2B) * 0.5f;
        if (!f_Stair(f_At(l_vRows, (int)std::floor(l_v2M.x), (int)std::floor(l_v2M.y), '#'))) l_fnCliff(l_oF.m_v2A, l_oF.m_v2B, -l_oF.m_v2NormalA, -l_oF.m_v2NormalB, l_oF.m_fFrom, l_oF.m_fTo);
    }
    static const int l_arrWay[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
    for (int l_iZ = 0; l_iZ < (int)l_vRows.size(); l_iZ++)
        for (int l_iX = 0; l_iX < (int)l_vRows[(size_t)l_iZ].size(); l_iX++) {
            if (!f_Stair(l_vRows[(size_t)l_iZ][(size_t)l_iX])) continue;
            for (const auto& l_arrW : l_arrWay) {   // a stair's tile: a block of its own, a cliff on each side
                const glm::vec2 l_v2N((float)l_arrW[0], (float)l_arrW[1]), l_v2C = glm::vec2((float)l_iX + 0.5f, (float)l_iZ + 0.5f) + l_v2N * 0.5f, l_v2T = glm::vec2(l_v2N.y, l_v2N.x) * 0.5f;
                l_fnCliff(l_v2C - l_v2T, l_v2C + l_v2T, l_v2N, l_v2N, 0.0f, 1.0f);
            }
        }
}

void f_AddInnerSea(const std::vector<std::string>& l_vRows, float l_fDrop, const sLiquid& l_oL, sPart& l_oSea) {
    const sWallOutline l_oOut = f_WallOutline(l_vRows);
    const int l_iH = (int)l_vRows.size();
    int l_iW = 0;
    for (const std::string& l_strR : l_vRows) l_iW = std::max(l_iW, (int)l_strR.size());
    std::vector<std::vector<const toms::sWallFace*>> l_vNear((size_t)(l_iW * l_iH));   // the edge's pieces that may light a tile
    for (const toms::sWallFace& l_oF : l_oOut.m_vFaces) {
        const int l_iX = (int)std::floor(l_oF.m_v2A.x), l_iZ = (int)std::floor(l_oF.m_v2A.y);
        for (int l_iK = 0; l_iK < 9; l_iK++) {
            const int l_iNx = l_iX + l_iK % 3 - 1, l_iNz = l_iZ + l_iK / 3 - 1;
            if (l_iNx >= 0 && l_iNz >= 0 && l_iNx < l_iW && l_iNz < l_iH) l_vNear[(size_t)(l_iNz * l_iW + l_iNx)].push_back(&l_oF);
        }
    }
    for (int l_iZ = 0; l_iZ < l_iH; l_iZ++)
        for (int l_iX = 0; l_iX < l_iW; l_iX++) {
            if (!f_OnShore(l_vRows, l_iX, l_iZ)) continue;   // (dry: whole ground, or a stair's block)
            const auto& l_vPieces = l_vNear[(size_t)(l_iZ * l_iW + l_iX)];
            const int l_iN = l_vPieces.empty() ? 1 : 5;
            std::vector<uint32_t> l_vU;
            for (int l_iB = 0; l_iB <= l_iN; l_iB++)
                for (int l_iA = 0; l_iA <= l_iN; l_iA++) {
                    const glm::vec2 l_v2P((float)l_iX + (float)l_iA / (float)l_iN, (float)l_iZ + (float)l_iB / (float)l_iN);
                    float l_fD = g_fShoreLight;
                    for (const toms::sWallFace* l_pF : l_vPieces) l_fD = std::min(l_fD, f_ToPiece(l_v2P, l_pF->m_v2A, l_pF->m_v2B));
                    const glm::vec3 l_v3C = glm::mix(l_oL.m_v3Shore, l_oL.m_v3Color, glm::smoothstep(0.0f, g_fShoreLight, l_fD));
                    l_vU.push_back(l_oSea.f_Point({l_v2P.x, -l_fDrop, l_v2P.y}, {0, 1, 0}, {1, 0, 0}, l_v2P / l_oL.m_fRepeat, l_v3C));
                }
            for (int l_iB = 0; l_iB < l_iN; l_iB++)
                for (int l_iA = 0; l_iA < l_iN; l_iA++) {
                    const size_t l_nAt = (size_t)(l_iB * (l_iN + 1) + l_iA), l_nBelow = l_nAt + (size_t)l_iN + 1;
                    l_oSea.f_Triangle(l_vU[l_nAt], l_vU[l_nAt + 1], l_vU[l_nBelow + 1], {0, 1, 0});
                    l_oSea.f_Triangle(l_vU[l_nAt], l_vU[l_nBelow + 1], l_vU[l_nBelow], {0, 1, 0});
                }
        }
}

}  // namespace toms::next
