// maze_maker_test.cpp -- maze_maker.h: 1,000 mazes of each shape in data/dungeon.json, each checked against every rule
// (docs/gameplay/38_DUNGEON_TOWER.md §3), the same seed giving the same maze, and a maze read back as a stage file.
// Runs in assets/ (it reads data/dungeon.json). Exits 0 on success.
#include "maze_maker.h"
#include "stage.h"

#include <json.hpp>

#include <chrono>
#include <cstdio>
#include <fstream>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); if (++g_iFail > 20) return 1; } } while (0)

int main() {
    std::ifstream l_oIn("data/dungeon.json", std::ios::binary);
    const nlohmann::json l_jData = nlohmann::json::parse(l_oIn, nullptr, false);
    toms::cMazeMaker l_oMaker;
    CHECK(l_oMaker.f_Load(l_jData) && l_oMaker.f_Shapes().size() == 3, "data/dungeon.json has its three shapes");
    if (g_iFail) return 1;
    const toms::sMazeRules& l_oRules = l_oMaker.f_Rules();

    uint64_t l_u64Sum = 1469598103934665603ull;   // every maze's tiles: the same on every machine (checked below)
    for (const toms::sMazeShape& l_oShape : l_oMaker.f_Shapes()) {
        int l_iTries = 0, l_iLeast = 1 << 30, l_iMost = 0;
        const auto l_oT0 = std::chrono::steady_clock::now();
        for (uint32_t l_uSeed = 0; l_uSeed < 1000; l_uSeed++) {
            const toms::sMaze l_oM = l_oMaker.f_Make(l_oShape, l_uSeed);
            const std::string l_strWho = l_oShape.m_strId + " seed " + std::to_string(l_uSeed) + ": ";
            CHECK(l_oM.m_bOk, l_strWho + "none of " + std::to_string(l_oM.m_iTries) + " kept the rules (" + l_oM.m_strWhy + ")");
            if (!l_oM.m_bOk) continue;
            const std::vector<int> l_vSteps = toms::cMazeMaker::f_Steps(l_oM, l_oM.m_iStartX, l_oM.m_iStartY);
            int l_iOpen = 0, l_iLost = 0, l_iUp = 0, l_iDown = 0, l_iStart = 0;
            bool l_bEdge = true;
            for (int l_iY = 0; l_iY < l_oM.m_iHeight; l_iY++)
                for (int l_iX = 0; l_iX < l_oM.m_iWidth; l_iX++) {
                    const char l_cC = l_oM.m_vRows[(size_t)l_iY][(size_t)l_iX];
                    l_u64Sum = (l_u64Sum ^ (unsigned char)l_cC) * 1099511628211ull;
                    if (l_cC == '#') continue;
                    l_iOpen++;
                    if (l_vSteps[(size_t)l_iY * (size_t)l_oM.m_iWidth + (size_t)l_iX] < 0) l_iLost++;
                    l_iUp += l_cC == 'U'; l_iDown += l_cC == 'D'; l_iStart += l_cC == '@';
                    if (l_iX < 2 || l_iY < 2 || l_iX >= l_oM.m_iWidth - 2 || l_iY >= l_oM.m_iHeight - 2) l_bEdge = false;
                }
            CHECK(l_iLost == 0, l_strWho + std::to_string(l_iLost) + " open tiles cannot be walked to");
            CHECK(l_iUp == 1 && l_iDown == 1 && l_iStart == 1, l_strWho + "one way up, one way back, one start");
            CHECK(l_bEdge, l_strWho + "rock all round the map");
            const float l_fOpen = (float)l_iOpen / (float)(l_oM.m_iWidth * l_oM.m_iHeight);
            CHECK(l_iOpen == l_oM.m_iOpen && l_fOpen >= l_oRules.m_fOpenMin && l_fOpen <= l_oRules.m_fOpenMax, l_strWho + std::to_string(l_fOpen) + " open");
            const int l_iSteps = l_vSteps[(size_t)l_oM.m_iUpY * (size_t)l_oM.m_iWidth + (size_t)l_oM.m_iUpX];
            CHECK(l_iSteps >= l_oRules.m_iMinSteps - 1, l_strWho + "the way up is " + std::to_string(l_iSteps) + " steps away");   // (he starts one step off the stair)
            for (int l_iK = 0; l_iK < 9; l_iK++) CHECK(l_oM.f_Open(l_oM.m_iUpX + l_iK % 3 - 1, l_oM.m_iUpY + l_iK / 3 - 1), l_strWho + "open round the way up");
            l_iTries += l_oM.m_iTries; l_iLeast = std::min(l_iLeast, l_iSteps); l_iMost = std::max(l_iMost, l_iSteps);
        }
        const double l_dMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - l_oT0).count();
        std::printf("%s: 1000 mazes, %.2f made for each, %d to %d steps to the way up, %.2f ms each\n", l_oShape.m_strId.c_str(), l_iTries / 1000.0, l_iLeast, l_iMost, l_dMs / 1000.0);
        CHECK(l_oMaker.f_Make(l_oShape, 77).m_vRows == l_oMaker.f_Make(l_oShape, 77).m_vRows, l_oShape.m_strId + ": the same seed, the same maze");
        CHECK(l_oMaker.f_Make(l_oShape, 77).m_vRows != l_oMaker.f_Make(l_oShape, 78).m_vRows, l_oShape.m_strId + ": another seed, another maze");
    }
    std::printf("all mazes' sum: %016llx\n", (unsigned long long)l_u64Sum);   // to compare by hand between platforms

    // a shape that cannot keep the rules says so, and does not hang
    toms::sMazeShape l_oBad = l_oMaker.f_Shapes()[0];
    l_oBad.m_oRooms = {1, 1};
    const toms::sMaze l_oNone = l_oMaker.f_Make(l_oBad, 1);
    CHECK(!l_oNone.m_bOk && !l_oNone.m_strWhy.empty() && l_oNone.m_iTries == l_oRules.m_iTries, "one room only: no maze, and why");

    // as a stage file, read as any floor
    const toms::sMazeShape& l_oCave = *l_oMaker.f_Find("caves");
    const toms::sMaze l_oM = l_oMaker.f_Make(l_oCave, 4);
    toms::sMazeStage l_oStage;
    l_oStage.m_strId = "MAZE"; l_oStage.m_strUp = "F02"; l_oStage.m_bTest = true;
    const std::string l_strFile = "maze_maker_test.tmp.json";
    { std::ofstream l_oOut(l_strFile, std::ios::binary); l_oOut << l_oMaker.f_ToStage(l_oM, l_oCave, l_oStage).dump(); }
    toms::cLocale l_oLocale;
    const sStage l_oSt = f_ParseStage(l_strFile, l_oLocale);
    std::remove(l_strFile.c_str());
    CHECK(l_oSt.m_strId == "MAZE" && l_oSt.m_vTiles == l_oM.m_vRows && l_oSt.m_strUp == "F02" && l_oSt.m_strDown.empty(), "the stage: its tiles and stairs");
    CHECK(l_oSt.m_iStartX == l_oM.m_iStartX && l_oSt.m_iStartY == l_oM.m_iStartY && l_oSt.m_strTheme == "cave", "the stage: its start and look");
    CHECK(l_oSt.m_fCameraYaw == 45.0f && l_oSt.m_bSmoothWalls && l_oSt.f_EightWay() && l_oSt.m_bTest, "the stage: its view");

    std::printf(g_iFail ? "maze_maker_test: %d failed\n" : "maze_maker_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
