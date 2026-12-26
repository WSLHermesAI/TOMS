// mini_map_test.cpp -- mini_map.h: the 3D floor's mini map as an object of its own (docs/gameplay/29 §3b). A hand-made
// floor, no game, no renderer (f_Build gives the squares). Exits 0 on success.
#include "mini_map.h"

#include <cstdio>
#include <string>
#include <vector>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    toms::cMiniMap l_oMap;
    l_oMap.f_LoadLook({{"on", true}, {"radius", 3}, {"size", 210}, {"x", 10}, {"y", 100}, {"alpha", 0.5}});   // name-ok: the file's own words
    CHECK(l_oMap.f_On() && l_oMap.f_Range() == 3, "the look's on and range");
    CHECK(l_oMap.f_Look().m_fSize == 210.0f && l_oMap.f_Look().m_fX == 10.0f, "the look's place");

    // the player's own over it; back to the look
    l_oMap.f_ApplySaved({{"on", false}, {"radius", 40}});   // name-ok
    CHECK(!l_oMap.f_On() && l_oMap.f_Range() == toms::cMiniMap::m_iSavedRangeMax, "a saved range is taken up to 30");
    l_oMap.f_ResetToLook();
    CHECK(l_oMap.f_On() && l_oMap.f_Range() == 3, "back to the look");

    // its + and -: the range changes, and the game hears it (once per press)
    int l_iHeard = -1, l_iCalls = 0;
    l_oMap.f_SetOnRangeChanged([&](int l_iR) { l_iHeard = l_iR; l_iCalls++; });
    const std::vector<toms::cMiniMap::sButton> l_vB = l_oMap.f_Buttons();
    CHECK(l_vB.size() == 3 && l_vB[0].m_iStep == 0 && l_vB[1].m_iStep == -1 && l_vB[2].m_iStep == 1, "an on / off, a - and a +");
    CHECK(l_oMap.f_Press(l_vB[2].m_fX + 2.0f, l_vB[2].m_fY + 2.0f) && l_oMap.f_Range() == 4 && l_iHeard == 4 && l_iCalls == 1, "+ makes it 4");
    for (int l_iI = 0; l_iI < 20; l_iI++) l_oMap.f_Press(l_vB[1].m_fX + 2.0f, l_vB[1].m_fY + 2.0f);
    CHECK(l_oMap.f_Range() == toms::cMiniMap::m_iRangeMin, "- stops at 1");
    l_iCalls = 0;
    CHECK(l_oMap.f_Press(60.0f, 150.0f) && l_iCalls == 0, "a press on the map is taken, no range change");
    CHECK(!l_oMap.f_Press(900.0f, 600.0f), "a press elsewhere is not taken");
    l_oMap.f_SetRange(99);
    CHECK(l_oMap.f_Range() == toms::cMiniMap::m_iRangeMax && l_iCalls == 0, "f_SetRange clamps, no event");

    // a 7 x 5 floor: the hero in the middle, a monster seen, an item not seen, a door, a runner unseen but always shown
    sStage l_oSt;
    l_oSt.m_iWidth = 7; l_oSt.m_iHeight = 5;
    l_oSt.m_vTiles = {"#######", "#..y..#", "#.....#", "#.....#", "#######"};
    auto l_fnE = [&](int l_iX, int l_iY, const char* l_pszKind) { sEntity l_oE{}; l_oE.m_iX = l_iX; l_oE.m_iY = l_iY; l_oE.m_strKind = l_pszKind; l_oSt.m_vEntities.push_back(l_oE); };
    l_fnE(2, 2, "monster:slime");   // name-ok
    l_fnE(5, 3, "item:gem");        // name-ok
    l_fnE(3, 1, "door:yellow");     // name-ok
    l_fnE(5, 1, "monster:runner");  // name-ok
    std::vector<uint8_t> l_vSeen(35, 255);
    l_vSeen[3 * 7 + 5] = 0;   // the item's tile
    l_vSeen[1 * 7 + 5] = 0;   // the runner's
    toms::sMiniMapFrame l_oF;
    l_oF.m_pStage = &l_oSt; l_oF.m_iHeroX = 3; l_oF.m_iHeroY = 2; l_oF.m_pSeen = &l_vSeen;
    l_oF.m_fnAlwaysShown = [](int l_iE) { return l_iE == 3; };
    l_oMap.f_SetRange(3);
    std::vector<sQuad> l_vQ;
    l_oMap.f_Build(l_oF, l_vQ);
    CHECK(l_oMap.f_Marks() == 2, "two things seen (the seen monster, the runner): got " + std::to_string(l_oMap.f_Marks()));
    CHECK(!l_vQ.empty(), "something to draw");
    CHECK(l_oMap.f_UnseenMarks() == 1 && l_oMap.f_StairMarks() == 0, "the item still in the fog: there, but not counted as seen");
    l_oF.m_bShowUnseen = false;   // (a maze)
    l_oMap.f_Build(l_oF, l_vQ);
    CHECK(l_oMap.f_Marks() == 2 && l_oMap.f_UnseenMarks() == 0, "a floor that keeps its secrets: only what is seen");
    l_oF.m_bShowUnseen = true;
    // the stairs (docs/gameplay/45): on the map, or at its edge when they lie out of its range; a way with no tile is none
    toms::sStairLink l_oUp, l_oDown, l_oNone;
    l_oUp.m_iX = 4; l_oUp.m_iY = 2; l_oUp.m_bUp = true;
    l_oDown.m_iX = 6; l_oDown.m_iY = 2; l_oDown.m_bUp = false;
    l_oNone.m_iX = -1;
    l_oSt.m_vStairs = {l_oUp, l_oDown, l_oNone};
    int l_iAsked = 0;
    l_oF.m_fnStairLocked = [&](int l_iS) { l_iAsked++; return l_iS == 1; };
    l_oMap.f_SetRange(2);
    l_oMap.f_Build(l_oF, l_vQ);
    CHECK(l_oMap.f_StairMarks() == 2 && l_iAsked == 2, "two stairs, one of them out of the range: got " + std::to_string(l_oMap.f_StairMarks()));
    l_oSt.m_vStairs.clear();
    l_oMap.f_SetRange(3);
    l_oMap.f_Build(l_oF, l_vQ);
    CHECK(l_oMap.f_QuestMarks() == 0, "no quest: no \"!\"");
    // a taken "defeat" quest names the unseen item's tile entity: it shows (a "!") although not seen (docs/gameplay/34 §8)
    l_oF.m_fnQuestTarget = [](int l_iE) { return l_iE == 1; };
    l_oMap.f_Build(l_oF, l_vQ);
    CHECK(l_oMap.f_Marks() == 3 && l_oMap.f_QuestMarks() == 1, "a quest's monster: a \"!\", shown unseen: got " + std::to_string(l_oMap.f_Marks()) + "/" + std::to_string(l_oMap.f_QuestMarks()));
    l_oF.m_fnQuestTarget = nullptr;
    // turned with the camera (docs/gameplay/38 §2): the tiles as diamonds, all inside the frame, the marks upright
    l_oF.m_fYaw = 45.0f;
    l_oMap.f_Build(l_oF, l_vQ);
    int l_iTurned = 0, l_iOut = 0;
    const toms::sMiniMapLook& l_oLk = l_oMap.f_Look();
    for (const sQuad& l_oQ : l_vQ) {
        if (!l_oQ.m_bHasCorners) continue;
        l_iTurned++;
        for (int l_iK = 0; l_iK < 4; l_iK++) {
            const float l_fX = l_oQ.m_arrCorners[l_iK * 2], l_fY = l_oQ.m_arrCorners[l_iK * 2 + 1];
            if (l_fX < l_oLk.m_fX - 0.5f || l_fY < l_oLk.m_fY - 0.5f || l_fX > l_oLk.m_fX + l_oLk.m_fSize + 0.5f || l_fY > l_oLk.m_fY + l_oLk.m_fSize + 0.5f) l_iOut++;
        }
    }
    CHECK(l_iTurned > 0 && l_iOut == 0, "turned: " + std::to_string(l_iTurned) + " turned tiles, " + std::to_string(l_iOut) + " corners outside the frame");
    l_oF.m_fYaw = 0.0f;
    // its on / off button (the owner, 2026-12-23): off, only the button is drawn and pressed; pressed again, it is back
    int l_iToggles = 0;
    bool l_bHeardOn = true;
    l_oMap.f_SetOnToggled([&](bool l_bOn) { l_bHeardOn = l_bOn; l_iToggles++; });
    const toms::cMiniMap::sButton l_oTg = l_oMap.f_Buttons()[0];
    CHECK(l_oMap.f_Press(l_oTg.m_fX + 2.0f, l_oTg.m_fY + 2.0f) && !l_oMap.f_On() && l_iToggles == 1 && !l_bHeardOn, "pressed: off, and heard");
    l_oMap.f_Build(l_oF, l_vQ);
    bool l_bOnlyButton = !l_vQ.empty();
    for (const sQuad& l_oQ : l_vQ)
        if (l_oQ.m_arrRect[0] < l_oTg.m_fX || l_oQ.m_arrRect[1] < l_oTg.m_fY || l_oQ.m_arrRect[0] + l_oQ.m_arrRect[2] > l_oTg.m_fX + l_oTg.m_fS + 0.1f ||
            l_oQ.m_arrRect[1] + l_oQ.m_arrRect[3] > l_oTg.m_fY + l_oTg.m_fS + 0.1f) l_bOnlyButton = false;
    CHECK(l_bOnlyButton && l_oMap.f_Marks() == 0, "off: only its button");
    CHECK(l_oMap.f_Buttons().size() == 1 && l_oMap.f_Buttons()[0].m_fX == l_oTg.m_fX && l_oMap.f_Buttons()[0].m_fY == l_oTg.m_fY, "off: the button in the same place, no - or +");
    CHECK(!l_oMap.f_Press(60.0f, 150.0f) && l_iToggles == 1, "off: a press where the map was goes to the floor");
    CHECK(l_oMap.f_Press(l_oTg.m_fX + 2.0f, l_oTg.m_fY + 2.0f) && l_oMap.f_On() && l_iToggles == 2 && l_bHeardOn, "pressed again: on");

    std::printf(g_iFail ? "mini_map_test: %d failed\n" : "mini_map_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
