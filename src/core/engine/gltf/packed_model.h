// packed_model.h -- a 3D model packed for the download (docs/engine/32_SMALLER_DOWNLOADS.md §6): turned back into a plain
// .glb in memory, which the glTF reader then opens as any other. Made by tools/web/pack_glb.py.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace toms::gltf {

// True when the bytes are a packed model ("TOMSG1").
bool f_IsPackedModel(const void* l_pData, size_t l_nSize);

// The .glb it was made from (its numbers rounded, its pictures as the web has them). False with a reason when it is damaged.
bool f_UnpackModel(const void* l_pData, size_t l_nSize, std::vector<uint8_t>& l_vGlb, std::string* l_pError = nullptr);

}  // namespace toms::gltf
