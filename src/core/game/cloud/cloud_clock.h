// cloud_clock.h -- when the changed saves go to the cloud (the owner, 2027-01-02; docs/gameplay/59 §3): 5 minutes after the first
// change not sent yet; what changes meanwhile goes with it and starts no clock of its own. A save by hand: at once. Real time.
#pragma once
#include <cstdint>

namespace toms {

class cCloudClock {
public:
    void f_Set(double l_dMinutes) { m_i64WaitMs = (int64_t)(l_dMinutes * 60000.0); }
    void f_Changed(int64_t l_i64NowMs) { if (m_i64DueMs < 0) m_i64DueMs = l_i64NowMs + m_i64WaitMs; }   // 9:03 changed: due at 9:08, 9:04 changes nothing
    void f_AtOnce(int64_t l_i64NowMs) { m_i64DueMs = l_i64NowMs; }
    void f_Stop() { m_i64DueMs = -1; }
    bool f_Waits() const { return m_i64DueMs >= 0; }
    bool f_Take(int64_t l_i64NowMs) {   // true: send now; the next change starts a new wait
        if (m_i64DueMs < 0 || l_i64NowMs < m_i64DueMs) return false;
        m_i64DueMs = -1;
        return true;
    }

private:
    int64_t m_i64WaitMs = 300000, m_i64DueMs = -1;
};

}  // namespace toms
