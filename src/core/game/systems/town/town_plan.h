// town_plan.h -- the 3D town's map (assets/data/town.json; docs/gameplay/39_TOWN_3D.md): its buildings, their doors, where
// the hero can walk and the way to a door. Metres: x east, z south. Rules only: no drawing, no input (unit.town_test).
#pragma once

#include "json_fwd.h"

#include <glm/glm.hpp>

#include <functional>
#include <string>
#include <vector>

namespace toms {

struct sTownPlot {
    std::string m_strId;                    // what the people's data calls it (town_people.json "home", "<id>.yard")
    std::string m_strName;                  // its sign: a line of text's key ("": no sign)
    std::string m_strAct;                   // what its door opens: an event of the main screen ("": nothing)
    glm::vec2 m_v2At{0.0f};                 // the middle of its ground
    glm::vec2 m_v2Block{0.0f};              // its walls: width (x), depth (z); 0: he walks through
    glm::vec2 m_v2Door{0.0f};               // where he stands to go in
    float m_fHeight = 4.0f;
    bool m_bBuilt = true;                      // false: a ruin or a building site (docs/gameplay/53)
};

struct sTownArea {                          // a named piece of the town, where people stroll and work
    std::string m_strName;
    glm::vec2 m_v2At{0.0f}, m_v2Half{0.0f}; // its middle; half its sides, or a round one's radius
    float m_fRadius = 0.0f;
};

class cTownPlan {
public:
    static constexpr float m_fBody = 0.35f;      // the hero's radius
    static constexpr float m_fDoorNear = 1.4f;   // this near a door he can go in

    // The town of so many rescued people ("sizes", and each piece's "people": from how many on it stands there;
    // "until": from how many on it is gone, a tree where a house comes)
    bool f_Load(const nlohmann::json& l_jFile, int l_iPeople = 0);
    static bool f_Stands(const nlohmann::json& l_jPiece, int l_iPeople);
    static int f_Stage(const nlohmann::json& l_jFile, int l_iPeople);   // the number of people it last grew at
    bool f_Loaded() const { return m_v2Size.x > 0.0f; }
    const glm::vec2& f_From() const { return m_v2From; }                // its north-west corner
    const glm::vec2& f_Size() const { return m_v2Size; }
    glm::vec2 f_Middle() const { return m_v2From + m_v2Size * 0.5f; }
    const std::vector<sTownArea>& f_Areas() const { return m_vAreas; }
    // The stage's ground (src/game/src/ground_mesh.h): the file's "terrain" with the roads and what stands of now
    nlohmann::json f_Terrain(const nlohmann::json& l_jFile, int l_iPeople) const;
    bool f_IsRoad(const glm::vec2& l_v2At) const;
    const glm::vec2& f_Start() const { return m_v2Start; }
    const std::vector<sTownPlot>& f_Plots() const { return m_vPlots; }

    bool f_Free(const glm::vec2& l_v2At) const;                                             // he fits there
    glm::vec2 f_Walk(const glm::vec2& l_v2From, const glm::vec2& l_v2Step) const;            // a step, sliding along what stops it
    std::vector<glm::vec2> f_Way(const glm::vec2& l_v2From, const glm::vec2& l_v2To) const;  // the corners to walk; empty: no way
    int f_DoorNear(const glm::vec2& l_v2At) const;                                          // the plot whose door is there, or -1
    int f_Hit(const glm::vec3& l_v3Eye, const glm::vec3& l_v3Dir, float& l_fAt) const;       // the first building on a ray (dir x at), or -1
    float f_Clear(const glm::vec3& l_v3From, const glm::vec3& l_v3To) const;                // 0..1: how far along nothing stands between

private:
    bool f_LineFree(const glm::vec2& l_v2A, const glm::vec2& l_v2B) const;
    glm::vec2 m_v2From{0.0f}, m_v2Size{0.0f}, m_v2Start{0.0f};
    std::vector<sTownPlot> m_vPlots;
    std::vector<sTownArea> m_vAreas;
    std::vector<glm::vec4> m_vRoads;        // from (x, z), to (x, z)
    std::vector<glm::vec3> m_vRound;        // things not walked through: x, z, radius
};

}  // namespace toms
