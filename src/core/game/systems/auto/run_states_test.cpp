// run_states_test.cpp -- an auto-play run's saved states without the game (run_states.h; docs/gameplay/34 §6.7): when the
// next is due (every 5 game minutes, from the moment one was made), the states kept in update order (one at the same update
// replaced), which one a jump starts from, and what differs between two states (the ignored keys left out, at any depth).
// Exits 0 on success.
#include "run_states.h"

#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

namespace {
toms::sRecState f_State(int l_iU, int l_iHp) {
    toms::sRecState l_oS;
    l_oS.m_iUpdate = l_iU; l_oS.m_iGameMs = l_iU * 33; l_oS.m_strFloor = "F01";
    l_oS.m_jState = {{"hp", l_iHp}};
    return l_oS;
}
}  // namespace

int main() {
    {   // the schedule
        toms::cRunStates l_oS;
        l_oS.f_ResetSchedule();
        CHECK(!l_oS.f_Due(0) && !l_oS.f_Due(299999) && l_oS.f_Due(300000), "the first is due at 5 minutes");
        l_oS.f_Made(310000);   // a quiet moment 10 s late
        CHECK(!l_oS.f_Due(600000) && l_oS.f_Due(610000), "the next 5 minutes after the one made");
        l_oS.f_ResetSchedule();
        CHECK(l_oS.f_NextMs() == toms::cRunStates::g_iEveryMs, "a new run starts the clock again");
    }
    {   // the states held, and where a jump starts
        toms::cRunStates l_oS;
        CHECK(l_oS.f_Before(1000) == nullptr, "none held: none to start from");
        l_oS.f_Set({f_State(900, 3), f_State(300, 1)});
        l_oS.f_Add(f_State(600, 2));
        CHECK(l_oS.f_Count() == 3 && l_oS.f_All()[0].m_iUpdate == 300 && l_oS.f_All()[1].m_iUpdate == 600 && l_oS.f_All()[2].m_iUpdate == 900, "in update order");
        l_oS.f_Add(f_State(600, 5));
        CHECK(l_oS.f_Count() == 3 && l_oS.f_All()[1].m_jState.value("hp", 0) == 5, "one at the same update is replaced");
        CHECK(l_oS.f_Before(299) == nullptr, "before the first: none");
        CHECK(l_oS.f_Before(300) && l_oS.f_Before(300)->m_iUpdate == 300, "at a state: that one");
        CHECK(l_oS.f_Before(899) && l_oS.f_Before(899)->m_iUpdate == 600, "between two: the one before");
        CHECK(l_oS.f_Before(5000) && l_oS.f_Before(5000)->m_iUpdate == 900, "after the last: the last");
        CHECK(l_oS.f_At(600) && !l_oS.f_At(601), "the one made at an update, only there");
    }
    {   // what differs
        const nlohmann::json l_jA = {{"run", {{"hp", 50}, {"inv", {"a", "b"}}}}, {"tower", {{"stamina", {{"now", 5}}}, {"on", true}}}, {"x", 3}};
        nlohmann::json l_jB = l_jA;
        CHECK(toms::cRunStates::f_Diff(l_jA, l_jB, {}).empty(), "the same: nothing");
        l_jB["run"]["hp"] = 40;
        l_jB["run"]["inv"][1] = "c";
        l_jB["tower"]["stamina"]["now"] = 4;
        l_jB["y"] = 1;
        const auto l_vD = toms::cRunStates::f_Diff(l_jA, l_jB, {"stamina"});
        CHECK(l_vD.size() == 3, "three differences (the stamina left out), not " + std::to_string(l_vD.size()));
        CHECK(l_vD.size() == 3 && l_vD[0].rfind("run.hp: 50 / 40", 0) == 0, "its path and both values: " + (l_vD.empty() ? std::string() : l_vD[0]));
        CHECK(l_vD.size() == 3 && l_vD[1].rfind("run.inv[1]", 0) == 0, "an array's item by its place");
        CHECK(l_vD.size() == 3 && l_vD[2].rfind("y: (none) / 1", 0) == 0, "a key only one has");
        CHECK(toms::cRunStates::f_Diff(l_jA, l_jB, {}, 2).size() == 2, "at most the number asked");
    }
    if (g_iFail == 0) std::printf("run_states_test: OK\n");
    return g_iFail == 0 ? 0 : 1;
}
