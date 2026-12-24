// graphics_options.h -- Settings > Graphics (the owner, 2026-12-03: "add all performance options in [the] graphics
// option[s] (title scene setting also), so I can test [them]; make [the] phone default resolution 720x1280 / 1280x720";
// docs/engine/27_GRAPHICS_OPTIONS.md). Pure functions (graphics_options_test.cpp).
//
// Each option is a choice index into its own list, or -1 = "auto": the device's default (a phone's or a desktop's).
// The settings file keeps only the options the player chose (GameSettings::m_arrGfx).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace toms::gfx {

enum eOption : int {
    g_iRes3D = 0,     // the 3D view's resolution: its short side (the screen's, 1080, 720, 540)
    g_iLighting,      // full / simple (no normal maps, no reflections)
    g_iStairLights,   // the stairs' point lights on the walking floor: 3, 1, 0
    g_iFrameRate,     // the screen's (vsync), 60, 30
    g_iFog,           // smooth / simple (one value a tile)
    g_iShadows,       // the moon's shadows: on / off (phones and the web have none)
    g_iEdges,         // smooth edges: 4, 2 samples a pixel, none (docs/engine/30)
    g_iCount
};

inline constexpr int g_arrRes3D[4] = {0, 1080, 720, 540};   // 0: the screen's own
inline constexpr int g_arrStairLights[3] = {3, 1, 0};
inline constexpr int g_arrFrameRate[3] = {0, 60, 30};        // 0: as fast as the screen shows (vsync)

inline constexpr int g_arrEdges[3] = {4, 2, 0};

inline int f_ChoiceCount(int l_iOption) {
    switch (l_iOption) {
        case g_iRes3D: return 4;
        case g_iStairLights: return 3;
        case g_iFrameRate: return 3;
        case g_iEdges: return 3;
        case g_iLighting: case g_iFog: case g_iShadows: return 2;   // 0 full / smooth / on, 1 simple / simple / off
        default: return 1;
    }
}

// The device's default choice. A phone: 720p 3D, simple lighting, one stair light, simple fog (no shadows anyway).
inline int f_DefaultChoice(int l_iOption, bool l_bPhone) {
    switch (l_iOption) {
        case g_iRes3D: return l_bPhone ? 2 : 0;
        case g_iLighting: return l_bPhone ? 1 : 0;
        case g_iStairLights: return l_bPhone ? 1 : 0;
        case g_iFrameRate: return 0;
        case g_iFog: return l_bPhone ? 1 : 0;
        case g_iShadows: return 0;
        case g_iEdges: return l_bPhone ? 1 : 0;
        default: return 0;
    }
}

// The choice in use: the chosen one, or the device's (-1 or out of range).
inline int f_Choice(int l_iOption, int l_iChosen, bool l_bPhone) {
    return l_iChosen >= 0 && l_iChosen < f_ChoiceCount(l_iOption) ? l_iChosen : f_DefaultChoice(l_iOption, l_bPhone);
}

// Activating a row: the next choice, round through "auto": auto -> the first -> ... -> the last -> auto.
inline int f_Next(int l_iOption, int l_iChosen) {
    if (l_iChosen < 0) return 0;
    return l_iChosen + 1 < f_ChoiceCount(l_iOption) ? l_iChosen + 1 : -1;
}

// What the choices mean, resolved.
struct sResolved {
    int m_iRes3DShort = 0;       // the 3D view's short side in pixels (0: the screen's own)
    bool m_bSimpleLight = false;
    int m_iStairLights = 3;
    int m_iFps = 0;              // 0: the screen's
    bool m_bSimpleFog = false;
    bool m_bShadows = true;
    int m_iEdgeSamples = 4;      // 0: none
};

inline sResolved f_Resolve(const int* l_pChosen, bool l_bPhone) {
    auto l_fnC = [&](int l_iO) { return f_Choice(l_iO, l_pChosen ? l_pChosen[l_iO] : -1, l_bPhone); };
    sResolved l_oR;
    l_oR.m_iRes3DShort = g_arrRes3D[l_fnC(g_iRes3D)];
    l_oR.m_bSimpleLight = l_fnC(g_iLighting) == 1;
    l_oR.m_iStairLights = g_arrStairLights[l_fnC(g_iStairLights)];
    l_oR.m_iFps = g_arrFrameRate[l_fnC(g_iFrameRate)];
    l_oR.m_bSimpleFog = l_fnC(g_iFog) == 1;
    l_oR.m_bShadows = l_fnC(g_iShadows) == 0;
    l_oR.m_iEdgeSamples = g_arrEdges[l_fnC(g_iEdges)];
    return l_oR;
}

// The 3D view's picture for a screen of w x h: its short side l_iShort (0, or a screen no bigger: the screen's own
// size), the same shape. 1280 x 720 or 720 x 1280 at 720 on a 2400 x 1080 phone.
inline void f_Target3D(uint32_t l_uW, uint32_t l_uH, int l_iShort, uint32_t& l_uOutW, uint32_t& l_uOutH) {
    l_uOutW = l_uW;
    l_uOutH = l_uH;
    const uint32_t l_uScreenShort = std::min(l_uW, l_uH);
    if (l_iShort <= 0 || l_uScreenShort == 0 || (uint32_t)l_iShort >= l_uScreenShort) return;
    const double l_dK = (double)l_iShort / (double)l_uScreenShort;
    l_uOutW = std::max<uint32_t>(1, (uint32_t)std::lround(l_uW * l_dK));
    l_uOutH = std::max<uint32_t>(1, (uint32_t)std::lround(l_uH * l_dK));
}

}  // namespace toms::gfx
