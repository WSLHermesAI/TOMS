// floor_relief.cpp -- see floor_relief.h.
#include "floor_relief.h"

#include "field_keys.h"    // toms::field: every data field by its constant
#include "floor_boards.h"
#include "floor_shore.h"
#include "gltf_model.h"
#include "names/real_names.h"

#include <glm/gtc/matrix_transform.hpp>
#include <json.hpp>

#include <algorithm>
#include <cmath>

namespace toms::next {
namespace {

glm::vec3 f_ReadVec3(const nlohmann::json& l_jJ, const char* l_pszKey, const glm::vec3& l_v3Default) {
    const auto l_itV = l_jJ.find(l_pszKey);
    if (l_itV == l_jJ.end() || !l_itV->is_array() || l_itV->size() < 3) return l_v3Default;
    return {(*l_itV)[0].get<float>(), (*l_itV)[1].get<float>(), (*l_itV)[2].get<float>()};
}

char f_At(const std::vector<std::string>& l_vRows, int l_iX, int l_iZ, char l_cElse) {
    return l_iZ >= 0 && l_iZ < (int)l_vRows.size() && l_iX >= 0 && l_iX < (int)l_vRows[(size_t)l_iZ].size() ? l_vRows[(size_t)l_iZ][(size_t)l_iX] : l_cElse;
}

// An upright face on the side (dx, dz) of a tile, from y0 up to y1, facing that way; its picture as the walls' (a metre a repeat)
void f_Upright(sPart& l_oPart, int l_iX, int l_iZ, int l_iDx, int l_iDz, float l_fY0, float l_fY1, bool l_bOutward = true) {
    const float l_fCx = (float)l_iX + 0.5f + 0.5f * (float)l_iDx, l_fCz = (float)l_iZ + 0.5f + 0.5f * (float)l_iDz;
    const glm::vec3 l_v3Along(l_iDx == 0 ? 0.5f : 0.0f, 0.0f, l_iDx == 0 ? 0.0f : 0.5f), l_v3A = glm::vec3(l_fCx, 0.0f, l_fCz) - l_v3Along, l_v3B = glm::vec3(l_fCx, 0.0f, l_fCz) + l_v3Along;
    const float l_fU = l_iDx == 0 ? l_v3A.x : l_v3A.z;
    glm::vec3 l_arrP[4] = {l_v3A + glm::vec3(0, l_fY0, 0), l_v3B + glm::vec3(0, l_fY0, 0), l_v3B + glm::vec3(0, l_fY1, 0), l_v3A + glm::vec3(0, l_fY1, 0)};
    glm::vec2 l_arrUv[4] = {{l_fU, -l_fY0}, {l_fU + 1.0f, -l_fY0}, {l_fU + 1.0f, -l_fY1}, {l_fU, -l_fY1}};
    const glm::vec3 l_v3N = glm::vec3((float)l_iDx, 0.0f, (float)l_iDz) * (l_bOutward ? 1.0f : -1.0f);
    l_oPart.f_Quad(l_arrP, l_v3N, glm::vec3(l_v3Along * 2.0f), l_arrUv);
}

void f_Flat(sPart& l_oPart, const glm::vec4& l_v4Rect, float l_fY, float l_fRepeat, const glm::vec3 l_arrColor[4]) {   // x0, z0, x1, z1
    const glm::vec2 l_arrAt[4] = {{l_v4Rect.x, l_v4Rect.y}, {l_v4Rect.z, l_v4Rect.y}, {l_v4Rect.z, l_v4Rect.w}, {l_v4Rect.x, l_v4Rect.w}};
    uint32_t l_arrU[4];
    for (int l_iK = 0; l_iK < 4; l_iK++) l_arrU[l_iK] = l_oPart.f_Point({l_arrAt[l_iK].x, l_fY, l_arrAt[l_iK].y}, {0, 1, 0}, {1, 0, 0}, l_arrAt[l_iK] / l_fRepeat, l_arrColor[l_iK]);
    l_oPart.f_Triangle(l_arrU[0], l_arrU[1], l_arrU[2], {0, 1, 0});
    l_oPart.f_Triangle(l_arrU[0], l_arrU[2], l_arrU[3], {0, 1, 0});
}

// A pool's tile, 4 x 4: lighter toward its shore (the nearest tile round it that is no pool)
void f_PoolTile(const sFloorRelief& l_oR, int l_iX, int l_iZ, sPart& l_oPart) {
    auto l_fnColor = [&](const glm::vec2& l_v2P) {
        float l_fD = 1.0f;
        for (int l_iK = 0; l_iK < 9; l_iK++) {
            const int l_iNx = l_iX + l_iK % 3 - 1, l_iNz = l_iZ + l_iK / 3 - 1;
            if (f_At(l_oR.m_vLevels, l_iNx, l_iNz, '.') == 'p') continue;
            const glm::vec2 l_v2Near(std::clamp(l_v2P.x, (float)l_iNx, (float)l_iNx + 1.0f), std::clamp(l_v2P.y, (float)l_iNz, (float)l_iNz + 1.0f));
            l_fD = std::min(l_fD, glm::length(l_v2P - l_v2Near));
        }
        return glm::mix(l_oR.m_oLiquid.m_v3Shore, l_oR.m_oLiquid.m_v3Color, glm::smoothstep(0.0f, 0.42f, l_fD));
    };
    const int l_iN = 4;
    const float l_fS = 1.0f / (float)l_iN;
    for (int l_iB = 0; l_iB < l_iN; l_iB++)
        for (int l_iA = 0; l_iA < l_iN; l_iA++) {
            const glm::vec4 l_v4R((float)l_iX + (float)l_iA * l_fS, (float)l_iZ + (float)l_iB * l_fS, (float)l_iX + (float)(l_iA + 1) * l_fS, (float)l_iZ + (float)(l_iB + 1) * l_fS);
            const glm::vec3 l_arrC[4] = {l_fnColor({l_v4R.x, l_v4R.y}), l_fnColor({l_v4R.z, l_v4R.y}), l_fnColor({l_v4R.z, l_v4R.w}), l_fnColor({l_v4R.x, l_v4R.w})};
            f_Flat(l_oPart, l_v4R, l_oR.m_fWaterY, l_oR.m_oLiquid.m_fRepeat, l_arrC);
        }
}

}  // namespace

sLiquid f_ReadLiquid(const nlohmann::json& l_jL) {
    sLiquid l_oL;
    if (!l_jL.is_object()) return l_oL;
    l_oL.m_strColorFile = l_jL.value(toms::field::g_pszLiquidColor, std::string());
    l_oL.m_strNormalFile = l_jL.value(toms::field::g_pszLiquidNormal, std::string());
    l_oL.m_strRoughFile = l_jL.value(toms::field::g_pszLiquidRough, std::string());
    l_oL.m_bOn = !l_oL.m_strColorFile.empty() && !l_oL.m_strNormalFile.empty();
    l_oL.m_v3Color = f_ReadVec3(l_jL, toms::field::g_pszColor, l_oL.m_v3Color);
    l_oL.m_v3Shore = f_ReadVec3(l_jL, toms::field::g_pszShore, l_oL.m_v3Shore);
    l_oL.m_v3Glow = f_ReadVec3(l_jL, toms::field::g_pszGlow, l_oL.m_v3Glow);
    l_oL.m_fRepeat = std::max(0.1f, l_jL.value(toms::field::g_pszRepeat, l_oL.m_fRepeat));
    l_oL.m_fRoughness = l_jL.value(toms::field::g_pszRoughness, l_oL.m_fRoughness);
    const auto l_itF = l_jL.find(toms::field::g_pszFlow);
    if (l_itF != l_jL.end() && l_itF->is_array() && l_itF->size() >= 2) l_oL.m_v2Flow = {(*l_itF)[0].get<float>(), (*l_itF)[1].get<float>()};
    return l_oL;
}

static sRockLook f_ReadRock(const nlohmann::json& l_jR, const char* l_pszField) {
    sRockLook l_oL;
    if (const auto l_itL = l_jR.find(l_pszField); l_itL != l_jR.end() && l_itL->is_object()) {
        l_oL.m_strColorFile = l_itL->value(toms::field::g_pszColor, std::string());
        l_oL.m_strNormalFile = l_itL->value(toms::field::g_pszNormal, std::string());
        l_oL.m_strRoughFile = l_itL->value(toms::field::g_pszRoughFile, std::string());
    }
    return l_oL;
}

sFloorRelief f_ReadRelief(const nlohmann::json& l_jR) {
    sFloorRelief l_oR;
    if (!l_jR.is_object()) return l_oR;
    l_oR.m_bOn = true;
    const std::vector<std::string> l_vNone;
    l_oR.m_vLevels = l_jR.value(toms::field::g_pszLevels, l_vNone);
    l_oR.m_vTints = l_jR.value(toms::field::g_pszTints, l_vNone);
    l_oR.m_vTall = l_jR.value(toms::field::g_pszTall, l_vNone);
    if (const auto l_itP = l_jR.find(toms::field::g_pszPatches); l_itP != l_jR.end() && l_itP->is_array())
        for (const auto& l_jC : *l_itP) if (l_jC.is_array() && l_jC.size() >= 3) l_oR.m_vPatches.push_back({l_jC[0].get<float>(), l_jC[1].get<float>(), l_jC[2].get<float>()});
    l_oR.m_fWaterY = l_jR.value(toms::field::g_pszPools, l_oR.m_fWaterY);
    l_oR.m_fRaiseY = l_jR.value(toms::field::g_pszRaised, l_oR.m_fRaiseY);
    l_oR.m_fNookY = l_jR.value(toms::field::g_pszNookRaise, l_oR.m_fNookY);
    l_oR.m_fSkirt = l_jR.value(toms::field::g_pszSkirt, l_oR.m_fSkirt);
    l_oR.m_fShoreDrop = l_jR.value(toms::field::g_pszShoreDrop, l_oR.m_fShoreDrop);
    l_oR.m_v3Ground = f_ReadVec3(l_jR, toms::field::g_pszGround, l_oR.m_v3Ground);
    l_oR.m_v3Wall = f_ReadVec3(l_jR, toms::field::g_pszWall, l_oR.m_v3Wall);
    if (const auto l_itL = l_jR.find(toms::field::g_pszLiquid); l_itL != l_jR.end()) l_oR.m_oLiquid = f_ReadLiquid(*l_itL);
    l_oR.m_oRock = f_ReadRock(l_jR, toms::field::g_pszRock);
    l_oR.m_oSideRock = f_ReadRock(l_jR, toms::field::g_pszSideRock);
    if (l_oR.m_oRock.f_On()) l_oR.m_fJagged = std::clamp(l_jR.value(toms::field::g_pszRock, nlohmann::json::object()).value(toms::field::g_pszJagged, 0.0f), 0.0f, 0.3f);
    if (const auto l_itB = l_jR.find(toms::field::g_pszBoards); l_itB != l_jR.end() && l_itB->is_object()) {
        sBoardLook& l_oB = l_oR.m_oBoards;
        l_oB.m_strColorFile = l_itB->value(toms::field::g_pszColor, std::string());
        l_oB.m_strNormalFile = l_itB->value(toms::field::g_pszNormal, std::string());
        l_oB.m_strRoughFile = l_itB->value(toms::field::g_pszRoughFile, std::string());
        l_oB.m_iPlanks = std::max(1, l_itB->value(toms::field::g_pszPlanks, l_oB.m_iPlanks));
        l_oB.m_iMossy = std::clamp(l_itB->value(toms::field::g_pszMossy, 0), 0, l_oB.m_iPlanks - 1);
        l_oB.m_iAcross = std::clamp(l_itB->value(toms::field::g_pszAcross, l_oB.m_iAcross), 1, 20);
        l_oB.m_fPlankLong = std::max(0.1f, l_itB->value(toms::field::g_pszPlankLong, l_oB.m_fPlankLong));
        l_oB.m_bOn = !l_oB.m_strColorFile.empty() && !l_oB.m_strNormalFile.empty() && !l_oB.m_strRoughFile.empty();
    }
    return l_oR;
}

void f_AddRelief(const std::vector<std::string>& l_vWalls, const sFloorRelief& l_oR, float l_fWallHeight, float l_fGroundRepeat, bool l_bSmoothWalls, sReliefParts l_oOut) {
    const int l_iH = (int)l_vWalls.size();
    int l_iW = 0;
    for (const std::string& l_strRow : l_vWalls) l_iW = std::max(l_iW, (int)l_strRow.size());
    if (l_oR.m_oBoards.m_bOn && !l_bSmoothWalls) {   // (docs/engine/34: all of it in boards, but the water)
        for (int l_iZ = 0; l_iZ < l_iH; l_iZ++)
            for (int l_iX = 0; l_iX < l_iW; l_iX++)
                if (l_oR.m_oLiquid.m_bOn && f_At(l_vWalls, l_iX, l_iZ, '#') != '#' && f_At(l_oR.m_vLevels, l_iX, l_iZ, '.') == 'p') f_PoolTile(l_oR, l_iX, l_iZ, l_oOut.m_oLiquid);
        f_AddBoards(l_vWalls, l_oR, l_fWallHeight, {l_oOut.m_oGround, l_oOut.m_oSide});
        return;
    }
    static const int l_arrWay[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
    auto l_fnWall = [&](int l_iX, int l_iZ) { return f_At(l_vWalls, l_iX, l_iZ, '#') == '#'; };
    auto l_fnPool = [&](int l_iX, int l_iZ) { return l_oR.m_oLiquid.m_bOn && f_At(l_oR.m_vLevels, l_iX, l_iZ, '.') == 'p'; };
    auto l_fnLevel = [&](int l_iX, int l_iZ) {   // where its ground is (a wall, the stairs: 0)
        const char l_cL = l_fnWall(l_iX, l_iZ) ? '.' : f_At(l_oR.m_vLevels, l_iX, l_iZ, '.');
        return l_cL == 'p' && l_oR.m_oLiquid.m_bOn ? l_oR.m_fWaterY - 0.12f : l_cL == 'r' ? l_oR.m_fRaiseY : l_cL == 'n' ? l_oR.m_fNookY : 0.0f;   // (a bank goes on under the water)
    };
    auto l_fnTop = [&](int l_iX, int l_iZ) { return l_fnWall(l_iX, l_iZ) ? l_fWallHeight + (float)(f_At(l_oR.m_vTall, l_iX, l_iZ, '0') - '0') * 0.1f : 0.0f; };
    const bool l_bShore = l_oR.m_fShoreDrop > 0.0f;
    if (l_bShore) f_AddShore(l_vWalls, l_oR, l_fGroundRepeat, l_oOut.m_oGround, l_oOut.m_oSide);
    for (int l_iZ = 0; l_iZ < l_iH; l_iZ++)
        for (int l_iX = 0; l_iX < l_iW; l_iX++) {
            const char l_cC = f_At(l_vWalls, l_iX, l_iZ, '#');
            if (l_bShore && f_OnShore(l_vWalls, l_iX, l_iZ)) continue;
            const glm::vec4 l_v4Rect((float)l_iX, (float)l_iZ, (float)l_iX + 1.0f, (float)l_iZ + 1.0f);
            for (const auto& l_arrW : l_arrWay) {   // under the floor's edge, down into the sea
                const int l_iNx = l_iX + l_arrW[0], l_iNz = l_iZ + l_arrW[1];
                if (l_oR.m_fSkirt > 0.0f && (l_iNx < 0 || l_iNz < 0 || l_iNx >= l_iW || l_iNz >= l_iH)) f_Upright(l_oOut.m_oSide, l_iX, l_iZ, l_arrW[0], l_arrW[1], -l_oR.m_fSkirt, 0.0f);
            }
            if (l_cC == '#') {
                const float l_fTop = l_fnTop(l_iX, l_iZ);
                if (l_bSmoothWalls) {   // a smooth wall leaves part of the wall tiles beside it bare
                    bool l_bBeside = false;
                    for (int l_iK = 0; l_iK < 9; l_iK++) l_bBeside = l_bBeside || !l_fnWall(l_iX + l_iK % 3 - 1, l_iZ + l_iK / 3 - 1);
                    const glm::vec3 l_arrC[4] = {glm::vec3(1.0f), glm::vec3(1.0f), glm::vec3(1.0f), glm::vec3(1.0f)};
                    if (l_bBeside) f_Flat(l_oOut.m_oGround, l_v4Rect, 0.0f, l_fGroundRepeat, l_arrC);
                } else if (l_fTop > l_fWallHeight) {   // the taller ones: from the walls' top up, over the block that is there
                    const float l_fS = 0.9f + 0.1f * (float)((l_iX * 7 + l_iZ * 13) % 3);   // (each block its own shade)
                    const glm::vec3 l_arrC[4] = {glm::vec3(l_fS), glm::vec3(l_fS), glm::vec3(l_fS), glm::vec3(l_fS)};
                    f_Flat(l_oOut.m_oTop, l_v4Rect, l_fTop, 1.0f, l_arrC);
                    for (const auto& l_arrW : l_arrWay) {
                        const float l_fFrom = std::max(l_fWallHeight, l_fnTop(l_iX + l_arrW[0], l_iZ + l_arrW[1]));
                        if (l_fFrom < l_fTop) f_Upright(l_oOut.m_oSide, l_iX, l_iZ, l_arrW[0], l_arrW[1], l_fFrom, l_fTop);
                    }
                }
                continue;
            }
            if (l_cC == 'D') continue;   // (its pit)
            const float l_fY = l_fnLevel(l_iX, l_iZ);
            if (l_fnPool(l_iX, l_iZ)) f_PoolTile(l_oR, l_iX, l_iZ, l_oOut.m_oLiquid);
            else {
                const int l_iTint = f_At(l_oR.m_vTints, l_iX, l_iZ, '0') - '1';
                const glm::vec3 l_v3C = l_iTint >= 0 && l_iTint < (int)l_oR.m_vPatches.size() ? l_oR.m_vPatches[(size_t)l_iTint] : glm::vec3(1.0f);
                const glm::vec3 l_arrC[4] = {l_v3C, l_v3C, l_v3C, l_v3C};
                f_Flat(l_oOut.m_oGround, l_v4Rect, l_fY, l_fGroundRepeat, l_arrC);
            }
            for (const auto& l_arrW : l_arrWay) {   // the step up from a lower tile (a pool's bank), facing it
                const float l_fN = l_fnLevel(l_iX + l_arrW[0], l_iZ + l_arrW[1]);
                if (l_fN > l_fY) f_Upright(l_oOut.m_oSide, l_iX, l_iZ, l_arrW[0], l_arrW[1], l_fY, l_fN, false);
            }
        }
}

std::string f_MakeSeaGlb(int l_iW, int l_iH, float l_fDrop, float l_fWidth, const sLiquid& l_oL, const std::vector<std::string>& l_vRows) {
    sPart l_oSea;
    if (!l_vRows.empty()) f_AddInnerSea(l_vRows, l_fDrop, l_oL, l_oSea);
    const glm::vec3 l_v3Shore = l_vRows.empty() ? l_oL.m_v3Shore : l_oL.m_v3Color;   // (its shore is inside then)
    // rings: the shore's light goes into the sea's colour within a metre and a half
    const float l_arrOut[5] = {0.0f, 0.22f, 0.8f, 2.4f, std::max(3.0f, l_fWidth)}, l_arrLight[5] = {1.0f, 0.75f, 0.22f, 0.0f, 0.0f};
    for (int l_iK = 0; l_iK < 4; l_iK++) {
        const float l_fA = l_arrOut[l_iK], l_fB = l_arrOut[l_iK + 1], l_fW = (float)l_iW, l_fD = (float)l_iH;
        const glm::vec3 l_v3In = glm::mix(l_oL.m_v3Color, l_v3Shore, l_arrLight[l_iK]), l_v3Out = glm::mix(l_oL.m_v3Color, l_v3Shore, l_arrLight[l_iK + 1]);
        // four sides, their corners cut on the diagonal: inner corner, inner corner, outer, outer
        const glm::vec2 l_arrIn[4] = {{-l_fA, -l_fA}, {l_fW + l_fA, -l_fA}, {l_fW + l_fA, l_fD + l_fA}, {-l_fA, l_fD + l_fA}};
        const glm::vec2 l_arrOutC[4] = {{-l_fB, -l_fB}, {l_fW + l_fB, -l_fB}, {l_fW + l_fB, l_fD + l_fB}, {-l_fB, l_fD + l_fB}};
        for (int l_iS = 0; l_iS < 4; l_iS++) {
            const int l_iT = (l_iS + 1) % 4;
            uint32_t l_arrU[4];
            const glm::vec2 l_arrP[4] = {l_arrIn[l_iS], l_arrIn[l_iT], l_arrOutC[l_iT], l_arrOutC[l_iS]};
            for (int l_iP = 0; l_iP < 4; l_iP++)
                l_arrU[l_iP] = l_oSea.f_Point({l_arrP[l_iP].x, -l_fDrop, l_arrP[l_iP].y}, {0, 1, 0}, {1, 0, 0}, l_arrP[l_iP] / l_oL.m_fRepeat, l_iP < 2 ? l_v3In : l_v3Out);
            l_oSea.f_Triangle(l_arrU[0], l_arrU[1], l_arrU[2], {0, 1, 0});
            l_oSea.f_Triangle(l_arrU[0], l_arrU[2], l_arrU[3], {0, 1, 0});
        }
    }
    return f_WriteGlb({{&l_oSea, g_pszLiquidMaterial, l_oL.m_strColorFile, l_oL.m_strNormalFile, glm::vec3(1.0f), l_oL.m_v3Glow, l_oL.m_fRoughness, 0, l_oL.m_strRoughFile}}, {toms::field::g_pszSea});
}

bool f_Scatter(gltf::sModel& l_oM, gltf::cPose& l_oPose, const nlohmann::json& l_jPlaces, std::string& l_strError) {
    if (!l_jPlaces.is_object() || l_oM.m_vScenes.empty()) return false;
    size_t l_nFound = 0;
    for (const int l_iN : l_oM.m_vScenes[(size_t)std::max(0, l_oM.m_iScene)].m_vRoots) {
        gltf::sNode& l_oN = l_oM.m_vNodes[(size_t)l_iN];
        const auto l_itP = l_jPlaces.find(l_oN.m_strName);
        const bool l_bThis = l_itP != l_jPlaces.end() && l_itP->is_array() && !l_itP->empty();
        l_oPose.f_SetLocal(l_iN, glm::vec3(0.0f), l_oPose.f_Rotation(l_iN), glm::vec3(l_bThis ? 1.0f : 0.0f));
        l_oN.m_vInstances.clear();
        if (!l_bThis) continue;
        l_nFound++;
        for (const auto& l_jP : *l_itP) {
            if (!l_jP.is_array() || l_jP.size() < 5) continue;
            const glm::mat4 l_mat4At = glm::rotate(glm::translate(glm::mat4(1.0f), glm::vec3(l_jP[0].get<float>(), l_jP[1].get<float>(), l_jP[2].get<float>())),
                                                   glm::radians(l_jP[3].get<float>()), glm::vec3(0.0f, 1.0f, 0.0f));
            l_oN.m_vInstances.push_back(glm::scale(l_mat4At, glm::vec3(l_jP[4].get<float>())));
        }
    }
    l_oPose.f_UpdateWorld();
    if (l_nFound == l_jPlaces.size()) return true;
    for (auto l_itP = l_jPlaces.begin(); l_itP != l_jPlaces.end(); ++l_itP) {
        const bool l_bThere = std::any_of(l_oM.m_vNodes.begin(), l_oM.m_vNodes.end(), [&](const gltf::sNode& l_oN) { return l_oN.m_strName == l_itP.key(); });
        if (!l_bThere) { l_strError = "no piece \"" + l_itP.key() + "\""; return false; }
    }
    return true;
}

}  // namespace toms::next
