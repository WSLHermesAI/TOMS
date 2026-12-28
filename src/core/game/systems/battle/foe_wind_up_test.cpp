// foe_wind_up_test.cpp -- foe_wind_up.h: a whole wind-up stepped frame by frame lands its blow with the hit, never goes back,
// and a hit that comes early (a quick dodge) is caught up with. Exits 0 on success.
#include "attack_tempo.h"
#include "foe_wind_up.h"

#include <cmath>
#include <cstdio>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

int main() {
    using namespace toms;
    for (float l_fBlow : {320.0f, 540.0f, 900.0f})
        for (int l_iCurve = 0; l_iCurve < 4; l_iCurve++) {
            const sTempo l_oTempo{(eTempoCurve)l_iCurve, 1.0f};
            sWindUpFrame l_oF;
            l_oF.m_fBlowMs = l_fBlow;
            bool l_bForward = true, l_bHeld = true;
            for (float l_fMs = 0.0f; l_fMs < 1300.0f; l_fMs += 16.0f) {
                l_oF.m_fWound = l_oTempo.f_At(l_fMs / 1300.0f);
                l_oF.m_fToHitMs = 1300.0f - l_fMs;
                const float l_fSpeed = f_WindUpSpeed(l_oF);
                l_bForward = l_bForward && l_fSpeed >= 0.0f;
                l_oF.m_fClipMs += 16.0f * l_fSpeed;
                if (l_oF.m_fToHitMs > 260.0f) l_bHeld = l_bHeld && l_oF.m_fClipMs <= l_fBlow - std::fmin(240.0f, l_fBlow * 0.5f) + 1.0f;
            }
            CHECK(l_bForward, "never back");
            CHECK(l_bHeld, "held before the blow until it is time");
            CHECK(std::fabs(l_oF.m_fClipMs - l_fBlow) < 20.0f, "the blow lands with the hit");
        }
    {   // dodged at once: the blow follows within a moment
        sWindUpFrame l_oF;
        l_oF.m_fBlowMs = 540.0f;
        l_oF.m_fClipMs = 60.0f;
        for (l_oF.m_fSinceHitMs = 0.0f; l_oF.m_fSinceHitMs < 160.0f; l_oF.m_fSinceHitMs += 16.0f) l_oF.m_fClipMs += 16.0f * f_WindUpSpeed(l_oF);
        CHECK(l_oF.m_fClipMs >= 540.0f, "a hit that comes early: caught up with");
        CHECK(f_WindUpSpeed(l_oF) == 1.0f, "then its own speed");
    }
    CHECK(f_WindUpTint(0.0f, 500.0f, false) == glm::vec3(1.0f) && f_WindUpShake(0.0f, 500.0f) == 0.0f, "not wound up: as it is");
    CHECK(f_WindUpTint(1.0f, 100.0f, true).x > 1.5f, "the flash before the blow");
    std::printf(g_iFail ? "foe_wind_up_test: %d failed\n" : "foe_wind_up_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
