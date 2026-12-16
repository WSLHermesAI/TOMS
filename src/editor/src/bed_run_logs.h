// bed_run_logs.h -- what each hidden or windowed auto-play run is doing (docs/gameplay/34 §6.6): a list with a line a run (its
// player, floor, monsters cleared, going or how it stopped) and the chosen run's simple log: floor changes and monsters cleared.
// Its own object: the Auto-play tab hands it the started runs (f_Follow) at each tick; it reads their progress.txt.
#pragma once

#include "auto_launch.h"    // toms::sAutoJob
#include "run_progress.h"   // toms::cRunProgressReader

#include <QStringList>
#include <QWidget>

#include <map>
#include <string>
#include <vector>

class QListWidget;
class QPlainTextEdit;

namespace bed {

class cRunLogs : public QWidget {
    Q_OBJECT
public:
    explicit cRunLogs(QWidget* l_pParent = nullptr);
    void f_LoadNames(const QString& l_oDataDir);   // the monsters' names (enemies.json), for the lines
    void f_Clear(size_t l_nFirstJob);              // a new start: the runs before this one leave the list
    void f_Follow(const std::vector<toms::sAutoJob>& l_vJobs);
    int f_Count() const { return (int)m_vRuns.size(); }
    QStringList f_Lines(int l_iRun) const { return m_vRuns[(size_t)l_iRun].m_oLines; }
private:
    struct sRun {
        toms::cRunProgressReader m_oReader;
        QString m_oName, m_oFloor, m_oStop;   // the stop: "" while it goes
        int m_iCleared = 0;                   // monsters, not fights
        QStringList m_oLines;
    };
    QString f_LineOf(const toms::sAutoProgress& l_oP) const;
    QString f_Foes(const std::string& l_strIds) const;   // "bat+slime+bat" -> "Shadow Bat x2, Slime"
    QString f_RowText(int l_iRun, bool l_bEnded) const;
    void f_ShowRun(int l_iRun);
    QListWidget* m_pList = nullptr;
    QPlainTextEdit* m_pText = nullptr;
    std::vector<sRun> m_vRuns;
    size_t m_nFirstJob = 0;
    struct sName { QString m_oEn, m_oZh; };
    std::map<std::string, sName> m_mapNames;
};

}  // namespace bed
