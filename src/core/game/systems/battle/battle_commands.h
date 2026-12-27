// battle_commands.h -- the battle's command menu (docs/gameplay/41; the owner, 2026-12-24): when the hero is ready he picks
// Attack, Defend, Magic or Item, then what the command asks for (a move, a spell, a potion, the monster).
//
// Whose turn it is, which page is open and what is marked, as pure logic: no drawing, no fight. The battle makes it once,
// hands it the pages' rows (f_SetSource) and answers its events (f_SetOnEvent): it does the chosen action, then says so
// with f_Act() (the action runs) and f_EndTurn() (it is over). The owner's rules:
//   - time goes on while he chooses (the monsters' bars fill), but no monster attacks until his command is finished:
//     f_HoldsFoes() (Q259);
//   - a row that cannot be used stays gray, and picking it says what is missing (Q261);
//   - one monster left: nothing to choose, the attack starts at once (Q262).
#pragma once

#include <functional>
#include <string>
#include <vector>

namespace toms {

enum class eHeroTurn { Wait, Choose, Act };   // recovering or under attack; the menu is open; his action runs
enum class eCommandPage { Main, Attack, Elements, Spells, Items, Target };
enum class eHeroCommand { Attack, Ultimate, Move, Ability, Spell, Item, Defend };

struct sCommandRow {
    std::string m_strId;               // the move, the element, the spell, the item
    std::string m_strLabel, m_strSub;
    std::string m_strWhy;              // not usable: gray, and picking it says this ("" = usable)
    bool m_bOpens = false;             // it opens m_eOpens; else it is m_eDo
    eCommandPage m_eOpens = eCommandPage::Main;
    eHeroCommand m_eDo = eHeroCommand::Attack;
    bool m_bAsksFoe = false;           // it needs a monster
};

struct sCommandChoice {
    eHeroCommand m_eDo = eHeroCommand::Attack;
    std::string m_strId;
    int m_iFoe = -1;                   // the monster picked; -1: none asked
};

struct sCommandEvent {
    enum class eKind { Moved, Opened, Back, FoeMarked, Denied, Chosen } m_eKind = eKind::Moved;
    std::string m_strWhy;              // Denied: what is missing
    int m_iFoe = -1;                   // FoeMarked
    sCommandChoice m_oChoice;          // Chosen
};

class cBattleCommands {
public:
    using tRows = std::function<std::vector<sCommandRow>(eCommandPage, const std::string& l_strElement)>;
    using tFoes = std::function<std::vector<int>()>;   // the monsters standing, by index
    using tOnEvent = std::function<void(const sCommandEvent&)>;
    void f_SetSource(tRows l_fnRows, tFoes l_fnFoes) { m_fnRows = std::move(l_fnRows); m_fnFoes = std::move(l_fnFoes); }
    void f_SetOnEvent(tOnEvent l_fnOnEvent) { m_fnOnEvent = std::move(l_fnOnEvent); }

    // ---- the turn ----
    void f_Reset();                    // a new fight
    void f_Open(int l_iFoe);           // the hero is ready: the menu, its last command marked; l_iFoe: the last target
    void f_Act();                      // the chosen action has started: the menu closes
    void f_EndTurn();                  // ...and is over: the monsters may attack
    eHeroTurn f_Turn() const { return m_eTurn; }
    bool f_Choosing() const { return m_eTurn == eHeroTurn::Choose; }
    bool f_HoldsFoes() const { return m_eTurn != eHeroTurn::Wait; }

    // ---- what is shown ----
    eCommandPage f_Page() const { return m_ePage; }
    std::vector<sCommandRow> f_Rows(eCommandPage l_ePage) const;
    int f_Main() const { return m_iMain; }             // the command marked on the main page
    int f_Row() const { return m_iRow; }               // the row marked in the open list
    int f_Foe() const { return m_iFoe; }               // the monster marked
    const std::string& f_Element() const { return m_strElement; }

    // ---- the player's input (nothing unless choosing) ----
    void f_PickMain(int l_iRow);       // one of the four, from any page
    void f_PickRow(int l_iRow);        // a row of the open list
    void f_PickFoe(int l_iFoe);        // a monster: the picked action's target; before that, a plain attack on it
    void f_MarkFoe(int l_iFoe);        // its card: marked first (the camera goes to it), picked when tapped again
    void f_Move(int l_iDir);           // the mark, up / down (the monsters: left / right)
    void f_Confirm();
    bool f_Back();                     // false: already on the main page

private:
    void f_Send(const sCommandEvent& l_oE) const { if (m_fnOnEvent) m_fnOnEvent(l_oE); }
    void f_Use(const sCommandRow& l_oR);
    void f_Choose(const sCommandRow& l_oR, int l_iFoe);
    void f_OpenPage(eCommandPage l_ePage);

    tRows m_fnRows;
    tFoes m_fnFoes;
    tOnEvent m_fnOnEvent;
    eHeroTurn m_eTurn = eHeroTurn::Wait;
    eCommandPage m_ePage = eCommandPage::Main;
    int m_iMain = 0, m_iRow = 0, m_iFoe = 0;
    std::string m_strElement;
    sCommandRow m_oPending;                             // it asked for a monster
    eCommandPage m_eBefore = eCommandPage::Main;        // the page before the monsters
};

}  // namespace toms
