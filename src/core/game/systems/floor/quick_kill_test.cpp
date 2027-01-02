// quick_kill_test.cpp -- quick_kill.h: when a monster is far too weak for the hero, and the cut's clock (docs/gameplay/58). No game.
// Exits 0 on success.
#include "quick_kill.h"

#include <json.hpp>

#include <cstdio>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

int main() {
    toms::cQuickKill l_oQ;
    l_oQ.f_Load({{"hits", 1.5}, {"hurt", 0.03}, {"cutMs", 200}, {"goneMs", 400}});   // name-ok: the file's own words
    using sFoe = toms::sQuickFoe;
    CHECK(l_oQ.f_Easy({sFoe{50, 60, 2}}, 400), "one hit beats it and it hardly hurts: easy");
    CHECK(!l_oQ.f_Easy({sFoe{200, 60, 2}}, 400), "it takes four hits: a fight");
    CHECK(!l_oQ.f_Easy({sFoe{50, 60, 40}}, 400), "its hit takes a tenth of his HP: a fight");
    CHECK(!l_oQ.f_Easy({sFoe{1, 60, 0, true}}, 400), "a boss, a metal body: always a fight");
    CHECK(l_oQ.f_Easy({sFoe{40, 60, 2}, sFoe{40, 60, 2}}, 400) && !l_oQ.f_Easy({sFoe{50, 60, 2}, sFoe{50, 60, 2}}, 400), "its company counts with it");
    CHECK(!l_oQ.f_Easy({}, 400), "nobody: nothing to ask");

    int l_iCuts = 0, l_iOver = 0, l_iWho = -1;
    l_oQ.f_SetOnCut([&] { l_iCuts++; });
    l_oQ.f_SetOnOver([&] { l_iOver++; l_iWho = l_oQ.f_Entity(); });
    l_oQ.f_Update(1000);
    CHECK(!l_oQ.f_On() && l_iOver == 0, "not asked for: nothing");
    l_oQ.f_Start(7);
    l_oQ.f_Update(100);
    CHECK(l_oQ.f_On() && l_oQ.f_Lunge() > 0.4f && l_iCuts == 0 && l_oQ.f_FoeLook().m_fSlash < 0.0f, "he steps at it");
    l_oQ.f_Update(120);
    CHECK(l_iCuts == 1 && l_oQ.f_FoeLook().m_fSlash >= 0.0f && l_oQ.f_FoeLook().m_fFlash > 0.5f, "the cut, once");
    const float l_fHigh = l_oQ.f_FoeLook().m_fHigh;
    l_oQ.f_Update(300);
    CHECK(l_iCuts == 1 && l_oQ.f_FoeLook().m_fHigh < l_fHigh && l_oQ.f_FoeLook().m_fAlpha < 0.5f, "it sinks and fades");
    l_oQ.f_Update(200);
    CHECK(!l_oQ.f_On() && l_iOver == 1 && l_iWho == 7, "over: the win for that monster, once");

    l_oQ.f_Load({{"on", false}});   // name-ok
    CHECK(!l_oQ.f_Easy({sFoe{1, 60, 0}}, 400), "switched off");
    if (g_iFail == 0) std::printf("quick_kill_test: ok\n");
    return g_iFail ? 1 : 0;
}
