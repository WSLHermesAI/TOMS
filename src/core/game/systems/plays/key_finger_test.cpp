// key_finger_test.cpp -- key_finger.h: each play won by the directions and confirm alone, by the play's own rules. Plain data,
// no game. Exits 0 on success.
#include "key_finger.h"

#include "attack_moment.h"
#include "game_names.h"
#include "gesture.h"
#include "touch_play.h"

#include <cmath>
#include <cstdio>

using namespace toms;

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

namespace {

// A play and the keys on it: each step is one frame of 16 ms
struct sRig {
    cTouchPlay m_oP;
    cKeyFinger m_oK;
    sKeyFingerFrame m_oF;
    int m_iPresses = 0;
    void f_Frame() {
        m_oF.m_iDtMs = 16;
        m_oK.f_Play(m_oF, m_oP, [this](int l_iPhase, float l_fX, float l_fY) { m_iPresses += l_iPhase == 0; m_oP.f_Pointer(l_iPhase, l_fX, l_fY); });
        m_oP.f_Update(16);
    }
    void f_Frames(int l_iN) { for (int l_iK = 0; l_iK < l_iN; l_iK++) f_Frame(); }
    void f_Confirm() { m_oF.m_bConfirm = true; f_Frame(); m_oF.m_bConfirm = false; f_Frame(); }
    void f_Way(int l_iDx, int l_iDy) { m_oF.m_v2Dir = {l_iDx, l_iDy}; f_Frames(5); m_oF.m_v2Dir = {0, 0}; f_Frame(); }
};
const glm::vec4 g_v4Area(500, 100, 300, 200);

void f_TestSwipes() {
    static const glm::ivec2 l_arrWays[8] = {{1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}};
    sTouchPlaySettings l_oS;
    sRig l_oR;
    l_oR.m_oP.f_Start(ePlayType::eSWIPE_CHAIN, 6, false, g_v4Area, 5, l_oS);
    int l_iAsked = 0;
    for (int l_iGuard = 0; l_oR.m_oP.f_Running() && l_iGuard < 60; l_iGuard++) {
        const int l_iK = l_oR.m_oP.f_Index();
        if (l_iK >= l_oR.m_oP.f_Points()) break;
        l_iAsked++;
        if (l_oR.m_oP.f_CueKind(l_iK) == gesture::g_pszWay) {
            const glm::ivec2 l_v2W = l_arrWays[l_oR.m_oP.f_CueDir(l_iK) & 7] * (l_oR.m_oP.f_CueReversed(l_iK) ? -1 : 1);
            l_oR.f_Way(l_v2W.x, l_v2W.y);
        } else l_oR.f_Confirm();
    }
    CHECK(l_iAsked >= 6 && l_oR.m_oP.f_Result().m_iHits == l_oR.m_oP.f_Points(), "a chain of ways: each by its direction, the slants too");
    // a slant pressed one key after the other is still one swipe
    sRig l_oT;
    l_oT.m_oP.f_Start(ePlayType::eFREE_SWIPE, 0, false, g_v4Area, 5, l_oS);
    l_oT.m_oF.m_v2Dir = {1, 0};
    l_oT.f_Frames(2);
    l_oT.m_oF.m_v2Dir = {1, 1};
    l_oT.f_Frames(10);
    CHECK(l_oT.m_iPresses == 1, "two directions close together: one swipe");
    l_oT.m_oF.m_v2Dir = {0, 0};
    l_oT.f_Frame();
    l_oT.f_Confirm();
    CHECK(l_oT.m_iPresses == 2, "confirm swipes too where any swipe counts");
}

void f_TestCircles() {
    sRig l_oR;
    l_oR.m_oP.f_Start(ePlayType::eSEQUENCE_CLICK, 4, false, g_v4Area, 9);
    glm::vec2 l_v2At(0.0f);
    l_oR.f_Frames(20);
    CHECK(!l_oR.m_oK.f_Ring(l_v2At), "no ring while they are counted");
    for (int l_iGuard = 0; l_oR.m_oP.f_CirclePhase() != cTouchPlay::eCirclePhase::Tap && l_iGuard < 400; l_iGuard++) l_oR.f_Frame();
    l_oR.f_Frames(60);
    for (int l_iGuard = 0; l_oR.m_oP.f_Running() && l_iGuard < 40; l_iGuard++) {   // the ring stepped toward the one due, then confirm
        const int l_iDue = l_oR.m_oP.f_Index();
        if (l_iDue >= (int)l_oR.m_oP.f_Circles().size()) break;
        const glm::vec2 l_v2Due(l_oR.m_oP.f_Circles()[(size_t)l_iDue].m_fX, l_oR.m_oP.f_Circles()[(size_t)l_iDue].m_fY);
        CHECK(l_oR.m_oK.f_Ring(l_v2At), "a ring to move");
        const glm::vec2 l_v2D = l_v2Due - l_v2At;
        if (glm::length(l_v2D) < 1.0f) { l_oR.f_Confirm(); continue; }
        const int l_iSector = (int)std::lround(std::atan2(l_v2D.y, l_v2D.x) / 0.785398f);
        const float l_fA = (float)l_iSector * 0.785398f;
        l_oR.f_Way((int)std::lround(std::cos(l_fA)), (int)std::lround(std::sin(l_fA)));
    }
    CHECK(l_oR.m_oP.f_Result().m_iHits == 4, "the spots in order: a ring moved by the directions, confirm taps");
}

void f_TestBow() {
    sRig l_oR;
    sTouchPlaySettings l_oS;
    l_oS.m_fBowShakePx = 0.0f;
    l_oR.m_oP.f_Start(ePlayType::ePULL_RELEASE, 1, false, g_v4Area, 7, l_oS);
    l_oR.f_Frames(60);   // the target has stopped
    l_oR.m_oF.m_bConfirm = true;
    l_oR.f_Frames(2);
    const glm::vec2 l_v2T(l_oR.m_oP.f_Target().m_fX, l_oR.m_oP.f_Target().m_fY);
    CHECK(l_oR.m_oP.f_Aiming() && glm::length(l_oR.m_oP.f_Crosshair() - l_v2T) > 30.0f, "held: pulled, the aim beside the target");
    for (int l_iK = 0; l_iK < 60; l_iK++) {   // steered onto it
        const glm::vec2 l_v2D = l_v2T - l_oR.m_oP.f_Crosshair();
        l_oR.m_oF.m_v2Dir = {std::fabs(l_v2D.x) > 3.0f ? (l_v2D.x > 0 ? 1 : -1) : 0, std::fabs(l_v2D.y) > 3.0f ? (l_v2D.y > 0 ? 1 : -1) : 0};
        l_oR.f_Frame();
    }
    CHECK(glm::length(l_oR.m_oP.f_Crosshair() - l_v2T) < 6.0f, "the directions steer the aim the way they point");
    l_oR.m_oF.m_bConfirm = false;
    l_oR.m_oF.m_v2Dir = {0, 0};
    l_oR.f_Frame();
    CHECK(l_oR.m_oP.f_Done() && l_oR.m_oP.f_Result().m_iHits == 1, "let go: the arrow hits");

    sRig l_oG;   // the long bow: the line grows by itself
    l_oS.m_fBowGrowPerSec = 0.30f;
    l_oS.m_v2BowOrigin = {100.0f, 500.0f};
    l_oG.m_oP.f_Start(ePlayType::ePULL_RELEASE, 1, false, g_v4Area, 7, l_oS);
    l_oG.f_Frames(60);
    l_oG.m_oF.m_bConfirm = true;
    l_oG.f_Frames(230);
    CHECK(l_oG.m_oP.f_Aiming() && l_oG.m_oP.f_TipTier() >= 1.0f, "the long bow: held, its line is at the target");
    l_oG.m_oF.m_bConfirm = false;
    l_oG.f_Frame();
    CHECK(l_oG.m_oP.f_Done() && l_oG.m_oP.f_Result().m_iHits == 1, "...and let go it hits");
}

void f_TestOthers() {
    sRig l_oD;
    l_oD.m_oP.f_Start(ePlayType::eDRAW_SHAPE, 0, true, g_v4Area, 1);
    for (int l_iK = 0; l_iK < 8 && l_oD.m_oP.f_Running(); l_iK++) l_oD.f_Confirm();
    CHECK(l_oD.m_oP.f_Trace().f_Done(), "a shape traced: confirm goes to each corner in turn");

    sRig l_oM;
    l_oM.m_oP.f_Start(ePlayType::eMASH, 10, true, g_v4Area, 1);
    for (int l_iK = 0; l_iK < 5; l_iK++) l_oM.f_Confirm();
    CHECK(l_oM.m_iPresses == 5 && l_oM.m_oP.f_Hits() == 5, "mash: each confirm a tap");

    sTouchPlaySettings l_oS;
    l_oS.m_bSpinFree = true;
    sRig l_oC;
    l_oC.m_oP.f_Start(ePlayType::eSPIN_CIRCLE, 10, true, glm::vec4(300, 100, 340, 340), 1, l_oS);
    for (int l_iK = 0; l_iK <= 80; l_iK++) {   // the stick twice round
        const float l_fA = (float)l_iK / 40.0f * 6.2831853f;
        l_oC.m_oF.m_v2Stick = {std::cos(l_fA), std::sin(l_fA)};
        l_oC.f_Frame();
    }
    CHECK(l_oC.m_oP.f_Result().m_iHits == 2, "the stick twice round: two turns");
    l_oC.m_oF.m_v2Stick = {0.0f, 0.0f};
    l_oC.f_Frame();
    static const glm::ivec2 l_arrRound[4] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
    for (int l_iK = 0; l_iK <= 4; l_iK++) { l_oC.m_oF.m_v2Dir = l_arrRound[l_iK % 4]; l_oC.f_Frames(9); }
    CHECK(l_oC.m_oP.f_Result().m_iHits == 3, "the four directions one after another: a turn");
}

// A monster's attack: a swipe its way, a tap, a shape; a key held from before is no press
void f_TestMoment() {
    cKeyFinger l_oK;
    sAttackMomentState l_oM;
    l_oM.m_iFoe = 0;
    sKeyFingerFrame l_oF;
    l_oF.m_iDtMs = 16;
    std::vector<glm::vec3> l_vGot;
    auto l_fnGot = [&](int l_iPhase, float l_fX, float l_fY) { l_vGot.push_back({l_fX, l_fY, (float)l_iPhase}); };
    l_oF.m_bConfirm = true;
    l_oK.f_Idle(l_oF);
    l_oM.m_strAnswer = answer::g_pszTap;
    l_oK.f_Moment(l_oF, l_oM, l_fnGot);
    CHECK(l_vGot.empty(), "confirm held since before: no tap");
    l_oF.m_bConfirm = false;
    l_oK.f_Moment(l_oF, l_oM, l_fnGot);
    l_oF.m_bConfirm = true;
    l_oK.f_Moment(l_oF, l_oM, l_fnGot);
    CHECK(l_vGot.size() == 2 && l_vGot[0].z == 0.0f && l_vGot[1].z == 2.0f, "a tap");
    l_vGot.clear();
    l_oF.m_bConfirm = false;
    l_oF.m_v2Dir = {-1, 0};
    for (int l_iK = 0; l_iK < 6; l_iK++) l_oK.f_Moment(l_oF, l_oM, l_fnGot);
    CHECK(l_vGot.size() > 4 && l_vGot.back().x < l_vGot.front().x - 100.0f && std::fabs(l_vGot.back().y - l_vGot.front().y) < 1.0f, "left: one swipe to the left");
    l_vGot.clear();
    l_oF.m_v2Dir = {0, 0};
    l_oM.m_strAnswer = answer::g_pszShape;
    l_oM.m_strShape = gesture::g_pszV;
    l_oK.f_Moment(l_oF, l_oM, l_fnGot);
    l_oF.m_bConfirm = true;
    l_oK.f_Moment(l_oF, l_oM, l_fnGot);
    std::vector<glm::vec2> l_vStroke;
    for (const glm::vec3& l_v3P : l_vGot) l_vStroke.push_back({l_v3P.x, l_v3P.y});
    CHECK(f_MatchGesture(l_vStroke, gesture::g_pszV), "a shape: confirm draws it");
}

}  // namespace

int main() {
    f_TestSwipes();
    f_TestCircles();
    f_TestBow();
    f_TestOthers();
    f_TestMoment();
    std::printf(g_iFail ? "key_finger_test: %d failures\n" : "key_finger_test: OK\n", g_iFail);
    return g_iFail ? 1 : 0;
}
