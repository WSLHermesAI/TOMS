// system_page_ui.h -- the player menu's System page in the UI state (sUiMenu): its rows, and the page a row opens (Settings,
// Skills, Forge, Village) with its question. Made once by cGameUi with the same data; it changes nothing.
#pragma once

#include "game_ui_system.h"

namespace toms {

class cSystemPageUi : private sGameUiData {
public:
    cSystemPageUi(const sGameUiData& l_oD, const cGameUi& l_oUi) : sGameUiData(l_oD), m_oUi(l_oUi) {}
    void f_Build(sUiMenu& l_oM) const;

private:
    void f_MainRows(sUiMenu& l_oM) const;   // the left list, always there
    void f_Settings(sUiMenu& l_oM) const;
    void f_Skills(sUiMenu& l_oM) const;
    void f_Forge(sUiMenu& l_oM) const;
    void f_Village(sUiMenu& l_oM) const;
    void f_Question(sUiMenu& l_oM) const;   // "change the language?", "give up this climb?", ...
    bool f_RowLit(size_t l_nRow) const;

    const cGameUi& m_oUi;
};

}  // namespace toms
