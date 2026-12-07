// battle_node_test.cpp -- battle_node.h: a fight as a node (docs/project/14_GAME_NODES.md). No game, no files: it keeps
// its state and art between fights, lets the art go when it is unloaded, and asks for a missing particle file once.
#include "battle_node.h"
#include "resource.h"

#include <cstdio>
#include <memory>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    using namespace toms;
    cNodeTree l_oTree(std::make_unique<cGameNode>("game", eNodeKeep::Keep));                               // name-ok
    cGameNode& l_oStage = l_oTree.f_Root().f_Add(std::make_unique<cGameNode>("stage", eNodeKeep::Keep));   // name-ok
    cBattleNode& l_oBattle = l_oStage.f_Add(std::make_unique<cBattleNode>());
    CHECK(l_oBattle.f_Keep() == eNodeKeep::Keep && l_oBattle.f_Path() == "game/stage/battle", "a Keep node under the stage");

    // a fight: the stage opens under it; its state is its own
    l_oTree.f_Open(l_oBattle);
    CHECK(l_oStage.f_Active() && l_oBattle.f_Active(), "the battle open, the stage under it");
    l_oBattle.f_State().m_bActive = true;
    l_oBattle.f_State().m_iClockMs = 1234;

    // its art: a missing particle file is asked for once, again after a retry
    res::cResourceManager l_oRm;
    CHECK(!l_oBattle.f_LoadFx(l_oRm, "fx/none.particle") && !l_oBattle.f_Fx(), "a missing file: no particles");   // name-ok
    const size_t l_nCached = l_oRm.size();
    l_oBattle.f_LoadFx(l_oRm, "fx/none.particle");                                                              // name-ok
    CHECK(l_oRm.size() == l_nCached, "not asked for again");
    auto l_spBackdrop = std::make_shared<res::cAnimRes>();
    std::weak_ptr<res::cAnimRes> l_wpBackdrop = l_spBackdrop;
    l_oBattle.f_SetBackdrop(l_spBackdrop);
    l_spBackdrop.reset();
    CHECK(!l_wpBackdrop.expired(), "the backdrop held by the node");

    // the fight ends: a Keep node keeps its state and its art for the next one
    l_oTree.f_Close(l_oBattle);
    CHECK(!l_oBattle.f_Active() && l_oStage.f_Active(), "closed; the floor still open");
    CHECK(l_oBattle.f_State().m_iClockMs == 1234 && !l_wpBackdrop.expired(), "its state and art kept");

    // the game asks it to let go (a new floor, low memory): the art goes
    l_oBattle.f_Unload();
    CHECK(l_wpBackdrop.expired() && !l_oBattle.f_Backdrop(), "the backdrop let go");
    l_oBattle.f_RetryFx();
    l_oBattle.f_LoadFx(l_oRm, "fx/none.particle");   // name-ok
    CHECK(!l_oBattle.f_Fx(), "still missing, asked again after a retry");

    std::printf(g_iFail ? "battle_node_test: %d failed\n" : "battle_node_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
