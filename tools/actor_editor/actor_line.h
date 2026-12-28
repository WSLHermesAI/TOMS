// actor_line.h -- the clip's time line: its length, with the blow and what is bound to it as marks. Drag a mark to move it, drag
// anywhere else to look at a moment. It is given what to show and tells what was done.
#pragma once
#include <QColor>
#include <QString>
#include <QWidget>

#include <functional>
#include <vector>

namespace toms::next {

class cActorLine : public QWidget {
public:
    struct sMark { int m_iMs = 0, m_iFlightMs = 0; QString m_oText; QColor m_oColor; };   // flight: an arrow's way from here
    explicit cActorLine(QWidget* l_pParent = nullptr);
    void f_Set(int l_iLongMs, int l_iBlowMs, const QString& l_oBlow, std::vector<sMark> l_vMarks, int l_iPicked);   // blow -1: none
    void f_SetNow(float l_fMs);

    std::function<void(float)> m_fnSeek;
    std::function<void(int)> m_fnPick;                             // a mark, by its place in the list
    std::function<void(int, int)> m_fnMove;                        // a mark and its new time; -1: the blow
    std::function<void()> m_fnDone;                                // the mouse is up

    QPoint f_MarkAt(int l_iMark) const;                            // -1: the blow (the self-test)
    int f_XOf(float l_fMs) const;

protected:
    void paintEvent(QPaintEvent* l_pE) override;
    void mousePressEvent(QMouseEvent* l_pE) override;
    void mouseMoveEvent(QMouseEvent* l_pE) override;
    void mouseReleaseEvent(QMouseEvent* l_pE) override;

private:
    static constexpr int m_iBlow = -1, m_iNothing = -2, m_iTime = -3;
    int f_Under(const QPoint& l_oP) const;
    int f_Top() const;                                             // the numbers' height
    int f_RowHeight() const;
    int f_RowOf(int l_iMark) const;
    int f_MsAt(int l_iX) const;
    int m_iLongMs = 1, m_iBlowMs = -1, m_iPicked = -1, m_iDragged = m_iNothing;
    float m_fNowMs = 0.0f;
    bool m_bMoving = false;
    QPoint m_oDown;
    QString m_oBlow;
    std::vector<sMark> m_vMarks;
};

}  // namespace toms::next
