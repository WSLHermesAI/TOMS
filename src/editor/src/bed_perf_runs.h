// bed_perf_runs.h -- the Auto-play tab's performance recording (docs/engine/35_PERF_RECORDING.md): its tick box with the speed
// and the length of a recorded run, the runs waiting for their turn (one at a time: two together would slow each other), and
// each one's page, made and named when it ends.
#pragma once

#include <QStringList>
#include <QWidget>

#include <json.hpp>
#include <deque>
#include <set>
#include <string>
#include <vector>

class QCheckBox;
class QComboBox;
class QLabel;
class QSpinBox;

namespace toms {
struct sAutoJob;
}

namespace bed {

class cRunReport;   // bed_auto_parts.h

class cPerfRuns : public QWidget {
    Q_OBJECT
public:
    // l_oScript: tools/balance/make_perf_report.py
    explicit cPerfRuns(const QString& l_oScript, QWidget* l_pParent = nullptr);
    bool f_On() const;                                  // the tick box
    void f_Apply(nlohmann::json& l_jProfile) const;     // its speed and its length into a run's settings
    // the runs waiting
    void f_Wait(const nlohmann::json& l_jProfile) { m_vWaiting.push_back(l_jProfile); }
    bool f_Next(nlohmann::json& l_jProfile);            // false: none
    int f_Waiting() const { return (int)m_vWaiting.size(); }
    void f_ForgetWaiting() { m_vWaiting.clear(); }
    // the pages
    static bool f_HasRecord(const std::string& l_strDir);           // a run's folder: was it recorded
    void f_Follow(const std::vector<toms::sAutoJob>& l_vJobs);      // those that ended: a page for each recorded one
    void f_MakePage(const std::string& l_strDir);                   // (one after another)
signals:
    void f_Changed();                                   // the tick box, the speed or the length
    void f_Done(bool l_bOk, const QString& l_oPageOrWhy);
private:
    void f_MakeNext();
    QCheckBox* m_pOn = nullptr;
    QWidget* m_pMore = nullptr;
    QComboBox* m_pSpeed = nullptr;
    QSpinBox* m_pMinutes = nullptr;
    cRunReport* m_pReport = nullptr;
    std::deque<nlohmann::json> m_vWaiting;
    std::set<std::string> m_setSeen;    // ended runs already looked at
    QStringList m_oPages;               // folders whose page is to be made; the first: being made
};

}  // namespace bed
