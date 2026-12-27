// ground_mesh.h -- the open ground of a place without walls (the town: docs/gameplay/39_TOWN_3D.md §9.9): one mesh with
// small bumps and low hills far out, on which grass, earth and paving go over into each other (gltf::sMaterial::m_bGround).
//
// A stage's prop "terrain" (town.json "terrain", with what stands on it put in by toms::cTownView):
//   "grass", "earth", "paving", "bumps": the pictures (bumps: the paving's normal map), "repeat": metres a picture covers
//   "from", "to": where one can walk (no hills there); "reach": how far the ground goes beyond it; "bump", "hills": metres high,
//   "peaks": the mountains' at the end of the reach
//   "ground": the roads and trodden places: "kind" (paving, earth), "at" with "size" (a rectangle) or "radius" (round)
//   "blocks": the buildings, [x0, z0, x1, z1]; "round": the other things not walked through, [x, z, radius]
#pragma once
#include "json_fwd.h"

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace toms::next {

class cGroundPlan {
public:
    void f_Read(const nlohmann::json& l_jT);
    glm::vec3 f_Kinds(const glm::vec2& l_v2At) const;   // how much paving, how much earth (0 .. 1), how light (beside a wall darker)
    float f_Height(const glm::vec2& l_v2At) const;
    float f_FromWall(const glm::vec2& l_v2At) const;    // metres to the nearest building or thing (0: inside it)
    std::string f_MakeGlb() const;                      // the mesh, its pictures by file from the asset folder
    const glm::vec2& f_From() const { return m_v2From; }
    const glm::vec2& f_To() const { return m_v2To; }

private:
    struct sPlace { glm::vec2 m_v2Mid{0.0f}, m_v2Half{0.0f}; float m_fRadius = 0.0f; bool m_bPaved = false; };
    static float f_From(const sPlace& l_oP, const glm::vec2& l_v2At);   // metres outside it, inside less than 0
    std::string m_strGrass, m_strEarth, m_strPaving, m_strBumps;
    float m_fRepeat = 3.0f, m_fReach = 100.0f, m_fBump = 0.07f, m_fHills = 4.0f, m_fPeaks = 0.0f;
    glm::vec2 m_v2From{0.0f}, m_v2To{1.0f};
    std::vector<sPlace> m_vPlaces;
    std::vector<glm::vec4> m_vBlocks;
    std::vector<glm::vec3> m_vRound;
};

float f_SoftNoise(const glm::vec2& l_v2At);   // 0 .. 1, a hill or a hollow about each metre, the same every time

}  // namespace toms::next
