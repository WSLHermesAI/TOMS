// bed_run_logs.cpp -- the started auto-play runs' simple logs, live (bed_run_logs.h)
#include "bed_run_logs.h"
#include "Language.h"
#include "bed_play_tools.h"   // f_Clock
#include "field_keys.h"

#include <QDir>
#include <QFile>
#include <QHBoxLayout>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QSplitter>
#include <QTextCursor>

#include <algorithm>
#include <json.hpp>

namespace bed {

cRunLogs::cRunLogs(QWidget* l_pParent) : QWidget(l_pParent) {
    auto* l_pH = new QHBoxLayout(this);
    l_pH->setContentsMargins(0, 0, 0, 0);
    auto* l_pSplit = new QSplitter(Qt::Horizontal);
    m_pList = new QListWidget();
    m_pList->setObjectName(QStringLiteral("autoRunList"));
    m_pText = new QPlainTextEdit();
    m_pText->setObjectName(QStringLiteral("autoRunLog"));
    m_pText->setReadOnly(true);
    l_pSplit->addWidget(m_pList);
    l_pSplit->addWidget(m_pText);
    l_pSplit->setSizes({420, 480});
    l_pH->addWidget(l_pSplit);
    connect(m_pList, &QListWidget::currentRowChanged, this, &cRunLogs::f_ShowRun);
}

void cRunLogs::f_LoadNames(const QString& l_oDataDir) {
    QFile l_oF(QDir(l_oDataDir).filePath(QStringLiteral("enemies.json")));
    const nlohmann::json l_jAll = l_oF.open(QIODevice::ReadOnly) ? nlohmann::json::parse(l_oF.readAll().toStdString(), nullptr, false) : nlohmann::json();
    if (!l_jAll.is_object()) return;
    for (const auto& [l_strId, l_jM] : l_jAll.items()) {
        if (!l_jM.is_object()) continue;
        const auto l_it = l_jM.find(toms::field::g_pszName);
        if (l_it == l_jM.end() || !l_it->is_object()) continue;
        m_mapNames[l_strId] = {QString::fromStdString(l_it->value("en", l_strId)), QString::fromStdString(l_it->value("zh_TW", l_strId))};
    }
}

void cRunLogs::f_Clear(size_t l_nFirstJob) {
    m_nFirstJob = l_nFirstJob;
    m_vRuns.clear();
    m_pList->clear();
    m_pText->clear();
}

QString cRunLogs::f_Foes(const std::string& l_strIds) const {
    std::vector<std::pair<QString, int>> l_vFoes;
    for (const QString& l_oId : QString::fromStdString(l_strIds).split(QLatin1Char('+'), Qt::SkipEmptyParts)) {
        const auto l_it = m_mapNames.find(l_oId.toStdString());
        const QString l_oName = l_it == m_mapNames.end() ? l_oId : Language::f_Current() == Language::eLang::Chinese ? l_it->second.m_oZh : l_it->second.m_oEn;
        const auto l_itSame = std::find_if(l_vFoes.begin(), l_vFoes.end(), [&](const std::pair<QString, int>& l_oF) { return l_oF.first == l_oName; });
        if (l_itSame == l_vFoes.end()) l_vFoes.push_back({l_oName, 1});
        else l_itSame->second++;
    }
    QStringList l_oParts;
    for (const auto& [l_oName, l_iN] : l_vFoes) l_oParts << (l_iN > 1 ? QStringLiteral("%1 x%2").arg(l_oName).arg(l_iN) : l_oName);
    return l_oParts.join(QStringLiteral(", "));
}

QString cRunLogs::f_LineOf(const toms::sAutoProgress& l_oP) const {
    const QString l_oHead = QStringLiteral("%1  %2  ").arg(f_Clock(l_oP.m_iGameMs), QString::fromStdString(l_oP.m_strFloor));
    switch (l_oP.m_eKind) {
        case toms::eAutoProgress::Floor: return l_oHead + tr("entered (Lv %1, HP %2/%3)").arg(l_oP.m_iLv).arg(l_oP.m_iHp).arg(l_oP.m_iMaxHp);
        case toms::eAutoProgress::Clear: return l_oHead + tr("cleared: %1").arg(f_Foes(l_oP.m_strText));
        case toms::eAutoProgress::Stop: return l_oHead + tr("ended: %1").arg(QString::fromStdString(l_oP.m_strText));
    }
    return l_oHead;
}

QString cRunLogs::f_RowText(int l_iRun, bool l_bEnded) const {
    const sRun& l_oR = m_vRuns[(size_t)l_iRun];
    const QString l_oState = !l_oR.m_oStop.isEmpty() ? tr("ended: %1").arg(l_oR.m_oStop) : l_bEnded ? tr("(stopped)") : l_oR.m_oFloor.isEmpty() ? tr("starting...") : tr("(running)");
    return tr("Run %1: %2  %3  cleared %4  %5").arg(l_iRun + 1).arg(l_oR.m_oName, l_oR.m_oFloor.isEmpty() ? QStringLiteral("-") : l_oR.m_oFloor).arg(l_oR.m_iCleared).arg(l_oState);
}

void cRunLogs::f_ShowRun(int l_iRun) {
    m_pText->setPlainText(l_iRun >= 0 && l_iRun < f_Count() ? f_Lines(l_iRun).join(QLatin1Char('\n')) : QString());
    m_pText->moveCursor(QTextCursor::End);
}

void cRunLogs::f_Follow(const std::vector<toms::sAutoJob>& l_vJobs) {
    for (size_t l_nJ = m_nFirstJob + m_vRuns.size(); l_nJ < l_vJobs.size(); l_nJ++) {
        m_vRuns.push_back({toms::cRunProgressReader(l_vJobs[l_nJ].m_strDir), QString::fromStdString(l_vJobs[l_nJ].m_strName), {}, {}, 0, {}});
        m_pList->addItem(QString());
    }
    for (int l_iRun = 0; l_iRun < f_Count(); l_iRun++) {
        sRun& l_oR = m_vRuns[(size_t)l_iRun];
        for (const toms::sAutoProgress& l_oP : l_oR.m_oReader.f_ReadNew()) {
            l_oR.m_oFloor = QString::fromStdString(l_oP.m_strFloor);
            if (l_oP.m_eKind == toms::eAutoProgress::Clear) l_oR.m_iCleared += 1 + (int)std::count(l_oP.m_strText.begin(), l_oP.m_strText.end(), '+');
            if (l_oP.m_eKind == toms::eAutoProgress::Stop) l_oR.m_oStop = QString::fromStdString(l_oP.m_strText);
            l_oR.m_oLines << f_LineOf(l_oP);
            if (l_iRun == m_pList->currentRow()) m_pText->appendPlainText(l_oR.m_oLines.back());
        }
        m_pList->item(l_iRun)->setText(f_RowText(l_iRun, l_vJobs[m_nFirstJob + (size_t)l_iRun].m_bDone));
    }
    if (m_pList->currentRow() < 0 && f_Count() > 0) m_pList->setCurrentRow(0);
}

}  // namespace bed
