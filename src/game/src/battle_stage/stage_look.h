// stage_look.h -- what a 3D stage's row says about its light and its surfaces (docs/gameplay/39_TOWN_3D.md §9.3,
// docs/engine/34_REALISTIC_ART.md), read for the renderer.
#pragma once
#include "gltf_renderer.h"

#include "json_fwd.h"

namespace toms::next {

// "finish", "shadowAreas", "haze", "lens", "airLight", "reflect"
void f_ReadLook(const nlohmann::json& l_jRow, cGltfRenderer::sFrame& l_oLook);

// "surfaces": { "<material>": { "kind": "wet" | "water", "values": [3 numbers], "color": [r, g, b] } }: how a material of that name is drawn
// (gltf::sMaterial::m_eSurface says what the numbers are)
void f_SetSurfaces(const nlohmann::json& l_jRow, gltf::sModel& l_oM);

}  // namespace toms::next
