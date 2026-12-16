// screens_ui.h -- the smaller screens' parts of the UI state: the walk's HUD, stairs, Stage Select, a reward event, dialogue, the
// store, the ending. Made once by cGameUi with the same data; it changes nothing.
#pragma once

#include "game_ui_system.h"

namespace toms {

class cScreensUi : private sGameUiData {
public:
    cScreensUi(const sGameUiData& l_oD, const cGameUi& l_oUi) : sGameUiData(l_oD), m_oUi(l_oUi) {}
    void f_Ending(sUiEnding& l_oE) const;
    void f_Hud(sUiHud& l_oH) const;
    void f_Stairs(sUiStairs& l_oS) const;
    void f_StageSelect(sUiStageSelect& l_oS) const;
    void f_MiniGame(sUiMiniGame& l_oM) const;   // a reward event (docs/gameplay/07 phase 6)
    void f_Dialogue(sUiDialogue& l_oD) const;
    void f_Store(sUiStore& l_oS) const;

private:
    void f_NamePlates(sUiHud& l_oH) const;      // over the bosses and roamers
    const cGameUi& m_oUi;
};

}  // namespace toms
