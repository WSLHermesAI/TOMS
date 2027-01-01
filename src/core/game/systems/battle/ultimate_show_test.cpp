// ultimate_show_test.cpp -- ultimate_show.h: the cues come in time and once, the fight waits until it strikes, the camera cuts from shot to
// shot and never stands in a fighter; and the shipped boss_ultimates.json: every boss has one, each different. Exits 0 on success.
#include "ultimate_show.h"

#include <json.hpp>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <set>
#include <string>
#include <vector>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

namespace {

void f_TestTimes() {
    toms::cUltimateShow l_oS;
    CHECK(l_oS.f_Load(nlohmann::json::parse(R"({"hitMs": 1000, "ms": 1500, "cameras": {"c": [{"at": 0, "from": [0, 5, 1], "fov": 40}, {"at": 600, "on": 1, "from": [90, 4, 2], "to": [90, 6, 2], "fov": [30, 50]}]},
        "ultimates": {"m": {"clip": "k", "camera": "c", "light": [1, 0, 0], "fx": [{"fx": "way", "at": 400, "where": "way", "count": 2, "overMs": 200}, {"fx": "sign", "at": 0, "flat": true}], "sounds": [{"sound": "s", "at": 1000}]}}})")), "it loads");
    std::vector<std::string> l_vSaid;
    l_oS.f_SetOnCue([&](const toms::sUltimateCue& l_oC) { l_vSaid.push_back(l_oC.m_strName + std::to_string(l_oC.m_iAtMs) + (l_oC.m_bSound ? "s" : "") + std::to_string((int)(l_oC.m_fShare * 100.0f))); });
    CHECK(!l_oS.f_Start(0, "other") && !l_oS.f_On() && !l_oS.f_Waits() && l_oS.f_View({}).m_fWeight == 0.0f, "a move with none of its own");
    CHECK(l_oS.f_Start(1, "m", 700) && l_oS.f_Foe() == 1 && l_oS.f_Waits(), "it starts, the fight waits");
    l_oS.f_Step(100);
    CHECK(l_vSaid.size() == 1 && !l_oS.f_ClipDue(), "its sign at once; its clip not yet");
    l_oS.f_Step(200);
    CHECK(l_oS.f_ClipDue() && !l_oS.f_ClipDue(), "its clip so that the blow lands with the hit, once");
    l_oS.f_Step(210);
    CHECK(l_vSaid.size() == 3 && l_vSaid[1] == "way40025" && l_vSaid[2] == "way50075", "the copies one after another on the way");
    const toms::sUltimateScene l_oAt{glm::vec3(0.0f), glm::vec3(0.0f, 0.0f, 4.0f), 3.0f, 1.8f};
    l_oS.f_Step(90);
    const toms::sUltimateView l_oV = l_oS.f_View(l_oAt);
    CHECK(std::fabs(l_oV.m_v3Eye.x - 4.0f) < 0.01f && std::fabs(l_oV.m_v3Eye.z - 4.0f) < 0.01f && std::fabs(l_oV.m_fFovYDeg - 30.0f) < 0.1f && l_oV.m_fWeight > 0.99f, "the cut: beside the hero");
    CHECK(l_oS.f_Waits() && l_oS.f_Light() > 0.2f && l_oS.f_Light() < 0.6f, "it gathers light");
    l_oS.f_Step(400);
    CHECK(!l_oS.f_Waits() && l_oS.f_Shown() && l_oS.f_Light() > 0.9f && l_vSaid.back() == "s1000s0", "it strikes");
    l_oS.f_Step(700);
    CHECK(l_oS.f_On() && !l_oS.f_Shown() && l_oS.f_View(l_oAt).m_fWeight < 1.0f, "the camera on its way back");
    l_oS.f_Step(400);
    CHECK(!l_oS.f_On() && l_oS.f_Foe() == -1 && l_vSaid.size() == 4, "over; each cue came once");
    toms::cUltimateShow l_oBad;
    CHECK(!l_oBad.f_Load(nlohmann::json::parse(R"({"ultimates": {"m": {"camera": "none"}}})")), "a camera that is not there");
}

nlohmann::json f_Read(const std::string& l_strFile) {
    std::ifstream l_oF("data/" + l_strFile, std::ios::binary);
    return nlohmann::json::parse(l_oF, nullptr, false, true);
}

void f_TestShipped() {
    toms::cUltimateShow l_oS;
    CHECK(l_oS.f_Load(f_Read("boss_ultimates.json")) && l_oS.f_HitMs() < l_oS.f_ShowMs(), "the shipped file loads, every camera is there");
    const nlohmann::json l_jMoves = f_Read("moves.json"), l_jActors = f_Read("actors3d.json");
    nlohmann::json l_jEffects;
    std::set<std::string> l_setClips, l_setFx;
    {
        std::ifstream l_oF("media/fx/ultimates.particle", std::ios::binary);
        const nlohmann::json l_jP = nlohmann::json::parse(l_oF, nullptr, false);
        for (const nlohmann::json& l_jE : l_jP["effects"]) l_setFx.insert(l_jE["name"].get<std::string>());   // name-ok
    }
    const nlohmann::json& l_jHits = l_jActors["actors"]["boss_lord"]["hitMs"];   // name-ok
    const toms::sUltimateScene l_oAt{glm::vec3(0.5f, 0.0f, -1.5f), glm::vec3(-1.9f, 0.0f, 2.2f), 3.0f, 1.8f};
    const auto l_fnHidden = [&](const toms::sUltimateView& l_oV) {   // the hero stands right in front of the camera, over the boss
        const glm::vec3 l_v3To = l_oAt.m_v3Foe + glm::vec3(0.0f, 1.8f, 0.0f) - l_oV.m_v3Eye, l_v3Him = l_oAt.m_v3Hero - l_oV.m_v3Eye;
        const glm::vec2 l_v2To = glm::normalize(glm::vec2(l_v3To.x, l_v3To.z)), l_v2Him(l_v3Him.x, l_v3Him.z);
        const float l_fFar = glm::dot(l_v2To, l_v2Him), l_fSide = std::fabs(l_v2To.x * l_v2Him.y - l_v2To.y * l_v2Him.x);
        return l_oV.m_v3Eye.y < 2.4f && l_fFar > 0.0f && l_fFar < 2.0f && l_fSide < 0.45f;
    };
    for (const auto& [l_strMove, l_oD] : l_oS.f_All()) {
        CHECK(l_jMoves.contains(l_strMove), l_strMove + " is a move");
        if (l_strMove.rfind("boy_", 0) != 0) CHECK(l_setClips.insert(l_oD.m_strClip).second && l_jHits.value(l_oD.m_strClip, 0) == l_oS.f_HitMs(), l_strMove + ": an animation no other has, its blow with the hit");
        for (const toms::sUltimateCue& l_oC : l_oD.m_vCues) CHECK(l_oC.m_bSound || l_setFx.count(l_oC.m_strName), l_strMove + ": no effect " + l_oC.m_strName);
        l_oS.f_Start(0, l_strMove);
        for (int l_iMs = 0; l_iMs < l_oS.f_ShowMs(); l_iMs += 50) {
            l_oS.f_Step(50);
            const toms::sUltimateView l_oV = l_oS.f_View(l_oAt);
            CHECK(!l_fnHidden(l_oV), l_strMove + ": the hero's back hides the boss at " + std::to_string(l_iMs));
            const float l_fFoe = glm::length(glm::vec2(l_oV.m_v3Eye.x - 0.5f, l_oV.m_v3Eye.z + 1.5f)), l_fHero = glm::length(glm::vec2(l_oV.m_v3Eye.x + 1.9f, l_oV.m_v3Eye.z - 2.2f));
            CHECK((l_fFoe > 1.2f || l_oV.m_v3Eye.y > 3.0f) && (l_fHero > 0.6f || l_oV.m_v3Eye.y > 1.8f) && l_oV.m_v3Eye.y > 0.1f, l_strMove + ": the camera stands in somebody or the ground at " + std::to_string(l_iMs));
        }
        l_oS.f_Stop();
        const toms::sUltimateScene l_oSmall{l_oAt.m_v3Foe, l_oAt.m_v3Hero, 1.8f, 1.8f};   // a boss as small as the hero: the hit must not fill the picture
        l_oS.f_Start(0, l_strMove);
        l_oS.f_Step(l_oS.f_HitMs());
        CHECK(glm::length(l_oS.f_View(l_oSmall).m_v3Eye - l_oAt.m_v3Hero) > 2.5f, l_strMove + ": the camera is too near the hero at the hit");
        l_oS.f_Stop();
    }
}

}  // namespace

int main() {
    f_TestTimes();
    f_TestShipped();
    if (!g_iFail) std::printf("all ultimate_show tests passed\n");
    return g_iFail ? 1 : 0;
}
