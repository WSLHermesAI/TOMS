// replay_bar.cpp -- see replay_bar.h.
#include "replay_bar.h"
#include "bed_play_tools.h"   // f_Clock, f_SpeedOfSlider
#include "play_helpers.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QSlider>
#include <QToolTip>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace bed {

cReplayTimeline::cReplayTimeline(QWidget* l_pParent) : QWidget(l_pParent) {
    setMouseTracking(true);
    setMinimumHeight(64);
    setCursor(Qt::PointingHandCursor);
    setToolTip(tr("Click or drag: jump there (it jumps when let go). Blue: floors, red: fights, green: talks, white: the stop."));
}

void cReplayTimeline::f_SetRun(const std::vector<toms::cRunReplay::sMark>& l_vMarks, int l_iUpdates, int l_iDtMs) {
    m_vMarks = l_vMarks;
    m_iUpdates = std::max(1, l_iUpdates);
    m_iDtMs = std::max(1, l_iDtMs);
    m_iDrag = -1;
    update();
}

void cReplayTimeline::f_SetAt(int l_iUpdate, int l_iSeekTo) {
    if (l_iUpdate == m_iAt && l_iSeekTo == m_iSeekTo) return;
    m_iAt = l_iUpdate;
    m_iSeekTo = l_iSeekTo;
    update();
}

QRectF cReplayTimeline::f_BarRect() const { return QRectF(6.0, 22.0, std::max(10.0, width() - 12.0), height() - 26.0); }
double cReplayTimeline::f_XOf(int l_iUpdate) const { const QRectF l_oR = f_BarRect(); return l_oR.left() + l_oR.width() * (double)l_iUpdate / (double)m_iUpdates; }
int cReplayTimeline::f_UpdateAtX(double l_dX) const {
    const QRectF l_oR = f_BarRect();
    return std::clamp((int)std::lround((l_dX - l_oR.left()) / l_oR.width() * (double)m_iUpdates), 0, m_iUpdates);
}

const toms::cRunReplay::sMark* cReplayTimeline::f_NearMark(double l_dX) const {
    const toms::cRunReplay::sMark* l_pNear = nullptr;
    double l_dBest = 6.0;
    for (const auto& l_oM : m_vMarks) {
        const double l_dD = std::abs(f_XOf(l_oM.m_iUpdate) - l_dX);
        // a floor wins over a fight at the same place (it is what one looks for)
        if (l_dD < l_dBest || (l_pNear && l_dD == l_dBest && l_oM.m_strKind == toms::rec_event::g_pszFloor)) { l_dBest = l_dD; l_pNear = &l_oM; }
    }
    return l_pNear;
}

int cReplayTimeline::f_SnapAt(double l_dX) const {
    const toms::cRunReplay::sMark* l_pM = f_NearMark(l_dX);
    return l_pM ? l_pM->m_iUpdate : f_UpdateAtX(l_dX);
}

void cReplayTimeline::f_ShowTip(const QPoint& l_oPos, int l_iUpdate) {
    const toms::cRunReplay::sMark* l_pM = f_NearMark(l_oPos.x());
    QString l_oT = f_Clock(l_iUpdate * m_iDtMs) + tr("  (update %1)").arg(l_iUpdate);
    if (l_pM) l_oT = f_Q(l_pM->m_strKind) + QStringLiteral(": ") + f_Q(l_pM->m_strText) + QLatin1Char('\n') + l_oT;
    l_oT += m_iDrag >= 0 ? tr("\nlet go: jump here") : tr("\nclick or drag: jump");
    QToolTip::showText(mapToGlobal(l_oPos + QPoint(12, -40)), l_oT, this);
}

void cReplayTimeline::paintEvent(QPaintEvent*) {
    QPainter l_oP(this);
    l_oP.setRenderHint(QPainter::Antialiasing);
    const QRectF l_oR = f_BarRect();
    l_oP.setPen(Qt::NoPen);
    l_oP.setBrush(QColor(40, 44, 52));
    l_oP.drawRoundedRect(l_oR, 4, 4);
    l_oP.setBrush(QColor(72, 80, 96));   // the part played
    l_oP.drawRoundedRect(QRectF(l_oR.left(), l_oR.top(), f_XOf(std::min(m_iAt, m_iUpdates)) - l_oR.left(), l_oR.height()), 4, 4);
    // the marks: the fights and talks first, the floors over them, their names above where there is room
    QFont l_oFont = font();
    l_oFont.setBold(true);
    l_oP.setFont(l_oFont);
    const QFontMetricsF l_oFm(l_oFont);
    double l_dLabelEnd = -1e9;
    for (int l_iPass = 0; l_iPass < 2; l_iPass++)
        for (const auto& l_oM : m_vMarks) {
            const bool l_bFloor = l_oM.m_strKind == toms::rec_event::g_pszFloor;
            if (l_bFloor != (l_iPass == 1)) continue;
            const bool l_bFight = l_oM.m_strKind == toms::rec_event::g_pszFight;
            const QColor l_oC = l_bFloor ? QColor(90, 150, 255) : l_bFight ? QColor(230, 80, 70, 210)
                              : l_oM.m_strKind == toms::rec_event::g_pszTalk ? QColor(90, 210, 120, 220) : QColor(255, 255, 255);
            const double l_dX = f_XOf(l_oM.m_iUpdate);
            const double l_dTop = l_bFloor ? l_oR.top() : l_bFight ? l_oR.top() + l_oR.height() * 0.45 : l_oR.top() + l_oR.height() * 0.25;
            l_oP.setPen(QPen(l_oC, l_bFloor ? 2.0 : 1.0));
            l_oP.drawLine(QPointF(l_dX, l_dTop), QPointF(l_dX, l_oR.bottom()));
            if (l_bFloor && l_dX + 2.0 > l_dLabelEnd) {
                QString l_oName = f_Q(l_oM.m_strText).section(QLatin1Char(' '), 0, 0);
                if (l_oName.isEmpty()) l_oName = f_Q(l_oM.m_strText);
                l_oP.setPen(QColor(150, 190, 255));
                l_oP.drawText(QPointF(l_dX + 2.0, 15.0), l_oName);
                l_dLabelEnd = l_dX + 2.0 + l_oFm.horizontalAdvance(l_oName) + 6.0;
            }
        }
    // where it would jump (held), where it is jumping to, and the playhead
    const QColor l_oGold(255, 220, 60);
    if (m_iSeekTo >= 0) { l_oP.setPen(QPen(QColor(255, 220, 60, 120), 2.0)); l_oP.drawLine(QPointF(f_XOf(m_iSeekTo), l_oR.top()), QPointF(f_XOf(m_iSeekTo), l_oR.bottom())); }
    if (m_iDrag >= 0) { l_oP.setPen(QPen(QColor(255, 220, 60, 110), 2.0)); l_oP.drawLine(QPointF(f_XOf(m_iAt), l_oR.top()), QPointF(f_XOf(m_iAt), l_oR.bottom())); }
    const double l_dHx = f_XOf(m_iDrag >= 0 ? m_iDrag : std::min(m_iAt, m_iUpdates));
    l_oP.setPen(QPen(l_oGold, 3.0));
    l_oP.drawLine(QPointF(l_dHx, l_oR.top() - 2.0), QPointF(l_dHx, l_oR.bottom() + 2.0));
    l_oP.setPen(Qt::NoPen);
    l_oP.setBrush(l_oGold);
    const QPointF l_arrTri[3] = {QPointF(l_dHx - 8.0, l_oR.top() - 10.0), QPointF(l_dHx + 8.0, l_oR.top() - 10.0), QPointF(l_dHx, l_oR.top())};
    l_oP.drawPolygon(l_arrTri, 3);
}

void cReplayTimeline::mousePressEvent(QMouseEvent* l_pE) {
    if (l_pE->button() != Qt::LeftButton) return;
    m_iDrag = f_SnapAt(l_pE->position().x());
    f_ShowTip(l_pE->position().toPoint(), m_iDrag);
    update();
}

void cReplayTimeline::mouseMoveEvent(QMouseEvent* l_pE) {
    const double l_dX = l_pE->position().x();
    if (m_iDrag >= 0) { m_iDrag = f_SnapAt(l_dX); update(); }
    f_ShowTip(l_pE->position().toPoint(), m_iDrag >= 0 ? m_iDrag : f_SnapAt(l_dX));
}

void cReplayTimeline::mouseReleaseEvent(QMouseEvent* l_pE) {
    if (l_pE->button() != Qt::LeftButton || m_iDrag < 0) return;
    const int l_iTo = m_iDrag;
    m_iDrag = -1;
    update();
    Q_EMIT f_Seek(l_iTo);
}

cReplayBar::cReplayBar(QWidget* l_pParent) : QWidget(l_pParent) {
    auto* l_pV = new QVBoxLayout(this);
    l_pV->setContentsMargins(0, 2, 0, 2);
    m_pWarn = new QLabel();
    m_pWarn->setStyleSheet(QStringLiteral("color: #d9a030;"));
    m_pWarn->setWordWrap(true);
    l_pV->addWidget(m_pWarn);
    m_pDiverged = new QWidget();
    auto* l_pD = new QHBoxLayout(m_pDiverged);
    l_pD->setContentsMargins(0, 0, 0, 0);
    m_pDivergedText = new QLabel();
    m_pDivergedText->setStyleSheet(QStringLiteral("color: #e06050; font-weight: bold;"));
    m_pDivergedText->setWordWrap(true);
    auto* l_pPilot = new QPushButton(tr("The pilot plays on from here"));
    auto* l_pGoOn = new QPushButton(tr("Go on with the record anyway"));
    l_pD->addWidget(m_pDivergedText, 1);
    l_pD->addWidget(l_pPilot);
    l_pD->addWidget(l_pGoOn);
    l_pV->addWidget(m_pDiverged);
    auto* l_pRow = new QHBoxLayout();
    m_pPlay = new QPushButton(tr("Play"));
    m_pPlay->setMinimumWidth(80);
    m_pPlay->setToolTip(tr("Play / pause (Space)"));
    m_pClock = new QLabel();
    m_pClock->setMinimumWidth(220);
    QFont l_oF = m_pClock->font();
    l_oF.setPointSizeF(l_oF.pointSizeF() * 1.2);
    l_oF.setBold(true);
    m_pClock->setFont(l_oF);
    m_pSpeed = new QSlider(Qt::Horizontal);
    m_pSpeed->setRange(0, 140);
    m_pSpeed->setValue(f_SliderOfSpeed(1.0f));
    m_pSpeed->setMinimumWidth(160);
    m_pSpeed->setToolTip(tr("The game speed: x0.25 to x32 (+ / - double or halve it)"));
    m_pSpeedText = new QLabel(QStringLiteral("x1"));
    m_pSpeedText->setMinimumWidth(48);
    l_pRow->addWidget(m_pPlay);
    l_pRow->addWidget(m_pClock);
    l_pRow->addWidget(new QLabel(tr("Speed")));
    l_pRow->addWidget(m_pSpeed, 1);
    l_pRow->addWidget(m_pSpeedText);
    for (float l_fS : {0.5f, 1.0f, 2.0f, 4.0f, 8.0f, 16.0f}) {
        auto* l_pB = new QPushButton(l_fS < 1.0f ? QStringLiteral("x0.5") : QStringLiteral("x%1").arg((int)l_fS));
        l_pB->setMaximumWidth(52);
        connect(l_pB, &QPushButton::clicked, this, [this, l_fS] { m_pSpeed->setValue(f_SliderOfSpeed(l_fS)); });
        l_pRow->addWidget(l_pB);
    }
    auto* l_pStop = new QPushButton(tr("Stop replay"));
    l_pStop->setToolTip(tr("The game view back to the editor's own game"));
    l_pRow->addSpacing(12);
    l_pRow->addWidget(l_pStop);
    l_pV->addLayout(l_pRow);
    m_pTimeline = new cReplayTimeline();
    l_pV->addWidget(m_pTimeline);
    connect(m_pPlay, &QPushButton::clicked, this, [this] { Q_EMIT f_PlayPause(); });
    connect(m_pSpeed, &QSlider::valueChanged, this, [this](int l_iV) {
        m_pSpeedText->setText(QStringLiteral("x%1").arg((double)f_SpeedOfSlider(l_iV), 0, 'g', 3));
        if (!m_bSetting) Q_EMIT f_SpeedChanged(f_SpeedOfSlider(l_iV));
    });
    connect(m_pTimeline, &cReplayTimeline::f_Seek, this, [this](int l_iU) { Q_EMIT f_Seek(l_iU); });
    connect(l_pStop, &QPushButton::clicked, this, [this] { Q_EMIT f_Stop(); });
    connect(l_pGoOn, &QPushButton::clicked, this, [this] { Q_EMIT f_GoOn(); });
    connect(l_pPilot, &QPushButton::clicked, this, [this] { Q_EMIT f_Pilot(); });
    m_pDiverged->hide();
    m_pWarn->hide();
}

void cReplayBar::f_SetRun(const toms::cRunReplay& l_oR) {
    m_pTimeline->f_SetRun(l_oR.f_Marks(), l_oR.f_Updates(), l_oR.f_DtMs());
    QStringList l_oW;
    for (const std::string& l_strW : l_oR.f_Warnings()) l_oW << QStringLiteral("! ") + f_Q(l_strW);
    m_pWarn->setText(l_oW.join(QLatin1Char('\n')));
    m_pWarn->setVisible(!l_oW.isEmpty());
}

void cReplayBar::f_Show(const toms::cRunReplay& l_oR, bool l_bActive) {
    if (!l_bActive) {
        m_pPlay->setEnabled(false);
        m_pClock->setText(tr("the replay ended (the game plays on)"));
        m_pDiverged->hide();
        return;
    }
    m_pPlay->setEnabled(true);
    m_pPlay->setText(l_oR.f_Paused() ? tr("Play") : tr("Pause"));
    const bool l_bEnd = l_oR.f_Update() >= l_oR.f_Updates();
    m_pClock->setText(f_Clock(l_oR.f_Update() * l_oR.f_DtMs()) + QStringLiteral(" / ") + f_Clock(l_oR.f_Updates() * l_oR.f_DtMs()) +
                      (l_oR.f_Seeking() ? tr("  (jumping...)") : l_bEnd ? tr("  (the end)") : QString()));
    if (f_SliderOfSpeed(l_oR.f_Speed()) != m_pSpeed->value()) { m_bSetting = true; m_pSpeed->setValue(f_SliderOfSpeed(l_oR.f_Speed())); m_bSetting = false; }
    m_pDiverged->setVisible(l_oR.f_Diverged());
    if (l_oR.f_Diverged()) m_pDivergedText->setText(tr("The game went another way: %1").arg(f_Q(l_oR.f_DivergedWhy())));
    m_pTimeline->f_SetAt(l_oR.f_Update(), l_oR.f_Seeking() ? -2 : -1);
}

}  // namespace bed
