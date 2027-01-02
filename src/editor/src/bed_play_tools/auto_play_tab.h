// auto_play_tab.h -- the battle editor's Auto-play tab (F7): the steps (what, how many, which player, start), the started
// runs live, and the saved runs' results (docs/gameplay/34 §6.6).
#pragma once
#include "auto_launch.h"   // toms::cAutoLaunch
#include "auto_panel.h"    // toms::sAutoRunRow

#include <QString>
#include <QTimer>
#include <QWidget>

#include <json.hpp>
#include <set>
#include <string>
#include <utility>
#include <vector>

class cBgfxViewport;
class cGame;
class QButtonGroup;
class QCheckBox;
class QComboBox;
class QFormLayout;
class QGroupBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QShowEvent;
class QSpinBox;
class QSplitter;
class QTableWidget;
class QVBoxLayout;

namespace bed {

class cRunLogs;      // bed_run_logs.h
class cRunPlayers;   // bed_auto_parts.h
class cRunReport;
class cPerfRuns;     // bed_perf_runs.h

class cAutoPlayTab : public QWidget {
    Q_OBJECT
public:
    cAutoPlayTab(cBgfxViewport* l_pView, const QString& l_oDataDir, const QString& l_oRoot, QWidget* l_pParent = nullptr);
    int f_PresetCount() const { return (int)m_jPresets.size(); }
    bool f_SelectPreset(const QString& l_oName);
    nlohmann::json f_ProfileJson() const;   // the settings as the form has them
    int f_ResultCount() const { return (int)m_vRuns.size(); }
    std::vector<nlohmann::json> f_RunProfiles() const;   // the settings Start gives each run (its player, its seed)
    void f_SetModeForTest(int l_iMode);   // step 1's choice, as a click (0 here, 1 hidden, 2 shown, 3 every, 4 take turns)
    // the game view now has another game (a test battle, a scenario): take turns begins a new game at its next Start
    void f_ForgetGame() { m_bTurnsGame = false; f_UpdateSteps(); }
    void f_Rescan();
signals:
    void f_ReplayRequest(const QString& l_oDir);
    void f_AutoPlayHere();   // auto-play starts in the game view: the window turns its test battle's auto restart off
private:
    // the tab, part by part (auto_play_steps.cpp)
    void f_BuildWhat(QVBoxLayout* l_pSteps);      // step 1
    void f_BuildHow(QVBoxLayout* l_pSteps);       // step 2
    void f_BuildWho(QVBoxLayout* l_pSteps);       // step 3
    void f_BuildGo(QVBoxLayout* l_pSteps);        // the last step
    void f_BuildRunLogs();                        // the started runs, live
    void f_BuildResults();                        // (auto_play_results.cpp)
    void f_LoadPresets();                         // data/autoplay.json
    void f_ShowProfile(const nlohmann::json& l_jP);
    void f_Tick();
    void f_FillResults();
    void f_Compare();
    bool f_LaunchOne(nlohmann::json l_jP, bool l_bShow, bool l_bPerf = false);   // false: m_oOffErr says why
    void f_LaunchWaiting();   // the next run to record, when none is going
    void f_OpenHelp();   // "? How to use": docs/gameplay/balance/autoplay_help.html in the browser
    void f_UpdateSteps();   // the steps' words and parts for what is chosen
    void f_Start();
    void f_ShowRunLogs();
    nlohmann::json f_PresetJson(int l_iAt) const;   // the player list's entry (0: the defaults)
    std::vector<int> f_TickedRows() const;
    int f_PickedRow() const;   // the selected row, else the only ticked one, else -1
    void f_ReplayPicked();
    void f_ReportTicked();
    void f_PerfPicked();      // the selected run's performance page
    void f_ShowPage(bool l_bOk, const QString& l_oPageOrWhy);   // a page is made (opened), or why not
    void f_AskUnfinished();   // runs that did not finish: run again, delete or keep (when the tab is shown)
    bool f_IsOurs(const std::string& l_strFolder) const;   // a run this editor started, still going
    cGame* f_Game() const;
protected:
    void showEvent(QShowEvent* l_pEvent) override;
private:
    // step 1's choices
    static constexpr int g_iModeHere = 0, g_iModeHidden = 1, g_iModeShown = 2, g_iModeEvery = 3;
    // auto-play and the person take turns in the game view: Start goes on from where the game is, Stop hands the hero
    // back; nothing recorded or saved (the owner, 2026-12-18)
    static constexpr int g_iModeTakeTurns = 4;
    bool f_InView() const;               // a mode that plays in the game view (here, take turns)
    bool m_bTurnsGame = false;           // take turns: the game in the view is the one it started (else a new game first)
    cBgfxViewport* m_pView = nullptr;
    QString m_oDataDir, m_oRoot;
    nlohmann::json m_jDefaults = nlohmann::json::object(), m_jPresets = nlohmann::json::array();
    float m_fOffscreenSpeed = 8.0f;
    QComboBox* m_pPreset = nullptr;
    QFormLayout* m_pForm = nullptr;
    std::vector<std::pair<std::string, QWidget*>> m_vFields;
    nlohmann::json m_jShown = nlohmann::json::object();   // the profile the form was filled from (its value kinds)
    QButtonGroup* m_pModes = nullptr;   // step 1
    QGroupBox* m_pWho = nullptr;        // step 3
    QLabel* m_pFirstLabel = nullptr;    // "Run 1:" when each run has its own player
    cRunPlayers* m_pRunPlayers = nullptr;
    QLabel* m_pPresetNote = nullptr;
    QPushButton* m_pEdit = nullptr;
    QWidget* m_pFormBox = nullptr;
    QGroupBox* m_pHow = nullptr;        // step 2
    QLabel* m_pRunsLabel = nullptr;
    QLabel* m_pSpeedLabel = nullptr;
    QLabel* m_pHowNote = nullptr;
    cPerfRuns* m_pPerf = nullptr;       // record their performance (docs/engine/35)
    QGroupBox* m_pGo = nullptr;         // the last step
    QPushButton* m_pStart = nullptr;
    QPushButton* m_pStop = nullptr;
    QComboBox* m_pHereSpeed = nullptr;
    QPushButton* m_pPause = nullptr;    // here: Pause / Continue (also the Pause key in the game view)
    QLabel* m_pTargetLabel = nullptr;
    QComboBox* m_pTarget = nullptr;     // "until": a run flag (each chest's in its list), "" none (docs/gameplay/34 §3.7)
    QCheckBox* m_pChestKeys = nullptr;  // "chestKeys": each chest's key given at the start
    QLabel* m_pHere = nullptr;
    QPlainTextEdit* m_pLog = nullptr;
    QSpinBox* m_pRuns = nullptr;
    QLabel* m_pOff = nullptr;
    std::set<std::string> m_setAsked;   // unfinished runs already asked about this session
    QString m_oOffErr;   // the last launch's trouble (or a word to the person)
    QGroupBox* m_pLogsBox = nullptr;    // the started runs: what each is doing (hidden until the first start)
    cRunLogs* m_pRunLogs = nullptr;
    QSplitter* m_pSplit = nullptr;
    QTableWidget* m_pResults = nullptr;
    QLabel* m_pResSay = nullptr;        // what the results' buttons did, or need
    QPushButton* m_pReportBtn = nullptr;
    cRunReport* m_pReport = nullptr;
    toms::cAutoLaunch m_oLaunch;
    std::vector<toms::sAutoRunRow> m_vRuns;
    int m_iLastRunning = 0;
    int m_iRescanTicks = 0;   // (f_Tick's half seconds since the last look at the runs)
    QTimer m_oTimer;
};

}  // namespace bed
