// walk_state.h -- walking a floor: the 3D floor's view and camera, the fog's easing,
// the hero's painted look on the map, the first-person view, the map's looping clips (cGame::m_oWalk).
// It goes to the stage node with the walking functions (docs/project/14_GAME_NODES.md §5 step 2).
// One of cGame's state groups (docs/project/14_GAME_NODES.md §8).
#pragma once

#include "fighter_view.h"   // toms::cFighterView
#include "anim_player.h"    // toms::anim::sDrawList
#include "anim_clip.h"      // toms::anim::sNodePose

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include <glm/glm.hpp>
#include <json.hpp>

namespace toms {

struct sWalkState {
    // (the held arrows and click-to-move: toms::cHeroMover, the stage node's)

    // ---- walking in 3D (f_SetWalk3DView, docs/gameplay/24) ----
    bool m_bWalk3DOn = false;
    glm::mat4 m_mat4Walk3DViewProj{1.0f};
    glm::vec4 m_v4Walk3DDesign{0.0f, 0.0f, 1.0f, 1.0f};
    glm::vec2 m_v2Walk3DDevice{0.0f};
    glm::vec3 m_v3Walk3DLook{0.0f};                      // where the camera looks now (easing toward the hero)
    std::string m_strWalk3DFloor;                        // the floor it looked at (another floor: no easing)
    mutable nlohmann::json m_jWalk3DStage;               // f_Walk3DStage's row, its key, and what it was made for
    mutable std::string m_strWalk3DStageKey, m_strWalk3DStageFor;
    int m_iSceneLoadingMs = -1;                          // the next scene is still loading: after a moment a circle turns (-1: not)
    std::map<std::string, double> m_mapCageLift;         // a cage just opened: when (m_dIdleClockMs), its bars rise away

    // ---- the fog (docs/gameplay/28) ----
    int m_iFogSeenVersion = 0;                           // +1 at each change (the renderer uploads again)
    glm::vec2 m_v2FogCenter{0.0f};                       // the fog's clear point now (easing after the hero)
    std::string m_strFogFloor;                           // the floor it was on (another floor: no easing)

    // ---- the hero as his painted battle character on the map (stage3d.json sprites "paintedHero") ----
    std::unique_ptr<cFighterView> m_upWalkHeroView;      // the weapon's battle look, playing its idle clip on the map
    std::string m_strWalkHeroWeapon;                     // the weapon it was made for
    double m_dWalkHeroClockMs = -1.0;                    // the idle clock when it was last moved on
    int m_iWalkHeroFacing = 1, m_iWalkHeroLastX = -1, m_iWalkHeroLastY = -1;    // +1 right, -1 left (the last step sideways)

    // ---- the first-person view (docs/gameplay/29): on (F1 > View, a scenario's "viewMode"), the way he faces, the
    // camera easing after him (position, yaw in degrees: 0 north, 90 east) ----
    bool m_bFirstPerson = false;
    int m_iFpFacing = 0;
    float m_fFpYaw = 0.0f, m_fFpYawTarget = 0.0f;
    glm::vec2 m_v2FpPos{0.0f};
    std::string m_strFpFloor;
    float m_fFpBackNow = 1.1f;                           // how far back it is this frame (closer where a wall is behind him)

    // ---- the looping clips on the map (a monster's idle clip, an object's own clip): one clock, each tile at its own
    // phase (map_objects.cpp) ----
    std::vector<anim::sNodePose> m_vIdlePoses;   // per-frame scratch (drawClipInRect)
    anim::sDrawList m_oIdleDraws;
    double m_dIdleClockMs = 0;
};

}  // namespace toms
