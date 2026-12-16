// anim_evaluate.cpp -- a clip at a time: every node's pose in draw order, and the events between two times.
#include "anim_clip.h"

#include <algorithm>
#include <cmath>

namespace toms::anim {

glm::mat4 f_Compose(const glm::vec3& l_v3P, const glm::vec3& l_v3RotDegrees, const glm::vec3& l_v3S) {
    // Column-major: T * Rx * Ry * Rz * S (z applied first). With y down, a positive z angle turns
    // clockwise on screen.
    glm::mat3 l_mat3R(1.0f);
    if (l_v3RotDegrees.z != 0) {
        const float l_fA = glm::radians(l_v3RotDegrees.z), l_fC = std::cos(l_fA), l_fSn = std::sin(l_fA);
        l_mat3R = glm::mat3(l_fC, l_fSn, 0, -l_fSn, l_fC, 0, 0, 0, 1);
    }
    if (l_v3RotDegrees.y != 0) {
        const float l_fA = glm::radians(l_v3RotDegrees.y), l_fC = std::cos(l_fA), l_fSn = std::sin(l_fA);
        l_mat3R = glm::mat3(l_fC, 0, -l_fSn, 0, 1, 0, l_fSn, 0, l_fC) * l_mat3R;
    }
    if (l_v3RotDegrees.x != 0) {
        const float l_fA = glm::radians(l_v3RotDegrees.x), l_fC = std::cos(l_fA), l_fSn = std::sin(l_fA);
        l_mat3R = glm::mat3(1, 0, 0, 0, l_fC, l_fSn, 0, -l_fSn, l_fC) * l_mat3R;
    }
    glm::mat4 l_mat4M(1.0f);
    l_mat4M[0] = glm::vec4(l_mat3R[0] * l_v3S.x, 0);
    l_mat4M[1] = glm::vec4(l_mat3R[1] * l_v3S.y, 0);
    l_mat4M[2] = glm::vec4(l_mat3R[2] * l_v3S.z, 0);
    l_mat4M[3] = glm::vec4(l_v3P, 1);
    return l_mat4M;
}

glm::mat3 f_Flatten(const glm::mat4& l_mat4M) {
    glm::mat3 l_mat3F(1.0f);
    l_mat3F[0] = glm::vec3(l_mat4M[0].x, l_mat4M[0].y, 0);
    l_mat3F[1] = glm::vec3(l_mat4M[1].x, l_mat4M[1].y, 0);
    l_mat3F[2] = glm::vec3(l_mat4M[3].x, l_mat4M[3].y, 1);
    return l_mat3F;
}

std::vector<glm::vec2> f_DeformAt(const sNode& l_oN, float l_fT) {
    const size_t l_nCount = (size_t)l_oN.f_LatticeCols() * (size_t)l_oN.f_LatticeRows();
    std::vector<glm::vec2> l_vOut(l_nCount, glm::vec2(0.0f));
    const auto& l_vKeys = l_oN.m_vDeformKeys;
    if (l_vKeys.empty()) return l_vOut;
    auto l_fnPut = [&](const Deform& l_mapD, float l_fW) {
        for (const auto& [l_iI, l_v2V] : l_mapD)
            if (l_iI >= 0 && (size_t)l_iI < l_nCount) l_vOut[(size_t)l_iI] += l_fW * l_v2V;
    };
    if (l_fT <= l_vKeys.front().m_fT) { l_fnPut(l_vKeys.front().m_oV, 1.0f); return l_vOut; }
    if (l_fT >= l_vKeys.back().m_fT) { l_fnPut(l_vKeys.back().m_oV, 1.0f); return l_vOut; }
    auto l_itIt = std::upper_bound(l_vKeys.begin(), l_vKeys.end(), l_fT, [](float l_fX, const sKey<Deform>& l_oK) { return l_fX < l_oK.m_fT; });
    const sKey<Deform>& l_oB = *l_itIt;
    const sKey<Deform>& l_oA = *(l_itIt - 1);
    const float l_fSpan = l_oB.m_fT - l_oA.m_fT;
    const float l_fF = l_fSpan <= 0 || l_oA.m_oEase.f_IsStepped() ? 0.0f : l_oA.m_oEase.f_Apply((l_fT - l_oA.m_fT) / l_fSpan);
    l_fnPut(l_oA.m_oV, 1.0f - l_fF);   // a point one key leaves out is at 0 there
    l_fnPut(l_oB.m_oV, l_fF);
    return l_vOut;
}

glm::mat4 f_LocalTransform(const sNode& l_oN, float l_fT) { return f_Compose(f_PositionAt(l_oN, l_fT), f_RotationAt(l_oN, l_fT), f_ScaleAt(l_oN, l_fT)); }

namespace {

void f_Walk(const sNode& l_oN, float l_fT, const glm::mat4& l_mat4ParentWorld, const glm::vec4& l_v4ParentColor, bool l_bParentVisible,
          int l_iDepth, float l_fClipTime, std::vector<sNodePose>& l_vOut) {
    const size_t l_nFirst = l_vOut.size();
    bool l_bEnded = false;
    if (l_oN.f_Timed()) l_fT = f_NodeTime(l_oN, l_fT, l_oN.f_FirstKeyTime(), l_oN.f_LastKeyTime(), &l_bEnded);
    sNodePose l_oMe;
    l_oMe.m_pNode = &l_oN;
    l_oMe.m_iDepth = l_iDepth;
    l_oMe.m_mat4World = l_mat4ParentWorld * f_LocalTransform(l_oN, l_fT);
    const glm::vec4 l_v4Own = f_ColorAt(l_oN, l_fT);
    l_oMe.m_v4Color = l_oN.m_bInheritColor ? l_v4ParentColor * l_v4Own : l_v4Own;
    l_oMe.m_bVisible = l_bParentVisible && f_VisibleAt(l_oN, l_fT) && !l_bEnded;
    l_oMe.m_strSprite = f_SpriteAt(l_oN, l_fT);
    l_oMe.m_fTime = l_fT;
    l_oMe.m_fClipTime = l_fClipTime;
    // Children in order (stable: equal orders keep their list order). Most nodes' children all have order 0: in list
    // order, with no sorting (and no allocation -- evaluate runs for every afterimage, every frame).
    const bool l_bOrdered = std::all_of(l_oN.m_vChildren.begin(), l_oN.m_vChildren.end(), [](const sNode& l_oC) { return l_oC.m_iOrder == 0; });
    std::vector<const sNode*> l_vKids;
    if (!l_bOrdered) {
        for (const sNode& l_oC : l_oN.m_vChildren) l_vKids.push_back(&l_oC);
        std::stable_sort(l_vKids.begin(), l_vKids.end(), [](const sNode* l_pA, const sNode* l_pB) { return l_pA->m_iOrder < l_pB->m_iOrder; });
    }
    const size_t l_nCount = l_oN.m_vChildren.size();
    auto l_fnKid = [&](size_t l_nI) -> const sNode& { return l_bOrdered ? l_oN.m_vChildren[l_nI] : *l_vKids[l_nI]; };
    size_t l_nK = 0;
    for (; l_nK < l_nCount && l_fnKid(l_nK).m_iOrder < 0; l_nK++) f_Walk(l_fnKid(l_nK), l_fT, l_oMe.m_mat4World, l_oMe.m_v4Color, l_oMe.m_bVisible, l_iDepth + 1, l_fClipTime, l_vOut);
    const size_t l_nAt = l_vOut.size();
    l_vOut.push_back(l_oMe);
    for (; l_nK < l_nCount; l_nK++) f_Walk(l_fnKid(l_nK), l_fT, l_oMe.m_mat4World, l_oMe.m_v4Color, l_oMe.m_bVisible, l_iDepth + 1, l_fClipTime, l_vOut);
    l_vOut[l_nAt].m_uFirst = (uint32_t)l_nFirst;
    l_vOut[l_nAt].m_uEnd = (uint32_t)l_vOut.size();
}

void f_CollectEvents(const sNode& l_oN, float l_fT0, float l_fT1, std::vector<std::pair<float, std::string>>& l_vOut) {
    for (const sKey<std::string>& l_oK : l_oN.m_vEventKeys)
        if (l_oK.m_fT > l_fT0 && l_oK.m_fT <= l_fT1) l_vOut.emplace_back(l_oK.m_fT, l_oK.m_oV);
    for (const sNode& l_oC : l_oN.m_vChildren) f_CollectEvents(l_oC, l_fT0, l_fT1, l_vOut);
}

}  // namespace

void f_Evaluate(const sClip& l_oC, float l_fT, std::vector<sNodePose>& l_vOut) {
    l_vOut.clear();
    f_Walk(l_oC.m_oRoot, l_fT, glm::mat4(1.0f), glm::vec4(1.0f), true, 0, l_fT, l_vOut);
}

void f_EventsBetween(const sClip& l_oC, float l_fT0, float l_fT1, std::vector<std::string>& l_vOut) {
    std::vector<std::pair<float, std::string>> l_vFound;
    f_CollectEvents(l_oC.m_oRoot, l_fT0, l_fT1, l_vFound);
    std::stable_sort(l_vFound.begin(), l_vFound.end(), [](const auto& l_oA, const auto& l_oB) { return l_oA.first < l_oB.first; });
    for (auto& l_pairF : l_vFound) l_vOut.push_back(std::move(l_pairF.second));
}

}  // namespace toms::anim
