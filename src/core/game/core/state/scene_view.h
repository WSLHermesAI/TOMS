// scene_view.h -- what the host asks of a 3D scene each frame: its camera, its lights, its fog (the battle's stage,
// docs/gameplay/21; a floor walked, docs/gameplay/24, 28).
#pragma once

#include <cstdint>
#include <vector>
#include <glm/glm.hpp>

namespace toms {

struct sBattle3DCamera {
    glm::vec3 m_v3Eye{0.0f, 1.5f, 4.0f}, m_v3Look{0.0f, 0.9f, 0.0f};
    float m_fFovYDeg = 45.0f;
    float m_fDim = 0.0f;   // 0..1: a special move darkens the stage (the 2D backdrop's black veil, as light)
    float m_fMoon = 1.0f;  // the moonlight now (clouds passing: battle.json "clouds")
};
// A point light on the stage this frame: a brazier's fire (flickering), a hit's flash (docs/gameplay/21 §4.4).
struct sBattle3DLight {
    glm::vec3 m_v3Pos{0.0f}, m_v3Color{1.0f};
    float m_fIntensity = 1.0f, m_fRange = 6.0f;
};
struct sWalk3DCamera {
    glm::vec3 m_v3Eye{0.0f, 8.0f, 6.0f}, m_v3Look{0.0f};
    float m_fFovYDeg = 40.0f;
    glm::vec4 m_v4SeeThrough{0.0f};   // first person: walls between the eye and the hero (xyz), w metres round, drawn half
    glm::vec2 m_v2LensShift{0.0f};     // the picture's middle moved on the screen (-1..1): the split map's other half
    float m_fSeeThroughAlpha = 0.5f;   // how much of them stays (firstPerson "seeThroughAlpha")
    // where the camera is going (no easing left: the hero's tile, his facing), and a key that changes only when that
    // does (the floor, the tile, the facing, the view): the instanced walls are culled again on a new key (§8.2)
    glm::vec3 m_v3EyeTarget{0.0f, 8.0f, 6.0f}, m_v3LookTarget{0.0f};
    uint64_t m_u64PoseKey = 0;
};
struct sWalk3DFog {
    bool m_bOn = false, m_bCheap = false;
    glm::vec2 m_v2Center{0.0f};              // x, z (metres): easing after the hero as the camera does
    float m_fClear = 4.0f, m_fFade = 6.0f, m_fSeenBright = 0.45f;
    glm::vec3 m_v3Color{0.0f};
    int m_iW = 0, m_iH = 0, m_iVersion = 0;
    const std::vector<uint8_t>* m_pSeen = nullptr;   // this floor's seen tiles (0 / 255, row by row)
};

}  // namespace toms
