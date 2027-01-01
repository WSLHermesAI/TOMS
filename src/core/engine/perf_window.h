// perf_window.h -- the performance checker's window (F4; docs/engine/25_PERFORMANCE.md §3), an object of its own (the
// owner, 2026-12-07: "perf should be an independent object too"; docs/project/12 §8).
//
// It shows what the profiler (perf.h) recorded: this second's frame rate and frame time, the GPU's draws and triangles,
// the last frames as a graph, each section's time (update, render, frame), the counters, the GPU's time per view; and
// it asks for a dump. Its text size steps with Ctrl + / Ctrl - (the host) or its A- / A+ buttons.
//
// Made once by the host. Each frame the host hands it the profiler (f_Draw); whether it is shown is the game's setting
// (the host draws it only then), and its close button tells the host through f_SetOnClose. ImGui; English only.
#pragma once

#include "perf.h"   // toms::perf::cProfiler

#include <functional>
#include <vector>

namespace toms::perf {

// The top line's numbers over a stretch of frames
struct sPerfSummary {
    double m_dFps = 0.0;       // frames / their time
    double m_dAvgMs = 0.0, m_dWorstMs = 0.0;
    int m_iFrames = 0;
};

class cPerfWindow {
public:
    static constexpr float m_fFontMin = 0.5f, m_fFontMax = 3.0f, m_fFontStep = 0.1f;
    static constexpr double m_dMemoryFull = 0.85;      // the VRAM line is red above this share of what the game may use

    void f_StepFont(int l_iSteps);                     // its text: +1 a step (10%) larger, -1 smaller (50% .. 300%)
    float f_FontScale() const { return m_fFontScale; }
    void f_SetOnClose(std::function<void()> l_fnOn) { m_fnClose = std::move(l_fnOn); }   // its ✕ pressed

    // The frames' rate, average and worst time (f_Draw's top line)
    static sPerfSummary f_Summarize(const std::vector<const sFrameRecord*>& l_vFrames);

    void f_Draw(cProfiler& l_oP);                      // the window (inside the host's ImGui frame)

private:
    float m_fFontScale = 1.0f;
    float m_fWindowScale = 0.0f;                       // the text size the window was last sized for (0: never)
    std::function<void()> m_fnClose;
    void f_DrawSections(const std::vector<const sFrameRecord*>& l_vSecond, const char* l_pszTitle, const char* l_pszPrefix);
};

}  // namespace toms::perf
