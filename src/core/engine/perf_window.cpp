// perf_window.cpp -- the performance checker's window (perf_window.h; docs/engine/25_PERFORMANCE.md)
#include "perf_window.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "imgui_scale.h"

#include <imgui.h>

namespace toms::perf {

void cPerfWindow::f_StepFont(int l_iSteps) {
    m_fFontScale = std::clamp(std::round((m_fFontScale + m_fFontStep * (float)l_iSteps) * 10.0f) / 10.0f, m_fFontMin, m_fFontMax);
}

sPerfSummary cPerfWindow::f_Summarize(const std::vector<const sFrameRecord*>& l_vFrames) {
    sPerfSummary l_oS;
    double l_dSum = 0.0;
    for (const sFrameRecord* l_pR : l_vFrames) { l_dSum += l_pR->m_dFrameMs; l_oS.m_dWorstMs = std::max(l_oS.m_dWorstMs, l_pR->m_dFrameMs); }
    l_oS.m_iFrames = (int)l_vFrames.size();
    l_oS.m_dFps = l_dSum > 0 ? 1000.0 * (double)l_vFrames.size() / l_dSum : 0.0;
    l_oS.m_dAvgMs = l_vFrames.empty() ? 0.0 : l_dSum / (double)l_vFrames.size();
    return l_oS;
}

// F4: this second's frame rate and frame time, the GPU's draws and triangles, each section's time (update, render), the
// counters, the GPU's time per view, the last frames as a graph; a dump on demand.
void cPerfWindow::f_Draw(cProfiler& l_oP) {
    const auto& l_dqHist = l_oP.f_History();
    if (l_dqHist.empty()) return;
    const std::vector<const sFrameRecord*> l_vSecond = l_oP.f_Recent(1.0);
    const sPerfSummary l_oSum = f_Summarize(l_vSecond);
    const sFrameRecord& l_oLast = l_dqHist.back();
    ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
    // the window's size follows its text size when that changes (Ctrl + / Ctrl -); in between, drag it to any size
    if (m_fWindowScale != m_fFontScale) {
        ImGui::SetNextWindowSize(imgui_scale::f_WindowSize(560.0f * m_fFontScale, 640.0f * m_fFontScale), m_fWindowScale > 0.0f ? ImGuiCond_Always : ImGuiCond_FirstUseEver);
        m_fWindowScale = m_fFontScale;
    }
    bool l_bOpen = true;   // its ✕: a phone closes it there (or in Settings)
    ImGui::Begin("Performance (F4)", &l_bOpen);
    if (!l_bOpen && m_fnClose) m_fnClose();
    ImGui::SetWindowFontScale(m_fFontScale);
    if (ImGui::SmallButton("A-")) f_StepFont(-1);
    ImGui::SameLine();
    if (ImGui::SmallButton("A+")) f_StepFont(1);
    ImGui::SameLine();
    ImGui::TextDisabled("text %.0f%%  (Ctrl + / Ctrl -)", m_fFontScale * 100.0f);
    ImGui::TextColored(l_oSum.m_dFps < cProfiler::m_iSlowFps ? ImVec4(1, 0.4f, 0.4f, 1) : ImVec4(0.6f, 1, 0.6f, 1),
                       "%.1f fps   %.2f ms a frame (worst %.1f)   GPU %.2f ms", l_oSum.m_dFps, l_oSum.m_dAvgMs, l_oSum.m_dWorstMs,
                       l_oLast.m_oGpu.m_dGpuMs);
    ImGui::Text("draw calls %u   triangles %llu   compute %u", l_oLast.m_oGpu.m_uDrawCalls,
                (unsigned long long)l_oLast.m_oGpu.m_u64Triangles, l_oLast.m_oGpu.m_uComputeCalls);
    const auto l_fnMemory = [](const sGpuMemory& l_oMem, const char* l_pszName) {   // red: nearly all that the system lets the game use
        const bool l_bFull = l_oMem.m_u64Budget > 0 && (double)l_oMem.m_u64Used > m_dMemoryFull * (double)l_oMem.m_u64Budget;
        ImGui::TextColored(l_bFull ? ImVec4(1, 0.4f, 0.4f, 1) : ImGui::GetStyleColorVec4(ImGuiCol_Text), "%s", f_MemoryText(l_oMem, l_pszName).c_str());
    };
    l_fnMemory(l_oLast.m_oGpu.m_oMemory, "VRAM");
    l_fnMemory(l_oLast.m_oGpu.m_oRam, "RAM");
    float l_arrGraph[cProfiler::m_nHistory];
    int l_iN = 0;
    for (const sFrameRecord& l_oR : l_dqHist) l_arrGraph[l_iN++] = (float)l_oR.m_dFrameMs;
    constexpr int l_iSlow = cProfiler::m_iSlowFps;
    char l_pszLine[96];
    std::snprintf(l_pszLine, sizeof l_pszLine, "%.0f ms = %d fps", 1000.0 / l_iSlow, l_iSlow);
    ImGui::PlotLines("frame ms", l_arrGraph, l_iN, 0, l_pszLine, 0.0f, 2000.0f / l_iSlow, ImVec2(0, 70 * m_fFontScale * imgui_scale::f_Screen()));
    bool l_bAuto = l_oP.f_AutoDump();
    std::snprintf(l_pszLine, sizeof l_pszLine, "dump when under %d fps for 1 s (then %.0f s quiet)", l_iSlow, cProfiler::m_dCooldownS);
    if (ImGui::Checkbox(l_pszLine, &l_bAuto)) l_oP.f_SetAutoDump(l_bAuto);
    ImGui::SameLine();
    if (ImGui::Button("Dump now")) {
        const std::string l_strPath = l_oP.f_Dump("asked (F4 window)", 2.0);
        std::fprintf(stderr, "[perf] dumped: %s\n", l_strPath.c_str());
    }
    if (!l_oP.f_LastDumpPath().empty()) ImGui::TextDisabled("last dump: %s", l_oP.f_LastDumpPath().c_str());
    f_DrawSections(l_vSecond, "Update (CPU, the last second)", "update.");
    f_DrawSections(l_vSecond, "Render (CPU, the last second)", "render.");
    f_DrawSections(l_vSecond, "Frame (CPU, the last second)", "frame.");
    if (ImGui::CollapsingHeader("Counters (a frame)", ImGuiTreeNodeFlags_DefaultOpen))
        for (const auto& l_oC : cProfiler::f_SummarizeCounters(l_vSecond))
            ImGui::Text("%-24s avg %8.1f   max %lld", l_oC.m_pszName, l_oC.m_dAvg, (long long)l_oC.m_i64Max);
    if (ImGui::CollapsingHeader("GPU views (the last frame)")) {
        for (const sGpuView& l_oV : l_oLast.m_oGpu.m_vViews)
            ImGui::Text("%3u %-14s gpu %7.3f ms   cpu %7.3f ms", (unsigned)l_oV.m_u16Id, l_oV.m_strName.c_str(), l_oV.m_dGpuMs, l_oV.m_dCpuMs);
    }
    ImGui::TextDisabled("Sections nest: render.particles is inside render.game / render.battle.");
    ImGui::End();
}

// One group of sections (their names start with l_pszPrefix): average and worst time, calls a frame
void cPerfWindow::f_DrawSections(const std::vector<const sFrameRecord*>& l_vSecond, const char* l_pszTitle, const char* l_pszPrefix) {
    if (!ImGui::CollapsingHeader(l_pszTitle, ImGuiTreeNodeFlags_DefaultOpen)) return;
    if (!ImGui::BeginTable(l_pszTitle, 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) return;
    ImGui::TableSetupColumn("section"); ImGui::TableSetupColumn("avg ms"); ImGui::TableSetupColumn("max ms"); ImGui::TableSetupColumn("calls");
    ImGui::TableHeadersRow();
    const size_t l_nPrefix = std::strlen(l_pszPrefix);
    for (const auto& l_oS : cProfiler::f_Summarize(l_vSecond)) {
        if (std::strncmp(l_oS.m_pszName, l_pszPrefix, l_nPrefix) != 0) continue;
        ImGui::TableNextRow();
        ImGui::TableNextColumn(); ImGui::TextUnformatted(l_oS.m_pszName + l_nPrefix);
        ImGui::TableNextColumn(); ImGui::Text("%.3f", l_oS.m_dAvgMs);
        ImGui::TableNextColumn(); ImGui::Text("%.3f", l_oS.m_dMaxMs);
        ImGui::TableNextColumn(); ImGui::Text("%.1f", l_oS.m_dCallsPerFrame);
    }
    ImGui::EndTable();
}

}  // namespace toms::perf
