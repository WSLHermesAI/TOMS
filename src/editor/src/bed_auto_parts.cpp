// bed_auto_parts.cpp -- the Auto-play tab's player choice a run, and its report of the ticked runs (bed_auto_parts.h)
#include "bed_auto_parts.h"

#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QEvent>
#include <QFileInfo>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QProcessEnvironment>
#include <QSlider>

namespace bed {

// ================================================================ no values by the wheel

cNoWheel::cNoWheel(QWidget* l_pTab) : QObject(l_pTab), m_pTab(l_pTab) { qApp->installEventFilter(this); }

bool cNoWheel::eventFilter(QObject* l_pO, QEvent* l_pE) {
    if (l_pE->type() != QEvent::Wheel || !l_pO->isWidgetType()) return false;
    auto* l_pW = static_cast<QWidget*>(l_pO);
    if (qobject_cast<QLineEdit*>(l_pW) && l_pW->parentWidget()) l_pW = l_pW->parentWidget();   // (a number box's own text box)
    if (!qobject_cast<QComboBox*>(l_pW) && !qobject_cast<QAbstractSpinBox*>(l_pW) && !qobject_cast<QSlider*>(l_pW)) return false;
    if (!m_pTab->isAncestorOf(l_pW)) return false;
    l_pE->ignore();   // not taken: Qt gives it to the parent, so the page scrolls (a list opened by a click scrolls as ever)
    return true;
}

// ================================================================ one player a run

cRunPlayers::cRunPlayers(QWidget* l_pParent) : QWidget(l_pParent) {
    m_pGrid = new QGridLayout(this);
    m_pGrid->setContentsMargins(0, 0, 0, 0);
    m_pGrid->setColumnStretch(1, 1);
}

void cRunPlayers::f_SetNames(const QStringList& l_oNames) { m_oNames = l_oNames; }

void cRunPlayers::f_SetRuns(int l_iRuns) {
    while ((int)m_vRows.size() < l_iRuns - 1) {
        const int l_iRow = (int)m_vRows.size();
        sRow l_oR;
        l_oR.m_pLabel = new QLabel(tr("Run %1:").arg(l_iRow + 2));
        l_oR.m_pWho = new QComboBox();
        l_oR.m_pWho->setObjectName(QStringLiteral("autoRun%1").arg(l_iRow + 2));
        l_oR.m_pWho->addItem(tr("the same as run 1"));
        l_oR.m_pWho->addItems(m_oNames);
        connect(l_oR.m_pWho, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { Q_EMIT f_Changed(); });
        m_pGrid->addWidget(l_oR.m_pLabel, l_iRow, 0);
        m_pGrid->addWidget(l_oR.m_pWho, l_iRow, 1);
        m_vRows.push_back(l_oR);
    }
    for (int l_iRow = 0; l_iRow < (int)m_vRows.size(); l_iRow++) {
        m_vRows[(size_t)l_iRow].m_pLabel->setVisible(l_iRow < l_iRuns - 1);
        m_vRows[(size_t)l_iRow].m_pWho->setVisible(l_iRow < l_iRuns - 1);
    }
}

int cRunPlayers::f_Choice(int l_iRun) const {
    if (l_iRun < 1 || l_iRun > (int)m_vRows.size()) return g_iSameAsFirst;
    return m_vRows[(size_t)(l_iRun - 1)].m_pWho->currentIndex() - 1;   // (item 0: the same as run 1)
}

// ================================================================ the report of the ticked runs

cRunReport::cRunReport(const QString& l_oScript, const QString& l_oRoot, QObject* l_pParent)
    : QObject(l_pParent), m_oScript(l_oScript), m_oRoot(l_oRoot) {
    QProcessEnvironment l_oEnv = QProcessEnvironment::systemEnvironment();
    l_oEnv.insert(QStringLiteral("PYTHONUTF8"), QStringLiteral("1"));   // (its words are printed and read as UTF-8)
    m_oProcess.setProcessEnvironment(l_oEnv);
    m_oProcess.setProcessChannelMode(QProcess::MergedChannels);
    // (queued: the next program is started after QProcess is done with this one)
    connect(&m_oProcess, &QProcess::errorOccurred, this, [this](QProcess::ProcessError l_eE) {
        if (l_eE != QProcess::FailedToStart) return;   // (any other: finished tells it)
        if (m_iProgram == 0) f_Try(1);
        else f_End(false, tr("Python was not found: %1 makes the report. Install Python 3.").arg(m_oScript));
    }, Qt::QueuedConnection);
    connect(&m_oProcess, &QProcess::finished, this, [this](int l_iExit, QProcess::ExitStatus l_eS) {
        if (l_eS == QProcess::NormalExit && l_iExit == 0) { f_End(true, m_oPage); return; }
        if (l_iExit == 9009 && m_iProgram == 0) { f_Try(1); return; }   // (Windows' "python" that only opens the Store)
        f_End(false, tr("The report was not made (%1): %2").arg(l_iExit).arg(QString::fromUtf8(m_oProcess.readAll()).trimmed().right(600)));
    }, Qt::QueuedConnection);
}

QString cRunReport::f_Page() const { return QDir(m_oRoot).filePath(QStringLiteral("report_ticked.html")); }

void cRunReport::f_Make(const QStringList& l_oFolders) {
    f_Run(QStringList{QStringLiteral("--root"), m_oRoot, QStringLiteral("--out"), f_Page(), QStringLiteral("--runs")} + l_oFolders, f_Page());
}

void cRunReport::f_Run(const QStringList& l_oArgs, const QString& l_oPage) {
    if (m_bBusy) return;
    m_bBusy = true;
    m_oPage = l_oPage;
    if (!QFileInfo::exists(m_oScript)) { f_End(false, tr("The report's program is not there: %1").arg(m_oScript)); return; }
    m_oArgs = QStringList{m_oScript} + l_oArgs;
    f_Try(0);
}

void cRunReport::f_Try(int l_iProgram) {
    m_iProgram = l_iProgram;
    if (l_iProgram == 0) m_oProcess.start(QStringLiteral("python"), m_oArgs);
    else m_oProcess.start(QStringLiteral("py"), QStringList{QStringLiteral("-3")} + m_oArgs);
}

void cRunReport::f_End(bool l_bOk, const QString& l_oText) {
    m_bBusy = false;
    Q_EMIT f_Done(l_bOk, l_oText);
}

}  // namespace bed
