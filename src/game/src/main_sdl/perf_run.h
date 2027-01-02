// perf_run.h -- --perf-record=<folder>: the whole run's performance and its video into that folder (docs/engine/35).
// perf.jsonl (perf_record.h: numbers, places, slow frames, files loaded and let go) and perf_video.mp4 (run_video.h), on one
// clock. The battle editor's auto-play starts runs with it and makes the page of them (tools/balance/make_perf_report.py).
#pragma once

#include "perf_record.h"
#include "run_video.h"

#include <string>

class cGame;

namespace toms::next {

class cPerfRun {
public:
    ~cPerfRun() { f_End(); }
    // Before the game's first load, bgfx ready. l_strAssetDir: assets/media (ffmpeg is in the project's tools); the window's size
    void f_Start(const std::string& l_strFolder, const std::string& l_strAssetDir, int l_iW, int l_iH);
    void f_BeforePresent();   // every frame, before f_BgfxHostFrame: a picture asked for when the next is due
    // ... and after it. l_dWorkMs: the game's update and draw calls, on the processor
    void f_Frame(const ::cGame* l_pGame, double l_dWorkMs, bool l_bHidden);
    void f_End();             // while bgfx is up

private:
    toms::perf::cPerfRecord m_oRecord;
    cRunVideo m_oVideo;
    double m_dVideoFromS = 0.0, m_dNextPictureS = 0.0;
    bool m_bAsked = false;
};

}  // namespace toms::next
