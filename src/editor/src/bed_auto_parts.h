// bed_auto_parts.h -- parts of the battle editor's Auto-play tab, each its own object (docs/gameplay/34 §6.6):
//   cRunPlayers   one player choice a run: run 2, run 3, ... (run 1 is the tab's own list, with its settings form)
//   cRunReport    the analysis page of some runs: tools/balance/make_autoplay_report.py --runs, beside the editor; or
//                 another page program's (a run's performance, bed_perf_runs.h)
//   cNoWheel      the mouse wheel over a tab's lists, number boxes and sliders scrolls the tab, never changes their value
#pragma once

#include <QObject>
#include <QProcess>
#include <QStringList>
#include <QWidget>

#include <vector>

class QComboBox;
class QGridLayout;
class QLabel;

namespace bed {

class cNoWheel : public QObject {   // (the owner, 2026-12-16: "too easy to change value unexpected")
    Q_OBJECT
public:
    explicit cNoWheel(QWidget* l_pTab);   // the widgets in this tab, those made later too; goes with the tab
protected:
    bool eventFilter(QObject* l_pO, QEvent* l_pE) override;
private:
    QWidget* m_pTab = nullptr;
};

class cRunPlayers : public QWidget {
    Q_OBJECT
public:
    static constexpr int g_iSameAsFirst = -1;
    explicit cRunPlayers(QWidget* l_pParent = nullptr);
    void f_SetNames(const QStringList& l_oNames);   // the tab's list of players; before the first f_SetRuns
    void f_SetRuns(int l_iRuns);                    // rows for run 2 to l_iRuns; a hidden row keeps its choice
    int f_Choice(int l_iRun) const;                 // l_iRun from 0: the list's index, or g_iSameAsFirst
signals:
    void f_Changed();
private:
    struct sRow { QLabel* m_pLabel = nullptr; QComboBox* m_pWho = nullptr; };
    QGridLayout* m_pGrid = nullptr;
    QStringList m_oNames;
    std::vector<sRow> m_vRows;   // run 2 first
};

class cRunReport : public QObject {
    Q_OBJECT
public:
    cRunReport(const QString& l_oScript, const QString& l_oRoot, QObject* l_pParent = nullptr);
    QString f_Page() const;                        // <root>/report_ticked.html
    void f_Make(const QStringList& l_oFolders);    // the runs' folder names; f_Done when it ends
    void f_Run(const QStringList& l_oArgs, const QString& l_oPage);   // its program with these words, which makes that page
signals:
    void f_Done(bool l_bOk, const QString& l_oPageOrWhy);
private:
    void f_Try(int l_iProgram);   // the Python programs in turn: python, then py -3
    void f_End(bool l_bOk, const QString& l_oText);
    QString m_oScript, m_oRoot, m_oPage;   // m_oPage: the one being made
    QStringList m_oArgs;
    QProcess m_oProcess;
    int m_iProgram = 0;
    bool m_bBusy = false;
};

}  // namespace bed
