// ground_mesh.cpp -- see ground_mesh.h.
#include "ground_mesh.h"

#include "field_keys.h"    // toms::field: every data field by its constant
#include "floor_glb.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace toms::next {
namespace {

constexpr float g_fCell = 0.5f;        // metres between two points where one walks
constexpr float g_fWidest = 7.0f;      // ... and at most far out
constexpr float g_fSoft = 1.6f;        // metres over which a road goes over into the grass

glm::vec2 f_ReadVec2(const nlohmann::json& l_jJ, const char* l_pszKey, const glm::vec2& l_v2Else) {
    const auto l_itV = l_jJ.find(l_pszKey);
    return l_itV != l_jJ.end() && l_itV->is_array() && l_itV->size() == 2 ? glm::vec2((*l_itV)[0].get<float>(), (*l_itV)[1].get<float>()) : l_v2Else;
}

float f_Hash(int l_iX, int l_iZ) {
    uint32_t l_uH = (uint32_t)l_iX * 374761393u + (uint32_t)l_iZ * 668265263u;
    l_uH = (l_uH ^ (l_uH >> 13)) * 1274126177u;
    return (float)((l_uH ^ (l_uH >> 16)) & 0xffffu) / 65535.0f;
}

// The lines of the mesh one way: half metres where one walks, wider and wider beyond
std::vector<float> f_Lines(float l_fFrom, float l_fTo, float l_fReach) {
    std::vector<float> l_vOut;
    const float l_fEdge = 4.0f;   // (fine a little further than he can go)
    for (float l_fStep = g_fCell * 1.4f, l_fAt = l_fFrom - l_fEdge; l_fAt > l_fFrom - l_fReach; l_fStep = std::min(g_fWidest, l_fStep * 1.4f)) l_vOut.push_back(l_fAt -= l_fStep);
    std::reverse(l_vOut.begin(), l_vOut.end());
    for (float l_fAt = l_fFrom - l_fEdge; l_fAt < l_fTo + l_fEdge + 0.01f; l_fAt += g_fCell) l_vOut.push_back(l_fAt);
    for (float l_fStep = g_fCell * 1.4f, l_fAt = l_vOut.back(); l_fAt < l_fTo + l_fReach; l_fStep = std::min(g_fWidest, l_fStep * 1.4f)) l_vOut.push_back(l_fAt += l_fStep);
    return l_vOut;
}

}  // namespace

float f_SoftNoise(const glm::vec2& l_v2At) {
    const glm::vec2 l_v2Cell = glm::floor(l_v2At), l_v2In = l_v2At - l_v2Cell, l_v2S = l_v2In * l_v2In * (3.0f - 2.0f * l_v2In);
    const int l_iX = (int)l_v2Cell.x, l_iZ = (int)l_v2Cell.y;
    return glm::mix(glm::mix(f_Hash(l_iX, l_iZ), f_Hash(l_iX + 1, l_iZ), l_v2S.x), glm::mix(f_Hash(l_iX, l_iZ + 1), f_Hash(l_iX + 1, l_iZ + 1), l_v2S.x), l_v2S.y);
}

void cGroundPlan::f_Read(const nlohmann::json& l_jT) {
    m_strGrass = l_jT.value(toms::field::g_pszGrass, std::string());
    m_strEarth = l_jT.value(toms::field::g_pszEarth, std::string());
    m_strPaving = l_jT.value(toms::field::g_pszPaving, std::string());
    m_strBumps = l_jT.value(toms::field::g_pszBumps, std::string());
    m_fRepeat = std::max(0.1f, l_jT.value(toms::field::g_pszRepeat, m_fRepeat));
    m_fReach = l_jT.value(toms::field::g_pszReach, m_fReach);
    m_fBump = l_jT.value(toms::field::g_pszBump, m_fBump);
    m_fHills = l_jT.value(toms::field::g_pszHills, m_fHills);
    m_fPeaks = l_jT.value(toms::field::g_pszPeaks, m_fPeaks);
    m_v2From = f_ReadVec2(l_jT, toms::field::g_pszFrom, m_v2From);
    m_v2To = f_ReadVec2(l_jT, toms::field::g_pszTo, m_v2To);
    const nlohmann::json l_jPlaces = l_jT.value(toms::field::g_pszGround, nlohmann::json::array());
    for (const nlohmann::json& l_jP : l_jPlaces) {
        sPlace l_oP;
        l_oP.m_v2Half = f_ReadVec2(l_jP, toms::field::g_pszSize, glm::vec2(0.0f)) * 0.5f;
        l_oP.m_v2Mid = f_ReadVec2(l_jP, toms::field::g_pszAt, glm::vec2(0.0f)) + l_oP.m_v2Half;   // (a rectangle's corner, a round one's middle)
        l_oP.m_fRadius = l_jP.value(toms::field::g_pszRadius, 0.0f);
        l_oP.m_bPaved = l_jP.value(toms::field::g_pszKind, std::string()) == toms::field::g_pszPaving;
        m_vPlaces.push_back(l_oP);
    }
    const nlohmann::json l_jBlocks = l_jT.value(toms::field::g_pszBlocks, nlohmann::json::array()), l_jRound = l_jT.value(toms::field::g_pszRound, nlohmann::json::array());
    for (const nlohmann::json& l_jB : l_jBlocks) m_vBlocks.push_back({l_jB[0].get<float>(), l_jB[1].get<float>(), l_jB[2].get<float>(), l_jB[3].get<float>()});
    for (const nlohmann::json& l_jR : l_jRound) m_vRound.push_back({l_jR[0].get<float>(), l_jR[1].get<float>(), l_jR[2].get<float>()});
}

float cGroundPlan::f_From(const sPlace& l_oP, const glm::vec2& l_v2At) {
    const glm::vec2 l_v2Off = glm::abs(l_v2At - l_oP.m_v2Mid);
    if (l_oP.m_fRadius > 0.0f) return glm::length(l_v2Off) - l_oP.m_fRadius;
    const float l_fRound = std::min(0.7f, std::min(l_oP.m_v2Half.x, l_oP.m_v2Half.y));   // (its corners round)
    const glm::vec2 l_v2D = l_v2Off - l_oP.m_v2Half + l_fRound;
    return glm::length(glm::max(l_v2D, glm::vec2(0.0f))) + std::min(std::max(l_v2D.x, l_v2D.y), 0.0f) - l_fRound;
}

float cGroundPlan::f_FromWall(const glm::vec2& l_v2At) const {
    float l_fNear = 1e9f;
    for (const glm::vec4& l_v4B : m_vBlocks) l_fNear = std::min(l_fNear, glm::length(glm::max(glm::max(glm::vec2(l_v4B) - l_v2At, l_v2At - glm::vec2(l_v4B.z, l_v4B.w)), glm::vec2(0.0f))));
    for (const glm::vec3& l_v3R : m_vRound) l_fNear = std::min(l_fNear, std::max(0.0f, glm::length(l_v2At - glm::vec2(l_v3R)) - l_v3R.z));
    return l_fNear;
}

glm::vec3 cGroundPlan::f_Kinds(const glm::vec2& l_v2At) const {
    // the edges wander: a trodden path's more, laid stones' hardly
    const float l_fWander = f_SoftNoise(l_v2At * 0.8f) + 0.5f * f_SoftNoise(l_v2At * 1.9f + 31.0f) - 0.75f;
    float l_fPaved = 0.0f, l_fEarth = 0.0f;
    auto l_fnSoft = [](float l_fOut) { return std::clamp(0.5f - l_fOut / g_fSoft, 0.0f, 1.0f); };
    for (const sPlace& l_oP : m_vPlaces) {
        const float l_fOut = f_From(l_oP, l_v2At);
        if (l_oP.m_bPaved) l_fPaved = std::max(l_fPaved, l_fnSoft(l_fOut + 0.25f * l_fWander));
        l_fEarth = std::max(l_fEarth, l_fnSoft(l_fOut + 0.9f * l_fWander - (l_oP.m_bPaved ? 0.45f : 0.0f)));   // (paving lies in a strip of earth)
    }
    const float l_fWall = f_FromWall(l_v2At);
    l_fEarth = std::max(l_fEarth, 0.62f * std::clamp(1.0f - l_fWall / 0.9f, 0.0f, 1.0f));   // little grows right under a wall
    return {l_fPaved, l_fEarth, 1.0f - 0.38f * std::exp(-l_fWall * 2.2f)};
}

float cGroundPlan::f_Height(const glm::vec2& l_v2At) const {
    const glm::vec3 l_v3K = f_Kinds(l_v2At);
    const float l_fTrodden = std::max(l_v3K.r, l_v3K.g), l_fFree = std::clamp(f_FromWall(l_v2At) / 1.5f, 0.0f, 1.0f);
    float l_fY = m_fBump * (f_SoftNoise(l_v2At * 0.55f + 7.0f) + 0.4f * f_SoftNoise(l_v2At * 1.6f) - 0.35f) * (1.0f - l_fTrodden) * l_fFree + 0.02f * l_v3K.r;
    const float l_fOut = glm::length(glm::max(glm::max(m_v2From - l_v2At, l_v2At - m_v2To), glm::vec2(0.0f)));
    l_fY += glm::smoothstep(4.0f, 60.0f, l_fOut) * m_fHills * (0.35f + 0.9f * f_SoftNoise(l_v2At * 0.045f + 3.0f));
    if (m_fPeaks > 0.0f) {   // mountains round the valley: sharp ridges, foothills before them
        const float l_fRidge = 1.0f - std::fabs(2.0f * f_SoftNoise(l_v2At * 0.021f + 9.0f) - 1.0f), l_fFine = 1.0f - std::fabs(2.0f * f_SoftNoise(l_v2At * 0.057f + 41.0f) - 1.0f);
        const float l_fUp = glm::smoothstep(0.30f, 0.95f, l_fOut / m_fReach);
        l_fY += l_fUp * m_fPeaks * (0.25f + 0.75f * f_SoftNoise(l_v2At * 0.011f + 5.0f)) * (0.30f + 0.70f * l_fRidge + 0.22f * l_fFine);
    }
    return l_fY;
}

std::string cGroundPlan::f_MakeGlb() const {
    const std::vector<float> l_vX = f_Lines(m_v2From.x, m_v2To.x, m_fReach), l_vZ = f_Lines(m_v2From.y, m_v2To.y, m_fReach);
    const size_t l_nW = l_vX.size(), l_nH = l_vZ.size();
    std::vector<float> l_vY(l_nW * l_nH);
    for (size_t l_nZ = 0; l_nZ < l_nH; l_nZ++) for (size_t l_nX = 0; l_nX < l_nW; l_nX++) l_vY[l_nZ * l_nW + l_nX] = f_Height({l_vX[l_nX], l_vZ[l_nZ]});
    sPart l_oGround;
    for (size_t l_nZ = 0; l_nZ < l_nH; l_nZ++)
        for (size_t l_nX = 0; l_nX < l_nW; l_nX++) {
            const size_t l_nL = l_nX > 0 ? l_nX - 1 : 0, l_nR = std::min(l_nX + 1, l_nW - 1), l_nU = l_nZ > 0 ? l_nZ - 1 : 0, l_nD = std::min(l_nZ + 1, l_nH - 1);
            const float l_fDx = (l_vY[l_nZ * l_nW + l_nR] - l_vY[l_nZ * l_nW + l_nL]) / (l_vX[l_nR] - l_vX[l_nL]);
            const float l_fDz = (l_vY[l_nD * l_nW + l_nX] - l_vY[l_nU * l_nW + l_nX]) / (l_vZ[l_nD] - l_vZ[l_nU]);
            const glm::vec2 l_v2At(l_vX[l_nX], l_vZ[l_nZ]);
            l_oGround.f_Point({l_v2At.x, l_vY[l_nZ * l_nW + l_nX], l_v2At.y}, glm::normalize(glm::vec3(-l_fDx, 1.0f, -l_fDz)), glm::normalize(glm::vec3(1.0f, l_fDx, 0.0f)), l_v2At / m_fRepeat, f_Kinds(l_v2At));
        }
    const glm::vec3 l_v3Up(0.0f, 1.0f, 0.0f);
    for (size_t l_nZ = 0; l_nZ + 1 < l_nH; l_nZ++)
        for (size_t l_nX = 0; l_nX + 1 < l_nW; l_nX++) {
            const uint32_t l_uA = (uint32_t)(l_nZ * l_nW + l_nX), l_uB = l_uA + 1, l_uC = l_uA + (uint32_t)l_nW, l_uD = l_uC + 1;
            l_oGround.f_Triangle(l_uA, l_uB, l_uC, l_v3Up);
            l_oGround.f_Triangle(l_uB, l_uD, l_uC, l_v3Up);
        }
    sPartOut l_oOut;
    l_oOut.m_pPart = &l_oGround;
    l_oOut.m_strMaterial = toms::field::g_pszGround;
    l_oOut.m_strColorFile = m_strGrass;
    l_oOut.m_strNormalFile = m_strBumps;
    l_oOut.m_strRoughFile = m_strEarth;       // (the blended ground's two other pictures, in the places its material has free)
    l_oOut.m_strOcclusionFile = m_strPaving;
    l_oOut.m_fRoughness = 0.95f;
    return f_WriteGlb({l_oOut}, {toms::field::g_pszGround});
}

}  // namespace toms::next
