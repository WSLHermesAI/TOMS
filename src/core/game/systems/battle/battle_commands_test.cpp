// battle_commands_test.cpp -- battle_commands.h: the turn, the pages, a gray row's reason, the monster picked. Plain data, no
// game. Exits 0 on success.
#include "battle_commands.h"

#include <cstdio>
#include <string>
#include <vector>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

using namespace toms;

int main() {
    std::vector<int> l_vFoes = {0, 2, 3};
    bool l_bGauge = false;
    std::vector<sCommandChoice> l_vDone;
    std::vector<std::string> l_vWhy;
    cBattleCommands l_oC;
    l_oC.f_SetSource([&](eCommandPage l_eP, const std::string& l_strEl) {
        std::vector<sCommandRow> l_vR;
        auto l_fnAdd = [&](const char* l_pszId, const char* l_pszWhy, bool l_bOpens, eCommandPage l_eOpens, eHeroCommand l_eDo, bool l_bFoe) {
            sCommandRow l_oR;
            l_oR.m_strId = l_pszId; l_oR.m_strWhy = l_pszWhy; l_oR.m_bOpens = l_bOpens; l_oR.m_eOpens = l_eOpens; l_oR.m_eDo = l_eDo; l_oR.m_bAsksFoe = l_bFoe;
            l_vR.push_back(l_oR);
        };
        if (l_eP == eCommandPage::Main) {
            l_fnAdd("attack", "", true, eCommandPage::Attack, eHeroCommand::Attack, false);
            l_fnAdd("defend", "", false, eCommandPage::Main, eHeroCommand::Defend, false);
            l_fnAdd("magic", "", true, eCommandPage::Elements, eHeroCommand::Attack, false);
            l_fnAdd("item", "no potion", true, eCommandPage::Items, eHeroCommand::Attack, false);
        } else if (l_eP == eCommandPage::Attack) {
            l_fnAdd("normal", "", false, eCommandPage::Main, eHeroCommand::Attack, true);
            l_fnAdd("star", l_bGauge ? "" : "gauge 1/3", false, eCommandPage::Main, eHeroCommand::Move, true);
        } else if (l_eP == eCommandPage::Elements) {
            l_fnAdd("thunder", "", true, eCommandPage::Spells, eHeroCommand::Attack, false);
        } else if (l_eP == eCommandPage::Spells) {
            l_fnAdd((l_strEl + "_1").c_str(), "", false, eCommandPage::Main, eHeroCommand::Spell, true);
            l_fnAdd((l_strEl + "_3").c_str(), "", false, eCommandPage::Main, eHeroCommand::Spell, false);
        }
        return l_vR;
    }, [&] { return l_vFoes; });
    l_oC.f_SetOnEvent([&](const sCommandEvent& l_oE) {
        if (l_oE.m_eKind == sCommandEvent::eKind::Chosen) { l_vDone.push_back(l_oE.m_oChoice); l_oC.f_Act(); }
        if (l_oE.m_eKind == sCommandEvent::eKind::Denied) l_vWhy.push_back(l_oE.m_strWhy);
    });

    // not his turn: nothing happens, the monsters are free
    l_oC.f_Reset();
    CHECK(!l_oC.f_HoldsFoes(), "waiting: the monsters may attack");
    l_oC.f_PickMain(0); l_oC.f_PickFoe(0);
    CHECK(l_vDone.empty() && l_oC.f_Turn() == eHeroTurn::Wait, "waiting: no input");

    // attack, a gray move says what is missing, then the plain attack and the monster
    l_oC.f_Open(1);   // (monster 1 has fallen)
    CHECK(l_oC.f_HoldsFoes() && l_oC.f_Choosing(), "choosing: the monsters are held");
    l_oC.f_PickMain(0);
    CHECK(l_oC.f_Page() == eCommandPage::Attack, "Attack opens its page");
    l_oC.f_PickRow(1);
    CHECK(l_vWhy.size() == 1 && l_vWhy[0] == "gauge 1/3" && l_oC.f_Page() == eCommandPage::Attack, "a gray row says why and stays");
    l_oC.f_PickRow(0);
    CHECK(l_oC.f_Page() == eCommandPage::Target && l_oC.f_Foe() == 0, "the monster is asked, one standing is marked");
    l_oC.f_Move(1);
    CHECK(l_oC.f_Foe() == 2, "the mark skips the fallen");
    l_oC.f_Move(-1); l_oC.f_Move(-1);
    CHECK(l_oC.f_Foe() == 3, "the mark goes round");
    l_oC.f_PickFoe(1);
    CHECK(l_vDone.empty(), "a fallen one cannot be picked");
    CHECK(l_oC.f_Back() && l_oC.f_Page() == eCommandPage::Attack, "back to the page before");
    l_oC.f_PickRow(0);
    l_oC.f_Confirm();
    CHECK(l_vDone.size() == 1 && l_vDone[0].m_eDo == eHeroCommand::Attack && l_vDone[0].m_iFoe == 3, "the attack on the marked one");
    CHECK(l_oC.f_Turn() == eHeroTurn::Act && l_oC.f_HoldsFoes(), "acting: the monsters are still held");
    l_oC.f_EndTurn();
    CHECK(!l_oC.f_HoldsFoes(), "the action is over: they may attack");

    // a tap on a monster from the main page: a plain attack on it
    l_oC.f_Open(3);
    l_oC.f_PickFoe(2);
    CHECK(l_vDone.size() == 2 && l_vDone[1].m_eDo == eHeroCommand::Attack && l_vDone[1].m_iFoe == 2, "a tapped monster is attacked at once");

    // a spell on one monster, and one on all of them
    l_oC.f_Open(2);
    l_oC.f_PickMain(2); l_oC.f_PickRow(0);
    CHECK(l_oC.f_Page() == eCommandPage::Spells && l_oC.f_Element() == "thunder", "an element opens its spells");
    l_oC.f_PickRow(1);
    CHECK(l_vDone.size() == 3 && l_vDone[2].m_strId == "thunder_3" && l_vDone[2].m_iFoe == -1, "a spell on all asks no monster");
    l_oC.f_Open(2);
    l_oC.f_PickMain(2); l_oC.f_PickRow(0); l_oC.f_PickRow(0);
    l_oC.f_PickFoe(0);
    CHECK(l_vDone.size() == 4 && l_vDone[3].m_strId == "thunder_1" && l_vDone[3].m_iFoe == 0, "a spell on the monster picked");

    // another command from an open list; a gray command; defend at once
    l_oC.f_Open(0);
    l_oC.f_PickMain(2);
    l_oC.f_PickMain(3);
    CHECK(l_vWhy.size() == 2 && l_vWhy[1] == "no potion" && l_oC.f_Page() == eCommandPage::Main, "no potion: gray, it says so");
    l_oC.f_PickMain(1);
    CHECK(l_vDone.size() == 5 && l_vDone[4].m_eDo == eHeroCommand::Defend, "defend asks nothing");

    // the monsters' cards: a tap marks one (the camera goes to it), the next tap on it picks it
    l_oC.f_Open(0);
    l_oC.f_MarkFoe(2);
    CHECK(l_oC.f_Page() == eCommandPage::Main && l_vDone.size() == 5, "no card before the monster is asked");
    l_oC.f_PickMain(0); l_oC.f_PickRow(0);
    l_oC.f_MarkFoe(2);
    CHECK(l_oC.f_Foe() == 2 && l_oC.f_Page() == eCommandPage::Target && l_vDone.size() == 5, "the first tap only marks it");
    l_oC.f_MarkFoe(1);
    CHECK(l_oC.f_Foe() == 2, "a fallen one's card does nothing");
    l_oC.f_MarkFoe(2);
    CHECK(l_vDone.size() == 6 && l_vDone[5].m_iFoe == 2, "the second tap picks it");

    // one monster left: not asked; the gauge full: the move can be used
    l_vFoes = {2};
    l_bGauge = true;
    l_oC.f_Open(0);
    l_oC.f_PickMain(0); l_oC.f_PickRow(1);
    CHECK(l_vDone.size() == 7 && l_vDone[6].m_eDo == eHeroCommand::Move && l_vDone[6].m_strId == "star" && l_vDone[6].m_iFoe == 2, "one left: the move goes to it");
    l_oC.f_Open(2);
    CHECK(!l_oC.f_Back(), "nothing behind the main page");
    if (g_iFail == 0) std::printf("battle_commands_test: ok\n");
    return g_iFail == 0 ? 0 : 1;
}
