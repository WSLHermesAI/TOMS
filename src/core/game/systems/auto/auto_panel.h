// auto_panel.h -- the Auto-play panel (F7; docs/gameplay/34 §3.5; the owner, 2026-12-13: "make a adjust UI to run with off
// screen, the result will show the parameters to run so user can compare different setting and result to find proper
// gameplay value").
//
//   Settings   every auto-play setting (sAutoProfile), from a ready-made one in data/autoplay.json or changed by hand.
//   Here       auto-play in this game, on screen, at a speed (x0.25 .. x32), with Pause / Continue (also the Pause
//              key) and Stop; what it is doing now. A quick check: a target ("until", a run flag such as
//              chest.opened.chest_f05) stops it, done, when the game sets it.
//   Offscreen  the game started again hidden and silent with these settings (auto_launch.h), N times with seeds in a row,
//              or every ready-made setting at once; its own save folder; results in log/autoplay/<time>_<n>_<name>/.
//   Results    every run found there: its settings and what happened in one row (time, highest floor, Lv, fights,
//              deaths, HP lost, the answers' share, why it stopped); a row's floors; the rows ticked side by side, each
//              setting and result in a line, what differs marked.
//
// Its own object (docs/project/12 §8): the game makes it once, hands it autoplay.json (f_SetPresets) and each frame what
// it shows of the run here (sAutoPanelFrame); it tells the game by events: start here (f_SetOnStart), stop
// (f_SetOnStop), the speed (f_SetOnSpeed), pause (f_SetOnPause). It draws with ImGui (English only: ImGui's font has no CJK).
#pragma once
#include "auto_launch.h"
#include "auto_pilot.h"

#include <functional>
#include <json.hpp>
#include <set>
#include <string>
#include <vector>

namespace toms {

// What the panel shows of the run in this game
struct sAutoPanelFrame {
    bool m_bRunning = false;
    bool m_bPaused = false;           // the run waits (Pause)
    std::string m_strStop;            // why it stopped ("" not yet / never ran)
    std::string m_strGoal;            // what it is going for
    std::string m_strUntil;           // the run's target ("" none)
    std::string m_strFloor;
    int m_iGameMs = 0, m_iFights = 0, m_iMaxFloor = 0, m_iDetour = 0;
    float m_fSpeed = 1.0f;
    const std::vector<std::string>* m_pLog = nullptr;   // its last lines
    std::string m_strAssetDir;        // handed to the offscreen runs
};

// One run read back from its folder
struct sAutoRunRow {
    std::string m_strDir, m_strFolder;
    nlohmann::json m_jParams, m_jResult, m_jFloors;
    bool m_bFinished = false;          // result.json there
    bool m_bRecord = false;            // run.sqlite there (its game started)
    long long m_llQuietS = -1;         // seconds since its folder's newest file was written (-1: none)
};

// A run with no result yet: still going, or why not (the owner, 2026-12-14: "(running)" on runs that never started)
enum class eAutoRunState { Done, Running, NotStarted, Stopped };

class cAutoPanel {
public:
    // ---- data in
    void f_SetPresets(const nlohmann::json& l_jAutoplay);   // data/autoplay.json
    void f_SetRoot(const std::string& l_strRoot) { m_strRoot = l_strRoot; }   // log/autoplay
    // the targets offered in a list (run flags: each chest revealed / opened); any other can be typed
    void f_SetTargets(std::vector<std::string> l_vFlags) { m_vTargets = std::move(l_vFlags); }
    // ---- events out
    void f_SetOnStart(std::function<void(const sAutoProfile&)> l_fnOn) { m_fnStart = std::move(l_fnOn); }
    void f_SetOnStop(std::function<void()> l_fnOn) { m_fnStop = std::move(l_fnOn); }
    void f_SetOnSpeed(std::function<void(float)> l_fnOn) { m_fnSpeed = std::move(l_fnOn); }
    void f_SetOnPause(std::function<void(bool)> l_fnOn) { m_fnPause = std::move(l_fnOn); }   // true: pause; false: continue
    static const std::vector<float>& f_Speeds();            // the Here tab's speeds: x0.25 .. x32

    bool& f_Shown() { return m_bShown; }
    void f_Draw(const sAutoPanelFrame& l_oF);
    void f_Rescan();                                        // log/autoplay/*/ read again

    // ---- without ImGui (unit tests)
    static sAutoRunRow f_ReadRun(const std::string& l_strDir);
    // Running: one of ours not ended (l_bOurs), or its record written in the last g_iQuietS seconds (a run started by
    // another session); else NotStarted (no record: its game never began, see run.log) or Stopped (closed or crashed).
    static constexpr int g_iQuietS = 30;
    static eAutoRunState f_State(const sAutoRunRow& l_oR, bool l_bOurs);
    static const char* f_StateShort(eAutoRunState l_eS);   // the time column: "(running)", "(did not start)", "(stopped)"
    static const char* f_StateWhy(eAutoRunState l_eS);     // the "how it stopped" column
    // The settings' and results' lines of a comparison: [label, value per run]; what differs is marked by the caller
    static std::vector<std::pair<std::string, std::vector<std::string>>> f_CompareLines(const std::vector<const sAutoRunRow*>& l_vRuns);
    static std::string f_Hms(int l_iMs);

private:
    void f_DrawSettings();
    void f_DrawHere(const sAutoPanelFrame& l_oF);
    void f_DrawOffscreen(const sAutoPanelFrame& l_oF);
    void f_DrawResults();
    void f_LaunchOne(const sAutoProfile& l_oP, const std::string& l_strAssets);

    bool m_bShown = false;
    std::string m_strRoot = "log/autoplay";
    nlohmann::json m_jPresets = nlohmann::json::array();
    sAutoProfile m_oDefaults, m_oEdit;
    int m_iPreset = -1;
    float m_fOffscreenSpeed = 8.0f;
    int m_iRuns = 1;                  // offscreen: this many, seeds in a row
    char m_arrRamp[128] = {0}, m_arrSteps[64] = {0}, m_arrName[64] = {0}, m_arrStopAt[32] = {0}, m_arrUntil[96] = {0};
    float m_fHereSpeed = 1.0f;        // the speed a run here starts at
    std::vector<std::string> m_vTargets;
    cAutoLaunch m_oLaunch;
    std::string m_strMessage;
    std::vector<sAutoRunRow> m_vRuns;
    std::set<std::string> m_setTicked;   // folders ticked for the comparison
    std::string m_strOpen;               // the folder whose floors show
    std::string m_strAssets;             // the frame's asset folder (a replay is started on it too)
    std::string m_strReplayMsg;          // the Replay button's answer
    int m_iLastRunning = 0;
    bool m_bScanned = false;
    std::function<void(const sAutoProfile&)> m_fnStart;
    std::function<void()> m_fnStop;
    std::function<void(float)> m_fnSpeed;
    std::function<void(bool)> m_fnPause;
};

}  // namespace toms
