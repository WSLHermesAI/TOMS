// bed_perf_runs.cpp -- see bed_perf_runs.h.
#include "bed_perf_runs.h"

#include "auto_launch.h"      // toms::sAutoJob
#include "bed_auto_parts.h"   // cRunReport
#include "field_keys.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QHBoxLayout>
#include <QLabel>
#include <QSpinBox>
#include <QVBoxLayout>

#include <filesystem>

namespace bed {

cPerfRuns::cPerfRuns(const QString& l_oScript, QWidget* l_pParent) : QWidget(l_pParent) {
    auto* l_pV = new QVBoxLayout(this);
    l_pV->setContentsMargins(0, 0, 0, 0);
    m_pOn = new QCheckBox(tr("Record performance (FPS, memory, files loaded, video)"));
    m_pOn->setObjectName(QStringLiteral("autoPerf"));
    m_pOn->setToolTip(tr("When a run ends, its page opens in your browser: FPS, RAM, video memory, draw calls and triangles over the whole run, "
                         "each file over 100 KB loaded or let go, and the run's video on the same timeline"));
    l_pV->addWidget(m_pOn);
    m_pMore = new QWidget();
    auto* l_pMoreV = new QVBoxLayout(m_pMore);
    l_pMoreV->setContentsMargins(26, 0, 0, 0);
    auto* l_pRow = new QHBoxLayout();
    m_pMinutes = new QSpinBox();
    m_pMinutes->setObjectName(QStringLiteral("autoPerfMinutes"));
    m_pMinutes->setRange(0, 600);
    m_pMinutes->setValue(10);
    m_pMinutes->setSuffix(tr(" min"));
    m_pMinutes->setSpecialValueText(tr("the whole run"));
    m_pMinutes->setToolTip(tr("Game time. 0: the whole run (about an hour for a climb at x1)"));
    m_pSpeed = new QComboBox();
    m_pSpeed->setObjectName(QStringLiteral("autoPerfSpeed"));
    for (int l_iS : {1, 2, 4, 8}) m_pSpeed->addItem(QStringLiteral("x%1").arg(l_iS), l_iS);
    m_pSpeed->setToolTip(tr("x1 is what a player gets. Faster runs work the processor harder in each frame: their numbers are only good for comparing with each other"));
    l_pRow->addWidget(new QLabel(tr("Length of each run:")));
    l_pRow->addWidget(m_pMinutes);
    l_pRow->addWidget(new QLabel(tr("Speed:")));
    l_pRow->addWidget(m_pSpeed);
    l_pRow->addStretch(1);
    l_pMoreV->addLayout(l_pRow);
    auto* l_pNote = new QLabel(tr("Recorded runs play in their own window, one after another, as fast as the card can draw. Leave the window open and do "
                                  "nothing heavy beside it, or it shows in the numbers."));
    l_pNote->setWordWrap(true);
    l_pMoreV->addWidget(l_pNote);
    m_pMore->hide();
    l_pV->addWidget(m_pMore);
    connect(m_pOn, &QCheckBox::toggled, this, [this](bool l_bOn) { m_pMore->setVisible(l_bOn); Q_EMIT f_Changed(); });
    connect(m_pSpeed, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { Q_EMIT f_Changed(); });
    connect(m_pMinutes, qOverload<int>(&QSpinBox::valueChanged), this, [this](int) { Q_EMIT f_Changed(); });
    m_pReport = new cRunReport(l_oScript, QString(), this);
    connect(m_pReport, &cRunReport::f_Done, this, [this](bool l_bOk, const QString& l_oText) {
        if (!m_oPages.isEmpty()) m_oPages.removeFirst();
        Q_EMIT f_Done(l_bOk, l_oText);
        f_MakeNext();
    });
}

bool cPerfRuns::f_On() const { return m_pOn->isChecked(); }

void cPerfRuns::f_Apply(nlohmann::json& l_jProfile) const {
    l_jProfile[toms::field::g_pszSpeed] = (float)m_pSpeed->currentData().toInt();
    if (m_pMinutes->value() > 0) l_jProfile[toms::field::g_pszMaxMinutes] = m_pMinutes->value();
}

bool cPerfRuns::f_Next(nlohmann::json& l_jProfile) {
    if (m_vWaiting.empty()) return false;
    l_jProfile = std::move(m_vWaiting.front());
    m_vWaiting.pop_front();
    return true;
}

bool cPerfRuns::f_HasRecord(const std::string& l_strDir) {
    std::error_code l_oEc;
    return std::filesystem::is_regular_file(std::filesystem::path(l_strDir) / "perf.jsonl", l_oEc);   // name-ok (cPerfRun's file)
}

void cPerfRuns::f_Follow(const std::vector<toms::sAutoJob>& l_vJobs) {
    for (const toms::sAutoJob& l_oJ : l_vJobs)
        if (l_oJ.m_bDone && m_setSeen.insert(l_oJ.m_strDir).second && f_HasRecord(l_oJ.m_strDir)) f_MakePage(l_oJ.m_strDir);
}

void cPerfRuns::f_MakePage(const std::string& l_strDir) {
    const QString l_oDir = QDir::cleanPath(QString::fromStdString(l_strDir));
    if (m_oPages.contains(l_oDir)) return;
    m_oPages << l_oDir;
    if (m_oPages.size() == 1) f_MakeNext();
}

void cPerfRuns::f_MakeNext() {
    if (m_oPages.isEmpty()) return;
    m_pReport->f_Run({m_oPages.first()}, QDir(m_oPages.first()).filePath(QStringLiteral("perf_report.html")));
}

}  // namespace bed
