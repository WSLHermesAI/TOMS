// stage_node_test.cpp -- stage_node.h: walking a floor as a node (docs/project/14_GAME_NODES.md). No game, no files: one
// floor for both views, kept under a battle and when the main screen is shown; the run's memory of the floors kept.
#include "stage_node.h"
#include "battle_node.h"

#include <cstdio>
#include <memory>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    using namespace toms;
    cNodeTree l_oTree(std::make_unique<cGameNode>("game", eNodeKeep::Keep));                   // name-ok
    cGameNode& l_oMain = l_oTree.f_Root().f_Add(std::make_unique<cGameNode>("main"));          // name-ok
    cStageNode& l_oStage = l_oTree.f_Root().f_Add(std::make_unique<cStageNode>());
    cBattleNode& l_oBattle = l_oStage.f_Add(std::make_unique<cBattleNode>());
    CHECK(l_oStage.f_Keep() == eNodeKeep::Keep && l_oStage.f_Path() == "game/stage", "a Keep node under the game");

    // a floor: its data and what the run remembers of it
    l_oTree.f_Switch(l_oStage);
    l_oStage.f_Floor().m_strId = "F01";                       // name-ok
    l_oStage.f_FogSeen()["F01"] = std::vector<uint8_t>(4, 255);   // name-ok
    l_oStage.f_FogSeenWidths()["F01"] = 2;                    // name-ok
    l_oStage.f_View3D().m_fWallHeight = 2.5f;

    // a battle over it: the floor stays
    l_oTree.f_Open(l_oBattle);
    CHECK(l_oStage.f_Active() && l_oBattle.f_Active() && l_oStage.f_Floor().m_strId == "F01", "the battle over the floor");   // name-ok
    l_oTree.f_Close(l_oBattle);
    CHECK(l_oStage.f_Active() && !l_oBattle.f_Active(), "the battle over: the floor still open");

    // the main screen: the stage closes, its floor and memory kept (Keep)
    l_oTree.f_Switch(l_oMain);
    CHECK(!l_oStage.f_Active() && l_oStage.f_Loaded(), "closed, still loaded");
    CHECK(l_oStage.f_Floor().m_strId == "F01" && l_oStage.f_FogSeen().at("F01").size() == 4 && l_oStage.f_View3D().m_fWallHeight == 2.5f,   // name-ok
          "its floor, its fog and its view settings kept");
    l_oTree.f_Switch(l_oStage);
    CHECK(l_oStage.f_Active() && !l_oMain.f_Active(), "back on the floor");

    std::printf(g_iFail ? "stage_node_test: %d failed\n" : "stage_node_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
