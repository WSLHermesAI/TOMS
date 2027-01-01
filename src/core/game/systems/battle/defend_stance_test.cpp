// defend_stance_test.cpp -- defend_stance.h: how long a guard lasts (equipment, the longest), that it runs out, and what it does
// meanwhile. Plain numbers, no game. Exits 0 on success.
#include "defend_stance.h"

#include <json.hpp>

#include <cstdio>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

int main() {
    toms::cDefendStance l_oD;
    l_oD.f_SetRules(toms::f_DefendRulesFromJson(nlohmann::json::parse(R"({"damage": 0.5, "parry": 1.5, "seconds": 10, "maxSeconds": 20})")));
    CHECK(!l_oD.f_On() && l_oD.f_Damage(40) == 40 && l_oD.f_ParryMul() == 1.0f, "no guard: nothing changes");

    l_oD.f_Start(0);
    CHECK(l_oD.f_On() && l_oD.f_WholeSeconds() == 10 && l_oD.f_SecondsLeft() == 10 && l_oD.f_Share() == 1.0f, "10 seconds without equipment");
    CHECK(l_oD.f_Damage(40) == 20 && l_oD.f_ParryMul() == 1.5f, "half the damage, an easier perfect guard");
    l_oD.f_Update(4500);
    CHECK(l_oD.f_SecondsLeft() == 6 && l_oD.f_Damage(40) == 20, "still on after a hit: it lasts its time, not one attack");
    l_oD.f_Update(6000);
    CHECK(!l_oD.f_On() && l_oD.f_SecondsLeft() == 0 && l_oD.f_Damage(40) == 40, "over");

    l_oD.f_Start(5);
    CHECK(l_oD.f_WholeSeconds() == 15, "equipment makes it longer");
    l_oD.f_Start(30);
    CHECK(l_oD.f_WholeSeconds() == 20, "never longer than the longest");
    l_oD.f_Start(-4);
    CHECK(l_oD.f_WholeSeconds() == 10, "never shorter than the shortest");
    l_oD.f_Reset();
    CHECK(!l_oD.f_On(), "a new fight starts without it");

    const toms::sDefendRules l_oPlain = toms::f_DefendRulesFromJson(nlohmann::json());
    CHECK(l_oPlain.m_iSeconds == 10 && l_oPlain.m_iMaxSeconds == 20, "no data: the defaults");
    if (!g_iFail) std::printf("defend_stance_test: all passed\n");
    return g_iFail ? 1 : 0;
}
