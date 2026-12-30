// tree_field.h -- the town's trees (docs/gameplay/39_TOWN_3D.md §9.10): one kit of kinds (assets/media/town/trees.glb,
// tools/town/make_trees.py; each kind a near node and a "_far" one with few triangles) in many places, a draw a kind. The single
// trees stand where the map says; the woods grow by themselves round the town, on its hills. They move in the wind (m_fSway).
//
// A "terrain" prop's
//   "woods": "model"; "kinds": those that grow in it (a kind named twice grows twice as often); "thick": trees a hundred
//            square metres; "reach": how far beyond the town they go; "near": from here on (metres from the eye) the far copies
//   "trees": the single ones: "kind", "at" [x, z], "turn", "scale"
#pragma once
#include "gltf_model.h"
#include "json_fwd.h"

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace toms::next {

class cGroundPlan;

class cTreeField {
public:
    // Where they all stand. False + why: the kit has no kind of that name.
    bool f_Make(const nlohmann::json& l_jWoods, const nlohmann::json& l_jTrees, const cGroundPlan& l_oPlan, gltf::sModel& l_oKit, std::string& l_strError);
    // What is drawn from this eye. near: the kit of those that throw shadows (the single trees and the near woods), far: the
    // other woods in view. One whose leaves the eye is in is left out.
    // (Its shadow is not: f_ChooseShade.) share: how much of the woods grows (0 .. 1).
    void f_Choose(gltf::sModel& l_oNear, gltf::sModel& l_oFar, const glm::vec3& l_v3Eye, const glm::mat4& l_mat4ViewProj, float l_fShare) const;
    // Those f_Choose left without a shadow though it may be seen: the ones the eye is in, and the woods a while past "near". Into the
    // near kit, after it is drawn, for its shadow only. False: none.
    bool f_ChooseShade(gltf::sModel& l_oNear, const glm::vec3& l_v3Eye, float l_fShare) const;
    size_t f_Count() const { return m_vTrees.size(); }

private:
    struct sKind { std::string m_strName; size_t m_nNode = 0, m_nFar = 0; float m_fRadius = 0.0f, m_fHeight = 0.0f, m_fCrown = 1e9f; };   // m_fCrown: its lowest leaf
    struct sTree { glm::mat4 m_mat4Place{1.0f}; size_t m_nKind = 0; float m_fScale = 1.0f; bool m_bSingle = false; };
    static void f_Fill(gltf::sModel& l_oKit, const std::vector<sKind>& l_vKinds);   // a node without a place gets one of no size
    static void f_Empty(gltf::sModel& l_oKit, const std::vector<sKind>& l_vKinds);
    bool f_EyeInLeaves(const sTree& l_oT, const glm::vec3& l_v3Eye) const;
    size_t f_Used(float l_fShare) const;
    int f_Kind(const std::string& l_strName) const;
    std::vector<sKind> m_vKinds;
    std::vector<sTree> m_vTrees;    // the single ones first, then the woods in no order
    size_t m_nSingle = 0;
    float m_fNear = 32.0f;
};

}  // namespace toms::next
