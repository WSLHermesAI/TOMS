// floor_scenery.cpp -- see floor_scenery.h.
#include "floor_scenery.h"

#include "field_keys.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <tuple>

namespace toms {
namespace {

// the questions asked of a tile (f_TileHash's salt)
enum eSalt : uint32_t { SaltPool = 1, SaltRaised, SaltPatch, SaltPatchColor, SaltTall, SaltTallHow, SaltNook, SaltNookKind, SaltThing, SaltThingKind, SaltThingX,
                        SaltThingZ, SaltThingTurn, SaltThingSize, SaltWallThing, SaltWallKind, SaltWater, SaltWaterKind, SaltPalette, SaltSea,
                        SaltShore, SaltShoreKind };

constexpr float g_fStepEase = 0.18f;   // metres either side of a step over which a height eases

glm::vec3 f_ReadVec3(const nlohmann::json& l_jV, const glm::vec3& l_v3Default) {
    if (!l_jV.is_array() || l_jV.size() < 3) return l_v3Default;
    glm::vec3 l_v3Out(0.0f);
    for (int l_iC = 0; l_iC < 3; l_iC++) {
        if (!l_jV[(size_t)l_iC].is_number()) return l_v3Default;
        l_v3Out[l_iC] = l_jV[(size_t)l_iC].get<float>();
    }
    return l_v3Out;
}

const nlohmann::json& f_Part(const nlohmann::json& l_jJ, const char* l_pszKey) {
    static const nlohmann::json l_jNone;
    const auto l_itP = l_jJ.is_object() ? l_jJ.find(l_pszKey) : l_jJ.end();
    return l_jJ.is_object() && l_itP != l_jJ.end() ? *l_itP : l_jNone;
}

// Smooth noise over the tiles, 0..1, blobs about l_fSize tiles wide
float f_Blobs(uint32_t l_uSeed, float l_fX, float l_fY, float l_fSize, uint32_t l_uSalt) {
    const float l_fU = l_fX / l_fSize, l_fV = l_fY / l_fSize;
    const int l_iX = (int)std::floor(l_fU), l_iY = (int)std::floor(l_fV);
    const float l_fA = l_fU - (float)l_iX, l_fB = l_fV - (float)l_iY;
    const float l_fSa = l_fA * l_fA * (3.0f - 2.0f * l_fA), l_fSb = l_fB * l_fB * (3.0f - 2.0f * l_fB);
    auto l_fnR = [&](int l_iDx, int l_iDy) { return f_TileRandom(l_uSeed, l_iX + l_iDx, l_iY + l_iDy, l_uSalt + 100u); };
    const float l_fTop = l_fnR(0, 0) + (l_fnR(1, 0) - l_fnR(0, 0)) * l_fSa, l_fBottom = l_fnR(0, 1) + (l_fnR(1, 1) - l_fnR(0, 1)) * l_fSa;
    return l_fTop + (l_fBottom - l_fTop) * l_fSb;
}

}  // namespace

uint32_t f_TextHash(const std::string& l_strText) {   // FNV-1a
    uint32_t l_uH = 2166136261u;
    for (const char l_cC : l_strText) l_uH = (l_uH ^ (uint8_t)l_cC) * 16777619u;
    return l_uH;
}

uint32_t f_TileHash(uint32_t l_uSeed, int l_iX, int l_iY, uint32_t l_uSalt) {
    uint32_t l_uH = l_uSeed ^ ((uint32_t)l_iX * 0x9E3779B1u) ^ ((uint32_t)l_iY * 0x85EBCA77u) ^ (l_uSalt * 0xC2B2AE3Du);
    l_uH = (l_uH ^ (l_uH >> 15)) * 0x2C1B3C6Du;
    l_uH = (l_uH ^ (l_uH >> 12)) * 0x297A2D39u;
    return l_uH ^ (l_uH >> 15);
}

float f_TileRandom(uint32_t l_uSeed, int l_iX, int l_iY, uint32_t l_uSalt) { return (float)(f_TileHash(l_uSeed, l_iX, l_iY, l_uSalt) >> 8) / 16777216.0f; }

cFloorScenery::sLook cFloorScenery::f_ReadLook(const nlohmann::json& l_jL) {
    sLook l_oL;
    auto l_fnPieces = [&](const char* l_pszKey) {
        tPieces l_vP;
        const nlohmann::json& l_jP = f_Part(l_jL, l_pszKey);
        if (l_jP.is_object())
            for (auto l_itP = l_jP.begin(); l_itP != l_jP.end(); ++l_itP) if (l_itP->is_number() && l_itP->get<float>() > 0.0f) l_vP.push_back({l_itP.key(), l_itP->get<float>()});
        return l_vP;
    };
    l_oL.m_strLiquid = l_jL.value(field::g_pszLiquid, std::string());
    l_oL.m_strSea = l_jL.value(field::g_pszSea, std::string());
    l_oL.m_fPools = l_jL.value(field::g_pszPools, 0.0f);
    l_oL.m_fRaised = l_jL.value(field::g_pszRaised, 0.0f);
    l_oL.m_fPatches = l_jL.value(field::g_pszPatchShare, 0.0f);
    l_oL.m_fTall = l_jL.value(field::g_pszWallShare, 0.0f);
    l_oL.m_fThings = l_jL.value(field::g_pszThingShare, 0.0f);
    l_oL.m_fWallThings = l_jL.value(field::g_pszWallThingShare, 0.0f);
    l_oL.m_fWaterThings = l_jL.value(field::g_pszWaterThingShare, 0.0f);
    l_oL.m_fShoreDrop = std::clamp(l_jL.value(field::g_pszShoreDrop, 0.0f), 0.0f, 3.0f);
    l_oL.m_fShoreThings = l_jL.value(field::g_pszShoreThingShare, 0.0f);
    l_oL.m_fFarThings = l_jL.value(field::g_pszFarThingShare, 0.0f);
    l_oL.m_fOpenThings = l_jL.value(field::g_pszOpenThingShare, 0.0f);
    l_oL.m_bMazeThings = l_jL.value(field::g_pszMazeThings, false);
    l_oL.m_iSeaThings = l_jL.value(field::g_pszSeaCount, 0);
    for (const auto& l_jC : f_Part(l_jL, field::g_pszPatches)) l_oL.m_vPatches.push_back(f_ReadVec3(l_jC, glm::vec3(1.0f)));
    if (l_oL.m_vPatches.size() > 8) l_oL.m_vPatches.resize(8);   // (a digit a tile)
    for (const auto& l_jT : f_Part(l_jL, field::g_pszWallTall)) if (l_jT.is_number()) l_oL.m_vTall.push_back(l_jT.get<float>());
    for (const auto& l_jP : f_Part(l_jL, field::g_pszPalettes))
        l_oL.m_vPalettes.push_back({f_ReadVec3(f_Part(l_jP, field::g_pszGround), glm::vec3(1.0f)), f_ReadVec3(f_Part(l_jP, field::g_pszWall), glm::vec3(1.0f))});
    l_oL.m_vThings = l_fnPieces(field::g_pszThings);
    l_oL.m_vWallThings = l_fnPieces(field::g_pszWallThings);
    l_oL.m_vWater = l_fnPieces(field::g_pszWaterThings);
    l_oL.m_vSea = l_fnPieces(field::g_pszSeaThings);
    l_oL.m_vShore = l_fnPieces(field::g_pszShoreThings);
    l_oL.m_vOpen = l_fnPieces(field::g_pszOpenThings);
    l_oL.m_vFar = l_fnPieces(field::g_pszFarThings);
    for (const auto& l_jN : f_Part(l_jL, field::g_pszNooks)) if (l_jN.is_string()) l_oL.m_vNooks.push_back(l_jN.get<std::string>());
    return l_oL;
}

void cFloorScenery::f_Load(const nlohmann::json& l_jS) {
    *this = cFloorScenery();
    if (!l_jS.is_object() || !l_jS.value(field::g_pszOn, true)) return;
    m_bOn = true;
    m_strModel = l_jS.value(field::g_pszModel, std::string());
    m_strLiquidColor = l_jS.value(field::g_pszLiquidColor, std::string());
    m_strLiquidNormal = l_jS.value(field::g_pszLiquidNormal, std::string());
    m_fPoolDepth = std::clamp(l_jS.value(field::g_pszPoolDepth, m_fPoolDepth), 0.0f, 0.5f);
    m_fWaterDrop = std::clamp(l_jS.value(field::g_pszWaterDrop, m_fWaterDrop), 0.0f, m_fPoolDepth);
    m_fRaise = std::clamp(l_jS.value(field::g_pszRaise, m_fRaise), 0.0f, 0.5f);
    m_fNookRaise = std::clamp(l_jS.value(field::g_pszNookRaise, m_fNookRaise), 0.0f, 0.5f);
    m_fSeaDrop = std::max(0.0f, l_jS.value(field::g_pszSeaDrop, m_fSeaDrop));
    m_fSeaWidth = std::max(1.0f, l_jS.value(field::g_pszSeaWidth, m_fSeaWidth));
    m_iNookCount = std::max(0, l_jS.value(field::g_pszNookCount, m_iNookCount));
    m_iNookSpacing = std::max(1, l_jS.value(field::g_pszNookSpacing, m_iNookSpacing));
    m_bMoods = l_jS.value(field::g_pszMonsterMoods, false);
    m_iBoxOpenMs = l_jS.value(field::g_pszBoxOpenMs, m_iBoxOpenMs);
    m_bBoxPeek = l_jS.value(field::g_pszBoxPeek, false);
    const nlohmann::json& l_jLooks = f_Part(l_jS, field::g_pszLooks);
    if (l_jLooks.is_object()) for (auto l_itL = l_jLooks.begin(); l_itL != l_jLooks.end(); ++l_itL) if (l_itL->is_object()) m_mapLooks[l_itL.key()] = f_ReadLook(*l_itL);
    const nlohmann::json& l_jLiquids = f_Part(l_jS, field::g_pszLiquids);
    if (l_jLiquids.is_object()) for (auto l_itL = l_jLiquids.begin(); l_itL != l_jLiquids.end(); ++l_itL) if (l_itL->is_object()) m_mapLiquids[l_itL.key()] = l_itL->dump();
    const nlohmann::json& l_jKinds = f_Part(l_jS, field::g_pszNooks);
    if (l_jKinds.is_object())
        for (auto l_itK = l_jKinds.begin(); l_itK != l_jKinds.end(); ++l_itK) {
            if (!l_itK->is_object()) continue;
            sNookKind l_oK;
            for (const auto& l_jT : f_Part(*l_itK, field::g_pszLines)) if (l_jT.is_string()) l_oK.m_vLines.push_back(l_jT.get<std::string>());
            l_oK.m_strSound = l_itK->value(field::g_pszSound, std::string());
            l_oK.m_strMove = l_itK->value(field::g_pszMove, std::string());
            l_oK.m_fScale = l_itK->value(field::g_pszScale, 1.0f);
            m_mapNookKinds[l_itK.key()] = l_oK;
        }
    const nlohmann::json& l_jColors = f_Part(l_jS, field::g_pszBoxColors);
    if (l_jColors.is_object()) for (auto l_itC = l_jColors.begin(); l_itC != l_jColors.end(); ++l_itC) m_mapBoxColors[l_itC.key()] = f_ReadVec3(*l_itC, glm::vec3(1.0f));
}

void cFloorScenery::f_Clear() {
    m_pLook = nullptr;
    m_iW = m_iH = 0;
    m_vRows.clear(); m_vLevels.clear(); m_vTints.clear(); m_vTall.clear();
    m_vNooks.clear(); m_vThings.clear(); m_vSeaThings.clear();
}

char cFloorScenery::f_Cell(int l_iX, int l_iY) const {
    return l_iX >= 0 && l_iY >= 0 && l_iY < m_iH && l_iX < (int)m_vRows[(size_t)l_iY].size() ? m_vRows[(size_t)l_iY][(size_t)l_iX] : '#';
}

bool cFloorScenery::f_OpenAround(int l_iX, int l_iY) const {
    for (int l_iK = 0; l_iK < 9; l_iK++) if (f_Wall(l_iX + l_iK % 3 - 1, l_iY + l_iK / 3 - 1)) return false;
    return true;
}

int cFloorScenery::f_FromOpen(int l_iX, int l_iY) const {
    for (int l_iR = 1; l_iR < 3; l_iR++)
        for (int l_iDy = -l_iR; l_iDy <= l_iR; l_iDy++)
            for (int l_iDx = -l_iR; l_iDx <= l_iR; l_iDx++) if (!f_Wall(l_iX + l_iDx, l_iY + l_iDy)) return l_iR;
    return 3;
}

const std::string& cFloorScenery::f_Choose(const tPieces& l_vP, float l_fR) {
    float l_fAll = 0.0f;
    for (const auto& l_pairP : l_vP) l_fAll += l_pairP.second;
    float l_fAt = l_fR * l_fAll;
    for (const auto& l_pairP : l_vP) if ((l_fAt -= l_pairP.second) < 0.0f) return l_pairP.first;
    return l_vP.back().first;
}

bool cFloorScenery::f_Build(const sSceneryFloor& l_oF) {
    f_Clear();
    const auto l_itL = m_mapLooks.find(l_oF.m_strLook);
    if (!m_bOn || l_itL == m_mapLooks.end() || l_oF.m_vRows.empty()) return false;
    m_pLook = &l_itL->second;
    m_uSeed = f_TextHash(l_oF.m_strId);
    m_bSmooth = l_oF.m_bSmooth;
    m_vRows = l_oF.m_vRows;
    m_vFlat = l_oF.m_vFlat;
    m_iH = (int)m_vRows.size();
    for (const std::string& l_strR : m_vRows) m_iW = std::max(m_iW, (int)l_strR.size());
    const std::vector<std::string> l_vBlank((size_t)m_iH, std::string((size_t)m_iW, '.'));
    m_vLevels = l_vBlank;
    m_vTints = m_vTall = std::vector<std::string>((size_t)m_iH, std::string((size_t)m_iW, '0'));
    f_MakeLevels(l_oF);
    f_MakeWalls(l_oF);
    if (!m_bSmooth) f_MakeNooks(l_oF);
    f_MakeThings(l_oF);
    return true;
}

// Pools and raised ground: the tiles where a smooth noise is highest, as many as the look's share of the open ones; and the patches.
void cFloorScenery::f_MakeLevels(const sSceneryFloor& l_oF) {
    std::vector<std::string> l_vKeep((size_t)m_iH, std::string((size_t)m_iW, '.'));   // 'f' stays level, 't' stays dry
    auto l_fnKeep = [&](int l_iX, int l_iY, char l_cK) {
        if (l_iX >= 0 && l_iY >= 0 && l_iX < m_iW && l_iY < m_iH && l_vKeep[(size_t)l_iY][(size_t)l_iX] != 'f') l_vKeep[(size_t)l_iY][(size_t)l_iX] = l_cK;
    };
    auto l_fnFlat = [&](int l_iX, int l_iY) { for (int l_iK = 0; l_iK < 9; l_iK++) l_fnKeep(l_iX + l_iK % 3 - 1, l_iY + l_iK / 3 - 1, 'f'); };
    for (const glm::ivec2& l_v2C : l_oF.m_vTaken) l_fnKeep(l_v2C.x, l_v2C.y, 't');
    for (const glm::ivec2& l_v2C : l_oF.m_vFlat) l_fnFlat(l_v2C.x, l_v2C.y);
    std::vector<glm::ivec2> l_vOpen;
    for (int l_iY = 0; l_iY < m_iH; l_iY++)
        for (int l_iX = 0; l_iX < m_iW; l_iX++) {
            const char l_cC = f_Cell(l_iX, l_iY);
            if (l_cC == '#') continue;
            if (l_cC == 'U' || l_cC == 'D') l_fnFlat(l_iX, l_iY);
            else l_vOpen.push_back({l_iX, l_iY});
        }
    auto l_fnHighest = [&](float l_fShare, uint32_t l_uSalt, char l_cLevel) {
        std::vector<std::tuple<float, int, int>> l_vBy;   // the highest first; the same noise: by row, then column
        for (const glm::ivec2& l_v2C : l_vOpen) l_vBy.push_back({-f_Blobs(m_uSeed, (float)l_v2C.x, (float)l_v2C.y, 2.6f, l_uSalt), l_v2C.y, l_v2C.x});
        std::sort(l_vBy.begin(), l_vBy.end());
        const size_t l_nMost = std::min(l_vBy.size(), (size_t)std::lround(std::clamp(l_fShare, 0.0f, 0.9f) * (float)l_vBy.size()));
        for (size_t l_nI = 0; l_nI < l_nMost; l_nI++) {
            const int l_iY = std::get<1>(l_vBy[l_nI]), l_iX = std::get<2>(l_vBy[l_nI]);
            const char l_cK = l_vKeep[(size_t)l_iY][(size_t)l_iX];
            char& l_cL = m_vLevels[(size_t)l_iY][(size_t)l_iX];
            if (l_cK == 'f' || (l_cK == 't' && l_cLevel == 'p') || l_cL != '.') continue;
            if (m_bSmooth && !f_OpenAround(l_iX, l_iY)) continue;
            l_cL = l_cLevel;
        }
    };
    if (m_mapLiquids.count(m_pLook->m_strLiquid)) l_fnHighest(m_pLook->m_fPools, SaltPool, 'p');
    l_fnHighest(m_pLook->m_fRaised, SaltRaised, 'r');
    const int l_iPatches = (int)m_pLook->m_vPatches.size();
    for (const glm::ivec2& l_v2C : l_vOpen)
        if (l_iPatches > 0 && f_TileRandom(m_uSeed, l_v2C.x, l_v2C.y, SaltPatch) < m_pLook->m_fPatches)
            m_vTints[(size_t)l_v2C.y][(size_t)l_v2C.x] = (char)('1' + f_TileHash(m_uSeed, l_v2C.x, l_v2C.y, SaltPatchColor) % (uint32_t)l_iPatches);
}

void cFloorScenery::f_MakeWalls(const sSceneryFloor&) {
    if (m_bSmooth || m_pLook->m_vTall.empty()) return;
    for (int l_iY = 0; l_iY < m_iH; l_iY++)
        for (int l_iX = 0; l_iX < m_iW; l_iX++) {
            if (!f_Wall(l_iX, l_iY) || f_TileRandom(m_uSeed, l_iX, l_iY, SaltTall) >= m_pLook->m_fTall) continue;
            const float l_fMore = m_pLook->m_vTall[f_TileHash(m_uSeed, l_iX, l_iY, SaltTallHow) % m_pLook->m_vTall.size()];
            m_vTall[(size_t)l_iY][(size_t)l_iX] = (char)('0' + std::clamp((int)std::lround(l_fMore * 10.0f), 0, 9));
        }
}

// Nooks: a wall's tile inside the map (or in its north edge: a balcony) with one open tile beside it, that one free, apart
// from each other.
void cFloorScenery::f_MakeNooks(const sSceneryFloor& l_oF) {
    if (m_pLook->m_vNooks.empty() || m_iNookCount <= 0) return;
    static const glm::ivec2 l_arrWay[4] = {{0, 1}, {1, 0}, {-1, 0}, {0, -1}};
    auto l_fnIn = [](const std::vector<glm::ivec2>& l_vV, const glm::ivec2& l_v2C) { return std::find(l_vV.begin(), l_vV.end(), l_v2C) != l_vV.end(); };
    std::vector<std::tuple<uint32_t, int, int, int>> l_vMay;
    for (int l_iY = 0; l_iY < m_iH - 1; l_iY++)
        for (int l_iX = 1; l_iX < m_iW - 1; l_iX++) {
            if (!f_Wall(l_iX, l_iY)) continue;
            int l_iOpen = 0, l_iWay = 0;
            for (int l_iK = 0; l_iK < 4; l_iK++) if (!f_Wall(l_iX + l_arrWay[l_iK].x, l_iY + l_arrWay[l_iK].y)) { l_iOpen++; l_iWay = l_iK; }
            if (l_iOpen != 1) continue;
            const glm::ivec2 l_v2Front = glm::ivec2(l_iX, l_iY) + l_arrWay[l_iWay];
            const char l_cF = f_Cell(l_v2Front.x, l_v2Front.y);
            if (l_cF == 'U' || l_cF == 'D' || l_fnIn(l_oF.m_vFlat, l_v2Front) || l_fnIn(l_oF.m_vTaken, l_v2Front)) continue;
            // (one that opens to the south shows its face to the camera above: those first; the edge last)
            l_vMay.push_back({(f_TileHash(m_uSeed, l_iX, l_iY, SaltNook) >> 2) | (l_iY == 0 ? 0x80000000u : l_iWay == 0 ? 0u : 0x40000000u), l_iY, l_iX, l_iWay});
        }
    std::sort(l_vMay.begin(), l_vMay.end());
    const size_t l_nKinds = m_pLook->m_vNooks.size(), l_nFirst = f_TileHash(m_uSeed, 0, 0, SaltNookKind) % l_nKinds;
    for (const auto& [l_uH, l_iY, l_iX, l_iWay] : l_vMay) {
        if ((int)m_vNooks.size() >= m_iNookCount) break;
        bool l_bNear = false;
        for (const sNook& l_oN : m_vNooks) l_bNear = l_bNear || std::abs(l_oN.m_v2Cell.x - l_iX) + std::abs(l_oN.m_v2Cell.y - l_iY) < m_iNookSpacing;
        if (l_bNear) continue;
        m_vNooks.push_back({glm::ivec2(l_iX, l_iY), glm::ivec2(l_iX, l_iY) + l_arrWay[l_iWay], m_pLook->m_vNooks[(l_nFirst + m_vNooks.size()) % l_nKinds]});
        m_vLevels[(size_t)l_iY][(size_t)l_iX] = 'n';
        m_vTall[(size_t)l_iY][(size_t)l_iX] = '0';
    }
}

void cFloorScenery::f_Put(const tPieces& l_vP, uint32_t l_uKind, int l_iX, int l_iY, const glm::vec3& l_v3At) {
    auto l_fnR = [&](uint32_t l_uSalt) { return f_TileRandom(m_uSeed, l_iX, l_iY, l_uSalt); };
    m_vThings.push_back({f_Choose(l_vP, l_fnR(l_uKind)), l_v3At, l_fnR(SaltThingTurn) * 360.0f, 0.75f + 0.5f * l_fnR(SaltThingSize)});
}

// A wall's tile: a thing on its top; where a maze has no walls, one that stands in the sea there (a big one only well away from the ground).
void cFloorScenery::f_MakeWallThing(int l_iX, int l_iY, float l_fWallHeight) {
    auto l_fnR = [&](uint32_t l_uSalt) { return f_TileRandom(m_uSeed, l_iX, l_iY, l_uSalt); };
    const glm::vec3 l_v3At((float)l_iX + 0.5f + (l_fnR(SaltThingX) - 0.5f) * 0.4f, 0.0f, (float)l_iY + 0.5f + (l_fnR(SaltThingZ) - 0.5f) * 0.4f);
    if (f_Shore()) {
        const bool l_bFar = f_FromOpen(l_iX, l_iY) > 2;
        if (l_bFar && (l_iX % 2 != 0 || l_iY % 2 != 0)) return;   // (they are wide: never side by side)
        const tPieces& l_vP = l_bFar ? m_pLook->m_vFar : m_pLook->m_vShore;
        if (!l_vP.empty() && l_fnR(SaltShore) < (l_bFar ? m_pLook->m_fFarThings : m_pLook->m_fShoreThings)) f_Put(l_vP, SaltShoreKind, l_iX, l_iY, l_v3At - glm::vec3(0.0f, m_pLook->m_fShoreDrop, 0.0f));
        return;
    }
    if ((m_bSmooth && (!m_pLook->m_bMazeThings || f_FromOpen(l_iX, l_iY) > 2)) || m_pLook->m_vWallThings.empty() || l_fnR(SaltWallThing) >= m_pLook->m_fWallThings) return;
    f_Put(m_pLook->m_vWallThings, SaltWallKind, l_iX, l_iY, l_v3At + glm::vec3(0.0f, l_fWallHeight + (float)(m_vTall[(size_t)l_iY][(size_t)l_iX] - '0') * 0.1f, 0.0f));
}

// The small things: at the foot of the walls (never in the middle of a tile, where the hero walks), on the walls' tops, on the water.
void cFloorScenery::f_MakeThings(const sSceneryFloor& l_oF) {
    static const glm::ivec2 l_arrWay[4] = {{0, -1}, {-1, 0}, {1, 0}, {0, 1}};
    auto l_fnTaken = [&](int l_iX, int l_iY) {
        const glm::ivec2 l_v2C(l_iX, l_iY);
        return std::find(l_oF.m_vTaken.begin(), l_oF.m_vTaken.end(), l_v2C) != l_oF.m_vTaken.end() || std::find(l_oF.m_vFlat.begin(), l_oF.m_vFlat.end(), l_v2C) != l_oF.m_vFlat.end();
    };
    auto l_fnR = [&](int l_iX, int l_iY, uint32_t l_uSalt) { return f_TileRandom(m_uSeed, l_iX, l_iY, l_uSalt); };
    const bool l_bThings = !m_pLook->m_vThings.empty() && (!m_bSmooth || m_pLook->m_bMazeThings);
    // (a smooth edge cuts a corner's tile across: nearer to its middle there)
    const float l_fToWall = m_bSmooth ? 0.3f : 0.34f, l_fAlongWall = m_bSmooth ? 0.24f : 0.6f;
    for (int l_iY = 0; l_iY < m_iH; l_iY++)
        for (int l_iX = 0; l_iX < m_iW; l_iX++) {
            const glm::vec3 l_v3Mid((float)l_iX + 0.5f, 0.0f, (float)l_iY + 0.5f);
            const char l_cC = f_Cell(l_iX, l_iY), l_cL = m_vLevels[(size_t)l_iY][(size_t)l_iX];
            const float l_fJx = l_fnR(l_iX, l_iY, SaltThingX) - 0.5f, l_fJz = l_fnR(l_iX, l_iY, SaltThingZ) - 0.5f;
            if (l_cC == '#' && l_cL != 'n') {
                f_MakeWallThing(l_iX, l_iY, l_oF.m_fWallHeight);
            } else if (m_bSmooth && l_cC == '.' && !m_pLook->m_vOpen.empty() && f_OpenAround(l_iX, l_iY)) {   // a maze's open middle: at a tile's corner
                if (!l_fnTaken(l_iX, l_iY) && l_cL != 'p' && l_fnR(l_iX, l_iY, SaltThing) < m_pLook->m_fOpenThings)
                    f_Put(m_pLook->m_vOpen, SaltThingKind, l_iX, l_iY, l_v3Mid + glm::vec3(l_fJx > 0 ? 0.38f : -0.38f, f_LevelHeight(l_cL, false), l_fJz > 0 ? 0.38f : -0.38f));
            } else if (l_cL == 'p') {
                if (m_pLook->m_vWater.empty() || l_fnR(l_iX, l_iY, SaltWater) >= m_pLook->m_fWaterThings) continue;
                f_Put(m_pLook->m_vWater, SaltWaterKind, l_iX, l_iY, l_v3Mid + glm::vec3(l_fJx > 0 ? 0.24f : -0.24f, -m_fWaterDrop, l_fJz * 0.5f));
            } else if (l_cC == '.' && l_bThings && !l_fnTaken(l_iX, l_iY) && l_fnR(l_iX, l_iY, SaltThing) < m_pLook->m_fThings) {
                const int l_iFrom = (int)(f_TileHash(m_uSeed, l_iX, l_iY, SaltThing + 50u) % 4u);
                for (int l_iK = 0; l_iK < 4; l_iK++) {   // against one of the walls beside it
                    const glm::ivec2& l_v2W = l_arrWay[(l_iFrom + l_iK) % 4];
                    if (!f_Wall(l_iX + l_v2W.x, l_iY + l_v2W.y) || f_NookAt(l_iX + l_v2W.x, l_iY + l_v2W.y)) continue;
                    const glm::vec3 l_v3Along((float)l_v2W.y, 0.0f, (float)l_v2W.x);
                    f_Put(m_pLook->m_vThings, SaltThingKind, l_iX, l_iY,
                            l_v3Mid + glm::vec3((float)l_v2W.x, 0.0f, (float)l_v2W.y) * l_fToWall + l_v3Along * (l_fJx * l_fAlongWall) + glm::vec3(0.0f, f_LevelHeight(l_cL, false), 0.0f));
                    break;
                }
            }
        }
    const bool l_bShore = f_Shore();
    const float l_fDrop = l_bShore ? m_pLook->m_fShoreDrop : m_fSeaDrop;
    if ((m_bSmooth && !l_bShore) || m_pLook->m_vSea.empty() || !m_mapLiquids.count(m_pLook->m_strSea)) return;
    for (int l_iK = 0; l_iK < m_pLook->m_iSeaThings; l_iK++) {   // round the floor, a side each in turn (the north first: before the camera above)
        const float l_fAlong = l_fnR(l_iK, -1, SaltSea), l_fOut = 1.6f + 4.0f * l_fnR(l_iK, -2, SaltSea);
        const float l_fW = (float)m_iW, l_fD = (float)m_iH;
        const glm::vec3 l_arrAt[4] = {{l_fAlong * l_fW, 0, -l_fOut}, {-l_fOut, 0, l_fAlong * l_fD}, {l_fW + l_fOut, 0, l_fAlong * l_fD}, {l_fAlong * l_fW, 0, l_fD + l_fOut}};
        m_vSeaThings.push_back({f_Choose(m_pLook->m_vSea, l_fnR(l_iK, -3, SaltSea)), l_arrAt[l_iK % 4] - glm::vec3(0.0f, l_fDrop, 0.0f), l_fnR(l_iK, -4, SaltSea) * 360.0f, 0.8f + 0.5f * l_fnR(l_iK, -5, SaltSea)});
    }
}

void cFloorScenery::f_AddToRow(nlohmann::json& l_jFloor, nlohmann::json& l_jProps) const {
    if (!m_pLook) return;
    auto l_fnVec = [](const glm::vec3& l_v3V) { return nlohmann::json::array({l_v3V.x, l_v3V.y, l_v3V.z}); };
    auto l_fnLiquid = [&](const std::string& l_strName) {
        const auto l_itL = m_mapLiquids.find(l_strName);
        nlohmann::json l_jL = l_itL == m_mapLiquids.end() ? nlohmann::json() : nlohmann::json::parse(l_itL->second);
        if (l_jL.is_object() && !l_jL.contains(field::g_pszLiquidColor)) l_jL[field::g_pszLiquidColor] = m_strLiquidColor;   // (it may have pictures of its own)
        if (l_jL.is_object() && !l_jL.contains(field::g_pszLiquidNormal)) l_jL[field::g_pszLiquidNormal] = m_strLiquidNormal;
        return l_jL;
    };
    auto l_fnScatter = [&](const std::vector<sPlaced>& l_vP) {
        nlohmann::json l_jS = nlohmann::json::object();
        for (const sPlaced& l_oP : l_vP) l_jS[l_oP.m_strPiece].push_back({l_oP.m_v3At.x, l_oP.m_v3At.y, l_oP.m_v3At.z, l_oP.m_fTurn, l_oP.m_fScale});
        return l_jS;
    };
    std::vector<std::string> l_vRows = m_vRows;   // a nook is open ground to the floor's model
    for (const sNook& l_oN : m_vNooks) l_vRows[(size_t)l_oN.m_v2Cell.y][(size_t)l_oN.m_v2Cell.x] = '.';
    l_jFloor[field::g_pszWalls] = l_vRows;
    nlohmann::json l_jColors = nlohmann::json::array();
    for (const glm::vec3& l_v3C : m_pLook->m_vPatches) l_jColors.push_back(l_fnVec(l_v3C));
    sPalette l_oPal;
    if (!m_pLook->m_vPalettes.empty()) l_oPal = m_pLook->m_vPalettes[f_TileHash(m_uSeed, 0, 0, SaltPalette) % m_pLook->m_vPalettes.size()];
    const bool l_bShore = f_Shore(), l_bSea = l_bShore || (!m_bSmooth && m_mapLiquids.count(m_pLook->m_strSea) > 0);
    l_jFloor[field::g_pszRelief] = {{field::g_pszLevels, m_vLevels}, {field::g_pszTints, m_vTints}, {field::g_pszTall, m_vTall}, {field::g_pszPatches, l_jColors},
                                    {field::g_pszPools, -m_fWaterDrop}, {field::g_pszRaised, m_fRaise}, {field::g_pszNookRaise, m_fNookRaise},
                                    {field::g_pszSkirt, l_bSea && !l_bShore ? m_fSeaDrop + 0.25f : 0.0f}, {field::g_pszGround, l_fnVec(l_oPal.m_v3Ground)},
                                    {field::g_pszWall, l_fnVec(l_oPal.m_v3Wall)}, {field::g_pszLiquid, l_fnLiquid(m_pLook->m_strLiquid)}};
    if (l_bShore) l_jFloor[field::g_pszRelief][field::g_pszShoreDrop] = m_pLook->m_fShoreDrop;
    if (!m_vThings.empty() && !m_strModel.empty()) l_jProps.push_back({{field::g_pszModel, m_strModel}, {field::g_pszScatter, l_fnScatter(m_vThings)}});
    if (!l_bSea) return;
    l_jProps.push_back({{field::g_pszSea, {{field::g_pszW, m_iW}, {field::g_pszH, m_iH}, {field::g_pszSeaDrop, l_bShore ? m_pLook->m_fShoreDrop : m_fSeaDrop}, {field::g_pszSeaWidth, m_fSeaWidth},
                                           {field::g_pszLiquid, l_fnLiquid(m_pLook->m_strSea)}}}});
    if (l_bShore) l_jProps.back()[field::g_pszSea][field::g_pszWalls] = l_vRows;   // it goes in between the ground too, under the fog
    if (!m_vSeaThings.empty() && !m_strModel.empty()) l_jProps.push_back({{field::g_pszModel, m_strModel}, {field::g_pszScatter, l_fnScatter(m_vSeaThings)}, {field::g_pszAfloat, true}});
}

// ---- where things stand ----

char cFloorScenery::f_LevelAt(int l_iX, int l_iY) const { return l_iX >= 0 && l_iY >= 0 && l_iX < m_iW && l_iY < m_iH ? m_vLevels[(size_t)l_iY][(size_t)l_iX] : '.'; }

float cFloorScenery::f_LevelHeight(char l_cL, bool l_bSurface) const {
    return l_cL == 'p' ? (l_bSurface ? -m_fWaterDrop : -m_fPoolDepth) : l_cL == 'r' ? m_fRaise : l_cL == 'n' ? m_fNookRaise : 0.0f;
}

// A tile's height; within g_fStepEase of its edge it eases to half way to the open tile beyond (so it meets that one's).
float cFloorScenery::f_HeightAt(float l_fX, float l_fZ, bool l_bSurface) const {
    if (!m_pLook) return 0.0f;
    const int l_iX = (int)std::floor(l_fX), l_iY = (int)std::floor(l_fZ);
    const float l_fHere = f_LevelHeight(f_LevelAt(l_iX, l_iY), l_bSurface);
    float l_fOut = l_fHere;
    auto l_fnEase = [&](float l_fToEdge, int l_iNx, int l_iNy) {
        if (l_fToEdge >= g_fStepEase || f_Wall(l_iNx, l_iNy)) return;
        const float l_fT = 1.0f - l_fToEdge / g_fStepEase;
        l_fOut += (f_LevelHeight(f_LevelAt(l_iNx, l_iNy), l_bSurface) - l_fHere) * 0.5f * l_fT * l_fT * (3.0f - 2.0f * l_fT);
    };
    const float l_fU = l_fX - (float)l_iX, l_fV = l_fZ - (float)l_iY;
    if (l_fU < 0.5f) l_fnEase(l_fU, l_iX - 1, l_iY); else l_fnEase(1.0f - l_fU, l_iX + 1, l_iY);
    if (l_fV < 0.5f) l_fnEase(l_fV, l_iX, l_iY - 1); else l_fnEase(1.0f - l_fV, l_iX, l_iY + 1);
    return l_fOut;
}

float cFloorScenery::f_GroundAt(float l_fX, float l_fZ) const { return f_HeightAt(l_fX, l_fZ, false); }
float cFloorScenery::f_SurfaceAt(float l_fX, float l_fZ) const { return f_HeightAt(l_fX, l_fZ, true); }

const sNook* cFloorScenery::f_NookAt(int l_iX, int l_iY) const {
    for (const sNook& l_oN : m_vNooks) if (l_oN.m_v2Cell == glm::ivec2(l_iX, l_iY)) return &l_oN;
    return nullptr;
}

const sNookKind* cFloorScenery::f_NookKind(const std::string& l_strPiece) const {
    const auto l_itK = m_mapNookKinds.find(l_strPiece);
    return l_itK == m_mapNookKinds.end() ? nullptr : &l_itK->second;
}

glm::vec3 cFloorScenery::f_BoxColor(const std::string& l_strItem) const {
    const auto l_itWhole = m_mapBoxColors.find(l_strItem);
    if (l_itWhole != m_mapBoxColors.end()) return l_itWhole->second;
    size_t l_nBest = 0;
    glm::vec3 l_v3Out(0.8f);
    if (const auto l_itOther = m_mapBoxColors.find(field::g_pszOther); l_itOther != m_mapBoxColors.end()) l_v3Out = l_itOther->second;
    for (const auto& [l_strKey, l_v3C] : m_mapBoxColors)
        if (l_strKey.size() > l_nBest && l_strItem.compare(0, l_strKey.size(), l_strKey) == 0) { l_nBest = l_strKey.size(); l_v3Out = l_v3C; }
    return l_v3Out;
}

}  // namespace toms
