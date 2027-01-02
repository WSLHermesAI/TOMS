// perf_run.cpp -- see perf_run.h.
#include "perf_run.h"

#include "bgfx_host.h"
#include "game.h"

#include <json.hpp>

#include <algorithm>
#include <cstdio>
#include <deque>
#include <filesystem>

namespace toms::next {

void cPerfRun::f_Start(const std::string& l_strFolder, const std::string& l_strAssetDir, int l_iW, int l_iH) {
    std::error_code l_oEc;
    const std::filesystem::path l_oDir = std::filesystem::absolute(std::filesystem::u8path(l_strFolder), l_oEc);
    std::filesystem::create_directories(l_oDir, l_oEc);
    const nlohmann::json l_jRun = {{"renderer", f_BgfxHostRendererName()}, {"window", {l_iW, l_iH}}, {"assets", l_strAssetDir}};   // name-ok (perf.jsonl's own)
    if (!m_oRecord.f_Open((l_oDir / "perf.jsonl").u8string(), l_jRun)) {   // name-ok (the record's file)
        std::fprintf(stderr, "[perf] cannot write into %s: no recording\n", l_strFolder.c_str());
        return;
    }
    toms::res::cResourceLog::f_Record(true);
    std::string l_strWhy;
    const std::string l_strFfmpeg = l_strAssetDir + "/../../tools/ffmpeg/ffmpeg.exe";   // name-ok (the project's tool, not game data)
    if (m_oVideo.f_Start(l_strFfmpeg, (l_oDir / "perf_video.mp4").u8string(), l_iW, l_iH, l_strWhy)) {   // name-ok
        m_dVideoFromS = m_dNextPictureS = toms::perf::cProfiler::f_NowS();
        f_BgfxHostSetPictureTaker([this](const sHostPicture& l_oP) { m_oVideo.f_Add(l_oP, toms::perf::cProfiler::f_NowS() - m_dVideoFromS); });
        m_oRecord.f_Note({{"k", "video"}, {"t", m_dVideoFromS - m_oRecord.f_StartS()}, {"fps", cRunVideo::m_iFps}});   // name-ok
    } else {
        m_oRecord.f_Note({{"k", "video"}, {"no", l_strWhy}});   // name-ok
        std::fprintf(stderr, "[perf] no video: %s\n", l_strWhy.c_str());
    }
    std::fprintf(stderr, "[perf] recording into %s\n", l_strFolder.c_str());
}

void cPerfRun::f_BeforePresent() {
    m_bAsked = false;
    if (!m_oVideo.f_On()) return;
    const double l_dNow = toms::perf::cProfiler::f_NowS();
    if (l_dNow < m_dNextPictureS) return;
    m_dNextPictureS = std::max(m_dNextPictureS + 1.0 / cRunVideo::m_iFps, l_dNow);
    f_BgfxHostAskPicture();
    m_bAsked = true;
}

void cPerfRun::f_Frame(const ::cGame* l_pGame, double l_dWorkMs, bool l_bHidden) {
    if (!m_oRecord.f_IsOpen()) return;
    const std::deque<toms::perf::sFrameRecord>& l_vH = toms::perf::cProfiler::f_Get().f_History();
    if (l_vH.empty()) return;
    toms::perf::sRecordScene l_oS;
    if (l_pGame) {
        l_oS.m_strState = l_pGame->f_TitleOpen() ? "title" : toms::f_ToString(l_pGame->f_CurrentState());   // name-ok (the record's word)
        l_oS.m_strFloor = l_pGame->f_CurrentStageId();
        if (l_pGame->f_CombatActive())
            for (const std::string& l_strF : l_pGame->f_BattleFoeIds()) l_oS.m_strFoes += (l_oS.m_strFoes.empty() ? "" : "+") + l_strF;
    }
    sBgfxFrameStats l_oStats;
    f_BgfxHostFrameStats(l_oStats);
    l_oS.m_dWorkMs = l_dWorkMs + l_oStats.m_dSubmitMs;
    l_oS.m_bHidden = l_bHidden;
    l_oS.m_bPictured = m_bAsked;
    m_oRecord.f_Resources(toms::res::cResourceLog::f_Take());
    m_oRecord.f_Frame(l_vH.back(), l_oS);
}

void cPerfRun::f_End() {
    if (!m_oRecord.f_IsOpen()) return;
    f_BgfxHostSetPictureTaker(nullptr);
    m_oRecord.f_Resources(toms::res::cResourceLog::f_Take());
    toms::res::cResourceLog::f_Record(false);   // (what the game lets go of as it ends says nothing)
    m_oRecord.f_Close();
    m_oVideo.f_Stop();
    std::fprintf(stderr, "[perf] the recording is done\n");
}

}  // namespace toms::next
