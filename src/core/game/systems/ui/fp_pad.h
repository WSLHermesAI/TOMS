// fp_pad.h -- the first-person view's arrows on the screen (docs/gameplay/29 §1), an object of its own (the owner,
// 2026-12-07: "FpPad should be a class, not all [made] in game.h"; docs/project/12 §8).
//
// Six buttons in a cross at the screen's bottom right: four steps (forward, back, a step aside left / right) and, in the
// cross's top corners, two quarter turns (as Q and E sit beside W). A press moves him at once; a step arrow held down
// keeps walking as a held key does (phones, the owner 2026-12-05); the button pressed last (or whose key was pressed)
// lights gold a moment, and a held one stays gold. Size: stage3d.json "firstPerson" "pad" ("size"; "phoneSize").
//
// Made once with the game. The game hands it the look (f_LoadLook) and, with each press and draw, the screen
// (sFpPadScreen). It never moves the hero itself: a press tells the game through its events (f_SetOnStep, f_SetOnTurn);
// the game walks or turns him, and asks it each frame which step arrow is held (f_HeldDir).
#pragma once

#include "render_iface.h"   // sQuad, cIRenderer

#include <functional>
#include "json_fwd.h"
#include <string>
#include <vector>

namespace toms {

// stage3d.json "firstPerson" "pad": the buttons' size in design pixels (a missing value keeps these)
struct sFpPadLook {
    float m_fSize = 64.0f;
    float m_fPhoneSize = 120.0f;   // a finger's size on a phone
};

// The screen the buttons sit on this frame (the game fills it)
struct sFpPadScreen {
    float m_fWidth = 0.0f, m_fHeight = 0.0f;
    bool m_bPhone = false;
    bool m_bTurns = true;   // first person: the two turns too
};

// One button: its square; a step (dx, dy) or a turn (-1 left, +1 right); its keymap action (toms::walk_action)
struct sFpPadButton { float m_fX, m_fY, m_fS; int m_iDx, m_iDy, m_iTurn; const char* m_pszAction; };

class cFpPad {
public:
    static constexpr float m_fMinSize = 24.0f;
    static constexpr int m_iLightMs = 160;                 // how long a pressed button stays gold

    // ---- data in
    void f_LoadLook(const nlohmann::json& l_jPad);        // stage3d.json "firstPerson" "pad"
    const sFpPadLook& f_Look() const { return m_oLook; }
    // ---- events out
    void f_SetOnStep(std::function<void(int, int)> l_fnOn) { m_fnStep = std::move(l_fnOn); }   // a step arrow pressed: dx, dy
    void f_SetOnTurn(std::function<void(int)> l_fnOn) { m_fnTurn = std::move(l_fnOn); }       // a turn pressed: -1 / +1

    std::vector<sFpPadButton> f_Buttons(const sFpPadScreen& l_oScr) const;   // four steps, then two turns
    // A press on the screen: on a button, its event and its light (true: it took the press)
    bool f_Press(const sFpPadScreen& l_oScr, float l_fPx, float l_fPy);
    void f_Release() { m_iHeld = -1; }                    // let go: a held step arrow stops
    // The step arrow held down: its way (dx, dy), or 0, 0 (the game adds it to the held keys)
    void f_HeldDir(int& l_iDx, int& l_iDy) const;
    void f_LightAction(const sFpPadScreen& l_oScr, const std::string& l_strAction);   // its key was pressed: light its button
    void f_Reset() { m_iLit = -1; m_iLitMs = 0; m_iHeld = -1; }   // the view switched
    void f_Update(int l_iDtMs);                           // the light's time
    int f_Lit() const { return m_iLitMs > 0 ? m_iLit : -1; }
    int f_Held() const { return m_iHeld; }

    // The squares to draw (f_Draw sends them to the renderer)
    void f_Build(const sFpPadScreen& l_oScr, std::vector<sQuad>& l_vOut) const;
    void f_Draw(cIRenderer* l_pRen, const sFpPadScreen& l_oScr);

private:
    sFpPadLook m_oLook;
    int m_iLit = -1, m_iLitMs = 0;
    int m_iHeld = -1, m_iHeldDx = 0, m_iHeldDy = 0;      // the step arrow a finger (or the mouse) holds down (-1: none)
    std::function<void(int, int)> m_fnStep;
    std::function<void(int)> m_fnTurn;
    std::vector<sQuad> m_vQuads;                          // f_Draw's, kept between frames
};

}  // namespace toms
