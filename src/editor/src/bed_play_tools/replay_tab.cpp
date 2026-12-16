// replay_tab.cpp -- see replay_tab.h.
#include "replay_tab.h"
#include "bed_auto_parts.h"   // cNoWheel
#include "bed_play_tools.h"   // f_Clock, f_SpeedOfSlider
#include "bgfx_viewport.h"
#include "game.h"
#include "play_helpers.h"
#include "replay_bar.h"
#include "replay_browser.h"   // toms::cReplayBrowser::f_Scan (the runs of a folder)

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSlider>
#include <QTableWidget>
#include <QVBoxLayout>

namespace bed {

cReplayTab::cReplayTab(cBgfxViewport* l_pView, const QString& l_oRoot, QWidget* l_pParent) : QWidget(l_pParent), m_pView(l_pView) {
    new cNoWheel(this);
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

}  // namespace bed
