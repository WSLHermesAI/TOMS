// game_node_test.cpp -- game_node.h: the game's nodes, their life and their resources (docs/project/14_GAME_NODES.md).
// Made-up nodes and resources, no game. Exits 0 on success.
#include "game_node.h"
#include "resource.h"

#include <cstdio>
#include <memory>
#include <string>
#include <vector>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

namespace {

class cTestRes : public toms::res::cResource {
protected:
    bool f_Load(toms::res::cResourceManager&, std::string&) override { return true; }
};

// A node that loads one resource and writes what happened
class cTestNode : public toms::cGameNode {
public:
    cTestNode(const std::string& l_strName, toms::eNodeKeep l_eKeep, std::vector<std::string>& l_vLog)
        : cGameNode(l_strName, l_eKeep), m_pLog(&l_vLog) {}
    std::weak_ptr<cTestRes> m_wpRes;
    int m_iUpdated = 0;

protected:
    void f_OnLoad() override {
        auto l_spR = std::make_shared<cTestRes>();
        m_wpRes = l_spR;
        f_Hold(l_spR);
        m_pLog->push_back("load " + f_Name());
    }
    void f_OnUnload() override { m_pLog->push_back("unload " + f_Name()); }
    void f_OnEnter() override { m_pLog->push_back("enter " + f_Name()); }
    void f_OnLeave() override { m_pLog->push_back("leave " + f_Name()); }
    void f_OnUpdate(int l_iDtMs) override { m_iUpdated += l_iDtMs; }

private:
    std::vector<std::string>* m_pLog;
};

}  // namespace

int main() {
    using toms::eNodeKeep;
    std::vector<std::string> l_vLog;
    auto l_upRoot = std::make_unique<cTestNode>("game", eNodeKeep::Keep, l_vLog);
    cTestNode& l_oMain = l_upRoot->f_Add(std::make_unique<cTestNode>("main", eNodeKeep::Discard, l_vLog));
    cTestNode& l_oStage = l_upRoot->f_Add(std::make_unique<cTestNode>("stage", eNodeKeep::Keep, l_vLog));
    cTestNode& l_oBattle = l_oStage.f_Add(std::make_unique<cTestNode>("battle", eNodeKeep::Keep, l_vLog));
    cTestNode& l_oMenu = l_oStage.f_Add(std::make_unique<cTestNode>("menu", eNodeKeep::Discard, l_vLog));
    toms::cNodeTree l_oTree(std::move(l_upRoot));
    int l_iReleases = 0;
    l_oTree.f_SetOnRelease([&] { l_iReleases++; });

    CHECK(l_oTree.f_Find("battle") == &l_oBattle && l_oBattle.f_Path() == "game/stage/battle", "found by name, its path");

    // the main screen: the root opens with it, each loads once
    l_oTree.f_Switch(l_oMain);
    CHECK(l_oMain.f_Active() && l_oTree.f_Root().f_Active() && !l_oStage.f_Active(), "main open, the game under it");
    CHECK(l_oMain.f_HeldCount() == 1 && !l_oMain.m_wpRes.expired(), "main holds its resource");
    CHECK(l_vLog.size() == 4 && l_vLog[0] == "load game" && l_vLog[3] == "enter main", "loaded before it is entered, parents first");

    // a climb: main (Discard) lets its resource go; the stage opens
    const std::weak_ptr<cTestRes> l_wpMainRes = l_oMain.m_wpRes;
    l_oTree.f_Switch(l_oStage);
    CHECK(!l_oMain.f_Active() && !l_oMain.f_Loaded() && l_wpMainRes.expired(), "main left: its resource gone");
    CHECK(l_iReleases == 1, "the game told to free what nobody holds");
    CHECK(l_oStage.f_Active() && !l_oBattle.f_Active(), "the stage open, no battle yet");

    // a battle on the floor: the stage stays open under it
    l_oTree.f_Open(l_oBattle);
    CHECK(l_oStage.f_Active() && l_oBattle.f_Active(), "battle a child of the stage: both active");
    l_oTree.f_Update(16);
    CHECK(l_oStage.m_iUpdated == 16 && l_oBattle.m_iUpdated == 16 && l_oMain.m_iUpdated == 0, "the active nodes updated");
    const std::weak_ptr<cTestRes> l_wpBattleRes = l_oBattle.m_wpRes;
    l_oTree.f_Close(l_oBattle);
    CHECK(!l_oBattle.f_Active() && l_oBattle.f_Loaded() && !l_wpBattleRes.expired(), "battle (Keep) left: its resource kept");
    CHECK(l_iReleases == 1, "nothing let go: no release");
    size_t l_nLoads = 0;
    l_oTree.f_Open(l_oBattle);
    for (const std::string& l_strL : l_vLog) l_nLoads += l_strL == "load battle" ? 1 : 0;
    CHECK(l_nLoads == 1, "the next battle: not loaded again");

    // an overlay beside the battle: siblings both open
    l_oTree.f_Open(l_oMenu);
    const std::vector<std::string> l_vPaths = l_oTree.f_ActivePaths();
    CHECK(l_vPaths.size() == 2 && l_vPaths[0] == "game/stage/battle" && l_vPaths[1] == "game/stage/menu", "two open: battle and menu");

    // home again: the stage's line closes, children first; the Keep stage keeps its resource
    l_vLog.clear();
    l_oTree.f_Switch(l_oMain);
    CHECK(!l_oStage.f_Active() && !l_oBattle.f_Active() && !l_oMenu.f_Active() && l_oMain.f_Active(), "only main open");
    CHECK(l_vLog.size() >= 4 && l_vLog[0] == "leave battle" && l_vLog[1] == "leave menu" && l_vLog[2] == "unload menu" && l_vLog[3] == "leave stage",
          "children leave before their parent; the Discard menu unloads");
    CHECK(l_oStage.f_Loaded() && !l_oStage.m_wpRes.expired(), "the stage (Keep) still loaded");
    CHECK(l_oMain.f_Loaded() && l_oMain.f_HeldCount() == 1, "main loaded again");

    // the game asks a Keep node to let go (a new floor, low memory)
    CHECK(l_oStage.f_Unload() && !l_oStage.f_Loaded() && l_oStage.m_wpRes.expired(), "unloaded on request");

    std::printf(g_iFail ? "game_node_test: %d failed\n" : "game_node_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
