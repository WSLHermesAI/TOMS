// walk_camera_test.cpp -- walk_camera.h: the walking camera's levels as an object of its own (docs/gameplay/45). No game,
// no renderer. Exits 0 on success.
#include "walk_camera.h"

#include <json.hpp>

#include <cmath>
#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

using toms::eCameraLevel;

static void f_Run(toms::cWalkCamera& l_oC, const toms::sWalkCameraFrame& l_oF, float l_fSeconds) {
    for (float l_fT = 0.0f; l_fT < l_fSeconds; l_fT += 0.02f) l_oC.f_Update(l_oF, 0.02f);
}

int main() {
    toms::cWalkCamera l_oC;
    l_oC.f_LoadLook({{"close", 0.5}, {"far", 2.0}, {"holdMs", 400}, {"farSteps", 3}, {"openShare", 0.8}, {"introHoldMs", 1000}, {"button", {10, 20, 60, 30}}});   // name-ok: the file's own words
    CHECK(l_oC.f_Look().m_fClose == 0.5f && l_oC.f_Look().m_fFar == 2.0f && l_oC.f_Look().m_v4Button.z == 60.0f, "the look read");

    // automatic: normal; close beside someone, but only after it was so for a while; back again
    toms::sWalkCameraFrame l_oF;
    l_oF.m_strFloor = "A"; l_oF.m_v2Hero = {2, 2}; l_oF.m_v2Size = {20, 12};
    f_Run(l_oC, l_oF, 0.5f);
    CHECK(l_oC.f_LevelNow() == eCameraLevel::Normal && l_oC.f_Scale() == 1.0f && l_oC.f_FloorShare() == 0.0f, "a floor known: normal at once");
    l_oF.m_bNear = true;
    f_Run(l_oC, l_oF, 0.2f);
    CHECK(l_oC.f_LevelNow() == eCameraLevel::Normal, "passing someone: no change yet");
    f_Run(l_oC, l_oF, 5.0f);
    CHECK(l_oC.f_LevelNow() == eCameraLevel::Close && std::fabs(l_oC.f_Scale() - 0.5f) < 0.01f, "beside someone: close");
    l_oF.m_bNear = false;
    l_oF.m_fOpen = 0.9f;
    f_Run(l_oC, l_oF, 5.0f);
    CHECK(l_oC.f_LevelNow() == eCameraLevel::Far && std::fabs(l_oC.f_Scale() - 2.0f) < 0.01f, "an open place: far");
    l_oF.m_fOpen = 0.2f;
    f_Run(l_oC, l_oF, 5.0f);
    CHECK(l_oC.f_LevelNow() == eCameraLevel::Normal, "a narrow way: normal");
    for (int l_iK = 0; l_iK < 8; l_iK++) { l_oF.m_v2Hero.x++; f_Run(l_oC, l_oF, 0.2f); }
    CHECK(l_oC.f_LevelNow() == eCameraLevel::Far, "a long walk: far");
    f_Run(l_oC, l_oF, 3.0f);
    CHECK(l_oC.f_LevelNow() == eCameraLevel::Normal, "standing again: normal");

    // the player's own: the button goes round, the wheel nearer and further, each heard
    int l_iHeard = 0;
    eCameraLevel l_eHeard = eCameraLevel::Auto;
    l_oC.f_SetOnChosen([&](eCameraLevel l_eL) { l_iHeard++; l_eHeard = l_eL; });
    CHECK(!l_oC.f_Press(5.0f, 5.0f) && l_iHeard == 0, "a press elsewhere is not the button's");
    CHECK(l_oC.f_Press(15.0f, 25.0f) && l_eHeard == eCameraLevel::Close && l_iHeard == 1, "the button: close");
    l_oC.f_Cycle(); l_oC.f_Cycle(); l_oC.f_Cycle();
    CHECK(l_eHeard == eCameraLevel::Floor, "... normal, far, the whole floor");
    l_oC.f_Cycle();
    CHECK(l_eHeard == eCameraLevel::Auto && l_iHeard == 5, "... and automatic again");
    l_oC.f_Wheel(1.0f); l_oC.f_Wheel(1.0f);
    CHECK(l_oC.f_Level() == eCameraLevel::Close && l_iHeard == 6, "the wheel nearer: close, and no further call at the end");
    for (int l_iK = 0; l_iK < 5; l_iK++) l_oC.f_Wheel(-1.0f);
    CHECK(l_oC.f_Level() == eCameraLevel::Floor && l_iHeard == 9, "the wheel further: the whole floor");

    // the whole floor: every corner of it on the screen, whatever way the view looks and whatever the screen
    f_Run(l_oC, l_oF, 5.0f);
    CHECK(l_oC.f_FloorShare() == 1.0f && l_oC.f_Glimpse() == 0.0f, "up there; the fog stays");
    CHECK(l_oC.f_Peek() == l_oC.f_Look().m_fUnseen, "... but the ways not walked yet show dimly");
    for (float l_fAspect : {16.0f / 9.0f, 4.0f / 3.0f, 9.0f / 16.0f})
        for (float l_fYaw : {0.0f, 45.0f, 90.0f, 200.0f}) {
            l_oF.m_fAspect = l_fAspect; l_oF.m_fYaw = l_fYaw;
            toms::sWalk3DCamera l_oCam;
            l_oCam.m_v3Eye = {5.0f, 8.0f, 9.0f}; l_oCam.m_v3Look = {5.0f, 0.0f, 3.0f}; l_oCam.m_fFovYDeg = 40.0f;
            l_oC.f_Overview(l_oCam, l_oF);
            const glm::vec3 l_v3F = glm::normalize(l_oCam.m_v3Look - l_oCam.m_v3Eye), l_v3R = glm::normalize(glm::cross(l_v3F, glm::vec3(0, 1, 0))), l_v3U = glm::cross(l_v3R, l_v3F);
            const float l_fTan = std::tan(glm::radians(20.0f));
            for (int l_iK = 0; l_iK < 4; l_iK++) {
                const glm::vec3 l_v3P = glm::vec3(l_iK & 1 ? 20.0f : 0.0f, 0.0f, l_iK & 2 ? 12.0f : 0.0f) - l_oCam.m_v3Eye;
                const float l_fZ = glm::dot(l_v3P, l_v3F);
                CHECK(l_fZ > 0.0f && std::fabs(glm::dot(l_v3P, l_v3R)) <= l_fZ * l_fTan * l_fAspect && std::fabs(glm::dot(l_v3P, l_v3U)) <= l_fZ * l_fTan,
                      "a corner off the screen: aspect " + std::to_string(l_fAspect) + ", yaw " + std::to_string(l_fYaw));
            }
        }

    // a floor never seen: whole at once, its fog lifted; then down to him by itself, and a step ends it at once
    l_oC.f_SetLevel(eCameraLevel::Normal);
    l_oF.m_strFloor = "B"; l_oF.m_bNewFloor = true;
    f_Run(l_oC, l_oF, 0.5f);
    CHECK(l_oC.f_FloorShare() == 1.0f && l_oC.f_Glimpse() == 1.0f, "a new floor: shown whole");
    f_Run(l_oC, l_oF, 4.0f);
    CHECK(l_oC.f_FloorShare() == 0.0f && l_oC.f_Glimpse() == 0.0f, "... then the camera is with him");
    l_oF.m_strFloor = "C";
    f_Run(l_oC, l_oF, 0.1f);
    l_oF.m_v2Hero.x++;
    f_Run(l_oC, l_oF, 0.2f);
    CHECK(l_oC.f_FloorShare() < 1.0f, "a step: down at once");
    l_oC.f_SetIntroOn(false);
    l_oF.m_strFloor = "D";
    f_Run(l_oC, l_oF, 0.1f);
    CHECK(l_oC.f_FloorShare() == 0.0f, "no introduction where it is off");

    // the floor's boss not beaten: no whole floor, not by the button, not by the wheel, not by a level kept from before
    int l_iLocked = 0;
    l_oC.f_SetOnLocked([&] { l_iLocked++; });
    l_oC.f_SetIntroOn(true);
    l_oF.m_strFloor = "E"; l_oF.m_bFloorAllowed = false;
    l_oC.f_SetLevel(eCameraLevel::Floor);
    f_Run(l_oC, l_oF, 3.0f);
    CHECK(l_oC.f_LevelNow() == eCameraLevel::Far && l_oC.f_FloorShare() == 0.0f, "a boss here: the whole floor kept for later, far now");
    l_oC.f_SetLevel(eCameraLevel::Far);
    f_Run(l_oC, l_oF, 0.1f);
    l_oC.f_Wheel(-1.0f);
    CHECK(l_oC.f_Level() == eCameraLevel::Far && l_iLocked == 1, "the wheel stops at far, and says why");
    l_oC.f_Cycle();
    CHECK(l_oC.f_Level() == eCameraLevel::Auto && l_iLocked == 2, "the button passes it over");
    l_oF.m_bFloorAllowed = true;
    l_oC.f_SetLevel(eCameraLevel::Floor);
    f_Run(l_oC, l_oF, 3.0f);
    CHECK(l_oC.f_LevelNow() == eCameraLevel::Floor && l_oC.f_FloorShare() == 1.0f, "the boss beaten: the whole floor");

    std::printf(g_iFail ? "walk_camera_test: %d failed\n" : "walk_camera_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
