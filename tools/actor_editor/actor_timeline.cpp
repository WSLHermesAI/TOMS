// actor_timeline.cpp -- cActorPanels' time line (actor_panels.h): the clip's length with what is bound to it as marks. Drag a mark
// to move it, drag anywhere else to look at a moment.
#include "actor_panels.h"

#include "game_names.h"

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace toms::next {

namespace {
constexpr ImGuiWindowFlags g_iFixed = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings;
constexpr int g_iBlow = -1, g_iNothing = -2, g_iTime = -3;   // cActorPanels::m_iDragged

// A colour as it should look (the backbuffer is sRGB)
ImU32 f_Rgb(int l_iR, int l_iG, int l_iB, int l_iA) {
    auto l_fnC = [](int l_iC) { return (int)std::lround(255.0f * std::pow((float)l_iC / 255.0f, 2.2f)); };
    return IM_COL32(l_fnC(l_iR), l_fnC(l_iG), l_fnC(l_iB), l_iA);
}

ImU32 f_ColorOf(const std::string& l_strDo) {
    if (l_strDo == actor_do::g_pszFx) return f_Rgb(255, 200, 90, 255);
    if (l_strDo == actor_do::g_pszSound) return f_Rgb(120, 215, 140, 255);
    return f_Rgb(120, 190, 255, 255);   // the arrow
}
}  // namespace

void cActorPanels::f_Bottom(float l_fX, float l_fW, float l_fY, float l_fH) {
    ImGui::SetNextWindowPos({l_fX, l_fY});
    ImGui::SetNextWindowSize({l_fW, l_fH});
    ImGui::Begin("##time", nullptr, g_iFixed);
    if (m_oEd.f_Actor()) {
        if (ImGui::Button(m_oEd.f_Paused() ? "Play" : "Pause")) m_oEd.f_SetPaused(!m_oEd.f_Paused());
        f_Help("Space");
        ImGui::SameLine();
        if (ImGui::Button("From the start")) m_oEd.f_Play(m_oEd.f_Clip());
        ImGui::SameLine();
        ImGui::Checkbox("again and again", &m_oEd.m_bRepeat);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(110.0f * m_fScale);
        ImGui::SliderFloat("##speed", &m_oEd.m_fSpeed, 0.05f, 2.0f, "speed x %.2f");
        ImGui::SameLine(0.0f, 24.0f * m_fScale);
        ImGui::Text("%s  %d / %d ms", m_oEd.f_ClipName().c_str(), (int)m_oEd.f_TimeMs(), m_oEd.f_LengthMs());
        f_TimeLine(ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y);
    }
    ImGui::End();
}

void cActorPanels::f_TimeLine(float l_fW, float l_fH) {
    const int l_iLong = std::max(1, m_oEd.f_LengthMs());
    const ImVec2 l_v2At = ImGui::GetCursorScreenPos();
    const float l_fPad = 10.0f * m_fScale, l_fWide = std::max(20.0f, l_fW - 2.0f * l_fPad), l_fRow = 17.0f * m_fScale;
    ImGui::InvisibleButton("line", {std::max(20.0f, l_fW), std::max(20.0f, l_fH)});
    const bool l_bDown = ImGui::IsItemActive(), l_bPressed = ImGui::IsItemActivated();
    ImDrawList* l_pD = ImGui::GetWindowDrawList();
    auto l_fnX = [&](float l_fMs) { return l_v2At.x + l_fPad + l_fWide * std::clamp(l_fMs / (float)l_iLong, 0.0f, 1.0f); };
    const float l_fTop = l_v2At.y + ImGui::GetFontSize() + 4.0f * m_fScale, l_fEnd = l_v2At.y + l_fH - 2.0f * m_fScale;
    l_pD->AddRectFilled({l_v2At.x + l_fPad, l_fTop}, {l_v2At.x + l_fPad + l_fWide, l_fEnd}, f_Rgb(28, 34, 48, 255), 3.0f * m_fScale);
    const int l_iStep = l_iLong > 3000 ? 500 : l_iLong > 1200 ? 200 : 100;
    for (int l_iMs = 0; l_iMs <= l_iLong; l_iMs += l_iStep) {
        char l_szMs[16];
        std::snprintf(l_szMs, sizeof l_szMs, "%d", l_iMs);
        l_pD->AddLine({l_fnX((float)l_iMs), l_fTop}, {l_fnX((float)l_iMs), l_fEnd}, f_Rgb(70, 80, 105, 255));
        const float l_fRight = l_v2At.x + l_fW - ImGui::CalcTextSize(l_szMs).x;
        l_pD->AddText({std::min(l_fnX((float)l_iMs) + 2.0f, l_fRight), l_v2At.y}, f_Rgb(150, 160, 185, 255), l_szMs);
    }

    // the marks, on rows so that near ones can be told apart: the blow first, then what is bound
    const float l_fMouseX = ImGui::GetIO().MousePos.x, l_fMouseY = ImGui::GetIO().MousePos.y;
    int l_iUnder = g_iTime;
    const int l_iRows = std::max(1, (int)((l_fEnd - l_fTop) / l_fRow) - 1);
    auto l_fnMark = [&](int l_iId, float l_fMs, int l_iRow, ImU32 l_uC, const std::string& l_strText, bool l_bPicked) {
        const float l_fX = l_fnX(l_fMs), l_fY = l_fTop + l_fRow * ((float)l_iRow + 0.5f), l_fR = 5.0f * m_fScale;
        l_pD->AddLine({l_fX, l_fTop}, {l_fX, l_fEnd}, (l_uC & 0x00FFFFFFu) | 0x60000000u);
        l_pD->AddCircleFilled({l_fX, l_fY}, l_fR, l_uC);
        if (l_bPicked) l_pD->AddCircle({l_fX, l_fY}, l_fR + 2.5f * m_fScale, IM_COL32_WHITE, 0, 1.5f * m_fScale);
        const float l_fTextW = ImGui::CalcTextSize(l_strText.c_str()).x;
        const bool l_bLeft = l_fX + l_fR + 5.0f + l_fTextW > l_v2At.x + l_fPad + l_fWide;
        l_pD->AddText({l_bLeft ? l_fX - l_fR - 5.0f - l_fTextW : l_fX + l_fR + 5.0f, l_fY - ImGui::GetFontSize() * 0.5f}, l_uC, l_strText.c_str());
        if (std::fabs(l_fMouseX - l_fX) < l_fR * 1.8f && std::fabs(l_fMouseY - l_fY) < l_fRow * 0.6f) l_iUnder = l_iId;
    };
    const std::vector<sActorEvent> l_vE = f_ClipEvents();
    const int l_iBlow = m_oEd.f_Def().f_HitMs(m_oEd.f_ClipName()), l_iArrow = m_oEd.f_ArrowLandsMs();
    if (l_iBlow >= 0) l_fnMark(g_iBlow, (float)l_iBlow, 0, f_Rgb(255, 105, 90, 255), "blow lands", false);
    for (int l_iI = 0; l_iI < (int)l_vE.size(); l_iI++) {
        const sActorEvent& l_oE = l_vE[(size_t)l_iI];
        const std::string l_strText = l_oE.m_strDo == actor_do::g_pszNock ? "arrow on string" : l_oE.m_strDo == actor_do::g_pszRelease ? "arrow away" : l_oE.m_strName;
        l_fnMark(l_iI, (float)l_oE.m_iMs, 1 + l_iI % l_iRows, f_ColorOf(l_oE.m_strDo), l_strText, l_iI == m_iPicked);
        if (l_oE.m_strDo == actor_do::g_pszRelease && l_iArrow >= 0) {   // its flight
            const float l_fY = l_fTop + l_fRow * ((float)(1 + l_iI % l_iRows) + 0.95f);
            l_pD->AddLine({l_fnX((float)l_oE.m_iMs), l_fY}, {l_fnX((float)(l_oE.m_iMs + m_oEd.f_Def().m_oShot.m_iFlightMs)), l_fY}, f_ColorOf(l_oE.m_strDo), 2.0f * m_fScale);
        }
    }
    const float l_fNow = l_fnX(m_oEd.f_TimeMs());
    l_pD->AddLine({l_fNow, l_fTop - 3.0f * m_fScale}, {l_fNow, l_fEnd}, IM_COL32_WHITE, 2.0f * m_fScale);

    // the mouse
    if (l_bPressed) { m_iDragged = l_iUnder; if (l_iUnder >= 0) m_iPicked = l_iUnder; }
    if (!l_bDown) { m_iDragged = g_iNothing; if (ImGui::IsItemHovered() && l_iUnder != g_iTime) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW); return; }
    const int l_iMs = std::clamp((int)std::lround((l_fMouseX - l_v2At.x - l_fPad) / l_fWide * (float)l_iLong), 0, l_iLong);
    if (m_iDragged == g_iTime) { m_oEd.f_Seek((float)l_iMs); return; }
    if (!ImGui::IsMouseDragging(0, 2.0f)) return;
    if (m_iDragged == g_iBlow) {
        sActorDef l_oD = m_oEd.f_Def();
        l_oD.m_mapHitMs[m_oEd.f_ClipName()] = l_iMs;
        m_oEd.f_SetDef(l_oD);
    } else if (m_iDragged >= 0 && m_iDragged < (int)l_vE.size() && l_vE[(size_t)m_iDragged].m_iMs != l_iMs) {
        std::vector<sActorEvent> l_vNew = l_vE;
        l_vNew[(size_t)m_iDragged].m_iMs = l_iMs;
        f_SetClipEvents(l_vNew);
    }
}

}  // namespace toms::next
