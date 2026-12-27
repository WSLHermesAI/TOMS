// foe_closeup_test.cpp -- foe_closeup.h: how big the monster is on the picture, where it stands, the way in, the turn, the way
// back. Plain data, no game. Exits 0 on success.
#include "foe_closeup.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

using namespace toms;

// A point on the picture, -1..1
static glm::vec2 f_Seen(const sShotView& l_oV, const glm::vec3& l_v3P, const glm::vec2& l_v2Tan) {
    const glm::vec3 l_v3Ahead = glm::normalize(l_oV.m_v3Look - l_oV.m_v3Eye), l_v3Right = glm::normalize(glm::cross(l_v3Ahead, glm::vec3(0, 1, 0)));
    const glm::vec3 l_v3D = l_v3P - l_oV.m_v3Eye;
    const float l_fDeep = glm::dot(l_v3D, l_v3Ahead);
    return {glm::dot(l_v3D, l_v3Right) / (l_fDeep * l_v2Tan.x), glm::dot(l_v3D, glm::cross(l_v3Right, l_v3Ahead)) / (l_fDeep * l_v2Tan.y)};
}

int main() {
    const glm::vec3 l_v3Eye(0.0f, 2.4f, 8.0f);
    const glm::vec2 l_v2Wide(0.55f, 0.41f), l_v2Tall(0.41f, 0.73f);
    const sShotSubject l_oSmall{glm::vec3(-1.0f, 0.0f, -2.0f), 1.0f}, l_oBig{glm::vec3(1.5f, 0.0f, -2.0f), 3.0f};
    cFoeCloseup l_oC;
    l_oC.f_SetRules(sCloseupRules{});
    l_oC.f_Reset();
    l_oC.f_Want(-1, {});
    l_oC.f_Update(1000);
    CHECK(l_oC.f_Weight(false) == 0.0f && l_oC.f_Foe() == -1, "none wanted: the stage's own view");

    l_oC.f_Want(0, {});
    l_oC.f_Update(300);
    CHECK(l_oC.f_Weight(false) > 0.3f && l_oC.f_Weight(false) < 0.7f, "half way in");
    l_oC.f_Update(2000);
    CHECK(l_oC.f_Weight(false) == 1.0f, "there");
    CHECK(l_oC.f_Weight(true) < 0.5f, "reduce effects: only part of the way");
    for (const sShotSubject& l_oF : {l_oSmall, l_oBig}) for (const glm::vec2& l_v2Tan : {l_v2Wide, l_v2Tall}) {
        const sShotView l_oV = l_oC.f_View({l_oF}, l_v3Eye, l_v2Tan);
        const glm::vec2 l_v2Feet = f_Seen(l_oV, l_oF.m_v3Feet, l_v2Tan), l_v2Head = f_Seen(l_oV, l_oF.m_v3Feet + glm::vec3(0, l_oF.m_fHeight, 0), l_v2Tan);
        const float l_fTall = (l_v2Head.y - l_v2Feet.y) * 0.5f;
        CHECK(l_fTall > 0.1f && l_fTall < 0.45f, "it is well seen, but does not fill the picture");
        CHECK(l_v2Head.y < 1.0f && l_v2Feet.y > -1.0f, "all of it is seen");
        CHECK(glm::length(l_oV.m_v3Eye - l_oF.m_v3Feet) < glm::length(l_v3Eye - l_oF.m_v3Feet), "nearer than the stage's own view");
        CHECK(glm::length(l_oV.m_v3Eye - l_oF.m_v3Feet) > glm::length(l_v3Eye - l_oF.m_v3Feet) * 0.55f, "and never right in front of it");
    }
    // beside the menu: at the left of the middle, a little up
    l_oC.f_Reset();
    l_oC.f_Want(0, {-0.4f, 0.2f});
    l_oC.f_Update(2000);
    const std::vector<sShotSubject> l_vBoth{l_oSmall, l_oBig};
    const glm::vec2 l_v2At = f_Seen(l_oC.f_View(l_vBoth, l_v3Eye, l_v2Wide), l_oSmall.m_v3Feet + glm::vec3(0, 0.5f, 0), l_v2Wide);
    CHECK(std::fabs(l_v2At.x + 0.4f) < 0.03f && std::fabs(l_v2At.y - 0.2f) < 0.06f, "it stands where the menu leaves room");
    CHECK(l_oC.f_View(l_vBoth, l_v3Eye, l_v2Tall).m_v3Eye.y > 0.7f, "and the eye stays well over the ground, on a tall screen too");

    // the other one is marked: the camera turns, without a jump
    const glm::vec3 l_v3From = l_oC.f_View(l_vBoth, l_v3Eye, l_v2Wide).m_v3Look;
    l_oC.f_Want(1, {-0.4f, 0.2f});
    CHECK(l_oC.f_Foe() == 1, "from one to the other");
    CHECK(glm::length(l_oC.f_View(l_vBoth, l_v3Eye, l_v2Wide).m_v3Look - l_v3From) < 1e-3f, "it starts where it was");
    // back and forth in the middle of the way: no frame moves it far, none changes its pace at once
    glm::vec3 l_v3Last = l_v3From, l_v3Pace(0.0f);
    float l_fFar = 0.0f, l_fJerk = 0.0f;
    for (int l_i = 0; l_i < 240; l_i++) {
        if (l_i % 15 == 0 && l_i < 120) l_oC.f_Want((l_i / 15) % 2 == 0 ? 1 : 0, {-0.4f, 0.2f});
        l_oC.f_Update(16);
        const glm::vec3 l_v3Now = l_oC.f_View(l_vBoth, l_v3Eye, l_v2Wide).m_v3Look, l_v3Step = l_v3Now - l_v3Last;
        l_fFar = std::max(l_fFar, glm::length(l_v3Step));
        l_fJerk = std::max(l_fJerk, glm::length(l_v3Step - l_v3Pace));
        l_v3Last = l_v3Now;
        l_v3Pace = l_v3Step;
    }
    CHECK(l_fFar < 0.12f && l_fJerk < 0.05f, "it glides, also when it is sent back half way");
    l_oC.f_Want(1, {-0.4f, 0.2f});
    l_oC.f_Update(2000);
    CHECK(l_oC.f_View(l_vBoth, l_v3Eye, l_v2Wide).m_v3Look.x > l_v3From.x + 1.0f, "it looks at the other one");

    l_oC.f_Want(-1, {});
    CHECK(l_oC.f_Weight(false) == 1.0f && l_oC.f_Foe() == 1, "the way back starts from there");
    l_oC.f_Update(2000);
    CHECK(l_oC.f_Weight(false) == 0.0f, "back in the stage's own view");
    std::printf(g_iFail ? "foe_closeup_test: %d failures\n" : "foe_closeup_test: OK\n", g_iFail);
    return g_iFail ? 1 : 0;
}
