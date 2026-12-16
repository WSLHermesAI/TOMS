// world_groups.h -- cWorldGroups: the sprites a game draws into the 3D scene (cIRenderer::f_BeginWorld), their triangles
// already in world metres, kept for the host that draws them there (cBattleStage::f_DrawSprites). No bgfx here.
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace toms::next {

struct sWorldVertex { float m_fX, m_fY, m_fZ, m_fU, m_fV, m_fR, m_fG, m_fB, m_fA; };
// A part with one texture and blending, in drawing order.
struct sWorldRun {
    uint16_t m_u16Texture = UINT16_MAX;            // a bgfx texture handle index; UINT16_MAX: none (a solid colour)
    bool m_bLinear = false;                         // sampled linear (f_SetTextureFilter), else point
    bool m_bAdditive = false;
    uint32_t m_uFirstIndex = 0, m_uIndexCount = 0;
};
struct sWorldGroup {
    float m_arrMat[16];                             // design pixels -> world (f_BeginWorld)
    bool m_bLit = true;
    int m_iFog = 0;                                 // f_SetWorldFog: 0 like the floor, 1 only in sight
    std::vector<sWorldVertex> m_vVerts;
    std::vector<uint16_t> m_vIdx;
    std::vector<sWorldRun> m_vRuns;
};

class cWorldGroups {
public:
    void f_Clear();                                    // a new frame
    void f_Begin(const float* l_pMat4, bool l_bLit);   // an inner one (or no matrix): its pixels join the outer group
    bool f_End();                                      // true: the outer group closed
    bool f_Open() const { return m_iOpen >= 0; }
    void f_SetTint(const float* l_pRgba);              // times every colour of the open group
    void f_SetFog(int l_iKind);
    // Triangles in design pixels (positions and uvs: 2 floats a corner, colours: 4) into the open group.
    void f_AddTriangles(const float* l_pXy, const float* l_pUv, const float* l_pRgba, uint32_t l_uVerts, const uint16_t* l_pIdx,
                        uint32_t l_uIdx, uint16_t l_u16Tex, bool l_bLinear, bool l_bAdditive);
    const std::vector<sWorldGroup>& f_Groups() const { return m_vGroups; }

private:
    std::vector<sWorldGroup> m_vGroups;                // this frame's
    int m_iOpen = -1;                                  // the group being drawn into; -1: none
    int m_iDepth = 0;                                  // f_Begin nesting
    float m_arrTint[4] = {1, 1, 1, 1};
};

}  // namespace toms::next
