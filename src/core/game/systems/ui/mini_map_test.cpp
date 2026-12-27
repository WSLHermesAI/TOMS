// mini_map_test.cpp -- mini_map.h: the 3D floor's mini map as an object of its own (docs/gameplay/29 §3b). A hand-made
// floor, no game, no renderer (f_Build gives the squares). Exits 0 on success.
#include "mini_map.h"

#include <algorithm>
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
    CHECK(l_vB.size() == 4 && l_vB[0].m_iStep == 0 && l_vB[1].m_iStep == -1 && l_vB[2].m_iStep == 1 && l_vB[3].m_iStep == toms::cMiniMap::m_iStepSplit, "an on / off, a -, a + and the split");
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
    const size_t l_nCleared = l_vQ.size();
    CHECK(l_oMap.f_Marks() == 2, "two things seen (the seen monster, the runner): got " + std::to_string(l_oMap.f_Marks()));
    CHECK(!l_vQ.empty(), "something to draw");
    CHECK(l_oMap.f_UnseenMarks() == 1 && l_oMap.f_StairMarks() == 0, "the item still in the fog: there, but not counted as seen");
    l_oF.m_bShowUnseen = false;   // (not cleared yet, or a maze)
    l_oMap.f_Build(l_oF, l_vQ);
    CHECK(l_oMap.f_Marks() == 2 && l_oMap.f_UnseenMarks() == 0, "a floor that keeps its secrets: only what is seen");
    CHECK(l_vQ.size() < l_nCleared, "... its ground too");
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

    // split: half the screen its own, the other half the game's; a tap on a tile told, whatever the screen and the map's turn
    toms::cMiniMap l_oSplit;
    l_oSplit.f_LoadLook({{"radius", 5}, {"splitRadius", 6}});   // name-ok
    int l_iSaved = 0;
    glm::ivec2 l_v2Tile(-9);
    l_oSplit.f_SetOnToggled([&](bool) { l_iSaved++; });
    l_oSplit.f_SetOnTile([&](int l_iX, int l_iY) { l_v2Tile = {l_iX, l_iY}; });
    for (const glm::vec2 l_v2Scr : {glm::vec2(1365, 768), glm::vec2(1024, 768), glm::vec2(768, 1366)}) {
        l_oSplit.f_SetScreen(l_v2Scr.x, l_v2Scr.y);
        l_oSplit.f_SetSplit(false);
        const toms::cMiniMap::sButton l_oOpen = l_oSplit.f_Buttons().back();
        const int l_iWas = l_iSaved;
        CHECK(l_oSplit.f_Press(l_oOpen.m_fX + 4.0f, l_oOpen.m_fY + 4.0f) && l_oSplit.f_Split() && l_iSaved == l_iWas + 1, "its button splits the screen, kept");
        const glm::vec4 l_v4G = l_oSplit.f_GameArea();
        CHECK(l_v2Scr.x > l_v2Scr.y ? l_v4G.x == l_v2Scr.x * 0.5f && l_oSplit.f_LensShift().x == 0.5f : l_v4G.y == l_v2Scr.y * 0.5f && l_oSplit.f_LensShift().y == -0.5f, "the game's half");
        CHECK(!l_oSplit.f_Press(l_v2Scr.x - 5.0f, l_v2Scr.y - 5.0f), "a press in the game's half is the game's");
        for (float l_fYaw : {0.0f, 45.0f}) {
            l_oF.m_fYaw = l_fYaw;
            l_oSplit.f_Build(l_oF, l_vQ);
            float l_fRight = 0.0f, l_fDown = 0.0f;
            for (const sQuad& l_oQ : l_vQ) { l_fRight = std::max(l_fRight, l_oQ.m_arrRect[0] + l_oQ.m_arrRect[2]); l_fDown = std::max(l_fDown, l_oQ.m_arrRect[1] + l_oQ.m_arrRect[3]); }
            CHECK(l_v4G.x > 0.0f ? l_fRight <= l_v4G.x : l_fDown <= l_v4G.y, "nothing of the map over the game's half");
        }
        l_oF.m_fYaw = 0.0f;
        l_oSplit.f_Build(l_oF, l_vQ);
        // the hero's tile is in the middle of the map; three tiles right of it
        const float l_fMidX = l_v4G.x > 0.0f ? l_v4G.x * 0.5f : l_v2Scr.x * 0.5f, l_fTop = l_oSplit.f_Look().m_fSplitTop, l_fFoot = l_oSplit.f_Buttons()[0].m_fY - 9.0f;
        const float l_fCell = std::min(2.0f * (l_fMidX - 16.0f), l_fFoot - l_fTop) / 13.0f;
        l_oSplit.f_Press(l_fMidX + 3.0f * l_fCell, (l_fTop + l_fFoot) * 0.5f);
        CHECK(l_v2Tile == glm::ivec2(l_oF.m_iHeroX + 3, l_oF.m_iHeroY), "a tile tapped: three right of him, got " + std::to_string(l_v2Tile.x) + ", " + std::to_string(l_v2Tile.y));
    }
    CHECK(l_oSplit.f_SavedJson().value("split", false), "the split is saved");   // name-ok
    CHECK(l_oSplit.f_Range() == 6 && l_oSplit.f_Press(l_oSplit.f_Buttons()[2].m_fX + 4.0f, l_oSplit.f_Buttons()[2].m_fY + 4.0f) && l_oSplit.f_Range() == 7, "its own range");
    l_oSplit.f_ToggleSplit();
    CHECK(!l_oSplit.f_Split() && l_oSplit.f_Range() == 5, "back: the small map, its range as it was");

    std::printf(g_iFail ? "mini_map_test: %d failed\n" : "mini_map_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
