// touch_play_ui.h -- each weapon's own play and a move's play (touch_play.h; docs/gameplay/15 §3.3, 16 §3, §6), drawn over the
// battle as plain boxes (battle.rcss .tp). Made once by cGameUi with the same data; it changes nothing.
#pragma once

#include "game_ui_system.h"

namespace toms {

class cTouchPlayUi : private sGameUiData {
public:
    explicit cTouchPlayUi(const sGameUiData& l_oD) : sGameUiData(l_oD) {}
    void f_Draw(sUiBattle& l_oB) const;   // the play on now, into l_oB.m_vTouch

private:
    struct sPen;   // adds the boxes (touch_play_ui.cpp)
    void f_PullRelease(const cTouchPlay& l_oP, sPen& l_oPen, const sUiBattle& l_oB) const;
    void f_Free(const cTouchPlay& l_oP, sPen& l_oPen) const;
    void f_Swipe(const cTouchPlay& l_oP, sPen& l_oPen) const;
    void f_Recall(const cTouchPlay& l_oP, sPen& l_oPen) const;
    void f_Chain(const cTouchPlay& l_oP, sPen& l_oPen) const;
    void f_Circles(const cTouchPlay& l_oP, sPen& l_oPen) const;
    void f_Shape(const cTouchPlay& l_oP, sPen& l_oPen) const;
    void f_Spin(const cTouchPlay& l_oP, sPen& l_oPen) const;
    void f_HintBar(const cTouchPlay& l_oP, sPen& l_oPen) const;
    void f_Mash(const cTouchPlay& l_oP, sPen& l_oPen) const;
};

}  // namespace toms
