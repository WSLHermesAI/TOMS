// floor_props.h -- the 3D things of a walked floor that move (docs/gameplay/44_FLOOR_SCENERY.md §4, §5): an item's treasure box
// (its lid opens), and the funny figures in the nooks of the walls, which answer when bumped. An object of its own: the walking
// view (walk_view3d.h) hands it what stands where each frame; it draws through cIRenderer::f_DrawWorldModel. Its pieces come from
// one kit (tools/stage3d/make_scenery.py), read on a worker thread.
#pragma once

#include "actor_models.h"

#include <glm/glm.hpp>

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

class cIRenderer;

namespace toms {
namespace gltf { class cPose; }
struct sNook;
struct sNookKind;

// An item's (or a locked chest's) box, as its object on the map says
struct sBoxLook {
    glm::vec3 m_v3Color{1.0f};     // its bands
    float m_fScale = 1.0f;
    float m_fOpenMs = -1.0f;       // opened that long ago; below 0: shut
};
struct sBoxPlace {
    glm::vec3 m_v3At{0.0f};
    float m_fYaw = 0.0f;           // radians, 0: its front to +z
    float m_fNear = 0.0f;          // 0..1: the hero is close: the lid cannot wait
};

class cFloorProps {
public:
    cFloorProps();
    ~cFloorProps();
    void f_SetFiles(std::function<std::string(const std::string&)> l_fnResolve) { m_oModels.f_SetResolve(std::move(l_fnResolve)); }
    void f_SetWait(bool l_bWait) { m_oModels.f_SetWait(l_bWait); }
    // Each frame, first: the kit's file and the map's clock. False: it is not there (yet).
    bool f_Begin(const std::string& l_strModel, double l_dClockMs);
    bool f_Ready() const { return m_spModel != nullptr; }

    void f_DrawBox(cIRenderer* l_pRen, const sBoxLook& l_oB, const sBoxPlace& l_oP, int l_iOpenMs);
    void f_DrawNook(cIRenderer* l_pRen, const sNook& l_oN, const sNookKind& l_oK, float l_fGround, const glm::vec2& l_v2Hero);
    // The hero walked into it. False: it is still busy with the last time. l_iTimes: how often it has been, this one included.
    bool f_Bump(const sNook& l_oN, int& l_iTimes);
    void f_ForgetNooks() { m_mapBumps.clear(); }   // another floor

private:
    struct sBump { double m_dAtMs = -1e9; int m_iTimes = 0; };
    const gltf::cPose* f_Still(const std::string& l_strPiece);                              // a piece as it is in the kit, the others hidden
    const gltf::cPose* f_Turned(const std::string& l_strPiece, float l_fRadians);           // the same turned about its own x (a lid)
    void f_Draw(cIRenderer* l_pRen, const gltf::cPose* l_pPose, const glm::mat4& l_mat4Place, const glm::vec3& l_v3Tint, int l_iFogKind);

    cActorModels m_oModels;
    std::string m_strModel;
    cActorModels::Model m_spModel;
    std::map<std::string, std::unique_ptr<gltf::cPose>> m_mapStill;
    std::vector<std::unique_ptr<gltf::cPose>> m_vPoses;            // this frame's moving ones (they must live until it is drawn)
    size_t m_nPosesUsed = 0;
    std::map<std::pair<int, int>, sBump> m_mapBumps;
    double m_dClockMs = 0.0;
};

}  // namespace toms
