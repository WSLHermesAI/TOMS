// floor_boards.cpp -- see floor_boards.h.
#include "floor_boards.h"

#include "floor_relief.h"

#include <glm/glm.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace toms::next {
namespace {

constexpr float g_fGap = 0.014f;        // metres between two boards
constexpr float g_fThick = 0.07f;       // a ground board; what is under the gaps is this deep
constexpr float g_fPiece = 0.3f;        // a board is bent, and its edges broken, in pieces this long

// Numbers that look random, the same each time for the same floor
class cDice {
public:
    explicit cDice(uint32_t l_uSeed) : m_uS(l_uSeed * 2654435761u + 77u) {}
    float f_Next() {   // 0..1
        m_uS ^= m_uS << 13; m_uS ^= m_uS >> 17; m_uS ^= m_uS << 5;
        return (float)(m_uS >> 8) / 16777216.0f;
    }
    float f_Between(float l_fA, float l_fB) { return l_fA + (l_fB - l_fA) * f_Next(); }
    int f_Below(int l_iN) { return std::min(l_iN - 1, (int)(f_Next() * (float)l_iN)); }

private:
    uint32_t m_uS;
};

// Where a board lies: from m_v3At along m_v3Along, its seen side facing m_v3Up, m_fWide across (its middle on the line), m_fThick deep
struct sBoard {
    glm::vec3 m_v3At{0.0f}, m_v3Along{1.0f, 0.0f, 0.0f}, m_v3Up{0.0f, 1.0f, 0.0f};
    float m_fLong = 1.0f, m_fWide = 0.18f, m_fThick = 0.07f, m_fEdge = 0.012f;   // m_fEdge: how far its edges are worn round
    float m_fRagged = 0.006f;   // how far its ends are from straight
    float m_fShade = 1.0f, m_fWarm = 0.0f, m_fDamp = 0.0f;   // m_fDamp: how likely it is an overgrown one, 0..1
    bool m_bEnds = true, m_bNails = false;
};

// Smooth numbers over the floor, 0..1, l_fSize metres from one to the next
float f_Patches(const glm::vec3& l_v3P, float l_fSize, uint32_t l_uSeed) {
    const glm::vec2 l_v2At = glm::vec2(l_v3P.x + l_v3P.y * 0.7f, l_v3P.z + l_v3P.y * 0.7f) / l_fSize, l_v2F = glm::floor(l_v2At), l_v2T = glm::smoothstep(glm::vec2(0.0f), glm::vec2(1.0f), l_v2At - l_v2F);
    const auto l_fnR = [&](int l_iX, int l_iZ) {
        uint32_t l_uH = (uint32_t)((int)l_v2F.x + l_iX) * 374761393u + (uint32_t)((int)l_v2F.y + l_iZ) * 668265263u + l_uSeed * 2246822519u;
        l_uH = (l_uH ^ (l_uH >> 13)) * 1274126177u;
        return (float)((l_uH ^ (l_uH >> 16)) & 0xffffu) / 65535.0f;
    };
    return glm::mix(glm::mix(l_fnR(0, 0), l_fnR(1, 0), l_v2T.x), glm::mix(l_fnR(0, 1), l_fnR(1, 1), l_v2T.x), l_v2T.y);
}

class cBoardMaker {
public:
    cBoardMaker(const sBoardLook& l_oLook, uint32_t l_uSeed) : m_oLook(l_oLook), m_oDice(l_uSeed), m_uSeed(l_uSeed) {}
    cDice& f_Dice() { return m_oDice; }

    // Its section, six points from one foot over the top to the other, pushed along its length; the two ends closed.
    void f_Add(sPart& l_oPart, const sBoard& l_oB) {
        const glm::vec3 l_v3Side = glm::cross(l_oB.m_v3Along, l_oB.m_v3Up);   // the way its picture goes down
        const float l_fH = l_oB.m_fWide * 0.5f, l_fE = std::min(l_oB.m_fEdge, l_fH * 0.5f), l_fS = 0.7071f;
        const std::array<glm::vec2, 6> l_arrAt = {{{-l_fH, -l_oB.m_fThick}, {-l_fH, -l_fE}, {-l_fH + l_fE, 0.0f}, {l_fH - l_fE, 0.0f}, {l_fH, -l_fE}, {l_fH, -l_oB.m_fThick}}};
        const std::array<glm::vec2, 6> l_arrN = {{{-1, 0}, {-0.9f, 0.43f}, {-0.3f, 0.95f}, {0.3f, 0.95f}, {0.9f, 0.43f}, {1, 0}}};
        const std::array<float, 6> l_arrLight = {0.12f, 0.95f, 1.1f, 1.1f, 0.95f, 0.12f};   // dark down in the gaps, its edges worn pale
        const bool l_bMossy = m_oLook.m_iMossy > 0 && m_oDice.f_Next() < l_oB.m_fDamp;
        const int l_iPlank = l_bMossy ? m_oLook.m_iPlanks - 1 - m_oDice.f_Below(m_oLook.m_iMossy) : m_oDice.f_Below(std::max(1, m_oLook.m_iPlanks - m_oLook.m_iMossy));
        const bool l_bFlip = m_oDice.f_Next() < 0.5f;   // (turned over: twice as many different boards)
        const float l_fVa = ((float)l_iPlank + 0.05f) / (float)m_oLook.m_iPlanks, l_fVb = ((float)l_iPlank + 0.95f) / (float)m_oLook.m_iPlanks;
        const float l_fV0 = l_bFlip ? l_fVb : l_fVa, l_fV1 = l_bFlip ? l_fVa : l_fVb;
        const float l_fU0 = m_oDice.f_Next(), l_fRound = l_oB.m_fWide + 2.0f * l_oB.m_fThick;
        const glm::vec3 l_v3Tone = glm::vec3(1.0f + l_oB.m_fWarm, 1.0f, 1.0f - l_oB.m_fWarm) * l_oB.m_fShade;
        const int l_iPieces = std::max(1, (int)std::lround(l_oB.m_fLong / g_fPiece));
        std::vector<float> l_vAt = {0.0f, l_fE};   // (its ends are worn too)
        for (int l_iK = 1; l_iK < l_iPieces; l_iK++) l_vAt.push_back(l_oB.m_fLong * (float)l_iK / (float)l_iPieces);
        l_vAt.push_back(l_oB.m_fLong - l_fE);
        l_vAt.push_back(l_oB.m_fLong);
        uint32_t l_uBefore = 0;
        for (size_t l_nK = 0; l_nK < l_vAt.size(); l_nK++) {
            const bool l_bEnd = l_nK == 0 || l_nK + 1 == l_vAt.size();
            const float l_fBend = l_bEnd ? 0.0f : m_oDice.f_Between(-0.0035f, 0.0035f), l_fIn = l_bEnd ? l_fE : 0.0f;
            const float l_fTilt = l_nK == 0 ? -0.5f : l_bEnd ? 0.5f : 0.0f;
            uint32_t l_uFirst = 0;
            // a piece broken out of one long edge here and there, and its ends not sawn straight
            const float l_arrChip[2] = {m_oDice.f_Next() < 0.13f ? m_oDice.f_Between(0.3f, 1.0f) : 0.0f, m_oDice.f_Next() < 0.13f ? m_oDice.f_Between(0.3f, 1.0f) : 0.0f};
            for (size_t l_nP = 0; l_nP < 6; l_nP++) {
                const float l_fChip = l_arrChip[l_nP < 3 ? 0 : 1], l_fIn2 = l_nP < 3 ? 1.0f : -1.0f;
                const float l_fUneven = (l_nP == 0 || l_nP == 5 ? 0.0f : m_oDice.f_Between(-0.004f, 0.004f)) + (l_nP == 1 || l_nP == 4 ? l_fIn2 * l_fChip * 0.006f : l_nP == 2 || l_nP == 3 ? l_fIn2 * l_fChip * l_fH * 0.28f : 0.0f);
                glm::vec2 l_v2P = l_arrAt[l_nP];
                if (l_nP == 1 || l_nP == 4) l_v2P.y -= l_fChip * std::min(0.022f, l_oB.m_fThick * 0.4f);
                const float l_fRagged = l_bEnd ? m_oDice.f_Between(0.0f, l_oB.m_fRagged) * (l_nK == 0 ? 1.0f : -1.0f) : 0.0f;
                const float l_fUp = l_v2P.y + l_fBend - (l_v2P.y > -l_oB.m_fThick ? l_fIn : 0.0f);
                const glm::vec3 l_v3P = l_oB.m_v3At + l_oB.m_v3Along * (l_vAt[l_nK] + l_fRagged) + l_v3Side * (l_v2P.x + l_fUneven) + l_oB.m_v3Up * l_fUp;
                const glm::vec3 l_v3N = glm::normalize(l_v3Side * l_arrN[l_nP].x + l_oB.m_v3Up * l_arrN[l_nP].y + l_oB.m_v3Along * l_fTilt);
                // round the section, so its sides show the picture too
                const float l_fRoundAt = l_nP == 0 ? 0.0f : l_nP == 5 ? l_fRound : l_oB.m_fThick + l_fH + l_v2P.x;
                const float l_fV = l_fV0 + (l_fV1 - l_fV0) * std::clamp(l_fRoundAt / l_fRound, 0.0f, 1.0f);
                const glm::vec3 l_v3T = glm::normalize(l_oB.m_v3Along - l_v3N * glm::dot(l_oB.m_v3Along, l_v3N));
                const uint32_t l_uI = l_oPart.f_Point(l_v3P, l_v3N, l_v3T, {l_fU0 + l_vAt[l_nK] / m_oLook.m_fPlankLong, l_fV}, l_v3Tone * (l_arrLight[l_nP] * (l_bEnd ? l_fS : 1.0f) * f_Stain(l_v3P)));
                if (l_nP == 0) l_uFirst = l_uI;
            }
            for (uint32_t l_uP = 0; l_nK > 0 && l_uP < 5; l_uP++) {
                const glm::vec3 l_v3Face = l_v3Side * (l_arrN[l_uP].x + l_arrN[l_uP + 1].x) + l_oB.m_v3Up * (l_arrN[l_uP].y + l_arrN[l_uP + 1].y);
                l_oPart.f_Triangle(l_uBefore + l_uP, l_uBefore + l_uP + 1, l_uFirst + l_uP + 1, l_v3Face);
                l_oPart.f_Triangle(l_uBefore + l_uP, l_uFirst + l_uP + 1, l_uFirst + l_uP, l_v3Face);
            }
            if (l_bEnd && l_oB.m_bEnds) f_End(l_oPart, l_oB, l_v3Side, l_nK == 0 ? 0.0f : l_oB.m_fLong, l_fE, l_nK == 0 ? -1.0f : 1.0f, {l_fV0, l_fV1}, l_v3Tone);
            l_uBefore = l_uFirst;
        }
        if (l_oB.m_bNails) f_Nails(l_oPart, l_oB, l_v3Side, {l_fU0, (l_fV0 + l_fV1) * 0.5f});
    }

    // A dark sheet behind the boards: what is seen in the gaps
    void f_Dark(sPart& l_oPart, const glm::vec3& l_v3A, const glm::vec3& l_v3Across, const glm::vec3& l_v3Down, const glm::vec3& l_v3N) const {
        glm::vec3 l_arrP[4] = {l_v3A, l_v3A + l_v3Across, l_v3A + l_v3Across + l_v3Down, l_v3A + l_v3Down};
        glm::vec2 l_arrUv[4] = {{0, 0}, {0.1f, 0}, {0.1f, 0.05f}, {0, 0.05f}};
        l_oPart.f_Quad(l_arrP, l_v3N, glm::normalize(l_v3Across), l_arrUv, glm::vec3(0.05f, 0.04f, 0.035f));
    }

private:
    // Old and new, dry and damp, walked on and not: large soft patches over the boards, and smaller ones
    float f_Stain(const glm::vec3& l_v3P) const {
        return (0.66f + 0.5f * f_Patches(l_v3P, 1.7f, m_uSeed)) * (0.82f + 0.36f * f_Patches(l_v3P, 0.45f, m_uSeed + 7u));
    }

    // Two iron nails near each end: low domes, a dark ring of rust under them
    void f_Nails(sPart& l_oPart, const sBoard& l_oB, const glm::vec3& l_v3Side, const glm::vec2& l_v2Uv) {
        for (const float l_fAt : {m_oDice.f_Between(0.045f, 0.075f), l_oB.m_fLong - m_oDice.f_Between(0.045f, 0.075f)})
            for (const float l_fSide : {-0.27f, 0.27f}) {
                if (m_oDice.f_Next() < 0.12f) continue;   // (lost)
                const glm::vec3 l_v3C = l_oB.m_v3At + l_oB.m_v3Along * l_fAt + l_v3Side * (l_oB.m_fWide * (l_fSide + m_oDice.f_Between(-0.05f, 0.05f)));
                const glm::vec3 l_v3Iron = glm::vec3(0.42f, 0.36f, 0.34f) * m_oDice.f_Between(0.6f, 1.1f);
                constexpr int l_iRound = 7;
                constexpr float l_fR = 0.0105f;
                const uint32_t l_uTop = l_oPart.f_Point(l_v3C + l_oB.m_v3Up * 0.007f, l_oB.m_v3Up, l_oB.m_v3Along, l_v2Uv, l_v3Iron * 1.6f);
                uint32_t l_arrRing[2][l_iRound];
                for (int l_iK = 0; l_iK < l_iRound; l_iK++) {
                    const float l_fA = 6.2831853f * (float)l_iK / (float)l_iRound;
                    const glm::vec3 l_v3O = l_oB.m_v3Along * std::cos(l_fA) + l_v3Side * std::sin(l_fA);
                    l_arrRing[0][l_iK] = l_oPart.f_Point(l_v3C + l_v3O * l_fR + l_oB.m_v3Up * 0.0025f, glm::normalize(l_v3O + l_oB.m_v3Up * 0.8f), l_oB.m_v3Along, l_v2Uv, l_v3Iron);
                    l_arrRing[1][l_iK] = l_oPart.f_Point(l_v3C + l_v3O * l_fR * 1.25f - l_oB.m_v3Up * 0.002f, l_oB.m_v3Up, l_oB.m_v3Along, l_v2Uv, l_v3Iron * 0.25f);
                }
                for (int l_iK = 0; l_iK < l_iRound; l_iK++) {
                    const int l_iN = (l_iK + 1) % l_iRound;
                    l_oPart.f_Triangle(l_uTop, l_arrRing[0][l_iK], l_arrRing[0][l_iN], l_oB.m_v3Up);
                    l_oPart.f_Triangle(l_arrRing[0][l_iK], l_arrRing[1][l_iK], l_arrRing[1][l_iN], l_oB.m_v3Up);
                    l_oPart.f_Triangle(l_arrRing[0][l_iK], l_arrRing[1][l_iN], l_arrRing[0][l_iN], l_oB.m_v3Up);
                }
            }
    }

    void f_End(sPart& l_oPart, const sBoard& l_oB, const glm::vec3& l_v3Side, float l_fAt, float l_fEdge, float l_fWay, const glm::vec2& l_v2V, const glm::vec3& l_v3Tone) {
        const float l_fH = l_oB.m_fWide * 0.5f;
        const glm::vec3 l_v3O = l_oB.m_v3At + l_oB.m_v3Along * l_fAt;
        glm::vec3 l_arrP[4] = {l_v3O - l_v3Side * l_fH - l_oB.m_v3Up * l_oB.m_fThick, l_v3O + l_v3Side * l_fH - l_oB.m_v3Up * l_oB.m_fThick,
                               l_v3O + l_v3Side * (l_fH - l_fEdge) - l_oB.m_v3Up * l_fEdge, l_v3O - l_v3Side * (l_fH - l_fEdge) - l_oB.m_v3Up * l_fEdge};
        glm::vec2 l_arrUv[4] = {{0.0f, l_v2V.x}, {0.0f, l_v2V.y}, {0.03f, l_v2V.y}, {0.03f, l_v2V.x}};
        l_oPart.f_Quad(l_arrP, l_oB.m_v3Along * l_fWay, l_v3Side, l_arrUv, l_v3Tone * 0.62f);
    }

    const sBoardLook& m_oLook;
    cDice m_oDice;
    uint32_t m_uSeed;
};

// What the floor is, asked by tile
class cFloorMap {
public:
    cFloorMap(const std::vector<std::string>& l_vWalls, const sFloorRelief& l_oR, float l_fWallHeight) : m_vWalls(l_vWalls), m_oR(l_oR), m_fWallHeight(l_fWallHeight) {
        m_iH = (int)l_vWalls.size();
        for (const std::string& l_strRow : l_vWalls) m_iW = std::max(m_iW, (int)l_strRow.size());
    }
    char f_Cell(int l_iX, int l_iZ) const { return f_At(m_vWalls, l_iX, l_iZ, '#'); }
    bool f_Wall(int l_iX, int l_iZ) const { return f_Cell(l_iX, l_iZ) == '#'; }
    bool f_Inside(int l_iX, int l_iZ) const { return l_iX >= 0 && l_iZ >= 0 && l_iX < m_iW && l_iZ < m_iH; }
    bool f_Stairs(int l_iX, int l_iZ) const { return f_Cell(l_iX, l_iZ) == 'U' || f_Cell(l_iX, l_iZ) == 'D'; }
    char f_Level(int l_iX, int l_iZ) const { return f_Wall(l_iX, l_iZ) || f_Stairs(l_iX, l_iZ) ? '.' : f_At(m_oR.m_vLevels, l_iX, l_iZ, '.'); }
    bool f_Pool(int l_iX, int l_iZ) const { return m_oR.m_oLiquid.m_bOn && f_Level(l_iX, l_iZ) == 'p'; }
    // where its seen ground is; a wall's: its top; outside the map: the floor's edge, down in the sea
    float f_Height(int l_iX, int l_iZ) const {
        if (!f_Inside(l_iX, l_iZ)) return -m_oR.m_fSkirt;
        if (f_Wall(l_iX, l_iZ)) return m_fWallHeight + (float)(f_At(m_oR.m_vTall, l_iX, l_iZ, '0') - '0') * 0.1f;
        const char l_cL = f_Level(l_iX, l_iZ);
        return f_Pool(l_iX, l_iZ) ? m_oR.m_fWaterY - 0.12f : l_cL == 'r' ? m_oR.m_fRaiseY : l_cL == 'n' ? m_oR.m_fNookY : 0.0f;
    }
    // How damp the ground is there, 0..1: by a pool and at a wall's foot
    float f_Damp(float l_fX, float l_fZ) const {
        float l_fOut = 0.05f;
        for (int l_iDz = -1; l_iDz <= 1; l_iDz++)
            for (int l_iDx = -1; l_iDx <= 1; l_iDx++) {
                const int l_iX = (int)std::floor(l_fX) + l_iDx, l_iZ = (int)std::floor(l_fZ) + l_iDz;
                const float l_fMost = f_Pool(l_iX, l_iZ) ? 0.55f : f_Wall(l_iX, l_iZ) ? 0.4f : 0.0f;
                if (l_fMost == 0.0f) continue;
                const glm::vec2 l_v2Near(std::clamp(l_fX, (float)l_iX, (float)l_iX + 1.0f), std::clamp(l_fZ, (float)l_iZ, (float)l_iZ + 1.0f));
                l_fOut = std::max(l_fOut, l_fMost * (1.0f - glm::smoothstep(0.05f, 0.45f, glm::length(l_v2Near - glm::vec2(l_fX, l_fZ)))));
            }
        return l_fOut;
    }
    int m_iW = 0, m_iH = 0;

private:
    static char f_At(const std::vector<std::string>& l_vRows, int l_iX, int l_iZ, char l_cElse) {
        return l_iZ >= 0 && l_iZ < (int)l_vRows.size() && l_iX >= 0 && l_iX < (int)l_vRows[(size_t)l_iZ].size() ? l_vRows[(size_t)l_iZ][(size_t)l_iX] : l_cElse;
    }
    const std::vector<std::string>& m_vWalls;
    const sFloorRelief& m_oR;
    float m_fWallHeight;
};

// A length cut into boards, none a stump
std::vector<float> f_Cut(float l_fLong, float l_fLeast, float l_fMost, cDice& l_oDice) {
    std::vector<float> l_vOut;
    while (l_fLong > l_fMost) {
        const float l_fL = l_oDice.f_Between(l_fLeast, l_fMost);
        l_vOut.push_back(l_fLong - l_fL < l_fLeast ? l_fLong * 0.5f : l_fL);
        l_fLong -= l_vOut.back();
    }
    l_vOut.push_back(l_fLong);
    return l_vOut;
}

// The ground: each row of tiles several boards wide, over every run of tiles of one height
void f_Ground(const cFloorMap& l_oMap, const sBoardLook& l_oLook, cBoardMaker& l_oMake, sPart& l_oPart) {
    cDice& l_oDice = l_oMake.f_Dice();
    const auto l_fnHas = [&](int l_iX, int l_iZ) { return l_iX < l_oMap.m_iW && !l_oMap.f_Wall(l_iX, l_iZ) && !l_oMap.f_Pool(l_iX, l_iZ) && !l_oMap.f_Stairs(l_iX, l_iZ); };
    for (int l_iZ = 0; l_iZ < l_oMap.m_iH; l_iZ++)
        for (int l_iX = 0; l_iX < l_oMap.m_iW;) {
            if (!l_fnHas(l_iX, l_iZ)) { l_iX++; continue; }
            const float l_fY = l_oMap.f_Height(l_iX, l_iZ);
            int l_iTo = l_iX + 1;
            while (l_fnHas(l_iTo, l_iZ) && l_oMap.f_Height(l_iTo, l_iZ) == l_fY) l_iTo++;
            const float l_fFrom = (float)l_iX, l_fLong = (float)(l_iTo - l_iX);
            l_oMake.f_Dark(l_oPart, {l_fFrom, l_fY - g_fThick * 0.9f, (float)l_iZ}, {l_fLong, 0, 0}, {0, 0, 1.0f}, {0, 1, 0});
            const float l_fUsual = 1.0f / (float)std::max(1, l_oLook.m_iAcross);
            float l_fSide = (float)l_iZ;
            for (const float l_fWide : f_Cut(1.0f, l_fUsual * 0.72f, l_fUsual * 1.45f, l_oDice)) {
                const float l_fMid = l_fSide + l_fWide * 0.5f;
                l_fSide += l_fWide;
                float l_fAt = l_fFrom;
                for (const float l_fL : f_Cut(l_fLong, 0.9f, 2.7f, l_oDice)) {
                    sBoard l_oB;
                    l_oB.m_v3At = {l_fAt + g_fGap * 0.5f, l_fY + l_oDice.f_Between(-0.016f, 0.003f), l_fMid};
                    l_oB.m_v3Along = glm::normalize(glm::vec3(1.0f, l_oDice.f_Between(-0.004f, 0.004f) / std::max(1.0f, l_fL), 0.0f));
                    l_oB.m_v3Up = glm::normalize(glm::vec3(-l_oB.m_v3Along.y, 1.0f, l_oDice.f_Between(-0.045f, 0.045f)));
                    l_oB.m_fLong = l_fL - g_fGap;
                    l_oB.m_fWide = l_fWide - g_fGap * l_oDice.f_Between(0.6f, 1.9f);
                    l_oB.m_bNails = true;
                    l_oB.m_fRagged = 0.012f;
                    l_oB.m_fDamp = l_oMap.f_Damp(l_fAt + l_fL * 0.5f, l_fMid);
                    l_oB.m_fThick = g_fThick;
                    l_oB.m_fEdge = l_oDice.f_Between(0.008f, 0.016f);
                    l_oB.m_fShade = l_oDice.f_Between(0.66f, 1.2f) * (1.0f - 0.35f * l_oB.m_fDamp);
                    l_oB.m_fWarm = l_oDice.f_Between(-0.05f, 0.05f);
                    l_oMake.f_Add(l_oPart, l_oB);
                    l_fAt += l_fL;
                }
            }
            l_iX = l_iTo;
        }
}

// An upright side from y0 to y1, l_fLong along from l_v3From (at y 0): boards on their edge, one on the other, each a little further out
// or in. l_v3Out: the way it faces.
void f_Stack(const glm::vec3& l_v3From, const glm::vec3& l_v3Along, const glm::vec3& l_v3Out, float l_fLong, float l_fY0, float l_fY1, float l_fEndsA, float l_fEndsB, cBoardMaker& l_oMake, sPart& l_oPart) {
    cDice& l_oDice = l_oMake.f_Dice();
    const float l_fTall = l_fY1 - l_fY0;
    if (l_fTall < 0.02f) return;
    l_oMake.f_Dark(l_oPart, l_v3From + glm::vec3(0, l_fY0, 0), l_v3Along * l_fLong, {0, l_fTall, 0}, l_v3Out);
    std::vector<float> l_vRows = f_Cut(l_fTall, 0.085f, 0.19f, l_oDice);
    float l_fY = l_fY0;
    for (const float l_fRow : l_vRows) {
        float l_fAt = -l_fEndsA;
        for (const float l_fL : f_Cut(l_fLong + l_fEndsA + l_fEndsB, 0.38f, 1.7f, l_oDice)) {
            const float l_fOutBy = l_oDice.f_Next(), l_fProud = 0.012f + 0.098f * l_fOutBy * l_fOutBy;   // (most nearly flush, a few far out)
            sBoard l_oB;
            // (its seen side is its broad one: across is up and down)
            l_oB.m_v3Along = glm::normalize(l_v3Along + glm::vec3(0, l_oDice.f_Between(-0.012f, 0.012f), 0));
            l_oB.m_v3Up = glm::normalize(l_v3Out + glm::vec3(0, l_oDice.f_Between(-0.09f, 0.09f), 0));
            l_oB.m_fRagged = 0.02f;
            l_oB.m_fDamp = 0.5f * (1.0f - glm::smoothstep(0.0f, 0.4f, l_fY - l_fY0)) + 0.06f;
            l_oB.m_v3At = l_v3From + l_v3Along * (l_fAt + g_fGap * 0.5f + l_oDice.f_Between(-0.012f, 0.0f)) + l_v3Out * l_fProud + glm::vec3(0, l_fY + l_fRow * 0.5f, 0);
            l_oB.m_fLong = l_fL - g_fGap;
            l_oB.m_fWide = l_fRow - g_fGap * l_oDice.f_Between(0.5f, 1.6f);
            l_oB.m_fThick = l_fProud + 0.02f;
            l_oB.m_fEdge = l_oDice.f_Between(0.010f, 0.022f);
            l_oB.m_fShade = l_oDice.f_Between(0.55f, 1.15f) * glm::mix(0.72f, 1.0f, std::clamp((l_fY + l_fRow - l_fY0) / 0.35f, 0.0f, 1.0f));   // darker at its foot
            l_oB.m_fWarm = l_oDice.f_Between(-0.04f, 0.06f);
            l_oMake.f_Add(l_oPart, l_oB);
            l_fAt += l_fL;
        }
        l_fY += l_fRow;
    }
}

// Every upright side of the floor: a run of tiles that are as high, by one of lower ground, one wall
void f_Sides(const cFloorMap& l_oMap, cBoardMaker& l_oMake, sPart& l_oPart) {
    static const int l_arrWay[4][2] = {{0, 1}, {0, -1}, {1, 0}, {-1, 0}};
    for (const auto& l_arrW : l_arrWay) {
        const bool l_bAlongX = l_arrW[0] == 0;
        const int l_iLines = l_bAlongX ? l_oMap.m_iH : l_oMap.m_iW, l_iCells = l_bAlongX ? l_oMap.m_iW : l_oMap.m_iH;
        const glm::vec3 l_v3Out((float)l_arrW[0], 0.0f, (float)l_arrW[1]), l_v3Along = l_bAlongX ? glm::vec3(1, 0, 0) : glm::vec3(0, 0, 1);
        const auto l_fnSide = [&](int l_iLine, int l_iAt) {   // from, to; nothing when it is not higher than what is beside it
            const int l_iX = l_bAlongX ? l_iAt : l_iLine, l_iZ = l_bAlongX ? l_iLine : l_iAt;
            if (l_iAt < 0 || l_iAt >= l_iCells || l_oMap.f_Stairs(l_iX, l_iZ)) return glm::vec2(0.0f);
            const int l_iNx = l_iX + l_arrW[0], l_iNz = l_iZ + l_arrW[1];
            if (l_oMap.f_Stairs(l_iNx, l_iNz) && !l_oMap.f_Wall(l_iX, l_iZ)) return glm::vec2(0.0f);   // (the steps' own)
            const float l_fHere = l_oMap.f_Height(l_iX, l_iZ), l_fThere = l_oMap.f_Height(l_iNx, l_iNz);
            return l_fThere < l_fHere - 0.01f ? glm::vec2(l_fThere, l_fHere) : glm::vec2(0.0f);
        };
        for (int l_iLine = 0; l_iLine < l_iLines; l_iLine++)
            for (int l_iAt = 0; l_iAt < l_iCells;) {
                const glm::vec2 l_v2S = l_fnSide(l_iLine, l_iAt);
                int l_iTo = l_iAt + 1;
                while (l_iTo < l_iCells && l_fnSide(l_iLine, l_iTo) == l_v2S) l_iTo++;
                if (l_v2S.x != l_v2S.y) {
                    const float l_fEdge = (float)l_iLine + (l_arrW[0] + l_arrW[1] > 0 ? 1.0f : 0.0f);
                    const glm::vec3 l_v3From = l_bAlongX ? glm::vec3((float)l_iAt, 0.0f, l_fEdge) : glm::vec3(l_fEdge, 0.0f, (float)l_iAt);
                    // at a corner that stands out the boards pass each other a little
                    const auto l_fnOut = [&](int l_iEnd) {
                        const int l_iX = l_bAlongX ? l_iEnd : l_iLine, l_iZ = l_bAlongX ? l_iLine : l_iEnd;
                        return l_oMap.f_Height(l_iX, l_iZ) < l_v2S.y - 0.01f ? 0.045f : 0.0f;
                    };
                    f_Stack(l_v3From, l_v3Along, l_v3Out, (float)(l_iTo - l_iAt), l_v2S.x, l_v2S.y, l_fnOut(l_iAt - 1), l_fnOut(l_iTo), l_oMake, l_oPart);
                }
                l_iAt = l_iTo;
            }
    }
}

// Planks over the walls' tops, the way the wall runs, out over its edges
void f_Tops(const cFloorMap& l_oMap, cBoardMaker& l_oMake, sPart& l_oPart) {
    cDice& l_oDice = l_oMake.f_Dice();
    std::vector<std::string> l_vDone((size_t)l_oMap.m_iH, std::string((size_t)l_oMap.m_iW, '.'));
    const auto l_fnFree = [&](int l_iX, int l_iZ, float l_fY) {
        return l_oMap.f_Inside(l_iX, l_iZ) && l_oMap.f_Wall(l_iX, l_iZ) && l_vDone[(size_t)l_iZ][(size_t)l_iX] == '.' && l_oMap.f_Height(l_iX, l_iZ) == l_fY;
    };
    for (int l_iZ = 0; l_iZ < l_oMap.m_iH; l_iZ++)
        for (int l_iX = 0; l_iX < l_oMap.m_iW; l_iX++) {
            const float l_fY = l_oMap.f_Height(l_iX, l_iZ);
            if (!l_fnFree(l_iX, l_iZ, l_fY)) continue;
            int l_iW = 1, l_iD = 1;
            while (l_fnFree(l_iX + l_iW, l_iZ, l_fY)) l_iW++;
            while (l_fnFree(l_iX, l_iZ + l_iD, l_fY)) l_iD++;
            const bool l_bAlongX = l_iW >= l_iD;
            const int l_iLong = l_bAlongX ? l_iW : l_iD;
            for (int l_iK = 0; l_iK < l_iLong; l_iK++) l_vDone[(size_t)(l_iZ + (l_bAlongX ? 0 : l_iK))][(size_t)(l_iX + (l_bAlongX ? l_iK : 0))] = 'x';
            const auto l_fnOver = [&](int l_iDx, int l_iDz) { return l_oMap.f_Height(l_iDx, l_iDz) < l_fY - 0.01f ? 0.06f : 0.0f; };
            const float l_fA = l_bAlongX ? l_fnOver(l_iX - 1, l_iZ) : l_fnOver(l_iX, l_iZ - 1), l_fB = l_bAlongX ? l_fnOver(l_iX + l_iLong, l_iZ) : l_fnOver(l_iX, l_iZ + l_iLong);
            bool l_bLow = true, l_bHigh = true;   // out over its two long sides, where all of it is open there
            for (int l_iK = 0; l_iK < l_iLong; l_iK++) {
                l_bLow = l_bLow && (l_bAlongX ? l_fnOver(l_iX + l_iK, l_iZ - 1) : l_fnOver(l_iX - 1, l_iZ + l_iK)) > 0.0f;
                l_bHigh = l_bHigh && (l_bAlongX ? l_fnOver(l_iX + l_iK, l_iZ + 1) : l_fnOver(l_iX + 1, l_iZ + l_iK)) > 0.0f;
            }
            const glm::vec3 l_v3Along = l_bAlongX ? glm::vec3(1, 0, 0) : glm::vec3(0, 0, 1), l_v3Across = l_bAlongX ? glm::vec3(0, 0, 1) : glm::vec3(1, 0, 0);
            const glm::vec3 l_v3Corner((float)l_iX, l_fY, (float)l_iZ);
            l_oMake.f_Dark(l_oPart, l_v3Corner - glm::vec3(0, 0.03f, 0), l_v3Along * (float)l_iLong, l_v3Across, {0, 1, 0});
            float l_fSide = l_bLow ? -0.06f : 0.0f;
            const float l_fSideTo = l_bHigh ? 1.06f : 1.0f;
            for (const float l_fWide : f_Cut(l_fSideTo - l_fSide, 0.17f, 0.3f, l_oDice)) {
                float l_fAt = -l_fA;
                for (const float l_fL : f_Cut((float)l_iLong + l_fA + l_fB, 1.0f, 2.9f, l_oDice)) {
                    sBoard l_oB;
                    l_oB.m_v3At = l_v3Corner + l_v3Along * (l_fAt + g_fGap * 0.5f) + l_v3Across * (l_fSide + l_fWide * 0.5f) + glm::vec3(0, 0.045f + l_oDice.f_Between(-0.014f, 0.01f), 0);
                    l_oB.m_v3Along = l_v3Along;
                    l_oB.m_v3Up = glm::normalize(glm::vec3(0, 1, 0) + l_v3Across * l_oDice.f_Between(-0.05f, 0.05f));
                    l_oB.m_bNails = true;
                    l_oB.m_fRagged = 0.02f;
                    l_oB.m_fDamp = 0.14f;
                    l_oB.m_fLong = l_fL - g_fGap;
                    l_oB.m_fWide = l_fWide - g_fGap;
                    l_oB.m_fThick = 0.075f;
                    l_oB.m_fEdge = l_oDice.f_Between(0.012f, 0.022f);
                    l_oB.m_fShade = l_oDice.f_Between(0.78f, 1.12f);
                    l_oB.m_fWarm = l_oDice.f_Between(-0.04f, 0.06f);
                    l_oMake.f_Add(l_oPart, l_oB);
                    l_fAt += l_fL;
                }
                l_fSide += l_fWide;
            }
        }
}

}  // namespace

void f_AddBoards(const std::vector<std::string>& l_vWalls, const sFloorRelief& l_oR, float l_fWallHeight, sBoardParts l_oOut) {
    uint32_t l_uSeed = 2166136261u;   // the same floor: the same boards
    for (const std::string& l_strRow : l_vWalls) for (const char l_cC : l_strRow) l_uSeed = (l_uSeed ^ (uint8_t)l_cC) * 16777619u;
    const cFloorMap l_oMap(l_vWalls, l_oR, l_fWallHeight);
    cBoardMaker l_oMake(l_oR.m_oBoards, l_uSeed);
    f_Ground(l_oMap, l_oR.m_oBoards, l_oMake, l_oOut.m_oGround);
    f_Sides(l_oMap, l_oMake, l_oOut.m_oWall);
    f_Tops(l_oMap, l_oMake, l_oOut.m_oWall);
}

}  // namespace toms::next
