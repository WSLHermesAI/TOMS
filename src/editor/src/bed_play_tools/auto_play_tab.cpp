// auto_play_tab.cpp -- see auto_play_tab.h: the tab put together, the runs started and followed. Its steps are in
// auto_play_steps.cpp, its results in auto_play_results.cpp.
#include "auto_play_tab.h"
#include "auto_pilot.h"   // toms::f_AutoProfileFromJson
#include "bed_auto_parts.h"   // cNoWheel
#include "bed_perf_runs.h"
#include "bed_play_tools.h"   // f_Clock
#include "bed_run_logs.h"
#include "bgfx_viewport.h"
#include "field_keys.h"
#include "game.h"
#include "play_helpers.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QGroupBox>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QSplitter>
#include <QTableWidget>
#include <QTextCursor>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <filesystem>

namespace bed {

cAutoPlayTab::cAutoPlayTab(cBgfxViewport* l_pView, const QString& l_oDataDir, const QString& l_oRoot, QWidget* l_pParent)
    : QWidget(l_pParent), m_pView(l_pView), m_oDataDir(l_oDataDir), m_oRoot(l_oRoot) {
    new cNoWheel(this);
    // its runs are the game itself: toms_game.exe beside this program
    toms::cAutoLaunch::f_SetGameExe(QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("toms_game.exe")).toStdString());
    auto* l_pSplit = new QSplitter(Qt::Vertical);
    auto* l_pV = new QVBoxLayout(this);
    l_pV->setContentsMargins(0, 0, 0, 0);
    l_pV->addWidget(l_pSplit);

    // ---- the steps (the owner, 2026-12-14: "use step by step to ask what want to test"): what, who, how many, start
    auto* l_pSteps = new QWidget();
    auto* l_pStepsV = new QVBoxLayout(l_pSteps);
    auto* l_pStepsScroll = new QScrollArea();
    l_pStepsScroll->setWidgetResizable(true);
    l_pStepsScroll->setWidget(l_pSteps);
    l_pSplit->addWidget(l_pStepsScroll);
    f_BuildWhat(l_pStepsV);
    f_BuildHow(l_pStepsV);
    f_BuildWho(l_pStepsV);
    f_BuildGo(l_pStepsV);
    m_pSplit = l_pSplit;
    f_BuildRunLogs();
    f_BuildResults();
    l_pSplit->setSizes({560, 0, 360});
    f_LoadPresets();

    connect(m_pModes, &QButtonGroup::idClicked, this, [this](int) { f_UpdateSteps(); });
    connect(m_pRuns, qOverload<int>(&QSpinBox::valueChanged), this, [this](int) { f_UpdateSteps(); });
    connect(m_pStart, &QPushButton::clicked, this, &cAutoPlayTab::f_Start);
    connect(m_pStop, &QPushButton::clicked, this, [this] {
        if (!f_InView()) { m_pPerf->f_ForgetWaiting(); m_oLaunch.f_StopAll(); return; }
        if (cGame* l_pG = f_Game()) {
            l_pG->f_AutoSetPaused(false);
            l_pG->f_AutoStop(m_pModes->checkedId() == g_iModeTakeTurns ? "handed to the player" : "stopped by hand");
        }
        m_pView->setFocus();   // the keys go to the game again (not to this button): the hero is the person's
    });
    connect(m_pHereSpeed, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { if (cGame* l_pG = f_Game()) l_pG->f_AutoSetSpeed((float)m_pHereSpeed->currentData().toDouble()); });
    connect(m_pPause, &QPushButton::clicked, this, [this] {
        if (cGame* l_pG = f_Game(); l_pG && l_pG->f_AutoRunning()) l_pG->f_AutoSetPaused(!l_pG->f_AutoPaused());
        m_pView->setFocus();
    });
    connect(m_pTarget, &QComboBox::currentTextChanged, this, [this](const QString&) { f_UpdateSteps(); });
    f_UpdateSteps();
    m_oTimer.setInterval(500);
    connect(&m_oTimer, &QTimer::timeout, this, &cAutoPlayTab::f_Tick);
    m_oTimer.start();
    f_Rescan();
}

cGame* cAutoPlayTab::f_Game() const { return m_pView->f_Session().f_Game(); }

bool cAutoPlayTab::f_InView() const { const int l_iMode = m_pModes->checkedId(); return l_iMode == g_iModeHere || l_iMode == g_iModeTakeTurns; }

bool cAutoPlayTab::f_LaunchOne(nlohmann::json l_jP, bool l_bShow, bool l_bPerf) {
    l_jP[toms::field::g_pszSpeed] = m_fOffscreenSpeed;
    if (l_bPerf) m_pPerf->f_Apply(l_jP);
    std::string l_strErr;
    if (m_oLaunch.f_Launch(l_jP, m_oRoot.toStdString(), m_pView->f_AssetDir().toStdString(), l_strErr, l_bShow, l_bPerf)) return true;
    m_oOffErr = f_Q(l_strErr);
    return false;
}

// Runs to record go one at a time, each when no other run of this tab is going: two together slow each other
void cAutoPlayTab::f_LaunchWaiting() {
    nlohmann::json l_jP;
    if (m_oLaunch.f_Running() > 0 || !m_pPerf->f_Next(l_jP)) return;
    if (!f_LaunchOne(l_jP, true, true)) m_pPerf->f_ForgetWaiting();   // (no game program: none of them can start)
}

void cAutoPlayTab::f_Start() {
    m_oOffErr.clear();
    const int l_iMode = m_pModes->checkedId();
    if (f_InView()) {
        cGame* l_pG = f_Game();
        if (!l_pG) return;
        toms::sAutoProfile l_oP = toms::f_AutoProfileFromJson(f_ProfileJson(), toms::f_AutoProfileFromJson(m_jDefaults));
        l_oP.m_fSpeed = (float)m_pHereSpeed->currentData().toDouble();
        // take turns: on from where the game is (the person's moves kept); a new game the first time, or when the view
        // has another game (the test battle)
        const bool l_bNew = l_iMode == g_iModeHere || !m_bTurnsGame || l_pG->f_CurrentFloorId().empty();
        Q_EMIT f_AutoPlayHere();
        l_pG->f_AutoBegin(l_oP, std::string(), l_bNew);
        m_bTurnsGame = l_iMode == g_iModeTakeTurns;
        f_UpdateSteps();
        m_pView->setFocus();
        return;
    }
    if (m_oLaunch.f_Running() == 0) m_pRunLogs->f_Clear(m_oLaunch.f_Jobs().size());   // (some still going: the new ones come under them)
    int l_iStarted = 0;
    if (m_pPerf->f_On()) {   // recorded: one after another
        if (l_iMode == g_iModeEvery) for (int l_iAt = 1; l_iAt <= (int)m_jPresets.size(); l_iAt++) m_pPerf->f_Wait(f_PresetJson(l_iAt));
        else for (const nlohmann::json& l_jP : f_RunProfiles()) m_pPerf->f_Wait(l_jP);
        f_LaunchWaiting();
        f_ShowRunLogs();
        f_Rescan();
        return;
    }
    if (l_iMode == g_iModeEvery) {
        for (int l_iAt = 1; l_iAt <= (int)m_jPresets.size(); l_iAt++) l_iStarted += f_LaunchOne(f_PresetJson(l_iAt), false) ? 1 : 0;
    } else {
        for (const nlohmann::json& l_jP : f_RunProfiles()) l_iStarted += f_LaunchOne(l_jP, l_iMode == g_iModeShown) ? 1 : 0;
    }
    if (l_iStarted > 0 && m_oOffErr.isEmpty()) m_oOffErr = tr("%1 run(s) started: each appears in the results below when it ends.").arg(l_iStarted);
    f_ShowRunLogs();
    f_Rescan();
}

bool cAutoPlayTab::f_IsOurs(const std::string& l_strFolder) const {
    for (const toms::sAutoJob& l_oJ : m_oLaunch.f_Jobs())
        if (!l_oJ.m_bDone && std::filesystem::u8path(l_oJ.m_strDir).filename().u8string() == l_strFolder) return true;
    return false;
}

void cAutoPlayTab::showEvent(QShowEvent* l_pEvent) {
    QWidget::showEvent(l_pEvent);
    QTimer::singleShot(0, this, &cAutoPlayTab::f_AskUnfinished);   // (once the tab is on screen)
}

void cAutoPlayTab::f_OpenHelp() {
    const QString l_oPage = QDir::cleanPath(QDir(m_oDataDir).filePath(QStringLiteral("../../docs/gameplay/balance/autoplay_help.html")));   // name-ok (the help page)
    if (!QFileInfo::exists(l_oPage) || !QDesktopServices::openUrl(QUrl::fromLocalFile(l_oPage)))
        m_oOffErr = tr("The help is docs/gameplay/balance/autoplay_help.html in the TOMS folder; it could not be opened from here.");
}

// The started runs' logs: the new lines, and their place between the steps and the results from the first run on
void cAutoPlayTab::f_ShowRunLogs() {
    m_pRunLogs->f_Follow(m_oLaunch.f_Jobs());
    if (m_pLogsBox->isHidden() && m_pRunLogs->f_Count() > 0) {
        m_pLogsBox->show();
        const int l_iH = std::max(600, m_pSplit->height());
        m_pSplit->setSizes({l_iH * 45 / 100, l_iH * 25 / 100, l_iH * 30 / 100});
    }
}

void cAutoPlayTab::f_Tick() {
    m_oLaunch.f_Poll();
    m_pPerf->f_Follow(m_oLaunch.f_Jobs());   // (one that ended: its page)
    f_LaunchWaiting();
    f_ShowRunLogs();
    const int l_iRunning = m_oLaunch.f_Running();
    QString l_oOff = l_iRunning > 0 ? tr("%1 run(s) going now. Saved to %2").arg(l_iRunning).arg(m_oRoot) : tr("No runs going now. Runs are saved to %1").arg(m_oRoot);
    if (m_pPerf->f_Waiting() > 0) l_oOff += tr("\n%1 more run(s) to record wait for their turn.").arg(m_pPerf->f_Waiting());
    for (const toms::sAutoJob& l_oJ : m_oLaunch.f_Jobs())
        if (l_oJ.m_bDone && l_oJ.m_iExit != 0) l_oOff += tr("\n%1 ended with %2 (see run.log in its folder)").arg(f_Q(l_oJ.m_strName)).arg(l_oJ.m_iExit);
    m_pOff->setText(m_oOffErr.isEmpty() ? l_oOff : l_oOff + QLatin1Char('\n') + m_oOffErr);
    if (l_iRunning != m_iLastRunning) { m_iLastRunning = l_iRunning; f_Rescan(); }   // a run ended: its result
    else if (++m_iRescanTicks >= 10) {   // every 5 s while a row shows "(running)": a run of another session ends too
        m_iRescanTicks = 0;
        bool l_bAny = false;
        for (const toms::sAutoRunRow& l_oR : m_vRuns) l_bAny = l_bAny || (!l_oR.m_bFinished && l_oR.m_llQuietS >= 0 && l_oR.m_llQuietS < toms::cAutoPanel::g_iQuietS + 10);
        if (l_bAny) f_Rescan();
    }
    cGame* l_pG = f_Game();
    if (!l_pG || !isVisible()) return;
    if (m_pTarget->count() <= 1)   // the chests' flags, once the game has read its data
        for (const std::string& l_strT : l_pG->f_AutoTargets()) m_pTarget->addItem(f_Q(l_strT));
    const toms::sAutoPanelFrame l_oF = l_pG->f_AutoPanelFrame();
    m_pPause->setEnabled(l_oF.m_bRunning);
    m_pPause->setText(l_oF.m_bPaused ? tr("▶ Continue") : tr("❚❚ Pause"));
    m_pHere->setText(l_oF.m_bRunning ? (l_oF.m_bPaused ? tr("PAUSED. ") : QString()) + tr("Running on %1: %2 fights, highest F%3, %4 game time; going for: %5")
                                           .arg(f_Q(l_oF.m_strFloor)).arg(l_oF.m_iFights).arg(l_oF.m_iMaxFloor).arg(f_Clock(l_oF.m_iGameMs)).arg(f_Q(l_oF.m_strGoal))
                                     : l_oF.m_strStop.empty() ? tr("Not playing here yet: press Start.")
                                     : m_pModes->checkedId() == g_iModeTakeTurns ? tr("Your turn: click the game view and play (%1). Start: auto-play goes on from there.").arg(f_Q(l_oF.m_strStop))
                                                                                 : tr("Stopped: %1").arg(f_Q(l_oF.m_strStop)));
    if (l_oF.m_pLog) {
        QString l_oText;
        for (const std::string& l_strL : *l_oF.m_pLog) l_oText += f_Q(l_strL) + QLatin1Char('\n');
        if (l_oText != m_pLog->toPlainText() + QLatin1Char('\n') && l_oText != m_pLog->toPlainText()) { m_pLog->setPlainText(l_oText); m_pLog->moveCursor(QTextCursor::End); }
    }
}

}  // namespace bed
