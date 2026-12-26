// battle_materials_test.cpp -- battle_materials.h: a monster's own material and voice, the default for the rest, never the same
// sound twice running, louder and bigger for a better blow. Plain data, no audio. Exits 0 on success.
#include "battle_materials.h"

#include <cmath>
#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    toms::cBattleMaterials l_oM;
    CHECK(l_oM.f_Hit("stone", "hit").m_strSound.empty() && l_oM.f_Voice("beast", "die").empty(), "no rules: silent");
    l_oM.f_SetRules(nlohmann::json::parse(R"({"default": "flesh", "volume": {"hit": 0.5, "perfect": 1.0}, "scale": {"perfect": 1.5},
        "stone": {"sounds": ["s1", "s2", "s3"], "fx": "chips"}, "flesh": {"sounds": ["f1", "f2"], "fx": "puff"}})"),
                    nlohmann::json::parse(R"({"default": "beast", "beast": {"hurt": ["b1", "b2"], "die": ["bd"]}, "ghost": {"hurt": ["g1"]}})"));
    const toms::sMaterialHit l_oA = l_oM.f_Hit("stone", "hit"), l_oB = l_oM.f_Hit("stone", "perfect");
    CHECK(l_oA.m_strSound == "s1" && l_oB.m_strSound == "s2" && l_oM.f_Hit("stone", "hit").m_strSound == "s3" && l_oM.f_Hit("stone", "hit").m_strSound == "s1", "one after the other");
    CHECK(l_oA.m_strFx == "chips" && std::fabs(l_oA.m_fVolume - 0.5f) < 0.01f && std::fabs(l_oA.m_fScale - 1.0f) < 0.01f, "its chips, a light blow");
    CHECK(std::fabs(l_oB.m_fVolume - 1.0f) < 0.01f && std::fabs(l_oB.m_fScale - 1.5f) < 0.01f, "a perfect one: louder, bigger");
    CHECK(l_oM.f_Hit("", "hit").m_strSound == "f1" && l_oM.f_Hit("unheard of", "hit").m_strFx == "puff", "the rest: the default's");
    CHECK(l_oM.f_Voice("", "hurt") == "b1" && l_oM.f_Voice("", "hurt") == "b2" && l_oM.f_Voice("", "hurt") == "b1", "its cries in turn");
    CHECK(l_oM.f_Voice("ghost", "hurt") == "g1" && l_oM.f_Voice("ghost", "die").empty(), "a voice without a last cry: silent");
    if (g_iFail == 0) std::printf("battle_materials_test: ok\n");
    return g_iFail ? 1 : 0;
}
