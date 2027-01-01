// perf_window_test.cpp -- perf_window.h: the performance checker's window as an object of its own (docs/engine/25). No
// window, no ImGui frame: its text size and its top line's numbers. Exits 0 on success.
#include "perf_window.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    toms::perf::cPerfWindow l_oW;
    CHECK(l_oW.f_FontScale() == 1.0f, "text 100% at first");
    l_oW.f_StepFont(1);
    CHECK(std::fabs(l_oW.f_FontScale() - 1.1f) < 1e-5f, "a step larger: 110%");
    l_oW.f_StepFont(-3);
    CHECK(std::fabs(l_oW.f_FontScale() - 0.8f) < 1e-5f, "three smaller: 80%");
    l_oW.f_StepFont(-50);
    CHECK(l_oW.f_FontScale() == toms::perf::cPerfWindow::m_fFontMin, "no smaller than 50%");
    l_oW.f_StepFont(100);
    CHECK(l_oW.f_FontScale() == toms::perf::cPerfWindow::m_fFontMax, "no larger than 300%");

    // the top line: 4 frames of 10, 10, 20, 40 ms -> 80 ms for 4 frames = 50 fps, 20 ms average, 40 ms worst
    std::vector<toms::perf::sFrameRecord> l_vR(4);
    l_vR[0].m_dFrameMs = 10; l_vR[1].m_dFrameMs = 10; l_vR[2].m_dFrameMs = 20; l_vR[3].m_dFrameMs = 40;
    std::vector<const toms::perf::sFrameRecord*> l_vP;
    for (const auto& l_oR : l_vR) l_vP.push_back(&l_oR);
    const toms::perf::sPerfSummary l_oS = toms::perf::cPerfWindow::f_Summarize(l_vP);
    CHECK(l_oS.m_iFrames == 4 && std::fabs(l_oS.m_dFps - 50.0) < 1e-9, "50 fps");
    CHECK(std::fabs(l_oS.m_dAvgMs - 20.0) < 1e-9 && l_oS.m_dWorstMs == 40.0, "20 ms average, 40 worst");
    const toms::perf::sPerfSummary l_oNone = toms::perf::cPerfWindow::f_Summarize({});
    CHECK(l_oNone.m_iFrames == 0 && l_oNone.m_dFps == 0.0 && l_oNone.m_dAvgMs == 0.0, "no frames: zeros");

    // the VRAM line
    toms::perf::sGpuMemory l_oM;
    CHECK(toms::perf::f_MemoryText(l_oM) == "VRAM used / total: not known here", "no numbers: says so");
    l_oM.m_u64Used = 3072ull << 20; l_oM.m_u64Total = 12288ull << 20; l_oM.m_u64Textures = 640ull << 20;
    CHECK(toms::perf::f_MemoryText(l_oM) == "VRAM used 3.0 GB / 12.0 GB (25%)   textures 640 MB", "used / total, textures");

    l_oM.m_u64Textures = 0;
    CHECK(toms::perf::f_MemoryText(l_oM, "RAM") == "RAM used 3.0 GB / 12.0 GB (25%)", "the RAM's line");

    // its close button's event (set by the host)
    int l_iClosed = 0;
    l_oW.f_SetOnClose([&] { l_iClosed++; });
    CHECK(l_iClosed == 0, "not closed by being set");

    std::printf(g_iFail ? "perf_window_test: %d failed\n" : "perf_window_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
