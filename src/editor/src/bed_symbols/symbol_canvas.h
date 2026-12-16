// symbol_canvas.h -- the Symbols tab's picture (bed_symbols.h): the play's area, the circles and the curve, edited by the
// mouse. Private to the Symbols tab.
#pragma once
#include "bed_logic.h"   // bed::sSymPoint

#include <QPointF>
#include <QRectF>
#include <QWidget>

#include <algorithm>

namespace bed {

class cSymbolEditor;

constexpr double g_dAreaW = 560.0, g_dAreaH = 340.0, g_dCircleR = 34.0;   // the play's area and a circle (battle.json plays)
constexpr double g_dStepMs = 300.0;                                       // a new point's time after the last (circleCountMs)

class cSymbolCanvas : public QWidget {
public:
    explicit cSymbolCanvas(cSymbolEditor* l_pEd) : m_pEd(l_pEd) { setMinimumSize(420, 280); setMouseTracking(true); }

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* l_pE) override;
    void mouseMoveEvent(QMouseEvent* l_pE) override;
    void mouseReleaseEvent(QMouseEvent*) override { m_iDrag = -1; }

private:
    QRectF f_Area() const;    // the play's area on the widget (560 x 340, kept in shape)
    QRectF f_Inner() const;   // where a circle's middle may be (inside the area's edge by its radius)
    double f_Scale() const { return f_Area().width() / g_dAreaW; }
    QPointF f_ToWidget(const sSymPoint& l_oP) const {
        const QRectF l_oR = f_Inner();
        return {l_oR.left() + l_oP.m_dX * l_oR.width(), l_oR.top() + l_oP.m_dY * l_oR.height()};
    }
    sSymPoint f_FromWidget(const QPointF& l_oP) const {
        const QRectF l_oR = f_Inner();
        return {std::clamp((l_oP.x() - l_oR.left()) / std::max(1.0, l_oR.width()), 0.0, 1.0),
                std::clamp((l_oP.y() - l_oR.top()) / std::max(1.0, l_oR.height()), 0.0, 1.0)};
    }
    int f_Nearest(const QPointF& l_oP, double l_dMaxPx) const;

    cSymbolEditor* m_pEd;
    int m_iDrag = -1;
};

}  // namespace bed
