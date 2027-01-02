// perf_record.cpp -- see perf_record.h.
#include "perf_record.h"

#include "vfs.h"   // f_VfsPath: UTF-8 paths

#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <string_view>

namespace toms::perf {

namespace {
double f_Tidy(double l_dV, double l_dPer) { return std::round(l_dV * l_dPer) / l_dPer; }
double f_Mb(uint64_t l_u64Bytes) { return f_Tidy((double)l_u64Bytes / (1024.0 * 1024.0), 10.0); }
}  // namespace

bool cPerfRecord::f_Open(const std::string& l_strFile, const nlohmann::json& l_jRun) {
    f_Close();
#if defined(_WIN32)
    m_pFile = _wfopen(toms::f_VfsPath(l_strFile).c_str(), L"wb");
#else
    m_pFile = std::fopen(l_strFile.c_str(), "wb");
#endif
    if (!m_pFile) return false;
    m_dStartS = m_dFlushS = cProfiler::f_NowS();
    m_dRowFrom = m_dRowTo = 0.0;
    m_iFrames = 0;
    m_strScene.clear();
    nlohmann::json l_jHead = {{"k", "run"}, {"row", m_dRowS}, {"least", res::cResourceLog::m_nLeast}};
    l_jHead.update(l_jRun);
    f_Note(l_jHead);
    return true;
}

void cPerfRecord::f_Note(const nlohmann::json& l_jLine) {
    if (!m_pFile) return;
    const std::string l_strLine = l_jLine.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace) + "\n";
    std::fwrite(l_strLine.data(), 1, l_strLine.size(), m_pFile);
}

// [from, to, frames, ms, worst ms, work ms, worst work ms, GPU ms, draws, triangles, VRAM, its pictures, RAM, copying ms]
// (the milliseconds are the game's own; the last is what the video's picture took of the row's time on top)
void cPerfRecord::f_Row() {
    if (m_iFrames == 0) return;
    const double l_dN = m_iFrames;
    f_Note({{"k", "s"}, {"v", {f_Tidy(m_dRowFrom, 1000), f_Tidy(m_dRowTo, 1000), m_iFrames, f_Tidy(m_dMs / l_dN, 100), f_Tidy(m_dMaxMs, 100),
                               f_Tidy(m_dWork / l_dN, 100), f_Tidy(m_dMaxWork, 100), f_Tidy(m_dGpu / l_dN, 100), m_oMost.m_uDrawCalls, m_oMost.m_u64Triangles,
                               f_Mb(m_oMost.m_oMemory.m_u64Used), f_Mb(m_oMost.m_oMemory.m_u64Textures), f_Mb(m_oMost.m_oRam.m_u64Used), f_Tidy(m_dCopy, 100)}}});
    m_iFrames = 0;
    m_dMs = m_dMaxMs = m_dWork = m_dMaxWork = m_dGpu = m_dCopy = 0.0;
    m_oMost = sGpuFrame();
}

double cPerfRecord::f_CopyMs(const sFrameRecord& l_oR, bool l_bPictured) {
    double l_dPresent = 0.0;
    for (const sSectionTime& l_oS : l_oR.m_vSections)
        if (l_oS.m_pszName && std::string_view(l_oS.m_pszName) == section::g_pszFramePresent) l_dPresent += l_oS.m_dMs;
    if (!l_bPictured) { m_dUsualPresent = l_dPresent; return 0.0; }
    return l_dPresent < m_dMostCopyMs ? std::max(0.0, l_dPresent - m_dUsualPresent) : 0.0;
}

double cPerfRecord::f_GpuMs(double l_dMeasured, double l_dFrameMs) {
    m_iLastMs = (m_iLastMs + 1) % 4;
    m_arrLastMs[m_iLastMs] = l_dFrameMs;
    const double l_dRoom = *std::max_element(std::begin(m_arrLastMs), std::end(m_arrLastMs)) * 2.0 + 5.0;
    if (l_dMeasured >= 0.0 && l_dMeasured <= l_dRoom) m_dGoodGpu = l_dMeasured;
    return m_dGoodGpu;
}

void cPerfRecord::f_Frame(const sFrameRecord& l_oR, const sRecordScene& l_oScene) {
    if (!m_pFile) return;
    const double l_dTo = f_At(l_oR.m_dEndS);
    if (l_dTo <= m_dRowTo) return;
    const double l_dCopy = f_CopyMs(l_oR, l_oScene.m_bPictured);
    const double l_dMs = std::max(0.0, (l_dTo - m_dRowTo) * 1000.0 - l_dCopy);   // (its own count: the first frame's too, the start's loading)
    const double l_dGpuMs = f_GpuMs(l_oR.m_oGpu.m_dGpuMs, (l_dTo - m_dRowTo) * 1000.0);
    const std::string l_strScene = l_oScene.m_strState + '|' + l_oScene.m_strFloor + '|' + l_oScene.m_strFoes + (l_oScene.m_bHidden ? "|hidden" : "");
    if (l_strScene != m_strScene) {
        f_Row();   // a row is of one place
        m_strScene = l_strScene;
        f_Note({{"k", "c"}, {"t", f_Tidy(m_dRowTo, 1000)}, {"state", l_oScene.m_strState}, {"floor", l_oScene.m_strFloor}, {"foes", l_oScene.m_strFoes}, {"hidden", l_oScene.m_bHidden}});
    }
    if (m_iFrames == 0) m_dRowFrom = m_dRowTo;
    m_dRowTo = l_dTo;
    m_iFrames++;
    m_dMs += l_dMs;
    m_dMaxMs = std::max(m_dMaxMs, l_dMs);
    m_dWork += l_oScene.m_dWorkMs;
    m_dMaxWork = std::max(m_dMaxWork, l_oScene.m_dWorkMs);
    m_dGpu += l_dGpuMs;
    m_dCopy += l_dCopy;
    m_oMost.m_uDrawCalls = std::max(m_oMost.m_uDrawCalls, l_oR.m_oGpu.m_uDrawCalls);
    m_oMost.m_u64Triangles = std::max(m_oMost.m_u64Triangles, l_oR.m_oGpu.m_u64Triangles);
    m_oMost.m_oMemory = l_oR.m_oGpu.m_oMemory;
    m_oMost.m_oRam = l_oR.m_oGpu.m_oRam;
    if (l_dMs >= m_dSlowMs) {
        std::vector<sSectionTime> l_vTop = l_oR.m_vSections;
        std::sort(l_vTop.begin(), l_vTop.end(), [](const sSectionTime& l_oA, const sSectionTime& l_oB) { return l_oA.m_dMs > l_oB.m_dMs; });
        nlohmann::json l_jTop = nlohmann::json::array();
        for (size_t l_nI = 0; l_nI < l_vTop.size() && l_nI < 6 && l_vTop[l_nI].m_dMs >= 1.0; l_nI++) l_jTop.push_back({l_vTop[l_nI].m_pszName, f_Tidy(l_vTop[l_nI].m_dMs, 10)});
        f_Note({{"k", "slow"}, {"t", f_Tidy(l_dTo, 1000)}, {"ms", f_Tidy(l_dMs, 10)}, {"gpu", f_Tidy(l_dGpuMs, 10)}, {"top", l_jTop}});
    }
    if (m_dRowTo - m_dRowFrom >= m_dRowS) f_Row();
    if (l_oR.m_dEndS - m_dFlushS >= 1.0) { std::fflush(m_pFile); m_dFlushS = l_oR.m_dEndS; }
}

void cPerfRecord::f_Resources(const std::vector<res::sResourceEvent>& l_vEvents) {
    if (!m_pFile) return;
    for (const res::sResourceEvent& l_oE : l_vEvents)
        f_Note({{"k", "r"}, {"t", f_Tidy(std::max(0.0, f_At(l_oE.m_dAtS)), 1000)}, {"add", l_oE.m_bAdded ? 1 : 0}, {"in", l_oE.m_ePlace == res::eMemoryPlace::Video ? "vram" : "ram"},
                {"b", l_oE.m_nBytes}, {"f", l_oE.m_strFile}});
}

void cPerfRecord::f_Close() {
    if (!m_pFile) return;
    f_Row();
    f_Note({{"k", "end"}, {"t", f_Tidy(m_dRowTo, 1000)}});
    std::fclose(m_pFile);
    m_pFile = nullptr;
}

}  // namespace toms::perf
