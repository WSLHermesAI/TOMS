// player_menu_ui.h -- the player menu's part of the UI state (sUiPlayer, player.rml; docs/gameplay/06): its tabs, the attributes,
// the events, the gear and bag grids with a piece's details, the cards, and Save / Load over it. Made once by cGameUi with the
// same data; it changes nothing.
#pragma once

#include "game_ui_system.h"
#include "weapon_info.h"

namespace toms {

struct sAttrFact;

class cSystemPageUi;

class cPlayerMenuUi : private sGameUiData {
public:
    cPlayerMenuUi(const sGameUiData& l_oD, const cGameUi& l_oUi, const cSystemPageUi& l_oSystem);
    void f_Build(sUiState& l_oU) const;

private:
    void f_Status(sUiPlayer& l_oP) const;
    void f_Attributes(sUiPlayer& l_oP) const;   // Status: the attributes and the points to spend
    std::vector<sAttrFact> f_GuideFacts() const;   // what a point gives beside its effects; the guide's numbers brought up to date
    void f_Events(sUiPlayer& l_oP) const;
    void f_Gear(sUiPlayer& l_oP) const;
    void f_Items(sUiPlayer& l_oP) const;
    void f_Cards(sUiPlayer& l_oP) const;        // the monsters' cards (docs/gameplay/07_GAMEPLAY_PLAN.md §3)
    void f_SaveLoad(sUiSaveLoad& l_oV) const;   // its own screen over the menu (save_load_ui.cpp)

    void f_ItemDetail(sUiPlayer& l_oP, const sItemCell& l_oC) const;
    void f_Compare(sUiPlayer& l_oP, const std::string& l_strId) const;       // a piece against what its slot wears now
    void f_WeaponLines(sUiPlayer& l_oP, const std::string& l_strId) const;   // its level, its combo, every level to come
    void f_WeaponInfo(sUiPlayer& l_oP) const;    // the "Info" popup (docs/gameplay/30 §1c)
    void f_Buttons(sUiPlayer& l_oP, const std::vector<sItemButton>& l_vBs) const;

    const cGameUi& m_oUi;
    const cSystemPageUi& m_oSystem;
    const cWeaponInfo m_oWeaponInfo;
};

}  // namespace toms
