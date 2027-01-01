// imgui_scale.h -- the ImGui windows' text by the screen (the owner, 2026-12-26: "the font is too small, is [there] any
// way to make text fit the resolution?"). Their text was the same number of pixels on every screen, so half as big at
// 4K as at 1080p. It now grows with the screen's short side like the game's own UI (canvas.h: 768 = x1), never under x1.
//
// f_Apply once a frame, before the windows are made. A window with a size of its own multiplies it: f_WindowSize.
#pragma once
#include "canvas.h"

#include <imgui.h>

#include <algorithm>

namespace toms::imgui_scale {

inline constexpr float g_fShortSide = (float)toms::g_uShortSide;

inline float f_ForScreen(float l_fW, float l_fH) { return std::clamp(std::min(l_fW, l_fH) / g_fShortSide, 1.0f, 6.0f); }
inline float f_Screen() { return f_ForScreen(ImGui::GetIO().DisplaySize.x, ImGui::GetIO().DisplaySize.y); }

// The text: the player's own size (settings "uiFontScale") x the screen's; the space round it x the screen's.
inline void f_Apply(float l_fTextScale) {
    const float l_fS = f_Screen();
    ImGui::GetIO().FontGlobalScale = l_fTextScale * l_fS;
    ImGuiStyle l_oNew;   // the sizes of ImGui's own style, scaled; the colours stay
    std::copy(std::begin(ImGui::GetStyle().Colors), std::end(ImGui::GetStyle().Colors), std::begin(l_oNew.Colors));
    l_oNew.ScaleAllSizes(l_fS);
    ImGui::GetStyle() = l_oNew;
}

// A window's first size, made for x1, on this screen: never bigger than it.
inline ImVec2 f_WindowSize(float l_fW, float l_fH) {
    const float l_fS = f_Screen();
    const ImVec2 l_oV2D = ImGui::GetIO().DisplaySize;
    return ImVec2(std::min(l_fW * l_fS, l_oV2D.x - 20.0f), l_fH > 0.0f ? std::min(l_fH * l_fS, l_oV2D.y - 20.0f) : 0.0f);
}

}  // namespace toms::imgui_scale
