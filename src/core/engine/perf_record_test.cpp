// perf_record_test.cpp -- perf_record.h and resource_log.h: what a run's performance file says (docs/engine/35). Exits 0 on success.
#include "perf_record.h"

#include <json.hpp>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>

namespace {
int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)
}  // namespace

int main() {
    using namespace toms;
    using res::cResourceLog;
    using res::cResourceMark;
    using res::eMemoryPlace;
    {   // marks: nothing without a recording; over 100 KB only; gone with their owner; moved, not copied
        { cResourceMark l_oM; l_oM.f_Set("a.png", eMemoryPlace::Video, 1 << 20); }
        CHECK(cResourceLog::f_Take().empty(), "no recording: nothing noted");
        cResourceLog::f_Record(true);
        {
            cResourceMark l_oSmall, l_oBig;
            l_oSmall.f_Set("small.json", eMemoryPlace::Ram, 50 * 1024);
            l_oBig.f_Set("big.glb", eMemoryPlace::Ram, 900 * 1024);
            l_oBig.f_Resize(300 * 1024);
            cResourceMark l_oMoved = std::move(l_oBig);
        }
        const std::vector<res::sResourceEvent> l_vE = cResourceLog::f_Take();
        CHECK(l_vE.size() == 3, "the big one only: here, a part gone, gone");
        CHECK(l_vE.size() == 3 && l_vE[0].m_bAdded && l_vE[0].m_nBytes == 900 * 1024 && !l_vE[1].m_bAdded && l_vE[1].m_nBytes == 600 * 1024 && !l_vE[2].m_bAdded &&
              l_vE[2].m_nBytes == 300 * 1024 && l_vE[2].m_strFile == "big.glb", "what came is what went");
        CHECK(cResourceLog::f_Take().empty(), "taken once");
    }
    const std::filesystem::path l_oDir = std::filesystem::path("../Build/tmp/perf_record_test");
    std::filesystem::create_directories(l_oDir);
    const std::string l_strFile = (l_oDir / "perf.jsonl").u8string();
    perf::cPerfRecord l_oRec;
    CHECK(l_oRec.f_Open(l_strFile, {{"renderer", "test"}}), "the file is made");
    const double l_dStart = l_oRec.f_StartS();
    const auto l_fnFrame = [&](double l_dAt, uint32_t l_uDraws, const char* l_pszFloor, double l_dCopyMs = 0.0) {
        perf::sFrameRecord l_oR;
        l_oR.m_dEndS = l_dStart + l_dAt;
        l_oR.m_oGpu.m_uDrawCalls = l_uDraws;
        l_oR.m_oGpu.m_dGpuMs = l_uDraws == 900 ? 743749.0 : 4.0;   // (the card's clock jumped)
        l_oR.m_oGpu.m_u64Triangles = l_uDraws * 1000ull;
        l_oR.m_oGpu.m_oMemory.m_u64Used = 512ull << 20;
        l_oR.m_vSections = {{"update.game", 3.0, 1}, {"render.walk3d", 70.0, 1}, {perf::section::g_pszFramePresent, 1.0 + l_dCopyMs, 1}};
        perf::sRecordScene l_oS;
        l_oS.m_strState = "walk";
        l_oS.m_strFloor = l_pszFloor;
        l_oS.m_dWorkMs = 5.0;
        l_oS.m_bPictured = l_dCopyMs > 0.0;
        l_oRec.f_Frame(l_oR, l_oS);
    };
    for (int l_iI = 1; l_iI <= 20; l_iI++) l_fnFrame(0.0166 * l_iI, l_iI == 3 ? 900 : 100, "F01", l_iI == 5 ? 10.0 : 0.0);   // a third of a second
    l_fnFrame(0.532, 100, "F02");    // another place, after a 200 ms frame
    l_oRec.f_Resources({{l_dStart + 0.4, true, eMemoryPlace::Video, 5 << 20, "fire.ktx"}});
    l_oRec.f_Close();

    std::map<std::string, int> l_mapKinds;
    int l_iFrames = 0, l_iMostDraws = 0;
    bool l_bGpuOk = true;
    double l_dMsAll = 0, l_dCopyAll = 0;
    nlohmann::json l_jSlow, l_jRes, l_jHead;
    std::ifstream l_oF(std::filesystem::u8path(l_strFile));
    for (std::string l_strLine; std::getline(l_oF, l_strLine);) {
        const nlohmann::json l_jL = nlohmann::json::parse(l_strLine, nullptr, false);
        CHECK(l_jL.is_object(), "each line is JSON");
        if (!l_jL.is_object()) continue;
        const std::string l_strK = l_jL.value("k", std::string());
        l_mapKinds[l_strK]++;
        if (l_strK == "s") { l_iFrames += l_jL["v"][2].get<int>(); l_bGpuOk = l_bGpuOk && l_jL["v"][7] == 4.0; l_dMsAll += l_jL["v"][2].get<int>() * l_jL["v"][3].get<double>(); l_dCopyAll += l_jL["v"][13].get<double>(); l_iMostDraws = std::max(l_iMostDraws, l_jL["v"][8].get<int>()); }
        if (l_strK == "slow") l_jSlow = l_jL;
        if (l_strK == "r") l_jRes = l_jL;
        if (l_strK == "run") l_jHead = l_jL;
    }
    l_oF.close();
    CHECK(l_jHead.value("renderer", std::string()) == "test", "the head");
    CHECK(l_iFrames == 21 && l_dMsAll > 520 && l_dMsAll < 524, "every frame is in a row, and all the game's time");
    CHECK(l_dCopyAll > 9.9 && l_dCopyAll < 10.1, "what copying the video's picture took is kept apart");
    CHECK(l_mapKinds["s"] >= 4 && l_mapKinds["s"] <= 6, "a row a tenth of a second");
    CHECK(l_bGpuOk, "a jump of the card's clock is not a frame's time");
    CHECK(l_iMostDraws == 900, "a row keeps its most draws");
    CHECK(l_mapKinds["c"] == 2, "two places");
    CHECK(l_mapKinds["slow"] == 1 && l_jSlow["top"][0][0] == "render.walk3d", "the slow frame, its costliest part first");
    CHECK(l_mapKinds["r"] == 1 && l_jRes["in"] == "vram" && l_jRes["b"] == (5 << 20) && l_jRes["f"] == "fire.ktx", "the file");
    CHECK(l_mapKinds["end"] == 1, "and its end");
    cResourceLog::f_Record(false);
    std::error_code l_oEc;
    std::filesystem::remove_all(l_oDir, l_oEc);
    std::printf(g_iFail ? "perf_record_test: %d failed\n" : "perf_record_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
