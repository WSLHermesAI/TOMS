// mesh_refine.h -- cMeshRefine: a rounder copy of a low-poly mesh, made when the model loads (docs/engine/30 §3 C): each
// triangle becomes four and the new points go onto a curve given by the corners' normals (a PN triangle's edge middle). The
// file stays as small as it is. Works in the model's rest pose; the new points get texture places and bone weights between
// their edge's ends, so every animation still fits. It rounds outlines; it adds no detail.
//
// No cracks: a new point depends only on its edge's two ends, and points at one place (a texture seam's two sides) share one
// direction. An edge whose two ends are both sharp (the normals there differ by more than the hard angle) stays straight.
#pragma once
#include "gltf_model.h"

namespace toms::gltf {

class cMeshRefine {
public:
    explicit cMeshRefine(int l_iLevels, float l_fHardDegrees = 50.0f);   // each level: four times the triangles (0..2)
    // The rounder copy. A primitive it cannot do (lines, points, morph targets, no normals) comes back as it is.
    sPrimitive f_Run(const sPrimitive& l_oP) const;

private:
    sPrimitive f_Once(const sPrimitive& l_oP) const;
    int m_iLevels;
    float m_fHardCos;
};

}  // namespace toms::gltf
