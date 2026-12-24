// mesh_refine.cpp -- see mesh_refine.h.
#include "mesh_refine.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <unordered_map>
#include <utility>

namespace toms::gltf {

namespace {

struct sPlace {   // the points at one place (a texture seam has two or more there)
    glm::vec3 m_v3Normal{0.0f};
    bool m_bHard = false;
};

struct sPosHash {
    size_t operator()(const std::array<float, 3>& l_arrP) const {
        uint32_t l_arrU[3];
        std::memcpy(l_arrU, l_arrP.data(), sizeof l_arrU);
        return (size_t)l_arrU[0] * 73856093u ^ (size_t)l_arrU[1] * 19349663u ^ (size_t)l_arrU[2] * 83492791u;
    }
};

glm::vec3 f_Unit(const glm::vec3& l_v3V, const glm::vec3& l_v3Else) {
    const float l_fLen = glm::length(l_v3V);
    return l_fLen > 1e-12f ? l_v3V / l_fLen : l_v3Else;
}

// Each point's place, and each place's one direction
void f_Weld(const sPrimitive& l_oP, float l_fHardCos, std::vector<uint32_t>& l_vPlaceOf, std::vector<sPlace>& l_vPlaces) {
    std::unordered_map<std::array<float, 3>, uint32_t, sPosHash> l_mapAt;
    l_vPlaceOf.resize(l_oP.m_vPosition.size());
    for (size_t l_nI = 0; l_nI < l_oP.m_vPosition.size(); l_nI++) {
        const glm::vec3 l_v3P = l_oP.m_vPosition[l_nI] + glm::vec3(0.0f);   // (-0 and 0 are one place)
        const auto l_pairIn = l_mapAt.try_emplace({l_v3P.x, l_v3P.y, l_v3P.z}, (uint32_t)l_vPlaces.size());
        if (l_pairIn.second) l_vPlaces.emplace_back();
        l_vPlaceOf[l_nI] = l_pairIn.first->second;
        l_vPlaces[l_vPlaceOf[l_nI]].m_v3Normal += f_Unit(l_oP.m_vNormal[l_nI], glm::vec3(0.0f));
    }
    for (sPlace& l_oS : l_vPlaces) l_oS.m_v3Normal = f_Unit(l_oS.m_v3Normal, glm::vec3(0.0f, 1.0f, 0.0f));
    // hard: a side's own normal is far from the shared one (half the angle between the sides)
    const float l_fHalf = std::sqrt(std::max(0.0f, (1.0f + l_fHardCos) * 0.5f));
    for (size_t l_nI = 0; l_nI < l_oP.m_vPosition.size(); l_nI++) {
        sPlace& l_oS = l_vPlaces[l_vPlaceOf[l_nI]];
        if (glm::dot(f_Unit(l_oP.m_vNormal[l_nI], l_oS.m_v3Normal), l_oS.m_v3Normal) < l_fHalf) l_oS.m_bHard = true;
    }
}

// The four strongest bones of two points together, halved, adding up to one
void f_MixBones(const glm::vec4& l_v4J0, const glm::vec4& l_v4W0, const glm::vec4& l_v4J1, const glm::vec4& l_v4W1, glm::vec4& l_v4J, glm::vec4& l_v4W) {
    std::array<std::pair<float, float>, 8> l_arrB{};   // bone, weight
    int l_iN = 0;
    for (int l_iSide = 0; l_iSide < 2; l_iSide++)
        for (int l_iK = 0; l_iK < 4; l_iK++) {
            const float l_fJ = l_iSide ? l_v4J1[l_iK] : l_v4J0[l_iK], l_fW = l_iSide ? l_v4W1[l_iK] : l_v4W0[l_iK];
            if (l_fW <= 0.0f) continue;
            int l_iAt = 0;
            while (l_iAt < l_iN && l_arrB[(size_t)l_iAt].first != l_fJ) l_iAt++;
            if (l_iAt == l_iN) l_arrB[(size_t)l_iN++] = {l_fJ, 0.0f};
            l_arrB[(size_t)l_iAt].second += l_fW;
        }
    std::sort(l_arrB.begin(), l_arrB.begin() + l_iN, [](const auto& l_pairA, const auto& l_pairB) {
        return l_pairA.second != l_pairB.second ? l_pairA.second > l_pairB.second : l_pairA.first < l_pairB.first;   // (the same on both sides of a seam)
    });
    l_v4J = l_v4W = glm::vec4(0.0f);
    float l_fSum = 0.0f;
    for (int l_iK = 0; l_iK < std::min(l_iN, 4); l_iK++) { l_v4J[l_iK] = l_arrB[(size_t)l_iK].first; l_v4W[l_iK] = l_arrB[(size_t)l_iK].second; l_fSum += l_v4W[l_iK]; }
    if (l_fSum > 0.0f) l_v4W /= l_fSum;
}

// The normal in the middle of an edge (a PN triangle's quadratic normal: it follows an S-shaped edge too)
glm::vec3 f_MiddleNormal(const glm::vec3& l_v3P0, const glm::vec3& l_v3N0, const glm::vec3& l_v3P1, const glm::vec3& l_v3N1) {
    const glm::vec3 l_v3D = l_v3P1 - l_v3P0, l_v3Sum = l_v3N0 + l_v3N1;
    const float l_fDd = glm::dot(l_v3D, l_v3D);
    const glm::vec3 l_v3Mid = l_fDd > 1e-20f ? f_Unit(l_v3Sum - l_v3D * (2.0f * glm::dot(l_v3D, l_v3Sum) / l_fDd), glm::vec3(0.0f)) : glm::vec3(0.0f);
    return f_Unit(l_v3Sum * 0.25f + l_v3Mid * 0.5f, f_Unit(l_v3Sum, l_v3N0));
}

}  // namespace

cMeshRefine::cMeshRefine(int l_iLevels, float l_fHardDegrees) : m_iLevels(std::clamp(l_iLevels, 0, 2)), m_fHardCos(std::cos(glm::radians(l_fHardDegrees))) {}

sPrimitive cMeshRefine::f_Run(const sPrimitive& l_oP) const {
    if (l_oP.m_eTopology != eTopology::Triangles || !l_oP.m_vTargets.empty() || l_oP.m_vPosition.empty() || l_oP.m_vNormal.size() != l_oP.m_vPosition.size()) return l_oP;
    sPrimitive l_oOut = l_oP;
    for (int l_iL = 0; l_iL < m_iLevels; l_iL++) l_oOut = f_Once(l_oOut);
    return l_oOut;
}

sPrimitive cMeshRefine::f_Once(const sPrimitive& l_oP) const {
    std::vector<uint32_t> l_vPlaceOf;
    std::vector<sPlace> l_vPlaces;
    f_Weld(l_oP, m_fHardCos, l_vPlaceOf, l_vPlaces);

    sPrimitive l_oO = l_oP;
    std::unordered_map<uint64_t, uint32_t> l_mapMiddle;   // an edge's new point
    l_mapMiddle.reserve(l_oP.m_vIndices.size());
    const size_t l_nOld = l_oP.m_vPosition.size();
    const auto l_fnMiddle = [&](uint32_t l_uA, uint32_t l_uB) {
        // always from the lower place to the higher one, so both sides of a seam get the very same point
        if (l_vPlaceOf[l_uA] > l_vPlaceOf[l_uB] || (l_vPlaceOf[l_uA] == l_vPlaceOf[l_uB] && l_uA > l_uB)) std::swap(l_uA, l_uB);
        const auto l_pairIn = l_mapMiddle.try_emplace((uint64_t)l_uA << 32 | l_uB, (uint32_t)l_oO.m_vPosition.size());
        if (!l_pairIn.second) return l_pairIn.first->second;
        const glm::vec3 l_v3A = l_oP.m_vPosition[l_uA], l_v3B = l_oP.m_vPosition[l_uB], l_v3D = l_v3B - l_v3A;
        const sPlace &l_oPa = l_vPlaces[l_vPlaceOf[l_uA]], &l_oPb = l_vPlaces[l_vPlaceOf[l_uB]];
        glm::vec3 l_v3M = (l_v3A + l_v3B) * 0.5f;
        if (!(l_oPa.m_bHard && l_oPb.m_bHard))
            l_v3M += (l_oPb.m_v3Normal * glm::dot(l_v3D, l_oPb.m_v3Normal) - l_oPa.m_v3Normal * glm::dot(l_v3D, l_oPa.m_v3Normal)) * 0.125f;
        l_oO.m_vPosition.push_back(l_v3M);
        l_oO.m_vNormal.push_back(f_MiddleNormal(l_v3A, l_oP.m_vNormal[l_uA], l_v3B, l_oP.m_vNormal[l_uB]));
        const auto l_fnHalf = [&](auto& l_vOut, const auto& l_vIn) { if (l_vIn.size() == l_nOld) l_vOut.push_back((l_vIn[l_uA] + l_vIn[l_uB]) * 0.5f); };
        l_fnHalf(l_oO.m_vUv0, l_oP.m_vUv0);
        l_fnHalf(l_oO.m_vUv1, l_oP.m_vUv1);
        l_fnHalf(l_oO.m_vColor, l_oP.m_vColor);
        if (l_oP.m_vTangent.size() == l_nOld) {
            const glm::vec4 l_v4A = l_oP.m_vTangent[l_uA], l_v4B = l_oP.m_vTangent[l_uB];
            l_oO.m_vTangent.push_back(glm::vec4(f_Unit(glm::vec3(l_v4A) + glm::vec3(l_v4B), glm::vec3(l_v4A)), l_v4A.w));
        }
        if (l_oP.f_Skinned()) {
            glm::vec4 l_v4J, l_v4W;
            f_MixBones(l_oP.m_vJoints[l_uA], l_oP.m_vWeights[l_uA], l_oP.m_vJoints[l_uB], l_oP.m_vWeights[l_uB], l_v4J, l_v4W);
            l_oO.m_vJoints.push_back(l_v4J);
            l_oO.m_vWeights.push_back(l_v4W);
        }
        return l_pairIn.first->second;
    };
    l_oO.m_vIndices.clear();
    l_oO.m_vIndices.reserve(l_oP.m_vIndices.size() * 4);
    for (size_t l_nT = 0; l_nT + 2 < l_oP.m_vIndices.size(); l_nT += 3) {
        const uint32_t l_uA = l_oP.m_vIndices[l_nT], l_uB = l_oP.m_vIndices[l_nT + 1], l_uC = l_oP.m_vIndices[l_nT + 2];
        const uint32_t l_uAb = l_fnMiddle(l_uA, l_uB), l_uBc = l_fnMiddle(l_uB, l_uC), l_uCa = l_fnMiddle(l_uC, l_uA);
        for (uint32_t l_uV : {l_uA, l_uAb, l_uCa, l_uAb, l_uB, l_uBc, l_uCa, l_uBc, l_uC, l_uAb, l_uBc, l_uCa}) l_oO.m_vIndices.push_back(l_uV);
    }
    for (size_t l_nI = l_nOld; l_nI < l_oO.m_vPosition.size(); l_nI++) {
        l_oO.m_v3BoundsMin = glm::min(l_oO.m_v3BoundsMin, l_oO.m_vPosition[l_nI]);
        l_oO.m_v3BoundsMax = glm::max(l_oO.m_v3BoundsMax, l_oO.m_vPosition[l_nI]);
    }
    return l_oO;
}

}  // namespace toms::gltf
