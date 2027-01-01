// battle_stage.cpp -- see battle_stage.h.
#include "names/real_names.h"
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_names.h"   // toms::wall_style
#include "battle_stage.h"
#include "battle_stage/stage_look.h"
#include "floor_mesh.h"
#include "view_cull.h"     // toms::f_BoxInView: the instanced walls' cull
#include "color_space.h"   // TOMS_GAMMA_SPACE: web and Android blend in gamma space

#include "gltf_environment.h"
#include "gltf/gltf_lod.h"
#include "save_slots.h"   // toms::f_DefaultSaveDir: the sky cache sits beside the saves
#include "vfs.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <cstdio>

namespace toms::next {
namespace {

const auto g_oProcessStart = std::chrono::steady_clock::now();   // (for the log: when the stage was asked for and ready)

std::string f_DirOf(const std::string& l_strPath) {
    const size_t l_nS = l_strPath.find_last_of("/\\");
    return l_nS == std::string::npos ? std::string(".") : l_strPath.substr(0, l_nS);
}

glm::vec3 f_Vec3(const nlohmann::json& l_jA, const glm::vec3& l_v3Default) {
    if (!l_jA.is_array() || l_jA.size() < 3) return l_v3Default;
    return {l_jA[0].get<float>(), l_jA[1].get<float>(), l_jA[2].get<float>()};
}

// The prefiltered sky on disk (<save folder>/cache/sky_<hash>.env): prefiltering takes 0.2-0.4 s (src/game/pictures), so
// it is done once per sky file and settings. Contents: "TOMSENV1", face size, mip count, the 9 SH colours, then each
// face of each mip as RGBA16F (Environment::m_vHalfFaces). A file that does not match is simply made again.
std::string f_SkyCachePath(const std::string& l_strHdr, int l_iFaceSize, int l_iSamples) {
    std::error_code l_oEc;
    const auto l_u64Size = std::filesystem::file_size(l_strHdr, l_oEc);
    if (l_oEc) return std::string();
    const auto l_i64Time = std::filesystem::last_write_time(l_strHdr, l_oEc).time_since_epoch().count();
    uint64_t l_u64H = 1469598103934665603ull;   // FNV-1a of what makes this sky
    const std::string l_strKey = l_strHdr + "|" + std::to_string(l_u64Size) + "|" + std::to_string((long long)l_i64Time) + "|" +
                                 std::to_string(l_iFaceSize) + "|" + std::to_string(l_iSamples) + "|v1";
    for (unsigned char l_u8C : l_strKey) l_u64H = (l_u64H ^ l_u8C) * 1099511628211ull;
    char l_pszName[40];
    std::snprintf(l_pszName, sizeof l_pszName, "sky_%016llx.env", (unsigned long long)l_u64H);
    return toms::f_DefaultSaveDir() + "/cache/" + l_pszName;
}

bool f_ReadSkyCache(const std::string& l_strPath, gltf::sEnvironment& l_oEnv) {
    std::ifstream l_oIn(l_strPath, std::ios::binary);
    char l_pszMagic[8] = {};
    int32_t l_iFace = 0, l_iMips = 0;
    if (!l_oIn.read(l_pszMagic, 8) || std::memcmp(l_pszMagic, "TOMSENV1", 8) != 0) return false;
    if (!l_oIn.read((char*)&l_iFace, 4) || !l_oIn.read((char*)&l_iMips, 4) || l_iFace <= 0 || l_iFace > 4096 || l_iMips <= 0 || l_iMips > 14) return false;
    if (!l_oIn.read((char*)l_oEnv.m_arrSh, sizeof(l_oEnv.m_arrSh))) return false;
    l_oEnv.m_iFaceSize = l_iFace;
    l_oEnv.m_vFaces.assign((size_t)l_iMips * 6, {});   // (the float faces are not needed: the halves are what is uploaded)
    l_oEnv.m_vHalfFaces.assign((size_t)l_iMips * 6, {});
    for (int l_iM = 0; l_iM < l_iMips; l_iM++)
        for (int l_iF = 0; l_iF < 6; l_iF++) {
            const size_t l_nS = (size_t)std::max(l_iFace >> l_iM, 1);
            std::vector<uint16_t>& l_vH = l_oEnv.m_vHalfFaces[(size_t)(l_iM * 6 + l_iF)];
            l_vH.resize(l_nS * l_nS * 4);
            if (!l_oIn.read((char*)l_vH.data(), (std::streamsize)(l_vH.size() * 2))) return false;
            l_oEnv.m_vFaces[(size_t)(l_iM * 6 + l_iF)].assign(3, 0.0f);   // (non-empty: Environment::f_Valid)
        }
    return true;
}

void f_WriteSkyCache(const std::string& l_strPath, const gltf::sEnvironment& l_oEnv) {
    std::error_code l_oEc;
    std::filesystem::create_directories(std::filesystem::path(l_strPath).parent_path(), l_oEc);
    const std::string l_strTmp = l_strPath + ".tmp";
    {
        std::ofstream l_oOut(l_strTmp, std::ios::binary | std::ios::trunc);
        const int32_t l_iFace = l_oEnv.m_iFaceSize, l_iMips = l_oEnv.f_Mips();
        l_oOut.write("TOMSENV1", 8);
        l_oOut.write((const char*)&l_iFace, 4);
        l_oOut.write((const char*)&l_iMips, 4);
        l_oOut.write((const char*)l_oEnv.m_arrSh, sizeof(l_oEnv.m_arrSh));
        for (const std::vector<uint16_t>& l_vH : l_oEnv.m_vHalfFaces) l_oOut.write((const char*)l_vH.data(), (std::streamsize)(l_vH.size() * 2));
        if (!l_oOut) return;
    }
    std::filesystem::rename(l_strTmp, l_strPath, l_oEc);   // whole or not at all (two games at once)
}

}  // namespace

cBattleStage::~cBattleStage() {
    if (m_oPending.valid()) m_oPending.wait();   // the worker uses no member: just let it finish
}

// ---- the worker: everything but the GPU ----
std::shared_ptr<cBattleStage::sLoaded> cBattleStage::f_LoadCpu(nlohmann::json l_jRow, std::string l_strAssetDir, cStageModels::Models l_mapKept) {
    const auto l_oStart = std::chrono::steady_clock::now();
    auto l_spL = std::make_shared<sLoaded>();
    sLoaded& l_oL = *l_spL;
    l_oL.m_strRowKey = l_jRow.dump();
    auto l_fnPath = [&](const std::string& l_strRel) { return l_strAssetDir + "/" + l_strRel; };
    auto l_fnModel = [&](const std::string& l_strRel) -> std::shared_ptr<sModel> {
        const std::string l_strPath = l_fnPath(l_strRel);
        auto l_itModel = l_oL.m_mapModels.find(l_strPath);
        if (l_itModel != l_oL.m_mapModels.end()) return l_itModel->second;
        if (const auto l_itKept = l_mapKept.find(l_strPath); l_itKept != l_mapKept.end()) return l_oL.m_mapModels[l_strPath] = l_itKept->second;
        std::string l_strBytes, l_strWhy;
        if (!toms::f_VfsReadAll(l_strPath, l_strBytes)) {
            l_oL.m_strError = "cannot read " + l_strPath;
            return nullptr;
        }
        auto l_spM = std::make_shared<sModel>();
        if (!gltf::f_LoadModelFromMemory(l_strBytes.data(), l_strBytes.size(), f_DirOf(l_strPath), l_spM->m_oModel, &l_strWhy)) {
            l_oL.m_strError = l_strPath + ": " + l_strWhy;
            return nullptr;
        }
        l_spM->m_oPose.f_Bind(&l_spM->m_oModel);
        gltf::cMeshLods().f_Run(l_spM->m_oModel);   // lighter copies for when it is far (docs/gameplay/24 §8.5)
        l_spM->m_oPose.f_UpdateWorld();
        l_oL.m_mapModels[l_strPath] = l_spM;
        return l_spM;
    };

    // the sky: what is behind everything, and the light the models get from it
    const nlohmann::json l_jSky = l_jRow.value(toms::field::g_pszSky, nlohmann::json::object());
    const std::string l_strHdr = l_jSky.value(toms::field::g_pszHdr, std::string());
    if (!l_strHdr.empty()) {
#if defined(__EMSCRIPTEN__)
        // the browser: a smaller sky (4 times quicker to prefilter, on the main thread without threads) and no cache
        // (it would be 17 MB in the browser's storage)
        const int l_iFace = std::min(256, l_jSky.value(toms::field::g_pszFaceSize, 512)), l_iSamples = std::min(16, l_jSky.value(toms::field::g_pszSamples, 32));
        const std::string l_strCache;
#else
        const int l_iFace = l_jSky.value(toms::field::g_pszFaceSize, 512), l_iSamples = l_jSky.value(toms::field::g_pszSamples, 32);
        const std::string l_strCache = f_SkyCachePath(l_fnPath(l_strHdr), l_iFace, l_iSamples);
#endif
        if (!l_strCache.empty() && f_ReadSkyCache(l_strCache, l_oL.m_oEnv)) {
            l_oL.m_bSkyCached = true;
        } else {
            gltf::sEquirect l_oPic;
            std::string l_strWhy;
            if (!gltf::f_LoadEquirect(l_fnPath(l_strHdr), l_oPic, &l_strWhy)) {
                l_oL.m_strError = l_strHdr + ": " + l_strWhy;
                return l_spL;
            }
            l_oL.m_oEnv = gltf::f_PrefilterEnvironment(l_oPic, l_iFace, l_iSamples);
            gltf::f_PackHalf(l_oL.m_oEnv);   // the GPU's format here, so the upload is a copy
            if (!l_strCache.empty()) f_WriteSkyCache(l_strCache, l_oL.m_oEnv);
        }
        l_oL.m_bSky = true;
    }
    cGltfRenderer::sFrame& l_oLook = l_oL.m_oLook;
    l_oLook.m_bEnvironment = l_oL.m_bSky;
    l_oLook.m_bBackground = l_oL.m_bSky && l_jSky.value(toms::field::g_pszBackground, true);   // false: it only lights (the floors in 3D, docs/gameplay/24)
    l_oLook.m_fEnvironmentIntensity = l_jSky.value(toms::field::g_pszIntensity, 1.0f);
    l_oLook.m_fEnvironmentYaw = glm::radians(l_jSky.value(toms::field::g_pszYaw, 0.0f));
    l_oLook.m_fBackgroundBlur = l_jSky.value(toms::field::g_pszBlur, 0.0f);
    l_oLook.m_fExposure = l_jRow.value(toms::field::g_pszExposure, 1.0f);
    f_ReadLook(l_jRow, l_oLook);
    // the moon: one directional light with shadows
    const nlohmann::json l_jLight = l_jRow.value(toms::field::g_pszLight, nlohmann::json::object());
    cGltfRenderer::sLight l_oMoon;
    l_oMoon.m_eType = cGltfRenderer::sLight::eType::Directional;
    l_oMoon.m_v3Direction = glm::normalize(f_Vec3(l_jLight.value(toms::field::g_pszDir, nlohmann::json()), glm::vec3(0.3f, -1.0f, -0.4f)));
    l_oMoon.m_v3Color = f_Vec3(l_jLight.value(toms::field::g_pszColor, nlohmann::json()), glm::vec3(0.7f, 0.78f, 1.0f));
    l_oMoon.m_fIntensity = l_jLight.value(toms::field::g_pszIntensity, 2.0f);
    l_oLook.m_vLights = {l_oMoon};
    l_oLook.m_fAmbient = l_jLight.value(toms::field::g_pszAmbient, 0.4f);

    if (!l_jRow.value(toms::field::g_pszGround, std::string()).empty() && !(l_oL.m_spGround = l_fnModel(l_jRow[toms::field::g_pszGround].get<std::string>()))) return l_spL;
    if (!l_jRow.value(toms::field::g_pszShadow, std::string()).empty() && !(l_oL.m_spShadow = l_fnModel(l_jRow[toms::field::g_pszShadow].get<std::string>()))) return l_spL;
    // a floor walked in 3D (docs/gameplay/24): its walls and ground made here from its wall rows (floor_mesh.h)
    auto l_fnFloor = [&](const nlohmann::json& l_jF) -> std::shared_ptr<sModel> {
        const std::string l_strFloorKey = "floor:" + l_jF.dump();
        const auto l_itSame = l_oL.m_mapModels.find(l_strFloorKey);
        if (l_itSame != l_oL.m_mapModels.end()) return l_itSame->second;   // two pieces alike (the town's roads): one model, put twice
        std::vector<std::string> l_vWalls;
        for (const auto& l_jRowS : l_jF.value(toms::field::g_pszWalls, nlohmann::json::array())) if (l_jRowS.is_string()) l_vWalls.push_back(l_jRowS.get<std::string>());
        const sFloorRelief l_oRelief = f_ReadRelief(l_jF.value(toms::field::g_pszRelief, nlohmann::json()));   // (docs/gameplay/44)
        const bool l_bInstanced = l_jF.value(toms::field::g_pszInstancedWalls, false) && !l_oRelief.m_oBoards.m_bOn;   // (docs/gameplay/24 §8.2; boards: each its own)
        const std::string l_strGlb = f_MakeFloorGlb(l_vWalls, l_jF.value(toms::field::g_pszLook, std::string("castle")), l_jF.value(toms::field::g_pszWallHeight, 1.0f),
                                                    l_jF.value(toms::field::g_pszGroundRepeat, 2.0f), l_jF.value(toms::field::g_pszStairShade, 0.5f), l_bInstanced,
                                                    l_jF.value(toms::field::g_pszWallStyle, std::string()) == toms::wall_style::g_pszSmooth, l_oRelief);
        const std::shared_ptr<sModel> l_spM = f_ModelOf(l_strGlb, l_fnPath("stage3d"), l_oL.m_strError);
        if (!l_spM) return nullptr;
        f_AddFlow(l_spM, l_oRelief.m_oLiquid, l_oL.m_vFlows);
        if (l_bInstanced) {   // every face and top drawn until the host's first cull
            l_oL.m_vWallPieces = f_FloorWallPieces(l_vWalls, l_jF.value(toms::field::g_pszWallHeight, 1.0f));
            l_oL.m_spWallModel = l_spM;
            for (size_t l_nN = 0; l_nN < l_spM->m_oModel.m_vNodes.size(); l_nN++) {
                const std::string& l_strN = l_spM->m_oModel.m_vNodes[l_nN].m_strName;
                if (l_strN == g_pszWallNode) l_oL.m_iWallNode = (int)l_nN;
                else if (l_strN == g_pszTopNode) l_oL.m_iTopNode = (int)l_nN;
            }
            for (const sWallPiece& l_oW : l_oL.m_vWallPieces) {
                const int l_iN = l_oW.m_bTop ? l_oL.m_iTopNode : l_oL.m_iWallNode;
                if (l_iN >= 0) l_spM->m_oModel.m_vNodes[(size_t)l_iN].m_vInstances.push_back(l_oW.m_mat4Place);
            }
        }
        l_oL.m_mapModels[l_strFloorKey] = l_spM;
        return l_spM;
    };
    for (const auto& l_jP : l_jRow.value(toms::field::g_pszProps, nlohmann::json::array())) {
        sProp l_oP;
        if (l_jP.contains(toms::field::g_pszFloor)) {
            if (!(l_oP.m_spModel = l_fnFloor(l_jP[toms::field::g_pszFloor]))) return l_spL;
        } else if (l_jP.contains(toms::field::g_pszTerrain)) {
            if (!f_LoadTerrain(l_jP[toms::field::g_pszTerrain], l_strAssetDir, l_oL, l_oP)) return l_spL;
        } else if (l_jP.contains(toms::field::g_pszScatter) || l_jP.contains(toms::field::g_pszSea)) {
            if (!f_LoadSpecialProp(l_jP, l_strAssetDir, l_oL, l_oP)) return l_spL;
        } else if (!(l_oP.m_spModel = l_fnModel(l_jP.value(toms::field::g_pszModel, std::string())))) return l_spL;
        const std::string l_strNode = l_jP.value(toms::field::g_pszNode, std::string());
        if (!l_strNode.empty()) {   // one piece of a kit: every other root node hidden, this one at the origin
            const gltf::sModel& l_oM = l_oP.m_spModel->m_oModel;
            auto l_spPose = std::make_shared<gltf::cPose>();
            l_spPose->f_Bind(&l_oM);
            bool l_bFound = false;
            const std::vector<int> l_vRoots = l_oM.m_vScenes.empty() ? std::vector<int>() : l_oM.m_vScenes[(size_t)std::max(0, l_oM.m_iScene)].m_vRoots;
            for (int l_iN : l_vRoots) {
                const bool l_bThis = l_oM.m_vNodes[(size_t)l_iN].m_strName == l_strNode;
                l_bFound = l_bFound || l_bThis;
                l_spPose->f_SetLocal(l_iN, l_bThis ? glm::vec3(0.0f) : l_spPose->f_Translation(l_iN), l_spPose->f_Rotation(l_iN),
                                     l_bThis ? l_spPose->f_Scale(l_iN) : glm::vec3(0.0f));
            }
            if (!l_bFound) {
                l_oL.m_strError = l_jP.value(toms::field::g_pszModel, std::string()) + " has no root node \"" + l_strNode + "\"";
                return l_spL;
            }
            l_spPose->f_UpdateWorld();
            l_oP.m_spPose = l_spPose;
        }
        glm::mat4 l_mat4M = glm::translate(glm::mat4(1.0f), f_Vec3(l_jP.value(toms::field::g_pszAt, nlohmann::json()), glm::vec3(0.0f)));
        l_mat4M = glm::rotate(l_mat4M, glm::radians(l_jP.value(toms::field::g_pszTurn, 0.0f)), glm::vec3(0, 1, 0));
        const nlohmann::json l_jS = l_jP.value(toms::field::g_pszScale, nlohmann::json(1.0f));
        l_mat4M = glm::scale(l_mat4M, l_jS.is_array() ? f_Vec3(l_jS, glm::vec3(1.0f)) : glm::vec3(l_jS.get<float>()));
        l_oP.m_mat4Place = l_mat4M;
        l_oP.m_bCastShadows = l_jP.value(toms::field::g_pszCastShadows, true);
        l_oP.m_fEyeClear = l_jP.value(toms::field::g_pszEyeClear, 0.0f);
        l_oP.m_fSpin = glm::radians(l_jP.value(toms::field::g_pszSpin, 0.0f));
        l_oL.m_vProps.push_back(std::move(l_oP));
    }
    // the fighters' sprites (docs/gameplay/21 §4.3): their own light, x 1 / exposure ("glow")
    l_oL.m_fSpriteGlow = l_jRow.value(toms::field::g_pszSprites, nlohmann::json::object()).value(toms::field::g_pszGlow, 0.6f);
    // what the moon's shadow must cover: the stage's middle (the fighters, the props near them)
    const nlohmann::json l_jB = l_jRow.value(toms::field::g_pszShadowBounds, nlohmann::json::array());
    if (l_jB.is_array() && l_jB.size() == 2) {
        l_oL.m_v3BoundsMin = f_Vec3(l_jB[0], l_oL.m_v3BoundsMin);
        l_oL.m_v3BoundsMax = f_Vec3(l_jB[1], l_oL.m_v3BoundsMax);
    }
    if (const auto l_itH = l_jRow.find(toms::field::g_pszHeatLight); l_itH != l_jRow.end() && l_itH->is_object())   // (the rows of the sea that lies between the ground)
        for (const auto& l_jP : l_jRow.value(toms::field::g_pszProps, nlohmann::json::array()))
            if (l_jP.contains(toms::field::g_pszSea) && l_jP[toms::field::g_pszSea].contains(toms::field::g_pszWalls))
                l_oL.m_oHeat = f_HeatMap(l_jP[toms::field::g_pszSea][toms::field::g_pszWalls].get<std::vector<std::string>>(), l_itH->value(toms::field::g_pszReach, 2.0f));
    for (auto& l_pairModel : l_oL.m_mapModels) f_SetSurfaces(l_jRow, l_pairModel.second->m_oModel);   // (docs/engine/34)
    for (auto& l_pairModel : l_oL.m_mapModels)
        if (!l_pairModel.second->m_spGpu)   // (one kept is on the card, and another stage may be drawing it)
            for (gltf::sImage& l_oImg : l_pairModel.second->m_oModel.m_vImages) gltf::f_MakeMips(l_oImg);   // here, not in the frame that uploads them
    l_oL.m_dCpuMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - l_oStart).count();
    return l_spL;
}

// ---- the main thread: requests, the GPU ----
void cBattleStage::f_Request(const nlohmann::json& l_jRow, const std::string& l_strAssetDir, bool l_bWait) {
    f_Request(l_jRow, l_jRow.dump(), l_strAssetDir, l_bWait);
}

void cBattleStage::f_Request(const nlohmann::json& l_jRow, const std::string& l_strKey, const std::string& l_strAssetDir, bool l_bWait) {
    if (l_strKey == m_strFailedKey) return;
    const bool l_bLoading = m_oPending.valid();
    if (l_strKey == m_strRowKey && m_bReady && !l_bLoading) return;
    if (l_bLoading && l_strKey != m_strLoadingKey) {   // another is on its way: this one after it
        m_jNext = l_jRow;
        m_strNextDir = l_strAssetDir;
    } else if (!l_bLoading && !(l_strKey == m_strRowKey && m_bReady)) {
        m_strLoadingKey = l_strKey;
        // What this place and the next both use stays; the rest goes now, before the next is on the card, so the two are never there at once
        cStageModels::Models l_mapKept = f_Kept(l_jRow, l_strAssetDir);
        const size_t l_nBefore = m_mapModels.size(), l_nKept = l_mapKept.size();
        f_Drop();
#if defined(__EMSCRIPTEN__) && !defined(__EMSCRIPTEN_PTHREADS__)
        // no threads (the single-threaded web build): made on the next poll, on the main thread, a short pause on
        // entering the floor rather than at the battle
        m_oPending = std::async(std::launch::deferred, &cBattleStage::f_LoadCpu, l_jRow, l_strAssetDir, std::move(l_mapKept));
#else
        m_oPending = std::async(std::launch::async, &cBattleStage::f_LoadCpu, l_jRow, l_strAssetDir, std::move(l_mapKept));
#endif
        std::fprintf(stderr, "[battle3d] loading the stage (in the background), %.1f s after the start; %zu models before it, %zu of its own there already\n",
                     std::chrono::duration<double>(std::chrono::steady_clock::now() - g_oProcessStart).count(), l_nBefore, l_nKept);
    }
    if (l_bWait && m_oPending.valid()) {
        std::string l_strWhy;
        m_oPending.wait();
        if (!f_Poll(l_strWhy)) std::fprintf(stderr, "[battle3d] no 3D stage (only darkness behind the fight): %s\n", l_strWhy.c_str());
        if (m_oPending.valid()) {   // the one queued behind it
            m_oPending.wait();
            if (!f_Poll(l_strWhy)) std::fprintf(stderr, "[battle3d] no 3D stage (only darkness behind the fight): %s\n", l_strWhy.c_str());
        }
    }
}

// The files a row names (the models it makes itself, a floor or a sea, are never the same twice)
cStageModels::Models cBattleStage::f_Kept(const nlohmann::json& l_jRow, const std::string& l_strAssetDir) const {
    cStageModels::Models l_mapOut;
    const auto l_fnTake = [&](const nlohmann::json& l_jFrom, const char* l_pszField) {
        const auto l_itF = l_jFrom.find(l_pszField);
        if (l_itF == l_jFrom.end() || !l_itF->is_string() || l_itF->get<std::string>().empty()) return;
        const std::string l_strPath = l_strAssetDir + "/" + l_itF->get<std::string>();
        if (std::shared_ptr<sModel> l_spM = m_spModels->f_Find(l_strPath)) l_mapOut[l_strPath] = std::move(l_spM);
    };
    l_fnTake(l_jRow, toms::field::g_pszGround);
    l_fnTake(l_jRow, toms::field::g_pszShadow);
    if (const auto l_itP = l_jRow.find(toms::field::g_pszProps); l_itP != l_jRow.end() && l_itP->is_array())
        for (const nlohmann::json& l_jP : *l_itP)
            if (l_jP.is_object() && !l_jP.contains(toms::field::g_pszScatter)) l_fnTake(l_jP, toms::field::g_pszModel);   // (a scattered kit is its own copy)
    return l_mapOut;
}

void cBattleStage::f_Drop() {
    m_bReady = false;
    m_strRowKey.clear();
    m_vProps.clear();
    m_vFlows.clear();
    m_spMeadow.reset();
    m_spWoods.reset();
    m_spGround.reset();
    m_spShadow.reset();
    m_spWallModel.reset();
    m_vWallPieces.clear();
    m_mapModels.clear();
}

bool cBattleStage::f_Poll(std::string& l_strError) {
    if (!m_oPending.valid()) return true;
    const std::future_status l_eS = m_oPending.wait_for(std::chrono::seconds(0));
    if (l_eS != std::future_status::ready && l_eS != std::future_status::deferred) return true;   // (deferred: made now, by get())
    std::shared_ptr<sLoaded> l_spL = m_oPending.get();
    m_strLoadingKey.clear();
    bool l_bOk = l_spL && l_spL->m_strError.empty();
    if (l_bOk) l_bOk = f_Upload(*l_spL, l_strError);
    else if (l_spL) l_strError = l_spL->m_strError;
    if (!l_bOk && l_spL) m_strFailedKey = l_spL->m_strRowKey;
    if (!m_jNext.is_null()) {   // the newest request next
        const nlohmann::json l_jRow = std::move(m_jNext);
        m_jNext = nullptr;
        f_Request(l_jRow, m_strNextDir, false);
    }
    return l_bOk;
}

bool cBattleStage::f_Upload(sLoaded& l_oL, std::string& l_strError) {
    const auto l_oStart = std::chrono::steady_clock::now();
    m_bReady = false;
    if (!m_bInit) {
        if (!m_oRenderer.f_Init()) {
            l_strError = "no mesh shaders for this backend";
            return false;
        }
        m_bInit = true;
    }
    if (l_oL.m_bSky) {
        if (!m_oRenderer.f_SetEnvironment(l_oL.m_oEnv, &l_strError)) return false;
    } else {
        m_oRenderer.f_ClearEnvironment();
    }
    m_oRenderer.f_SetHeatMap(l_oL.m_oHeat.m_iW, l_oL.m_oHeat.m_iH, l_oL.m_oHeat.m_vNear, l_oL.m_oHeat.m_v2From, l_oL.m_oHeat.m_fTexel);
    m_mapModels = std::move(l_oL.m_mapModels);   // (the place before went when this one was asked for)
    for (auto& l_pairModel : m_mapModels) {
        if (l_pairModel.second->m_spGpu) continue;   // kept
        l_pairModel.second->m_spGpu = m_oRenderer.f_Upload(l_pairModel.second->m_oModel);
        for (gltf::sImage& l_oImg : l_pairModel.second->m_oModel.m_vImages) std::vector<uint8_t>().swap(l_oImg.m_vRgba);   // the graphics card has it: a town's are hundreds of MB
        m_spModels->f_Remember(l_pairModel.first, l_pairModel.second);
    }
    m_spGround = l_oL.m_spGround;
    m_spShadow = l_oL.m_spShadow;
    m_vProps = std::move(l_oL.m_vProps);
    m_vFlows = std::move(l_oL.m_vFlows);
    m_spMeadow = l_oL.m_spMeadow;
    m_spWoods = l_oL.m_spWoods;
    m_fFlowTime = 0.0f;
    m_fSpriteGlow = l_oL.m_fSpriteGlow;
    m_oLook = l_oL.m_oLook;
    m_v3BoundsMin = l_oL.m_v3BoundsMin;
    m_v3BoundsMax = l_oL.m_v3BoundsMax;
    m_strRowKey = l_oL.m_strRowKey;
    m_spWallModel = l_oL.m_spWallModel;
    m_vWallPieces = std::move(l_oL.m_vWallPieces);
    m_iWallNode = l_oL.m_iWallNode;
    m_iTopNode = l_oL.m_iTopNode;
    m_iWallShown = (int)m_vWallPieces.size();
    m_u64WallKey = 0;   // a new floor: culled at the host's next ask
    m_bReady = true;
    const double l_dGpuMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - l_oStart).count();
    std::fprintf(stderr, "[battle3d] %.1f s after the start: stage: %zu props, %zu models, sky %s%s; loaded in the background %.0f ms, uploaded %.0f ms\n",
                 std::chrono::duration<double>(std::chrono::steady_clock::now() - g_oProcessStart).count(), m_vProps.size(), m_mapModels.size(), l_oL.m_bSky ? "yes" : "none", l_oL.m_bSkyCached ? " (cached)" : "", l_oL.m_dCpuMs, l_dGpuMs);
    return true;
}

void cBattleStage::f_Shutdown() {
    if (m_oPending.valid()) m_oPending.wait();
    m_oPending = {};
    f_Drop();   // its buffers first, while bgfx is up
    m_spModels = std::make_shared<cStageModels>();
    if (m_bInit) m_oRenderer.f_Shutdown();
    m_bInit = false;
}

static constexpr float g_fFigureGlow = 0.45f;   // a 3D figure's own light, a share of the sprites' (f_DrawFigures)
static constexpr float g_fFigureEmissive = 0.8f;   // a model's glowing part of strength 1, on the screen before the film curve
static constexpr float g_fNear = 0.1f, g_fFar = 400.0f;   // the camera's depth range (f_Draw, f_ViewProj)

// The camera's picture, its middle moved by the lens shift (a split screen)
static glm::mat4 f_Lens(const cBattleStage::sCamera& l_oCam, float l_fFovYDeg, float l_fAspect) {
    const glm::mat4 l_mat4P = cGltfRenderer::f_Projection(l_fFovYDeg, l_fAspect, g_fNear, g_fFar);
    if (l_oCam.m_v2LensShift == glm::vec2(0.0f)) return l_mat4P;
    return glm::translate(glm::mat4(1.0f), glm::vec3(l_oCam.m_v2LensShift, 0.0f)) * l_mat4P;
}

glm::mat4 cBattleStage::f_ViewProj(const sCamera& l_oCam, uint32_t l_uWidth, uint32_t l_uHeight, float l_fMoreFovDeg) {
    const float l_fAspect = float(std::max(1u, l_uWidth)) / float(std::max(1u, l_uHeight));
    return f_Lens(l_oCam, std::min(170.0f, l_oCam.m_fFovYDeg + l_fMoreFovDeg), l_fAspect) *
           glm::lookAt(l_oCam.m_v3Eye, l_oCam.m_v3Look, glm::vec3(0, 1, 0));
}

// The instanced walls (docs/gameplay/24 §8.2): each face and top kept when its box, or its shadow on the ground (the
// moon's, when it casts shadows), is inside one of the views. Run only when the host's key changes, not every frame.
void cBattleStage::f_CullWalls(uint64_t l_u64Key, const std::vector<glm::mat4>& l_vViewProj, bool l_bShadows) {
    if (!m_spWallModel) return;
    const auto l_oT0 = std::chrono::steady_clock::now();
    m_u64WallKey = l_u64Key;
    m_iWallCulls++;
    // the moon's shadow: a point at height h falls h * off away on the ground
    glm::vec2 l_v2Off(0.0f);
    bool l_bShadow = false;
#if !defined(__ANDROID__)   // (no shadow maps there: f_Draw)
    if (l_bShadows && !m_oLook.m_vLights.empty() && m_oLook.m_vLights[0].m_eType == cGltfRenderer::sLight::eType::Directional && m_oLook.m_vLights[0].m_bCastShadows &&
        m_oLook.m_bShadows) {
        const glm::vec3 l_v3D = m_oLook.m_vLights[0].m_v3Direction;
        if (l_v3D.y < -0.05f) { l_v2Off = glm::vec2(l_v3D.x, l_v3D.z) / -l_v3D.y; l_bShadow = true; }
    }
#endif
    std::vector<glm::mat4>* l_arrOut[2] = {nullptr, nullptr};
    if (m_iWallNode >= 0) l_arrOut[0] = &m_spWallModel->m_oModel.m_vNodes[(size_t)m_iWallNode].m_vInstances;
    if (m_iTopNode >= 0) l_arrOut[1] = &m_spWallModel->m_oModel.m_vNodes[(size_t)m_iTopNode].m_vInstances;
    for (std::vector<glm::mat4>* l_pV : l_arrOut) if (l_pV) l_pV->clear();
    m_iWallShown = 0;
    for (const sWallPiece& l_oW : m_vWallPieces) {
        glm::vec3 l_v3Min = l_oW.m_v3Min, l_v3Max = l_oW.m_v3Max;
        if (l_bShadow) {   // its box and its shadow's
            const glm::vec3 l_v3S(l_v2Off.x * l_oW.m_v3Max.y, 0.0f, l_v2Off.y * l_oW.m_v3Max.y);
            l_v3Min = glm::min(l_v3Min, glm::vec3(l_oW.m_v3Min.x + l_v3S.x, 0.0f, l_oW.m_v3Min.z + l_v3S.z));
            l_v3Max = glm::max(l_v3Max, glm::vec3(l_oW.m_v3Max.x + l_v3S.x, 0.0f, l_oW.m_v3Max.z + l_v3S.z));
        }
        bool l_bIn = l_vViewProj.empty();   // (no views: every piece)
        for (const glm::mat4& l_mat4Vp : l_vViewProj) if (toms::f_BoxInView(l_mat4Vp, l_v3Min, l_v3Max)) { l_bIn = true; break; }
        if (!l_bIn) continue;
        std::vector<glm::mat4>* l_pV = l_arrOut[l_oW.m_bTop ? 1 : 0];
        if (l_pV) { l_pV->push_back(l_oW.m_mat4Place); m_iWallShown++; }
    }
    // nothing of a kind in view: one piece of nothing (an empty list would draw the bare piece once, not instanced)
    for (std::vector<glm::mat4>* l_pV : l_arrOut) if (l_pV && l_pV->empty()) l_pV->push_back(glm::mat4(0.0f));
    // what it cost: the first, then every 20th (stderr; docs/gameplay/24 §8.2)
    const double l_dUs = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - l_oT0).count();
    m_dWallCullUs += l_dUs;
    if (m_iWallCulls == 1 || m_iWallCulls % 20 == 0)
        std::fprintf(stderr, "[walk3d] walls: cull %d kept %d of %zu pieces in %.0f us (average %.0f us)\n", m_iWallCulls, m_iWallShown,
                     m_vWallPieces.size(), l_dUs, m_dWallCullUs / m_iWallCulls);
}

glm::mat4 cBattleStage::f_Draw(float l_fDtSeconds, uint32_t l_uWidth, uint32_t l_uHeight, const sCamera& l_oCam, const std::vector<glm::vec4>& l_vShadows) {
    if (!m_bReady || l_uWidth == 0 || l_uHeight == 0) return glm::mat4(1.0f);
    cGltfRenderer::sFrame l_oF = m_oLook;
    const float l_fAspect = float(l_uWidth) / float(l_uHeight);
    l_oF.m_v3Eye = l_oCam.m_v3Eye;
    l_oF.m_mat4View = glm::lookAt(l_oCam.m_v3Eye, l_oCam.m_v3Look, glm::vec3(0, 1, 0));
    l_oF.m_mat4Proj = f_Lens(l_oCam, l_oCam.m_fFovYDeg, l_fAspect);
    l_oF.m_v3BoundsMin = m_v3BoundsMin;
    l_oF.m_v3BoundsMax = m_v3BoundsMax;
    l_oF.m_fExposure *= 1.0f - 0.82f * glm::clamp(l_oCam.m_fDim, 0.0f, 1.0f);
    // the moon (clouds passing), then the fires and the flashes as point lights (no shadows: one each costs 6 maps)
    if (!l_oF.m_vLights.empty()) l_oF.m_vLights[0].m_fIntensity *= l_oCam.m_fMoon;
    l_oF.m_fEnvironmentIntensity *= 0.55f + 0.45f * l_oCam.m_fMoon;
    for (const sCamera::sPoint& l_oP : l_oCam.m_vPoints) {
        if (l_oCam.m_bLight) break;   // (light: the moon only; each point light costs every pixel)
        if ((int)l_oF.m_vLights.size() >= cGltfRenderer::m_iMaxLights) break;
        cGltfRenderer::sLight l_oL;
        l_oL.m_eType = cGltfRenderer::sLight::eType::Point;
        l_oL.m_v3Position = l_oP.m_v3Pos;
        l_oL.m_v3Color = l_oP.m_v3Color;
        l_oL.m_fIntensity = l_oP.m_fIntensity;
        l_oL.m_fRange = l_oP.m_fRange;
        l_oL.m_bCastShadows = false;
        l_oF.m_vLights.push_back(l_oL);
    }
    m_fShown = std::min(1.0f, m_fShown + l_fDtSeconds / 0.45f);   // a battle opens on darkness, the stage fades in
    l_oF.m_fExposure *= m_fShown * m_fShown * (3.0f - 2.0f * m_fShown);
#if TOMS_GAMMA_SPACE
    l_oF.m_bSrgbOut = true;     // no sRGB backbuffer (the web, Android): the shader encodes
#else
    l_oF.m_bSrgbOut = false;    // the desktop backbuffer is sRGB
#endif
#if defined(__ANDROID__)
    l_oF.m_bShadows = false;
#else
    l_oF.m_iShadowMapSize = 2048;
#endif
    if (l_oCam.m_bLight) l_oF.m_bShadows = false;   // (light: no shadow maps: 41 draws and a 2048 map fewer)
    if (!l_oCam.m_bShadows) l_oF.m_bShadows = false;   // Settings > Graphics > Shadows: off
    l_oF.m_bSimpleLight = l_oCam.m_bSimpleLight;          // Settings > Graphics > Lighting: simple
    l_oF.m_bLiteShader = l_oCam.m_bLiteShader;
    l_oF.m_fLodPixels = l_oCam.m_fLodPixels;
    l_oF.m_iEdgeSamples = l_oCam.m_iEdgeSamples;          // Settings > Graphics > Smooth edges
    l_oF.m_oFinish.m_bOn = l_oF.m_oFinish.m_bOn && l_oCam.m_bHdr;   // Settings > Graphics > Film light, Glow, Distant haze
    l_oF.m_oFinish.m_iGlow = l_oCam.m_iGlow;
    if (!l_oCam.m_bContactShade) l_oF.m_oFinish.m_fShade = 0.0f;   // Settings > Graphics > Contact shading, Sun shadows
    if (!l_oCam.m_bSunAreas) l_oF.m_iSunAreas = 1;
    if (l_oF.m_iSunAreas >= 3 && l_oF.m_bShadows) l_oF.m_iShadowMapSize = 4096;   // (each area a quarter of it)
    if (!l_oCam.m_bHaze) l_oF.m_oHaze.m_fDensity = 0.0f;
    l_oF.m_bReflections = l_oF.m_bReflections && l_oCam.m_bReflections && l_oF.m_oFinish.m_bOn;   // Settings > Graphics > Reflections, Light in the air
    if (!l_oCam.m_bShafts || !l_oF.m_oFinish.m_bOn) l_oF.m_oAir.m_fShafts = l_oF.m_oAir.m_fFireGlow = 0.0f;
    l_oF.m_uTargetW = l_oCam.m_uTargetW;                  // Settings > Graphics > 3D resolution
    l_oF.m_uTargetH = l_oCam.m_uTargetH;
    if (++m_iFramesDrawn == 3) {   // (the stats are the frame before's: once, so the log says what the stage costs)
        const cGltfRenderer::sStats& l_oS = m_oRenderer.f_Stats();
        std::fprintf(stderr, "[battle3d] a frame: %d draw calls, %d shadow draws; out of view: %d draws, %d shadow draws\n", l_oS.m_iDrawCalls,
                     l_oS.m_iShadowDraws, l_oS.m_iOutOfView, l_oS.m_iShadowOutOfView);
    }
    // the outline's light: the main light's colour, half of it white
    if (!l_oF.m_vLights.empty()) {
        const glm::vec3 l_v3C = l_oF.m_vLights[0].m_v3Color;
        m_v3RimLight = l_v3C / std::max(0.001f, std::max(l_v3C.r, std::max(l_v3C.g, l_v3C.b))) * 0.5f + 0.5f;
    }
    m_v3Eye = l_oCam.m_v3Eye;
    m_fExposure = l_oF.m_fExposure;
    uint32_t l_uClear = 0x05060cff;
    l_oF.m_v4SeeThrough = l_oCam.m_v4SeeThrough;   // (first person: the walls hiding the hero, docs/gameplay/29)
    l_oF.m_fSeeThroughAlpha = l_oCam.m_fSeeThroughAlpha;
    const sCamera::sFog& l_oFog = l_oCam.m_oFog;
    if (l_oFog.m_bOn && l_oFog.m_fFade > 0.0f) {
        l_oF.m_v2FogCenter = l_oFog.m_v2Center;
        l_oF.m_fFogClear = std::max(0.0f, l_oFog.m_fClear);
        l_oF.m_fFogFade = std::max(l_oF.m_fFogClear + 0.01f, l_oFog.m_fFade);
        l_oF.m_v3FogColor = l_oFog.m_v3Color;
        l_oF.m_fFogSeenBright = l_oFog.m_fSeenBright;
        l_oF.m_bFogCheap = l_oFog.m_bCheap;
        if (l_oFog.m_pSeen) m_oRenderer.f_SetFogSeen(l_oFog.m_iW, l_oFog.m_iH, *l_oFog.m_pSeen, l_oFog.m_iVersion);
        // behind the floor (past its edges) the same fog: the clear colour as the shader writes it
        auto l_fnByte = [&](float l_fC) {
            float l_fV = std::clamp(l_fC, 0.0f, 1.0f);
            if (l_oF.m_bSrgbOut) l_fV = std::pow(l_fV, 1.0f / 2.2f);
            return (uint32_t)std::lround(l_fV * 255.0f);
        };
        l_uClear = (l_fnByte(l_oFog.m_v3Color.r) << 24) | (l_fnByte(l_oFog.m_v3Color.g) << 16) | (l_fnByte(l_oFog.m_v3Color.b) << 8) | 0xffu;
    }
    l_oF.m_fWindTime = m_fFlowTime;
    if (!l_vShadows.empty()) l_oF.m_v4Push = glm::vec4(glm::vec3(l_vShadows[0]), 0.75f);   // (the first is the hero's: the grass leans away from him)
    m_oRenderer.begin(m_u16FirstView, l_oF, l_uWidth, l_uHeight, l_uClear);
    if (m_spGround) m_oRenderer.f_Draw(*m_spGround->m_spGpu, m_spGround->m_oPose, glm::mat4(1.0f), false);
    f_MoveLiquids(l_fDtSeconds);
    for (sProp& l_oP : m_vProps) {
        f_ChoosePlaces(l_oP, l_oF.m_mat4Proj * l_oF.m_mat4View);
        if (l_oP.m_fEyeClear > 0.0f && glm::length(glm::vec2(l_oP.m_mat4Place[3].x - m_v3Eye.x, l_oP.m_mat4Place[3].z - m_v3Eye.z)) < l_oP.m_fEyeClear) {   // (its shadow stays)
            if (l_oP.m_bCastShadows) m_oRenderer.f_DrawShadow(*l_oP.m_spModel->m_spGpu, l_oP.m_spPose ? *l_oP.m_spPose : l_oP.m_spModel->m_oPose, l_oP.m_mat4Place);
            continue;
        }
        glm::mat4 l_mat4Place = l_oP.m_bAfloat ? glm::translate(l_oP.m_mat4Place, glm::vec3(0.0f, 0.05f * std::sin(m_fFlowTime * 1.7f), 0.0f)) : l_oP.m_mat4Place;
        if (l_oP.m_fSpin != 0.0f) l_mat4Place = glm::rotate(l_mat4Place, l_oP.m_fSpin * m_fFlowTime, glm::vec3(0, 0, 1));
        m_oRenderer.f_SetNoFog(l_oP.m_bNoFog);
        m_oRenderer.f_Draw(*l_oP.m_spModel->m_spGpu, l_oP.m_spPose ? *l_oP.m_spPose : l_oP.m_spModel->m_oPose, l_mat4Place, l_oP.m_bCastShadows && !l_oP.m_bNoFog);
    }
    m_oRenderer.f_SetNoFog(false);
    f_DrawMeadow(l_oF.m_mat4Proj * l_oF.m_mat4View, l_oCam.m_fGrass);
    if (l_oF.m_v4SeeThrough.w > 0.0f)   // the walls in front of the hero, half there, over him (docs/gameplay/29)
        for (const sProp& l_oP : m_vProps) if (!l_oP.m_bNoFog)
            m_oRenderer.f_DrawSeeThrough(*l_oP.m_spModel->m_spGpu, l_oP.m_spPose ? *l_oP.m_spPose : l_oP.m_spModel->m_oPose, l_oP.m_mat4Place);
    if (m_spShadow)   // a soft disc on the ground under each fighter (blended: drawn after the opaque stage)
        for (const glm::vec4& l_v4S : l_vShadows) {
            const glm::mat4 l_mat4M = glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(l_v4S.x, l_v4S.y + 0.01f, l_v4S.z)),
                                                 glm::vec3(l_v4S.w * 2.0f, 1.0f, l_v4S.w * 1.3f));
            m_oRenderer.f_Draw(*m_spShadow->m_spGpu, m_spShadow->m_oPose, l_mat4M, false);
        }
    return l_oF.m_mat4Proj * l_oF.m_mat4View;
}

// The game's world groups (BgfxRenderer::f_WorldGroups: the fighters' and the fires' sprites, already in metres) into
// this frame's scene: each run a draw, lit by the stage's lights (a lit group) with a little of its own light, sorted
// among the blended draws by its distance -- a bit nearer than its middle, so the shadow disc under it goes first, and
// each run after the one before (the order it was drawn in 2D).
void cBattleStage::f_DrawSprites(const std::vector<sWorldGroup>& l_vGroups) {
    if (!m_bReady) return;
    std::vector<cGltfRenderer::sSpriteVertex> l_vV;
    for (const sWorldGroup& l_oG : l_vGroups) {
        if (l_oG.m_vVerts.empty() || l_oG.m_vRuns.empty()) continue;
        l_vV.resize(l_oG.m_vVerts.size());
        glm::vec3 l_v3Min(1e30f), l_v3Max(-1e30f);
        for (size_t l_nI = 0; l_nI < l_oG.m_vVerts.size(); l_nI++) {
            const sWorldVertex& l_oW = l_oG.m_vVerts[l_nI];
            l_vV[l_nI].m_v3Pos = glm::vec3(l_oW.m_fX, l_oW.m_fY, l_oW.m_fZ);
            l_vV[l_nI].m_v2Uv = glm::vec2(l_oW.m_fU, l_oW.m_fV);
            l_vV[l_nI].m_v4Color = glm::vec4(l_oW.m_fR, l_oW.m_fG, l_oW.m_fB, l_oW.m_fA);
            l_v3Min = glm::min(l_v3Min, l_vV[l_nI].m_v3Pos);
            l_v3Max = glm::max(l_v3Max, l_vV[l_nI].m_v3Pos);
        }
        const glm::vec3 l_v3N(l_oG.m_arrMat[8], l_oG.m_arrMat[9], l_oG.m_arrMat[10]);   // the matrix's third column: the plane's normal
        const float l_fDist = std::max(0.0f, glm::length((l_v3Min + l_v3Max) * 0.5f - m_v3Eye) - 0.3f);
        for (size_t l_nR = 0; l_nR < l_oG.m_vRuns.size(); l_nR++) {
            const sWorldRun& l_oR = l_oG.m_vRuns[l_nR];
            if (l_oR.m_uIndexCount < 3) continue;
            cGltfRenderer::sSprites l_oS;
            l_oS.m_pVerts = l_vV.data();
            l_oS.m_uVertexCount = (uint32_t)l_vV.size();
            l_oS.m_pIdx = l_oG.m_vIdx.data() + l_oR.m_uFirstIndex;
            l_oS.m_uIndexCount = l_oR.m_uIndexCount;
            l_oS.m_u16Texture = l_oR.m_u16Texture;
            l_oS.m_bLinear = l_oR.m_bLinear;
            l_oS.m_bLit = l_oG.m_bLit;
            l_oS.m_bAdditive = l_oR.m_bAdditive;
            l_oS.m_iFogKind = l_oG.m_iFog;
            l_oS.m_v3Normal = glm::length(l_v3N) > 1e-6f ? glm::normalize(l_v3N) : glm::vec3(0.0f, 0.0f, 1.0f);
            l_oS.m_v3Emissive = glm::vec3(m_fSpriteGlow / std::max(0.05f, m_fExposure));   // as bright on any stage
            l_oS.m_fSortDistance = std::max(0.0f, l_fDist - 0.001f * (float)l_nR);
            m_oRenderer.f_DrawSprites(l_oS);
        }
    }
}

void cBattleStage::f_DrawFigures(const std::vector<sWorldModel>& l_vModels) {
    if (!m_bReady) return;
    for (const sWorldModel& l_oW : l_vModels) {
        cGltfRenderer::sGpuModel* l_pGpu = l_oW.m_spModel ? m_spModels->f_Figure(l_oW.m_spModel, l_oW.m_iSmooth, m_oRenderer) : nullptr;
        if (!l_pGpu) continue;
        cGltfRenderer::sFigureLook l_oLook;
        l_oLook.m_v4Tint = glm::make_vec4(l_oW.m_arrTint);
        l_oLook.m_fEmissive = g_fFigureEmissive / std::max(0.05f, m_fExposure);   // (glowing parts: as bright in every place)
        l_oLook.m_fGlow = m_fSpriteGlow * g_fFigureGlow / std::max(0.05f, m_fExposure);   // (the sprites', less: a model shows its own shading)
        l_oLook.m_iFogKind = l_oW.m_iFogKind;
        l_oLook.m_v3Rim = m_v3RimLight * (l_oW.m_fRim / std::max(0.05f, m_fExposure));   // as bright on any stage
        l_oLook.m_fSoft = l_oW.m_fSoft;
        l_oLook.m_fShine = l_oW.m_fShine;
        l_oLook.m_fSkin = l_oW.m_fSkin;
        l_oLook.m_fWet = l_oW.m_fWet;
        m_oRenderer.f_DrawFigure(*l_pGpu, *l_oW.m_pPose, glm::make_mat4(l_oW.m_arrPlace), l_oLook);
    }
}

}  // namespace toms::next
