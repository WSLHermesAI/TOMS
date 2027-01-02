// auto_play_results.cpp -- the Auto-play tab's saved runs (auto_play_tab.h): the table, Compare, Report, Replay, and the
// question about runs that did not finish.
#include "auto_play_tab.h"
#include "bed_auto_parts.h"   // cRunReport
#include "bed_perf_runs.h"
#include "bed_play_tools.h"   // f_Clock
#include "field_keys.h"
#include "play_helpers.h"

#include <QDesktopServices>
#include <QDialog>
#include <QDir>
#include <QGroupBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollBar>
#include <QSplitter>
#include <QTableWidget>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <filesystem>

namespace bed {

void cAutoPlayTab::f_BuildResults() {
    auto* l_pRes = new QGroupBox(tr("Results (saved runs)"));
    auto* l_pResV = new QVBoxLayout(l_pRes);
    auto* l_pResRow = new QHBoxLayout();
    auto* l_pAgain = new QPushButton(tr("Read again"));
    auto* l_pCompare = new QPushButton(tr("Compare ticked"));
    auto* l_pReplay = new QPushButton(tr("Replay selected"));
    auto* l_pFolder = new QPushButton(tr("Open folder"));
    l_pFolder->setToolTip(tr("The selected run's folder (its record, result and logs), or the folder of all runs"));
    l_pResRow->addWidget(l_pAgain);
    l_pResRow->addWidget(l_pCompare);
    l_pResRow->addWidget(l_pReplay);
    m_pReportBtn = new QPushButton(tr("Report of ticked"));
    m_pReportBtn->setObjectName(QStringLiteral("autoReport"));
    m_pReportBtn->setToolTip(tr("The analysis page of the ticked runs only (log/autoplay/report_ticked.html), opened in your browser"));
    l_pReplay->setObjectName(QStringLiteral("autoReplay"));
    l_pReplay->setToolTip(tr("Plays the selected run (or the only ticked one) on the Replay tab"));
    l_pResRow->addWidget(m_pReportBtn);
    auto* l_pPerf = new QPushButton(tr("Performance page"));
    l_pPerf->setObjectName(QStringLiteral("autoPerfPage"));
    l_pPerf->setToolTip(tr("The selected run's performance over time with its video, opened in your browser (runs started with Record performance)"));
    connect(l_pPerf, &QPushButton::clicked, this, &cAutoPlayTab::f_PerfPicked);
    l_pResRow->addWidget(l_pPerf);
    l_pResRow->addWidget(l_pFolder);
    l_pResRow->addStretch(1);
    l_pResV->addLayout(l_pResRow);
    m_pResSay = new QLabel(tr("Click a run to select it, then Replay selected. Tick runs for Compare and Report."));
    m_pResSay->setObjectName(QStringLiteral("autoSay"));
    m_pResSay->setWordWrap(true);
    l_pResV->addWidget(m_pResSay);
    m_pResults = new QTableWidget(0, 10);
    m_pResults->setObjectName(QStringLiteral("autoResults"));
    m_pResults->setHorizontalHeaderLabels({QString(), tr("Run"), tr("Success"), tr("Detour"), tr("Time"), tr("Top"), tr("Lv"), tr("Fights"), tr("Deaths"), tr("How it stopped")});
    m_pResults->horizontalHeader()->setStretchLastSection(true);
    m_pResults->verticalHeader()->hide();
    m_pResults->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pResults->setSelectionMode(QAbstractItemView::SingleSelection);
    l_pResV->addWidget(m_pResults, 1);
    m_pSplit->addWidget(l_pRes);
    connect(l_pAgain, &QPushButton::clicked, this, &cAutoPlayTab::f_Rescan);
    connect(l_pCompare, &QPushButton::clicked, this, &cAutoPlayTab::f_Compare);
    connect(l_pReplay, &QPushButton::clicked, this, &cAutoPlayTab::f_ReplayPicked);
    connect(m_pReportBtn, &QPushButton::clicked, this, &cAutoPlayTab::f_ReportTicked);
    m_pReport = new cRunReport(QDir::cleanPath(QDir(m_oDataDir).filePath(QStringLiteral("../../tools/balance/make_autoplay_report.py"))), m_oRoot, this);   // name-ok (the tool)
    connect(m_pReport, &cRunReport::f_Done, this, [this](bool l_bOk, const QString& l_oText) {
        m_pReportBtn->setEnabled(true);
        f_ShowPage(l_bOk, l_oText);
    });
    connect(l_pFolder, &QPushButton::clicked, this, [this] {
        const int l_iRow = f_PickedRow();
        const QString l_oDir = l_iRow >= 0 ? f_Q(m_vRuns[(size_t)l_iRow].m_strDir) : m_oRoot;
        QDir().mkpath(l_oDir);
        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(QDir::cleanPath(l_oDir)))) m_pResSay->setText(tr("The folder could not be opened: %1").arg(l_oDir));
    });
    connect(m_pResults, &QTableWidget::cellClicked, this, [this](int l_iRow, int) { m_pResults->selectRow(l_iRow); });   // (its tick box too)
    connect(m_pResults, &QTableWidget::cellDoubleClicked, this, [this](int l_iRow, int) {
        if (l_iRow >= 0 && l_iRow < (int)m_vRuns.size()) Q_EMIT f_ReplayRequest(f_Q(m_vRuns[(size_t)l_iRow].m_strDir));
    });
}

std::vector<int> cAutoPlayTab::f_TickedRows() const {
    std::vector<int> l_vRows;
    for (int l_iRow = 0; l_iRow < m_pResults->rowCount() && l_iRow < (int)m_vRuns.size(); l_iRow++)
        if (m_pResults->item(l_iRow, 0) && m_pResults->item(l_iRow, 0)->checkState() == Qt::Checked) l_vRows.push_back(l_iRow);
    return l_vRows;
}

int cAutoPlayTab::f_PickedRow() const {
    const QList<QTableWidgetItem*> l_vSel = m_pResults->selectedItems();
    if (!l_vSel.isEmpty() && l_vSel[0]->row() < (int)m_vRuns.size()) return l_vSel[0]->row();
    const std::vector<int> l_vTicked = f_TickedRows();
    return l_vTicked.size() == 1 ? l_vTicked[0] : -1;
}

void cAutoPlayTab::f_ReplayPicked() {
    const int l_iRow = f_PickedRow();
    if (l_iRow < 0) {
        m_pResSay->setText(f_TickedRows().empty() ? tr("No run is selected: click a run in the table, then Replay selected.")
                                                  : tr("Several runs are ticked: click the one to replay, then Replay selected."));
        return;
    }
    const toms::sAutoRunRow l_oR = m_vRuns[(size_t)l_iRow];   // (copied: a rescan replaces the rows)
    if (!l_oR.m_bRecord) { m_pResSay->setText(tr("%1 has no record (run.sqlite): it cannot be replayed.").arg(f_Q(l_oR.m_strFolder))); return; }
    m_pResSay->setText(tr("Replaying %1 (the Replay tab)").arg(f_Q(l_oR.m_strFolder)));
    Q_EMIT f_ReplayRequest(f_Q(l_oR.m_strDir));
}

void cAutoPlayTab::f_ReportTicked() {
    QStringList l_oFolders;
    const std::vector<int> l_vTicked = f_TickedRows();
    for (int l_iRow : l_vTicked)
        if (m_vRuns[(size_t)l_iRow].m_bFinished) l_oFolders << f_Q(m_vRuns[(size_t)l_iRow].m_strFolder);
    if (l_oFolders.isEmpty()) {
        m_pResSay->setText(l_vTicked.empty() ? tr("Tick the runs to put in the report first.") : tr("The ticked runs have no result yet: the report needs finished runs."));
        return;
    }
    const int l_iLeft = (int)l_vTicked.size() - (int)l_oFolders.size();
    m_pReportBtn->setEnabled(false);
    m_pResSay->setText(tr("Making the report of %1 run(s)... (not finished, left out: %2)").arg(l_oFolders.size()).arg(l_iLeft));
    m_pReport->f_Make(l_oFolders);
}

void cAutoPlayTab::f_ShowPage(bool l_bOk, const QString& l_oPageOrWhy) {
    m_pResSay->setText(l_bOk ? tr("The report: %1").arg(l_oPageOrWhy) : l_oPageOrWhy);
    if (l_bOk && QGuiApplication::platformName() != QStringLiteral("offscreen") && !QDesktopServices::openUrl(QUrl::fromLocalFile(l_oPageOrWhy)))
        m_pResSay->setText(tr("The report is made, but could not be opened from here: %1").arg(l_oPageOrWhy));
}

void cAutoPlayTab::f_PerfPicked() {
    const int l_iRow = f_PickedRow();
    if (l_iRow < 0) { m_pResSay->setText(tr("No run is selected: click a run in the table, then Performance page.")); return; }
    const toms::sAutoRunRow l_oR = m_vRuns[(size_t)l_iRow];
    if (!cPerfRuns::f_HasRecord(l_oR.m_strDir)) {
        m_pResSay->setText(tr("%1 has no performance record: tick Record performance in step 2 before Start.").arg(f_Q(l_oR.m_strFolder)));
        return;
    }
    m_pResSay->setText(tr("Making the performance page of %1...").arg(f_Q(l_oR.m_strFolder)));
    m_pPerf->f_MakePage(l_oR.m_strDir);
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
    // the ticks and the selected run stay through a refill (by folder: a new run on top moves the rows)
    std::set<QString> l_setTicked;
    QString l_oPicked;
    for (int l_iRow = 0; l_iRow < m_pResults->rowCount(); l_iRow++)
        if (m_pResults->item(l_iRow, 0) && m_pResults->item(l_iRow, 1) && m_pResults->item(l_iRow, 0)->checkState() == Qt::Checked)
            l_setTicked.insert(m_pResults->item(l_iRow, 1)->text());
    if (const QList<QTableWidgetItem*> l_vSel = m_pResults->selectedItems(); !l_vSel.isEmpty() && m_pResults->item(l_vSel[0]->row(), 1))
        l_oPicked = m_pResults->item(l_vSel[0]->row(), 1)->text();
    const int l_iScroll = m_pResults->verticalScrollBar()->value();
    m_pResults->setCurrentCell(-1, -1);
    m_pResults->clearSelection();
    m_pResults->setRowCount((int)m_vRuns.size());
    for (int l_iRow = 0; l_iRow < (int)m_vRuns.size(); l_iRow++) {
        const toms::sAutoRunRow& l_oR = m_vRuns[(size_t)l_iRow];
        auto* l_pTick = new QTableWidgetItem();
        l_pTick->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        l_pTick->setCheckState(l_setTicked.count(f_Q(l_oR.m_strFolder)) ? Qt::Checked : Qt::Unchecked);
        m_pResults->setItem(l_iRow, 0, l_pTick);
        const nlohmann::json& l_jP = l_oR.m_jParams;
        const nlohmann::json& l_jRes = l_oR.m_jResult;
        // no result yet: still running (one of ours not ended, or its record just written), else why not
        const toms::eAutoRunState l_eState = toms::cAutoPanel::f_State(l_oR, f_IsOurs(l_oR.m_strFolder));
        const QString l_oTime = l_eState == toms::eAutoRunState::Running ? tr("(running)") : l_eState == toms::eAutoRunState::NotStarted ? tr("(did not start)") : tr("(stopped)");
        const QString l_oWhy = l_eState == toms::eAutoRunState::NotStarted ? tr("its game never started (see run.log in its folder)")
                                                                            : tr("ended with no result: closed, stopped or crashed (see run.log in its folder)");
        const QStringList l_oCells = {f_Q(l_oR.m_strFolder), f_Val(l_jP, toms::field::g_pszSuccess, 2), f_Val(l_jP, toms::field::g_pszDetour, 2),
                                      l_oR.m_bFinished ? f_Clock(l_jRes.value(toms::field::g_pszGameMs, 0)) : l_oTime, f_Val(l_jRes, toms::field::g_pszMaxFloor),
                                      f_Val(l_jRes, toms::field::g_pszLv), f_Val(l_jRes, toms::field::g_pszFights), f_Val(l_jRes, toms::field::g_pszDeaths),
                                      l_oR.m_bFinished || l_eState == toms::eAutoRunState::Running ? f_Val(l_jRes, toms::field::g_pszStop) : l_oWhy};
        for (int l_iC = 0; l_iC < l_oCells.size(); l_iC++) m_pResults->setItem(l_iRow, l_iC + 1, f_Cell(l_oCells[l_iC]));
        if (!l_oPicked.isEmpty() && l_oPicked == f_Q(l_oR.m_strFolder)) m_pResults->selectRow(l_iRow);
    }
    m_pResults->resizeColumnsToContents();
    m_pResults->verticalScrollBar()->setValue(l_iScroll);
}

void cAutoPlayTab::f_Compare() {
    std::vector<const toms::sAutoRunRow*> l_vTicked;
    for (int l_iRow : f_TickedRows()) l_vTicked.push_back(&m_vRuns[(size_t)l_iRow]);
    if (l_vTicked.size() < 2) { m_pResSay->setText(tr("Tick two or more runs to compare them.")); return; }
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

// The owner, 2026-12-14: "some test not finish will ask continue or delete by click tabpage". A run with no result that
// is not going any more (did not start, or stopped): run it again (its own settings and seed: the same game, to its end;
// the old folder removed), delete it, or keep it. Each run is asked about once a session.
void cAutoPlayTab::f_AskUnfinished() {
    if (!isVisible() || QGuiApplication::platformName() == QStringLiteral("offscreen")) return;   // (the self-test: nobody to answer)
    f_Rescan();
    std::vector<const toms::sAutoRunRow*> l_vLeft;
    for (const toms::sAutoRunRow& l_oR : m_vRuns) {
        const toms::eAutoRunState l_eS = toms::cAutoPanel::f_State(l_oR, f_IsOurs(l_oR.m_strFolder));
        if ((l_eS == toms::eAutoRunState::NotStarted || l_eS == toms::eAutoRunState::Stopped) && !m_setAsked.count(l_oR.m_strFolder)) l_vLeft.push_back(&l_oR);
    }
    if (l_vLeft.empty()) return;
    QString l_oList;
    for (size_t l_nI = 0; l_nI < l_vLeft.size() && l_nI < 12; l_nI++) {
        const bool l_bNever = toms::cAutoPanel::f_State(*l_vLeft[l_nI], false) == toms::eAutoRunState::NotStarted;
        l_oList += QStringLiteral("  %1  %2\n").arg(f_Q(l_vLeft[l_nI]->m_strFolder), l_bNever ? tr("(did not start)") : tr("(stopped)"));
    }
    if (l_vLeft.size() > 12) l_oList += tr("  ... and %1 more\n").arg(l_vLeft.size() - 12);
    QMessageBox l_oBox(this);
    l_oBox.setIcon(QMessageBox::Question);
    l_oBox.setWindowTitle(tr("Unfinished runs"));
    l_oBox.setText(tr("%1 run(s) did not finish:").arg(l_vLeft.size()) + QStringLiteral("\n\n") + l_oList);
    l_oBox.setInformativeText(tr("Run again: each starts again, hidden, with its own settings and seed, so it plays the same game to its "
                                 "end; its old folder is removed.\nDelete: their folders are removed.\nKeep: nothing changes."));
    QPushButton* l_pAgain = l_oBox.addButton(tr("Run again"), QMessageBox::AcceptRole);
    QPushButton* l_pDelete = l_oBox.addButton(tr("Delete"), QMessageBox::DestructiveRole);
    QPushButton* l_pKeep = l_oBox.addButton(tr("Keep"), QMessageBox::RejectRole);
    l_oBox.setDefaultButton(l_pKeep);
    l_oBox.exec();
    std::vector<std::pair<std::string, nlohmann::json>> l_vDirs;   // (copied: the rescan below replaces m_vRuns)
    for (const toms::sAutoRunRow* l_pR : l_vLeft) { m_setAsked.insert(l_pR->m_strFolder); l_vDirs.emplace_back(l_pR->m_strDir, l_pR->m_jParams); }
    if (l_oBox.clickedButton() != l_pAgain && l_oBox.clickedButton() != l_pDelete) return;
    const bool l_bAgain = l_oBox.clickedButton() == l_pAgain;
    m_oOffErr.clear();
    int l_iDone = 0;
    for (const auto& [l_strDir, l_jParams] : l_vDirs) {
        if (l_bAgain && (!l_jParams.is_object() || l_jParams.empty())) { m_oOffErr = tr("%1 has no settings to run again; it is kept.").arg(f_Q(l_strDir)); continue; }
        if (l_bAgain && !f_LaunchOne(l_jParams, false)) break;   // (no game program: m_oOffErr says so; the rest kept)
        std::error_code l_oEc;
        std::filesystem::remove_all(std::filesystem::u8path(l_strDir), l_oEc);
        l_iDone++;
    }
    if (m_oOffErr.isEmpty()) m_oOffErr = l_bAgain ? tr("%1 run(s) started again.").arg(l_iDone) : tr("%1 run folder(s) deleted.").arg(l_iDone);
    f_Rescan();
}

}  // namespace bed
