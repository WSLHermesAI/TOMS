// bed_auto_tab_test.cpp -- battle_editor --auto-tab-test: the Auto-play tab by clicks, with made-up runs (docs/gameplay/34
// §6.6): Replay selected (selected, ticked, nothing), ticks and selection through a refill, a player for each run, the
// report of the ticked runs. No GPU, no game started; run with -platform offscreen.
#include "auto_launch.h"
#include "bed_auto_parts.h"
#include "bed_perf_runs.h"
#include "bed_play_tools/auto_play_tab.h"
#include "bed_run_logs.h"
#include "field_keys.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QLabel>
#include <QListWidget>
#include <QMouseEvent>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QSpinBox>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QWheelEvent>

#include <cstdio>

namespace bed {

int f_AutoTabTest(cBgfxViewport* l_pView, const QString& l_oDataDir) {
    int l_iFailed = 0;
    auto l_fnCheck = [&](bool l_bOk, const char* l_pszWhat) {
        std::printf("%s: %s\n", l_bOk ? "ok" : "FAIL", l_pszWhat);
        if (!l_bOk) l_iFailed++;
    };
    QTemporaryDir l_oTmp;
    auto l_fnRun = [&](const QString& l_oFolder, const QByteArray& l_oName, bool l_bRecord) {
        QDir(l_oTmp.path()).mkpath(l_oFolder);
        QFile l_oF(l_oTmp.filePath(l_oFolder + QStringLiteral("/result.json")));
        if (l_oF.open(QIODevice::WriteOnly))
            l_oF.write("{\"params\":{\"name\":\"" + l_oName + "\",\"seed\":1,\"success\":0.7},\"result\":{\"gameMs\":61000,\"maxFloor\":4,"
                       "\"lv\":3,\"stop\":\"x\"},\"floors\":[],\"fights\":[]}");
        QFile l_oR(l_oTmp.filePath(l_oFolder + QStringLiteral("/run.sqlite")));
        if (l_bRecord && l_oR.open(QIODevice::WriteOnly)) l_oR.write("x");
    };
    l_fnRun(QStringLiteral("20260101_000000_1_a"), "average_70", true);
    l_fnRun(QStringLiteral("20260101_000000_2_b"), "skilled_80", true);
    l_fnRun(QStringLiteral("20260101_000000_3_c"), "master_100", false);

    cAutoPlayTab l_oTab(l_pView, l_oDataDir, l_oTmp.path());
    l_oTab.resize(900, 1200);
    l_oTab.show();
    QApplication::processEvents();
    auto* l_pTable = l_oTab.findChild<QTableWidget*>(QStringLiteral("autoResults"));
    auto* l_pReplay = l_oTab.findChild<QPushButton*>(QStringLiteral("autoReplay"));
    auto* l_pReport = l_oTab.findChild<QPushButton*>(QStringLiteral("autoReport"));
    auto* l_pSay = l_oTab.findChild<QLabel*>(QStringLiteral("autoSay"));
    auto* l_pRuns = l_oTab.findChild<QSpinBox*>(QStringLiteral("autoRuns"));
    auto* l_pMaker = l_oTab.findChild<cRunReport*>();
    if (!l_pTable || !l_pReplay || !l_pReport || !l_pSay || !l_pRuns || !l_pMaker) { l_fnCheck(false, "the tab's parts are there"); return 1; }
    l_fnCheck(l_pTable->rowCount() == 3, "three runs in the results (the newest first: c, b, a)");

    QStringList l_oAsked;
    QObject::connect(&l_oTab, &cAutoPlayTab::f_ReplayRequest, &l_oTab, [&](const QString& l_oDir) { l_oAsked << QDir(l_oDir).dirName(); });
    auto l_fnClick = [&](int l_iRow, int l_iCol, int l_iX) {   // a real press and release on a cell
        const QRect l_oR = l_pTable->visualItemRect(l_pTable->item(l_iRow, l_iCol));
        const QPointF l_oP(l_iX >= 0 ? l_oR.left() + l_iX : l_oR.center().x(), l_oR.center().y());
        for (const QEvent::Type l_eT : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease}) {
            QMouseEvent l_oE(l_eT, l_oP, l_pTable->viewport()->mapToGlobal(l_oP), Qt::LeftButton,
                             l_eT == QEvent::MouseButtonPress ? Qt::LeftButton : Qt::NoButton, Qt::NoModifier);
            QApplication::sendEvent(l_pTable->viewport(), &l_oE);
        }
    };
    auto l_fnTicked = [&](int l_iRow) { return l_pTable->item(l_iRow, 0)->checkState() == Qt::Checked; };
    auto l_fnSelected = [&] { return l_pTable->selectedItems().isEmpty() ? -1 : l_pTable->selectedItems()[0]->row(); };

    // ---- Replay selected
    const QString l_oHint = l_pSay->text();
    l_pReplay->click();
    l_fnCheck(l_oAsked.isEmpty() && l_pSay->text() != l_oHint, "nothing selected: it says so");
    l_fnClick(1, 1, -1);
    l_pReplay->click();
    l_fnCheck(l_oAsked == QStringList{QStringLiteral("20260101_000000_2_b")}, "a clicked run is replayed");
    l_pTable->clearSelection();
    l_pTable->item(2, 0)->setCheckState(Qt::Checked);
    l_pReplay->click();
    l_fnCheck(l_oAsked.size() == 2 && l_oAsked[1] == QStringLiteral("20260101_000000_1_a"), "nothing selected, one ticked: that one");
    l_pTable->item(1, 0)->setCheckState(Qt::Checked);
    const QString l_oBefore = l_pSay->text();
    l_pReplay->click();
    l_fnCheck(l_oAsked.size() == 2 && l_pSay->text() != l_oBefore, "two ticked, none selected: it asks which");
    l_fnClick(0, 1, -1);
    l_pReplay->click();
    l_fnCheck(l_oAsked.size() == 2 && l_pSay->text().contains(QStringLiteral("run.sqlite")), "a run with no record: it says so");
    l_pTable->clearSelection();
    l_fnClick(1, 0, 10);
    l_fnCheck(!l_fnTicked(1) && l_fnSelected() == 1, "a click on the tick box changes the tick and selects the run");

    // ---- a refill (a run still going: every 5 s) keeps both, also when a new run comes on top
    l_fnRun(QStringLiteral("20260102_000000_1_d"), "average_70", true);
    l_oTab.f_Rescan();
    l_fnCheck(l_pTable->rowCount() == 4 && l_fnTicked(3) && !l_fnTicked(0) && !l_fnTicked(1) && !l_fnTicked(2), "the ticks stay with their runs");
    l_fnCheck(l_fnSelected() == 2, "and so does the selected run");

    // ---- a player for each run
    l_oTab.f_SetModeForTest(1);
    l_oTab.f_SelectPreset(QStringLiteral("average_70"));
    l_pRuns->setValue(3);
    auto* l_pSecond = l_oTab.findChild<QComboBox*>(QStringLiteral("autoRun2"));
    auto* l_pThird = l_oTab.findChild<QComboBox*>(QStringLiteral("autoRun3"));
    l_fnCheck(l_pSecond && l_pThird && !l_pSecond->isHidden() && !l_pThird->isHidden(), "3 runs: a choice for run 2 and run 3");
    if (l_pSecond && l_pThird) {
        l_pSecond->setCurrentText(QStringLiteral("skilled_80"));
        auto l_fnName = [](const nlohmann::json& l_jP) { return l_jP.value(toms::field::g_pszName, std::string()); };
        auto l_fnSeed = [](const nlohmann::json& l_jP) { return l_jP.value(toms::field::g_pszSeed, 0); };
        const std::vector<nlohmann::json> l_vP = l_oTab.f_RunProfiles();
        l_fnCheck(l_vP.size() == 3 && l_fnName(l_vP[0]) == "average_70" && l_fnName(l_vP[1]) == "skilled_80" && l_fnName(l_vP[2]) == "average_70",
                  "run 2 its own player, run 3 the same as run 1");
        l_fnCheck(l_vP.size() == 3 && l_fnSeed(l_vP[1]) == l_fnSeed(l_vP[0]) + 1 && l_fnSeed(l_vP[2]) == l_fnSeed(l_vP[0]) + 2 &&
                    l_vP[1].value(toms::field::g_pszSuccess, 0.0) > l_vP[0].value(toms::field::g_pszSuccess, 0.0), "each its seed, run 2 its own settings");
        // the wheel over a list or a number box changes nothing
        for (QWidget* l_pW : {static_cast<QWidget*>(l_pSecond), static_cast<QWidget*>(l_pRuns)}) {
            const QPointF l_oAt(l_pW->rect().center());
            l_pW->setFocus();
            for (int l_iTurn : {120, -120, -120}) {
                QWheelEvent l_oE(l_oAt, l_pW->mapToGlobal(l_oAt), QPoint(), QPoint(0, l_iTurn), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
                QApplication::sendEvent(l_pW, &l_oE);
            }
        }
        l_fnCheck(l_pSecond->currentText() == QStringLiteral("skilled_80") && l_pRuns->value() == 3, "the mouse wheel does not change a list or the number of runs");
        l_pRuns->setValue(1);
        l_fnCheck(l_pSecond->isHidden() && l_oTab.f_RunProfiles().size() == 1, "1 run: no more choices");
        l_pRuns->setValue(2);
        l_fnCheck(!l_pSecond->isHidden() && l_pThird->isHidden() && l_fnName(l_oTab.f_RunProfiles()[1]) == "skilled_80", "2 runs: run 2 is back with its choice");
    }

    // ---- a quick check (docs/gameplay/34 §3.7): the target and the chest keys go into every run's settings
    {
        auto* l_pTarget = l_oTab.findChild<QComboBox*>(QStringLiteral("autoTarget"));
        auto* l_pPause = l_oTab.findChild<QPushButton*>(QStringLiteral("autoPause"));
        l_fnCheck(l_pTarget && l_pPause, "the target box and the Pause button are there");
        if (l_pTarget) {
            l_pTarget->setCurrentText(QStringLiteral("chest.opened.chest_f05"));
            const std::vector<nlohmann::json> l_vP = l_oTab.f_RunProfiles();
            l_fnCheck(!l_vP.empty() && l_vP[0].value(toms::field::g_pszUntil, std::string()) == "chest.opened.chest_f05", "the target goes into the runs");
            l_pTarget->setCurrentText(QString());
            l_fnCheck(l_oTab.f_ProfileJson().value(toms::field::g_pszUntil, std::string("?")).empty(), "no target: until is empty");
        }
        l_oTab.f_SetModeForTest(0);
        l_fnCheck(l_pPause && !l_pPause->isHidden(), "watching here: Pause is shown");
        l_oTab.f_SetModeForTest(4);   // take turns (the owner, 2026-12-18): auto-play, then the person, then auto-play again
        auto* l_pStart = l_oTab.findChild<QPushButton*>(QStringLiteral("autoStart"));
        l_fnCheck(l_pPause && !l_pPause->isHidden(), "take turns: Pause is shown");
        l_fnCheck(l_pStart && l_pStart->text().contains(QStringLiteral("new game")), "take turns, nothing started: its Start begins a new game");
        l_oTab.f_SetModeForTest(1);
        l_fnCheck(l_pPause && l_pPause->isHidden(), "hidden runs: no Pause");
    }

    // ---- record performance (docs/engine/35): asked only where runs are started, its length and speed, one after another
    {
        auto* l_pPerf = l_oTab.findChild<cPerfRuns*>();
        auto* l_pTick = l_oTab.findChild<QCheckBox*>(QStringLiteral("autoPerf"));
        auto* l_pMinutes = l_oTab.findChild<QSpinBox*>(QStringLiteral("autoPerfMinutes"));
        auto* l_pStart = l_oTab.findChild<QPushButton*>(QStringLiteral("autoStart"));
        auto* l_pPage = l_oTab.findChild<QPushButton*>(QStringLiteral("autoPerfPage"));
        l_fnCheck(l_pPerf && l_pTick && l_pMinutes && l_pStart && l_pPage, "the performance recording's parts are there");
        if (l_pPerf && l_pTick && l_pMinutes && l_pStart && l_pPage) {
            l_oTab.f_SetModeForTest(0);
            l_fnCheck(l_pPerf->isHidden(), "watching here: no recording");
            l_oTab.f_SetModeForTest(1);
            const QString l_oPlain = l_pStart->text();
            l_fnCheck(!l_pPerf->isHidden() && !l_pTick->isChecked() && l_pMinutes->isHidden() == false && !l_pMinutes->isVisible(), "hidden runs: the tick box, off");
            l_pTick->setChecked(true);
            l_pMinutes->setValue(7);
            l_fnCheck(l_pMinutes->isVisible() && l_pStart->text() != l_oPlain, "ticked: its length is asked, Start says what it does");
            nlohmann::json l_jP = {{toms::field::g_pszSpeed, 8.0}, {toms::field::g_pszMaxMinutes, 600}}, l_jNext;
            l_pPerf->f_Apply(l_jP);
            l_fnCheck(l_jP[toms::field::g_pszSpeed] == 1.0 && l_jP[toms::field::g_pszMaxMinutes] == 7, "a player's speed, 7 minutes");
            l_pPerf->f_Wait({{"n", 1}});
            l_pPerf->f_Wait({{"n", 2}});
            l_fnCheck(l_pPerf->f_Next(l_jNext) && l_jNext["n"] == 1 && l_pPerf->f_Waiting() == 1, "the runs in their order");
            l_pPerf->f_ForgetWaiting();
            l_fnCheck(!l_pPerf->f_Next(l_jNext), "Stop all: none left");
            l_pTick->setChecked(false);
            l_fnCheck(l_pStart->text() == l_oPlain, "not ticked: the runs as before");
            l_pTable->clearSelection();
            l_fnClick(1, 1, -1);
            const QString l_oWas = l_pSay->text();
            l_pPage->click();
            l_fnCheck(l_pSay->text() != l_oWas && !l_pSay->text().contains(QStringLiteral("perf_report")), "a run that was not recorded: it says so");
            // a recorded run: its page is made
            const std::string l_strDir = l_oTmp.filePath(QStringLiteral("20260101_000000_2_b")).toStdString();
            QFile l_oRec(QString::fromStdString(l_strDir) + QStringLiteral("/perf.jsonl"));
            if (l_oRec.open(QIODevice::WriteOnly)) l_oRec.write("{\"k\":\"run\"}\n{\"k\":\"s\",\"v\":[0,0.1,6,16,17,3,4,5,200,1000,800,500,1500,0]}\n{\"k\":\"end\",\"t\":0.1}\n");
            l_oRec.close();
            toms::sAutoJob l_oJob;
            l_oJob.m_strDir = l_strDir;
            l_oJob.m_bDone = true;
            QEventLoop l_oWait;
            bool l_bMade = false;
            QObject::connect(l_pPerf, &cPerfRuns::f_Done, &l_oWait, [&](bool l_bDone, const QString& l_oText) {
                l_bMade = l_bDone;
                if (!l_bDone) std::printf("%s\n", l_oText.toUtf8().constData());
                l_oWait.quit();
            });
            QTimer::singleShot(20000, &l_oWait, &QEventLoop::quit);
            l_pPerf->f_Follow({l_oJob});
            l_oWait.exec();
            l_fnCheck(l_bMade && QFile::exists(QString::fromStdString(l_strDir) + QStringLiteral("/perf_report.html")), "a recorded run that ended: its page");
        }
    }

    // ---- the report of the ticked runs
    for (int l_iRow = 0; l_iRow < l_pTable->rowCount(); l_iRow++) l_pTable->item(l_iRow, 0)->setCheckState(Qt::Unchecked);
    l_pReport->click();
    l_fnCheck(l_pReport->isEnabled() && !QFile::exists(l_pMaker->f_Page()), "nothing ticked: no report");
    l_pTable->item(1, 0)->setCheckState(Qt::Checked);
    l_pTable->item(2, 0)->setCheckState(Qt::Checked);
    QEventLoop l_oLoop;
    bool l_bOk = false;
    QObject::connect(l_pMaker, &cRunReport::f_Done, &l_oLoop, [&](bool l_bDone, const QString& l_oText) {
        l_bOk = l_bDone;
        if (!l_bDone) std::printf("%s\n", l_oText.toUtf8().constData());
        l_oLoop.quit();
    });
    QTimer::singleShot(40000, &l_oLoop, &QEventLoop::quit);
    l_pReport->click();
    l_fnCheck(!l_pReport->isEnabled(), "the report is being made");
    l_oLoop.exec();
    QFile l_oPage(l_pMaker->f_Page());
    const QByteArray l_oHtml = l_oPage.open(QIODevice::ReadOnly) ? l_oPage.readAll() : QByteArray();
    l_fnCheck(l_bOk && l_pReport->isEnabled() && l_oHtml.contains("20260101_000000_3_c") && l_oHtml.contains("20260101_000000_2_b") &&
                !l_oHtml.contains("20260101_000000_1_a") && !l_oHtml.contains("20260102_000000_1_d"), "the page has the two ticked runs and no other");
    // ---- the started runs' simple logs, followed while they are written
    {
        cRunLogs l_oLogs;
        l_oLogs.f_LoadNames(l_oDataDir);
        std::vector<toms::sAutoJob> l_vJobs(3);
        l_vJobs[0].m_strDir = l_oTmp.path().toStdString();   // (an earlier start: not listed)
        for (int l_iJ : {1, 2}) {
            const QString l_oFolder = QStringLiteral("live_%1").arg(l_iJ);
            QDir(l_oTmp.path()).mkpath(l_oFolder);
            l_vJobs[(size_t)l_iJ].m_strName = "average_70";
            l_vJobs[(size_t)l_iJ].m_strDir = l_oTmp.filePath(l_oFolder).toStdString();
        }
        l_oLogs.f_Clear(1);
        l_oLogs.f_Follow(l_vJobs);
        auto* l_pList = l_oLogs.findChild<QListWidget*>(QStringLiteral("autoRunList"));
        auto* l_pText = l_oLogs.findChild<QPlainTextEdit*>(QStringLiteral("autoRunLog"));
        l_fnCheck(l_oLogs.f_Count() == 2 && l_pList->count() == 2 && l_pList->currentRow() == 0, "two started runs, the first one's log shown");
        toms::cRunProgressWriter l_oW;
        l_oW.f_Open(l_vJobs[1].m_strDir);
        std::vector<toms::sAutoProgress> l_vP = {{toms::eAutoProgress::Floor, 1000, "F01", "", 1, 90, 100}, {toms::eAutoProgress::Clear, 5000, "F01", "bat+slime+bat"}};
        l_oW.f_Follow(l_vP);
        l_oLogs.f_Follow(l_vJobs);
        l_fnCheck(l_oLogs.f_Lines(0).size() == 2 && l_oLogs.f_Lines(1).isEmpty() && l_pText->toPlainText().contains(QStringLiteral("F01")) &&
                    l_oLogs.f_Lines(0)[1].contains(QStringLiteral(" x2")) && l_pList->item(0)->text().contains(QStringLiteral("F01")) && l_pList->item(0)->text().contains(QLatin1Char('3')),
                  "its floor and three monsters cleared, while it runs");
        l_vP.push_back({toms::eAutoProgress::Stop, 9000, "F02", "dead"});
        l_oW.f_Follow(l_vP);
        l_vJobs[1].m_bDone = l_vJobs[2].m_bDone = true;
        l_oLogs.f_Follow(l_vJobs);
        l_fnCheck(l_pList->item(0)->text().contains(QStringLiteral("dead")) && !l_pList->item(1)->text().contains(QStringLiteral("dead")) && l_pText->toPlainText().count(QLatin1Char('\n')) == 2, "how it ended, in the list and the log");
        l_oLogs.resize(800, 200);
        l_oLogs.show();
        QApplication::processEvents();
        for (int l_iN = 0; l_iN < 60; l_iN++) l_vP.push_back({toms::eAutoProgress::Clear, 10000 + l_iN, "F02", "bat"});
        l_oW.f_Follow(l_vP);
        l_oLogs.f_Follow(l_vJobs);
        QApplication::processEvents();
        l_fnCheck(l_pText->verticalScrollBar()->maximum() > 0 && l_pText->verticalScrollBar()->value() == l_pText->verticalScrollBar()->maximum(), "the log stays at its newest line");
        l_pList->setCurrentRow(1);
        l_fnCheck(l_pText->toPlainText().isEmpty(), "the other run: its own log");
    }

    if (l_iFailed) std::printf("auto_tab_test: %d failed\n", l_iFailed);
    else std::printf("auto_tab_test: all passed\n");
    return l_iFailed ? 1 : 0;
}

}  // namespace bed
