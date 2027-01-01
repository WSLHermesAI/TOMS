// battle_ui.h -- the battle screen's part of the UI state (sUiBattle, battle.rml): the fighters, the attack's panel, the
// cells, the buttons, the magic, the banners and the result. Made once by cGameUi with the same data; it changes nothing.
#pragma once

#include "game_ui_system.h"

namespace toms {

class cTouchPlayUi;

class cBattleUi : private sGameUiData {
public:
    cBattleUi(const sGameUiData& l_oD, const cGameUi& l_oUi, const cTouchPlayUi& l_oTouchUi)
        : sGameUiData(l_oD), m_oUi(l_oUi), m_oTouchUi(l_oTouchUi) {}
    void f_Build(sUiBattle& l_oB) const;

private:
    void f_Foes(sUiBattle& l_oB) const;         // each monster: its name, HP, intent, break, MP
    void f_Popups(sUiBattle& l_oB) const;       // the damage numbers and words over the fighters
    void f_Fight(sUiBattle& l_oB) const;        // while the fight goes on: the parts below
    void f_Combo(sUiBattle& l_oB) const;        // the weapon's charge and its track
    void f_Introduction(sUiBattle& l_oB) const; // a boss's or a special attack's banner
    void f_Cells(sUiBattle& l_oB) const;        // the floor's cells: the hero, the danger
    void f_Buttons(sUiBattle& l_oB) const;      // the gauge, the MP, the command menu, guard, a skill's prompt
    void f_Attack(sUiBattle& l_oB) const;       // the attack's panel: ready, running, recovering
    void f_Magic(sUiBattle& l_oB) const;        // the MP (docs/gameplay/33)
    void f_Defend(sUiBattle& l_oB) const;       // the guard's time left (docs/gameplay/41 §3)
    std::string f_Traits(const sEnemyInst& l_oE) const;   // a monster's card: its specials, slow and heavy, fears magic
    void f_Commands(sUiBattle& l_oB) const;     // the command menu (docs/gameplay/41)
    void f_Moments(sUiBattle& l_oB) const;      // the banner across the screen (docs/gameplay/15 §3.4)
    void f_Result(sUiBattle& l_oB) const;       // the won fight's result (§3.6)
    float f_PopScale(int l_iAgeMs) const;

    const cGameUi& m_oUi;
    const cTouchPlayUi& m_oTouchUi;
};

}  // namespace toms
