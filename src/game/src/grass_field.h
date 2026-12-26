// grass_field.h -- the town's meadow (docs/gameplay/39_TOWN_3D.md §9.9): tufts and flowers of one small kit
// (assets/media/town/grass.glb, tools/town/make_grass.py) in very many places of a ground (ground_mesh.h), a draw a kind. Each
// frame only those near the eye and in view, smaller toward the end of their reach; the wind is the renderer's (m_fSway).
//
// A "terrain" prop's "meadow": "model"; "thick": tufts a square metre; "flowers": of a hundred tufts so many are flowers;
// "reach": how far from the eye it is drawn (metres).
#pragma once
#include "gltf_model.h"
#include "json_fwd.h"

#include <glm/glm.hpp>

#include <vector>

namespace toms::next {

class cGroundPlan;

class cGrassField {
public:
    // Where everything grows. False: the kit has no piece at all.
    bool f_Make(const nlohmann::json& l_jMeadow, const cGroundPlan& l_oPlan, gltf::sModel& l_oKit);
    // What of it is drawn from this eye, into the kit's instances. thick: 1 all of it (Settings > Graphics > Grass), 0 nothing.
    void f_Choose(gltf::sModel& l_oKit, const glm::vec3& l_v3Eye, const glm::mat4& l_mat4ViewProj, float l_fThick) const;
    int f_Count() const { return m_iCount; }

private:
    struct sTuft { glm::mat4 m_mat4Place{1.0f}; size_t m_nPiece = 0; };
    struct sCell { glm::vec3 m_v3Min{0.0f}, m_v3Max{0.0f}; std::vector<sTuft> m_vTufts; };   // (in no order: any first part of them is a thinner meadow)
    std::vector<sCell> m_vCells;
    std::vector<size_t> m_vNodes;    // the kit's pieces
    float m_fReach = 26.0f;
    int m_iCount = 0;
};

}  // namespace toms::next
