// StoryGraph.cpp -- see StoryGraph.h.
#include "StoryGraph.h"

#include <QFontMetricsF>
#include <QImage>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QWheelEvent>

#include <algorithm>

namespace {
constexpr double g_dBoxW = 190, g_dBoxH = 50, g_dStepX = 270, g_dStepY = 74, g_dMinZoom = 0.25, g_dMaxZoom = 2.0, g_dReadable = 0.7;
const QColor g_oGold("#ffd24c"), g_oGrey("#6d7480"), g_oText("#e8eaee");

QFont f_Font(int l_iPx, bool l_bBold) { QFont l_oF; l_oF.setPixelSize(l_iPx); l_oF.setBold(l_bBold); return l_oF; }

// what joins two events, short: "c1.spared_soldier"; nothing for "that event is done" and "then fire"
QString f_LinkText(const stage::sFlowLink& l_oL) {
    QStringList l_oOut;
    for (const std::string& l_strR : l_oL.m_vRefs)
        if (const size_t l_nC = l_strR.find(':'); l_nC != std::string::npos && l_strR.rfind("event:", 0) != 0) l_oOut << QString::fromStdString(l_strR.substr(l_nC + 1));
    return l_oOut.join(QStringLiteral(", "));
}

QPainterPath f_Curve(const QRectF& l_oA, const QRectF& l_oB) {
    const QPointF l_oP(l_oA.right(), l_oA.center().y()), l_oQ(l_oB.left(), l_oB.center().y());
    const double l_dBend = std::max(30.0, std::min(120.0, (l_oQ.x() - l_oP.x()) / 2));
    QPainterPath l_oPath(l_oP);
    l_oPath.cubicTo(l_oP + QPointF(l_dBend, 0), l_oQ - QPointF(l_dBend, 0), l_oQ);
    return l_oPath;
}
}  // namespace

cStoryGraph::cStoryGraph(const sData& l_oData, sStoryGraphState& l_oSt, QWidget* l_pParent)
    : QWidget(l_pParent), m_strSelected(l_oData.m_strSelected), m_vLinks(l_oData.m_pFlow->f_Links()), m_fnOnSelect(l_oData.m_fnOnSelect),
      m_fnOnOpenStory(l_oData.m_fnOnOpenStory), m_oSt(l_oSt) {
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setAttribute(Qt::WA_OpaquePaintEvent);
    for (const stage::sFlowNode& l_oN : l_oData.m_pFlow->f_Nodes())
        m_vBoxes.push_back({l_oN.m_strId, l_oN.m_bMember, QRectF(l_oN.m_iColumn * g_dStepX, l_oN.m_iRow * g_dStepY, g_dBoxW, g_dBoxH), l_oData.m_fnLook(l_oN.m_strId)});
}

const cStoryGraph::sBox* cStoryGraph::f_Box(const std::string& l_strId) const {
    for (const sBox& l_oB : m_vBoxes) if (l_oB.m_strId == l_strId) return &l_oB;
    return nullptr;
}

const cStoryGraph::sBox* cStoryGraph::f_BoxAt(const QPointF& l_oWidget) const {
    const QPointF l_oG = (l_oWidget - m_oSt.m_oPan) / m_oSt.m_dZoom;
    for (const sBox& l_oB : m_vBoxes) if (l_oB.m_oRect.contains(l_oG)) return &l_oB;
    return nullptr;
}

void cStoryGraph::f_Fit() {
    if (m_vBoxes.empty() || width() < 50 || height() < 50) return;
    QRectF l_oAll;
    for (const sBox& l_oB : m_vBoxes) l_oAll = l_oAll.united(l_oB.m_oRect);
    l_oAll.adjust(-20, -20, 20, 40);
    m_oSt.m_dZoom = std::clamp(std::min(width() / l_oAll.width(), height() / l_oAll.height()), g_dMinZoom, 1.0);
    m_oSt.m_oPan = QPointF(width(), height()) / 2 - l_oAll.center() * m_oSt.m_dZoom;
    update();
}

QImage cStoryGraph::f_Picture() const {
    QRectF l_oAll;
    for (const sBox& l_oB : m_vBoxes) l_oAll = l_oAll.united(l_oB.m_oRect);
    l_oAll.adjust(-20, -20, 20, 20);
    QImage l_oImg(l_oAll.size().toSize(), QImage::Format_RGB32);
    l_oImg.fill(QColor("#1a1c20"));
    QPainter l_oG(&l_oImg);
    l_oG.setRenderHint(QPainter::Antialiasing);
    l_oG.translate(-l_oAll.topLeft());
    f_DrawLinks(l_oG);
    f_DrawBoxes(l_oG);
    return l_oImg;
}

void cStoryGraph::f_ShowSelected() {
    const sBox* l_pB = f_Box(m_strSelected);
    if (!l_pB) return;
    const QRectF l_oOn(l_pB->m_oRect.topLeft() * m_oSt.m_dZoom + m_oSt.m_oPan, l_pB->m_oRect.size() * m_oSt.m_dZoom);
    if (!QRectF(rect()).contains(l_oOn)) m_oSt.m_oPan = QPointF(width(), height()) / 2 - l_pB->m_oRect.center() * m_oSt.m_dZoom;
    update();
}

void cStoryGraph::resizeEvent(QResizeEvent*) {
    if (width() < 50 || height() < 50) return;
    if (!m_oSt.m_bPlaced) {   // a new story: all of it, or a readable part around the selected event
        m_oSt.m_bPlaced = true;
        f_Fit();
        if (m_oSt.m_dZoom < g_dReadable) {
            m_oSt.m_dZoom = g_dReadable;
            if (const sBox* l_pB = f_Box(m_strSelected) ? f_Box(m_strSelected) : m_vBoxes.empty() ? nullptr : &m_vBoxes.front())
                m_oSt.m_oPan = QPointF(width(), height()) / 2 - l_pB->m_oRect.center() * m_oSt.m_dZoom;
        }
        m_oSt.m_strShown = m_strSelected;
    } else if (m_oSt.m_strShown != m_strSelected) {
        m_oSt.m_strShown = m_strSelected;
        f_ShowSelected();
    }
}

// ---- drawing -----------------------------------------------------------------------------------------------------------

void cStoryGraph::f_DrawLinks(QPainter& l_oG) const {
    for (const bool l_bCause : {false, true})   // the causes over the order
        for (const stage::sFlowLink& l_oL : m_vLinks) {
            const sBox *l_pA = f_Box(l_oL.m_strFrom), *l_pB = f_Box(l_oL.m_strTo);
            if (l_oL.m_bCause != l_bCause || !l_pA || !l_pB) continue;
            const bool l_bSel = l_oL.m_strFrom == m_strSelected || l_oL.m_strTo == m_strSelected;
            QColor l_oCol = l_bCause ? g_oGold : g_oGrey;
            if (l_bSel) l_oCol = l_oCol.lighter(l_bCause ? 120 : 160);
            l_oG.setPen(QPen(l_oCol, l_bSel ? 3.4 : 2.0));
            l_oG.setBrush(Qt::NoBrush);
            const QPainterPath l_oPath = f_Curve(l_pA->m_oRect, l_pB->m_oRect);
            l_oG.drawPath(l_oPath);
            const QPointF l_oTip(l_pB->m_oRect.left(), l_pB->m_oRect.center().y());
            l_oG.setPen(Qt::NoPen);
            l_oG.setBrush(l_oCol);
            l_oG.drawPolygon(QPolygonF{l_oTip, l_oTip + QPointF(-10, -5), l_oTip + QPointF(-10, 5)});
        }
}

void cStoryGraph::f_DrawBoxes(QPainter& l_oG) const {
    for (const sBox& l_oB : m_vBoxes) {
        const bool l_bSel = l_oB.m_strId == m_strSelected;
        const QRectF& l_oR = l_oB.m_oRect;
        if (l_bSel) { l_oG.setPen(Qt::NoPen); l_oG.setBrush(QColor(255, 210, 76, 90)); l_oG.drawRoundedRect(l_oR.adjusted(-4, -4, 4, 4), 11, 11); }
        l_oG.setBrush(l_oB.m_bMember ? QColor("#2b3038") : QColor("#1f2227"));
        l_oG.setPen(QPen(l_bSel ? g_oGold : QColor("#565d69"), l_bSel ? 2 : 1, l_oB.m_bMember ? Qt::SolidLine : Qt::DashLine));
        l_oG.drawRoundedRect(l_oR, 8, 8);
        l_oG.setPen(Qt::NoPen);
        l_oG.setBrush(l_oB.m_oLook.m_oColor);
        l_oG.drawRoundedRect(QRectF(l_oR.left() + 5, l_oR.top() + 7, 4, l_oR.height() - 14), 2, 2);
        const double l_dW = l_oR.width() - 24;
        const QFont l_oTitle = f_Font(13, true), l_oSub = f_Font(11, false);
        l_oG.setFont(l_oTitle);
        l_oG.setPen(g_oText);
        l_oG.drawText(QPointF(l_oR.left() + 16, l_oR.top() + 21), QFontMetricsF(l_oTitle).elidedText(l_oB.m_oLook.m_oTitle, Qt::ElideRight, l_dW));
        l_oG.setFont(l_oSub);
        l_oG.setPen(QColor("#a2a9b4"));
        l_oG.drawText(QPointF(l_oR.left() + 16, l_oR.top() + 39), QFontMetricsF(l_oSub).elidedText(l_oB.m_oLook.m_oSub, Qt::ElideRight, l_dW));
    }
    // the names of the values, over everything, only on the selected event's links (they would cover each other)
    l_oG.setFont(f_Font(11, false));
    const QFontMetricsF l_oFm(l_oG.font());
    for (const stage::sFlowLink& l_oL : m_vLinks) {
        const sBox *l_pA = f_Box(l_oL.m_strFrom), *l_pB = f_Box(l_oL.m_strTo);
        const QString l_oText = l_oL.m_bCause ? f_LinkText(l_oL) : QString();
        if (l_oText.isEmpty() || !l_pA || !l_pB || (l_oL.m_strFrom != m_strSelected && l_oL.m_strTo != m_strSelected)) continue;
        // near the other event, so the names of several links stay apart
        const QPointF l_oAt = f_Curve(l_pA->m_oRect, l_pB->m_oRect).pointAtPercent(l_oL.m_strFrom == m_strSelected ? 0.7 : 0.3);
        QRectF l_oR(0, 0, l_oFm.horizontalAdvance(l_oText) + 12, l_oFm.height() + 4);
        l_oR.moveCenter(l_oAt);
        l_oG.setPen(QPen(g_oGold, 1));
        l_oG.setBrush(QColor(26, 28, 32, 235));
        l_oG.drawRoundedRect(l_oR, 4, 4);
        l_oG.drawText(l_oR, Qt::AlignCenter, l_oText);
    }
}

void cStoryGraph::paintEvent(QPaintEvent*) {
    QPainter l_oG(this);
    l_oG.setRenderHint(QPainter::Antialiasing);
    l_oG.fillRect(rect(), QColor("#1a1c20"));
    if (m_vBoxes.empty()) {
        l_oG.setPen(QColor("#8b929c"));
        l_oG.drawText(rect(), Qt::AlignCenter, tr("Select an event to see its story."));
        return;
    }
    l_oG.save();
    l_oG.translate(m_oSt.m_oPan);
    l_oG.scale(m_oSt.m_dZoom, m_oSt.m_dZoom);
    f_DrawLinks(l_oG);
    f_DrawBoxes(l_oG);
    l_oG.restore();
}

// ---- input -------------------------------------------------------------------------------------------------------------

void cStoryGraph::mousePressEvent(QMouseEvent* l_pE) {
    m_bPressed = true;
    m_bMoved = false;
    m_oPress = l_pE->pos();
    m_oPanStart = m_oSt.m_oPan;
}

void cStoryGraph::mouseMoveEvent(QMouseEvent* l_pE) {
    if (!m_bPressed) {
        const sBox* l_pB = f_BoxAt(l_pE->position());
        setCursor(l_pB ? Qt::PointingHandCursor : Qt::OpenHandCursor);
        setToolTip(l_pB ? l_pB->m_oLook.m_oTitle + QLatin1Char('\n') + QString::fromStdString(l_pB->m_strId) : QString());
        return;
    }
    if ((l_pE->pos() - m_oPress).manhattanLength() > 4) m_bMoved = true;
    if (!m_bMoved) return;
    m_oSt.m_oPan = m_oPanStart + (l_pE->pos() - m_oPress);
    update();
}

void cStoryGraph::mouseReleaseEvent(QMouseEvent* l_pE) {
    const bool l_bClick = m_bPressed && !m_bMoved && l_pE->button() == Qt::LeftButton;
    m_bPressed = false;
    const sBox* l_pB = l_bClick ? f_BoxAt(l_pE->position()) : nullptr;
    if (!l_pB || l_pB->m_strId == m_strSelected) return;
    m_strSelected = l_pB->m_strId;
    update();
    if (m_fnOnSelect) m_fnOnSelect(std::string(m_strSelected));   // a copy: the widget is made anew after this
}

void cStoryGraph::mouseDoubleClickEvent(QMouseEvent* l_pE) {
    if (const sBox* l_pB = f_BoxAt(l_pE->position()); l_pB && m_fnOnOpenStory) m_fnOnOpenStory(std::string(l_pB->m_strId));
}

void cStoryGraph::wheelEvent(QWheelEvent* l_pE) {
    const double l_dZ0 = m_oSt.m_dZoom, l_dZ = std::clamp(l_dZ0 * (l_pE->angleDelta().y() > 0 ? 1.12 : 1 / 1.12), g_dMinZoom, g_dMaxZoom);
    m_oSt.m_oPan = l_pE->position() - (l_pE->position() - m_oSt.m_oPan) * (l_dZ / l_dZ0);
    m_oSt.m_dZoom = l_dZ;
    l_pE->accept();
    update();
}

void cStoryGraph::keyPressEvent(QKeyEvent* l_pE) {
    if (l_pE->key() == Qt::Key_F) f_Fit();
    else QWidget::keyPressEvent(l_pE);
}
