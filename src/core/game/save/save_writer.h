// save_writer.h -- writes saves in the background (docs/gameplay/55 §4): the game hands it a copy of the run and plays on.
// One save at a time, in order; of several waiting for the same slot only the newest is written. Without threads (the web)
// a save is written when it is asked for.
#pragma once
#include "save_slots.h"

#include <condition_variable>
#include <deque>
#include <mutex>
#include <string>
#include <thread>

namespace toms {

struct sSaveJob {   // a copy: the thread never looks at the game's own data
    std::string m_strDir;
    int m_iSlot = 0;
    sMetaSaveData m_oMeta;
    sRunSaveData m_oRun;
    int m_iPlayTimeSec = 0;
    std::string m_strSavedAt, m_strStageName;
    sTowerOf m_oTowerOf;
};

class cSaveWriter {
public:
    cSaveWriter() = default;
    ~cSaveWriter();   // writes what still waits, then ends
    cSaveWriter(const cSaveWriter&) = delete;
    cSaveWriter& operator=(const cSaveWriter&) = delete;

    void f_Ask(sSaveJob l_oJob);
    void f_Wait();            // until everything asked for is on the disk (before reading a slot, before the game ends)
    bool f_TakeFailed();      // a save could not be written since the last call: it is still to do

private:
    void f_Run();
    static bool f_WriteJob(const sSaveJob& l_oJob, cSaveStore& l_oStore);

    cSaveStore m_oStore;      // only the thread's (without one: f_Ask's)
    std::thread m_oThread;
    std::mutex m_oLock;
    std::condition_variable m_oWake, m_oDone;
    std::deque<sSaveJob> m_vJobs;
    bool m_bBusy = false, m_bEnd = false, m_bFailed = false;
};

}  // namespace toms
