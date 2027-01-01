// wall_growth_test.cpp -- wall_growth.h: what grows stands at the walls, away from doors, pools and stairs, the same each time. Exits 0.
#include "wall_growth.h"

#include <json.hpp>

#include <cmath>
#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    using nlohmann::json;
    const json l_jGrowth = json::parse(R"({"feet": {"bush": 3, "stone": 1}, "feetShare": 9, "feetEach": 2, "climb": {"ivy": 1}, "climbShare": 9, "hang": {"vine": 1}, "hangShare": 9})");
    // a room of 3 x 1: its second tile a pool, its third raised, the wall over it 0.3 taller
    const json l_jFloor = json::parse(R"({"walls": ["#####", "#...#", "#####"], "wallHeight": 1.0,
        "relief": {"levels": [".....", "..pr.", "....."], "tall": ["00030", "00000", "00000"], "raised": 0.2}})");
    const json l_jAll = toms::f_GrowOnWalls(l_jGrowth, l_jFloor, {});
    CHECK(l_jAll == toms::f_GrowOnWalls(l_jGrowth, l_jFloor, {}), "the same floor: the same plants");
    const size_t l_nFeet = l_jAll["bush"].size() + l_jAll["stone"].size();
    CHECK(l_nFeet == 12, "two places on each of the six sides of dry ground: " + std::to_string(l_nFeet));
    CHECK(l_jAll["ivy"].size() == 6 && l_jAll["bush"].size() > l_jAll["stone"].size(), "one climbs each of them");
    CHECK(l_jAll["vine"].size() == 8 + 16, "hanging: inside over the pool too, and all round outside: " + std::to_string(l_jAll["vine"].size()));
    bool l_bFeet = true, l_bHigh = false;
    for (const char* l_pszP : {"bush", "stone", "ivy"})
        for (const json& l_jP : l_jAll[l_pszP]) {
            const float l_fX = l_jP[0], l_fY = l_jP[1], l_fZ = l_jP[2];
            const bool l_bPool = l_fX > 2.05f && l_fX < 2.95f;
            l_bFeet = l_bFeet && l_fX > 0.99f && l_fX < 4.01f && l_fZ > 0.99f && l_fZ < 2.01f && !l_bPool && std::fabs(l_fY - (l_fX >= 3.0f ? 0.2f : 0.0f)) < 1e-4f;
        }
    for (const json& l_jP : l_jAll["vine"]) l_bHigh = l_bHigh || std::fabs(l_jP[1].get<float>() - 1.35f) < 1e-4f;
    CHECK(l_bFeet, "on the ground beside a wall, on a raised tile's top, none in the pool");
    CHECK(l_bHigh, "from the taller wall's top");
    const json l_jDoor = toms::f_GrowOnWalls(l_jGrowth, l_jFloor, {{1, 1}});
    CHECK(l_jDoor["bush"].size() + l_jDoor["stone"].size() == 6, "a bare tile (a door) has none");
    CHECK(toms::f_GrowOnWalls(json(), l_jFloor, {}).empty() && toms::f_GrowOnWalls(l_jGrowth, json::object(), {}).empty(), "nothing asked, no walls: nothing");
    const json l_jFew = toms::f_GrowOnWalls(json::parse(R"({"feet": {"bush": 1}, "feetShare": 0})"), l_jFloor, {});
    CHECK(l_jFew.empty(), "a share of 0: none");

    if (g_iFail == 0) std::printf("wall_growth_test: all passed\n");
    return g_iFail == 0 ? 0 : 1;
}
