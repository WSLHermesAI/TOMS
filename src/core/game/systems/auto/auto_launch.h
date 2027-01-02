// auto_launch.h -- auto-play's offscreen runs (docs/gameplay/34 §3.5): the game itself started again, hidden and silent, with
// one set of settings (`--autoplay=<profile.json> --sim --autoplay-out=<folder>`), its own save folder (TOMS_SAVE_DIR) so
// the player's saves are never touched, its console into run.log. Each run writes result.json and run.txt in its folder
// (cGame::f_AutoWriteResult); the Auto-play panel (auto_panel.h) reads them back.
//
// Its own object (docs/project/12 §8): the panel makes it once and asks it to start runs and how they are going. Windows
// (the desktop first, CLAUDE.md); elsewhere f_Launch says it cannot.
#pragma once
#include "json_fwd.h"
#include <string>
#include <vector>

namespace toms {

struct sAutoJob {
    std::string m_strName;     // the settings' name
    std::string m_strDir;      // its folder: log/autoplay/<time>_<name>
    void* m_pProcess = nullptr;   // (Windows: its process handle)
    bool m_bDone = false;
    int m_iExit = 0;
};

class cAutoLaunch {
public:
    ~cAutoLaunch();
    // A new folder under l_strRoot for these settings (its profile.json written into it), and the game started on it.
    // l_strAssets: the asset folder the game runs from ("" the default). l_bShow: the run in its own game window, drawn
    // (silent, closed at its end: `--autoplay-quit`), not hidden (`--sim`). False: l_strErr says why (the game program
    // missing: no folder made). l_bPerf: shown, at the normal priority, its performance and a video recorded into the folder
    // (`--perf-record`, docs/engine/35): one such run at a time, or they slow each other.
    bool f_Launch(const nlohmann::json& l_jProfile, const std::string& l_strRoot, const std::string& l_strAssets, std::string& l_strErr,
                  bool l_bShow = false, bool l_bPerf = false);
    // A run's record played back (docs/gameplay/34 §6): the game started again, in its own window, on `--replay=<folder>`
    // (its own save folder: <folder>/replay_save). It is not one of the jobs: it closes when the person closes it.
    // A folder of runs (no run.sqlite in it): the game opens the list of its runs (cReplayBrowser, §6.5).
    static bool f_LaunchReplay(const std::string& l_strRunDir, const std::string& l_strAssets, std::string& l_strErr);
    // The game program the runs start ("" this program: the game itself). The battle editor names toms_game.exe.
    static void f_SetGameExe(const std::string& l_strExe);
    void f_Poll();                                    // which runs ended (and how)
    int f_Running() const;
    const std::vector<sAutoJob>& f_Jobs() const { return m_vJobs; }
    void f_StopAll();                                 // ends every run still going (the panel's Stop all)
    static std::string f_FolderName(const std::string& l_strName, int l_iIndex);   // <yyyymmdd_hhmmss>_<n>_<name>
private:
    std::vector<sAutoJob> m_vJobs;
    int m_iCount = 0;
};

}  // namespace toms
