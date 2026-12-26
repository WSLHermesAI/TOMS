#include "extra_models.h"

#include "gltf_pick.h"

#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace toms {

namespace {

std::string f_FileName(const std::string& l_strFile) {
    const size_t l_nSlash = l_strFile.find_last_of("/\\");
    return l_nSlash == std::string::npos ? l_strFile : l_strFile.substr(l_nSlash + 1);
}

void f_PoseAt(sOpenModel& l_oM, double l_dTime) {
    f_PoseModel(l_oM.m_oPose, *l_oM.m_upModel, l_oM.m_vPlaying, l_oM.m_mapManualWeights, l_oM.m_mapEdits, l_dTime);
}

// The box over the animation, sampled at a few times (as the viewer frames the active model).
void f_Measure(sOpenModel& l_oM) {
    const float l_fDur = l_oM.m_upModel->m_vAnimations.empty() ? 0.0f : l_oM.m_upModel->m_vAnimations[0].m_fDuration;
    const int l_iSamples = l_fDur > 0.0f ? 8 : 1;
    bool l_bAny = false;
    for (int l_iK = 0; l_iK < l_iSamples; l_iK++) {
        f_PoseAt(l_oM, (double)l_fDur * l_iK / 8.0);
        glm::vec3 l_v3A, l_v3B;
        if (!l_oM.m_oPose.f_Bounds(l_v3A, l_v3B)) continue;
        l_oM.m_v3Min = l_bAny ? glm::min(l_oM.m_v3Min, l_v3A) : l_v3A;
        l_oM.m_v3Max = l_bAny ? glm::max(l_oM.m_v3Max, l_v3B) : l_v3B;
        l_bAny = true;
    }
}

}  // namespace

void f_PoseModel(gltf::cPose& l_oPose, const gltf::sModel& l_oModel, const std::vector<char>& l_vPlaying,
                 const std::map<std::pair<int, int>, float>& l_mapWeights, const std::map<int, sNodeEdit>& l_mapEdits, double l_dTime) {
    l_oPose.f_Reset();
    for (size_t l_nI = 0; l_nI < l_oModel.m_vAnimations.size(); l_nI++) {
        if (!l_vPlaying[l_nI]) continue;
        const float l_fD = l_oModel.m_vAnimations[l_nI].m_fDuration;
        l_oPose.f_Apply((int)l_nI, l_fD > 0 ? (float)std::fmod(l_dTime, (double)l_fD) : 0.0f);
    }
    for (const auto& [l_pairKey, l_fW] : l_mapWeights) l_oPose.f_SetWeight(l_pairKey.first, (size_t)l_pairKey.second, l_fW);
    for (const auto& [l_iN, l_oE] : l_mapEdits) l_oPose.f_SetLocal(l_iN, l_oE.m_v3T, l_oE.m_qR, l_oE.m_v3S);
    l_oPose.f_UpdateWorld();
}

bool cExtraModels::f_Add(const std::string& l_strFile, next::cGltfRenderer& l_oRenderer, std::string& l_strError) {
    sItem l_oItem;
    sOpenModel& l_oM = l_oItem.m_oModel;
    l_oM.m_upModel = std::make_unique<gltf::sModel>();
    std::string l_strWhy;
    if (!gltf::f_LoadModel(l_strFile, *l_oM.m_upModel, &l_strWhy)) {
        l_strError = l_strFile + ": " + l_strWhy;
        std::fprintf(stderr, "[gltf] %s\n", l_strError.c_str());
        return false;
    }
    l_oM.m_strPath = l_strFile;
    if (const auto l_vClips = gltf::f_ClipFilesFor(l_strFile); l_vClips.size() == 1) gltf::f_ImportClips(l_vClips[0], *l_oM.m_upModel, l_oM.m_oImport, l_strWhy);
    l_oM.m_vPlaying.assign(l_oM.m_upModel->m_vAnimations.size(), 0);
    if (!l_oM.m_vPlaying.empty()) l_oM.m_vPlaying[0] = 1;
    l_oM.m_oPose.f_Bind(l_oM.m_upModel.get());
    l_oM.m_spGpu = l_oRenderer.f_Upload(*l_oM.m_upModel);
    f_Measure(l_oM);
    std::fprintf(stderr, "[gltf] added %s: %zu triangles\n", l_strFile.c_str(), l_oM.m_upModel->f_TriangleCount());
    m_vItems.push_back(std::move(l_oItem));
    return true;
}

void cExtraModels::f_Clear() {
    m_vItems.clear();
    m_iActiveAt = 0;
}

void cExtraModels::f_Layout(glm::vec3& l_v3Min, glm::vec3& l_v3Max) {
    const glm::vec3 l_v3MainMin = l_v3Min, l_v3MainMax = l_v3Max;
    const float l_fMainHeight = l_v3MainMax.y - l_v3MainMin.y;
    float l_fWidest = l_v3MainMax.x - l_v3MainMin.x;
    for (sItem& l_oI : m_vItems) {
        const glm::vec3 l_v3Size = l_oI.m_oModel.m_v3Max - l_oI.m_oModel.m_v3Min;
        l_oI.m_oPlace.m_fScale = m_bSameHeight && l_v3Size.y > 1e-6f && l_fMainHeight > 1e-6f ? l_fMainHeight / l_v3Size.y : 1.0f;
        l_fWidest = std::max(l_fWidest, l_v3Size.x * l_oI.m_oPlace.m_fScale);
    }
    const float l_fGap = 0.2f * l_fWidest;    // the same between all: a swap does not change the row
    auto l_fnPut = [&](sItem& l_oI, bool l_bLeft) {
        const glm::vec3 l_v3A = l_oI.m_oModel.m_v3Min * l_oI.m_oPlace.m_fScale, l_v3B = l_oI.m_oModel.m_v3Max * l_oI.m_oPlace.m_fScale;
        const float l_fX = l_bLeft ? l_v3Min.x - l_fGap - l_v3B.x : l_v3Max.x + l_fGap - l_v3A.x;
        l_oI.m_oPlace.m_v3Offset = glm::vec3(l_fX, l_v3MainMin.y - l_v3A.y, (l_v3MainMin.z + l_v3MainMax.z - l_v3A.z - l_v3B.z) * 0.5f);
        l_v3Min = glm::min(l_v3Min, l_v3A + l_oI.m_oPlace.m_v3Offset);
        l_v3Max = glm::max(l_v3Max, l_v3B + l_oI.m_oPlace.m_v3Offset);
    };
    for (int l_iI = m_iActiveAt - 1; l_iI >= 0; l_iI--) l_fnPut(m_vItems[(size_t)l_iI], true);
    for (int l_iI = m_iActiveAt; l_iI < (int)m_vItems.size(); l_iI++) l_fnPut(m_vItems[(size_t)l_iI], false);
}

void cExtraModels::f_Draw(next::cGltfRenderer& l_oRenderer, double l_dTime) {
    for (sItem& l_oI : m_vItems) {
        if (!l_oI.m_bShown || !l_oI.m_oModel.m_spGpu) continue;
        f_PoseAt(l_oI.m_oModel, l_dTime);
        l_oRenderer.f_Draw(*l_oI.m_oModel.m_spGpu, l_oI.m_oModel.m_oPose,
                           glm::scale(glm::translate(glm::mat4(1.0f), l_oI.m_oPlace.m_v3Offset), glm::vec3(l_oI.m_oPlace.m_fScale)));
    }
}

std::vector<int> cExtraModels::f_Row() const {
    std::vector<int> l_vRow;
    for (int l_iI = 0; l_iI < (int)m_vItems.size(); l_iI++) l_vRow.push_back(l_iI);
    l_vRow.insert(l_vRow.begin() + m_iActiveAt, m_iActiveModel);
    return l_vRow;
}

cExtraModels::sPick cExtraModels::f_Pick(const gltf::sModel& l_oActive, const gltf::cPose& l_oActivePose, int l_iSelected,
                                         const glm::vec3& l_v3Origin, const glm::vec3& l_v3Dir) const {
    struct sHit { gltf::sNodeHit m_oHit; int m_iModel; };
    std::vector<sHit> l_vHits;
    for (const gltf::sNodeHit& l_oH : gltf::f_HitNodes(l_oActive, l_oActivePose, l_v3Origin, l_v3Dir)) l_vHits.push_back({l_oH, m_iActiveModel});
    for (size_t l_nI = 0; l_nI < m_vItems.size(); l_nI++) {
        const sItem& l_oI = m_vItems[l_nI];
        if (!l_oI.m_bShown) continue;
        const float l_fS = l_oI.m_oPlace.m_fScale;   // both parts of the ray scaled: its distances stay the same
        for (const gltf::sNodeHit& l_oH : gltf::f_HitNodes(*l_oI.m_oModel.m_upModel, l_oI.m_oModel.m_oPose, (l_v3Origin - l_oI.m_oPlace.m_v3Offset) / l_fS, l_v3Dir / l_fS))
            l_vHits.push_back({l_oH, (int)l_nI});
    }
    // What is seen first: a box alone counts only where no surface was hit.
    std::stable_sort(l_vHits.begin(), l_vHits.end(), [](const sHit& l_oA, const sHit& l_oB) {
        if (l_oA.m_oHit.m_bSurface != l_oB.m_oHit.m_bSurface) return l_oA.m_oHit.m_bSurface;
        return l_oA.m_oHit.m_fDistance < l_oB.m_oHit.m_fDistance;
    });
    if (l_vHits.empty()) return {};
    if (l_vHits[0].m_iModel == m_iActiveModel) {
        bool l_bPast = false;
        for (const sHit& l_oH : l_vHits) {
            if (l_oH.m_iModel != m_iActiveModel) continue;
            if (l_bPast) return {m_iActiveModel, l_oH.m_oHit.m_iNode};
            l_bPast = l_oH.m_oHit.m_iNode == l_iSelected;
        }
    }
    return {l_vHits[0].m_iModel, l_vHits[0].m_oHit.m_iNode};
}

cExtraModels::sPlace cExtraModels::f_Swap(int l_iModel, sOpenModel& l_oActive) {
    const sPlace l_oPlace = m_vItems[(size_t)l_iModel].m_oPlace;
    const int l_iAt = l_iModel < m_iActiveAt ? l_iModel : l_iModel + 1;   // its place in the whole row
    sItem l_oOld;
    l_oOld.m_oModel = std::move(l_oActive);
    m_vItems.insert(m_vItems.begin() + m_iActiveAt, std::move(l_oOld));
    l_oActive = std::move(m_vItems[(size_t)l_iAt].m_oModel);
    m_vItems.erase(m_vItems.begin() + l_iAt);
    m_iActiveAt = l_iAt;
    return l_oPlace;
}

cExtraModels::sPanelEvent cExtraModels::f_Panel(const std::string& l_strActiveFile, size_t l_nActiveTriangles, const glm::vec3& l_v3ActiveMin,
                                                const glm::vec3& l_v3ActiveMax) {
    sPanelEvent l_oEvent;
    if (m_vItems.empty() || !ImGui::CollapsingHeader("Models side by side", ImGuiTreeNodeFlags_DefaultOpen)) return l_oEvent;
    if (ImGui::Checkbox("same height", &m_bSameHeight)) l_oEvent.m_bLayoutChanged = true;
    int l_iRemove = -1;
    const std::vector<int> l_vRow = f_Row();
    for (size_t l_nI = 0; l_nI < l_vRow.size(); l_nI++) {
        ImGui::PushID((int)l_nI);
        const bool l_bLook = ImGui::SmallButton("look at");
        l_oEvent.m_bLookAt |= l_bLook;
        ImGui::SameLine();
        if (l_vRow[l_nI] == m_iActiveModel) {
            if (l_bLook) l_oEvent.m_v3Min = l_v3ActiveMin, l_oEvent.m_v3Max = l_v3ActiveMax;
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.85f, 0.35f, 1.0f));
            ImGui::TextWrapped("%s (active, %zu triangles)", f_FileName(l_strActiveFile).c_str(), l_nActiveTriangles);
            ImGui::PopStyleColor();
        } else {
            sItem& l_oI = m_vItems[(size_t)l_vRow[l_nI]];
            if (l_bLook) {
                l_oEvent.m_v3Min = l_oI.m_oModel.m_v3Min * l_oI.m_oPlace.m_fScale + l_oI.m_oPlace.m_v3Offset;
                l_oEvent.m_v3Max = l_oI.m_oModel.m_v3Max * l_oI.m_oPlace.m_fScale + l_oI.m_oPlace.m_v3Offset;
            }
            if (ImGui::SmallButton("remove")) l_iRemove = l_vRow[l_nI];
            ImGui::SameLine();
            ImGui::Checkbox("##shown", &l_oI.m_bShown);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("shown");
            ImGui::SameLine();
            ImGui::TextWrapped("%s (%zu triangles)", f_FileName(l_oI.m_oModel.m_strPath).c_str(), l_oI.m_oModel.m_upModel->f_TriangleCount());
        }
        ImGui::PopID();
    }
    if (l_iRemove >= 0) {
        m_vItems.erase(m_vItems.begin() + l_iRemove);
        if (l_iRemove < m_iActiveAt) m_iActiveAt--;
        l_oEvent.m_bLayoutChanged = true;
    }
    return l_oEvent;
}

}  // namespace toms
