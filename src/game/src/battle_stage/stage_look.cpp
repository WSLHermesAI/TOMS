// stage_look.cpp -- see stage_look.h.
#include "battle_stage/stage_look.h"

#include "field_keys.h"    // toms::field: every data field by its constant
#include "names/real_names.h"
#include "names/work_names.h"

#include <json.hpp>

#include <algorithm>
#include <utility>

namespace toms::next {
namespace {

glm::vec3 f_Vec3(const nlohmann::json& l_jA, const glm::vec3& l_v3Default) {
    if (!l_jA.is_array() || l_jA.size() < 3) return l_v3Default;
    return {l_jA[0].get<float>(), l_jA[1].get<float>(), l_jA[2].get<float>()};
}

}  // namespace

// "finish": the scene in bright (HDR) light, finished once for the whole picture; "haze": the air far away (docs/gameplay/39
// §9.3). A row without them is drawn as ever. The rest: docs/engine/34.
void f_ReadLook(const nlohmann::json& l_jRow, cGltfRenderer::sFrame& l_oLook) {
    if (const auto l_itF = l_jRow.find(toms::field::g_pszFinish); l_itF != l_jRow.end() && l_itF->is_object()) {
        cGltfRenderer::sFinish& l_oF = l_oLook.m_oFinish;
        l_oF.m_bOn = true;
        l_oF.m_fGlow = l_itF->value(toms::field::g_pszGlow, l_oF.m_fGlow);
        l_oF.m_fGlowFrom = l_itF->value(toms::field::g_pszThreshold, l_oF.m_fGlowFrom);
        l_oF.m_v3Tint = f_Vec3(l_itF->value(toms::field::g_pszTint, nlohmann::json()), l_oF.m_v3Tint);
        l_oF.m_fSaturation = l_itF->value(toms::field::g_pszSaturation, l_oF.m_fSaturation);
        l_oF.m_fContrast = l_itF->value(toms::field::g_pszContrast, l_oF.m_fContrast);
        l_oF.m_fCorners = l_itF->value(toms::field::g_pszCorners, l_oF.m_fCorners);
        l_oF.m_fShade = l_itF->value(toms::field::g_pszContactShade, l_oF.m_fShade);
        l_oF.m_fShimmer = l_itF->value(toms::field::g_pszShimmer, l_oF.m_fShimmer);
        l_oF.m_fShadeReach = l_itF->value(toms::field::g_pszShadeReach, l_oF.m_fShadeReach);
    }
    l_oLook.m_iSunAreas = l_jRow.value(toms::field::g_pszShadowAreas, 1);
    if (const auto l_itH = l_jRow.find(toms::field::g_pszHaze); l_itH != l_jRow.end() && l_itH->is_object()) {
        cGltfRenderer::sHaze& l_oH = l_oLook.m_oHaze;
        l_oH.m_fDensity = l_itH->value(toms::field::g_pszDensity, 0.01f);
        l_oH.m_fThin = l_itH->value(toms::field::g_pszThin, l_oH.m_fThin);
        l_oH.m_fStart = l_itH->value(toms::field::g_pszStart, l_oH.m_fStart);
        l_oH.m_fMax = l_itH->value(toms::field::g_pszMax, l_oH.m_fMax);
        l_oH.m_v3Color = f_Vec3(l_itH->value(toms::field::g_pszColor, nlohmann::json()), l_oH.m_v3Color);
        l_oH.m_fSun = l_itH->value(toms::field::g_pszSunLight, l_oH.m_fSun);
        l_oH.m_fDisc = l_itH->value(toms::field::g_pszSunDisc, l_oH.m_fDisc);
    }
    if (const auto l_itL = l_jRow.find(toms::field::g_pszLens); l_itL != l_jRow.end() && l_itL->is_object()) {
        cGltfRenderer::sFinish& l_oF = l_oLook.m_oFinish;
        l_oF.m_fSharpTo = l_itL->value(toms::field::g_pszSharpTo, 8.0f);
        l_oF.m_fSoftFrom = std::max(l_oF.m_fSharpTo + 0.01f, l_itL->value(toms::field::g_pszSoftFrom, 30.0f));
        l_oF.m_fSoft = l_itL->value(toms::field::g_pszSoft, 0.004f);
    }
    if (const auto l_itA = l_jRow.find(toms::field::g_pszAirLight); l_itA != l_jRow.end() && l_itA->is_object()) {
        cGltfRenderer::sAir& l_oA = l_oLook.m_oAir;
        l_oA.m_fLeaves = l_itA->value(toms::field::g_pszLeaves, 0.0f);
        l_oA.m_fLeafSize = std::max(0.1f, l_itA->value(toms::field::g_pszLeafSize, l_oA.m_fLeafSize));
        l_oA.m_fLeafSway = l_itA->value(toms::field::g_pszLeafSway, l_oA.m_fLeafSway);
        l_oA.m_fShafts = l_itA->value(toms::field::g_pszShafts, 0.0f);
        l_oA.m_fShaftFar = l_itA->value(toms::field::g_pszShaftFar, l_oA.m_fShaftFar);
        l_oA.m_fShaftThin = l_itA->value(toms::field::g_pszShaftThin, l_oA.m_fShaftThin);
        l_oA.m_fFireGlow = l_itA->value(toms::field::g_pszFireGlow, 0.0f);
    }
    if (const auto l_itH = l_jRow.find(toms::field::g_pszHeatLight); l_itH != l_jRow.end() && l_itH->is_object())   // (where it comes from: floor_heat.h)
        l_oLook.m_v4Heat = glm::vec4(f_Vec3(l_itH->value(toms::field::g_pszColor, nlohmann::json()), glm::vec3(0.0f)), std::max(0.05f, l_itH->value(toms::field::g_pszHigh, 0.6f)));
    l_oLook.m_bReflections = l_jRow.value(toms::field::g_pszReflect, false);
}
void f_SetSurfaces(const nlohmann::json& l_jRow, gltf::sModel& l_oM) {
    const auto l_itS = l_jRow.find(toms::field::g_pszSurfaces);
    for (gltf::sMaterial& l_oMat : l_oM.m_vMaterials) {
        l_oMat.m_eSurface = gltf::eSurface::Plain;   // (a model kept from the place before)
        if (l_itS == l_jRow.end() || !l_itS->is_object()) continue;
        const auto l_itM = l_itS->find(l_oMat.m_strName);
        if (l_itM == l_itS->end() || !l_itM->is_object()) continue;
        const std::string l_strKind = l_itM->value(toms::field::g_pszKind, std::string());
        static const std::pair<const char*, gltf::eSurface> l_arrKinds[] = {{toms::surface_kind::g_pszWet, gltf::eSurface::Wet}, {toms::surface_kind::g_pszWater, gltf::eSurface::Water},
                                                                            {toms::surface_kind::g_pszEmbers, gltf::eSurface::Embers}, {toms::surface_kind::g_pszMagma, gltf::eSurface::Magma}};
        for (const auto& [l_pszName, l_eKind] : l_arrKinds) if (l_strKind == l_pszName) l_oMat.m_eSurface = l_eKind;
        l_oMat.m_v3Surface = f_Vec3(l_itM->value(toms::field::g_pszValues, nlohmann::json()), l_oMat.m_v3Surface);
        l_oMat.m_v3SurfaceColor = f_Vec3(l_itM->value(toms::field::g_pszColor, nlohmann::json()), l_oMat.m_v3SurfaceColor);
    }
}

}  // namespace toms::next
