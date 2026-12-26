// replay_ui_scale.h -- the replay windows drawn larger (docs/gameplay/34 §6.5): the owner found their text and buttons too
// small to read and hit, so the replay list (cReplayBrowser) and the replay bar (cRunReplay) draw at a scale (x2 by
// default): the text (the window's font scale), the padding and spacing, the scroll bars and slider grips, and their
// tooltips. Include it in a .cpp only (it needs imgui.h).
#pragma once
#include "imgui_scale.h"   // the text and style already grow with the screen: a replay window divides that out and keeps its own size
#include <imgui.h>
#include <cstdarg>
#include <cstdio>

namespace toms {

// Pushed before ImGui::Begin, popped after ImGui::End (one scope around the window); f_Begun() right after Begin.
class cReplayUiScale {
public:
    explicit cReplayUiScale(float l_fScale) : m_fScale(l_fScale) {
        const ImGuiStyle& l_oSt = ImGui::GetStyle();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(l_oSt.WindowPadding.x * l_fScale, l_oSt.WindowPadding.y * l_fScale));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(l_oSt.FramePadding.x * l_fScale, l_oSt.FramePadding.y * l_fScale));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(l_oSt.ItemSpacing.x * l_fScale, l_oSt.ItemSpacing.y * l_fScale));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing, ImVec2(l_oSt.ItemInnerSpacing.x * l_fScale, l_oSt.ItemInnerSpacing.y * l_fScale));
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(l_oSt.CellPadding.x * l_fScale, l_oSt.CellPadding.y * l_fScale));
        ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, l_oSt.ScrollbarSize * l_fScale);
        ImGui::PushStyleVar(ImGuiStyleVar_GrabMinSize, l_oSt.GrabMinSize * l_fScale);
    }
    ~cReplayUiScale() { ImGui::PopStyleVar(7); }
    cReplayUiScale(const cReplayUiScale&) = delete;
    cReplayUiScale& operator=(const cReplayUiScale&) = delete;
    void f_Begun() const { ImGui::SetWindowFontScale(m_fScale); }
    float f_Scale() const { return m_fScale; }
    // A tooltip at the same scale (ImGui::SetTooltip's window would be x1)
    void f_Tooltip(const char* l_pszFmt, ...) const {
        char l_szText[1024];
        va_list l_oArgs;
        va_start(l_oArgs, l_pszFmt);
        std::vsnprintf(l_szText, sizeof l_szText, l_pszFmt, l_oArgs);
        va_end(l_oArgs);
        ImGui::BeginTooltip();
        ImGui::SetWindowFontScale(m_fScale);
        ImGui::TextUnformatted(l_szText);
        ImGui::EndTooltip();
    }
    // a window's height for l_iLines lines of buttons / text at this scale (its title bar, which stays x1, included)
    float f_WindowHeight(float l_fLines, float l_fExtra) const {
        const ImGuiStyle& l_oSt = ImGui::GetStyle();
        const float l_fFont = ImGui::GetFontSize();   // (outside the window: the font's own size)
        const float l_fTitle = l_fFont + l_oSt.FramePadding.y * 2.0f / m_fScale;
        return l_fTitle + l_oSt.WindowPadding.y * 2.0f + l_fLines * (l_fFont * m_fScale + l_oSt.FramePadding.y * 2.0f + l_oSt.ItemSpacing.y) + l_fExtra;
    }
private:
    float m_fScale = 2.0f;
};

}  // namespace toms
