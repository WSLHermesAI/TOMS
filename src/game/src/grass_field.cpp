// grass_field.cpp -- see grass_field.h.
#include "grass_field.h"

#include "field_keys.h"    // toms::field: every data field by its constant
#include "ground_mesh.h"
#include "view_cull.h"

#include <glm/gtc/matrix_transform.hpp>
#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <random>

namespace toms::next {

static constexpr float g_fSide = 4.0f;        // a cell's side (metres)
static constexpr float g_fBeyond = 14.0f;     // it goes on this far past where one can walk
static constexpr float g_fEyeFree = 1.1f;     // no blade right before the camera

bool cGrassField::f_Make(const nlohmann::json& l_jMeadow, const cGroundPlan& l_oPlan, gltf::sModel& l_oKit) {
    std::vector<size_t> l_vGrass, l_vFlower;
    for (size_t l_nN = 0; l_nN < l_oKit.m_vNodes.size(); l_nN++) {
        if (l_oKit.m_vNodes[l_nN].m_iMesh < 0) continue;
        (l_oKit.m_vNodes[l_nN].m_strName.rfind(toms::field::g_pszFlower, 0) == 0 ? l_vFlower : l_vGrass).push_back(m_vNodes.size());
        m_vNodes.push_back(l_nN);
    }
    if (l_vGrass.empty()) return false;
    for (gltf::sMaterial& l_oM : l_oKit.m_vMaterials) { l_oM.m_fSway = 1.0f; l_oM.m_bDoubleSided = true; }
    const float l_fThick = l_jMeadow.value(toms::field::g_pszThick, 8.0f), l_fFlowers = l_jMeadow.value(toms::field::g_pszFlowers, 5.0f) * 0.01f;
    m_fReach = l_jMeadow.value(toms::field::g_pszReach, m_fReach);
    std::minstd_rand l_oDice(20261226u);
    auto l_fnRoll = [&] { return (float)(l_oDice() % 10007u) / 10006.0f; };
    const glm::vec2 l_v2From = l_oPlan.f_From() - g_fBeyond, l_v2To = l_oPlan.f_To() + g_fBeyond;
    for (float l_fZ = l_v2From.y; l_fZ < l_v2To.y; l_fZ += g_fSide)
        for (float l_fX = l_v2From.x; l_fX < l_v2To.x; l_fX += g_fSide) {
            sCell l_oCell;
            l_oCell.m_v3Min = glm::vec3(l_fX, -0.2f, l_fZ);
            l_oCell.m_v3Max = glm::vec3(l_fX + g_fSide, 1.0f, l_fZ + g_fSide);
            const int l_iN = (int)(l_fThick * g_fSide * g_fSide);
            for (int l_iI = 0; l_iI < l_iN; l_iI++) {
                const glm::vec2 l_v2At(l_fX + l_fnRoll() * g_fSide, l_fZ + l_fnRoll() * g_fSide);
                const float l_fTurn = l_fnRoll() * 6.2831853f, l_fBig = l_fnRoll(), l_fKind = l_fnRoll(), l_fWhich = l_fnRoll();
                const glm::vec3 l_v3K = l_oPlan.f_Kinds(l_v2At);
                const float l_fGreen = 1.0f - std::max(l_v3K.r * 2.2f, l_v3K.g * 1.75f);   // none on a road, short at its edge
                if (l_fGreen < 0.15f || l_oPlan.f_FromWall(l_v2At) < 0.12f) continue;
                const float l_fPatch = f_SoftNoise(l_v2At * 0.22f + 11.0f);                 // high and low, flowers in groups
                const bool l_bFlower = !l_vFlower.empty() && l_fKind < l_fFlowers * 4.0f * std::max(0.0f, l_fPatch * 2.0f - 1.0f) + l_fFlowers * 0.25f;
                const std::vector<size_t>& l_vOf = l_bFlower ? l_vFlower : l_vGrass;
                sTuft l_oT;
                // (flowers of one kind stand together)
                const float l_fPick = l_bFlower ? glm::fract(f_SoftNoise(l_v2At * 0.13f + 47.0f) * 2.7f + 0.15f * l_fWhich) : l_fWhich;
                l_oT.m_nPiece = l_vOf[std::min((size_t)(l_fPick * (float)l_vOf.size()), l_vOf.size() - 1)];
                const float l_fScale = (0.62f + 0.5f * l_fBig) * (0.75f + 0.55f * l_fPatch) * std::min(1.0f, 0.45f + l_fGreen);
                l_oT.m_mat4Place = glm::translate(glm::mat4(1.0f), glm::vec3(l_v2At.x, l_oPlan.f_Height(l_v2At) - 0.015f, l_v2At.y));
                l_oT.m_mat4Place = glm::scale(glm::rotate(l_oT.m_mat4Place, l_fTurn, glm::vec3(0, 1, 0)), glm::vec3(l_fScale));
                l_oCell.m_v3Max.y = std::max(l_oCell.m_v3Max.y, l_oT.m_mat4Place[3].y + 1.0f);
                l_oCell.m_vTufts.push_back(l_oT);
            }
            m_iCount += (int)l_oCell.m_vTufts.size();
            if (!l_oCell.m_vTufts.empty()) m_vCells.push_back(std::move(l_oCell));
        }
    return true;
}

void cGrassField::f_Choose(gltf::sModel& l_oKit, const glm::vec3& l_v3Eye, const glm::mat4& l_mat4ViewProj, float l_fThick) const {
    for (size_t l_nN : m_vNodes) l_oKit.m_vNodes[l_nN].m_vInstances.clear();
    const float l_fReach = m_fReach * (0.4f + 0.6f * std::min(1.0f, l_fThick));   // (a thinner meadow ends nearer, too)
    for (const sCell& l_oC : m_vCells) {
        if (l_fThick <= 0.0f) break;
        const glm::vec3 l_v3Out = glm::max(glm::max(l_oC.m_v3Min - l_v3Eye, l_v3Eye - l_oC.m_v3Max), glm::vec3(0.0f));
        if (glm::dot(l_v3Out, l_v3Out) > l_fReach * l_fReach || !toms::f_BoxInView(l_mat4ViewProj, l_oC.m_v3Min, l_oC.m_v3Max)) continue;
        const size_t l_nUse = (size_t)std::ceil((float)l_oC.m_vTufts.size() * std::min(1.0f, l_fThick));
        for (size_t l_nI = 0; l_nI < l_nUse; l_nI++) {
            const sTuft& l_oT = l_oC.m_vTufts[l_nI];
            const float l_fFar = glm::length(glm::vec3(l_oT.m_mat4Place[3]) - l_v3Eye);
            if (l_fFar > l_fReach || l_fFar < g_fEyeFree) continue;
            const float l_fLeft = 1.0f - glm::smoothstep(0.6f, 1.0f, l_fFar / l_fReach);
            glm::mat4 l_mat4At = l_oT.m_mat4Place;
            if (l_fLeft < 1.0f) l_mat4At = glm::scale(l_mat4At, glm::vec3(0.3f + 0.7f * l_fLeft, l_fLeft, 0.3f + 0.7f * l_fLeft));
            l_oKit.m_vNodes[m_vNodes[l_oT.m_nPiece]].m_vInstances.push_back(l_mat4At);
        }
    }
    // (a piece without a place would be drawn once, at the origin: a place of no size)
    for (size_t l_nN : m_vNodes) if (l_oKit.m_vNodes[l_nN].m_vInstances.empty()) l_oKit.m_vNodes[l_nN].m_vInstances.push_back(glm::mat4(0.0f));
}

}  // namespace toms::next
