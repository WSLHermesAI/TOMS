// sprite_vertex.h -- the vertices and instances a quad becomes, for the .cpp files in this folder only.
#pragma once
#include "render_iface.h"

#include <bgfx/bgfx.h>

#include <cstdint>

namespace toms::next {

// pos2, uv2, tint4, solid1 -- the four corners of a quad are expanded on the CPU.
struct sSpriteVertex {
    float m_fX, m_fY;
    float m_fU, m_fV;
    float m_fR, m_fG, m_fB, m_fA;
    float m_fSolid;
};

// One instance of the GPU path: what vs_sprite_inst.sc reads as i_data0..3.
struct sQuadInstance {
    float m_fC0x, m_fC0y, m_fC1x, m_fC1y;   // corners 0, 1
    float m_fC2x, m_fC2y, m_fC3x, m_fC3y;   // corners 2, 3
    float m_fU0, m_fV0, m_fU1, m_fV1;       // uv rect; u0 = -1: a solid quad (tint only)
    float m_fR, m_fG, m_fB, m_fA;
};
static_assert(sizeof(sQuadInstance) == 64, "instance stride must be a multiple of 16 bytes");

bgfx::VertexLayout& f_SpriteLayout();     // sSpriteVertex
bgfx::VertexLayout& f_CsInLayout();       // the compute path's input: 4 vec4 per quad
bgfx::VertexLayout& f_CsOutLayout();      // and its output: 3 vec4 per vertex
bgfx::VertexLayout& f_InstanceLayout();   // sQuadInstance in a vertex buffer: 4 vec4 = 64 bytes
bgfx::VertexLayout& f_UnitQuadLayout();   // the shared unit quad: just its corner, (0,0) (1,0) (1,1) (0,1)

constexpr uint32_t g_uChunk = 16384;   // quads per draw on the CPU / compute paths: 65536 vertices, 16-bit indices

// A quad's four corners (x, y each): its own, or its rectangle's written into l_arrTmp.
inline const float* f_Corners(const sQuad& l_oQ, float (&l_arrTmp)[8]) {
    if (l_oQ.m_bHasCorners) return l_oQ.m_arrCorners;
    const float l_fX0 = l_oQ.m_arrRect[0], l_fY0 = l_oQ.m_arrRect[1], l_fX1 = l_fX0 + l_oQ.m_arrRect[2], l_fY1 = l_fY0 + l_oQ.m_arrRect[3];
    const float l_arrC[8] = {l_fX0, l_fY0, l_fX1, l_fY0, l_fX1, l_fY1, l_fX0, l_fY1};
    for (int l_iK = 0; l_iK < 8; l_iK++) l_arrTmp[l_iK] = l_arrC[l_iK];
    return l_arrTmp;
}

// A quad's four vertices.
inline void f_QuadVertices(const sQuad& l_oQ, sSpriteVertex* l_pV) {
    float l_arrTmp[8];
    const float* l_pC = f_Corners(l_oQ, l_arrTmp);
    const float* l_pUv = l_oQ.m_arrUv;
    const float* l_pT = l_oQ.m_arrTint;
    const float l_fS = l_oQ.m_bSolid ? 1.0f : 0.0f;
    l_pV[0] = {l_pC[0], l_pC[1], l_pUv[0], l_pUv[1], l_pT[0], l_pT[1], l_pT[2], l_pT[3], l_fS};
    l_pV[1] = {l_pC[2], l_pC[3], l_pUv[2], l_pUv[1], l_pT[0], l_pT[1], l_pT[2], l_pT[3], l_fS};
    l_pV[2] = {l_pC[4], l_pC[5], l_pUv[2], l_pUv[3], l_pT[0], l_pT[1], l_pT[2], l_pT[3], l_fS};
    l_pV[3] = {l_pC[6], l_pC[7], l_pUv[0], l_pUv[3], l_pT[0], l_pT[1], l_pT[2], l_pT[3], l_fS};
}

// Grows a persistent dynamic vertex buffer to hold `need` vertices (powers of two: few regrowths).
// Persistent buffers instead of bgfx's per-frame transient ones: those are a few MB per frame, so
// 300000 quads did not fit and most were dropped.
bool f_EnsureBuffer(uint16_t& l_u16Handle, uint32_t& l_uCapacity, uint32_t l_uNeed, const bgfx::VertexLayout& l_oLayout, uint16_t l_u16Flags);

}  // namespace toms::next
