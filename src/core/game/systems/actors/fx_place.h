// fx_place.h -- where a particle effect stands in the 3D scene (docs/engine/29_3D_HERO.md §4): the real place of a 3D fighter's
// bone or weapon, instead of a share of his box on the screen. An effect without one (m_bWorld false) is on the screen, as in 2D.
#pragma once

#include <glm/glm.hpp>
#include <string>

namespace toms {

struct sFxPlace {
    bool m_bWorld = false;
    glm::vec3 m_v3At{0.0f};            // metres
    std::string m_strFollow;           // a place of its fighter (actor_book.h): the effect moves on with it
    glm::vec3 m_v3Offset{0.0f};
    float m_fScale = 1.0f, m_fTurn = 0.0f;   // degrees, on the screen
    float m_fMetresPerPx = 0.01f;      // the effect's pixels
    bool m_bKeepSize = false;          // 100 px are a metre whatever the camera does (else: as big on the screen as it was made)
    bool m_bUltimate = false;          // an effect of ultimates.particle, not of battle.particle
    bool m_bFlat = false;              // it lies on the ground: its x is the world's, its y toward +Z
};

// The effect's pixels in the world: an upright plane facing the camera of this view-projection, at the place. It stands nearer the
// camera and as much smaller: it looks the same, and neither the body it is on nor the ground under it cuts it. A flat one lies there,
// a little nearer too, under the feet.
glm::mat4 f_FxPlaceMatrix(const glm::mat4& l_mat4ViewProj, const sFxPlace& l_oP);

}  // namespace toms
