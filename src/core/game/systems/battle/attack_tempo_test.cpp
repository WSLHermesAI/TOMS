// attack_tempo_test.cpp -- attack_tempo.h: every curve goes forward from 0 to 1, a blow is never like the one before, its time
// stays within the rules. Exits 0 on success.
#include "attack_tempo.h"

#include <json.hpp>

#include <cmath>
#include <cstdio>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

int main() {
    using namespace toms;
    for (int l_iC = 0; l_iC < 4; l_iC++) {
        const sTempo l_oT{(eTempoCurve)l_iC, 1.0f};
        CHECK(std::fabs(l_oT.f_At(0.0f)) < 1e-4f && std::fabs(l_oT.f_At(1.0f) - 1.0f) < 1e-4f && l_oT.f_At(2.0f) <= 1.0001f, "from 0 to 1");
        bool l_bOn = true;
        for (int l_iK = 1; l_iK <= 100; l_iK++) l_bOn = l_bOn && l_oT.f_At((float)l_iK / 100.0f) > l_oT.f_At((float)(l_iK - 1) / 100.0f);
        CHECK(l_bOn, "always forward");
    }
    std::mt19937 l_oRng(3);
    cAttackTempo l_oA;
    CHECK(l_oA.f_Roll(l_oRng, true).m_fScale == 1.0f && l_oA.f_Roll(l_oRng, true).m_eCurve == eTempoCurve::Steady, "no rules: always steady");
    l_oA.f_LoadRules({{"min", 0.8f}, {"max", 1.2f}});   // name-ok: the file's own words
    eTempoCurve l_eLast = eTempoCurve::Steady;
    bool l_bNew = true, l_bIn = true;
    float l_fLow = 9.0f, l_fHigh = 0.0f;
    for (int l_iK = 0; l_iK < 200; l_iK++) {
        const sTempo l_oT = l_oA.f_Roll(l_oRng, true);
        l_bNew = l_bNew && l_oT.m_eCurve != l_eLast;
        l_eLast = l_oT.m_eCurve;
        l_bIn = l_bIn && l_oT.m_fScale >= 0.8f && l_oT.m_fScale <= 1.2f;
        l_fLow = std::min(l_fLow, l_oT.m_fScale);
        l_fHigh = std::max(l_fHigh, l_oT.m_fScale);
    }
    CHECK(l_bNew, "never the same curve twice running");
    CHECK(l_bIn && l_fLow < 0.85f && l_fHigh > 1.15f, "its time within the rules, all over them");
    CHECK(l_oA.f_Roll(l_oRng, false).m_eCurve == eTempoCurve::Steady, "waves: steady");
    std::printf(g_iFail ? "attack_tempo_test: %d failed\n" : "attack_tempo_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
