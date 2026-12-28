// actor_line.cpp -- see actor_line.h.
#include "actor_line.h"

#include <QApplication>
#include <QMouseEvent>
#include <QPainter>

#include <algorithm>
#include <cmath>

namespace toms::next {

namespace { constexpr int g_iPad = 12, g_iR = 5; const QColor g_oBlowColor(255, 105, 90); }

cActorLine::cActorLine(QWidget* l_pParent) : QWidget(l_pParent) {
    setMinimumHeight(f_Top() + 5 * f_RowHeight());
    setMouseTracking(true);
}

void cActorLine::f_Set(int l_iLongMs, int l_iBlowMs, const QString& l_oBlow, std::vector<sMark> l_vMarks, int l_iPicked) {
    m_iLongMs = std::max(1, l_iLongMs);
    m_iBlowMs = l_iBlowMs;
    m_oBlow = l_oBlow;
    m_vMarks = std::move(l_vMarks);
    m_iPicked = l_iPicked;
    if (m_bMoving && m_iDragged >= 0) m_iDragged = l_iPicked;      // (moved past another one: its place in the list is new)
    update();
}

void cActorLine::f_SetNow(float l_fMs) { if (l_fMs != m_fNowMs) { m_fNowMs = l_fMs; update(); } }

int cActorLine::f_Top() const { return fontMetrics().height() + 4; }
int cActorLine::f_RowHeight() const { return fontMetrics().height() + 3; }
int cActorLine::f_XOf(float l_fMs) const { return g_iPad + (int)std::lround((float)(width() - 2 * g_iPad) * std::clamp(l_fMs / (float)m_iLongMs, 0.0f, 1.0f)); }
int cActorLine::f_MsAt(int l_iX) const { return std::clamp((int)std::lround((double)(l_iX - g_iPad) / std::max(1, width() - 2 * g_iPad) * m_iLongMs), 0, m_iLongMs); }
int cActorLine::f_RowOf(int l_iMark) const { return l_iMark < 0 ? 0 : 1 + l_iMark % std::max(1, (height() - f_Top()) / f_RowHeight() - 1); }   // near ones told apart

QPoint cActorLine::f_MarkAt(int l_iMark) const {
    const int l_iMs = l_iMark < 0 ? m_iBlowMs : m_vMarks[(size_t)l_iMark].m_iMs;
    return {f_XOf((float)l_iMs), f_Top() + f_RowHeight() * f_RowOf(l_iMark) + f_RowHeight() / 2};
}

int cActorLine::f_Under(const QPoint& l_oP) const {
    auto l_fnOn = [&](int l_iMark) { const QPoint l_oD = f_MarkAt(l_iMark) - l_oP; return std::abs(l_oD.x()) <= 2 * g_iR && std::abs(l_oD.y()) <= f_RowHeight() / 2; };
    if (m_iPicked >= 0 && m_iPicked < (int)m_vMarks.size() && l_fnOn(m_iPicked)) return m_iPicked;
    for (int l_iI = (int)m_vMarks.size() - 1; l_iI >= 0; l_iI--) if (l_fnOn(l_iI)) return l_iI;
    return m_iBlowMs >= 0 && l_fnOn(m_iBlow) ? m_iBlow : m_iTime;
}

void cActorLine::paintEvent(QPaintEvent*) {
    QPainter l_oP(this);
    l_oP.setRenderHint(QPainter::Antialiasing);
    const int l_iEnd = height() - 2, l_iTop = f_Top();
    l_oP.fillRect(QRect(g_iPad, l_iTop, width() - 2 * g_iPad, l_iEnd - l_iTop), palette().base());
    const int l_iStep = m_iLongMs > 3000 ? 500 : m_iLongMs > 1200 ? 200 : 100;
    const QFontMetrics l_oFm = l_oP.fontMetrics();
    for (int l_iMs = 0; l_iMs <= m_iLongMs; l_iMs += l_iStep) {
        const QString l_oText = QString::number(l_iMs);
        const int l_iX = f_XOf((float)l_iMs);
        l_oP.setPen(palette().color(QPalette::Mid));
        l_oP.drawLine(l_iX, l_iTop, l_iX, l_iEnd);
        l_oP.setPen(palette().color(QPalette::PlaceholderText));
        l_oP.drawText(std::min(l_iX + 2, width() - l_oFm.horizontalAdvance(l_oText)), l_iTop - 5, l_oText);
    }
    auto l_fnMark = [&](int l_iMark, const QColor& l_oC, const QString& l_oText) {
        const QPoint l_oAt = f_MarkAt(l_iMark);
        QColor l_oFaint = l_oC;
        l_oFaint.setAlpha(100);
        l_oP.setPen(l_oFaint);
        l_oP.drawLine(l_oAt.x(), l_iTop, l_oAt.x(), l_iEnd);
        l_oP.setPen(Qt::NoPen);
        l_oP.setBrush(l_oC);
        l_oP.drawEllipse(l_oAt, g_iR, g_iR);
        l_oP.setBrush(Qt::NoBrush);
        if (l_iMark >= 0 && l_iMark == m_iPicked) { l_oP.setPen(QPen(palette().color(QPalette::Text), 1.5)); l_oP.drawEllipse(l_oAt, g_iR + 3, g_iR + 3); }
        const int l_iWide = l_oFm.horizontalAdvance(l_oText);
        const bool l_bLeft = l_oAt.x() + g_iR + 6 + l_iWide > width() - g_iPad;
        l_oP.setPen(palette().color(QPalette::Text));
        l_oP.drawText(l_bLeft ? l_oAt.x() - g_iR - 6 - l_iWide : l_oAt.x() + g_iR + 6, l_oAt.y() + l_oFm.ascent() / 2 - 1, l_oText);
    };
    if (m_iBlowMs >= 0) l_fnMark(m_iBlow, g_oBlowColor, m_oBlow);
    for (int l_iI = 0; l_iI < (int)m_vMarks.size(); l_iI++) {
        const sMark& l_oM = m_vMarks[(size_t)l_iI];
        if (l_oM.m_iFlightMs > 0) {
            const int l_iY = f_MarkAt(l_iI).y() + f_RowHeight() / 2 - 1;
            l_oP.setPen(QPen(l_oM.m_oColor, 2));
            l_oP.drawLine(f_XOf((float)l_oM.m_iMs), l_iY, f_XOf((float)(l_oM.m_iMs + l_oM.m_iFlightMs)), l_iY);
        }
        l_fnMark(l_iI, l_oM.m_oColor, l_oM.m_oText);
    }
    l_oP.setPen(QPen(palette().color(QPalette::Text), 2));
    l_oP.drawLine(f_XOf(m_fNowMs), l_iTop - 3, f_XOf(m_fNowMs), l_iEnd);
}

void cActorLine::mousePressEvent(QMouseEvent* l_pE) {
    if (l_pE->button() != Qt::LeftButton) return;
    m_oDown = l_pE->pos();
    m_bMoving = false;
    m_iDragged = f_Under(l_pE->pos());
    if (m_iDragged >= 0 && m_fnPick) m_fnPick(m_iDragged);
    if (m_iDragged == m_iTime && m_fnSeek) m_fnSeek((float)f_MsAt(l_pE->pos().x()));
}

void cActorLine::mouseMoveEvent(QMouseEvent* l_pE) {
    if (!(l_pE->buttons() & Qt::LeftButton) || m_iDragged == m_iNothing) { setCursor(f_Under(l_pE->pos()) == m_iTime ? Qt::ArrowCursor : Qt::SizeHorCursor); return; }
    const int l_iMs = f_MsAt(l_pE->pos().x());
    if (m_iDragged == m_iTime) { if (m_fnSeek) m_fnSeek((float)l_iMs); return; }
    if (!m_bMoving && std::abs(l_pE->pos().x() - m_oDown.x()) < 3) return;   // (a click only picks)
    m_bMoving = true;
    if (m_fnMove) m_fnMove(m_iDragged, l_iMs);
}

void cActorLine::mouseReleaseEvent(QMouseEvent*) {
    m_iDragged = m_iNothing;
    m_bMoving = false;
    if (m_fnDone) m_fnDone();
}

}  // namespace toms::next
