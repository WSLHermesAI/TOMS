// magic_knife_test.cpp -- the magic knife's plays (docs/gameplay/47): the six-pointed star, misses in a row, and that the shipped bar
// stays easy to tap. Exits 0 on success. Runs in assets/ (tests/CMakeLists.txt).
#include "combo_play.h"
#include "gesture.h"
#include "weapon_play.h"

#include <json.hpp>
#include <cmath>
#include <cstdio>

using namespace toms;

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

int main() {
    {   // the six-pointed star (docs/gameplay/47): every point once, all on the circle, back at the first
        const auto l_vStar = f_ShapeCorners("hexagram");
        CHECK(l_vStar.size() == 7 && f_ShapeClosed("hexagram"), "a hexagram: 6 points, closed");
        bool l_bApart = true, l_bOnRing = true;
        for (size_t l_nI = 0; l_nI < 6; l_nI++) {
            l_bOnRing = l_bOnRing && std::fabs(glm::length(l_vStar[l_nI] - glm::vec2(0.5f)) - 0.5f) < 0.001f;
            for (size_t l_nK = l_nI + 1; l_nK < 6; l_nK++) l_bApart = l_bApart && glm::length(l_vStar[l_nI] - l_vStar[l_nK]) > 0.4f;
        }
        CHECK(l_bApart && l_bOnRing && glm::length(l_vStar.front() - l_vStar.back()) < 0.001f, "six different points on the circle");
        cShapeTrace l_oT;   // tapped one by one, no line needed
        l_oT.f_Start("hexagram", {300, 300}, 380, 60, /*l_bEveryPoint=*/true);
        CHECK(l_oT.f_StepCount() == 6 && l_oT.f_Steps() == 0, "six steps");
        const auto l_vP = l_oT.f_Points();
        CHECK(l_oT.f_Pointer(0, l_vP[1].x, l_vP[1].y) == 0, "not the due point: nothing");
        l_oT.f_Pointer(2, 0, 0);
        int l_iSteps = 0;
        for (size_t l_nK = 0; l_nK < 6; l_nK++) {
            CHECK(!l_oT.f_Done() && glm::length(l_oT.f_StepAt((int)l_nK) - l_vP[l_nK]) < 0.001f, "the point that is this step");
            l_iSteps += l_oT.f_Pointer(0, l_vP[l_nK].x + 40.0f, l_vP[l_nK].y);
            l_oT.f_Pointer(2, l_vP[l_nK].x, l_vP[l_nK].y);
        }
        CHECK(l_iSteps == 6 && l_oT.f_Done() && l_oT.f_Steps() == 6, "six taps, 40 px off: six steps, the last side closes by itself");
    }
    {   // missFail 4: the fourth miss in a row fails, not the second
        sComboSettings l_oM;
        l_oM.m_iSweepMs = 1000;
        l_oM.m_fHitWindow = 0.05f;
        l_oM.m_iMissFail = 4;
        cComboPlay l_oC;
        l_oC.f_Start(l_oM, 0.0f);
        l_oC.f_Update(125);   // half way to the first point
        for (int l_iK = 0; l_iK < 3; l_iK++) l_oC.f_Tap();
        CHECK(l_oC.f_Running() && l_oC.f_MissesInRow() == 3, "three misses in a row: still running");
        l_oC.f_Tap();
        CHECK(l_oC.f_Done() && l_oC.f_Result().m_bFailed, "the fourth: a fail");
    }
    {   // the shipped bar: at every level and with a full charge, a point can be tapped over a third of a second
        const sWeaponPlayTable l_oT = f_LoadWeaponPlay("data/weapon_play.json");
        const sWeaponPlay& l_oKnife = l_oT.f_Get("qingxiao_blade");
        CHECK(l_oKnife.m_strId == "qingxiao_blade" && l_oKnife.m_bTapHits && l_oKnife.m_strUltimate == "azure_hexagram", "its own entry: cuts at each point, the star");
        int l_iBars = 0;
        for (const auto& [l_strId, l_oW] : l_oT.m_mapWeapons) {   // every weapon with the bar has the same one (the owner, 2026-12-27)
            if (l_oW.m_strPlay != "track") continue;
            l_iBars++;
            CHECK(l_oW.m_iSweepMs == l_oKnife.m_iSweepMs && l_oW.m_iMissFail == l_oKnife.m_iMissFail && l_oW.m_iMaxSweeps == l_oKnife.m_iMaxSweeps &&
                      l_oW.m_bTurnBack && f_MissBackPoints(l_oW, 1) == 1, "the same bar for every weapon that has one");
        for (int l_iLv = 1; l_iLv <= f_WeaponMaxLevel(l_oW); l_iLv++)
            for (float l_fCharge : {0.0f, 1.0f}) {
                int l_iOpen = 0;
                for (int l_iMs = 5; l_iMs < 1500; l_iMs += 5) {   // a tap at this moment: does it take the first point?
                    cComboPlay l_oC;
                    l_oC.f_Start(f_ComboSettings(l_oW, l_iLv), l_fCharge);
                    l_oC.f_Update(l_iMs);
                    if (l_oC.f_Tap() == cComboPlay::eTap::Hit && l_oC.f_PointsHit()[0]) l_iOpen += 5;
                }
                CHECK(l_iOpen >= 333, "a point's window is a third of a second or more");
            }
        }
        CHECK(l_iBars == 6, "the knife, the wand, the daggers, the hammer, bare hands and the default");
    }
    if (g_iFail) { std::printf("magic_knife_test: %d failure(s)\n", g_iFail); return 1; }
    std::printf("magic_knife_test: all passed\n");
    return 0;
}
