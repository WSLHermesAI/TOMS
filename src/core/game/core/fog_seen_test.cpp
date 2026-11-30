// fog_seen_test.cpp -- fog_seen.h: the floors' seen tiles marked around the hero, written to and read back from the save's
// text, and the sight's fade (docs/gameplay/28_STAGE_FOG.md). Exits 0 on success.
#include "fog_seen.h"

#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    // 1. Marking: a radius 4 around (5, 5) on a 19 x 16 floor
    const int l_iW = 19, l_iH = 16;
    std::vector<uint8_t> l_vSeen((size_t)l_iW * l_iH, 0);
    CHECK(toms::f_FogMarkSeen(l_vSeen, l_iW, l_iH, 5, 5, 4.0f), "the first mark changes tiles");
    auto l_fnAt = [&](int l_iX, int l_iY) { return l_vSeen[(size_t)l_iY * l_iW + l_iX]; };
    CHECK(l_fnAt(5, 5) == 255 && l_fnAt(9, 5) == 255 && l_fnAt(5, 1) == 255, "the hero's tile and 4 tiles away are seen");
    CHECK(l_fnAt(10, 5) == 0 && l_fnAt(9, 9) == 0, "5 tiles away and the corner of the square (5.7) are not");
    CHECK(!toms::f_FogMarkSeen(l_vSeen, l_iW, l_iH, 5, 5, 4.0f), "the same mark again changes nothing");
    CHECK(!toms::f_FogMarkSeen(l_vSeen, l_iW, l_iH, 6, 5, 2.0f), "a smaller mark inside what is seen changes nothing");
    CHECK(toms::f_FogMarkSeen(l_vSeen, l_iW, l_iH, 18, 15, 1.0f), "at the map's corner: no tile outside it, no crash");
    CHECK(l_fnAt(18, 15) == 255 && l_fnAt(17, 15) == 255 && l_fnAt(17, 14) == 0, "the corner's own tiles");

    // 2. The save's text and back
    int l_iBackW = 0;
    const std::string l_strText = toms::f_FogSeenToText(l_vSeen, l_iW);
    CHECK(l_strText.rfind("19x16:", 0) == 0, "the text starts with the size: " + l_strText.substr(0, 8));
    CHECK(l_strText.size() == 6 + (19 * 16 + 3) / 4, "a hex digit for 4 tiles");
    const std::vector<uint8_t> l_vBack = toms::f_FogSeenFromText(l_strText, l_iBackW);
    CHECK(l_iBackW == l_iW && l_vBack == l_vSeen, "read back the same");
    // a size not a multiple of 4
    std::vector<uint8_t> l_vOdd(3 * 3, 0);
    l_vOdd[0] = l_vOdd[8] = 255;
    CHECK(toms::f_FogSeenToText(l_vOdd, 3) == "3x3:808", "3 x 3: tiles 0 and 8");
    CHECK(toms::f_FogSeenFromText("3x3:808", l_iBackW) == l_vOdd && l_iBackW == 3, "3 x 3 read back");
    // broken text: nothing (the floor starts in the fog), never a crash
    for (const char* l_pszBad : {"", "x", "3x3", "3x3:80", "3x3:8020", "3x3:8g2", "-1x3:", "0x0:"}) {
        CHECK(toms::f_FogSeenFromText(l_pszBad, l_iBackW).empty() && l_iBackW == 0, std::string("broken text refused: ") + l_pszBad);
    }

    // 3. Sight: clear to 4, gone by 6
    CHECK(toms::f_FogSightAt(0.0f, 4.0f, 6.0f) == 1.0f && toms::f_FogSightAt(4.0f, 4.0f, 6.0f) == 1.0f, "clear to 4");
    CHECK(std::fabs(toms::f_FogSightAt(5.0f, 4.0f, 6.0f) - 0.5f) < 1e-5f, "half at 5");
    CHECK(toms::f_FogSightAt(6.0f, 4.0f, 6.0f) == 0.0f && toms::f_FogSightAt(9.0f, 4.0f, 6.0f) == 0.0f, "gone by 6");
    CHECK(toms::f_FogSightAt(3.0f, 4.0f, 4.0f) == 1.0f && toms::f_FogSightAt(4.5f, 4.0f, 4.0f) == 0.0f, "no fade: a hard edge");

    if (g_iFail == 0) std::printf("fog_seen_test: all passed\n");
    return g_iFail == 0 ? 0 : 1;
}
