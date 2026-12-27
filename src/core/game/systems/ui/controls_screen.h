// controls_screen.h -- Settings > Controls (docs/gameplay/46_CONTROLS.md; the owner, 2026-12-26): each action with its keyboard
// keys and its gamepad buttons, one tapped to give it another; the swipe's direction; the arrows on the screen; everything
// back to the default. Over the title or the player menu; by keys, a gamepad or touch.
//
// Made once with the game and handed the bindings (cControls), the settings and the language. It tells the game what
// happened (f_SetOnEvent); the game saves and plays the sound. The window hands it the key that was pressed (f_Key).
#pragma once

#include "game_fwd.h"

#include <functional>
#include <string>
#include <vector>

namespace toms {

enum class eControlsEvent { Changed, Picked, Refused, Closed };

struct sControlsData {
    cControls& m_oControls;
    sGameSettings& m_oSettings;
    cLocale& m_oLocale;
};

class cControlsScreen : private sControlsData {
public:
    using sData = sControlsData;
    explicit cControlsScreen(const sData& l_oD) : sControlsData(l_oD) {}

    void f_SetOnEvent(std::function<void(eControlsEvent)> l_fnOn) { m_fnOn = std::move(l_fnOn); }
    void f_Open();
    void f_Close();
    bool f_IsOpen() const { return m_bOpen; }
    bool f_Capturing() const { return m_bCapture; }        // it waits for a key to give to the marked action
    void f_Key(const std::string& l_strKey);               // that key ("esc": given up)

    void f_Move(int l_iDx, int l_iDy);
    void f_Confirm();
    void f_Back();                                         // the waiting ended, else the screen closed
    // A tap: a cell (row x 2 + 1 for the gamepad's column), the mouse over it, Back. False: not this screen's.
    bool f_Event(const std::string& l_strName, int l_iArg);
    void f_Build(sUiControls& l_oOut) const;

private:
    enum class eRow { Action, Swipe, TouchPad, Reset };
    struct sRow { eRow m_eKind = eRow::Action; int m_iAction = -1; const char* m_pszSection = nullptr; };
    std::vector<sRow> f_Rows() const;
    std::string f_ActionName(int l_iAction) const;
    std::string f_KeysText(int l_iAction, bool l_bPad) const;
    void f_Tell(eControlsEvent l_eE) const { if (m_fnOn) m_fnOn(l_eE); }

    std::function<void(eControlsEvent)> m_fnOn;
    bool m_bOpen = false, m_bCapture = false;
    int m_iRow = 0, m_iCol = 0;
    std::string m_strNote;                                 // what the last change did
};

}  // namespace toms
