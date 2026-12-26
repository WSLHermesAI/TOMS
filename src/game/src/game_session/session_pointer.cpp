// session_pointer.cpp -- see game_session.h: the mouse or a finger, given to the UI, a list's drag, the battle or the map.
#include "game_session.h"

#include "bgfx_renderer.h"
#include "game.h"
#include "rml_ui.h"
#include "ui_names.h"

#include <RmlUi/Core.h>

#include <algorithm>
#include <cmath>
#include <imgui.h>

namespace toms::next {

namespace {

struct sListDrag {   // a press on a scrollable list, which may become a drag (Session::f_Frame)
    Rml::ObserverPtr<Rml::Element> m_oList;
    float m_fFromY = 0.0f, m_fFromScroll = 0.0f;
    bool m_bMoved = false;
};
sListDrag g_oListDrag;

}  // namespace

// ---- update: the pointer ----------------------------------------------------------------------------------------------
// The UI first (design space). A press that lands on no UI element -- the HUD is pointer-events: none except its
// buttons -- goes on to the map (Game::f_HandleTouch).
void cGameSession::f_ReadPointer(const sInputState& l_oIn) {
    cGame& l_oG = *m_upGame;
    Rml::Context* l_pCtx = m_upRml->f_Context();
    float l_fBx = 0, l_fBy = 0;
    const bool l_bOnGame = l_oIn.m_bHasMouse && m_pRenderer->f_DeviceToDesign(l_oIn.m_fMouseX, l_oIn.m_fMouseY, l_fBx, l_fBy);
    if (l_bOnGame) l_pCtx->ProcessMouseMove((int)l_fBx, (int)l_fBy, 0);
    f_PointerToBattle(l_oIn, l_bOnGame, l_fBx, l_fBy);
    f_DragList(l_oIn, l_bOnGame, l_fBy);
    // A won battle waiting for "(press any key or click anywhere)": any mouse button, anywhere in the window (the
    // canvas, the bands beside it where the 3D stage is), goes on at once, before the UI sees the press; the UI
    // gets neither that press nor its release, so letting go clicks nothing on the screen that comes next (the
    // owner 2026-11-11: a click on the screen left it waiting).
    const bool l_bAnyButton = l_oIn.m_bMouseLeft || l_oIn.m_bMouseRight || l_oIn.m_bMouseMiddle;
    if (l_bAnyButton && !m_bAnyButtonWasDown && l_oG.f_CombatWon()) {
        l_oG.f_DismissVictory();
        m_bSwallowPress = true;
    }
    m_bAnyButtonWasDown = l_bAnyButton;
    if (m_bSwallowPress) {
        if (!l_bAnyButton) m_bSwallowPress = false;
    } else if (l_oIn.m_bMouseLeft && !m_bMouseWasDown && m_bDebugUi && ImGui::GetIO().WantCaptureMouse) {
        m_bMousePressFree = false;   // on an ImGui window (F1, Debug: gameplay): neither the UI nor the floor gets it
    } else if (l_oIn.m_bMouseLeft && !m_bMouseWasDown) {
        const bool l_bFree = l_pCtx->ProcessMouseButtonDown(0, 0);
        m_bMousePressFree = l_bFree && l_bOnGame && !l_oG.f_FileGateOn();
        if (m_bMousePressFree) l_oG.f_HandleTouch(l_fBx, l_fBy, 0);
    } else if (!l_oIn.m_bMouseLeft && m_bMouseWasDown) {
        l_pCtx->ProcessMouseButtonUp(0, 0);
        if (m_bMousePressFree) l_oG.f_HandleTouch(l_fBx, l_fBy, 2);
        m_bMousePressFree = false;
    }
    if (l_oIn.m_fWheel != 0) { l_pCtx->ProcessMouseWheel(-l_oIn.m_fWheel, 0); l_oG.f_SceneWheel(l_oIn.m_fWheel); }
    m_bMouseWasDown = l_oIn.m_bMouseLeft;
}

// The battle's own plays read the pointer themselves (touch_play.h), but not a press on a button
void cGameSession::f_PointerToBattle(const sInputState& l_oIn, bool l_bOnGame, float l_fBx, float l_fBy) {
    cGame& l_oG = *m_upGame;
    if (l_bOnGame) {
        int l_iPhase = l_oIn.m_bMouseLeft ? (m_bMouseWasDown ? 1 : 0) : (m_bMouseWasDown ? 2 : -1);
        if (l_iPhase == 0 && !l_oG.f_FreePlayRunning())   // (a free mode's "anywhere" means a button too: 17 §5)
            for (Rml::Element* l_pE = m_upRml->f_Context()->GetHoverElement(); l_pE; l_pE = l_pE->GetParentNode())
                if (l_pE->IsClassSet(toms::ui::g_pszBtn)) { l_iPhase = -1; break; }
        if (l_iPhase >= 0 && !l_oG.f_FileGateOn()) l_oG.f_BattlePointer(l_iPhase, l_fBx, l_fBy);
        if (l_iPhase >= 0) { m_fLastBx = l_fBx; m_fLastBy = l_fBy; }
    } else if (l_oIn.m_bHasMouse && m_bMouseWasDown && !l_oG.f_FileGateOn()) {
        // a drag that left the game's picture (the bars beside it): its moves and its release still reach the battle,
        // at the last point inside, so a swipe let go out there is not lost (the owner, 2026-12-03)
        l_oG.f_BattlePointer(l_oIn.m_bMouseLeft ? 1 : 2, m_fLastBx, m_fLastBy);
    }
}

// A list follows a drag (RmlUi scrolls by the wheel and the scrollbar only; a finger has neither; 17 I4). A press on a
// scrollable list may become a drag; once it moved, the list follows and the press is no click on a row.
void cGameSession::f_DragList(const sInputState& l_oIn, bool l_bOnGame, float l_fBy) {
    Rml::Context* l_pCtx = m_upRml->f_Context();
    if (l_oIn.m_bMouseLeft && !m_bMouseWasDown) {
        g_oListDrag = sListDrag{};
        Rml::Element* l_pHover = l_bOnGame ? l_pCtx->GetHoverElement() : nullptr;
        bool l_bOnBar = false;
        for (Rml::Element* l_pE = l_pHover; l_pE; l_pE = l_pE->GetParentNode()) l_bOnBar = l_bOnBar || l_pE->GetTagName().rfind("scrollbar", 0) == 0;
        if (Rml::Element* l_pList = l_pHover && !l_bOnBar ? l_pHover->GetClosestScrollableContainer() : nullptr) {
            g_oListDrag.m_oList = l_pList->GetObserverPtr();
            g_oListDrag.m_fFromY = l_fBy;
            g_oListDrag.m_fFromScroll = l_pList->GetScrollTop();
        }
    } else if (l_oIn.m_bMouseLeft && g_oListDrag.m_oList && l_bOnGame) {
        const float l_fDy = l_fBy - g_oListDrag.m_fFromY;
        if (std::fabs(l_fDy) >= 10.0f) g_oListDrag.m_bMoved = true;
        if (g_oListDrag.m_bMoved) g_oListDrag.m_oList->SetScrollTop(g_oListDrag.m_fFromScroll - l_fDy);
    } else if (!l_oIn.m_bMouseLeft && m_bMouseWasDown && g_oListDrag.m_bMoved) {
        l_pCtx->ProcessMouseMove(-10000, -10000, 0);   // off everything, so letting go clicks nothing
    }
}

}  // namespace toms::next
