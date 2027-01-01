// save_writer.cpp -- see save_writer.h.
#include "save_writer.h"

#include <algorithm>
#include <cstdio>
#include <exception>
#include <utility>

namespace toms {

bool cSaveWriter::f_WriteJob(const sSaveJob& l_oJob, cSaveStore& l_oStore) {
    return f_WriteSlotSave(l_oJob.m_strDir, l_oJob.m_iSlot, l_oJob.m_oMeta, l_oJob.m_oRun, l_oJob.m_iPlayTimeSec, l_oJob.m_strSavedAt,
                           l_oJob.m_strStageName, l_oJob.m_oTowerOf, &l_oStore);
}

#ifdef __EMSCRIPTEN__

cSaveWriter::~cSaveWriter() = default;
void cSaveWriter::f_Ask(sSaveJob l_oJob) { if (!f_WriteJob(l_oJob, m_oStore)) m_bFailed = true; }
void cSaveWriter::f_Wait() {}
bool cSaveWriter::f_TakeFailed() { return std::exchange(m_bFailed, false); }

#else

cSaveWriter::~cSaveWriter() {
    if (!m_oThread.joinable()) return;
    { std::lock_guard<std::mutex> l_oL(m_oLock); m_bEnd = true; }
    m_oWake.notify_all();
    m_oThread.join();
}

void cSaveWriter::f_Ask(sSaveJob l_oJob) {
    std::lock_guard<std::mutex> l_oL(m_oLock);
    m_vJobs.erase(std::remove_if(m_vJobs.begin(), m_vJobs.end(), [&](const sSaveJob& l_oJ) { return l_oJ.m_iSlot == l_oJob.m_iSlot && l_oJ.m_strDir == l_oJob.m_strDir; }), m_vJobs.end());
    m_vJobs.push_back(std::move(l_oJob));
    if (!m_oThread.joinable()) m_oThread = std::thread([this] { f_Run(); });
    m_oWake.notify_one();
}

void cSaveWriter::f_Wait() {
    std::unique_lock<std::mutex> l_oL(m_oLock);
    m_oDone.wait(l_oL, [this] { return m_vJobs.empty() && !m_bBusy; });
}

bool cSaveWriter::f_TakeFailed() {
    std::lock_guard<std::mutex> l_oL(m_oLock);
    return std::exchange(m_bFailed, false);
}

void cSaveWriter::f_Run() {
    std::unique_lock<std::mutex> l_oL(m_oLock);
    for (;;) {
        m_oWake.wait(l_oL, [this] { return m_bEnd || !m_vJobs.empty(); });
        if (m_vJobs.empty()) return;   // the end, and nothing left to write
        const sSaveJob l_oJob = std::move(m_vJobs.front());
        m_vJobs.pop_front();
        m_bBusy = true;
        l_oL.unlock();
        bool l_bOk = false;
        try { l_bOk = f_WriteJob(l_oJob, m_oStore); } catch (const std::exception& l_oE) { fprintf(stderr, "[save_writer] %s\n", l_oE.what()); }
        l_oL.lock();
        m_bBusy = false;
        if (!l_bOk) m_bFailed = true;
        m_oDone.notify_all();
    }
}

#endif

}  // namespace toms
