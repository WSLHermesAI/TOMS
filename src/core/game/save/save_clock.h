// save_clock.h -- when a changed run is written (docs/gameplay/55 §4): once nothing has changed for quietSeconds, or at the
// latest after maxWaitSeconds (walking changes the run all the time). data/save.json; no disk, no game.
#pragma once

namespace toms {

class cSaveClock {
public:
    void f_Set(double l_dQuietS, double l_dMaxS) { m_dQuietMs = 1000.0 * (l_dQuietS > 0.0 ? l_dQuietS : 0.0); m_dMaxMs = 1000.0 * (l_dMaxS > l_dQuietS ? l_dMaxS : l_dQuietS); }
    void f_Changed() { if (!m_bDirty) m_dWaitedMs = 0.0; m_bDirty = true; m_dQuietForMs = 0.0; }
    void f_Clean() { m_bDirty = false; }   // written, or nothing to write
    bool f_Dirty() const { return m_bDirty; }
    bool f_Tick(int l_iDtMs) {             // true: write it now
        if (!m_bDirty) return false;
        m_dQuietForMs += l_iDtMs;
        m_dWaitedMs += l_iDtMs;
        return m_dQuietForMs >= m_dQuietMs || m_dWaitedMs >= m_dMaxMs;
    }

private:
    double m_dQuietMs = 30000.0, m_dMaxMs = 120000.0;
    double m_dQuietForMs = 0.0, m_dWaitedMs = 0.0;
    bool m_bDirty = false;
};

}  // namespace toms
