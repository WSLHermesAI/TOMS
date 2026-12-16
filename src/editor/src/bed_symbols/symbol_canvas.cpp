// symbol_canvas.cpp -- see symbol_canvas.h.
#include "symbol_canvas.h"
#include "bed_symbols.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>

namespace bed {

QRectF cSymbolCanvas::f_Area() const {
    const double l_dW = width() - 24.0, l_dH = height() - 24.0;
    const double l_dS = std::min(l_dW / g_dAreaW, l_dH / g_dAreaH);
    return QRectF((width() - g_dAreaW * l_dS) * 0.5, (height() - g_dAreaH * l_dS) * 0.5, g_dAreaW * l_dS, g_dAreaH * l_dS);
}

QRectF cSymbolCanvas::f_Inner() const {
    const double l_dR = g_dCircleR * f_Scale();
    return f_Area().adjusted(l_dR, l_dR, -l_dR, -l_dR);
}

int cSymbolCanvas::f_Nearest(const QPointF& l_oP, double l_dMaxPx) const {
    const std::vector<sSymPoint>& l_vP = m_pEd->f_Points();
    int l_iBest = -1;
    double l_dBest = l_dMaxPx;
    for (size_t l_nI = 0; l_nI < l_vP.size(); l_nI++) {
        const QPointF l_oW = f_ToWidget(l_vP[l_nI]);
        const double l_dD = std::hypot(l_oW.x() - l_oP.x(), l_oW.y() - l_oP.y());
        if (l_dD <= l_dBest) { l_dBest = l_dD; l_iBest = (int)l_nI; }
    }
    return l_iBest;
}

void cSymbolCanvas::paintEvent(QPaintEvent*) {
    QPainter l_oP(this);
    l_oP.setRenderHint(QPainter::Antialiasing);
    l_oP.fillRect(rect(), QColor(24, 26, 34));
    const QRectF l_oArea = f_Area(), l_oIn = f_Inner();
    l_oP.fillRect(l_oArea, QColor(36, 40, 54));
    l_oP.setPen(QPen(QColor(60, 66, 86), 1));
    for (int l_iK = 1; l_iK < 10; l_iK++) {   // a 10 % grid of the circles' room
        const double l_dX = l_oIn.left() + l_oIn.width() * l_iK / 10.0, l_dY = l_oIn.top() + l_oIn.height() * l_iK / 10.0;
        l_oP.drawLine(QPointF(l_dX, l_oIn.top()), QPointF(l_dX, l_oIn.bottom()));
        l_oP.drawLine(QPointF(l_oIn.left(), l_dY), QPointF(l_oIn.right(), l_dY));
    }
    l_oP.setPen(QPen(QColor(120, 130, 160), 1));
    l_oP.drawRect(l_oArea);
    l_oP.setPen(QPen(QColor(90, 100, 130), 1, Qt::DashLine));
    l_oP.drawRect(l_oIn);

    const bool l_bCurveMode = m_pEd->f_Mode() == cSymbolEditor::eMode::Curve;
    const double l_dPlay = m_pEd->f_PlayMs();
    // the curve: its control polygon, its LOD line, its points with their times
    const std::vector<sSymPoint>& l_vC = m_pEd->f_Curve();
    if (!l_vC.empty()) {
        l_oP.setPen(QPen(QColor(90, 90, 110), 1, Qt::DotLine));
        for (size_t l_nI = 1; l_nI < l_vC.size(); l_nI++) l_oP.drawLine(f_ToWidget(l_vC[l_nI - 1]), f_ToWidget(l_vC[l_nI]));
        const std::vector<sSymPoint> l_vL = f_CurveLod(l_vC, m_pEd->f_Lod());
        QPainterPath l_oPath(f_ToWidget(l_vL[0]));
        for (size_t l_nI = 1; l_nI < l_vL.size(); l_nI++) l_oPath.lineTo(f_ToWidget(l_vL[l_nI]));
        l_oP.setPen(QPen(l_bCurveMode ? QColor(255, 210, 90) : QColor(150, 130, 80), 2));
        l_oP.drawPath(l_oPath);
        for (size_t l_nI = 0; l_nI < l_vC.size(); l_nI++) {
            const QPointF l_oW = f_ToWidget(l_vC[l_nI]);
            const bool l_bSel = l_bCurveMode && (int)l_nI == m_pEd->f_Selected();
            l_oP.setPen(QPen(l_bSel ? Qt::white : QColor(255, 210, 90), l_bSel ? 2 : 1));
            l_oP.setBrush(l_bCurveMode ? QColor(120, 90, 20) : Qt::NoBrush);
            l_oP.drawRect(QRectF(l_oW.x() - 5, l_oW.y() - 5, 10, 10));
            if (l_bCurveMode) {
                l_oP.setPen(QColor(255, 220, 140));
                l_oP.drawText(l_oW + QPointF(8, -6), QStringLiteral("%1 · %2ms").arg(l_nI + 1).arg(std::lround(m_pEd->f_CurveMs()[l_nI])));
            }
        }
        if (l_dPlay >= 0.0 && m_pEd->f_CurveMs().size() == l_vC.size()) {   // the dot running along it
            const sSymPoint l_oAt = f_CurveAt(l_vL, f_CurveLodTimes(m_pEd->f_CurveMs(), m_pEd->f_Lod()), l_dPlay);
            l_oP.setPen(Qt::NoPen);
            l_oP.setBrush(QColor(255, 240, 160));
            l_oP.drawEllipse(f_ToWidget(l_oAt), 6, 6);
        }
    }
    // the circles: their numbers, their times; lit as they are shown while playing
    const std::vector<sSymPoint>& l_vO = m_pEd->f_Circles();
    const std::vector<double>& l_vMs = m_pEd->f_CircleMs();
    const double l_dR = g_dCircleR * f_Scale();
    QFont l_oFont = font();
    for (size_t l_nI = 0; l_nI < l_vO.size(); l_nI++) {
        const QPointF l_oW = f_ToWidget(l_vO[l_nI]);
        const bool l_bLit = l_dPlay < 0.0 || (l_nI < l_vMs.size() && l_vMs[l_nI] <= l_dPlay);
        const bool l_bSel = !l_bCurveMode && (int)l_nI == m_pEd->f_Selected();
        l_oP.setPen(QPen(l_bSel ? Qt::white : QColor(200, 190, 255), l_bSel ? 3 : 2));
        l_oP.setBrush(l_bLit ? QColor(140, 110, 255, l_bCurveMode ? 80 : 200) : QColor(60, 50, 100, 60));
        l_oP.drawEllipse(l_oW, l_dR, l_dR);
        if (!l_bLit) continue;
        l_oFont.setPointSizeF(std::max(8.0, l_dR * 0.55));
        l_oFont.setBold(true);
        l_oP.setFont(l_oFont);
        l_oP.setPen(Qt::white);
        l_oP.drawText(QRectF(l_oW.x() - l_dR, l_oW.y() - l_dR, 2 * l_dR, 2 * l_dR), Qt::AlignCenter, QString::number(l_nI + 1));
        l_oFont.setPointSizeF(8);
        l_oFont.setBold(false);
        l_oP.setFont(l_oFont);
        l_oP.setPen(QColor(200, 200, 220));
        if (l_nI < l_vMs.size())
            l_oP.drawText(QRectF(l_oW.x() - 40, l_oW.y() + l_dR, 80, 14), Qt::AlignCenter, QStringLiteral("%1 ms").arg(std::lround(l_vMs[l_nI])));
    }
    l_oP.setPen(QColor(170, 170, 190));
    l_oP.drawText(QRectF(8, 4, width() - 16, 18), Qt::AlignLeft,
                  l_bCurveMode ? tr("Curve: click to add a point, drag to move, right-click to delete, Ctrl+click to insert after the selected one")
                               : tr("Circles: click to add, drag to move, right-click to delete, Ctrl+click to insert after the selected one"));
    if (l_dPlay >= 0.0) l_oP.drawText(QRectF(8, height() - 22, 200, 18), Qt::AlignLeft, QStringLiteral("▶ %1 ms").arg(std::lround(l_dPlay)));
}

void cSymbolCanvas::mousePressEvent(QMouseEvent* l_pE) {
    std::vector<sSymPoint>& l_vP = m_pEd->f_Points();
    std::vector<double>& l_vT = m_pEd->f_Times();
    const int l_iHit = f_Nearest(l_pE->position(), std::max(10.0, (m_pEd->f_Mode() == cSymbolEditor::eMode::Circles ? g_dCircleR : 6.0) * f_Scale()));
    if (l_pE->button() == Qt::RightButton) {
        if (l_iHit >= 0) {
            l_vP.erase(l_vP.begin() + l_iHit);
            l_vT.erase(l_vT.begin() + l_iHit);
            m_pEd->f_SetSelected(-1);
            m_pEd->f_Edited();
        }
        return;
    }
    if (l_pE->button() != Qt::LeftButton) return;
    if (l_iHit >= 0 && !(l_pE->modifiers() & Qt::ControlModifier)) {   // pick it up
        m_iDrag = l_iHit;
        m_pEd->f_SetSelected(l_iHit);
        update();
        return;
    }
    const sSymPoint l_oNew = f_FromWidget(l_pE->position());
    const int l_iSel = m_pEd->f_Selected();
    if ((l_pE->modifiers() & Qt::ControlModifier) && l_iSel >= 0 && l_iSel < (int)l_vP.size()) {   // in after the selected one
        const double l_dT = l_iSel + 1 < (int)l_vT.size() ? (l_vT[(size_t)l_iSel] + l_vT[(size_t)l_iSel + 1]) * 0.5 : l_vT[(size_t)l_iSel] + g_dStepMs;
        l_vP.insert(l_vP.begin() + l_iSel + 1, l_oNew);
        l_vT.insert(l_vT.begin() + l_iSel + 1, l_dT);
        m_pEd->f_SetSelected(l_iSel + 1);
    } else {
        const double l_dT = m_pEd->f_NextTime();
        l_vP.push_back(l_oNew);
        l_vT.push_back(l_dT);
        m_pEd->f_SetSelected((int)l_vP.size() - 1);
    }
    m_iDrag = m_pEd->f_Selected();
    m_pEd->f_Edited();
}

void cSymbolCanvas::mouseMoveEvent(QMouseEvent* l_pE) {
    std::vector<sSymPoint>& l_vP = m_pEd->f_Points();
    if (m_iDrag < 0 || m_iDrag >= (int)l_vP.size() || !(l_pE->buttons() & Qt::LeftButton)) return;
    l_vP[(size_t)m_iDrag] = f_FromWidget(l_pE->position());
    m_pEd->f_Edited();
}

}  // namespace bed
