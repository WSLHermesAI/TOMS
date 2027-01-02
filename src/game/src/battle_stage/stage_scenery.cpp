// stage_scenery.cpp -- a walked floor's scenery on the 3D stage (docs/gameplay/44_FLOOR_SCENERY.md), part of cBattleStage
// (battle_stage.h): a kit's pieces in many places, the sea, and the liquids' moving pictures.
#include "battle_stage.h"

#include "ground_mesh.h"
#include "field_keys.h"    // toms::field: every data field by its constant
#include "vfs.h"
#include "view_cull.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

namespace toms::next {

static constexpr float g_fEyeClear = 1.5f;   // metres round the eye without a small thing
static constexpr float g_fPieceReach = 2.5f; // metres a piece, or its shadow, may reach from its place

std::shared_ptr<cBattleStage::sModel> cBattleStage::f_ModelOf(const std::string& l_strGlb, const std::string& l_strDir, std::string& l_strError) {
    auto l_spM = std::make_shared<sModel>();
    std::string l_strWhy;
    if (!gltf::f_LoadModelFromMemory(l_strGlb.data(), l_strGlb.size(), l_strDir, l_spM->m_oModel, &l_strWhy)) {
        l_strError = "the floor's model: " + l_strWhy;
        return nullptr;
    }
    l_spM->m_oPose.f_Bind(&l_spM->m_oModel);
    l_spM->m_oPose.f_UpdateWorld();
    return l_spM;
}

void cBattleStage::f_AddFlow(const std::shared_ptr<sModel>& l_spM, const sLiquid& l_oL, std::vector<sFlow>& l_vFlows) {
    for (size_t l_nM = 0; l_oL.m_bOn && l_nM < l_spM->m_oModel.m_vMaterials.size(); l_nM++)
        if (l_spM->m_oModel.m_vMaterials[l_nM].m_strName == g_pszLiquidMaterial) l_vFlows.push_back({l_spM, l_nM, l_oL.m_v2Flow});
}

bool cBattleStage::f_LoadSpecialProp(const nlohmann::json& l_jP, const std::string& l_strAssetDir, sLoaded& l_oL, sProp& l_oP) {
    // (each its own copy of the model: its pieces' places are the model's)
    const std::string l_strKey = "scenery:" + std::to_string(l_oL.m_vProps.size());
    if (l_jP.contains(toms::field::g_pszSea)) {
        const nlohmann::json& l_jS = l_jP[toms::field::g_pszSea];
        const sLiquid l_oLiquid = f_ReadLiquid(l_jS.value(toms::field::g_pszLiquid, nlohmann::json()));
        const std::vector<std::string> l_vRows = l_jS.value(toms::field::g_pszWalls, std::vector<std::string>());
        l_oP.m_spModel = f_ModelOf(f_MakeSeaGlb(l_jS.value(toms::field::g_pszW, 0), l_jS.value(toms::field::g_pszH, 0), l_jS.value(toms::field::g_pszSeaDrop, 0.35f),
                                                l_jS.value(toms::field::g_pszSeaWidth, 45.0f), l_oLiquid, l_vRows), l_strAssetDir + "/stage3d", l_oL.m_strError);
        if (!l_oP.m_spModel) return false;
        l_oP.m_bNoFog = l_vRows.empty();   // (between a maze's ground: under its fog, or it would draw the ways he has not found)
        f_AddFlow(l_oP.m_spModel, l_oLiquid, l_oL.m_vFlows);
    } else {
        const std::string l_strPath = l_strAssetDir + "/" + l_jP.value(toms::field::g_pszModel, std::string());
        std::string l_strBytes, l_strWhy;
        if (!toms::f_VfsReadAll(l_strPath, l_strBytes)) { l_oL.m_strError = "cannot read " + l_strPath; return false; }
        l_oP.m_spModel = f_ModelOf(l_strBytes, l_strPath.substr(0, l_strPath.find_last_of("/\\")), l_oL.m_strError);
        if (!l_oP.m_spModel) return false;
        if (!f_Scatter(l_oP.m_spModel->m_oModel, l_oP.m_spModel->m_oPose, l_jP[toms::field::g_pszScatter], l_strWhy)) { l_oL.m_strError = l_strPath + ": " + l_strWhy; return false; }
        if (!l_jP.value(toms::field::g_pszAfloat, false))
            for (const gltf::sNode& l_oN : l_oP.m_spModel->m_oModel.m_vNodes) l_oP.m_vPlaces.push_back(l_oN.m_vInstances);
        l_oP.m_bNoFog = l_oP.m_bAfloat = l_jP.value(toms::field::g_pszAfloat, false);
    }
    l_oL.m_mapModels[l_strKey] = l_oP.m_spModel;
    return true;
}

bool cBattleStage::f_LoadTerrain(const nlohmann::json& l_jT, const std::string& l_strAssetDir, sLoaded& l_oL, sProp& l_oP) {
    cGroundPlan l_oPlan;
    l_oPlan.f_Read(l_jT);
    l_oP.m_spModel = f_ModelOf(l_oPlan.f_MakeGlb(), l_strAssetDir, l_oL.m_strError);
    if (!l_oP.m_spModel) return false;
    gltf::sModel& l_oM = l_oP.m_spModel->m_oModel;
    for (gltf::sMaterial& l_oMat : l_oM.m_vMaterials) {
        l_oMat.m_bGround = true;
        for (const gltf::sTextureRef* l_pRef : {&l_oMat.m_oMetalRoughTex, &l_oMat.m_oOcclusionTex})   // (colours here, not numbers)
            if (l_pRef->f_Valid()) l_oM.m_vTextures[(size_t)l_pRef->m_iTexture].m_bSrgb = true;
    }
    l_oL.m_mapModels[toms::field::g_pszTerrain] = l_oP.m_spModel;
    const auto l_itWoods = l_jT.find(toms::field::g_pszWoods);
    if (l_itWoods != l_jT.end()) {
        const std::string l_strPath = l_strAssetDir + "/" + l_itWoods->value(toms::field::g_pszModel, std::string());
        std::string l_strBytes, l_strWhy;
        if (!toms::f_VfsReadAll(l_strPath, l_strBytes)) { l_oL.m_strError = "cannot read " + l_strPath; return false; }
        auto l_spWoods = std::make_shared<sWoods>();
        const std::string l_strDir = l_strPath.substr(0, l_strPath.find_last_of("/\\"));
        l_spWoods->m_spNear = f_ModelOf(l_strBytes, l_strDir, l_oL.m_strError);
        if (!l_spWoods->m_spNear) return false;
        if (!l_spWoods->m_oField.f_Make(*l_itWoods, l_jT.value(toms::field::g_pszTrees, nlohmann::json::array()), l_oPlan, l_spWoods->m_spNear->m_oModel, l_strWhy)) { l_oL.m_strError = l_strPath + ": " + l_strWhy; return false; }
        l_spWoods->m_spFar = std::make_shared<sModel>();
        l_spWoods->m_spFar->m_oModel = l_spWoods->m_spNear->m_oModel;   // (the same kit, its places its own)
        l_spWoods->m_spFar->m_oPose.f_Bind(&l_spWoods->m_spFar->m_oModel);
        l_spWoods->m_spFar->m_oPose.f_UpdateWorld();
        l_oL.m_mapModels[toms::field::g_pszWoods] = l_spWoods->m_spNear;
        l_oL.m_mapModels[toms::field::g_pszTrees] = l_spWoods->m_spFar;
        l_oL.m_spWoods = l_spWoods;
    }
    const auto l_itMeadow = l_jT.find(toms::field::g_pszMeadow);
    if (l_itMeadow == l_jT.end()) return true;
    const std::string l_strPath = l_strAssetDir + "/" + l_itMeadow->value(toms::field::g_pszModel, std::string());
    std::string l_strBytes;
    if (!toms::f_VfsReadAll(l_strPath, l_strBytes)) { l_oL.m_strError = "cannot read " + l_strPath; return false; }
    auto l_spMeadow = std::make_shared<sMeadow>();
    l_spMeadow->m_spKit = f_ModelOf(l_strBytes, l_strPath.substr(0, l_strPath.find_last_of("/\\")), l_oL.m_strError);
    if (!l_spMeadow->m_spKit) return false;
    if (!l_spMeadow->m_oField.f_Make(*l_itMeadow, l_oPlan, l_spMeadow->m_spKit->m_oModel)) { l_oL.m_strError = l_strPath + ": no grass in it"; return false; }
    l_oL.m_mapModels[toms::field::g_pszMeadow] = l_spMeadow->m_spKit;
    l_oL.m_spMeadow = l_spMeadow;
    return true;
}

void cBattleStage::f_DrawMeadow(const glm::mat4& l_mat4ViewProj, float l_fThick) {
    if (m_spWoods) {   // (Settings > Graphics > Grass thins the woods too, never to nothing)
        sModel& l_oNear = *m_spWoods->m_spNear;
        sModel& l_oFar = *m_spWoods->m_spFar;
        m_spWoods->m_oField.f_Choose(l_oNear.m_oModel, l_oFar.m_oModel, m_v3Eye, l_mat4ViewProj, 0.5f + 0.5f * l_fThick);
        m_oRenderer.f_Draw(*l_oNear.m_spGpu, l_oNear.m_oPose, glm::mat4(1.0f), true);
        m_oRenderer.f_Draw(*l_oFar.m_spGpu, l_oFar.m_oPose, glm::mat4(1.0f), false);
        if (m_spWoods->m_oField.f_ChooseShade(l_oNear.m_oModel, m_v3Eye, 0.5f + 0.5f * l_fThick)) m_oRenderer.f_DrawShadow(*l_oNear.m_spGpu, l_oNear.m_oPose);
    }
    if (!m_spMeadow || l_fThick <= 0.0f) return;
    sModel& l_oKit = *m_spMeadow->m_spKit;
    m_spMeadow->m_oField.f_Choose(l_oKit.m_oModel, m_v3Eye, l_mat4ViewProj, l_fThick);
    m_oRenderer.f_Draw(*l_oKit.m_spGpu, l_oKit.m_oPose, glm::mat4(1.0f), false);   // (no shadows of its own: too small, too many)
}

void cBattleStage::f_ChoosePlaces(sProp& l_oP, const glm::mat4& l_mat4ViewProj) {
    for (size_t l_nN = 0; l_nN < l_oP.m_vPlaces.size(); l_nN++) {
        std::vector<glm::mat4>& l_vNow = l_oP.m_spModel->m_oModel.m_vNodes[l_nN].m_vInstances;
        l_vNow.clear();
        for (const glm::mat4& l_mat4At : l_oP.m_vPlaces[l_nN]) {
            const glm::vec3 l_v3At(l_mat4At[3]), l_v3Off = l_v3At + glm::vec3(0.0f, 0.3f, 0.0f) - m_v3Eye;   // (its middle)
            if (glm::dot(l_v3Off, l_v3Off) < g_fEyeClear * g_fEyeClear) continue;
            if (toms::f_BoxInView(l_mat4ViewProj, l_v3At - g_fPieceReach, l_v3At + g_fPieceReach)) l_vNow.push_back(l_mat4At);
        }
        // (none: a piece of nothing. A node without places would be drawn once, at the floor's corner)
        if (l_vNow.empty() && !l_oP.m_vPlaces[l_nN].empty()) l_vNow.push_back(glm::mat4(0.0f));
    }
}

// Each liquid's picture drifts its way and sways a little (the renderer reads the material's place each frame)
void cBattleStage::f_MoveLiquids(float l_fDtSeconds) {
    m_fFlowTime += l_fDtSeconds;
    for (const sFlow& l_oF : m_vFlows) {
        const glm::vec2 l_v2Sway(std::sin(m_fFlowTime * 0.9f) * 0.02f, std::cos(m_fFlowTime * 0.7f) * 0.02f);
        const glm::vec2 l_v2At = glm::fract(l_oF.m_v2Speed * m_fFlowTime) + l_v2Sway;
        gltf::sMaterial& l_oM = l_oF.m_spModel->m_oModel.m_vMaterials[l_oF.m_nMaterial];
        l_oM.m_oBaseColorTex.m_v2Offset = l_oM.m_oNormalTex.m_v2Offset = l_oM.m_oEmissiveTex.m_v2Offset = l_v2At;
    }
}

}  // namespace toms::next
