// battle_shots_test.cpp -- battle_shots.h: the way in and back, behind the hero, a group held whole, turning to another
// monster. Plain numbers, no game. Exits 0 on success.
#include "battle_shots.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

using namespace toms;

// Where a point is in the picture: -1..1 across and up (z: how far ahead)
static glm::vec3 f_Seen(const sShotView& l_oV, const glm::vec3& l_v3P, const glm::vec2& l_v2Tan) {
    const glm::vec3 l_v3A = glm::normalize(l_oV.m_v3Look - l_oV.m_v3Eye), l_v3R = glm::normalize(glm::cross(l_v3A, glm::vec3(0, 1, 0))), l_v3D = l_v3P - l_oV.m_v3Eye;
    const float l_fDeep = glm::dot(l_v3D, l_v3A);
    return {glm::dot(l_v3D, l_v3R) / (l_fDeep * l_v2Tan.x), glm::dot(l_v3D, glm::cross(l_v3R, l_v3A)) / (l_fDeep * l_v2Tan.y), l_fDeep};
}

int main() {
    const sShotSubject l_oHero{{-1.9f, 0.0f, 2.2f}, 1.8f};
    const glm::vec2 l_v2Wide(0.65f, 0.364f), l_v2Tall(0.364f, 0.65f);

    cBattleShots l_oS;
    CHECK(l_oS.f_Weight(false) == 0.0f && !l_oS.f_On(), "a fight starts with the stage's own view");
    l_oS.f_Start({1});
    int l_iFrames = 0;
    while (!l_oS.f_Still() && l_iFrames < 100) { l_oS.f_Update(16, 0.0f); l_iFrames++; }
    CHECK(l_iFrames * 16 >= 350 && l_iFrames * 16 <= 420, "still after its way in, one frame later: " + std::to_string(l_iFrames * 16));
    CHECK(l_oS.f_Weight(false) == 1.0f && l_oS.f_Weight(true) < 0.5f, "there; with less motion only part of the way");

    for (const glm::vec2& l_v2Tan : {l_v2Wide, l_v2Tall}) {
        // one monster in the middle, the hero at one side of it, in front of the camera
        const std::vector<sShotSubject> l_vOne = {{{0.5f, 0.0f, -1.5f}, 1.6f}};
        const sShotView l_oV = l_oS.f_View(l_oHero, l_vOne, {}, l_v2Tan);
        const glm::vec3 l_v3Foe = f_Seen(l_oV, {0.5f, 0.8f, -1.5f}, l_v2Tan), l_v3Hero = f_Seen(l_oV, {-1.9f, 0.9f, 2.2f}, l_v2Tan);
        CHECK(std::fabs(l_v3Foe.x) < 0.01f && std::fabs(l_v3Foe.y) < 0.01f, "the monster in the middle");
        CHECK(l_v3Hero.z > 1.0f && l_v3Hero.z < l_v3Foe.z && l_v3Hero.x < -0.2f, "the hero nearer, at the left: " + std::to_string(l_v3Hero.x));
        // four monsters: every one inside the picture
        std::vector<sShotSubject> l_vMany;
        for (int l_iK = 0; l_iK < 4; l_iK++) l_vMany.push_back({{-0.8f + 1.4f * (float)l_iK, 0.0f, -1.5f}, 1.6f});
        const sShotView l_oM = l_oS.f_View(l_oHero, l_vMany, {}, l_v2Tan);
        for (const sShotSubject& l_oT : l_vMany) {
            const glm::vec3 l_v3P = f_Seen(l_oM, l_oT.m_v3Feet + glm::vec3(0.0f, 0.8f, 0.0f), l_v2Tan);
            CHECK(std::fabs(l_v3P.x) < 0.9f && l_v3P.z > 0.0f, "a group is held whole: " + std::to_string(l_v3P.x));
        }
        CHECK(glm::length(l_oM.m_v3Eye - l_oM.m_v3Look) >= glm::length(l_oV.m_v3Eye - l_oV.m_v3Look) - 0.6f, "from no nearer than one");
        // a big boss: its head and feet too
        const std::vector<sShotSubject> l_vBoss = {{{0.5f, 0.0f, -1.5f}, 4.5f}};
        const sShotView l_oB = l_oS.f_View(l_oHero, l_vBoss, {}, l_v2Tan);
        CHECK(std::fabs(f_Seen(l_oB, {0.5f, 4.5f, -1.5f}, l_v2Tan).y) <= 1.0f && std::fabs(f_Seen(l_oB, {0.5f, 0.0f, -1.5f}, l_v2Tan).y) <= 1.0f, "a big boss from head to feet");
    }

    // the pull: slowly nearer
    const std::vector<sShotSubject> l_vA = {{{0.5f, 0.0f, -1.5f}, 1.6f}}, l_vB = {{{2.3f, 0.0f, -1.5f}, 1.6f}};
    const float l_fFar = glm::length(l_oS.f_View(l_oHero, l_vA, {}, l_v2Wide).m_v3Eye - glm::vec3(0.5f, 0.8f, -1.5f));
    l_oS.f_Update(16, 1.0f);
    const float l_fSoon = glm::length(l_oS.f_View(l_oHero, l_vA, {}, l_v2Wide).m_v3Eye - glm::vec3(0.5f, 0.8f, -1.5f));
    for (int l_iK = 0; l_iK < 200; l_iK++) l_oS.f_Update(16, 1.0f);
    const float l_fNear = glm::length(l_oS.f_View(l_oHero, l_vA, {}, l_v2Wide).m_v3Eye - glm::vec3(0.5f, 0.8f, -1.5f));
    CHECK(l_fSoon < l_fFar && l_fFar - l_fSoon < 0.1f && std::fabs(l_fFar - l_fNear - 0.5f) < 0.02f, "a full pull: half a metre nearer, slowly");

    // turning to another monster: from the first, no jump
    const glm::vec3 l_v3Was = l_oS.f_View(l_oHero, l_vA, {}, l_v2Wide).m_v3Look;
    l_oS.f_Turn({2});
    CHECK(l_oS.f_TargetsBefore() == std::vector<int>{1} && l_oS.f_Targets() == std::vector<int>{2}, "from one to the other");
    CHECK(glm::length(l_oS.f_View(l_oHero, l_vB, l_vA, l_v2Wide).m_v3Look - l_v3Was) < 0.01f, "it starts where it looked");
    for (int l_iK = 0; l_iK < 30; l_iK++) l_oS.f_Update(16, 0.0f);
    CHECK(std::fabs(l_oS.f_View(l_oHero, l_vB, l_vA, l_v2Wide).m_v3Look.x - 2.3f) < 0.01f, "and ends on the other");

    // back to the stage's view, and a new shot on the way back starts from there
    l_oS.f_Release();
    l_oS.f_Update(400, 0.0f);
    CHECK(l_oS.f_Weight(false) == 1.0f, "released: held a moment, the last hit is seen");
    l_oS.f_Release();
    l_oS.f_Update(60, 0.0f);
    CHECK(!l_oS.f_On(), "asked again: the hold does not start again");
    l_oS.f_Start({1});
    l_oS.f_Update(600, 0.0f);
    CHECK(l_oS.f_On(), "a new shot forgets the hold");
    l_oS.f_Release(true);
    l_oS.f_Update(100, 0.0f);
    const float l_fHalf = l_oS.f_Weight(false);
    CHECK(!l_oS.f_Still() && l_fHalf > 0.0f && l_fHalf < 1.0f, "on its way back");
    l_oS.f_Start({0});
    CHECK(l_oS.f_Weight(false) == l_fHalf, "a new shot goes on from there");
    l_oS.f_Release(true);
    l_oS.f_Update(1000, 0.0f);
    CHECK(l_oS.f_Weight(false) == 0.0f, "back");

    // beside him: from his spot to the monster, both in the picture, him at the left, near the ground
    sShotRules l_oNear;
    l_oNear.m_iInMs = 200; l_oNear.m_fDistance = 3.4f; l_oNear.m_fHeight = 0.7f; l_oNear.m_fDeg = 60.0f;
    l_oS.f_SetRules(sShotRules{}, l_oNear);
    l_oS.f_Start({0}, eShotKind::Beside);
    l_oS.f_Update(200, 0.0f);
    CHECK(l_oS.f_Kind() == eShotKind::Beside && l_oS.f_Weight(false) == 1.0f, "its own times");
    for (const glm::vec2& l_v2Tan : {l_v2Wide, l_v2Tall})
        for (const float l_fTall : {0.8f, 1.6f, 4.0f}) {
            const sShotSubject l_oThere{{0.0f, 0.0f, -0.4f}, 1.8f}, l_oFoe{{0.5f, 0.0f, -1.5f}, l_fTall};
            const sShotView l_oA = l_oS.f_ViewBeside(l_oHero, l_oThere, l_oFoe, 0.0f, l_v2Tan), l_oB = l_oS.f_ViewBeside(l_oHero, l_oThere, l_oFoe, 1.0f, l_v2Tan);
            CHECK(std::fabs(f_Seen(l_oA, l_oHero.m_v3Feet + glm::vec3(0.0f, 0.99f, 0.0f), l_v2Tan).x) < 0.01f, "first on him");
            const glm::vec3 l_v3H = f_Seen(l_oB, l_oThere.m_v3Feet + glm::vec3(0.0f, 1.8f, 0.0f), l_v2Tan), l_v3F = f_Seen(l_oB, l_oFoe.m_v3Feet + glm::vec3(0.0f, l_fTall, 0.0f), l_v2Tan);
            CHECK(l_v3H.x < l_v3F.x && std::fabs(l_v3H.x) < 1.0f && std::fabs(l_v3F.x) < 1.0f && std::fabs(l_v3H.y) < 1.0f && std::fabs(l_v3F.y) < 1.0f, "then both, him at the left");
            CHECK(l_oB.m_v3Eye.y < 1.8f, "low");
        }

    if (g_iFail == 0) std::printf("battle_shots_test: all passed\n");
    return g_iFail == 0 ? 0 : 1;
}
