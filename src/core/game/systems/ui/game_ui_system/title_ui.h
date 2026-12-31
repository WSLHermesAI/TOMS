// title_ui.h -- the title's part of the UI state (sUiTitle, title.rml): its menu, the Continue list, the Settings. Made once by
// cGameUi with the same data; it changes nothing.
#pragma once

#include "game_ui_system.h"

namespace toms {

class cTitleUi : private sGameUiData {
public:
    cTitleUi(const sGameUiData& l_oD, const cGameUi& l_oUi) : sGameUiData(l_oD), m_oUi(l_oUi) {}
    void f_Build(sUiTitle& l_oT) const;

private:
    void f_Continue(sUiTitle& l_oT) const;   // the save slots
    void f_Song(sUiTitle& l_oT) const;       // the menu's last row, "download the song?" (docs/gameplay/52)
    void f_Settings(sUiTitle& l_oT) const;   // language, art style, graphics quality, graphics

    const cGameUi& m_oUi;
};

}  // namespace toms
