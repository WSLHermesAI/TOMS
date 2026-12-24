// town_walk_map.h -- where the town's people can walk (docs/gameplay/40_TOWN_PEOPLE.md §4), made while the game runs from the town as
// it stands now (town_plan.h) and made again when the town grows: cells of half a metre, each blocked, road or grass, only
// those that can be reached from the start; its named areas; the way from a to b, along the roads as people go. Rules
// only (unit.town_folk_test).
#pragma once

#include <glm/glm.hpp>

#include <cstdint>
#include <map>
#include <random>
#include <string>
#include <vector>

namespace toms {

class cTownPlan;

class cTownWalkMap {
public:
    static constexpr float m_fCell = 0.5f;       // metres
    static constexpr float m_fRoad = 1.0f, m_fGrass = 3.5f;   // what a metre costs: a road is worth a longer way

    void f_Build(const cTownPlan& l_oPlan);
    int f_Version() const { return m_iVersion; }   // another town, another number
    bool f_Free(const glm::vec2& l_v2At) const { return f_CostAt(l_v2At) > 0.0f; }
    bool f_OnRoad(const glm::vec2& l_v2At) const { return f_CostAt(l_v2At) == m_fRoad; }

    // A place in an area ("roads", "all", a named one, "<plot>.yard"); false: the town has no such area now
    bool f_Spot(const std::string& l_strArea, std::mt19937& l_oRng, glm::vec2& l_v2Out) const;
    // The corners to walk, the last one `to`; empty: no way. taste: another number, a slightly different way
    std::vector<glm::vec2> f_Way(const glm::vec2& l_v2From, const glm::vec2& l_v2To, uint32_t l_uTaste) const;

private:
    int f_At(int l_iX, int l_iY) const { return l_iY * m_iW + l_iX; }
    glm::ivec2 f_CellOf(const glm::vec2& l_v2At) const;
    glm::vec2 f_Mid(int l_iCell) const;
    float f_CostAt(const glm::vec2& l_v2At) const;
    int f_NearFree(const glm::vec2& l_v2At) const;
    float f_LineCost(const glm::vec2& l_v2A, const glm::vec2& l_v2B) const;   // < 0: something stands in it

    glm::vec2 m_v2From{0.0f};
    int m_iW = 0, m_iH = 0, m_iVersion = 0;
    std::vector<float> m_vCost;                    // 0: blocked
    std::map<std::string, std::vector<int>> m_mapAreas;
};

}  // namespace toms
