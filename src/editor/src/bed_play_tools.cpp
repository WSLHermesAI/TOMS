// bed_play_tools.cpp -- the battle editor's Replay, Tuning and Auto-play tabs (bed_play_tools.h)
#include "bed_play_tools.h"
#include "bgfx_viewport.h"
#include "field_keys.h"   // toms::field
#include "game.h"
#include "replay_browser.h"   // toms::cReplayBrowser::f_Scan (the runs of a folder)

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialog>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QSpinBox>
#include <QSplitter>
#include <QTableWidget>
#include <QTextCursor>
#include <QToolTip>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <filesystem>

namespace bed {

namespace {
QString f_Q(const std::string& l_strS) { return QString::fromStdString(l_strS); }
// a value of a run's JSON as text ("" when it lacks it)
QString f_Val(const nlohmann::json& l_jJ, const char* l_pszKey, int l_iDecimals = 0) {
    if (!l_jJ.is_object() || !l_jJ.contains(l_pszKey)) return QString();
    const nlohmann::json& l_jV = l_jJ[l_pszKey];
    if (l_jV.is_string()) return f_Q(l_jV.get<std::string>());
    if (l_jV.is_number_float() && l_iDecimals > 0) return QString::number(l_jV.get<double>(), 'f', l_iDecimals);
    if (l_jV.is_number()) return QString::number(l_jV.get<double>());
    if (l_jV.is_boolean()) return l_jV.get<bool>() ? QStringLiteral("yes") : QStringLiteral("no");
    return f_Q(l_jV.dump());
}
QTableWidgetItem* f_Cell(const QString& l_oText) {
    auto* l_pI = new QTableWidgetItem(l_oText);
    l_pI->setFlags(l_pI->flags() & ~Qt::ItemIsEditable);
    return l_pI;
}
}  // namespace

float f_SpeedOfSlider(int l_iPos) { return 0.25f * std::pow(2.0f, (float)l_iPos / 20.0f); }
int f_SliderOfSpeed(float l_fSpeed) { return std::clamp((int)std::lround(std::log2(std::max(l_fSpeed, 0.25f) / 0.25f) * 20.0f), 0, 140); }
QString f_Clock(int l_iMs) {
    const int l_iS = std::max(0, l_iMs) / 1000;
    return l_iS >= 3600 ? QString::asprintf("%d:%02d:%02d", l_iS / 3600, l_iS / 60 % 60, l_iS % 60) : QString::asprintf("%d:%02d", l_iS / 60, l_iS % 60);
}

// ================================================================ the timeline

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

// ================================================================ the bar under the game view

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

// ================================================================ the Replay tab

cReplayTab::cReplayTab(cBgfxViewport* l_pView, const QString& l_oRoot, QWidget* l_pParent) : QWidget(l_pParent), m_pView(l_pView) {
    auto* l_pV = new QVBoxLayout(this);
    l_pV->addWidget(new QLabel(tr("Auto-play runs played back in the game view, as they were made (docs/gameplay/34 §6.6). "
                                  "Double-click a run to play it.")));
    auto* l_pFolder = new QHBoxLayout();
    m_pRoot = new QLineEdit(l_oRoot);
    m_pRoot->setToolTip(tr("The folder of runs (its sub-folders), or a run's folder. Enter reads it."));
    auto* l_pChoose = new QPushButton(tr("Choose folder..."));
    auto* l_pAgain = new QPushButton(tr("Read again"));
    l_pFolder->addWidget(new QLabel(tr("Folder")));
    l_pFolder->addWidget(m_pRoot, 1);
    l_pFolder->addWidget(l_pChoose);
    l_pFolder->addWidget(l_pAgain);
    l_pV->addLayout(l_pFolder);
    auto* l_pRow = new QHBoxLayout();
    m_pFilter = new QLineEdit();
    m_pFilter->setPlaceholderText(tr("Filter: profile, how it stopped, floor..."));
    m_pFilter->setClearButtonEnabled(true);
    m_pSpeed = new QSlider(Qt::Horizontal);
    m_pSpeed->setRange(0, 140);
    m_pSpeed->setValue(f_SliderOfSpeed(1.0f));
    m_pSpeedText = new QLabel(QStringLiteral("x1"));
    m_pSpeedText->setMinimumWidth(40);
    l_pRow->addWidget(m_pFilter, 1);
    l_pRow->addWidget(new QLabel(tr("Start speed")));
    l_pRow->addWidget(m_pSpeed, 1);
    l_pRow->addWidget(m_pSpeedText);
    for (float l_fS : {1.0f, 4.0f, 16.0f}) {
        auto* l_pB = new QPushButton(QStringLiteral("x%1").arg((int)l_fS));
        l_pB->setMaximumWidth(44);
        connect(l_pB, &QPushButton::clicked, this, [this, l_fS] { m_pSpeed->setValue(f_SliderOfSpeed(l_fS)); });
        l_pRow->addWidget(l_pB);
    }
    l_pV->addLayout(l_pRow);
    m_pRuns = new QTableWidget(0, 7);
    m_pRuns->setHorizontalHeaderLabels({tr("When"), tr("Profile"), tr("Seed"), tr("Time"), tr("Top"), tr("Lv"), tr("How it stopped")});
    m_pRuns->horizontalHeader()->setStretchLastSection(true);
    m_pRuns->verticalHeader()->hide();
    m_pRuns->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pRuns->setSelectionMode(QAbstractItemView::SingleSelection);
    m_pRuns->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pRuns->setAlternatingRowColors(true);
    l_pV->addWidget(m_pRuns, 1);
    auto* l_pButtons = new QHBoxLayout();
    auto* l_pPlay = new QPushButton(tr("▶ Play"));
    auto* l_pStop = new QPushButton(tr("Stop replay"));
    m_pSay = new QLabel();
    m_pSay->setWordWrap(true);
    l_pButtons->addWidget(l_pPlay);
    l_pButtons->addWidget(l_pStop);
    l_pButtons->addWidget(m_pSay, 1);
    l_pV->addLayout(l_pButtons);

    m_pBar = new cReplayBar();
    m_pBar->hide();

    auto l_fnPlayRow = [this](int l_iRow) {
        if (l_iRow < 0) return;
        QString l_oErr;
        if (!f_Play(m_pRuns->item(l_iRow, 0)->data(Qt::UserRole).toString(), l_oErr)) m_pSay->setText(l_oErr);
    };
    connect(m_pRuns, &QTableWidget::cellDoubleClicked, this, [l_fnPlayRow](int l_iRow, int) { l_fnPlayRow(l_iRow); });
    connect(l_pPlay, &QPushButton::clicked, this, [this, l_fnPlayRow] { l_fnPlayRow(m_pRuns->currentRow()); });
    connect(l_pStop, &QPushButton::clicked, this, &cReplayTab::f_StopReplay);
    connect(m_pRoot, &QLineEdit::returnPressed, this, &cReplayTab::f_Fill);
    connect(l_pAgain, &QPushButton::clicked, this, &cReplayTab::f_Fill);
    connect(m_pFilter, &QLineEdit::textChanged, this, &cReplayTab::f_Fill);
    connect(l_pChoose, &QPushButton::clicked, this, [this] {
        const QString l_oDir = QFileDialog::getExistingDirectory(this, tr("The folder of runs"), m_pRoot->text());
        if (!l_oDir.isEmpty()) f_SetRoot(l_oDir);
    });
    connect(m_pSpeed, &QSlider::valueChanged, this, [this](int l_iV) { m_pSpeedText->setText(QStringLiteral("x%1").arg((double)f_SpeedOfSlider(l_iV), 0, 'g', 3)); });
    // the bar's controls: the replay's own
    connect(m_pBar, &cReplayBar::f_PlayPause, this, [this] { if (cGame* l_pG = f_Game()) l_pG->f_ReplayCtl().f_SetPaused(!l_pG->f_ReplayCtl().f_Paused()); });
    connect(m_pBar, &cReplayBar::f_SpeedChanged, this, [this](float l_fS) { if (cGame* l_pG = f_Game()) l_pG->f_ReplayCtl().f_SetSpeed(l_fS); });
    connect(m_pBar, &cReplayBar::f_Seek, this, [this](int l_iU) { if (cGame* l_pG = f_Game()) l_pG->f_ReplayCtl().f_SeekTo(l_iU); });
    connect(m_pBar, &cReplayBar::f_GoOn, this, [this] { if (cGame* l_pG = f_Game()) l_pG->f_ReplayCtl().f_GoOnAnyway(); });
    connect(m_pBar, &cReplayBar::f_Pilot, this, [this] { if (cGame* l_pG = f_Game()) l_pG->f_ReplayCtl().f_PilotPlaysOn(); });
    connect(m_pBar, &cReplayBar::f_Stop, this, &cReplayTab::f_StopReplay);
    m_oTimer.setInterval(66);
    connect(&m_oTimer, &QTimer::timeout, this, &cReplayTab::f_Tick);
    m_oTimer.start();
    f_Fill();
}

cGame* cReplayTab::f_Game() const { return m_pView->f_Session().f_Game(); }
QString cReplayTab::f_Root() const { return m_pRoot->text(); }
int cReplayTab::f_RowCount() const { return m_pRuns->rowCount(); }
float cReplayTab::f_StartSpeed() const { return f_SpeedOfSlider(m_pSpeed->value()); }

void cReplayTab::f_SetRoot(const QString& l_oRoot) {
    m_pRoot->setText(l_oRoot);
    f_Fill();
}

void cReplayTab::f_Fill() {
    const std::vector<toms::sReplayRow> l_vRows = toms::cReplayBrowser::f_Scan(m_pRoot->text().toStdString());
    const QString l_oQ = m_pFilter->text().trimmed();
    m_pRuns->setRowCount(0);
    for (const toms::sReplayRow& l_oR : l_vRows) {
        const QString l_oAll = f_Q(l_oR.m_strFolder + " " + l_oR.m_strProfile + " " + l_oR.m_strStop);
        if (!l_oQ.isEmpty() && !l_oAll.contains(l_oQ, Qt::CaseInsensitive)) continue;
        const int l_iRow = m_pRuns->rowCount();
        m_pRuns->insertRow(l_iRow);
        const QStringList l_oCells = {l_oR.m_strWhen.empty() ? f_Q(l_oR.m_strFolder) : f_Q(l_oR.m_strWhen), f_Q(l_oR.m_strProfile), QString::number(l_oR.m_iSeed),
                                      f_Clock(l_oR.m_iGameMs), QStringLiteral("F%1").arg(l_oR.m_iMaxFloor, 2, 10, QLatin1Char('0')), QString::number(l_oR.m_iLv),
                                      l_oR.m_strStop.empty() ? (l_oR.m_bRecord ? tr("(running or cut off)") : QStringLiteral("-")) : f_Q(l_oR.m_strStop)};
        for (int l_iC = 0; l_iC < l_oCells.size(); l_iC++) {
            QTableWidgetItem* l_pI = f_Cell(l_oCells[l_iC]);
            l_pI->setToolTip(f_Q(l_oR.m_strDir) + QLatin1Char('\n') + f_Q(l_oR.m_strStop) + (l_oR.m_bRecord ? tr("\n(double-click: play it)") : tr("\nno record (run.sqlite): it cannot be played back")));
            if (!l_oR.m_bRecord) l_pI->setForeground(palette().color(QPalette::Disabled, QPalette::Text));
            if (l_iC == 0) l_pI->setData(Qt::UserRole, f_Q(l_oR.m_strDir));
            m_pRuns->setItem(l_iRow, l_iC, l_pI);
        }
    }
    m_pRuns->resizeColumnsToContents();
    m_pSay->setText(tr("%1 runs in %2").arg(m_pRuns->rowCount()).arg(m_pRoot->text()));
}

bool cReplayTab::f_Play(const QString& l_oDir, QString& l_oErr) {
    if (!QFileInfo::exists(QDir(l_oDir).filePath(QStringLiteral("run.sqlite")))) { l_oErr = tr("That run has no record (run.sqlite): it cannot be played back."); return false; }
    // the game view as the run was made: 1280 x 720, no 3D battle stage, no opening story (a new game each time)
    if (!m_pView->f_SetReplayMode(true) || !f_Game()) { l_oErr = tr("The game could not start in replay mode."); return false; }
    std::string l_strErr;
    if (!f_Game()->f_ReplayBegin(l_oDir.toStdString(), l_strErr)) {
        m_pView->f_SetReplayMode(false);
        l_oErr = tr("Could not play it: %1").arg(f_Q(l_strErr));
        return false;
    }
    toms::cRunReplay& l_oR = f_Game()->f_ReplayCtl();
    l_oR.f_SetSpeed(f_StartSpeed());
    l_oR.f_SetPaused(false);
    m_pBar->f_SetRun(l_oR);
    m_pBar->show();
    m_bWasActive = true;
    m_pSay->setText(tr("Playing %1").arg(QFileInfo(l_oDir).fileName()));
    Q_EMIT f_ReplayMode(true);
    m_pView->setFocus();
    return true;
}

void cReplayTab::f_StopReplay() {
    if (!m_pView->f_ReplayMode()) return;
    if (cGame* l_pG = f_Game(); l_pG && l_pG->f_ReplayCtl().f_Active()) l_pG->f_ReplayCtl().f_End();
    m_pView->f_SetReplayMode(false);
    m_pBar->hide();
    m_bWasActive = false;
    m_pSay->setText(tr("The replay stopped."));
    Q_EMIT f_ReplayMode(false);
}

void cReplayTab::f_TogglePause() {
    if (cGame* l_pG = f_Game(); l_pG && l_pG->f_ReplayCtl().f_Active()) l_pG->f_ReplayCtl().f_SetPaused(!l_pG->f_ReplayCtl().f_Paused());
}

void cReplayTab::f_JumpFloor(bool l_bNext) {
    cGame* l_pG = f_Game();
    if (!l_pG || !l_pG->f_ReplayCtl().f_Active()) return;
    toms::cRunReplay& l_oR = l_pG->f_ReplayCtl();
    const int l_iAt = l_oR.f_Update();
    int l_iTo = l_bNext ? -1 : 0;
    for (const auto& l_oM : l_oR.f_Marks()) {
        if (l_oM.m_strKind != toms::rec_event::g_pszFloor) continue;
        if (l_bNext && l_oM.m_iUpdate > l_iAt + 1) { l_iTo = l_oM.m_iUpdate; break; }
        if (!l_bNext && l_oM.m_iUpdate < l_iAt - 30) l_iTo = l_oM.m_iUpdate;   // (just past a floor's start: the one before)
    }
    if (l_iTo >= 0) l_oR.f_SeekTo(l_iTo);
}

void cReplayTab::f_SpeedStep(bool l_bUp) {
    if (cGame* l_pG = f_Game(); l_pG && l_pG->f_ReplayCtl().f_Active())
        l_pG->f_ReplayCtl().f_SetSpeed(l_pG->f_ReplayCtl().f_Speed() * (l_bUp ? 2.0f : 0.5f));
}

void cReplayTab::f_Tick() {
    if (!m_pBar->isVisible()) return;
    cGame* l_pG = f_Game();
    if (!l_pG) return;
    toms::cRunReplay& l_oR = l_pG->f_ReplayCtl();
    m_pBar->f_Show(l_oR, l_oR.f_Active());
}

// ================================================================ the Tuning tab (F9)

cTuningTab::cTuningTab(cBgfxViewport* l_pView, QWidget* l_pParent) : QWidget(l_pParent), m_pView(l_pView) {
    auto* l_pV = new QVBoxLayout(this);
    l_pV->addWidget(new QLabel(tr("The fight's monsters (docs/gameplay/34 §6.3): in a battle, auto-play or a replay. "
                                  "Change the New column, then Apply (this fight) or Save (enemies.json and the tuning log).")));
    auto* l_pTop = new QHBoxLayout();
    m_pPause = new QCheckBox(tr("Pause the fight"));
    m_pPause->setToolTip(tr("Everything waits (in a replay: the replay's own pause)"));
    m_pFoe = new QComboBox();
    m_pFoe->setMinimumWidth(220);
    l_pTop->addWidget(m_pPause);
    l_pTop->addWidget(new QLabel(tr("Monster")));
    l_pTop->addWidget(m_pFoe, 1);
    l_pV->addLayout(l_pTop);
    m_pState = new QLabel();
    l_pV->addWidget(m_pState);
    m_pTable = new QTableWidget(0, 4);
    m_pTable->setHorizontalHeaderLabels({tr("Field"), tr("In this fight"), tr("enemies.json"), tr("New")});
    m_pTable->horizontalHeader()->setStretchLastSection(true);
    m_pTable->verticalHeader()->hide();
    l_pV->addWidget(m_pTable, 1);
    m_pWhy = new QLineEdit();
    m_pWhy->setPlaceholderText(tr("Why (written into the tuning log)"));
    l_pV->addWidget(m_pWhy);
    auto* l_pButtons = new QHBoxLayout();
    auto* l_pApply = new QPushButton(tr("Apply to this fight"));
    auto* l_pSave = new QPushButton(tr("Save to enemies.json"));
    auto* l_pReset = new QPushButton(tr("Reset"));
    l_pReset->setToolTip(tr("New = enemies.json again"));
    l_pButtons->addWidget(l_pApply);
    l_pButtons->addWidget(l_pSave);
    l_pButtons->addWidget(l_pReset);
    l_pButtons->addStretch(1);
    l_pV->addLayout(l_pButtons);
    m_pLast = new QLabel();
    m_pLast->setWordWrap(true);
    l_pV->addWidget(m_pLast);

    connect(m_pPause, &QCheckBox::toggled, this, [this](bool l_bOn) {
        cGame* l_pG = f_Game();
        if (m_bFilling || !l_pG) return;
        if (l_pG->f_ReplayCtl().f_Active()) l_pG->f_ReplayCtl().f_SetPaused(l_bOn);
        else l_pG->f_SetTunePaused(l_bOn);
    });
    connect(m_pFoe, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { if (!m_bFilling) f_FillTable(); });
    connect(m_pTable, &QTableWidget::itemChanged, this, [this](QTableWidgetItem* l_pI) {
        const toms::sTuneFoe* l_pF = f_Foe();
        if (m_bFilling || !l_pF || l_pI->column() != 3) return;
        bool l_bOk = false;
        const double l_dV = l_pI->text().toDouble(&l_bOk);
        if (l_bOk) m_mapEdit[l_pF->m_strId][m_pTable->item(l_pI->row(), 0)->text().toStdString()] = l_dV;
    });
    connect(l_pApply, &QPushButton::clicked, this, [this] {
        const toms::sTuneFoe* l_pF = f_Foe();
        if (cGame* l_pG = f_Game(); l_pG && l_pF) l_pG->f_TuneApply(l_pF->m_iIndex, m_mapEdit[l_pF->m_strId]);
        f_Tick();
    });
    connect(l_pSave, &QPushButton::clicked, this, [this] {
        const toms::sTuneFoe* l_pF = f_Foe();
        cGame* l_pG = f_Game();
        if (!l_pG || !l_pF) return;
        const std::string l_strId = l_pF->m_strId;
        l_pG->f_TuneSave(l_strId, m_mapEdit[l_strId], m_pWhy->text().toStdString());
        f_Tick();
        Q_EMIT f_Saved(f_Q(l_strId));
    });
    connect(l_pReset, &QPushButton::clicked, this, [this] {
        if (const toms::sTuneFoe* l_pF = f_Foe()) m_mapEdit[l_pF->m_strId] = l_pF->m_mapFile;
        f_FillTable();
    });
    m_oTimer.setInterval(300);
    connect(&m_oTimer, &QTimer::timeout, this, &cTuningTab::f_Tick);
    m_oTimer.start();
}

cGame* cTuningTab::f_Game() const { return m_pView->f_Session().f_Game(); }

const toms::sTuneFoe* cTuningTab::f_Foe() const {
    const int l_iAt = m_pFoe->currentIndex();
    return l_iAt >= 0 && l_iAt < (int)m_oFrame.m_vFoes.size() ? &m_oFrame.m_vFoes[(size_t)l_iAt] : nullptr;
}

void cTuningTab::f_Tick() {
    cGame* l_pG = f_Game();
    if (!l_pG || !isVisible()) return;
    m_oFrame = l_pG->f_TuneFrame();
    std::string l_strKey;
    for (const toms::sTuneFoe& l_oF : m_oFrame.m_vFoes) l_strKey += l_oF.m_strId + "|";
    m_bFilling = true;
    m_pPause->setChecked(m_oFrame.m_bPaused);
    if (l_strKey != m_strFightKey) {   // another fight: its monsters, their New values from the file
        m_strFightKey = l_strKey;
        m_mapEdit.clear();
        m_pFoe->clear();
        for (const toms::sTuneFoe& l_oF : m_oFrame.m_vFoes) {
            m_pFoe->addItem(QStringLiteral("%1 (%2)").arg(f_Q(l_oF.m_strName), f_Q(l_oF.m_strId)));
            m_mapEdit[l_oF.m_strId] = l_oF.m_mapFile;
        }
    }
    m_bFilling = false;
    m_pState->setText(!m_oFrame.m_bInBattle ? tr("No fight now: start one (▶ Battle), or play auto-play or a replay to a fight.")
                                            : tr("%n monster(s) in the fight", nullptr, (int)m_oFrame.m_vFoes.size()));
    m_pLast->setText(f_Q(m_oFrame.m_strLastSave));
    f_FillTable();
}

void cTuningTab::f_FillTable() {
    const toms::sTuneFoe* l_pF = f_Foe();
    if (!l_pF) { m_pTable->setRowCount(0); return; }
    QWidget* l_pFocus = QApplication::focusWidget();
    if (l_pFocus && l_pFocus != m_pTable && m_pTable->isAncestorOf(l_pFocus)) return;   // a cell being typed in: not under the person's typing
    m_bFilling = true;
    const toms::tTuneValues& l_mapNew = m_mapEdit[l_pF->m_strId];
    m_pTable->setRowCount((int)l_pF->m_mapFile.size());
    int l_iRow = 0;
    for (const auto& [l_strField, l_dFile] : l_pF->m_mapFile) {
        const auto l_itFight = l_pF->m_mapFight.find(l_strField);
        const auto l_itNew = l_mapNew.find(l_strField);
        const double l_dNew = l_itNew != l_mapNew.end() ? l_itNew->second : l_dFile;
        m_pTable->setItem(l_iRow, 0, f_Cell(f_Q(l_strField)));
        m_pTable->setItem(l_iRow, 1, f_Cell(l_itFight != l_pF->m_mapFight.end() ? QString::number(l_itFight->second) : QString()));
        m_pTable->setItem(l_iRow, 2, f_Cell(QString::number(l_dFile)));
        auto* l_pNew = new QTableWidgetItem(QString::number(l_dNew));
        if (l_dNew != l_dFile) l_pNew->setForeground(QColor(230, 170, 40));
        m_pTable->setItem(l_iRow, 3, l_pNew);
        l_iRow++;
    }
    m_bFilling = false;
}

// ================================================================ the Auto-play tab (F7)

cAutoPlayTab::cAutoPlayTab(cBgfxViewport* l_pView, const QString& l_oDataDir, const QString& l_oRoot, QWidget* l_pParent)
    : QWidget(l_pParent), m_pView(l_pView), m_oDataDir(l_oDataDir), m_oRoot(l_oRoot) {
    // its offscreen runs are the game itself: toms_game.exe beside this program
    toms::cAutoLaunch::f_SetGameExe(QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("toms_game.exe")).toStdString());
    auto* l_pSplit = new QSplitter(Qt::Vertical);
    auto* l_pV = new QVBoxLayout(this);
    l_pV->setContentsMargins(0, 0, 0, 0);
    l_pV->addWidget(l_pSplit);

    // ---- the settings
    auto* l_pSet = new QGroupBox(tr("Settings (data/autoplay.json)"));
    auto* l_pSetV = new QVBoxLayout(l_pSet);
    m_pPreset = new QComboBox();
    l_pSetV->addWidget(m_pPreset);
    auto* l_pFormW = new QWidget();
    m_pForm = new QFormLayout(l_pFormW);
    auto* l_pScroll = new QScrollArea();
    l_pScroll->setWidgetResizable(true);
    l_pScroll->setWidget(l_pFormW);
    l_pSetV->addWidget(l_pScroll, 1);
    l_pSplit->addWidget(l_pSet);

    // ---- here, and offscreen
    auto* l_pRun = new QGroupBox(tr("Run"));
    auto* l_pRunV = new QVBoxLayout(l_pRun);
    auto* l_pHereRow = new QHBoxLayout();
    auto* l_pStart = new QPushButton(tr("▶ Start here"));
    l_pStart->setToolTip(tr("A new game in the game view, played by auto-play with these settings"));
    auto* l_pStop = new QPushButton(tr("Stop"));
    m_pHereSpeed = new QComboBox();
    for (int l_iS : {1, 2, 4, 8, 16}) m_pHereSpeed->addItem(QStringLiteral("x%1").arg(l_iS), l_iS);
    l_pHereRow->addWidget(l_pStart);
    l_pHereRow->addWidget(l_pStop);
    l_pHereRow->addWidget(new QLabel(tr("Speed")));
    l_pHereRow->addWidget(m_pHereSpeed);
    l_pHereRow->addStretch(1);
    l_pRunV->addLayout(l_pHereRow);
    m_pHere = new QLabel();
    m_pHere->setWordWrap(true);
    l_pRunV->addWidget(m_pHere);
    m_pLog = new QPlainTextEdit();
    m_pLog->setReadOnly(true);
    m_pLog->setMaximumBlockCount(400);
    m_pLog->setMinimumHeight(60);
    l_pRunV->addWidget(m_pLog, 1);
    auto* l_pOffRow = new QHBoxLayout();
    m_pRuns = new QSpinBox();
    m_pRuns->setRange(1, 20);
    m_pRuns->setPrefix(tr("runs: "));
    m_pRuns->setToolTip(tr("This many runs of the settings, seeds seed, seed+1, ..."));
    auto* l_pOff = new QPushButton(tr("Run offscreen"));
    auto* l_pEvery = new QPushButton(tr("Run every ready-made"));
    auto* l_pStopAll = new QPushButton(tr("Stop all"));
    l_pOffRow->addWidget(m_pRuns);
    l_pOffRow->addWidget(l_pOff);
    l_pOffRow->addWidget(l_pEvery);
    l_pOffRow->addWidget(l_pStopAll);
    l_pOffRow->addStretch(1);
    l_pRunV->addLayout(l_pOffRow);
    m_pOff = new QLabel();
    m_pOff->setWordWrap(true);
    l_pRunV->addWidget(m_pOff);
    l_pSplit->addWidget(l_pRun);

    // ---- the results
    auto* l_pRes = new QGroupBox(tr("Results"));
    auto* l_pResV = new QVBoxLayout(l_pRes);
    auto* l_pResRow = new QHBoxLayout();
    auto* l_pAgain = new QPushButton(tr("Read again"));
    auto* l_pCompare = new QPushButton(tr("Compare ticked"));
    auto* l_pReplay = new QPushButton(tr("Replay selected"));
    l_pResRow->addWidget(l_pAgain);
    l_pResRow->addWidget(l_pCompare);
    l_pResRow->addWidget(l_pReplay);
    l_pResRow->addStretch(1);
    l_pResV->addLayout(l_pResRow);
    m_pResults = new QTableWidget(0, 10);
    m_pResults->setHorizontalHeaderLabels({QString(), tr("Run"), tr("Success"), tr("Detour"), tr("Time"), tr("Top"), tr("Lv"), tr("Fights"), tr("Deaths"), tr("How it stopped")});
    m_pResults->horizontalHeader()->setStretchLastSection(true);
    m_pResults->verticalHeader()->hide();
    m_pResults->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pResults->setSelectionMode(QAbstractItemView::SingleSelection);
    l_pResV->addWidget(m_pResults, 1);
    l_pSplit->addWidget(l_pRes);
    l_pSplit->setSizes({360, 260, 320});

    // ---- the ready-made settings
    const QString l_oPath = QDir(m_oDataDir).filePath(QStringLiteral("autoplay.json"));
    QFile l_oF(l_oPath);
    nlohmann::json l_jAll = l_oF.open(QIODevice::ReadOnly) ? nlohmann::json::parse(l_oF.readAll().toStdString(), nullptr, false) : nlohmann::json();
    if (l_jAll.is_object()) {
        m_jDefaults = toms::f_AutoProfileToJson(toms::f_AutoProfileFromJson(l_jAll.value(toms::field::g_pszDefaults, nlohmann::json::object())));
        m_fOffscreenSpeed = l_jAll.value(toms::field::g_pszOffscreenSpeed, m_fOffscreenSpeed);
        if (l_jAll.contains(toms::field::g_pszProfiles) && l_jAll[toms::field::g_pszProfiles].is_array()) m_jPresets = l_jAll[toms::field::g_pszProfiles];
    }
    m_pPreset->addItem(tr("(the defaults)"));
    for (const auto& l_jP : m_jPresets) m_pPreset->addItem(f_Q(l_jP.value(toms::field::g_pszName, std::string("?"))));
    connect(m_pPreset, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int l_iAt) {
        const toms::sAutoProfile l_oBase = toms::f_AutoProfileFromJson(m_jDefaults);
        f_ShowProfile(l_iAt <= 0 ? m_jDefaults : toms::f_AutoProfileToJson(toms::f_AutoProfileFromJson(m_jPresets[(size_t)(l_iAt - 1)], l_oBase)));
    });
    m_pPreset->setCurrentIndex(std::min(3, (int)m_jPresets.size()));   // the average player first
    if (m_pPreset->currentIndex() == 0) f_ShowProfile(m_jDefaults);

    connect(l_pStart, &QPushButton::clicked, this, [this] {
        cGame* l_pG = f_Game();
        if (!l_pG) return;
        toms::sAutoProfile l_oP = toms::f_AutoProfileFromJson(f_ProfileJson(), toms::f_AutoProfileFromJson(m_jDefaults));
        l_oP.m_fSpeed = (float)m_pHereSpeed->currentData().toInt();
        l_pG->f_AutoBegin(l_oP, std::string(), true);
        m_pView->setFocus();
    });
    connect(l_pStop, &QPushButton::clicked, this, [this] { if (cGame* l_pG = f_Game()) l_pG->f_AutoStop("stopped by hand"); });
    connect(m_pHereSpeed, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { if (cGame* l_pG = f_Game()) l_pG->f_AutoSetSpeed((float)m_pHereSpeed->currentData().toInt()); });
    connect(l_pOff, &QPushButton::clicked, this, [this] {
        nlohmann::json l_jP = f_ProfileJson();
        const uint32_t l_uSeed = l_jP.value(toms::field::g_pszSeed, 1u);
        m_oOffErr.clear();
        for (int l_i = 0; l_i < m_pRuns->value(); l_i++) { l_jP[toms::field::g_pszSeed] = l_uSeed + (uint32_t)l_i; f_LaunchOne(l_jP); }
    });
    connect(l_pEvery, &QPushButton::clicked, this, [this] {
        m_oOffErr.clear();
        const toms::sAutoProfile l_oBase = toms::f_AutoProfileFromJson(m_jDefaults);
        for (const auto& l_jP : m_jPresets) f_LaunchOne(toms::f_AutoProfileToJson(toms::f_AutoProfileFromJson(l_jP, l_oBase)));
    });
    connect(l_pStopAll, &QPushButton::clicked, this, [this] { m_oLaunch.f_StopAll(); });
    connect(l_pAgain, &QPushButton::clicked, this, &cAutoPlayTab::f_Rescan);
    connect(l_pCompare, &QPushButton::clicked, this, &cAutoPlayTab::f_Compare);
    connect(l_pReplay, &QPushButton::clicked, this, [this] {
        const int l_iRow = m_pResults->currentRow();
        if (l_iRow >= 0 && l_iRow < (int)m_vRuns.size()) Q_EMIT f_ReplayRequest(f_Q(m_vRuns[(size_t)l_iRow].m_strDir));
    });
    connect(m_pResults, &QTableWidget::cellDoubleClicked, this, [this](int l_iRow, int) {
        if (l_iRow >= 0 && l_iRow < (int)m_vRuns.size()) Q_EMIT f_ReplayRequest(f_Q(m_vRuns[(size_t)l_iRow].m_strDir));
    });
    m_oTimer.setInterval(500);
    connect(&m_oTimer, &QTimer::timeout, this, &cAutoPlayTab::f_Tick);
    m_oTimer.start();
    f_Rescan();
}

cGame* cAutoPlayTab::f_Game() const { return m_pView->f_Session().f_Game(); }

bool cAutoPlayTab::f_SelectPreset(const QString& l_oName) {
    const int l_iAt = m_pPreset->findText(l_oName);
    if (l_iAt < 0) return false;
    m_pPreset->setCurrentIndex(l_iAt);
    return true;
}

// the form: one line a setting, its widget by its value's kind (a list or a table: its JSON)
void cAutoPlayTab::f_ShowProfile(const nlohmann::json& l_jP) {
    while (m_pForm->rowCount() > 0) m_pForm->removeRow(0);
    m_vFields.clear();
    m_jShown = l_jP;
    for (const auto& [l_strKey, l_jV] : l_jP.items()) {
        QWidget* l_pW = nullptr;
        if (l_jV.is_boolean()) { auto* l_pC = new QCheckBox(); l_pC->setChecked(l_jV.get<bool>()); l_pW = l_pC; }
        else if (l_jV.is_number_integer() || l_jV.is_number_unsigned()) { auto* l_pS = new QSpinBox(); l_pS->setRange(-1000000000, 1000000000); l_pS->setValue((int)l_jV.get<long long>()); l_pW = l_pS; }
        else if (l_jV.is_number()) { auto* l_pD = new QDoubleSpinBox(); l_pD->setRange(-1e9, 1e9); l_pD->setDecimals(3); l_pD->setSingleStep(0.05); l_pD->setValue(l_jV.get<double>()); l_pW = l_pD; }
        else if (l_jV.is_string()) l_pW = new QLineEdit(f_Q(l_jV.get<std::string>()));
        else l_pW = new QLineEdit(f_Q(l_jV.dump()));
        m_pForm->addRow(f_Q(l_strKey), l_pW);
        m_vFields.push_back({l_strKey, l_pW});
    }
}

nlohmann::json cAutoPlayTab::f_ProfileJson() const {
    nlohmann::json l_jP = m_jShown;
    for (const auto& [l_strKey, l_pW] : m_vFields) {
        if (auto* l_pC = qobject_cast<QCheckBox*>(l_pW)) l_jP[l_strKey] = l_pC->isChecked();
        else if (auto* l_pS = qobject_cast<QSpinBox*>(l_pW)) l_jP[l_strKey] = l_pS->value();
        else if (auto* l_pD = qobject_cast<QDoubleSpinBox*>(l_pW)) l_jP[l_strKey] = l_pD->value();
        else if (auto* l_pL = qobject_cast<QLineEdit*>(l_pW)) {
            if (m_jShown[l_strKey].is_string()) l_jP[l_strKey] = l_pL->text().toStdString();
            else if (const nlohmann::json l_jV = nlohmann::json::parse(l_pL->text().toStdString(), nullptr, false); !l_jV.is_discarded()) l_jP[l_strKey] = l_jV;
        }
    }
    return l_jP;
}

void cAutoPlayTab::f_LaunchOne(nlohmann::json l_jP) {
    l_jP[toms::field::g_pszSpeed] = m_fOffscreenSpeed;
    std::string l_strErr;
    if (!m_oLaunch.f_Launch(l_jP, m_oRoot.toStdString(), m_pView->f_AssetDir().toStdString(), l_strErr)) m_oOffErr = f_Q(l_strErr);
}

void cAutoPlayTab::f_Tick() {
    m_oLaunch.f_Poll();
    const int l_iRunning = m_oLaunch.f_Running();
    QString l_oOff = tr("%1 running, %2 started here; results go to %3").arg(l_iRunning).arg(m_oLaunch.f_Jobs().size()).arg(m_oRoot);
    for (const toms::sAutoJob& l_oJ : m_oLaunch.f_Jobs())
        if (l_oJ.m_bDone && l_oJ.m_iExit != 0) l_oOff += tr("\n%1 ended with %2 (see run.log in its folder)").arg(f_Q(l_oJ.m_strName)).arg(l_oJ.m_iExit);
    m_pOff->setText(m_oOffErr.isEmpty() ? l_oOff : l_oOff + QLatin1Char('\n') + m_oOffErr);
    if (l_iRunning != m_iLastRunning) { m_iLastRunning = l_iRunning; f_Rescan(); }   // a run ended: its result
    cGame* l_pG = f_Game();
    if (!l_pG || !isVisible()) return;
    const toms::sAutoPanelFrame l_oF = l_pG->f_AutoPanelFrame();
    m_pHere->setText(l_oF.m_bRunning ? tr("Running on %1: %2 fights, highest F%3, %4 game time; going for: %5")
                                           .arg(f_Q(l_oF.m_strFloor)).arg(l_oF.m_iFights).arg(l_oF.m_iMaxFloor).arg(f_Clock(l_oF.m_iGameMs)).arg(f_Q(l_oF.m_strGoal))
                                     : l_oF.m_strStop.empty() ? tr("Not running.") : tr("Stopped: %1").arg(f_Q(l_oF.m_strStop)));
    if (l_oF.m_pLog) {
        QString l_oText;
        for (const std::string& l_strL : *l_oF.m_pLog) l_oText += f_Q(l_strL) + QLatin1Char('\n');
        if (l_oText != m_pLog->toPlainText() + QLatin1Char('\n') && l_oText != m_pLog->toPlainText()) { m_pLog->setPlainText(l_oText); m_pLog->moveCursor(QTextCursor::End); }
    }
}

void cAutoPlayTab::f_Rescan() {
    namespace fs = std::filesystem;
    m_vRuns.clear();
    std::error_code l_oEc;
    const fs::path l_oRoot = fs::u8path(m_oRoot.toStdString());
    if (fs::is_directory(l_oRoot, l_oEc))
        for (const fs::directory_entry& l_oE : fs::directory_iterator(l_oRoot, l_oEc))
            if (l_oE.is_directory() && l_oE.path().filename().string() != "replay_save") m_vRuns.push_back(toms::cAutoPanel::f_ReadRun(l_oE.path().string()));
    std::sort(m_vRuns.begin(), m_vRuns.end(), [](const toms::sAutoRunRow& l_oA, const toms::sAutoRunRow& l_oB) { return l_oA.m_strFolder > l_oB.m_strFolder; });
    f_FillResults();
}

void cAutoPlayTab::f_FillResults() {
    m_pResults->setRowCount((int)m_vRuns.size());
    for (int l_iRow = 0; l_iRow < (int)m_vRuns.size(); l_iRow++) {
        const toms::sAutoRunRow& l_oR = m_vRuns[(size_t)l_iRow];
        auto* l_pTick = new QTableWidgetItem();
        l_pTick->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        l_pTick->setCheckState(Qt::Unchecked);
        m_pResults->setItem(l_iRow, 0, l_pTick);
        const nlohmann::json& l_jP = l_oR.m_jParams;
        const nlohmann::json& l_jRes = l_oR.m_jResult;
        const QStringList l_oCells = {f_Q(l_oR.m_strFolder), f_Val(l_jP, toms::field::g_pszSuccess, 2), f_Val(l_jP, toms::field::g_pszDetour, 2),
                                      l_oR.m_bFinished ? f_Clock(l_jRes.value(toms::field::g_pszGameMs, 0)) : tr("(running)"), f_Val(l_jRes, toms::field::g_pszMaxFloor),
                                      f_Val(l_jRes, toms::field::g_pszLv), f_Val(l_jRes, toms::field::g_pszFights), f_Val(l_jRes, toms::field::g_pszDeaths), f_Val(l_jRes, toms::field::g_pszStop)};
        for (int l_iC = 0; l_iC < l_oCells.size(); l_iC++) m_pResults->setItem(l_iRow, l_iC + 1, f_Cell(l_oCells[l_iC]));
    }
    m_pResults->resizeColumnsToContents();
}

void cAutoPlayTab::f_Compare() {
    std::vector<const toms::sAutoRunRow*> l_vTicked;
    for (int l_iRow = 0; l_iRow < m_pResults->rowCount() && l_iRow < (int)m_vRuns.size(); l_iRow++)
        if (m_pResults->item(l_iRow, 0) && m_pResults->item(l_iRow, 0)->checkState() == Qt::Checked) l_vTicked.push_back(&m_vRuns[(size_t)l_iRow]);
    if (l_vTicked.size() < 2) { m_oOffErr = tr("Tick two or more runs to compare them."); return; }
    const auto l_vLines = toms::cAutoPanel::f_CompareLines(l_vTicked);
    auto* l_pDlg = new QDialog(this);
    l_pDlg->setAttribute(Qt::WA_DeleteOnClose);
    l_pDlg->setWindowTitle(tr("Compare %1 runs (what differs in yellow)").arg(l_vTicked.size()));
    l_pDlg->resize(1100, 700);
    auto* l_pTable = new QTableWidget((int)l_vLines.size(), 1 + (int)l_vTicked.size(), l_pDlg);
    QStringList l_oHead = {QString()};
    for (const toms::sAutoRunRow* l_pR : l_vTicked) l_oHead << f_Q(l_pR->m_strFolder);
    l_pTable->setHorizontalHeaderLabels(l_oHead);
    l_pTable->verticalHeader()->hide();
    for (int l_iRow = 0; l_iRow < (int)l_vLines.size(); l_iRow++) {
        const auto& [l_strLabel, l_vV] = l_vLines[(size_t)l_iRow];
        const bool l_bDiffers = std::any_of(l_vV.begin(), l_vV.end(), [&](const std::string& l_strV) { return l_strV != l_vV.front(); });
        l_pTable->setItem(l_iRow, 0, f_Cell(f_Q(l_strLabel)));
        for (int l_iC = 0; l_iC < (int)l_vV.size(); l_iC++) {
            QTableWidgetItem* l_pI = f_Cell(f_Q(l_vV[(size_t)l_iC]));
            if (l_bDiffers) l_pI->setBackground(QColor(255, 220, 90, 90));
            l_pTable->setItem(l_iRow, l_iC + 1, l_pI);
        }
    }
    l_pTable->resizeColumnsToContents();
    auto* l_pV = new QVBoxLayout(l_pDlg);
    l_pV->addWidget(l_pTable);
    l_pDlg->show();
}

}  // namespace bed
