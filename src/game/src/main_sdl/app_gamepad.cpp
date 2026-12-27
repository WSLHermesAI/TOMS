// app_gamepad.cpp -- see app.h: the first gamepad connected, its buttons and sticks as keys (docs/gameplay/46_CONTROLS.md).
// It may come and go while the game runs. The buttons by their place (SDL's "south" is padA), whatever is printed on them.
#include "app.h"

#include <cmath>

namespace toms::next {

void f_ReadGamepad(sApp& l_oApp, sInputState& l_oIn) {
    l_oIn.m_fStickLX = l_oIn.m_fStickLY = l_oIn.m_fStickRX = l_oIn.m_fStickRY = 0.0f;
    if (l_oApp.m_pGamepad && !SDL_GamepadConnected(l_oApp.m_pGamepad)) {
        SDL_CloseGamepad(l_oApp.m_pGamepad);
        l_oApp.m_pGamepad = nullptr;
    }
    if (!l_oApp.m_pGamepad && SDL_WasInit(SDL_INIT_GAMEPAD) && SDL_HasGamepad()) {
        int l_iN = 0;
        SDL_JoystickID* l_pIds = SDL_GetGamepads(&l_iN);
        for (int l_iI = 0; l_pIds && l_iI < l_iN && !l_oApp.m_pGamepad; l_iI++) l_oApp.m_pGamepad = SDL_OpenGamepad(l_pIds[l_iI]);
        SDL_free(l_pIds);
        if (l_oApp.m_pGamepad) SDL_Log("[gamepad] %s", SDL_GetGamepadName(l_oApp.m_pGamepad));
    }
    SDL_Gamepad* l_pPad = l_oApp.m_pGamepad;
    auto l_fnSet = [&](eKey l_eK, bool l_bDown) { l_oIn.m_arrDown[(size_t)l_eK] = l_bDown; };
    static const struct { eKey m_eKey; SDL_GamepadButton m_eButton; } l_arrButtons[] = {
        {eKey::PadA, SDL_GAMEPAD_BUTTON_SOUTH}, {eKey::PadB, SDL_GAMEPAD_BUTTON_EAST}, {eKey::PadX, SDL_GAMEPAD_BUTTON_WEST}, {eKey::PadY, SDL_GAMEPAD_BUTTON_NORTH},
        {eKey::PadL1, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER}, {eKey::PadR1, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER},
        {eKey::PadL3, SDL_GAMEPAD_BUTTON_LEFT_STICK}, {eKey::PadR3, SDL_GAMEPAD_BUTTON_RIGHT_STICK},
        {eKey::PadSelect, SDL_GAMEPAD_BUTTON_BACK}, {eKey::PadStart, SDL_GAMEPAD_BUTTON_START}};
    for (const auto& l_oB : l_arrButtons) l_fnSet(l_oB.m_eKey, l_pPad && SDL_GetGamepadButton(l_pPad, l_oB.m_eButton));
    auto l_fnAxis = [&](SDL_GamepadAxis l_eA) { return l_pPad ? (float)SDL_GetGamepadAxis(l_pPad, l_eA) / 32767.0f : 0.0f; };
    l_oIn.m_fStickLX = l_fnAxis(SDL_GAMEPAD_AXIS_LEFTX);
    l_oIn.m_fStickLY = l_fnAxis(SDL_GAMEPAD_AXIS_LEFTY);
    l_oIn.m_fStickRX = l_fnAxis(SDL_GAMEPAD_AXIS_RIGHTX);
    l_oIn.m_fStickRY = l_fnAxis(SDL_GAMEPAD_AXIS_RIGHTY);
    l_fnSet(eKey::PadL2, l_fnAxis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 0.5f);
    l_fnSet(eKey::PadR2, l_fnAxis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 0.5f);
    auto l_fnCross = [&](SDL_GamepadButton l_eB) { return l_pPad && SDL_GetGamepadButton(l_pPad, l_eB); };
    const float l_fOn = 0.5f;   // the left stick is the cross too
    l_fnSet(eKey::PadUp, l_fnCross(SDL_GAMEPAD_BUTTON_DPAD_UP) || l_oIn.m_fStickLY < -l_fOn);
    l_fnSet(eKey::PadDown, l_fnCross(SDL_GAMEPAD_BUTTON_DPAD_DOWN) || l_oIn.m_fStickLY > l_fOn);
    l_fnSet(eKey::PadLeft, l_fnCross(SDL_GAMEPAD_BUTTON_DPAD_LEFT) || l_oIn.m_fStickLX < -l_fOn);
    l_fnSet(eKey::PadRight, l_fnCross(SDL_GAMEPAD_BUTTON_DPAD_RIGHT) || l_oIn.m_fStickLX > l_fOn);
    l_fnSet(eKey::PadRsLeft, l_oIn.m_fStickRX < -0.6f);
    l_fnSet(eKey::PadRsRight, l_oIn.m_fStickRX > 0.6f);
}

}  // namespace toms::next
