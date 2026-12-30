// tree_field.cpp -- see tree_field.h.
#include "tree_field.h"

#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_names.h"
#include "ground_mesh.h"
#include "view_cull.h"

#include <glm/gtc/matrix_transform.hpp>
#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <random>

namespace toms::next {

static constexpr float g_fFromTown = 5.0f;      // the woods begin so many metres past where one can walk
static constexpr float g_fSingleNear = 3.0f;    // a single tree keeps its leaves so much farther than the woods (on the whole town's picture, too), ...
static constexpr float g_fSingleFew = 1.2f;     // ... on a phone hardly farther
static constexpr float g_fShadeMore = 24.0f;    // the woods throw shadows so many metres past where their far copies begin
static constexpr float g_fFew = 0.7f;           // (a share of the woods below this is a phone's)

int cTreeField::f_Kind(const std::string& l_strName) const {
    for (size_t l_nK = 0; l_nK < m_vKinds.size(); l_nK++) if (m_vKinds[l_nK].m_strName == l_strName) return (int)l_nK;
    return -1;
}

bool cTreeField::f_Make(const nlohmann::json& l_jWoods, const nlohmann::json& l_jTrees, const cGroundPlan& l_oPlan, gltf::sModel& l_oKit, std::string& l_strError) {
    for (size_t l_nN = 0; l_nN < l_oKit.m_vNodes.size(); l_nN++) {
        const gltf::sNode& l_oN = l_oKit.m_vNodes[l_nN];
        if (l_oN.m_iMesh < 0) continue;
        sKind l_oK;
        l_oK.m_strName = l_oN.m_strName;
        l_oK.m_nNode = l_oK.m_nFar = l_nN;
        for (const gltf::sPrimitive& l_oP : l_oKit.m_vMeshes[(size_t)l_oN.m_iMesh].m_vPrimitives) {
            l_oK.m_fRadius = std::max({l_oK.m_fRadius, l_oP.m_v3BoundsMax.x, -l_oP.m_v3BoundsMin.x, l_oP.m_v3BoundsMax.z});
            l_oK.m_fHeight = std::max(l_oK.m_fHeight, l_oP.m_v3BoundsMax.y);
            if (l_oP.m_iMaterial >= 0 && l_oKit.m_vMaterials[(size_t)l_oP.m_iMaterial].m_strName == tree::g_pszLeaves) l_oK.m_fCrown = std::min(l_oK.m_fCrown, l_oP.m_v3BoundsMin.y);
        }
        const int l_iNear = l_oK.m_strName.size() > tree::g_strFar.size() ? f_Kind(l_oK.m_strName.substr(0, l_oK.m_strName.size() - tree::g_strFar.size())) : -1;
        if (l_iNear >= 0) m_vKinds[(size_t)l_iNear].m_nFar = l_nN;   // (the file has each kind's near node first)
        else m_vKinds.push_back(std::move(l_oK));
    }
    for (gltf::sMaterial& l_oM : l_oKit.m_vMaterials) if (l_oM.m_strName == tree::g_pszLeaves) l_oM.m_fSway = 1.0f;
    m_fNear = l_jWoods.value(toms::field::g_pszNear, m_fNear);

    auto l_fnAdd = [&](size_t l_nKind, const glm::vec2& l_v2At, float l_fTurn, float l_fScale, bool l_bSingle) {
        sTree l_oT;
        l_oT.m_mat4Place = glm::translate(glm::mat4(1.0f), glm::vec3(l_v2At.x, l_oPlan.f_Height(l_v2At), l_v2At.y));
        l_oT.m_mat4Place = glm::scale(glm::rotate(l_oT.m_mat4Place, l_fTurn, glm::vec3(0, 1, 0)), glm::vec3(l_fScale));
        l_oT.m_nKind = l_nKind;
        l_oT.m_fScale = l_fScale;
        l_oT.m_bSingle = l_bSingle;
        m_vTrees.push_back(l_oT);
    };
    for (const nlohmann::json& l_jT : l_jTrees) {
        const int l_iK = f_Kind(l_jT.value(toms::field::g_pszKind, std::string()));
        if (l_iK < 0) { l_strError = "no tree of the kind \"" + l_jT.value(toms::field::g_pszKind, std::string()) + "\""; return false; }
        l_fnAdd((size_t)l_iK, {l_jT[toms::field::g_pszAt][0].get<float>(), l_jT[toms::field::g_pszAt][1].get<float>()}, glm::radians(l_jT.value(toms::field::g_pszTurn, 0.0f)), l_jT.value(toms::field::g_pszScale, 1.0f), true);
    }
    m_nSingle = m_vTrees.size();

    std::vector<size_t> l_vGrow;
    const nlohmann::json l_jKinds = l_jWoods.value(toms::field::g_pszKinds, nlohmann::json::array());
    for (const nlohmann::json& l_jK : l_jKinds) {
        const int l_iK = f_Kind(l_jK.get<std::string>());
        if (l_iK < 0) { l_strError = "no tree of the kind \"" + l_jK.get<std::string>() + "\""; return false; }
        l_vGrow.push_back((size_t)l_iK);
    }
    if (l_vGrow.empty()) return true;
    const float l_fReach = l_jWoods.value(toms::field::g_pszReach, 60.0f), l_fThick = l_jWoods.value(toms::field::g_pszThick, 1.5f) * 0.01f;
    const glm::vec2 l_v2From = l_oPlan.f_From() - l_fReach, l_v2Side = l_oPlan.f_To() + l_fReach - l_v2From;
    std::minstd_rand l_oDice(20261227u);
    auto l_fnRoll = [&] { return (float)(l_oDice() % 10007u) / 10006.0f; };
    const int l_iTries = (int)(l_v2Side.x * l_v2Side.y * l_fThick * 2.0f);   // (half of them fall in a clearing)
    for (int l_iI = 0; l_iI < l_iTries; l_iI++) {
        const glm::vec2 l_v2At = l_v2From + l_v2Side * glm::vec2(l_fnRoll(), l_fnRoll());
        const float l_fTurn = l_fnRoll() * 6.2831853f, l_fBig = l_fnRoll(), l_fWhich = l_fnRoll(), l_fLuck = l_fnRoll();
        const float l_fOut = glm::length(glm::max(glm::max(l_oPlan.f_From() - l_v2At, l_v2At - l_oPlan.f_To()), glm::vec2(0.0f)));
        const float l_fClump = f_SoftNoise(l_v2At * 0.07f + 23.0f);   // thick here, a clearing there
        if (l_fOut < g_fFromTown || l_fLuck > glm::smoothstep(0.30f, 0.72f, l_fClump)) continue;
        // (trees of a kind stand together)
        const float l_fPick = glm::fract(f_SoftNoise(l_v2At * 0.05f + 71.0f) * 2.3f + 0.3f * l_fWhich);
        l_fnAdd(l_vGrow[std::min((size_t)(l_fPick * (float)l_vGrow.size()), l_vGrow.size() - 1)], l_v2At, l_fTurn, 0.8f + 0.65f * l_fBig, false);
    }
    return true;
}

void cTreeField::f_Empty(gltf::sModel& l_oKit, const std::vector<sKind>& l_vKinds) {
    for (const sKind& l_oK : l_vKinds) for (size_t l_nN : {l_oK.m_nNode, l_oK.m_nFar}) l_oKit.m_vNodes[l_nN].m_vInstances.clear();
}

// (a node without a place would be drawn once, at the origin: a place of no size)
void cTreeField::f_Fill(gltf::sModel& l_oKit, const std::vector<sKind>& l_vKinds) {
    for (const sKind& l_oK : l_vKinds)
        for (size_t l_nN : {l_oK.m_nNode, l_oK.m_nFar})
            if (l_oKit.m_vNodes[l_nN].m_vInstances.empty()) l_oKit.m_vNodes[l_nN].m_vInstances.push_back(glm::mat4(0.0f));
}

size_t cTreeField::f_Used(float l_fShare) const {
    return m_nSingle + (size_t)((float)(m_vTrees.size() - m_nSingle) * std::clamp(l_fShare, 0.0f, 1.0f));
}

bool cTreeField::f_EyeInLeaves(const sTree& l_oT, const glm::vec3& l_v3Eye) const {
    const sKind& l_oK = m_vKinds[l_oT.m_nKind];
    const glm::vec3 l_v3At(l_oT.m_mat4Place[3]);
    const float l_fR = l_oK.m_fRadius * l_oT.m_fScale, l_fH = l_oK.m_fHeight * l_oT.m_fScale;
    return glm::length(glm::vec2(l_v3At.x - l_v3Eye.x, l_v3At.z - l_v3Eye.z)) < l_fR + 0.3f && l_v3Eye.y < l_v3At.y + l_fH + 0.3f &&
           l_v3Eye.y > l_v3At.y + l_oK.m_fCrown * l_oT.m_fScale - 0.3f;
}

void cTreeField::f_Choose(gltf::sModel& l_oNear, gltf::sModel& l_oFar, const glm::vec3& l_v3Eye, const glm::mat4& l_mat4ViewProj, float l_fShare) const {
    f_Empty(l_oNear, m_vKinds);
    f_Empty(l_oFar, m_vKinds);
    const float l_fSingle = l_fShare < g_fFew ? g_fSingleFew : g_fSingleNear;
    const size_t l_nUse = f_Used(l_fShare);
    for (size_t l_nI = 0; l_nI < l_nUse; l_nI++) {
        const sTree& l_oT = m_vTrees[l_nI];
        if (f_EyeInLeaves(l_oT, l_v3Eye)) continue;
        const sKind& l_oK = m_vKinds[l_oT.m_nKind];
        const glm::vec3 l_v3At(l_oT.m_mat4Place[3]);
        const float l_fR = l_oK.m_fRadius * l_oT.m_fScale, l_fH = l_oK.m_fHeight * l_oT.m_fScale;
        const bool l_bNear = glm::length(l_v3At - l_v3Eye) < m_fNear * (l_oT.m_bSingle ? l_fSingle : 1.0f);
        const size_t l_nNode = l_bNear ? l_oK.m_nNode : l_oK.m_nFar;
        if (l_bNear || l_oT.m_bSingle) l_oNear.m_vNodes[l_nNode].m_vInstances.push_back(l_oT.m_mat4Place);   // (also behind the eye: its shadow)
        else if (toms::f_BoxInView(l_mat4ViewProj, l_v3At - glm::vec3(l_fR, 0.5f, l_fR), l_v3At + glm::vec3(l_fR, l_fH, l_fR))) l_oFar.m_vNodes[l_nNode].m_vInstances.push_back(l_oT.m_mat4Place);
    }
    f_Fill(l_oNear, m_vKinds);
    f_Fill(l_oFar, m_vKinds);
}

bool cTreeField::f_ChooseShade(gltf::sModel& l_oNear, const glm::vec3& l_v3Eye, float l_fShare) const {
    f_Empty(l_oNear, m_vKinds);
    bool l_bAny = false;
    const size_t l_nUse = f_Used(l_fShare);
    for (size_t l_nI = 0; l_nI < l_nUse; l_nI++) {
        const sTree& l_oT = m_vTrees[l_nI];
        const sKind& l_oK = m_vKinds[l_oT.m_nKind];
        const bool l_bIn = f_EyeInLeaves(l_oT, l_v3Eye);
        const float l_fFar = glm::length(glm::vec3(l_oT.m_mat4Place[3]) - l_v3Eye);
        if (!l_bIn && (l_oT.m_bSingle || l_fFar < m_fNear || l_fFar > m_fNear + g_fShadeMore)) continue;
        l_oNear.m_vNodes[l_bIn ? l_oK.m_nNode : l_oK.m_nFar].m_vInstances.push_back(l_oT.m_mat4Place);
        l_bAny = true;
    }
    f_Fill(l_oNear, m_vKinds);
    return l_bAny;
}

}  // namespace toms::next
