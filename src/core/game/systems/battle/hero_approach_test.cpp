// hero_approach_test.cpp -- hero_approach.h: the way in, the stay, the way back, from monster to monster, where he lands.
// Plain numbers, no game. Exits 0 on success.
#include "hero_approach.h"

#include <json.hpp>

#include <cmath>
#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

using namespace toms;

int main() {
    cHeroApproach l_oA;
    l_oA.f_Leave();
    l_oA.f_Update(1000);
    CHECK(!l_oA.f_On(), "at home until he starts");

    l_oA.f_Start(1);
    CHECK(l_oA.f_On() && l_oA.f_Phase() == eApproachPhase::Crouch && l_oA.f_Way() == 0.0f && l_oA.f_Foe() == 1, "he crouches on his own spot");
    int l_iMs = 0;
    float l_fWay = 0.0f, l_fUp = 0.0f, l_fCam = 0.0f;
    bool l_bForward = true;
    while (!l_oA.f_There() && l_iMs < 2000) {
        l_oA.f_Update(10);
        l_iMs += 10;
        l_bForward = l_bForward && l_oA.f_Way() >= l_fWay && l_oA.f_CameraWay() >= l_fCam;
        if (l_iMs < 250) CHECK(l_oA.f_Way() == 0.0f && l_oA.f_Up() == 0.0f, "still on the ground");
        l_fWay = l_oA.f_Way(); l_fCam = l_oA.f_CameraWay(); l_fUp = std::fmax(l_fUp, l_oA.f_Up());
    }
    CHECK(l_iMs == 750, "there after 0.75 s: " + std::to_string(l_iMs));
    CHECK(l_bForward && l_fWay == 1.0f && l_fCam == 1.0f && l_fUp > 0.98f && l_oA.f_Up() == 0.0f, "one jump, up and down, the camera with him");

    l_oA.f_Update(5000);
    CHECK(l_oA.f_There(), "he stays for as long as the play takes");
    l_oA.f_Start(1);
    CHECK(l_oA.f_There(), "the same monster: he is there already");
    l_oA.f_Start(2);   // it fell, the move goes on at another one
    CHECK(l_oA.f_From() == 1 && l_oA.f_To() == 2 && !l_oA.f_There(), "from one monster to the other");
    l_oA.f_Update(750);
    CHECK(l_oA.f_There() && l_oA.f_Foe() == 2, "there");

    l_oA.f_Leave();
    l_oA.f_Update(100);
    l_oA.f_Leave();   // (asked every frame: counted once)
    CHECK(l_oA.f_There(), "a moment first");
    l_oA.f_Update(30);
    CHECK(l_oA.f_Phase() == eApproachPhase::Back && l_oA.f_To() == cHeroApproach::g_iHome && l_oA.f_Foe() == 2, "then back");
    l_oA.f_Start(0);
    CHECK(l_oA.f_Phase() == eApproachPhase::Back, "nothing new in the air");
    l_oA.f_Update(200);
    CHECK(l_oA.f_Way() > 0.3f && l_oA.f_Way() < 0.7f && l_oA.f_Up() > 0.8f, "in the air");
    l_oA.f_Update(150);
    CHECK(!l_oA.f_On(), "home");
    l_oA.f_Start(0);
    l_oA.f_Update(10000);
    CHECK(l_oA.f_There(), "one long frame: there, not past it");
    l_oA.f_Reset();
    CHECK(!l_oA.f_On() && l_oA.f_Foe() == cHeroApproach::g_iHome, "a new fight: at home");

    // where he lands: in front of its body, farther from a big one, never on the far side
    const glm::vec3 l_v3Home(-1.9f, 0.0f, 2.2f), l_v3Foe(0.5f, 0.0f, -1.5f), l_v3Front(0.0f, 0.0f, 1.0f);
    const glm::vec3 l_v3Small = l_oA.f_Spot(l_v3Home, l_v3Foe, 1.6f, l_v3Front), l_v3Big = l_oA.f_Spot(l_v3Home, l_v3Foe, 4.0f, l_v3Front);
    CHECK(std::fabs(glm::length(l_v3Small - l_v3Foe) - (0.75f + 0.48f)) < 0.01f, "a sword's length away");
    CHECK(glm::length(l_v3Big - l_v3Foe) > glm::length(l_v3Small - l_v3Foe) + 0.6f, "farther from a big one");
    CHECK(l_v3Small.z > l_v3Foe.z && l_v3Small.x < l_v3Foe.x && l_v3Small.y == 0.0f, "on his side of it, on the ground");
    CHECK(glm::length(l_oA.f_Spot(l_v3Foe, l_v3Foe, 1.0f, l_v3Front) - l_v3Foe) > 0.9f, "no way between them: in front of it");

    const sApproachRules l_oR = f_ApproachRulesFromJson(nlohmann::json{{"crouchMs", 100}, {"jumpMs", 200}, {"landMs", 50}, {"gap", 1.0}});
    CHECK(l_oR.m_iCrouchMs == 100 && l_oR.m_iJumpMs == 200 && l_oR.m_iLandMs == 50 && l_oR.m_fGap == 1.0f && l_oR.m_iBackMs == 350, "the rules from the data, the rest as they are");
    CHECK(f_ApproachRulesFromJson(nullptr).m_iJumpMs == 350, "no data: the defaults");

    std::printf(g_iFail ? "%d check(s) failed\n" : "hero_approach_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
