// replay_browser_test.cpp -- the list of runs to play back without the game (replay_browser.h; docs/gameplay/34 §6.5): a
// folder of runs read (newest first, its result.json's profile, seed, stop, game time, highest floor; whether it has a
// record), a folder that is itself a run, a missing folder. Exits 0 on success.
#include "replay_browser.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

namespace fs = std::filesystem;

namespace {
void f_Run(const fs::path& l_oDir, const char* l_pszProfile, int l_iSeed, bool l_bRecord) {
    fs::create_directories(l_oDir);
    std::ofstream(l_oDir / "result.json") << "{\"params\": {\"name\": \"" << l_pszProfile << "\", \"seed\": " << l_iSeed   // name-ok
                                          << "}, \"result\": {\"stop\": \"an ending\", \"gameMs\": 3725000, \"maxFloor\": 35, \"lv\": 27}}";
    if (l_bRecord) std::ofstream(l_oDir / "run.sqlite") << "x";   // name-ok (only its being there is read)
}
}  // namespace

int main() {
    std::error_code l_oEc;
    const fs::path l_oRoot = fs::temp_directory_path(l_oEc) / "toms_replay_browser_test";
    fs::remove_all(l_oRoot, l_oEc);
    f_Run(l_oRoot / "20261213_150207_1_beginner_50_s1", "beginner_50", 1, true);
    f_Run(l_oRoot / "20261214_121916_3_average_70_s2", "average_70", 2, true);
    f_Run(l_oRoot / "20261214_090000_1_old_s1", "old", 1, false);   // made before the records: listed, not playable
    fs::create_directories(l_oRoot / "not_a_run", l_oEc);

    const std::vector<toms::sReplayRow> l_vR = toms::cReplayBrowser::f_Scan(l_oRoot.string());
    CHECK(l_vR.size() == 3, "three runs (a folder with neither file is not one): got " + std::to_string(l_vR.size()));
    if (l_vR.size() == 3) {
        CHECK(l_vR[0].m_strProfile == "average_70" && l_vR[0].m_iSeed == 2, "newest first, its profile and seed");
        CHECK(l_vR[0].m_strWhen == "2026-12-14 12:19", "its time from the folder's name: got " + l_vR[0].m_strWhen);
        CHECK(l_vR[0].m_iGameMs == 3725000 && l_vR[0].m_iMaxFloor == 35 && l_vR[0].m_iLv == 27 && l_vR[0].m_strStop == "an ending", "its result");
        CHECK(l_vR[0].m_bRecord && !l_vR[1].m_bRecord && l_vR[2].m_bRecord, "which have a record");
    }
    const std::vector<toms::sReplayRow> l_vOne = toms::cReplayBrowser::f_Scan((l_oRoot / "20261213_150207_1_beginner_50_s1").string());
    CHECK(l_vOne.size() == 1 && l_vOne[0].m_strProfile == "beginner_50", "a folder that is itself a run: that run");
    CHECK(toms::cReplayBrowser::f_Scan((l_oRoot / "missing").string()).empty(), "a missing folder: none");

    toms::cReplayBrowser l_oB;
    l_oB.f_SetRoot(l_oRoot.string());
    CHECK(l_oB.f_Rows().size() == 3 && l_oB.f_Root() == l_oRoot.string(), "f_SetRoot reads it at once");

    fs::remove_all(l_oRoot, l_oEc);
    std::printf(g_iFail ? "replay_browser_test: %d failed\n" : "replay_browser_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
