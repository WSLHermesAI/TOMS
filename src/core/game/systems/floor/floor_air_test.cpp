// floor_air_test.cpp -- floor_air.h (what is in a floor's air) and floor_heat.h (how near its lava is). Exits 0 on success.
#include "floor_air.h"
#include "floor_heat.h"

#include <json.hpp>

#include <cstdio>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

int main() {
    std::vector<std::string> l_vRows(30, std::string(30, '#'));
    for (int l_iY = 10; l_iY < 20; l_iY++) for (int l_iX = 10; l_iX < 20; l_iX++) l_vRows[(size_t)l_iY][(size_t)l_iX] = '.';

    const std::vector<glm::vec3> l_vSea = toms::f_AirSpots(l_vRows, true, 1, 1), l_vGround = toms::f_AirSpots(l_vRows, false, 1, 1);
    CHECK(l_vGround.size() == 100 && l_vSea.size() == 14 * 14 - 100, "every tile: the ground, and two tiles of the sea round it");
    const size_t l_nFew = toms::f_AirSpots(l_vRows, false, 10, 1).size();
    CHECK(l_nFew > 2 && l_nFew < 25, "one of ten");
    CHECK(toms::f_AirSpots(l_vRows, false, 10, 1) == toms::f_AirSpots(l_vRows, false, 10, 1), "the same floor, the same places");

    toms::cFloorAir l_oAir;
    l_oAir.f_Set(nlohmann::json(), l_vRows);
    CHECK(l_oAir.f_Empty(), "a look without any");
    l_oAir.f_Set(nlohmann::json::parse(R"([{"fx": "some", "over": "ground", "every": 1, "high": 1}])"), l_vRows);
    toms::fx::sEffect l_oE;
    int l_iAsked = 0;
    const auto l_fnFind = [&](const std::string&) { l_iAsked++; return &l_oE; };
    l_oAir.f_Update(0.016f, glm::vec2(15.0f, 15.0f), l_fnFind);
    CHECK(l_oAir.f_Shown() == 100 && l_iAsked == 100, "near: all of it");
    l_oAir.f_Update(0.016f, glm::vec2(15.0f, 15.0f), l_fnFind);
    CHECK(l_iAsked == 100, "already there: not begun again");
    l_oAir.f_Update(0.016f, glm::vec2(60.0f, 15.0f), l_fnFind);
    CHECK(l_oAir.f_Shown() == 0, "far: none");
    l_oAir.f_Update(0.016f, glm::vec2(15.0f, 15.0f), nullptr);
    CHECK(l_oAir.f_Shown() == 0, "no particles there: nothing, no crash");

    const toms::sHeatMap l_oH = toms::f_HeatMap(l_vRows, 2.0f);
    const auto l_fnNear = [&](float l_fX, float l_fZ) {
        const int l_iX = (int)((l_fX - l_oH.m_v2From.x) / l_oH.m_fTexel), l_iY = (int)((l_fZ - l_oH.m_v2From.y) / l_oH.m_fTexel);
        return (int)l_oH.m_vNear[(size_t)(l_iY * l_oH.m_iW + l_iX)];
    };
    CHECK(l_oH.m_vNear.size() == (size_t)(l_oH.m_iW * l_oH.m_iH) && l_oH.m_iW > 0, "its size");
    CHECK(l_fnNear(5.0f, 15.0f) == 255 && l_fnNear(15.0f, 15.0f) == 0, "in the lava, and far from it");
    CHECK(l_fnNear(10.1f, 15.0f) > l_fnNear(10.9f, 15.0f) && l_fnNear(10.9f, 15.0f) > 0, "less and less away from the shore");
    CHECK(toms::f_HeatMap({}, 2.0f).m_iW == 0 && toms::f_HeatMap(l_vRows, 0.0f).m_iW == 0, "nothing asked: none");

    std::printf(g_iFail ? "floor_air_test: %d failed\n" : "floor_air_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
