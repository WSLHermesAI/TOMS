// floor_air.h -- what is in the air of a walked floor (docs/engine/34_REALISTIC_ART.md section 9): embers and smoke over its lava, ash over
// its ground. Its own object, made once: f_Set when the floor's row is made, f_Update each frame, f_Draw over the floor
// (floor_air_test.cpp).
#pragma once

#include "particle_fx.h"
#include "json_fwd.h"

#include <glm/glm.hpp>

#include <functional>
#include <string>
#include <vector>

class cIRenderer;

namespace toms {

// The places one line of "floorAir" has: one tile of l_iEvery of its kind, the same each time the floor is walked. `over`: "sea" (the
// rows' '#' within two tiles of the ground) or "ground" ('.'). x, z: the tile's middle; y: 0.
std::vector<glm::vec3> f_AirSpots(const std::vector<std::string>& l_vRows, bool l_bSea, int l_iEvery, uint32_t l_uSalt);

class cFloorAir {
public:
    using tFind = std::function<const fx::sEffect*(const std::string&)>;                       // an effect by its name (null: none)
    using tPlace = std::function<glm::mat4(const glm::vec3&)>;                                 // a picture standing at a place, 0.01 m a pixel
    // l_jAir: [{ "fx", "over", "every", "high" (metres), "size" }]
    void f_Set(const nlohmann::json& l_jAir, const std::vector<std::string>& l_vRows);
    bool f_Empty() const { return m_vSpots.empty(); }
    // l_v2Hero: his place; only what is near him moves and is drawn
    void f_Update(float l_fDtSeconds, const glm::vec2& l_v2Hero, const tFind& l_fnFind);
    int f_Shown() const;
    // l_fnSight: how much of a place is in sight (the fog), 0..1
    void f_Draw(cIRenderer* l_pRen, const anim::sAtlasSet& l_oAtlases, const tPlace& l_fnPlace, const std::function<float(float, float)>& l_fnSight);

private:
    struct sSpot {
        std::string m_strFx;
        glm::vec3 m_v3At{0.0f};
        float m_fSize = 1.0f;
        bool m_bNear = false, m_bPlays = false;
        fx::cEffectInstance m_oFx;
    };
    std::vector<sSpot> m_vSpots;
};

}  // namespace toms
