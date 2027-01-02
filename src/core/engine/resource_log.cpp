// resource_log.cpp -- see resource_log.h.
#include "resource_log.h"

#include "perf.h"   // the recording's clock

#include <atomic>
#include <mutex>

namespace toms::res {

namespace {
std::atomic<bool> g_oRecording{false};
std::mutex g_oLock;
std::vector<sResourceEvent>& f_Events() { static std::vector<sResourceEvent> l_vE; return l_vE; }
}  // namespace

bool cResourceLog::f_Recording() { return g_oRecording.load(std::memory_order_relaxed); }

void cResourceLog::f_Record(bool l_bOn) {
    std::lock_guard<std::mutex> l_oL(g_oLock);
    f_Events().clear();
    g_oRecording = l_bOn;
}

void cResourceLog::f_Note(bool l_bAdded, const std::string& l_strFile, eMemoryPlace l_ePlace, size_t l_nBytes) {
    if (!f_Recording() || l_nBytes < m_nLeast) return;
    const double l_dNow = perf::cProfiler::f_NowS();
    std::lock_guard<std::mutex> l_oL(g_oLock);
    f_Events().push_back({l_dNow, l_bAdded, l_ePlace, l_nBytes, l_strFile});
}

std::vector<sResourceEvent> cResourceLog::f_Take() {
    std::vector<sResourceEvent> l_vOut;
    std::lock_guard<std::mutex> l_oL(g_oLock);
    l_vOut.swap(f_Events());
    return l_vOut;
}

void cResourceMark::f_Set(const std::string& l_strFile, eMemoryPlace l_ePlace, size_t l_nBytes) {
    f_Clear();
    if (!cResourceLog::f_Recording() || l_nBytes == 0) return;
    m_strFile = l_strFile;
    m_ePlace = l_ePlace;
    m_nBytes = l_nBytes;
    cResourceLog::f_Note(true, m_strFile, m_ePlace, m_nBytes);
}

void cResourceMark::f_Resize(size_t l_nBytes) {
    if (m_nBytes == 0 || l_nBytes == m_nBytes) return;
    if (l_nBytes == 0) { f_Clear(); return; }
    const bool l_bMore = l_nBytes > m_nBytes;
    cResourceLog::f_Note(l_bMore, m_strFile, m_ePlace, l_bMore ? l_nBytes - m_nBytes : m_nBytes - l_nBytes);
    m_nBytes = l_nBytes;
}

void cResourceMark::f_Clear() {
    if (m_nBytes > 0) cResourceLog::f_Note(false, m_strFile, m_ePlace, m_nBytes);
    m_nBytes = 0;
    m_strFile.clear();
}

}  // namespace toms::res
