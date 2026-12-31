// app_input.cpp -- see app.h: the keyboard, the pointer, and a scripted run's keys, clicks, drags and wheel.
#include "app.h"

#include "bgfx_host.h"
#include "bgfx_renderer.h"   // the design canvas inside the window

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
#include <algorithm>
#include <cmath>
#include <iterator>

namespace toms::next {

namespace {

// `pressed`: keys that went down during this frame's events. A key pressed AND released between two
// frames (a quick tap, adb input, some on-screen keyboards) is not down in SDL_GetKeyboardState any
// more, but still counts as down for one frame.
void f_ReadKeyboard(sInputState& l_oIn, const bool* l_pPressed) {
    const bool* l_pSdlKeys = SDL_GetKeyboardState(nullptr);
    bool l_arrKs[SDL_SCANCODE_COUNT];
    for (int l_iI = 0; l_iI < SDL_SCANCODE_COUNT; ++l_iI) l_arrKs[l_iI] = l_pSdlKeys[l_iI] || l_pPressed[l_iI];
    l_arrKs[SDL_SCANCODE_ESCAPE] = l_arrKs[SDL_SCANCODE_ESCAPE] || l_arrKs[SDL_SCANCODE_AC_BACK];   // Android's Back
    auto l_fnSet = [&](eKey l_eK, SDL_Scancode l_eSc) { l_oIn.m_arrDown[(size_t)l_eK] = l_arrKs[l_eSc]; };
    l_fnSet(eKey::Up, SDL_SCANCODE_UP);       l_fnSet(eKey::Down, SDL_SCANCODE_DOWN);
    l_fnSet(eKey::Left, SDL_SCANCODE_LEFT);   l_fnSet(eKey::Right, SDL_SCANCODE_RIGHT);
    l_fnSet(eKey::W, SDL_SCANCODE_W); l_fnSet(eKey::A, SDL_SCANCODE_A); l_fnSet(eKey::S, SDL_SCANCODE_S); l_fnSet(eKey::D, SDL_SCANCODE_D);
    l_oIn.m_arrDown[(size_t)eKey::Enter] = l_arrKs[SDL_SCANCODE_RETURN] || l_arrKs[SDL_SCANCODE_KP_ENTER];
    l_fnSet(eKey::Space, SDL_SCANCODE_SPACE); l_fnSet(eKey::Escape, SDL_SCANCODE_ESCAPE); l_fnSet(eKey::Tab, SDL_SCANCODE_TAB);
    l_fnSet(eKey::F1, SDL_SCANCODE_F1); l_fnSet(eKey::F2, SDL_SCANCODE_F2); l_fnSet(eKey::F3, SDL_SCANCODE_F3); l_fnSet(eKey::F4, SDL_SCANCODE_F4);
    l_fnSet(eKey::F5, SDL_SCANCODE_F5); l_fnSet(eKey::F7, SDL_SCANCODE_F7); l_fnSet(eKey::F8, SDL_SCANCODE_F8); l_fnSet(eKey::F9, SDL_SCANCODE_F9);
    l_fnSet(eKey::Pause, SDL_SCANCODE_PAUSE);
    l_oIn.m_arrDown[(size_t)eKey::Ctrl] = l_arrKs[SDL_SCANCODE_LCTRL] || l_arrKs[SDL_SCANCODE_RCTRL];
    l_oIn.m_arrDown[(size_t)eKey::Plus] = l_arrKs[SDL_SCANCODE_EQUALS] || l_arrKs[SDL_SCANCODE_KP_PLUS];   // the = / + key
    l_oIn.m_arrDown[(size_t)eKey::Minus] = l_arrKs[SDL_SCANCODE_MINUS] || l_arrKs[SDL_SCANCODE_KP_MINUS];
    l_fnSet(eKey::F, SDL_SCANCODE_F); l_fnSet(eKey::G, SDL_SCANCODE_G); l_fnSet(eKey::H, SDL_SCANCODE_H);
    l_fnSet(eKey::I, SDL_SCANCODE_I); l_fnSet(eKey::B, SDL_SCANCODE_B);
    l_fnSet(eKey::C, SDL_SCANCODE_C); l_fnSet(eKey::Q, SDL_SCANCODE_Q); l_fnSet(eKey::E, SDL_SCANCODE_E);
    l_fnSet(eKey::J, SDL_SCANCODE_J); l_fnSet(eKey::K, SDL_SCANCODE_K); l_fnSet(eKey::L, SDL_SCANCODE_L); l_fnSet(eKey::M, SDL_SCANCODE_M); l_fnSet(eKey::N, SDL_SCANCODE_N); l_fnSet(eKey::O, SDL_SCANCODE_O); l_fnSet(eKey::P, SDL_SCANCODE_P);
    l_fnSet(eKey::R, SDL_SCANCODE_R); l_fnSet(eKey::T, SDL_SCANCODE_T); l_fnSet(eKey::U, SDL_SCANCODE_U); l_fnSet(eKey::V, SDL_SCANCODE_V); l_fnSet(eKey::X, SDL_SCANCODE_X); l_fnSet(eKey::Y, SDL_SCANCODE_Y); l_fnSet(eKey::Z, SDL_SCANCODE_Z);
    l_oIn.m_arrDown[(size_t)eKey::Shift] = l_arrKs[SDL_SCANCODE_LSHIFT] || l_arrKs[SDL_SCANCODE_RSHIFT];
    l_fnSet(eKey::Backspace, SDL_SCANCODE_BACKSPACE);
    const SDL_Scancode l_arrNums[9] = {SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3, SDL_SCANCODE_4, SDL_SCANCODE_5,
                                  SDL_SCANCODE_6, SDL_SCANCODE_7, SDL_SCANCODE_8, SDL_SCANCODE_9};
    for (int l_iI = 0; l_iI < 9; ++l_iI) l_oIn.m_arrDown[(size_t)eKey::Num1 + l_iI] = l_arrKs[l_arrNums[l_iI]];
    const SDL_Scancode l_arrKp[9] = {SDL_SCANCODE_KP_1, SDL_SCANCODE_KP_2, SDL_SCANCODE_KP_3, SDL_SCANCODE_KP_4, SDL_SCANCODE_KP_5,
                                SDL_SCANCODE_KP_6, SDL_SCANCODE_KP_7, SDL_SCANCODE_KP_8, SDL_SCANCODE_KP_9};
    for (int l_iI = 0; l_iI < 9; ++l_iI) l_oIn.m_arrDown[(size_t)eKey::Kp1 + l_iI] = l_arrKs[l_arrKp[l_iI]];
}

}  // namespace

void f_AppInput(sApp& l_oApp, int& l_iPw, int& l_iPh) {
    const sArgs& l_oArgs = l_oApp.m_oArgs;
    sInputState& l_oIn = l_oApp.m_oIn;
    f_ReadKeyboard(l_oIn, l_oApp.m_arrPressedKeys);
    f_ReadGamepad(l_oApp, l_oIn);
    std::fill(std::begin(l_oApp.m_arrPressedKeys), std::end(l_oApp.m_arrPressedKeys), false);
    for (const auto& l_oP : l_oArgs.m_vPresses)                       // scripted presses (tests)
        if (l_oApp.m_iFrameNo >= l_oP.m_iFrame && l_oApp.m_iFrameNo < l_oP.m_iFrame + 2) l_oIn.m_arrDown[(size_t)l_oP.m_eKey] = true;

    float l_fMx = 0, l_fMy = 0;
    const SDL_MouseButtonFlags l_uButtons = SDL_GetMouseState(&l_fMx, &l_fMy);
    if (l_oApp.m_iFrameNo == l_oArgs.m_iResizeFrame) SDL_SetWindowSize(l_oApp.m_pWindow, l_oArgs.m_iResizeW, l_oArgs.m_iResizeH);   // --resize (tests)
    int l_iWw = 1, l_iWh = 1;
    l_iPw = l_iPh = 1;
    SDL_GetWindowSize(l_oApp.m_pWindow, &l_iWw, &l_iWh);
    SDL_GetWindowSizeInPixels(l_oApp.m_pWindow, &l_iPw, &l_iPh);
    // Keep bgfx's backbuffer equal to the real drawable size even if a resize event was missed.
    if (l_iPw > 0 && l_iPh > 0 && (l_iPw != l_oApp.m_iBackW || l_iPh != l_oApp.m_iBackH)) {
        f_BgfxHostReset((uint32_t)l_iPw, (uint32_t)l_iPh);
        l_oApp.m_iBackW = l_iPw; l_oApp.m_iBackH = l_iPh;
    }
#ifdef __EMSCRIPTEN__
    // SDL sizes the canvas by its exact CSS size (411.43 on many phones) but reports whole points (411). A phone sends more than
    // one event as it turns: the second one moves the canvas a pixel away from the backbuffer with no size change to see here, and
    // WebGPU then refuses every frame (colour and depth differ in size): a black screen (2026-12-24). So the canvas is put back.
    EM_ASM({
        const l_oC = Module['canvas'];
        if (l_oC.width !== $0) l_oC.width = $0;
        if (l_oC.height !== $1) l_oC.height = $1;
    }, l_oApp.m_iBackW, l_oApp.m_iBackH);
#endif
    l_oIn.m_fMouseX = l_fMx * (float)l_iPw / (float)(l_iWw > 0 ? l_iWw : 1);   // window points -> pixels (HiDPI)
    l_oIn.m_fMouseY = l_fMy * (float)l_iPh / (float)(l_iWh > 0 ? l_iWh : 1);
    // A press that went down during the events counts even if it is already up again (a quick tap).
    // A touch moves the pointer and presses at once, but the UI (like a mouse) expects the pointer to
    // hover before it presses: then this frame only hovers, and the press follows next frame.
    bool l_bLeft = (l_uButtons & SDL_BUTTON_LMASK) != 0 || l_oApp.m_bPressedLeft;
    if (l_oApp.m_bPressQueued) { l_bLeft = true; l_oApp.m_bPressQueued = false; }
    else if (l_oApp.m_bPressedLeft && (l_fMx != l_oApp.m_fLastMx || l_fMy != l_oApp.m_fLastMy)) { l_bLeft = false; l_oApp.m_bPressQueued = true; }
    l_oApp.m_bPressedLeft = false;
    l_oApp.m_fLastMx = l_fMx; l_oApp.m_fLastMy = l_fMy;
    l_oIn.m_bMouseLeft   = l_bLeft;
    l_oIn.m_bMouseRight  = (l_uButtons & SDL_BUTTON_RMASK) != 0;
    l_oIn.m_bMouseMiddle = (l_uButtons & SDL_BUTTON_MMASK) != 0;
#if defined(__EMSCRIPTEN__) || defined(__ANDROID__)
    l_oIn.m_bHasMouse = true;   // touch arrives as mouse events; there is no "mouse focus" on a phone
#else
    l_oIn.m_bHasMouse = (SDL_GetWindowFlags(l_oApp.m_pWindow) & SDL_WINDOW_MOUSE_FOCUS) != 0;
#endif
    if (l_oArgs.m_iFixedDtMs > 0) {   // a scripted test run: only the scripted keys and clicks count
        l_oIn = sInputState{};
        for (const auto& l_oP : l_oArgs.m_vPresses)
            if (l_oApp.m_iFrameNo >= l_oP.m_iFrame && l_oApp.m_iFrameNo < l_oP.m_iFrame + 2) l_oIn.m_arrDown[(size_t)l_oP.m_eKey] = true;
    }
    f_ReadTilt(l_oApp, l_oIn);
    for (const auto& l_oC : l_oArgs.m_vClicks) {                      // scripted clicks (tests)
        const int l_iD = l_oApp.m_iFrameNo - l_oC.m_iFrame;                 // hover 2 frames, press 2, release, stay
        if (l_iD < -2 || l_iD > 4) continue;
        const auto l_oVp = cBgfxRenderer::f_ComputeAspectFitViewport((uint32_t)l_iPw, (uint32_t)l_iPh,
                                                               cBgfxRenderer::m_uDesignW, cBgfxRenderer::m_uDesignH);
        l_oIn.m_fMouseX = l_oVp.m_fX + l_oC.m_fX * l_oVp.m_fWidth / (float)cBgfxRenderer::m_uDesignW;
        l_oIn.m_fMouseY = l_oVp.m_fY + l_oC.m_fY * l_oVp.m_fHeight / (float)cBgfxRenderer::m_uDesignH;
        l_oIn.m_bMouseLeft = (l_iD == 0 || l_iD == 1);
        l_oIn.m_bHasMouse = true;
    }

    for (const auto& l_oD : l_oArgs.m_vDrags) {                       // scripted drags (tests): hover 2 frames, press, move, let go
        const int l_iF = l_oApp.m_iFrameNo - l_oD.m_iFrame, l_iN = std::max(1, l_oD.m_iFrames);
        if (l_iF < -2 || l_iF > l_iN + 1) continue;
        const float l_fK = std::clamp((float)l_iF / (float)l_iN, 0.0f, 1.0f);
        const auto l_oVp = cBgfxRenderer::f_ComputeAspectFitViewport((uint32_t)l_iPw, (uint32_t)l_iPh,
                                                               cBgfxRenderer::m_uDesignW, cBgfxRenderer::m_uDesignH);
        const float l_fAng = l_oD.m_fY1 * 6.2831853f * l_fK;   // a circle: this far round (screen y down: + is clockwise)
        const float l_fPx = l_oD.m_bCircle ? l_oD.m_fX0 + l_oD.m_fX1 * std::cos(l_fAng) : l_oD.m_fX0 + (l_oD.m_fX1 - l_oD.m_fX0) * l_fK;
        const float l_fPy = l_oD.m_bCircle ? l_oD.m_fY0 + l_oD.m_fX1 * std::sin(l_fAng) : l_oD.m_fY0 + (l_oD.m_fY1 - l_oD.m_fY0) * l_fK;
        l_oIn.m_fMouseX = l_oVp.m_fX + l_fPx * l_oVp.m_fWidth / (float)cBgfxRenderer::m_uDesignW;
        l_oIn.m_fMouseY = l_oVp.m_fY + l_fPy * l_oVp.m_fHeight / (float)cBgfxRenderer::m_uDesignH;
        l_oIn.m_bMouseLeft = l_iF >= 0 && l_iF <= l_iN;
        l_oIn.m_bHasMouse = true;
    }
    for (const auto& l_oW : l_oArgs.m_vWheels) {                      // scripted wheel (tests): hover 2 frames, then turn it
        const int l_iD = l_oApp.m_iFrameNo - l_oW.m_iFrame;
        if (l_iD < -2 || l_iD > 0) continue;
        const auto l_oVp = cBgfxRenderer::f_ComputeAspectFitViewport((uint32_t)l_iPw, (uint32_t)l_iPh,
                                                               cBgfxRenderer::m_uDesignW, cBgfxRenderer::m_uDesignH);
        l_oIn.m_fMouseX = l_oVp.m_fX + l_oW.m_fX * l_oVp.m_fWidth / (float)cBgfxRenderer::m_uDesignW;
        l_oIn.m_fMouseY = l_oVp.m_fY + l_oW.m_fY * l_oVp.m_fHeight / (float)cBgfxRenderer::m_uDesignH;
        l_oIn.m_bHasMouse = true;
        if (l_iD == 0) l_oIn.m_fWheel = l_oW.m_fDelta;
    }

}

}  // namespace toms::next
