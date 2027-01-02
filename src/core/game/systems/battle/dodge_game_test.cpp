// dodge_game_test.cpp -- dodge_game.h: tapping, drawing and hiding, each done, half done and not done; the keys; what is left of the
// damage; and the shipped boss_ultimates.json: every ultimate has a game that can be played. Exits 0 on success.
#include "dodge_game.h"

#include <json.hpp>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <string>
#include <vector>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

namespace {
using toms::eDodgeEvent;

struct sRun {
    toms::cDodgeGame m_oG;
    std::map<eDodgeEvent, int> m_mapSaid;
    sRun() {
        CHECK(m_oG.f_Load(nlohmann::json::parse(R"({"dodgeRules": {"readMs": 1000, "resultMs": 300, "failShare": 0.4, "runSpeed": 4, "cover": 0.6}, "ultimates": {
            "m": {"dodge": {"kind": "mash", "taps": 10, "ms": 2000}}, "d": {"dodge": {"kind": "draw", "shapes": ["pentagram", "triangle"], "ms": 4000}},
            "h": {"dodge": {"kind": "hide", "waves": 3, "waveMs": 2000}}, "cells": {}}})")), "it loads");
        m_oG.f_SetOnEvent([this](eDodgeEvent l_eE, int) { m_mapSaid[l_eE]++; });
    }
    void f_Wait(int l_iMs) { for (int l_iK = 0; l_iK < l_iMs; l_iK += 10) m_oG.f_Step(10); }
};

void f_TestMash() {
    sRun l_oR;
    toms::cDodgeGame& l_oG = l_oR.m_oG;
    CHECK(!l_oG.f_Start(0, "cells", 1) && !l_oG.f_On(), "a move with no game: the cells");
    CHECK(l_oG.f_Start(1, "m", 1) && l_oG.f_Foe() == 1 && !l_oG.f_WaitsAnswer(), "the words first");
    l_oG.f_Keys({0, 0}, {0, 0}, true);
    CHECK(l_oG.f_Taps() == 0, "a button held since before is no tap");
    l_oR.f_Wait(1000);
    CHECK(l_oG.f_WaitsAnswer(), "then the play");
    for (int l_iK = 0; l_iK < 5; l_iK++) { l_oG.f_Pointer(0, 10, 10); l_oG.f_Pointer(2, 10, 10); l_oG.f_Keys({0, 0}, {0, 0}, false); l_oG.f_Keys({0, 0}, {0, 0}, true); }
    CHECK(l_oR.m_mapSaid[eDodgeEvent::Tap] == 10 && l_oG.f_Share() == 0.0f && l_oG.f_Phase() == toms::eDodgePhase::Result, "ten taps by finger and key: dodged");
    l_oR.f_Wait(400);
    CHECK(!l_oG.f_On() && l_oR.m_mapSaid[eDodgeEvent::End] == 1 && !l_oG.f_Away(), "over, once");
    l_oG.f_Start(0, "m", 1);
    l_oR.f_Wait(1000);
    for (int l_iK = 0; l_iK < 5; l_iK++) l_oG.f_Press();
    l_oR.f_Wait(2000);
    CHECK(std::fabs(l_oG.f_Share() - 0.7f) < 0.01f, "half the taps take their part off");
    l_oG.f_Start(0, "m", 1);
    l_oR.f_Wait(3100);
    CHECK(l_oG.f_Share() == 1.0f, "no tap: all of it");
    l_oG.f_Start(0, "m", 1, 1000);
    l_oR.f_Wait(3500);
    CHECK(l_oG.f_WaitsAnswer(), "a warning is more time");
    l_oG.f_AutoAnswer(true);
    CHECK(l_oG.f_Share() == 0.0f, "auto-play answers");
}

void f_TestDraw() {
    sRun l_oR;
    toms::cDodgeGame& l_oG = l_oR.m_oG;
    l_oG.f_Start(0, "d", 1);
    l_oR.f_Wait(1000);
    const std::vector<glm::vec2> l_vP = l_oG.f_Trace().f_Points();
    CHECK(l_vP.size() == 6, "the star's five corners and home again");
    for (const glm::vec2& l_v2P : l_vP) CHECK(l_v2P.x > 0 && l_v2P.x < toms::g_fDefaultW && l_v2P.y > 0 && l_v2P.y < toms::g_fDefaultH, "it is on the screen");
    l_oG.f_Pointer(0, l_vP[0].x, l_vP[0].y);
    for (size_t l_nI = 1; l_nI < l_vP.size(); l_nI++)
        for (int l_iK = 1; l_iK <= 10; l_iK++) { const glm::vec2 l_v2A = glm::mix(l_vP[l_nI - 1], l_vP[l_nI], (float)l_iK / 10.0f); l_oG.f_Pointer(1, l_v2A.x, l_v2A.y); }
    CHECK(l_oR.m_mapSaid[eDodgeEvent::Shape] == 1 && std::fabs(l_oG.f_Progress() - 0.5f) < 0.01f, "the star in one stroke; the next sign");
    l_oG.f_SetScreen({480, 854});
    CHECK(l_oG.f_Trace().f_Points()[0].x < 480, "turned to portrait: the sign fits it");
    l_oG.f_Press(); l_oG.f_Press(); l_oG.f_Press();
    CHECK(l_oG.f_Share() == 0.0f && l_oG.f_Phase() == toms::eDodgePhase::Result && l_oR.m_mapSaid[eDodgeEvent::Shape] == 2, "by keys: a corner a press");
    l_oG.f_Start(0, "d", 1);
    l_oR.f_Wait(5100);
    CHECK(l_oG.f_Share() == 1.0f, "nothing drawn: all of it");
}

void f_RunTo(sRun& l_oR, float l_fX) { l_oR.m_oG.f_SetLane(500, 100); l_oR.m_oG.f_Pointer(0, 500 + 100 * l_fX, 300); l_oR.m_oG.f_Pointer(2, 500 + 100 * l_fX, 300); }

void f_TestHide() {
    sRun l_oR;
    toms::cDodgeGame& l_oG = l_oR.m_oG;
    for (uint32_t l_uSeed = 0; l_uSeed < 20; l_uSeed++) {
        l_oG.f_Start(0, "h", l_uSeed);
        CHECK(l_oG.f_Rocks().size() == 3 && l_oG.f_RockAt(0.0f) < 0, "a rock a wave, none where he stands");
    }
    l_oR.m_mapSaid.clear();
    l_oG.f_Start(0, "h", 7);
    l_oR.f_Wait(1000);
    CHECK(l_oG.f_RocksUp() == 1.0f, "they have risen");
    for (int l_iWave = 0; l_iWave < 3; l_iWave++) {
        float l_fTo = 0.0f, l_fBest = 99.0f;
        for (const toms::sDodgeRock& l_oK : l_oG.f_Rocks()) if (!l_oK.m_bBroken && std::fabs(l_oK.m_fX - l_oG.f_HeroX()) < l_fBest) { l_fBest = std::fabs(l_oK.m_fX - l_oG.f_HeroX()); l_fTo = l_oK.m_fX; }
        f_RunTo(l_oR, l_fTo);
        l_oG.f_Step(10);
        CHECK(l_oG.f_Moving() == (l_fTo > l_oG.f_HeroX() ? 1 : -1), "he runs there");
        l_oR.f_Wait(1990);
    }
    CHECK(l_oG.f_Share() == 0.0f && l_oR.m_mapSaid[eDodgeEvent::Shelter] == 2 && l_oR.m_mapSaid[eDodgeEvent::Launch] == 2 && l_oR.m_mapSaid[eDodgeEvent::Struck] == 0, "three rocks, three waves: dodged");
    l_oR.f_Wait(400);
    CHECK(!l_oG.f_On() && l_oG.f_Away() && l_oG.f_RockAt(l_oG.f_HeroX()) >= 0, "he stays behind the last one until it strikes");
    l_oG.f_BreakShelter();
    CHECK(l_oR.m_mapSaid[eDodgeEvent::Shelter] == 3, "which breaks it");
    l_oG.f_Release();
    l_oR.f_Wait(1500);
    CHECK(!l_oG.f_Away() && l_oG.f_HeroX() == 0.0f && l_oG.f_RocksUp() == 0.0f, "back on his spot, the rocks gone");
    l_oG.f_Start(0, "h", 7);
    l_oR.f_Wait(7100);
    CHECK(l_oG.f_Share() == 1.0f && l_oR.m_mapSaid[eDodgeEvent::Struck] == 2, "standing still: hit by all");
    l_oG.f_Start(0, "h", 7);
    l_oG.f_Keys({1, 0}, {0, 0}, false);
    l_oR.f_Wait(500);
    CHECK(l_oG.f_HeroX() > 1.5f && l_oG.f_Moving() == 1, "a held key runs");
    l_oG.f_Keys({0, 0}, {0, 0}, false);
    l_oR.f_Wait(100);
    CHECK(l_oG.f_Moving() == 0, "let go: he stands");
}

void f_TestShipped() {
    std::ifstream l_oF("data/boss_ultimates.json", std::ios::binary);
    const nlohmann::json l_jFile = nlohmann::json::parse(l_oF, nullptr, false, true);
    toms::cDodgeGame l_oG;
    CHECK(l_oG.f_Load(l_jFile), "the shipped file loads");
    std::map<toms::eDodgeKind, int> l_mapKinds;
    const nlohmann::json l_jAll = l_jFile.value("ultimates", nlohmann::json::object());
    for (const auto& l_oIt : l_jAll.items()) {
        const toms::sDodgeDef* l_pD = l_oG.f_Find(l_oIt.key());
        CHECK(l_pD, l_oIt.key() + " has a game");
        if (!l_pD) continue;
        l_mapKinds[l_pD->m_eKind]++;
        if (l_pD->m_eKind == toms::eDodgeKind::Mash) CHECK(l_pD->m_iTaps >= 45 && (float)l_pD->m_iTaps / (float)(l_pD->m_iMs + 1300) * 1000.0f < 6.5f, l_oIt.key() + ": hard, but two thumbs can tap that fast (from the words on)");
        if (l_pD->m_eKind == toms::eDodgeKind::Hide) CHECK((float)(l_pD->m_iMs - 300) / 1000.0f * l_oG.f_RunSpeed() >= 5.0f - 2.0f * 0.62f, l_oIt.key() + ": hard, but there is time to run from one end to the other");
    }
    for (const toms::eDodgeKind l_eK : {toms::eDodgeKind::Mash, toms::eDodgeKind::Draw, toms::eDodgeKind::Hide}) CHECK(l_mapKinds[l_eK] >= 12, "each kind is used often");
}
}  // namespace

int main() {
    f_TestMash();
    f_TestDraw();
    f_TestHide();
    f_TestShipped();
    if (g_iFail == 0) std::printf("dodge_game_test: ok\n");
    return g_iFail;
}
