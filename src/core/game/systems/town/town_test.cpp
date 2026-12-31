// town_test.cpp -- the 3D town's rules with the shipped data/town.json (docs/gameplay/39_TOWN_3D.md): where he can walk, the way to
// every door, the two cameras and the button between them. No game, no window. Exits 0 on success.
#include "town_camera.h"
#include "town_labels.h"
#include "town_plan.h"
#include "town_work_book.h"
#include "work_names.h"

#include "vfs.h"

#include <glm/gtc/matrix_transform.hpp>
#include <json.hpp>

#include <cmath>
#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

namespace {

const glm::vec2 g_v2Still(0.0f);

// Every corner of every place in the window?
bool f_AllSeen(const toms::cTownPlan& l_oPlan, const toms::sWalk3DCamera& l_oC, float l_fAspect) {
    const glm::mat4 l_mat4Vp = glm::perspective(glm::radians(l_oC.m_fFovYDeg), l_fAspect, 0.1f, 500.0f) * glm::lookAt(l_oC.m_v3Eye, l_oC.m_v3Look, glm::vec3(0, 1, 0));
    for (const toms::sTownPlot& l_oP : l_oPlan.f_Plots())
        for (int l_iC = 0; l_iC < 8; l_iC++) {
            const glm::vec4 l_v4P = l_mat4Vp * glm::vec4(l_oP.m_v2At.x + l_oP.m_v2Block.x * (l_iC & 1 ? 0.5f : -0.5f), l_iC & 4 ? l_oP.m_fHeight : 0.0f,
                                                         l_oP.m_v2At.y + l_oP.m_v2Block.y * (l_iC & 2 ? 0.5f : -0.5f), 1.0f);
            if (l_v4P.w <= 0.0f || std::fabs(l_v4P.x) > l_v4P.w || std::fabs(l_v4P.y) > l_v4P.w) return false;
        }
    return true;
}

// The ground's data: its pictures from the file, the roads of now, a block for each building
void f_TestTerrain(const nlohmann::json& l_jFile) {
    for (const int l_iPeople : {0, 10}) {
        toms::cTownPlan l_oPlan;
        CHECK(l_oPlan.f_Load(l_jFile, l_iPeople), "the town loads");
        const nlohmann::json l_jT = l_oPlan.f_Terrain(l_jFile, l_iPeople);
        CHECK(l_jT.contains("grass") && l_jT.contains("meadow"), "the ground has its pictures and its grass");
        CHECK((long)l_jT["blocks"].size() == std::count_if(l_oPlan.f_Plots().begin(), l_oPlan.f_Plots().end(), [](const toms::sTownPlot& l_oP) { return l_oP.m_v2Block.x > 0.0f; }), "a building keeps the grass out");   // (a job's sign is no building)
        CHECK(!l_jT["ground"].empty(), "the town has its roads");
    }
}

// The trees (docs/gameplay/39 §9.10): one stands in the way with its trunk only, and is gone where a house comes
void f_TestTrees(const nlohmann::json& l_jFile) {
    toms::cTownPlan l_oSmall, l_oBig;
    CHECK(l_oSmall.f_Load(l_jFile, 0) && l_oBig.f_Load(l_jFile, 10), "the town loads");
    const nlohmann::json l_jSmall = l_oSmall.f_Terrain(l_jFile, 0)["trees"], l_jBig = l_oBig.f_Terrain(l_jFile, 10)["trees"];
    const nlohmann::json& l_jSolid = l_jFile["terrain"]["woods"]["solid"];
    CHECK(!l_jSmall.empty() && !l_jBig.empty(), "trees in the smallest and the biggest town");
    for (const nlohmann::json& l_jT : l_jFile["trees"]) {
        CHECK(l_jSolid.contains(l_jT["kind"].get<std::string>()), "every kind has a trunk: " + l_jT["kind"].get<std::string>());
        if (toms::cTownPlan::f_Stands(l_jT, 10)) CHECK(!l_oBig.f_Free({l_jT["at"][0].get<float>(), l_jT["at"][1].get<float>()}), "a trunk is not walked through");
    }
    for (const nlohmann::json& l_jT : l_jBig) CHECK(!l_jT.contains("until"), "...and are gone from the biggest town");
    for (const toms::sTownPlot& l_oP : l_oBig.f_Plots()) {   // no house in another
        for (const toms::sTownPlot& l_oO : l_oBig.f_Plots()) {
            const glm::vec2 l_v2Apart = glm::abs(l_oP.m_v2At - l_oO.m_v2At) - (l_oP.m_v2Block + l_oO.m_v2Block) * 0.5f;
            CHECK(&l_oP == &l_oO || l_v2Apart.x >= 0.0f || l_v2Apart.y >= 0.0f, l_oP.m_strId + " stands in " + l_oO.m_strId);
        }
        CHECK(l_oBig.f_Free(l_oP.m_v2Door), "the door of " + l_oP.m_strId + " is free");
    }
}

void f_TestPlan(const toms::cTownPlan& l_oPlan) {
    CHECK(l_oPlan.f_Free(l_oPlan.f_Start()), "he starts on open ground");
    int l_iDoors = 0;
    for (const toms::sTownPlot& l_oP : l_oPlan.f_Plots()) {
        CHECK(!l_oPlan.f_Free(l_oP.m_v2At), "a building is not walked through");
        if (l_oP.m_strAct.empty()) continue;
        l_iDoors++;
        const std::vector<glm::vec2> l_vWay = l_oPlan.f_Way(l_oPlan.f_Start(), l_oP.m_v2Door);
        CHECK(!l_vWay.empty(), "a way to " + l_oP.m_strAct);
        glm::vec2 l_v2At = l_oPlan.f_Start();
        for (const glm::vec2& l_v2To : l_vWay)   // walked as the game does, in small steps: it is not stopped
            for (int l_iI = 0; l_iI < 2000 && glm::length(l_v2To - l_v2At) > 0.02f; l_iI++) {
                const glm::vec2 l_v2D = l_v2To - l_v2At;
                l_v2At = l_oPlan.f_Walk(l_v2At, l_v2D / glm::length(l_v2D) * std::fmin(glm::length(l_v2D), 0.07f));
            }
        CHECK(glm::length(l_v2At - l_oP.m_v2Door) < 0.1f, "he arrives at " + l_oP.m_strAct);
        const int l_iNear = l_oPlan.f_DoorNear(l_v2At);
        CHECK(l_iNear >= 0 && l_oPlan.f_Plots()[(size_t)l_iNear].m_strAct == l_oP.m_strAct, "...and stands at its door");
    }
    CHECK(l_iDoors == 9, "five places to go in, and four jobs");
    const toms::sTownPlot& l_oC = l_oPlan.f_Plots()[0];
    const glm::vec2 l_v2By(l_oC.m_v2At.x, l_oC.m_v2At.y + l_oC.m_v2Block.y * 0.5f + 0.4f);
    CHECK(l_oPlan.f_Walk(l_v2By, glm::vec2(0.0f, -30.0f)).y > l_oC.m_v2At.y, "a long step does not pass through a building");
    CHECK(l_oPlan.f_Walk(l_v2By, glm::vec2(0.5f, -0.5f)).x > l_v2By.x + 0.4f, "aside along its wall he slides");
    CHECK(l_oPlan.f_Walk(l_oPlan.f_Start(), glm::vec2(0.0f, 500.0f)).y < l_oPlan.f_Size().y, "the town's edge stops him");
    float l_fAt = 0.0f;
    CHECK(l_oPlan.f_Hit(glm::vec3(l_oC.m_v2At.x, 30.0f, l_oC.m_v2At.y), glm::vec3(0, -1, 0), l_fAt) == 0 && std::fabs(l_fAt - (30.0f - l_oC.m_fHeight)) < 0.01f, "a ray down on the castle");
}

// Wherever he can walk he is on the picture: every view, turn, zoom and shape of the window (the owner, 2026-12-24)
void f_TestNeverOff(const toms::cTownPlan& l_oPlan, toms::cTownCamera& l_oCam) {
    const glm::vec2 l_v2A = l_oPlan.f_From() + toms::cTownPlan::m_fBody, l_v2B = l_oPlan.f_From() + l_oPlan.f_Size() - toms::cTownPlan::m_fBody;
    for (float l_fAspect : {16.0f / 9.0f, 4.0f / 3.0f, 1.0f, 9.0f / 16.0f, 9.0f / 20.0f})
        for (int l_iTurn = 0; l_iTurn < 8; l_iTurn++)
            for (int l_iZoom = 0; l_iZoom < 8; l_iZoom++)
                for (int l_iAt = 0; l_iAt < 9; l_iAt++) {
                    const glm::vec2 l_v2At(glm::mix(l_v2A.x, l_v2B.x, (float)(l_iAt % 3) * 0.5f), glm::mix(l_v2A.y, l_v2B.y, (float)(l_iAt / 3) * 0.5f));
                    l_oCam.f_Start(false, 0.0f);
                    l_oCam.f_Update(0.016f, l_oPlan, l_v2At, g_v2Still, l_fAspect);
                    l_oCam.f_Turn((float)l_iTurn * 0.7853982f, 0.0f);
                    l_oCam.f_Zoom((float)l_iZoom * 2.0f);
                    for (int l_iI = 0; l_iI < 40; l_iI++) {   // while it glides, too
                        l_oCam.f_Update(0.03f, l_oPlan, l_v2At, g_v2Still, l_fAspect);
                        const toms::sWalk3DCamera& l_oC = l_oCam.f_View();
                        const glm::mat4 l_mat4Vp = glm::perspective(glm::radians(l_oC.m_fFovYDeg), l_fAspect, 0.1f, 500.0f) * glm::lookAt(l_oC.m_v3Eye, l_oC.m_v3Look, glm::vec3(0, 1, 0));
                        for (float l_fHigh : {0.0f, 1.6f}) {
                            const glm::vec4 l_v4P = l_mat4Vp * glm::vec4(l_v2At.x, l_fHigh, l_v2At.y, 1.0f);
                            const bool l_bOn = l_v4P.w > 0.0f && std::fabs(l_v4P.x) < l_v4P.w * 0.95f && l_v4P.y < l_v4P.w * 0.95f && l_v4P.y > l_v4P.w * -0.85f;
                            if (l_bOn) continue;
                            CHECK(false, "off the picture: aspect " + std::to_string(l_fAspect) + ", turn " + std::to_string(l_iTurn) + ", zoom " + std::to_string(l_iZoom) + ", place " + std::to_string(l_iAt) + ": " + std::to_string(l_v4P.x / l_v4P.w) + ", " + std::to_string(l_v4P.y / l_v4P.w));
                            return;
                        }
                    }
                }
}

// + and -: nearer and farther in both views, to an end each way
void f_TestZoom(const toms::cTownPlan& l_oPlan, toms::cTownCamera& l_oCam) {
    const glm::vec2 l_v2Hero = l_oPlan.f_Start();
    for (bool l_bHero : {false, true}) {
        l_oCam.f_Start(l_bHero, 0.0f);
        auto l_fnFar = [&] {
            for (int l_iI = 0; l_iI < 60; l_iI++) l_oCam.f_Update(0.03f, l_oPlan, l_v2Hero, g_v2Still, 1.6f);
            return glm::length(l_oCam.f_View().m_v3Eye - l_oCam.f_View().m_v3Look);
        };
        const float l_fWas = l_fnFar();
        CHECK(l_oCam.f_CanZoom(false) == l_bHero, "the whole town is the farthest; behind the hero there is more");
        l_oCam.f_Zoom(2.0f);
        const float l_fNear = l_fnFar();
        CHECK(l_fNear < l_fWas * 0.85f, "+ goes nearer");
        l_oCam.f_Zoom(-2.0f);
        CHECK(std::fabs(l_fnFar() - l_fWas) < l_fWas * 0.02f, "- goes back");
        for (int l_iI = 0; l_iI < 20; l_iI++) l_oCam.f_Zoom(2.0f);
        CHECK(l_fnFar() > 2.0f && !l_oCam.f_CanZoom(true) && l_oCam.f_CanZoom(false), "+ has an end");
        for (int l_iI = 0; l_iI < 40; l_iI++) l_oCam.f_Zoom(-2.0f);
        l_fnFar();
        CHECK(!l_oCam.f_CanZoom(false) && l_oCam.f_CanZoom(true), "- has an end");
    }
}

void f_TestCamera(const toms::cTownPlan& l_oPlan, toms::cTownCamera& l_oCam) {
    const glm::vec2 l_v2Hero = l_oPlan.f_Start();
    for (float l_fAspect : {16.0f / 9.0f, 4.0f / 3.0f, 1.0f, 9.0f / 16.0f, 9.0f / 20.0f}) {
        l_oCam.f_Start(false, 0.0f);
        l_oCam.f_Update(0.016f, l_oPlan, l_v2Hero, g_v2Still, l_fAspect);
        CHECK(f_AllSeen(l_oPlan, l_oCam.f_View(), l_fAspect), "the whole town is in the window, aspect " + std::to_string(l_fAspect));
    }
    f_TestNeverOff(l_oPlan, l_oCam);
    l_oCam.f_Start(false, 0.0f);
    l_oCam.f_Update(0.016f, l_oPlan, l_v2Hero, g_v2Still, 9.0f / 20.0f);
    const toms::sWalk3DCamera l_oTown = l_oCam.f_View();
    CHECK(std::fabs(l_oTown.m_v3Eye.x - l_oTown.m_v3Look.x) < 0.01f && l_oTown.m_v3Eye.z > l_oTown.m_v3Look.z, "north up");

    l_oCam.f_Look(true, 0.0f);   // the button
    l_oCam.f_Update(0.016f, l_oPlan, l_v2Hero, g_v2Still, 1.6f);
    CHECK(glm::length(l_oCam.f_View().m_v3Eye - glm::vec3(l_v2Hero.x, 1.5f, l_v2Hero.y)) > 15.0f, "it glides: not there at once");
    for (int l_iI = 0; l_iI < 120; l_iI++) l_oCam.f_Update(0.016f, l_oPlan, l_v2Hero, g_v2Still, 1.6f);
    const glm::vec3 l_v3Off = l_oCam.f_View().m_v3Eye - glm::vec3(l_v2Hero.x, 0.0f, l_v2Hero.y);
    CHECK(l_oCam.f_OnHero() && l_v3Off.z > 3.0f && l_v3Off.z < 8.0f && std::fabs(l_v3Off.x) < 0.1f && l_v3Off.y < 4.5f, "low behind the hero, who faces north");
    CHECK(glm::length(l_oCam.f_OnMap(glm::vec2(0, 1)) - glm::vec2(0, -1)) < 0.01f, "up walks away from the camera: north");
    l_oCam.f_Turn(1.5707963f, 0.0f);
    l_oCam.f_Update(0.016f, l_oPlan, l_v2Hero, g_v2Still, 1.6f);
    CHECK(glm::length(l_oCam.f_OnMap(glm::vec2(0, 1)) - glm::vec2(1, 0)) < 0.01f, "turned a quarter: up walks east");
    for (int l_iI = 0; l_iI < 600; l_iI++) l_oCam.f_Update(0.016f, l_oPlan, l_v2Hero, glm::vec2(0, -1), 1.6f);
    CHECK(glm::length(l_oCam.f_OnMap(glm::vec2(0, 1)) - glm::vec2(0, -1)) < 0.05f, "he walks north: it has swung behind him");

    const toms::sTownPlot& l_oC = l_oPlan.f_Plots()[0];   // his back to the castle: the camera stays in front of its wall
    const glm::vec2 l_v2By(l_oC.m_v2At.x, l_oC.m_v2At.y + l_oC.m_v2Block.y * 0.5f + 1.5f);
    l_oCam.f_Start(true, 3.1415927f);
    l_oCam.f_Update(0.016f, l_oPlan, l_v2By, g_v2Still, 1.6f);
    CHECK(l_oCam.f_View().m_v3Eye.z > l_oC.m_v2At.y + l_oC.m_v2Block.y * 0.5f, "never inside a building");

    l_oCam.f_Look(false, 0.0f);   // and back
    for (int l_iI = 0; l_iI < 120; l_iI++) l_oCam.f_Update(0.016f, l_oPlan, l_v2By, g_v2Still, 1.6f);
    CHECK(!l_oCam.f_OnHero() && f_AllSeen(l_oPlan, l_oCam.f_View(), 1.6f), "the button again: the whole town");
}

}  // namespace

// The words over the town at every size and way up of the window: none over another or off the canvas
static void f_TestLabels() {
    for (const glm::vec2& l_v2Canvas : {glm::vec2(1024.0f, 768.0f), glm::vec2(1365.0f, 768.0f), glm::vec2(1820.0f, 768.0f), glm::vec2(768.0f, 1024.0f), glm::vec2(768.0f, 1662.0f)})
        for (bool l_bPhone : {false, true}) {
            toms::cTownLabels l_oLabels(l_v2Canvas, l_bPhone);
            const float l_fBig = l_bPhone ? 1.5f : 1.0f;
            std::vector<glm::vec4> l_vPut;
            int l_iSigns = 0;
            for (int l_iK = 0; l_iK < 14; l_iK++) {   // five places close together, then names and words among them
                glm::vec2 l_v2At = l_v2Canvas * 0.5f + glm::vec2((float)(l_iK % 3 - 1) * 90.0f, (float)(l_iK / 3 - 2) * 30.0f);
                if (l_iK == 0) l_v2At = glm::vec2(l_v2Canvas.x * 0.55f, 4.0f);   // one that would be cut off
                const bool l_bSign = l_iK < 5, l_bSay = l_iK % 2 == 0;
                const bool l_bPut = l_bSign ? l_oLabels.f_Sign(l_v2At) : l_bSay ? l_oLabels.f_Say(l_v2At) : l_oLabels.f_Name(l_v2At, l_iK % 3 == 0);
                if (!l_bPut) continue;
                l_iSigns += l_bSign ? 1 : 0;
                const glm::vec2 l_v2Size = l_bSign ? (l_bPhone ? glm::vec2(200.0f, 46.0f) : glm::vec2(180.0f, 32.0f)) : l_bSay ? glm::vec2(230.0f, 36.0f) * l_fBig : glm::vec2(130.0f, 26.0f) * l_fBig;
                const glm::vec4 l_v4B(l_v2At.x - l_v2Size.x * 0.5f, l_v2At.y - l_v2Size.y, l_v2At.x + l_v2Size.x * 0.5f, l_v2At.y);
                CHECK(l_v4B.x >= 0.0f && l_v4B.y >= 0.0f && l_v4B.z <= l_v2Canvas.x && l_v4B.w <= l_v2Canvas.y, "words whole on the canvas");
                for (const glm::vec4& l_v4O : l_vPut) CHECK(l_v4B.x >= l_v4O.z || l_v4B.z <= l_v4O.x || l_v4B.y >= l_v4O.w || l_v4B.w <= l_v4O.y, "no words over others");
                l_vPut.push_back(l_v4B);
            }
            CHECK(l_iSigns == 5, "every place's sign finds room");
        }
}

int main() {
    f_TestLabels();
    std::string l_strText;
    const std::string l_strPath = "data/town.json";
    CHECK(toms::f_VfsReadAll(l_strPath, l_strText), "reads " + l_strPath);
    const nlohmann::json l_jFile = nlohmann::json::parse(l_strText, nullptr, false);
    toms::cTownPlan l_oPlan;
    CHECK(!l_oPlan.f_Load(nlohmann::json()) && !l_oPlan.f_Loaded(), "no file: no town");
    CHECK(l_oPlan.f_Load(l_jFile), "town.json is a town");
    if (g_iFail) return 1;
    toms::cTownCamera l_oCam;
    l_oCam.f_Load(l_jFile["camera"]);
    f_TestTerrain(l_jFile);
    f_TestTrees(l_jFile);
    for (int l_iStep : {0, 1, 2}) {   // in ruins, half of it going up, all of it built (docs/gameplay/53)
        const nlohmann::json l_jNow = toms::cTownWorkBook::f_BuiltTown(l_jFile, [&](const std::string& l_strFlag) { return l_iStep == 2 || (l_iStep == 1 && l_strFlag.rfind(toms::key_prefix::g_pszQuestOn, 0) == 0); });
        CHECK(l_oPlan.f_Load(l_jNow), "the town at step " + std::to_string(l_iStep));
        int l_iBuilt = 0;
        for (const toms::sTownPlot& l_oP : l_oPlan.f_Plots()) l_iBuilt += l_oP.m_bBuilt ? 1 : 0;
        CHECK(l_iBuilt == (l_iStep == 2 ? (int)l_oPlan.f_Plots().size() : (int)l_oPlan.f_Plots().size() - 13), "thirteen houses to build again");
        f_TestPlan(l_oPlan);
        f_TestZoom(l_oPlan, l_oCam);
        l_oCam.f_Load(l_jFile["camera"]);
        f_TestCamera(l_oPlan, l_oCam);
    }
    std::printf(g_iFail ? "%d FAILED\n" : "town_test: all passed\n", g_iFail);
    return g_iFail ? 1 : 0;
}
