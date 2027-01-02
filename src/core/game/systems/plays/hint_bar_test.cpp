// hint_bar_test.cpp -- the twin daggers' bar (hint_bar.h, docs/gameplay/54): what it asks, when it takes an answer, what a miss does.
#include "hint_bar.h"
#include "touch_play.h"
#include "weapon_play.h"

#include <cmath>
#include <cstdio>
#include <random>

using namespace toms;

static int g_iFails = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL line %d: %s\n", __LINE__, msg); g_iFails++; } } while (0)

static glm::vec2 f_Way(int l_iDir) { return {std::cos((float)l_iDir * 0.7853982f), std::sin((float)l_iDir * 0.7853982f)}; }

// The hint due, answered as it asks (l_bRight) or not
static cHintBar::eAnswer f_Answer(cHintBar& l_oB, bool l_bRight) {
    const cHintBar::sHint l_oH = l_oB.f_Hints()[(size_t)l_oB.f_Next()];
    l_oB.f_Pointer(0, {100.0f, 100.0f});
    if (l_oH.m_bTap == l_bRight) return l_oB.f_Pointer(2, {103.0f, 101.0f});   // a click
    return l_oB.f_Pointer(1, glm::vec2(100.0f) + 60.0f * f_Way(l_oH.m_iDir));   // a swipe, before the finger lifts
}

static void f_Until(cHintBar& l_oB, int l_iBeforeMs) {   // to this long before the hint due
    const int l_iAt = l_oB.f_Hints()[(size_t)l_oB.f_Next()].m_iAtMs;
    static int l_iNow = 0;
    if (l_oB.f_Next() == 0) l_iNow = 0;
    l_oB.f_Update(l_iAt - l_iBeforeMs - l_iNow);
    l_iNow = l_iAt - l_iBeforeMs;
}

int main() {
    std::mt19937 l_oRng(7);
    const sHintBarSettings l_oS;
    {   // both kinds and every way come up
        cHintBar l_oB;
        l_oB.f_Start(400, l_oS, l_oRng);
        int l_iTaps = 0, l_arrWays[8] = {};
        for (const auto& l_oH : l_oB.f_Hints()) { l_iTaps += l_oH.m_bTap; l_arrWays[l_oH.m_iDir]++; }
        CHECK(l_iTaps > 90 && l_iTaps < 190, "about a third only want a click");
        for (int l_iN : l_arrWays) CHECK(l_iN > 0, "each of the 8 ways is asked for");
    }
    {   // in time and right, one after another
        cHintBar l_oB;
        l_oB.f_Start(6, l_oS, l_oRng);
        CHECK(f_Answer(l_oB, true) == cHintBar::eAnswer::None && l_oB.f_Next() == 0, "too early: nothing, the hint is still due");
        for (int l_iK = 0; l_iK < 6; l_iK++) {
            f_Until(l_oB, l_iK % 2 == 0 ? 0 : 150);
            CHECK(l_oB.f_Open(), "the marker is on it");
            CHECK(f_Answer(l_oB, true) == (l_iK % 2 == 0 ? cHintBar::eAnswer::Perfect : cHintBar::eAnswer::Right), "right, and perfect in the middle");
        }
        CHECK(l_oB.f_Done(), "all six");
    }
    {   // the wrong kind, the wrong way, let pass
        cHintBar l_oB;
        l_oB.f_Start(2, l_oS, l_oRng);
        f_Until(l_oB, 0);
        CHECK(f_Answer(l_oB, false) == cHintBar::eAnswer::Wrong, "a click for an arrow, a swipe for a dot: wrong");
        sHintBarSettings l_oWays = l_oS;
        l_oWays.m_fTapShare = 0.0f;
        l_oB.f_Start(1, l_oWays, l_oRng);
        l_oB.f_Update(l_oWays.m_iLeadMs);
        l_oB.f_Pointer(0, {0.0f, 0.0f});
        CHECK(l_oB.f_Pointer(1, 60.0f * f_Way(l_oB.f_Hints()[0].m_iDir + 1)) == cHintBar::eAnswer::Wrong, "the next way over is wrong");
        l_oB.f_Start(2, l_oWays, l_oRng);
        CHECK(!l_oB.f_Update(l_oWays.m_iLeadMs + l_oWays.m_iWindowMs) && l_oB.f_Update(10) && l_oB.f_Next() == 1, "let pass: a miss");
        l_oB.f_GiveTime(500);
        CHECK(!l_oB.f_Open() && !l_oB.f_Update(300) && !l_oB.f_Open(), "after a wait the next one is half a second ahead");
    }
    {   // quicker and quicker (the owner, 2027-01-02), never under the least, and one answer never fits two hints
        sHintBarSettings l_oQ = l_oS;
        l_oQ.m_iStepMs = 760; l_oQ.m_fQuicken = 0.84f; l_oQ.m_iMinStepMs = 400;
        cHintBar l_oB;
        l_oB.f_Start(8, l_oQ, l_oRng);
        const auto& l_vH = l_oB.f_Hints();
        for (size_t l_nK = 2; l_nK < l_vH.size(); l_nK++) {
            const int l_iGap = l_vH[l_nK].m_iAtMs - l_vH[l_nK - 1].m_iAtMs, l_iWas = l_vH[l_nK - 1].m_iAtMs - l_vH[l_nK - 2].m_iAtMs;
            CHECK(l_iGap >= 400 && (l_iGap < l_iWas || l_iGap == 400), "each step shorter than the one before");
            CHECK(l_vH[l_nK].m_iWindowMs + l_vH[l_nK - 1].m_iWindowMs <= l_iGap, "the windows do not meet");
            CHECK(l_oB.f_At((int)l_nK) > l_oB.f_At((int)l_nK - 1) && l_oB.f_At((int)l_nK) < 1.0f, "drawn in order on the bar");
        }
    }
    {   // the play: each right answer is a hit, the first miss ends it with no closing blow
        cTouchPlay l_oP;
        l_oP.f_Start(ePlayType::eHINT_BAR, 4, false, glm::vec4(100, 100, 600, 160), 3);
        l_oP.f_Update(l_oS.m_iLeadMs);
        const cHintBar::sHint l_oH = l_oP.f_Bar().f_Hints()[0];
        l_oP.f_Pointer(0, 300.0f, 300.0f);
        const glm::vec2 l_v2To = glm::vec2(300.0f) + (l_oH.m_bTap ? 0.0f : 80.0f) * f_Way(l_oH.m_iDir);
        l_oP.f_Pointer(1, l_v2To.x, l_v2To.y);
        l_oP.f_Pointer(2, l_v2To.x, l_v2To.y);
        const auto l_vHits = l_oP.f_TakeHits();
        CHECK(l_vHits.size() == 1 && l_vHits[0].m_bOk && l_vHits[0].m_bPerfect && l_oP.f_Running(), "a hit at once, and on to the next");
        l_oP.f_Update(l_oS.m_iStepMs + l_oS.m_iWindowMs + 20);
        CHECK(l_oP.f_Done() && l_oP.f_Result().m_iHits == 1 && l_oP.f_Result().m_bStopped && !l_oP.f_Result().m_bFailed, "the second let pass: the attack stops, one hit made");
        l_oP.f_Start(ePlayType::eHINT_BAR, 4, false, glm::vec4(100, 100, 600, 160), 3);
        l_oP.f_AutoPlay(4, 1.0f, -1.0f);
        CHECK(l_oP.f_Result().m_iHits == 4 && !l_oP.f_Result().m_bStopped, "all four: not stopped");
    }
    {   // the weapon's data
        const sWeaponPlayTable l_oT = f_LoadWeaponPlay("data/weapon_play.json");
        const sWeaponPlay& l_oD = l_oT.f_Get("twin_daggers");
        CHECK(l_oD.m_strPlay == "hintBar" && l_oD.m_fComboDamage > 0.0f && l_oD.m_fAnswerShare > 0.5f, "the daggers play the bar, each cut harder");
        for (int l_iK = 1; l_iK <= 6; l_iK++) CHECK(l_oD.f_ComboTierAt(l_iK) && !l_oD.f_ComboTierAt(l_iK)->m_strClip.empty(), "a clip of its own for each cut");
    }
    std::printf(g_iFails ? "%d failed\n" : "hint_bar_test: all passed\n", g_iFails);
    return g_iFails ? 1 : 0;
}
