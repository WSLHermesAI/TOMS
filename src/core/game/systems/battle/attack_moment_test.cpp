// attack_moment_test.cpp -- attack_moment.h: a monster attack's beat as an object of its own (docs/gameplay/27 §2). Made-up
// rules, no game: the beat's phases on its clock, the guard (block, parry), a dodge swipe, its events. Exits 0 on success.
#include "attack_moment.h"

#include <cstdio>
#include <string>
#include <vector>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    toms::cAttackMoment l_oM;
    std::vector<toms::sMomentEvent> l_vE;
    l_oM.f_SetOnEvent([&](const toms::sMomentEvent& l_oE) { l_vE.push_back(l_oE); });
    CHECK(!l_oM.f_Wanted(true), "no rules: no beat");
    l_oM.f_LoadRules({{"zoomMs", 100}, {"answerMs", 400}, {"resultMs", 200}, {"backMs", 50}, {"dodgeResultMs", 80},   // name-ok: the file's own words
                      {"default", {{"answer", "guard"}, {"dodge", "left"}}}});                                         // name-ok
    CHECK(l_oM.f_Wanted(true) && !l_oM.f_Wanted(false), "plain attacks only");
    std::mt19937 l_oRng(1);

    // the default attack: a guard; the camera in for the whole beat
    toms::sMomentStart l_oS = l_oM.f_Start(0, nullptr, l_oRng, false);
    CHECK(l_oM.f_On() && !l_oM.f_Wanted(true), "on: no second beat");
    CHECK(l_oS.m_iCamMs == 100 + 400 + 200 + 50 && l_oS.m_fCamZoom > 1.0f && l_oS.m_iAnswerMs == 400, "the camera's time");
    l_oM.f_Step(100, false, false);
    CHECK(l_oM.f_State().m_iPhase == 1, "the camera in: the answer's clock");
    l_oM.f_Step(100, false, false);
    l_oM.f_Guard(150);   // 300 ms left: a block
    CHECK(l_oM.f_State().m_iOutcome == 1, "a block");
    l_oM.f_Step(300, false, false);
    bool l_bImpact = false;
    for (const auto& l_oE : l_vE) if (l_oE.m_eKind == toms::eMomentEvent::Impact) l_bImpact = l_oE.m_iOutcome == 1 && l_oE.m_iFoe == 0;
    CHECK(l_bImpact && l_oM.f_State().m_iPhase == 2, "on the beat: the hit lands, blocked");
    l_oM.f_Step(200, false, false);
    CHECK(!l_oM.f_On() && l_vE.back().m_eKind == toms::eMomentEvent::End && l_vE.back().m_iBackMs == 50, "the result shown: over, the camera back");

    // a boss's attack with its own animation (enemies.json "attacks" "clip")
    {
        const nlohmann::json l_jOwn = nlohmann::json::array({{{"answer", "guard"}, {"pose", "slam"}, {"clip", "attack_stomp"}}});   // name-ok
        l_oM.f_Start(0, &l_jOwn, l_oRng, false);
        CHECK(l_oM.f_State().m_strClip == "attack_stomp", "its own clip, for the hit");   // name-ok
        l_oM.f_Clear();
        l_vE.clear();
    }
    // a monster's own attack: a dodge to the right, swiped its way
    const nlohmann::json l_jAttacks = nlohmann::json::array({{{"answer", "dodge"}, {"dodge", "right"}, {"pose", "slam"}}});   // name-ok
    l_vE.clear();
    l_oM.f_Start(1, &l_jAttacks, l_oRng, false);
    CHECK(l_oM.f_State().m_strAnswer == "dodge" && l_oM.f_State().m_strPose == "slam", "its own attack");   // name-ok
    CHECK(l_oM.f_State().m_strClip.empty(), "no clip named: the shared attack clip");
    l_oM.f_Step(100, false, false);
    l_oM.f_Pointer(0, 500, 300);
    l_oM.f_Pointer(1, 600, 300);   // 100 px right: judged on its way
    CHECK(l_oM.f_State().m_iOutcome == 3 && l_oM.f_HeroStep().x > 0.0f, "dodged: the hero steps right");
    l_oM.f_Step(16, false, false);
    CHECK(l_oM.f_State().m_iPhase == 2 && l_oM.f_State().m_iResultMs == 80, "a dodge goes at once, its shorter result");
    const glm::vec4 l_v4Pose = l_oM.f_Pose(1);
    CHECK(l_v4Pose.z > 0.0f && l_v4Pose.w > 0.0f, "its pose");

    // the monster beaten during the beat: it ends at once
    l_oM.f_Start(2, nullptr, l_oRng, false);
    l_oM.f_Step(16, false, true);
    CHECK(!l_oM.f_On(), "the monster down: no beat");

    // a parry: the guard just before it lands
    l_vE.clear();
    l_oM.f_Start(0, nullptr, l_oRng, false);
    l_oM.f_Step(100, false, false);
    l_oM.f_Step(350, false, false);
    l_oM.f_Guard(150);   // 50 ms left
    CHECK(l_oM.f_State().m_iOutcome == 2, "a parry");
    bool l_bSound = false;
    for (const auto& l_oE : l_vE) l_bSound = l_bSound || (l_oE.m_eKind == toms::eMomentEvent::Sound && l_oE.m_pszName);
    CHECK(l_bSound, "its click heard (an event)");

    // its marks on the screen
    toms::sUiBattle l_oB;
    toms::sMomentUiFrame l_oF;
    l_oF.m_fnTr = [](const char* l_pszKey) { return std::string(l_pszKey); };
    l_oM.f_Start(0, nullptr, l_oRng, false);
    l_oM.f_Step(100, false, false);
    l_oM.f_BuildUi(l_oF, l_oB);
    CHECK(!l_oB.m_vTouch.empty(), "the instruction and its clock shown");

    std::printf(g_iFail ? "attack_moment_test: %d failed\n" : "attack_moment_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
