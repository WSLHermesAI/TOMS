// gltf_lod.h -- cMeshLods: lighter copies of a detailed mesh, made when the model loads (docs/gameplay/24 §8.5): the same
// points, a shorter list of triangles (meshoptimizer's simplifier). The files stay as they are. A draw takes the lightest copy
// whose error is too small to see where the thing stands (f_PickLod; the renderer's gltf_draw.cpp).
// Left as it is: a small mesh, one that bends (bones, morph targets), glass and leaves, a ground blended by its points' colours.
#pragma once
#include "gltf_model.h"

namespace toms::gltf {

class cMeshLods {
public:
    void f_Run(sModel& l_oModel) const;            // every primitive of it: fills sPrimitive::m_vLods, m_vShadowLods
    bool f_Wants(const sPrimitive& l_oP) const;    // by the mesh alone (f_Run looks at the material too)
    void f_Make(sPrimitive& l_oP) const;

private:
    std::vector<sMeshLod> f_Copies(const sPrimitive& l_oP, bool l_bShadow) const;
    static constexpr size_t m_nMinTriangles = 3000, m_nLastTriangles = 600, m_nMostCopies = 4;
    static constexpr float m_fMaxError = 0.03f;    // of the mesh's size: a copy worse than this is not made
};

// Which copy to draw: -1 the full mesh, else an index into l_vLods (most detailed first). l_fPixelsPerUnit: how many pixels one
// unit of the model is where it stands nearest; l_fMaxPixels: the error allowed (0: always the full mesh).
int f_PickLod(const std::vector<sMeshLod>& l_vLods, float l_fPixelsPerUnit, float l_fMaxPixels);

}  // namespace toms::gltf
