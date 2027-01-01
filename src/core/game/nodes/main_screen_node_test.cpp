// main_screen_node_test.cpp -- main_screen_node.h: the main screen as a node (docs/project/14_GAME_NODES.md; docs/gameplay/27
// §6). Made-up chapters, no game: its panels, "challenge it?", what it asks the game for, what it shows. Exits 0 on success.
#include "main_screen_node.h"
#include "ui_names.h"
#include "res_keys.h"

#include <cstdio>
#include <set>
#include <string>
#include <vector>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    using namespace toms;
    sTowerRunRules l_oRules;
    sTowerStory l_oSt;
    l_oSt.m_strId = "story";   // name-ok: made-up data
    sTowerChapter l_oC1; l_oC1.m_strId = "ch1"; l_oC1.m_strFloorsOf = "ch1";                            // name-ok
    sTowerChapter l_oC2; l_oC2.m_strId = "ch2"; l_oC2.m_strFloorsOf = "ch2"; l_oC2.m_strAfter = "ch1";   // name-ok
    l_oSt.m_vChapters = {l_oC1, l_oC2};
    l_oRules.m_vStories.push_back(l_oSt);
    std::set<std::string> l_setCleared;

    sMainFrame l_oF;
    l_oF.m_pRules = &l_oRules;
    l_oF.m_fnTr = [](const char* l_pszKey) { return std::string(l_pszKey); };
    l_oF.m_fnFloors = [](const std::string&) { return std::vector<std::string>{"F01", "F05"}; };   // name-ok
    l_oF.m_fnCleared = [&](const std::string& l_strId) { return l_setCleared.count(l_strId) > 0; };
    l_oF.m_fnOpen = [&](const sTowerChapter& l_oC) { return l_oC.m_strAfter.empty() || l_setCleared.count(l_oC.m_strAfter) > 0; };
    l_oF.m_fnChapterName = [](const sTowerChapter& l_oC) { return l_oC.m_strId; };
    l_oF.m_iHp = 30; l_oF.m_iMaxHp = 60;

    cMainScreenNode l_oMain;
    std::vector<sMainAction> l_vA;
    l_oMain.f_SetOnAction([&](const sMainAction& l_oA) { l_vA.push_back(l_oA); });
    CHECK(!l_oMain.f_Event(ui::g_pszMainClimb, 0, l_oF), "closed: no events");
    sUiMain l_oUi;
    l_oMain.f_BuildUi(l_oF, l_oUi);
    CHECK(!l_oUi.m_bHome && !l_oUi.m_bVisible, "closed: not shown");

    toms::cNodeTree l_oTree(std::make_unique<cGameNode>("game", eNodeKeep::Keep));   // name-ok
    cMainScreenNode& l_oNode = l_oTree.f_Root().f_Add(std::make_unique<cMainScreenNode>());
    l_oNode.f_SetOnAction([&](const sMainAction& l_oA) { l_vA.push_back(l_oA); });
    l_oTree.f_Switch(l_oNode);
    l_oNode.f_BuildUi(l_oF, l_oUi);
    CHECK(l_oUi.m_bHome && l_oUi.m_bVisible && l_oUi.m_vTower.size() == 2, "open: the tower's two chapters");
    CHECK(l_oUi.m_vTower[0].m_strState == "locked" && l_oUi.m_vTower[1].m_strState == "next", "the last on top: ch2 locked, ch1 next");   // name-ok
    CHECK(l_oUi.m_fHeroHpPct == 50.0f, "the hero's HP bar");

    // the stories, a story's chapters, a locked chapter, an open one and "challenge it?"
    CHECK(l_oNode.f_Event(ui::g_pszMainClimb, 0, l_oF) && l_oNode.f_Panel() == eMainPanel::Stories, "the stories");
    l_oNode.f_Event(ui::g_pszMainPick, 0, l_oF);
    CHECK(l_oNode.f_Panel() == eMainPanel::Chapters, "a story picked: its chapters");
    l_vA.clear();
    l_oNode.f_Event(ui::g_pszMainPick, 1, l_oF);
    CHECK(l_oNode.f_Confirm().empty() && l_vA.size() == 1 && l_vA[0].m_pszKey == key::g_pszSfxDeny, "ch2 locked: no");
    l_oNode.f_Event(ui::g_pszMainPick, 0, l_oF);
    CHECK(l_oNode.f_Confirm() == "ch1", "ch1: challenge it?");   // name-ok
    l_vA.clear();
    l_oNode.f_Event(ui::g_pszMainClimb, 0, l_oF);
    CHECK(l_vA.empty() && l_oNode.f_Confirm() == "ch1", "while it asks, nothing else");   // name-ok
    l_oNode.f_Event(ui::g_pszMainConfirmYes, 0, l_oF);
    CHECK(l_vA.size() == 1 && l_vA[0].m_eKind == eMainAction::StartClimb && l_vA[0].m_strId == "ch1", "yes: the game starts the climb");   // name-ok

    // the shop and the smith: what the game said is open
    l_vA.clear();
    l_oNode.f_Event(ui::g_pszMainShop, 0, l_oF);
    CHECK(l_vA.size() == 2 && l_vA[0].m_eKind == eMainAction::Notice, "the shop locked: a notice and a sound");
    l_oF.m_bShopOn = true;
    l_vA.clear();
    l_oNode.f_Event(ui::g_pszMainShop, 0, l_oF);
    CHECK(l_vA.size() == 1 && l_vA[0].m_eKind == eMainAction::OpenShop, "the shop open");
    l_oF.m_bSmithOn = true;
    l_oF.m_vSmithRows.resize(2);
    l_oNode.f_Event(ui::g_pszMainSmith, 0, l_oF);
    l_vA.clear();
    l_oNode.f_Event(ui::g_pszMainPick, 1, l_oF);
    CHECK(l_vA.size() == 1 && l_vA[0].m_eKind == eMainAction::Upgrade && l_vA[0].m_iIndex == 1, "the smith's second weapon");
    sUiMain l_oUi2;
    l_oNode.f_BuildUi(l_oF, l_oUi2);
    CHECK(l_oUi2.m_iPanel == 4 && l_oUi2.m_vRows.size() == 2, "the smith's rows shown");

    // their houses still ruins: nothing opens, the game is told which (docs/gameplay/53 §1)
    l_oNode.f_Event(ui::g_pszMainBack, 0, l_oF);
    l_oF.m_fnRuin = [](const std::string&) { return true; };
    for (const char* l_pszPlace : {ui::g_pszMainShop, ui::g_pszMainSmith, ui::g_pszMainVillage}) {
        l_vA.clear();
        l_oNode.f_Event(l_pszPlace, 0, l_oF);
        CHECK(l_vA.size() == 1 && l_vA[0].m_eKind == eMainAction::Ruin && l_vA[0].m_strId == l_pszPlace && l_oNode.f_Panel() == eMainPanel::None, "a ruin opens nothing");
    }
    l_oF.m_fnRuin = nullptr;

    // left (a climb): its panels closed; back again: none open
    l_oTree.f_Close(l_oNode);
    l_oTree.f_Switch(l_oNode);
    CHECK(l_oNode.f_Panel() == eMainPanel::None && l_oNode.f_Confirm().empty(), "entered again: no panel");

    std::printf(g_iFail ? "main_screen_node_test: %d failed\n" : "main_screen_node_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
