// fp_pad_test.cpp -- fp_pad.h: the first-person view's arrows on the screen as an object of its own (docs/gameplay/29
// §1). No game, no renderer (f_Build gives the squares). Exits 0 on success.
#include "fp_pad.h"

#include "game_names.h"   // toms::walk_action

#include <json.hpp>
#include <cstdio>
#include <string>
#include <vector>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    toms::cFpPad l_oPad;
    l_oPad.f_LoadLook({{"size", 80}, {"phoneSize", 10}});   // name-ok: the file's own words
    CHECK(l_oPad.f_Look().m_fSize == 80.0f, "the look's size");
    CHECK(l_oPad.f_Look().m_fPhoneSize == toms::cFpPad::m_fMinSize, "a size too small is taken up to the least");

    const toms::sFpPadScreen l_oScr{1280.0f, 720.0f, false};
    const std::vector<toms::sFpPadButton> l_vB = l_oPad.f_Buttons(l_oScr);
    CHECK(l_vB.size() == 6, "four steps and two turns");
    CHECK(l_vB[0].m_iDy == -1 && l_vB[1].m_iDy == 1 && l_vB[2].m_iDx == -1 && l_vB[3].m_iDx == 1, "the steps' ways");
    CHECK(l_vB[4].m_iTurn == -1 && l_vB[5].m_iTurn == 1, "the turns");
    for (const toms::sFpPadButton& l_oB : l_vB)
        CHECK(l_oB.m_fS == 80.0f && l_oB.m_fX >= 0 && l_oB.m_fY >= 0 && l_oB.m_fX + l_oB.m_fS <= 1280.0f && l_oB.m_fY + l_oB.m_fS <= 720.0f,
              "on the screen, its size");
    CHECK(l_oPad.f_Buttons(toms::sFpPadScreen{1280.0f, 720.0f, true})[0].m_fS == toms::cFpPad::m_fMinSize, "the phone's size");
    CHECK(l_oPad.f_Buttons(toms::sFpPadScreen{}).empty(), "no screen: no buttons");

    // the game hears each press
    int l_iStepDx = 9, l_iStepDy = 9, l_iSteps = 0, l_iTurn = 0, l_iTurns = 0;
    l_oPad.f_SetOnStep([&](int l_iDx, int l_iDy) { l_iStepDx = l_iDx; l_iStepDy = l_iDy; l_iSteps++; });
    l_oPad.f_SetOnTurn([&](int l_iQ) { l_iTurn = l_iQ; l_iTurns++; });

    CHECK(!l_oPad.f_Press(l_oScr, 5.0f, 5.0f) && l_iSteps == 0 && l_iTurns == 0, "a press off the buttons: not taken");

    // forward, held: one step now, then its way while held; gold while held
    CHECK(l_oPad.f_Press(l_oScr, l_vB[0].m_fX + 4.0f, l_vB[0].m_fY + 4.0f), "forward taken");
    CHECK(l_iSteps == 1 && l_iStepDx == 0 && l_iStepDy == -1, "forward: a step north of him");
    int l_iDx = 0, l_iDy = 0;
    l_oPad.f_HeldDir(l_iDx, l_iDy);
    CHECK(l_iDx == 0 && l_iDy == -1 && l_oPad.f_Held() == 0, "held: its way");
    l_oPad.f_Update(1000);
    CHECK(l_oPad.f_Lit() == -1 && l_oPad.f_Held() == 0, "the light's moment over; still held (gold)");
    l_oPad.f_Release();
    l_oPad.f_HeldDir(l_iDx, l_iDy);
    CHECK(l_iDx == 0 && l_iDy == 0 && l_oPad.f_Held() == -1, "let go: no way");

    // a turn: its event, lit a moment, never held
    CHECK(l_oPad.f_Press(l_oScr, l_vB[5].m_fX + 4.0f, l_vB[5].m_fY + 4.0f), "turn right taken");
    CHECK(l_iTurns == 1 && l_iTurn == 1 && l_iSteps == 1, "turn right heard, no step");
    CHECK(l_oPad.f_Lit() == 5 && l_oPad.f_Held() == -1, "lit, not held");
    l_oPad.f_Update(100);
    CHECK(l_oPad.f_Lit() == 5, "still lit at 100 ms");
    l_oPad.f_Update(100);
    CHECK(l_oPad.f_Lit() == -1, "out at 200 ms");

    // a key's action lights its button
    l_oPad.f_LightAction(l_oScr, toms::walk_action::g_pszLeft);
    CHECK(l_oPad.f_Lit() == 2, "the left key lights the left arrow");

    // the squares: each button's plate, the lit one gold
    std::vector<sQuad> l_vQ;
    l_oPad.f_Build(l_oScr, l_vQ);
    CHECK(l_vQ.size() > 6 * 3, "plates and arrows built");
    bool l_bGold = false;
    for (const sQuad& l_oQ : l_vQ) l_bGold = l_bGold || (l_oQ.m_arrTint[0] == 1.0f && l_oQ.m_arrTint[2] < 0.5f);
    CHECK(l_bGold, "the lit arrow gold");

    l_oPad.f_Press(l_oScr, l_vB[1].m_fX + 4.0f, l_vB[1].m_fY + 4.0f);
    l_oPad.f_Reset();
    CHECK(l_oPad.f_Lit() == -1 && l_oPad.f_Held() == -1, "the view switched: nothing lit, nothing held");

    std::printf(g_iFail ? "fp_pad_test: %d failed\n" : "fp_pad_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
