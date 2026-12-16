// world_groups.cpp -- see world_groups.h.
#include "world_groups.h"

#include <cstring>
#include <utility>

namespace toms::next {

void cWorldGroups::f_Clear() {
    m_vGroups.clear();
    m_iOpen = -1;
    m_iDepth = 0;
}

void cWorldGroups::f_Begin(const float* l_pMat4, bool l_bLit) {
    if (m_iDepth++ > 0 || !l_pMat4) return;   // (an inner one: its pixels join the outer group)
    sWorldGroup l_oG;
    std::memcpy(l_oG.m_arrMat, l_pMat4, sizeof(l_oG.m_arrMat));
    l_oG.m_bLit = l_bLit;
    m_arrTint[0] = m_arrTint[1] = m_arrTint[2] = m_arrTint[3] = 1.0f;
    m_vGroups.push_back(std::move(l_oG));
    m_iOpen = int(m_vGroups.size() - 1);
}

void cWorldGroups::f_SetTint(const float* l_pRgba) {
    if (l_pRgba) for (int l_iC = 0; l_iC < 4; l_iC++) m_arrTint[l_iC] = l_pRgba[l_iC];
}

void cWorldGroups::f_SetFog(int l_iKind) {
    if (m_iOpen >= 0) m_vGroups[(size_t)m_iOpen].m_iFog = l_iKind;
}

bool cWorldGroups::f_End() {
    if (m_iDepth == 0 || --m_iDepth > 0) return false;
    m_iOpen = -1;
    return true;
}

// Triangles into the open world group: each corner from design pixels to world metres (the group's matrix), a new run
// when the texture or the blending changes (past 16-bit indices: a new group with the same matrix).
void cWorldGroups::f_AddTriangles(const float* l_pXy, const float* l_pUv, const float* l_pRgba, uint32_t l_uVerts, const uint16_t* l_pIdx,
                                  uint32_t l_uIdx, uint16_t l_u16Tex, bool l_bLinear, bool l_bAdditive) {
    if (m_iOpen < 0 || l_uVerts == 0 || l_uIdx == 0 || l_uVerts > 65535u) return;
    if (m_vGroups[(size_t)m_iOpen].m_vVerts.size() + l_uVerts > 65535u) {
        sWorldGroup l_oNext;
        std::memcpy(l_oNext.m_arrMat, m_vGroups[(size_t)m_iOpen].m_arrMat, sizeof(l_oNext.m_arrMat));
        l_oNext.m_bLit = m_vGroups[(size_t)m_iOpen].m_bLit;
        l_oNext.m_iFog = m_vGroups[(size_t)m_iOpen].m_iFog;
        m_vGroups.push_back(std::move(l_oNext));
        m_iOpen = int(m_vGroups.size() - 1);
    }
    sWorldGroup& l_oG = m_vGroups[(size_t)m_iOpen];
    if (l_oG.m_vRuns.empty() || l_oG.m_vRuns.back().m_u16Texture != l_u16Tex || l_oG.m_vRuns.back().m_bAdditive != l_bAdditive ||
        l_oG.m_vRuns.back().m_bLinear != l_bLinear) {
        sWorldRun l_oR;
        l_oR.m_u16Texture = l_u16Tex;
        l_oR.m_bLinear = l_bLinear;
        l_oR.m_bAdditive = l_bAdditive;
        l_oR.m_uFirstIndex = (uint32_t)l_oG.m_vIdx.size();
        l_oG.m_vRuns.push_back(l_oR);
    }
    const float* l_pM = l_oG.m_arrMat;   // column major: world = col0 x + col1 y + col3
    const uint16_t l_u16Base = (uint16_t)l_oG.m_vVerts.size();
    for (uint32_t l_uI = 0; l_uI < l_uVerts; l_uI++) {
        const float l_fX = l_pXy[l_uI * 2], l_fY = l_pXy[l_uI * 2 + 1];
        sWorldVertex l_oV;
        l_oV.m_fX = l_pM[0] * l_fX + l_pM[4] * l_fY + l_pM[12];
        l_oV.m_fY = l_pM[1] * l_fX + l_pM[5] * l_fY + l_pM[13];
        l_oV.m_fZ = l_pM[2] * l_fX + l_pM[6] * l_fY + l_pM[14];
        l_oV.m_fU = l_pUv[l_uI * 2];
        l_oV.m_fV = l_pUv[l_uI * 2 + 1];
        l_oV.m_fR = l_pRgba[l_uI * 4] * m_arrTint[0]; l_oV.m_fG = l_pRgba[l_uI * 4 + 1] * m_arrTint[1];
        l_oV.m_fB = l_pRgba[l_uI * 4 + 2] * m_arrTint[2]; l_oV.m_fA = l_pRgba[l_uI * 4 + 3] * m_arrTint[3];
        l_oG.m_vVerts.push_back(l_oV);
    }
    for (uint32_t l_uI = 0; l_uI < l_uIdx; l_uI++) l_oG.m_vIdx.push_back(uint16_t(l_pIdx[l_uI] + l_u16Base));
    l_oG.m_vRuns.back().m_uIndexCount += l_uIdx;
}

}  // namespace toms::next
