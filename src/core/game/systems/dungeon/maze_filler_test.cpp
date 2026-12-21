// maze_filler_test.cpp -- maze_filler.h on 200 mazes of each shape in data/dungeon.json: as many packs, elites and chests as
// asked for, on open ground, away from the start and each other; elites and chests off the way; the treasure room behind
// its door alone, its key outside it, the way up never through it; the same for the same seed; all of it read back from
// the stage file. Runs in assets/. Exits 0 on success.
#include "chest_book.h"
#include "maze_filler.h"
#include "stage.h"

#include <json.hpp>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); if (++g_iFail > 20) return 1; } } while (0)

int main() {
    std::ifstream l_oIn("data/dungeon.json", std::ios::binary);
    const nlohmann::json l_jData = nlohmann::json::parse(l_oIn, nullptr, false);
    toms::cMazeMaker l_oMaker;
    toms::cMazeFiller l_oFiller;
    CHECK(l_oMaker.f_Load(l_jData), "data/dungeon.json");
    if (g_iFail) return 1;
    l_oFiller.f_Load(l_jData);
    const toms::sMazeFillRules& l_oR = l_oFiller.f_Rules();
    CHECK(l_oR.m_oElites.m_oCount.m_iHigh > 0 && l_oR.m_oChests.m_oCount.m_iHigh > 0 && l_oR.m_oRoom.m_iHigh == 1 && !l_oR.m_strRoomKey.empty(), "its elites, chests and treasure room");
    const std::vector<std::string> l_vKinds = {"slime", "bat", "capling"};   // name-ok
    for (const toms::sMazeShape& l_oShape : l_oMaker.f_Shapes()) {
        int l_iRooms = 0, l_iOnWay = 0, l_iAsked = 0, l_iFar = 0, l_iThings = 0;
        for (uint32_t l_uSeed = 0; l_uSeed < 200; l_uSeed++) {
            const std::string l_strWho = l_oShape.m_strId + " seed " + std::to_string(l_uSeed);
            const toms::sMaze l_oPlain = l_oMaker.f_Make(l_oShape, l_uSeed);
            toms::sMaze l_oM = l_oPlain, l_oM2 = l_oPlain;
            const toms::sMazeFill l_oF = l_oFiller.f_Fill(l_oM, l_oR, l_vKinds, l_uSeed), l_oF2 = l_oFiller.f_Fill(l_oM2, l_oR, l_vKinds, l_uSeed);
            toms::sMazeStage l_oAs;
            l_oAs.m_strId = "MAZE";
            nlohmann::json l_jStage = l_oMaker.f_ToStage(l_oM, l_oShape, l_oAs), l_jStage2 = l_oMaker.f_ToStage(l_oM2, l_oShape, l_oAs);
            l_oFiller.f_AddTo(l_jStage, l_oF, l_oR, l_uSeed);
            l_oFiller.f_AddTo(l_jStage2, l_oF2, l_oR, l_uSeed);
            CHECK(l_jStage == l_jStage2, l_strWho + ": the same seed, another floor");

            const std::vector<int> l_vSteps = toms::cMazeMaker::f_Steps(l_oPlain, l_oM.m_iStartX, l_oM.m_iStartY), l_vUp = toms::cMazeMaker::f_Steps(l_oPlain, l_oM.m_iUpX, l_oM.m_iUpY);
            const auto l_fnAt = [&](int l_iX, int l_iY) { return (size_t)l_iY * (size_t)l_oM.m_iWidth + (size_t)l_iX; };
            const auto l_fnDetour = [&](int l_iX, int l_iY) { return l_vSteps[l_fnAt(l_iX, l_iY)] + l_vUp[l_fnAt(l_iX, l_iY)] - l_vSteps[l_fnAt(l_oM.m_iUpX, l_oM.m_iUpY)]; };
            // the packs
            int l_iCommon = 0, l_iNear = 0;
            for (size_t l_nI = 0; l_nI < l_oF.m_vPacks.size(); l_nI++) {
                const toms::sMazePack& l_oP = l_oF.m_vPacks[l_nI];
                const bool l_bRunner = l_oP.m_vMonsters[0] == l_oR.m_strRunner;
                CHECK(l_oPlain.m_vRows[(size_t)l_oP.m_iY][(size_t)l_oP.m_iX] == '.', l_strWho + ": a pack on no plain ground");
                CHECK(l_vSteps[l_fnAt(l_oP.m_iX, l_oP.m_iY)] >= l_oR.m_oPacks.m_iFromStart, l_strWho + ": a pack beside the start");
                CHECK(l_oP.m_vMonsters.size() >= 1 && (int)l_oP.m_vMonsters.size() <= l_oR.m_oPacks.m_oSize.m_iHigh, l_strWho + ": a pack's size");
                CHECK((l_oP.m_iElite >= 0) == !l_oP.m_strDrop.empty(), l_strWho + ": an elite, and only it, has a sure drop");
                if (l_oP.m_iElite < 0 && !l_bRunner) { l_iCommon++; l_iNear += l_fnDetour(l_oP.m_iX, l_oP.m_iY) <= 6 ? 1 : 0; }
                if (l_oP.m_iElite >= 0) { l_iAsked++; l_iFar += l_fnDetour(l_oP.m_iX, l_oP.m_iY) >= l_oR.m_oElites.m_iOffWay ? 1 : 0; }
                for (size_t l_nJ = 0; l_nJ < l_nI; l_nJ++)
                    CHECK(std::abs(l_oF.m_vPacks[l_nJ].m_iX - l_oP.m_iX) >= l_oR.m_oPacks.m_iApart || std::abs(l_oF.m_vPacks[l_nJ].m_iY - l_oP.m_iY) >= l_oR.m_oPacks.m_iApart, l_strWho + ": two packs too near");
            }
            CHECK(l_iCommon >= l_oR.m_oPacks.m_oCount.m_iLow && l_iCommon <= l_oR.m_oPacks.m_oCount.m_iHigh, l_strWho + ": " + std::to_string(l_iCommon) + " packs");
            CHECK(l_oF.f_Elites() >= l_oR.m_oElites.m_oCount.m_iLow && l_oF.f_Elites() <= l_oR.m_oElites.m_oCount.m_iHigh, l_strWho + ": " + std::to_string(l_oF.f_Elites()) + " elites");
            l_iOnWay += l_iNear >= l_oR.m_oPacks.m_oOnWay.m_iLow ? 1 : 0;
            // the chests, the treasure room
            const toms::sMazeThing *l_pDoor = nullptr, *l_pKey = nullptr;
            for (const toms::sMazeThing& l_oT : l_oF.m_vThings) {
                if (l_oT.m_strKind == "gate:" + l_oR.m_strRoomKey) l_pDoor = &l_oT;   // name-ok
                if (l_oT.m_strKind == "item:" + l_oR.m_strRoomKey) l_pKey = &l_oT;    // name-ok
            }
            int l_iInside = 0;
            CHECK(l_oF.m_bRoom == (l_pDoor != nullptr) && l_oF.m_bRoom == (l_pKey != nullptr), l_strWho + ": a door, a key and a room go together");
            toms::sMaze l_oShut = l_oM;   // the door shut
            if (l_pDoor) l_oShut.m_vRows[(size_t)l_pDoor->m_iY][(size_t)l_pDoor->m_iX] = '#';
            const std::vector<int> l_vShut = toms::cMazeMaker::f_Steps(l_oShut, l_oM.m_iStartX, l_oM.m_iStartY), l_vFree = toms::cMazeMaker::f_Steps(l_oM, l_oM.m_iStartX, l_oM.m_iStartY);
            CHECK(l_vShut[l_fnAt(l_oM.m_iUpX, l_oM.m_iUpY)] == l_vSteps[l_fnAt(l_oM.m_iUpX, l_oM.m_iUpY)], l_strWho + ": the way up goes through the treasure room");
            if (l_pKey) CHECK(l_vShut[l_fnAt(l_pKey->m_iX, l_pKey->m_iY)] >= 0, l_strWho + ": the key is behind its own door");
            for (const toms::sMazeChest& l_oC : l_oF.m_vChests) {
                CHECK(l_vFree[l_fnAt(l_oC.m_iX, l_oC.m_iY)] >= 0, l_strWho + ": a chest no one can reach");
                if (l_vShut[l_fnAt(l_oC.m_iX, l_oC.m_iY)] < 0) l_iInside++;
                else { l_iAsked++; l_iFar += l_fnDetour(l_oC.m_iX, l_oC.m_iY) >= l_oR.m_oChests.m_iOffWay ? 1 : 0; }
            }
            CHECK(l_oF.m_bRoom ? l_iInside >= 1 && l_iInside <= 3 : l_iInside == 0, l_strWho + ": " + std::to_string(l_iInside) + " chests in the treasure room");
            const int l_iOut = (int)l_oF.m_vChests.size() - l_iInside;
            CHECK(l_iOut >= l_oR.m_oChests.m_oCount.m_iLow && l_iOut <= l_oR.m_oChests.m_oCount.m_iHigh, l_strWho + ": " + std::to_string(l_iOut) + " chests");
            for (size_t l_nT = 0; l_nT < l_vFree.size(); l_nT++)   // the walls untouched but for the room
                CHECK((l_oM.m_vRows[l_nT / (size_t)l_oM.m_iWidth][l_nT % (size_t)l_oM.m_iWidth] != '#') == (l_vFree[l_nT] >= 0), l_strWho + ": open ground no one can reach");
            l_iRooms += l_oF.m_bRoom ? 1 : 0;
            l_iThings += (int)l_oF.m_vThings.size();
            if (l_uSeed % 40 != 0) continue;
            // read back as the game does
            const std::string l_strFile = "maze_filler_test.tmp.json";
            { std::ofstream l_oOut(l_strFile, std::ios::binary); l_oOut << l_jStage.dump(); }
            const sStage l_oS = f_ParseStage(l_strFile, toms::cLocale{});
            std::remove(l_strFile.c_str());
            size_t l_nMonsters = 0;
            for (const sEntity& l_oE : l_oS.m_vEntities) {
                if (l_oE.m_strKind.rfind("monster:", 0) != 0) continue;   // name-ok
                const toms::sMazePack* l_pP = nullptr;
                for (const toms::sMazePack& l_oP : l_oF.m_vPacks) if (l_oP.m_iX == l_oE.m_iX && l_oP.m_iY == l_oE.m_iY) l_pP = &l_oP;
                CHECK(l_pP && l_pP->m_vMonsters[0] == l_oE.m_strId && l_oE.m_vParty.size() + 1 == l_pP->m_vMonsters.size() && l_oE.m_strBehavior == l_pP->m_strBehavior,
                      l_strWho + ": a pack read back otherwise");
                CHECK(l_pP && l_oE.m_jElite.is_object() == (l_pP->m_iElite >= 0), l_strWho + ": an elite read back otherwise");
                l_nMonsters++;
            }
            CHECK(l_nMonsters == l_oF.m_vPacks.size(), l_strWho + ": " + std::to_string(l_nMonsters) + " packs in the file");
            CHECK(l_oS.m_iJoinSteps == l_oR.m_iJoinSteps && l_oS.m_iJoinMax == l_oR.m_iJoinMax, l_strWho + ": \"join\"");
            toms::cChestBook l_oBook;
            l_oBook.f_SetFloor(l_oS.m_strId, l_oS.m_jChests);
            CHECK(l_oBook.f_OnFloor(l_oS.m_strId).size() == l_oF.m_vChests.size(), l_strWho + ": the chests read back");
            for (const toms::sChestDef* l_pC : l_oBook.f_OnFloor(l_oS.m_strId)) CHECK(l_pC->m_bShown && l_pC->m_vKeys.empty() && l_pC->m_vItems.size() == 1, l_strWho + ": a chest open to all, with one item");
        }
        std::printf("%s: %d of 200 with a treasure room, %d%% with packs enough on the way, %d%% of the elites and chests off it, %d things\n", l_oShape.m_strId.c_str(), l_iRooms, l_iOnWay / 2, l_iFar * 100 / std::max(1, l_iAsked), l_iThings);
        CHECK(l_iRooms >= 60, l_oShape.m_strId + ": a treasure room in about half the mazes: " + std::to_string(l_iRooms));
        CHECK(l_iOnWay >= 190, l_oShape.m_strId + ": packs on the way up: " + std::to_string(l_iOnWay));
        CHECK(l_iFar * 100 >= l_iAsked * 90, l_oShape.m_strId + ": elites and chests off the way: " + std::to_string(l_iFar) + " of " + std::to_string(l_iAsked));
    }
    toms::sMaze l_oNone = l_oMaker.f_Make(l_oMaker.f_Shapes()[0], 1);
    CHECK(l_oFiller.f_Fill(l_oNone, l_oR, {}, 1).m_vPacks.empty(), "no monsters: no packs");
    std::printf(g_iFail ? "maze_filler_test: %d failed\n" : "maze_filler_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
