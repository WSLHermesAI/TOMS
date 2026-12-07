// gameplay_debug_test.cpp -- gameplay_debug.h: System > Debug: gameplay's settings as an object of its own
// (docs/gameplay/29 §2): stage3d.json's defaults, the player's saved changes, only the changes kept, the view's event.
// No game, no window, nothing written to disk. Exits 0 on success.
#include "gameplay_debug.h"

#include <cmath>
#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    // a stage3d.json with two camera places and a fog   // name-ok: the file's own words below
    const nlohmann::json l_jS3 = {
        {"firstPerson", {{"default", true}, {"camera", 1}, {"showHero", true}, {"seeThrough", true},           // name-ok
                         {"heroHeight", 1.0}, {"heroAhead", 0.25}, {"seeThroughSize", 2.0},                    // name-ok
                         {"cameras", {{{"eyeHeight", 1.15}, {"back", 0.35}, {"pitch", 10}, {"fov", 62}},        // name-ok
                                      {{"eyeHeight", 2.65}, {"back", 1.35}, {"pitch", 47}, {"fov", 62}}}}}},    // name-ok
        {"fog", {{"on", true}, {"clearRadius", 4}, {"fadeRadius", 6}, {"seenBright", 0.45}}}};                  // name-ok
    toms::sGameSettings l_oSettings;
    toms::cMiniMap l_oMap;
    l_oMap.f_LoadLook({{"on", true}, {"radius", 5}});   // name-ok
    toms::cGameplayDebug l_oDbg;
    int l_iViewEvents = 0;
    bool l_bView = false;
    l_oDbg.f_SetOnView([&](bool l_bFp) { l_bView = l_bFp; l_iViewEvents++; });
    l_oDbg.f_Bind(&l_oSettings, &l_oMap);
    l_oDbg.f_LoadDefaults(l_jS3);
    CHECK(l_oDbg.f_CameraCount() == 2 && l_oDbg.f_CameraPlace() == 1, "the default camera place");
    CHECK(l_oDbg.f_Camera().m_fEye == 2.65f && l_oDbg.f_Camera().m_fPitch == 47.0f, "its values from the file");
    CHECK(l_oDbg.f_Fog().m_fClear == 4.0f && l_oDbg.f_Fog().m_fFade == 6.0f, "the fog from the file");

    // nothing saved: the defaults, the default view told to the game
    l_oDbg.f_LoadSaved();
    CHECK(l_bView && l_iViewEvents >= 1 && l_oDbg.f_FirstPerson(), "the default view (first person) told to the game");
    CHECK(l_oDbg.f_ChangedJson().empty(), "nothing changed: nothing to keep");
    CHECK(!l_oDbg.f_Unsaved(), "saved state");

    // the player moves the camera back: only that is kept
    l_oDbg.f_Camera().m_fBack = 2.0f;
    nlohmann::json l_jC = l_oDbg.f_ChangedJson();
    CHECK(l_oDbg.f_Unsaved(), "a change is not saved yet");
    CHECK(l_jC.size() == 1 && l_jC["camera"].size() == 1 && l_jC["camera"]["back"] == 2.0f, "only back kept: " + l_jC.dump());   // name-ok

    // the near place, untouched: only the place is kept (its values are the near place's own)
    l_oDbg.f_LoadCamera(0);
    l_jC = l_oDbg.f_ChangedJson();
    CHECK(l_jC.size() == 1 && l_jC["camera"].size() == 1 && l_jC["camera"]["camera"] == 0, "only the place kept: " + l_jC.dump());   // name-ok

    // a saved file with an old full camera and the view from above, put back
    l_oSettings.m_jGameplayDebug = {{"viewMode", "above"}, {"camera", {{"camera", 1}, {"eyeHeight", 1.17}, {"pitch", 22}}}, {"fog", {{"on", false}}}};   // name-ok
    l_oDbg.f_LoadSaved();
    CHECK(!l_bView && !l_oDbg.f_FirstPerson(), "the saved view (from above) told to the game");
    CHECK(std::abs(l_oDbg.f_Camera().m_fEye - 1.17f) < 1e-4f && l_oDbg.f_Camera().m_fPitch == 22.0f && l_oDbg.f_Camera().m_fBack == 1.35f,
          "saved values over the defaults; back from the file");
    CHECK(!l_oDbg.f_Fog().m_bOn, "the saved fog off");

    // the game switches the view itself: no event back
    const int l_iBefore = l_iViewEvents;
    l_oDbg.f_NoteView(true);
    CHECK(l_oDbg.f_FirstPerson() && l_iViewEvents == l_iBefore, "f_NoteView: no event");

    // Set all to default
    l_oSettings.m_fUiFontScale = 3.0f;
    l_oDbg.f_Reset();
    CHECK(l_oDbg.f_ChangedJson().empty() && l_oSettings.m_fUiFontScale == toms::sGameSettings{}.m_fUiFontScale, "back to the defaults");

    std::printf(g_iFail ? "gameplay_debug_test: %d failed\n" : "gameplay_debug_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
