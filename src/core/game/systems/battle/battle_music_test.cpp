// battle_music_test.cpp -- battle_music.h: the track by boss, tier, look; a boss's second part; quieter while someone is
// introduced; the heartbeat when the hero is nearly beaten. Plain numbers, no audio. Exits 0 on success.
#include "battle_music.h"

#include <cmath>
#include <cstdio>
#include <set>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    toms::cBattleMusic l_oM;
    CHECK(l_oM.f_Track({}).empty() && l_oM.f_Result(true).empty(), "no rules: no music");
    l_oM.f_SetRules(nlohmann::json::parse(R"({"normal": "n", "fadeInMs": 1200, "secondFadeInMs": 3000, "byLook": {"wood": "village"}, "boss": {"stage": "s"}, "duck": {"level": 0.4, "inMs": 100, "outMs": 200},
        "lowHp": {"below": 0.25, "sound": "beat", "everyMs": 900}, "result": {"win": "yes"}})"));
    l_oM.f_Start();
    CHECK(l_oM.f_Track({"sand", nullptr, "", 1.0f}) == "n", "a look without its own: the normal one");
    CHECK(l_oM.f_Track({"wood", nullptr, "", 1.0f}) == "village", "the place's");
    CHECK(l_oM.f_Track({"wood", nullptr, "stage", 1.0f}) == "s", "a boss's tier over the place");
    CHECK(l_oM.f_Track({"wood", "own", "stage", 1.0f}) == "own", "its own over its tier");
    const nlohmann::json l_jTwo = {{"start", "a"}, {"low", "b"}, {"lowAt", 0.5}};
    CHECK(l_oM.f_Track({"", l_jTwo, "stage", 0.51f}) == "a" && l_oM.f_Track({"", l_jTwo, "stage", 0.5f}) == "b", "its second part from half its HP");
    CHECK(l_oM.f_Track({"", l_jTwo, "stage", 0.9f}) == "b", "and it stays, healed or not");
    CHECK(l_oM.f_InSecondPart() && l_oM.f_FadeInMs() == 3000, "the second part comes in slowly, from the same place");
    l_oM.f_Start();
    CHECK(l_oM.f_Track({"", l_jTwo, "stage", 1.0f}) == "a", "a new fight starts over");
    CHECK(!l_oM.f_InSecondPart() && l_oM.f_FadeInMs() == 1200, "with the usual fade");

    toms::sMusicNow l_oN = l_oM.f_Update(50, true, 1.0f, true);
    CHECK(std::fabs(l_oN.m_fLevel - 0.7f) < 0.01f, "half way down");
    for (int l_iI = 0; l_iI < 5; l_iI++) l_oN = l_oM.f_Update(50, true, 1.0f, true);
    CHECK(std::fabs(l_oN.m_fLevel - 0.4f) < 0.01f, "down while the banner is there");
    for (int l_iI = 0; l_iI < 4; l_iI++) l_oN = l_oM.f_Update(50, false, 1.0f, true);
    CHECK(std::fabs(l_oN.m_fLevel - 1.0f) < 0.01f && !l_oN.m_bDull, "back in 200 ms");

    int l_iBeats = 0;
    for (int l_iI = 0; l_iI < 200; l_iI++) l_iBeats += l_oM.f_Update(16, false, 0.2f, true).m_bHeartbeat;   // 3.2 s
    CHECK(l_iBeats == 4, "at once, then every 0.9 s: " + std::to_string(l_iBeats));
    CHECK(!l_oM.f_Update(16, false, 0.2f, false).m_bDull && !l_oM.f_Update(16, false, 0.25f, true).m_bDull, "not after the fight, not at a quarter");
    CHECK(l_oM.f_Result(true) == "yes" && l_oM.f_Result(false).empty(), "the end's piece");
    l_oM.f_SetRules(nlohmann::json::parse(R"({"result": {"win": ["a", "b", "c", "d"], "lose": ["sad"]}})"));
    std::set<std::string> l_setHeard;
    std::string l_strLast;
    bool l_bTwice = false;
    for (int l_iI = 0; l_iI < 200; l_iI++) {
        const std::string l_strNow = l_oM.f_Result(true);
        l_bTwice = l_bTwice || l_strNow == l_strLast;
        l_setHeard.insert(l_strLast = l_strNow);
    }
    CHECK(!l_bTwice && l_setHeard == std::set<std::string>({"a", "b", "c", "d"}), "a list: every one is heard, never the same twice in a row");
    CHECK(l_oM.f_Result(false) == "sad" && l_oM.f_Result(false) == "sad", "a list of one: always that one");
    if (g_iFail == 0) std::printf("battle_music_test: ok\n");
    return g_iFail ? 1 : 0;
}
