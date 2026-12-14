// bed_play_tools.h -- the battle editor's auto-play tools (docs/gameplay/34 §6.6; the owner, 2026-12-14: "replay control go
// with battle editor", "F9 and F7 should move to BattleEditor", "make battle editor run the same resolution in replay
// mode"). Three tabs and a bar, each its own object, over the editor's game view (cBgfxViewport):
//
//   cReplayTab     the runs of a folder (log/autoplay, or one chosen); a double-click plays one, at the speed chosen, in
//                  the game view, which starts again in replay mode (the design canvas pinned at 1280 x 720, no 3D
//                  battle stage, no opening story: the way the run was made).
//   cReplayBar     under the game view while a replay plays: play / pause, the speed, the clock, the timeline
//                  (cReplayTimeline: floors named, fights, talks, the stop; drag its playhead, it jumps when let go),
//                  where the game went another way, Stop.
//   cTuningTab     the F9 panel: the fight's monsters, their numbers in the fight and in enemies.json; pause the fight,
//                  change them, Apply (this fight), Save (enemies.json and the tuning log).
//   cAutoPlayTab   the F7 panel: the settings (a ready-made one from data/autoplay.json, changed by hand), auto-play here
//                  in the game view, runs offscreen (toms_game.exe hidden), the results, compared side by side.
//
// The game keeps the tools themselves (cRunReplay, cMonsterTuner's file edits, cAutoLaunch, cAutoPanel's reading); these
// are their Qt faces. The game draws none of its own in the editor (cGame::f_SetHostTools(false)); toms_game keeps its own
// replay list and bar (a replay may become a tutorial or a game feature later).
#pragma once
#include "auto_panel.h"      // toms::cAutoPanel (reading runs), toms::cAutoLaunch
#include "monster_tuner.h"   // toms::sTuneFrame
#include "run_replay.h"      // toms::cRunReplay::sMark

#include <QString>
#include <QTimer>
#include <QWidget>

#include <json.hpp>
#include <map>
#include <set>
#include <string>
#include <vector>

class cBgfxViewport;
class cGame;
class QButtonGroup;
class QCheckBox;
class QGroupBox;
class QPushButton;
class QShowEvent;
class QComboBox;
class QDoubleSpinBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSlider;
class QSpinBox;
class QTableWidget;

namespace bed {

// x0.25 .. x32 on a slider of 0 .. 140 (x2 every 20 steps)
float f_SpeedOfSlider(int l_iPos);
int f_SliderOfSpeed(float l_fSpeed);
QString f_Clock(int l_iMs);   // 1:02:03 / 2:03

class cReplayTimeline : public QWidget {
    Q_OBJECT
public:
    explicit cReplayTimeline(QWidget* l_pParent = nullptr);
    void f_SetRun(const std::vector<toms::cRunReplay::sMark>& l_vMarks, int l_iUpdates, int l_iDtMs);
    void f_SetAt(int l_iUpdate, int l_iSeekTo);
    int f_Dragging() const { return m_iDrag; }    // where a held playhead would jump (-1: not held)
    int f_UpdateAtX(double l_dX) const;           // (tests)
    QSize sizeHint() const override { return QSize(600, 64); }
    QSize minimumSizeHint() const override { return QSize(200, 64); }
signals:
    void f_Seek(int l_iUpdate);
protected:
    void paintEvent(class QPaintEvent* l_pE) override;
    void mousePressEvent(class QMouseEvent* l_pE) override;
    void mouseMoveEvent(class QMouseEvent* l_pE) override;
    void mouseReleaseEvent(class QMouseEvent* l_pE) override;
private:
    QRectF f_BarRect() const;
    double f_XOf(int l_iUpdate) const;
    const toms::cRunReplay::sMark* f_NearMark(double l_dX) const;   // a mark within a few pixels
    int f_SnapAt(double l_dX) const;                                 // the update there (a near mark's)
    void f_ShowTip(const QPoint& l_oPos, int l_iUpdate);
    std::vector<toms::cRunReplay::sMark> m_vMarks;
    int m_iUpdates = 1, m_iDtMs = 33, m_iAt = 0, m_iSeekTo = -1, m_iDrag = -1;
};

class cReplayBar : public QWidget {
    Q_OBJECT
public:
    explicit cReplayBar(QWidget* l_pParent = nullptr);
    cReplayTimeline* f_Timeline() const { return m_pTimeline; }
    // its state from the replay (each tick of the Replay tab)
    void f_Show(const toms::cRunReplay& l_oR, bool l_bActive);
    void f_SetRun(const toms::cRunReplay& l_oR);
signals:
    void f_PlayPause();
    void f_SpeedChanged(float l_fSpeed);
    void f_Seek(int l_iUpdate);
    void f_Stop();
    void f_GoOn();
    void f_Pilot();
private:
    QPushButton* m_pPlay = nullptr;
    QSlider* m_pSpeed = nullptr;
    QLabel* m_pSpeedText = nullptr;
    QLabel* m_pClock = nullptr;
    QLabel* m_pWarn = nullptr;
    QWidget* m_pDiverged = nullptr;
    QLabel* m_pDivergedText = nullptr;
    cReplayTimeline* m_pTimeline = nullptr;
    bool m_bSetting = false;
};

class cReplayTab : public QWidget {
    Q_OBJECT
public:
    cReplayTab(cBgfxViewport* l_pView, const QString& l_oRoot, QWidget* l_pParent = nullptr);
    cReplayBar* f_Bar() const { return m_pBar; }   // the window puts it under the game view
    void f_SetRoot(const QString& l_oRoot);
    QString f_Root() const;
    int f_RowCount() const;
    // a run played in the game view (replay mode on); false: l_oErr says why
    bool f_Play(const QString& l_oDir, QString& l_oErr);
    void f_StopReplay();          // replay mode off: the game as it was
    // the keys while a replay plays (the window's shortcuts): Space play / pause, Left / Right the floor before / after,
    // + / - the speed doubled / halved
    void f_TogglePause();
    void f_JumpFloor(bool l_bNext);
    void f_SpeedStep(bool l_bUp);
    float f_StartSpeed() const;
signals:
    void f_ReplayMode(bool l_bOn);   // the window: no auto restart of battles, the view's shape 16:9
private:
    void f_Fill();
    void f_Tick();
    cGame* f_Game() const;
    cBgfxViewport* m_pView = nullptr;
    QLineEdit* m_pRoot = nullptr;
    QLineEdit* m_pFilter = nullptr;
    QSlider* m_pSpeed = nullptr;
    QLabel* m_pSpeedText = nullptr;
    QTableWidget* m_pRuns = nullptr;
    QLabel* m_pSay = nullptr;
    cReplayBar* m_pBar = nullptr;
    QTimer m_oTimer;
    bool m_bWasActive = false;
};

class cTuningTab : public QWidget {
    Q_OBJECT
public:
    explicit cTuningTab(cBgfxViewport* l_pView, QWidget* l_pParent = nullptr);
    int f_FoeCount() const { return (int)m_oFrame.m_vFoes.size(); }
    void f_Tick();   // (tests: at once)
signals:
    void f_Saved(const QString& l_oId);   // enemies.json changed on disk: the editor reads it again
private:
    void f_FillTable();
    cGame* f_Game() const;
    const toms::sTuneFoe* f_Foe() const;
    cBgfxViewport* m_pView = nullptr;
    QCheckBox* m_pPause = nullptr;
    QComboBox* m_pFoe = nullptr;
    QTableWidget* m_pTable = nullptr;
    QLineEdit* m_pWhy = nullptr;
    QLabel* m_pState = nullptr;
    QLabel* m_pLast = nullptr;
    QTimer m_oTimer;
    toms::sTuneFrame m_oFrame;
    std::string m_strFightKey;
    std::map<std::string, toms::tTuneValues> m_mapEdit;   // the New column by monster id
    bool m_bFilling = false;
};

class cAutoPlayTab : public QWidget {
    Q_OBJECT
public:
    cAutoPlayTab(cBgfxViewport* l_pView, const QString& l_oDataDir, const QString& l_oRoot, QWidget* l_pParent = nullptr);
    int f_PresetCount() const { return (int)m_jPresets.size(); }
    bool f_SelectPreset(const QString& l_oName);
    nlohmann::json f_ProfileJson() const;   // the settings as the form has them
    int f_ResultCount() const { return (int)m_vRuns.size(); }
    void f_SetModeForTest(int l_iMode);   // step 1's choice, as a click (0 here, 1 hidden, 2 shown, 3 every)
    void f_Rescan();
signals:
    void f_ReplayRequest(const QString& l_oDir);
private:
    void f_ShowProfile(const nlohmann::json& l_jP);
    void f_Tick();
    void f_FillResults();
    void f_Compare();
    bool f_LaunchOne(nlohmann::json l_jP, bool l_bShow);   // false: m_oOffErr says why
    void f_OpenHelp();   // "? How to use": docs/gameplay/balance/autoplay_help.html in the browser
    void f_UpdateSteps();   // the steps' words and parts for what is chosen
    void f_Start();
    void f_AskUnfinished();   // runs that did not finish: run again, delete or keep (when the tab is shown)
    bool f_IsOurs(const std::string& l_strFolder) const;   // a run this editor started, still going
    cGame* f_Game() const;
protected:
    void showEvent(QShowEvent* l_pEvent) override;
private:
    // step 1's choices
    static constexpr int g_iModeHere = 0, g_iModeHidden = 1, g_iModeShown = 2, g_iModeEvery = 3;
    cBgfxViewport* m_pView = nullptr;
    QString m_oDataDir, m_oRoot;
    nlohmann::json m_jDefaults = nlohmann::json::object(), m_jPresets = nlohmann::json::array();
    float m_fOffscreenSpeed = 8.0f;
    QComboBox* m_pPreset = nullptr;
    QFormLayout* m_pForm = nullptr;
    std::vector<std::pair<std::string, QWidget*>> m_vFields;
    nlohmann::json m_jShown = nlohmann::json::object();   // the profile the form was filled from (its value kinds)
    QButtonGroup* m_pModes = nullptr;   // step 1
    QGroupBox* m_pWho = nullptr;        // step 2
    QLabel* m_pPresetNote = nullptr;
    QPushButton* m_pEdit = nullptr;
    QWidget* m_pFormBox = nullptr;
    QGroupBox* m_pHow = nullptr;        // step 3
    QLabel* m_pRunsLabel = nullptr;
    QLabel* m_pSpeedLabel = nullptr;
    QLabel* m_pHowNote = nullptr;
    QPushButton* m_pStart = nullptr;    // step 4
    QPushButton* m_pStop = nullptr;
    QComboBox* m_pHereSpeed = nullptr;
    QLabel* m_pHere = nullptr;
    QPlainTextEdit* m_pLog = nullptr;
    QSpinBox* m_pRuns = nullptr;
    QLabel* m_pOff = nullptr;
    std::set<std::string> m_setAsked;   // unfinished runs already asked about this session
    QString m_oOffErr;   // the last launch's trouble (or a word to the person)
    QTableWidget* m_pResults = nullptr;
    toms::cAutoLaunch m_oLaunch;
    std::vector<toms::sAutoRunRow> m_vRuns;
    int m_iLastRunning = 0;
    int m_iRescanTicks = 0;   // (f_Tick's half seconds since the last look at the runs)
    QTimer m_oTimer;
};

}  // namespace bed
