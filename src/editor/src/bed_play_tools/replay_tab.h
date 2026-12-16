// replay_tab.h -- the battle editor's Replay tab: the runs of a folder, and one played back in the game view
// (docs/gameplay/34 §6.6).
#pragma once
#include <QString>
#include <QTimer>
#include <QWidget>

class cBgfxViewport;
class cGame;
class QLabel;
class QLineEdit;
class QSlider;
class QTableWidget;

namespace bed {

class cReplayBar;   // replay_bar.h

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

}  // namespace bed
