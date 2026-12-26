// boss_show_test.cpp -- boss_show.h: an entrance ends on the boss's mark and says once when it lands; the second meeting is
// short; a phase waits until it is taken and its look lasts until the next fight. Plain numbers. Exits 0 on success.
#include "boss_show.h"

#include <cmath>
#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    toms::cBossShow l_oS;
    l_oS.f_SetRules(nlohmann::json::parse(R"({"entrances": {"drop": {"from": [0, 4, 0], "fall": true, "landAt": 0.5, "shakePx": 20}, "walk": {"from": [0, 0, -2], "leanDeg": 10}},
        "again": {"ms": 1000, "revealMs": 400}})"));
    l_oS.f_Start();
    CHECK(l_oS.f_Pose(0.0f).m_v3Off.y == 0.0f && !l_oS.f_Lands(0.0f, 1.0f), "none met: on its mark");
    l_oS.f_Meet("gearjaw", "drop");
    CHECK(!l_oS.f_MetBefore() && l_oS.f_IntroMs(3400) == 3400 && l_oS.f_RevealMs(1400) == 1400, "the first time: all of it");
    CHECK(std::fabs(l_oS.f_Pose(0.0f).m_v3Off.y - 4.0f) < 0.01f && std::fabs(l_oS.f_Pose(0.25f).m_v3Off.y - 3.0f) < 0.01f, "falling, faster and faster");
    CHECK(l_oS.f_Pose(0.5f).m_v3Off.y == 0.0f && l_oS.f_Pose(1.0f).m_v3Off.y == 0.0f, "then on its mark");
    CHECK(!l_oS.f_Lands(0.3f, 0.49f) && l_oS.f_Lands(0.49f, 0.51f) && !l_oS.f_Lands(0.51f, 0.6f), "it lands once");
    l_oS.f_Meet("golem", "walk");
    CHECK(std::fabs(l_oS.f_Pose(0.5f).m_v3Off.z + 0.5f) < 0.01f && std::fabs(l_oS.f_Pose(0.5f).m_fLeanDeg - 2.5f) < 0.01f, "walking: it slows down");
    l_oS.f_Start();
    l_oS.f_Meet("gearjaw", "no such");
    CHECK(l_oS.f_MetBefore() && l_oS.f_IntroMs(3400) == 1000 && l_oS.f_RevealMs(1400) == 400 && l_oS.f_IntroMs(800) == 800, "met again: short");
    CHECK(l_oS.f_Pose(0.0f).m_v3Off.y == 0.0f, "no such entrance: on its mark");
    {   // a run's saved state put back: the same bosses are known
        toms::cBossShow l_oBack;
        l_oBack.f_SetMet(l_oS.f_Met());
        l_oBack.f_Meet("golem", "");
        CHECK(l_oS.f_Met().size() == 2 && l_oBack.f_MetBefore(), "the bosses met are kept in a saved state");
    }

    CHECK(l_oS.f_Waiting() == -1 && !l_oS.f_Look().m_bOn, "no phase");
    l_oS.f_Queue(1, nlohmann::json::parse(R"({"title": "t", "glow": [1, 0.5, 0], "moon": 0.4})"));
    CHECK(l_oS.f_Waiting() == 1 && !l_oS.f_Look().m_bOn, "it waits");
    const nlohmann::json l_jP = l_oS.f_Take();
    CHECK(l_jP.value("title", "") == "t" && l_oS.f_Waiting() == -1 && l_oS.f_Look().m_bOn && std::fabs(l_oS.f_Look().m_v3Glow.y - 0.5f) < 0.01f && std::fabs(l_oS.f_Look().m_fMoon - 0.4f) < 0.01f, "it begins");
    l_oS.f_Start();
    CHECK(!l_oS.f_Look().m_bOn && l_oS.f_Look().m_fMoon == 1.0f, "a new fight: its first look");
    if (g_iFail == 0) std::printf("boss_show_test: ok\n");
    return g_iFail ? 1 : 0;
}
