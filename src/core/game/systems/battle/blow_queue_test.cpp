// blow_queue_test.cpp -- blow_queue.h: all of a hit comes at once and not before its time, the damage is held until then, the
// earlier blow lands first, a fight that ends drops them. Plain numbers, no game. Exits 0 on success.
#include "blow_queue.h"

#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    toms::cBlowQueue l_oQ;
    std::string l_strSaid;
    auto l_fnSay = [&](const char* l_pszWhat) { return [&l_strSaid, l_pszWhat] { l_strSaid += l_pszWhat; }; };

    l_oQ.f_Add(0, 12, 100, l_fnSay("a"));
    l_oQ.f_With(0, l_fnSay("+"));
    CHECK(l_strSaid.empty() && l_oQ.f_Held(0) == 12 && l_oQ.f_Held(1) == 0 && l_oQ.f_Foe() == 0, "on its way: nothing shown, its damage held");
    for (int l_iI = 0; l_iI < 6; l_iI++) l_oQ.f_Update(16);
    CHECK(l_strSaid.empty(), "at 96 ms it is not there yet");
    l_oQ.f_Update(0);
    CHECK(l_strSaid.empty(), "a frozen frame moves nothing");
    l_oQ.f_Update(16);
    CHECK(l_strSaid == "a+" && l_oQ.f_Held(0) == 0 && !l_oQ.f_Any() && l_oQ.f_Foe() == -1, "it lands with everything in one frame: " + l_strSaid);

    l_strSaid.clear();
    l_oQ.f_Add(0, 1, 0, l_fnSay("now"));
    l_oQ.f_With(0, l_fnSay("!"));
    CHECK(l_strSaid == "now!", "no way to go, or none on its way: at once");

    l_strSaid.clear();
    l_oQ.f_Add(0, 5, 14, l_fnSay("late "));
    l_oQ.f_Add(1, 7, 3, l_fnSay("early "));
    l_oQ.f_With(0, l_fnSay("with late "));
    CHECK(l_oQ.f_Held(0) == 5 && l_oQ.f_Held(1) == 7, "each monster its own");
    l_oQ.f_Update(16);
    CHECK(l_strSaid == "early late with late ", "two in one frame: the earlier first: " + l_strSaid);

    l_strSaid.clear();   // one that lands makes another, or ends the fight
    l_oQ.f_Add(0, 1, 10, [&] { l_strSaid += "1"; l_oQ.f_Add(0, 1, 10, l_fnSay("2")); });
    l_oQ.f_Update(16);
    CHECK(l_strSaid == "1" && l_oQ.f_Any(), "a new one waits its own time");
    l_oQ.f_Clear();
    l_oQ.f_Update(100);
    CHECK(l_strSaid == "1", "cleared: it never lands");

    if (g_iFail == 0) std::printf("blow_queue_test: ok\n");
    return g_iFail == 0 ? 0 : 1;
}
