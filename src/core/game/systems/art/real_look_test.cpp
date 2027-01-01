// real_look_test.cpp -- real_look.h: a row's realistic fields over its own, or left out. Exits 0 on success.
#include "real_look.h"

#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    using nlohmann::json;
    const json l_jRow = json::parse(R"({"exposure": 0.6, "light": {"intensity": 4, "ambient": 0.5}, "props": [1, 2],
                                        "real": {"exposure": 1, "light": {"intensity": 9}, "props": [3], "air": {"leaves": 0.5}}})");
    const json l_jOff = toms::f_RealRow(l_jRow, false), l_jOn = toms::f_RealRow(l_jRow, true);
    CHECK(l_jOff == json::parse(R"({"exposure": 0.6, "light": {"intensity": 4, "ambient": 0.5}, "props": [1, 2]})"), "off: the row as it was, without the block");
    CHECK(l_jOn == json::parse(R"({"exposure": 1, "light": {"intensity": 9, "ambient": 0.5}, "props": [3], "air": {"leaves": 0.5}})"), "on: its fields over the row's, one by one");
    CHECK(toms::f_RealRow(l_jOff, true) == l_jOff, "a row without one: the same");
    CHECK(toms::f_RealRow(json(), true).is_null(), "no row");

    json l_jLook = json::parse(R"({"exposure": 1, "kit": "b.glb", "relief": {"boards": {"across": 6}, "liquid": {"shore": [1, 1, 1]}}, "seaLook": {"repeat": 2}})");
    json l_jFloor = json::parse(R"({"relief": {"levels": ["."], "liquid": {"color": [0, 0, 1]}}})");
    json l_jProps = json::parse(R"([{"model": "a.glb", "scatter": {}}, {"sea": {"w": 3, "liquid": {"repeat": 9}}}])");
    toms::f_RealScenery(l_jLook, l_jFloor, l_jProps);
    CHECK(l_jLook == json::parse(R"({"exposure": 1})"), "its scenery fields leave the row");
    CHECK(l_jFloor["relief"]["boards"]["across"] == 6 && l_jFloor["relief"]["liquid"]["color"][2] == 1 && l_jFloor["relief"]["levels"].size() == 1, "the relief: both");
    CHECK(l_jProps[0]["model"] == "b.glb" && l_jProps[1]["sea"]["liquid"]["repeat"] == 2 && !l_jProps[1].contains("model"), "the kit and the sea");
    json l_jKit = json::parse(R"({"kit": "b.glb", "pieces": {"rock": ["rock_a", "rock_b"]}})");
    json l_jThings = json::parse(R"([{"model": "a.glb", "scatter": {"rock": [], "tree": [[1, 0, 1, 0, 1]]}}])");
    for (int l_iK = 0; l_iK < 40; l_iK++) l_jThings[0]["scatter"]["rock"].push_back(json::array({l_iK, 0, 3, 0, 1}));
    toms::f_RealScenery(l_jKit, l_jFloor, l_jThings);
    const json& l_jS = l_jThings[0]["scatter"];
    CHECK(!l_jS.contains("rock") && l_jS["tree"].size() == 1 && l_jS["rock_a"].size() + l_jS["rock_b"].size() == 40 && !l_jS["rock_a"].empty() && !l_jS["rock_b"].empty(),
          "a piece's places shared out among the kit's own pieces");
    json l_jFlat = json::object();
    toms::f_RealScenery(l_jLook, l_jFlat, l_jProps);
    CHECK(l_jFlat.empty() && l_jProps[0]["model"] == "b.glb", "nothing asked: nothing changed");

    if (g_iFail == 0) std::printf("real_look_test: all passed\n");
    return g_iFail == 0 ? 0 : 1;
}
