// announce_test.cpp -- important news as dialogs (announce.h): same title joins the last dialog, up to its line limit;
// another title is a dialog of its own; an empty line or the same line twice adds nothing. Exits 0 on success.
#include "announce.h"
#include "travel_state.h"

#include <cstdio>
#include <string>
#include <vector>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

int main() {
    std::vector<toms::sNotice> l_vN;
    toms::f_Announce(l_vN, "Got", "Bronze key");
    toms::f_Announce(l_vN, "Got", "Blue potion x3");
    CHECK(l_vN.size() == 1 && l_vN[0].m_strBody == "Bronze key\nBlue potion x3", "same title: one dialog, a line each");
    toms::f_Announce(l_vN, "Got", "Blue potion x3");
    CHECK(l_vN[0].m_strBody == "Bronze key\nBlue potion x3", "the same line twice at once: once");
    toms::f_Announce(l_vN, "Hint", "The bell-ringer is on floor 5");
    CHECK(l_vN.size() == 2 && l_vN[1].m_strTitle == "Hint", "another title: a dialog of its own");
    toms::f_Announce(l_vN, "Hint", "");
    CHECK(l_vN.size() == 2 && l_vN[1].m_strBody == "The bell-ringer is on floor 5", "an empty line: nothing");
    std::vector<toms::sNotice> l_vMany;
    for (int l_i = 0; l_i < toms::g_iAnnounceLines + 2; l_i++) toms::f_Announce(l_vMany, "Got", "item " + std::to_string(l_i));
    CHECK(l_vMany.size() == 2, "past the line limit: a second dialog");
    if (g_iFail == 0) std::printf("announce_test: all passed\n");
    return g_iFail == 0 ? 0 : 1;
}
