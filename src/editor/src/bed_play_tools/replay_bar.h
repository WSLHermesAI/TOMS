// replay_bar.h -- a replay's bar under the game view: play / pause, the clock, the speed, and the timeline of its marks
// (floors, fights, talks) to click or drag (docs/gameplay/34 §6.6).
#pragma once
#include "run_replay.h"   // toms::cRunReplay::sMark

#include <QWidget>

#include <vector>

class QLabel;
class QPushButton;
class QSlider;

namespace bed {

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

}  // namespace bed
