// gltf_read.h -- how a .gltf / .glb becomes a toms::gltf::sModel: one reader per part of the file, for the .cpp files in
// this folder only. Everyone else includes gltf_model.h, which names no cgltf type.
#pragma once
#include "gltf_model.h"

#include <cgltf.h>

#include <string>
#include <vector>

namespace toms::gltf {

// One part of the file each, in the order f_LoadModel calls them (each may use what the ones before it read).
void f_DecodeImage(const cgltf_image& l_oSrc, const std::string& l_strBaseDir, sImage& l_oOut, std::vector<std::string>& l_vWarnings);
void f_ReadTextures(const cgltf_data* l_pD, sModel& l_oM);
void f_ReadMaterials(const cgltf_data* l_pD, sModel& l_oM);
void f_ReadMeshes(const cgltf_data* l_pD, sModel& l_oM);
void f_ReadNodes(const cgltf_data* l_pD, sModel& l_oM);
void f_ReadCameras(const cgltf_data* l_pD, sModel& l_oM);
void f_ReadLights(const cgltf_data* l_pD, sModel& l_oM);
void f_ReadSkins(const cgltf_data* l_pD, sModel& l_oM);
void f_ReadAnimations(const cgltf_data* l_pD, sModel& l_oM);
void f_ReadScenes(const cgltf_data* l_pD, sModel& l_oM);
void f_ReadPhysics(const cgltf_data* l_pD, sModel& l_oM);   // KHR_physics_rigid_bodies + KHR_implicit_shapes

// ---- small helpers ----

template <class T> int f_IndexOf(const T* l_pItem, const T* l_pFirst) { return l_pItem ? int(l_pItem - l_pFirst) : -1; }

std::vector<float> f_Floats(const cgltf_accessor* l_pA);   // every number of an accessor, as floats

template <class V> std::vector<V> f_Vectors(const cgltf_accessor* l_pA, int l_iComps, float l_fFill = 0.0f) {
    std::vector<V> l_vOut;
    if (!l_pA) return l_vOut;
    const int l_iHave = (int)cgltf_num_components(l_pA->type);
    const std::vector<float> l_vF = f_Floats(l_pA);
    l_vOut.resize(l_pA->count);
    for (size_t l_nI = 0; l_nI < l_pA->count; l_nI++) {
        V l_oV(l_fFill);
        for (int l_iC = 0; l_iC < l_iComps && l_iC < l_iHave; l_iC++) l_oV[l_iC] = l_vF[l_nI * (size_t)l_iHave + (size_t)l_iC];
        l_vOut[l_nI] = l_oV;
    }
    return l_vOut;
}

}  // namespace toms::gltf
