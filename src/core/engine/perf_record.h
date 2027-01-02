// perf_record.h -- a run's performance over its whole length, written as it goes (docs/engine/35_PERF_RECORDING.md).
//
// The host hands it each frame's record (perf.h), where the game is, and what was loaded or let go (resource_log.h); it writes
// perf.jsonl into the run's folder, a line a fact: a row of numbers each tenth of a second, a line when the place changes, one
// for each slow frame with its costliest parts, one for each file. A run cut short leaves all up to its last second.
// tools/balance/make_perf_report.py makes the page of it.
#pragma once

#include "json_fwd.h"
#include "perf.h"
#include "resource_log.h"

#include <cstdio>
#include <string>
#include <vector>

namespace toms::perf {

// Where the game is, and what the frame cost the processor (without the wait for the screen)
struct sRecordScene {
    std::string m_strState, m_strFloor, m_strFoes;
    double m_dWorkMs = 0.0;
    bool m_bHidden = false;      // the window is minimized: its numbers are not a player's
    bool m_bPictured = false;    // this frame was copied for the video: the copying's time is taken off it
};

class cPerfRecord {
public:
    static constexpr double m_dRowS = 0.1;       // a row of numbers
    static constexpr double m_dSlowMs = 50.0;    // a frame this long (under 20 fps) gets a line of its own
    static constexpr double m_dMostCopyMs = 40.0;   // copying a picture never takes this long: a wait over it is the game's own

    cPerfRecord() = default;
    ~cPerfRecord() { f_Close(); }
    cPerfRecord(const cPerfRecord&) = delete;
    cPerfRecord& operator=(const cPerfRecord&) = delete;

    bool f_Open(const std::string& l_strFile, const nlohmann::json& l_jRun);   // l_jRun: what the page's head says
    bool f_IsOpen() const { return m_pFile != nullptr; }
    double f_StartS() const { return m_dStartS; }    // its time 0, on cProfiler::f_NowS()'s clock
    void f_Frame(const sFrameRecord& l_oR, const sRecordScene& l_oScene);
    void f_Resources(const std::vector<res::sResourceEvent>& l_vEvents);
    void f_Note(const nlohmann::json& l_jLine);      // one more line (the video's start)
    void f_Close();

private:
    void f_Row();
    double f_CopyMs(const sFrameRecord& l_oR, bool l_bPictured);   // what copying the picture added to this frame
    double f_At(double l_dNowS) const { return l_dNowS - m_dStartS; }

    // The card's time of a frame. Its clock jumps now and then (the driver says "disjoint", bgfx does not pass it on): a time the
    // last few frames had no room for is not one, and the one before stands.
    double f_GpuMs(double l_dMeasured, double l_dFrameMs);

    std::FILE* m_pFile = nullptr;
    double m_dStartS = 0.0, m_dFlushS = 0.0;
    std::string m_strScene;
    // the row being gathered
    double m_dRowFrom = 0.0, m_dRowTo = 0.0;
    int m_iFrames = 0;
    double m_dMs = 0.0, m_dMaxMs = 0.0, m_dWork = 0.0, m_dMaxWork = 0.0, m_dGpu = 0.0;
    double m_dCopy = 0.0;
    double m_arrLastMs[4] = {};      // the last frames' whole times, the newest in m_iLastMs
    int m_iLastMs = 0;
    double m_dGoodGpu = 0.0;
    double m_dUsualPresent = 0.0;   // the last wait for the screen of a frame that was not copied
    sGpuFrame m_oMost;           // its most draws and triangles; the last memory numbers
};

}  // namespace toms::perf
