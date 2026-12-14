// replay_browser.h -- the list of auto-play runs to play back (docs/gameplay/34 §6.5): a folder of runs (log/autoplay by
// default, or one chosen with the Windows folder dialog), each run a row (when, profile, seed, how it stopped, game time,
// highest floor, whether it has a record), a filter, and the speed to play at. A double-click on a run (or Play) plays it.
//
// Its own object (docs/project/12 §8): it reads the folders itself and draws its ImGui window; what the person picks goes
// to the game through its event (f_SetOnPick), and the game answers (cGame::f_ReplayBegin). Its rows are read by
// f_Scan, which needs no game (its unit test: replay_browser_test.cpp).
#pragma once
#include <functional>
#include <string>
#include <vector>

namespace toms {

struct sReplayRow {
    std::string m_strDir, m_strFolder;   // its path; its folder's name (<yyyymmdd_hhmmss>_<n>_<profile>_s<seed>)
    std::string m_strWhen;               // "2026-12-14 12:19" from the name ("" when it has none)
    std::string m_strProfile, m_strStop;
    int m_iSeed = 0, m_iGameMs = 0, m_iMaxFloor = 0, m_iLv = 0;
    bool m_bRecord = false;              // run.sqlite there: it can be played back
};

class cReplayBrowser {
public:
    // The folder its runs are in (its sub-folders; or the folder itself when it is a run). Read again at once.
    void f_SetRoot(const std::string& l_strRoot);
    const std::string& f_Root() const { return m_strRoot; }
    void f_Rescan() { m_vRows = f_Scan(m_strRoot); m_iSel = -1; }
    const std::vector<sReplayRow>& f_Rows() const { return m_vRows; }
    // Its rows (newest first), without drawing (the unit test)
    static std::vector<sReplayRow> f_Scan(const std::string& l_strRoot);

    void f_Show(bool l_bOn) { m_bShown = l_bOn; }
    bool f_Shown() const { return m_bShown; }
    float f_Speed() const { return m_fSpeed; }   // the speed a run starts at (x0.25 to x32)
    void f_SetUiScale(float l_fScale) { m_fUiScale = l_fScale < 0.5f ? 0.5f : l_fScale > 4.0f ? 4.0f : l_fScale; }   // drawn larger (x2 by default)
    void f_SetMessage(const std::string& l_strMessage) { m_strMessage = l_strMessage; }   // a line under the list (a run that would not play: why)

    // its event: a run picked (its folder, the speed); the game plays it
    void f_SetOnPick(std::function<void(const std::string&, float)> l_fn) { m_fnPick = std::move(l_fn); }
    // its window (ImGui), in the middle of a screen this size
    void f_Draw(float l_fScreenW, float l_fScreenH);

private:
    bool f_ChooseFolder();   // the Windows folder dialog (false: none chosen, or not Windows)
    std::string m_strRoot = "log/autoplay";   // name-ok (the auto-play runs' folder)
    std::vector<sReplayRow> m_vRows;
    int m_iSel = -1;
    bool m_bShown = false, m_bScanned = false;
    float m_fSpeed = 1.0f, m_fUiScale = 2.0f;
    char m_szFilter[96] = {};
    char m_szRoot[512] = {};
    std::string m_strMessage;
    std::function<void(const std::string&, float)> m_fnPick;
};

}  // namespace toms
