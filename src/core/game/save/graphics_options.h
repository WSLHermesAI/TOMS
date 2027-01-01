// graphics_options.h -- Settings > Graphics (the owner, 2026-12-03: "add all performance options in [the] graphics
// option[s] (title scene setting also), so I can test [them]; make [the] phone default resolution 720x1280 / 1280x720";
// docs/engine/27_GRAPHICS_OPTIONS.md). Pure functions (graphics_options_test.cpp).
//
// Each option is a choice index into its own list, or -1 = "auto": the device's default (a phone's or a desktop's).
// The settings file keeps only the options the player chose (GameSettings::m_arrGfx).
#pragma once
#include "canvas.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace toms::gfx {

#if defined(__EMSCRIPTEN__)
inline constexpr bool g_bWeb = true;     // the browser: some effects start smaller
#else
inline constexpr bool g_bWeb = false;
#endif

// Whether the graphics card is strong enough for the realistic look by itself: the host says it once, before the game's first
// picture (video_memory.h f_StrongCard). Measured 2027-01-01 at 1920 x 1080: 2.6 ms a picture on an RTX 4070, about 100 ms on a
// card built into the processor. On a weak one Auto and High leave it off; the player can still switch it on by hand.
inline bool g_bStrongCard = true;

enum eOption : int {
    g_iRes3D = 0,     // the 3D view's resolution: its short side (the screen's, 1080, 720, 540)
    g_iLighting,      // full / simple (no normal maps, no reflections)
    g_iStairLights,   // the point lights of the stairs on the walking floor, of the lamps in the town: 3, 1, 0
    g_iFrameRate,     // the screen's (vsync), 60, 30
    g_iFog,           // smooth / simple (one value a tile)
    g_iShadows,       // the moon's shadows: on / off (native phones have none; the web since 2026-12-28)
    g_iEdges,         // smooth edges: 4, 2 samples a pixel, none (docs/engine/30)
    g_iHdr,           // bright (HDR) light, finished once for the whole picture: on / off (docs/gameplay/39 §9.3; the town)
    g_iGlow,          // the glow round bright things: full, half, none (needs the bright light)
    g_iHaze,          // the air's haze far away: on / off
    g_iShade,         // the contact shading where things meet: on / off (needs the bright light)
    g_iSunShadows,    // the sun's shadows: sharp (three areas) / simple (one); needs the shadows
    g_iGrass,         // the meadow's grass: thick, thin, few, none (docs/gameplay/39 §9.9; the town)
    g_iRealArt,       // the realistic look where a place or a fighter has one: on / off (docs/engine/34; the PC's only)
    g_iReflections,   // wet ground and water show the scene: on / off (needs the bright light)
    g_iShafts,        // the light in the air, fires' glow: on / off (needs the bright light)
    g_iTextSize,      // the UI's text: normal, large, extra large (docs/gameplay/12 §4.3)
    g_iCount
};

inline constexpr int g_arrRes3D[4] = {0, 1080, 720, 540};   // 0: the screen's own
inline constexpr int g_arrStairLights[3] = {3, 1, 0};
inline constexpr int g_arrFrameRate[3] = {0, 60, 30};        // 0: as fast as the screen shows (vsync)

inline constexpr int g_arrEdges[3] = {4, 2, 0};
inline constexpr float g_arrGrass[4] = {1.0f, 0.45f, 0.2f, 0.0f};   // of the meadow's tufts
inline constexpr float g_arrTextScale[3] = {1.0f, 1.15f, 1.3f};   // x the .rcss files' dp

inline int f_ChoiceCount(int l_iOption) {
    switch (l_iOption) {
        case g_iRes3D: case g_iGrass: return 4;
        case g_iStairLights: return 3;
        case g_iFrameRate: return 3;
        case g_iEdges: return 3;
        case g_iTextSize: case g_iGlow: return 3;
        case g_iLighting: case g_iFog: case g_iShadows: case g_iHdr: case g_iHaze: case g_iShade: case g_iSunShadows:
        case g_iRealArt: case g_iReflections: case g_iShafts: return 2;   // 0 full / smooth / on, 1 simple / off
        default: return 1;
    }
}

// The device's default choice. A phone: 720p 3D, simple lighting, one stair light, simple fog (no shadows anyway).
inline int f_DefaultChoice(int l_iOption, bool l_bPhone, bool l_bWeb = g_bWeb) {
    switch (l_iOption) {
        case g_iRes3D: return l_bPhone ? 2 : 0;
        case g_iLighting: return l_bPhone ? 1 : 0;
        case g_iStairLights: return l_bPhone ? 1 : 0;
        case g_iFrameRate: return 0;
        case g_iFog: return l_bPhone ? 1 : 0;
        case g_iShadows: return l_bPhone || l_bWeb ? 1 : 0;    // (the web can: Settings > Graphics quality > High or Medium)
        case g_iEdges: return l_bPhone ? 1 : 0;
        case g_iHdr: return l_bPhone ? 1 : 0;                  // (not measured on a phone yet: off there)
        case g_iGlow: return l_bPhone ? 2 : l_bWeb ? 1 : 0;
        case g_iHaze: return 0;
        case g_iShade: return l_bPhone || l_bWeb ? 1 : 0;      // (docs/gameplay/39 §9.3: the web may switch it on)
        case g_iSunShadows: return l_bPhone || l_bWeb ? 1 : 0;
        case g_iGrass: return l_bPhone ? 2 : l_bWeb ? 1 : 0;
        case g_iRealArt: case g_iReflections: case g_iShafts: return l_bPhone || l_bWeb || !g_bStrongCard ? 1 : 0;
        case g_iTextSize: return l_bPhone ? 2 : 0;   // (a small window too: f_DefaultText)
        default: return 0;
    }
}

// Settings > Graphics quality (the owner, 2026-12-28: "high, medium, low, each selection will change related settings"):
// one choice sets every option below it (not the text's size, which is for reading) and, where the game downloads, which
// files come (cGraphicsLevel). High is the PC's, the same on the web; Low is a phone's defaults. A phone has a High and a
// Medium of its own (2026-12-30, docs/engine/27 §1.3): the PC's took it about 5 times longer to draw than Low.
enum eLevel : int { g_iLevelHigh = 0, g_iLevelMedium, g_iLevelLow, g_iLevelAuto, g_iLevelCount };
inline constexpr int g_iLevelCustom = -1;   // an option was changed by itself: none of the levels

// The choice a level makes for an option: an index, or -1 (the device's default).
inline int f_LevelChoice(int l_iLevel, int l_iOption, bool l_bPhone) {
    if (l_iLevel < g_iLevelHigh || l_iLevel >= g_iLevelAuto || l_iOption == g_iTextSize) return -1;
    if (l_bPhone && l_iLevel != g_iLevelLow) {   // a phone: the full light and colours, on fewer pixels, with the costly parts small
        const bool l_bHigh = l_iLevel == g_iLevelHigh;
        switch (l_iOption) {
            case g_iRes3D: return 2;                       // 720
            case g_iStairLights: return 1;                 // one lamp
            case g_iFrameRate: return l_bHigh ? 0 : 1;     // the screen's; 60
            case g_iShadows: return l_bHigh ? 0 : 1;       // the only shadows a phone's levels have
            case g_iEdges: return 1;                       // 2 samples
            case g_iGlow: return l_bHigh ? 0 : 1;          // full; half
            case g_iShade: return 1;                       // no contact shading
            case g_iSunShadows: return 1;                  // simple: one area
            case g_iGrass: return 2;                       // few
            case g_iRealArt: case g_iReflections: case g_iShafts: return 1;   // (its files are the PC's)
            default: return 0;                             // full light, smooth fog, bright light, haze
        }
    }
    if (l_iLevel == g_iLevelHigh) return f_DefaultChoice(l_iOption, false, false);
    if (l_iLevel == g_iLevelLow) return l_iOption == g_iFrameRate ? 1 : f_DefaultChoice(l_iOption, true, true);
    switch (l_iOption) {   // medium
        case g_iRes3D: return 1;         // 1080
        case g_iFrameRate: return 1;     // 60
        case g_iEdges: return 1;         // 2 samples
        case g_iGlow: return 1;          // half
        case g_iShade: return 1;         // no contact shading
        case g_iSunShadows: return 1;    // simple
        case g_iGrass: return 1;         // thin
        case g_iRealArt: case g_iReflections: case g_iShafts: return 1;
        default: return 0;               // full light, three lamps, smooth fog, shadows, bright light, haze
    }
}

// Settings > 3D battle of a level (sGameSettings::m_iBattle3D): full; light at Low.
inline int f_LevelBattle3D(int l_iLevel) { return l_iLevel == g_iLevelLow ? 1 : 0; }

// The level the options are at now, or g_iLevelCustom.
inline int f_LevelOf(const int* l_pChosen, int l_iBattle3D, bool l_bPhone) {
    for (int l_iL = 0; l_iL < g_iLevelCount; ++l_iL) {
        bool l_bSame = l_iBattle3D == f_LevelBattle3D(l_iL);
        for (int l_iO = 0; l_iO < g_iCount && l_bSame; ++l_iO) l_bSame = l_iO == g_iTextSize || l_pChosen[l_iO] == f_LevelChoice(l_iL, l_iO, l_bPhone);
        if (l_bSame) return l_iL;
    }
    return g_iLevelCustom;
}

// Settings saved on a phone before it had levels of its own: the PC's High or Medium becomes the phone's. True: changed.
inline bool f_PcLevelToPhone(int* l_pChosen, int l_iBattle3D) {
    const int l_iLevel = f_LevelOf(l_pChosen, l_iBattle3D, false);
    if (l_iLevel != g_iLevelHigh && l_iLevel != g_iLevelMedium) return false;
    for (int l_iO = 0; l_iO < g_iCount; ++l_iO)
        if (l_iO != g_iTextSize) l_pChosen[l_iO] = f_LevelChoice(l_iLevel, l_iO, true);
    return true;
}

// The text's default also follows the picture's size: the UI is laid out 768 high, so under that its letters have fewer
// pixels than they were made for (a 1280 x 720 window) and are drawn larger.
inline int f_DefaultText(bool l_bPhone, int l_iScreenShort) { return l_bPhone ? 2 : l_iScreenShort < (int)g_uShortSide ? 1 : 0; }
inline float f_TextScale(int l_iChosen, bool l_bPhone, int l_iScreenShort) {
    return g_arrTextScale[l_iChosen >= 0 && l_iChosen < 3 ? l_iChosen : f_DefaultText(l_bPhone, l_iScreenShort)];
}

// The choice in use: the chosen one, or the device's (-1 or out of range).
inline int f_Choice(int l_iOption, int l_iChosen, bool l_bPhone, bool l_bWeb = g_bWeb) {
    return l_iChosen >= 0 && l_iChosen < f_ChoiceCount(l_iOption) ? l_iChosen : f_DefaultChoice(l_iOption, l_bPhone, l_bWeb);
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
    bool m_bHdr = true;
    int m_iGlow = 2;             // 2 full, 1 half, 0 none
    bool m_bHaze = true;
    bool m_bShade = true;        // the contact shading
    bool m_bSunAreas = true;     // the sun's shadow in three areas
    float m_fGrass = 1.0f;       // how much of the meadow
    bool m_bRealArt = false, m_bReflections = false, m_bShafts = false;
};

inline sResolved f_Resolve(const int* l_pChosen, bool l_bPhone, bool l_bWeb = g_bWeb) {
    auto l_fnC = [&](int l_iO) { return f_Choice(l_iO, l_pChosen ? l_pChosen[l_iO] : -1, l_bPhone, l_bWeb); };
    sResolved l_oR;
    l_oR.m_iRes3DShort = g_arrRes3D[l_fnC(g_iRes3D)];
    l_oR.m_bSimpleLight = l_fnC(g_iLighting) == 1;
    l_oR.m_iStairLights = g_arrStairLights[l_fnC(g_iStairLights)];
    l_oR.m_iFps = g_arrFrameRate[l_fnC(g_iFrameRate)];
    l_oR.m_bSimpleFog = l_fnC(g_iFog) == 1;
    l_oR.m_bShadows = l_fnC(g_iShadows) == 0;
    l_oR.m_iEdgeSamples = g_arrEdges[l_fnC(g_iEdges)];
    l_oR.m_bHdr = l_fnC(g_iHdr) == 0;
    l_oR.m_iGlow = l_oR.m_bHdr ? 2 - l_fnC(g_iGlow) : 0;
    l_oR.m_bHaze = l_fnC(g_iHaze) == 0;
    l_oR.m_bShade = l_oR.m_bHdr && l_fnC(g_iShade) == 0;
    l_oR.m_bSunAreas = l_oR.m_bShadows && l_fnC(g_iSunShadows) == 0;
    l_oR.m_fGrass = g_arrGrass[l_fnC(g_iGrass)];
    const bool l_bPc = !l_bPhone && !l_bWeb;   // (elsewhere its files are not there, whatever was chosen)
    l_oR.m_bRealArt = l_bPc && l_fnC(g_iRealArt) == 0;
    l_oR.m_bReflections = l_bPc && l_oR.m_bHdr && l_fnC(g_iReflections) == 0;
    l_oR.m_bShafts = l_bPc && l_oR.m_bHdr && l_fnC(g_iShafts) == 0;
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
