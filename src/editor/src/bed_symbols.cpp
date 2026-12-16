// bed_symbols.cpp -- see bed_symbols.h: the symbols' data and the edits. Its widgets are made in
// bed_symbols/symbol_build.cpp, its picture is bed_symbols/symbol_canvas.h.
#include "bed_symbols.h"
#include "bed_symbols/symbol_canvas.h"
#include "bed_text.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTimer>

#include <algorithm>
#include <cmath>

namespace bed {

namespace {

constexpr int g_iTickMs = 16;

double f_Round3(double l_dV) { return std::round(l_dV * 1000.0) / 1000.0; }

ojson f_PointsJson(const std::vector<sSymPoint>& l_vP) {
    ojson l_jA = ojson::array();
    for (const sSymPoint& l_oP : l_vP) l_jA.push_back(ojson::array({f_Round3(l_oP.m_dX), f_Round3(l_oP.m_dY)}));
    return l_jA;
}
ojson f_TimesJson(const std::vector<double>& l_vT) {
    ojson l_jA = ojson::array();
    for (double l_dT : l_vT) l_jA.push_back((int)std::lround(l_dT));
    return l_jA;
}
std::vector<sSymPoint> f_PointsFrom(const ojson& l_jA) {
    std::vector<sSymPoint> l_vP;
    if (l_jA.is_array())
        for (const auto& l_jP : l_jA)
            if (l_jP.is_array() && l_jP.size() == 2 && l_jP[0].is_number() && l_jP[1].is_number())
                l_vP.push_back({l_jP[0].get<double>(), l_jP[1].get<double>()});
    return l_vP;
}
std::vector<double> f_TimesFrom(const ojson& l_jA, size_t l_nCount) {
    std::vector<double> l_vT;
    if (l_jA.is_array()) for (const auto& l_jT : l_jA) if (l_jT.is_number()) l_vT.push_back(l_jT.get<double>());
    if (l_vT.size() != l_nCount) l_vT = f_TimesByIndex(l_nCount, g_dStepMs * (double)(l_nCount ? l_nCount - 1 : 0));
    return l_vT;
}

}  // namespace

cSymbolEditor::cSymbolEditor(const QString& l_oDataDir, QWidget* l_pParent) : QWidget(l_pParent) {
    m_oPath = QDir(l_oDataDir).filePath(QStringLiteral("circle_symbols.json"));
    m_pTimer = new QTimer(this);
    m_pTimer->setInterval(g_iTickMs);
    connect(m_pTimer, &QTimer::timeout, this, [this] {
        double l_dEnd = 0.0;
        for (double l_dT : m_vCircleMs) l_dEnd = std::max(l_dEnd, l_dT);
        for (double l_dT : m_vCurveMs) l_dEnd = std::max(l_dEnd, l_dT);
        m_dPlayMs += g_iTickMs;
        if (m_dPlayMs > l_dEnd + 600.0) {
            if (m_pLoop->isChecked()) m_dPlayMs = 0.0;
            else { m_dPlayMs = -1.0; m_pTimer->stop(); m_pPlay->setChecked(false); }
        }
        m_pCanvas->update();
    });
    f_BuildUi();
    f_Load();
}

std::vector<sSymPoint>& cSymbolEditor::f_Points() { return m_eMode == eMode::Curve ? m_vCurve : m_vCircles; }
std::vector<double>& cSymbolEditor::f_Times() { return m_eMode == eMode::Curve ? m_vCurveMs : m_vCircleMs; }
int cSymbolEditor::f_Lod() const { return m_pLod ? m_pLod->value() : 3; }
int cSymbolEditor::f_SymbolCount() const { return m_jFile.contains("symbols") ? (int)m_jFile["symbols"].size() : 0; }

double cSymbolEditor::f_NextTime() const {
    const std::vector<double>& l_vT = m_eMode == eMode::Curve ? m_vCurveMs : m_vCircleMs;
    return l_vT.empty() ? 0.0 : l_vT.back() + g_dStepMs;
}

void cSymbolEditor::f_SetSelected(int l_iIndex) {
    m_iSelected = l_iIndex;
    if (m_pTable && l_iIndex >= 0 && l_iIndex < m_pTable->rowCount()) m_pTable->selectRow(l_iIndex);
    m_pCanvas->update();
}

void cSymbolEditor::f_Say(const QString& l_oText) {
    if (m_fnSay) m_fnSay(l_oText);
}

void cSymbolEditor::f_CirclesFromCurve() {
    if (m_vCurve.size() < 2) { f_Say(tr("Draw a curve first (edit: curve, at least two points).")); return; }
    std::vector<sSymPoint> l_vP;
    std::vector<double> l_vT;
    f_CurveSample(f_CurveLod(m_vCurve, f_Lod()), f_CurveLodTimes(m_vCurveMs, f_Lod()), m_pSampleN->value(), l_vP, l_vT);
    m_vCircles = l_vP;
    m_vCircleMs = l_vT;
    f_Commit();
    f_FillTable();
    m_pCanvas->update();
    f_Say(tr("%1 circles along the curve, with its times").arg(m_vCircles.size()));
}

void cSymbolEditor::f_TableEdited(int l_iRow, int l_iCol) {
    if (m_bFilling) return;
    std::vector<sSymPoint>& l_vP = f_Points();
    std::vector<double>& l_vT = f_Times();
    if (l_iRow < 0 || l_iRow >= (int)l_vP.size()) return;
    bool l_bOk = false;
    const double l_dV = m_pTable->item(l_iRow, l_iCol)->text().toDouble(&l_bOk);
    if (!l_bOk) { f_FillTable(); return; }
    if (l_iCol == 0) l_vP[(size_t)l_iRow].m_dX = std::clamp(l_dV, 0.0, 1.0);
    else if (l_iCol == 1) l_vP[(size_t)l_iRow].m_dY = std::clamp(l_dV, 0.0, 1.0);
    else l_vT[(size_t)l_iRow] = std::max(0.0, l_dV);
    f_Edited();
}

void cSymbolEditor::f_NewSymbol() {
    f_Commit();
    int l_iN = 1;
    while (m_jFile["symbols"].contains("symbol" + std::to_string(l_iN))) l_iN++;
    const std::string l_strId = "symbol" + std::to_string(l_iN);
    m_jFile["symbols"][l_strId] = ojson::object({{"rotate", false}, {"reverse", true}, {"mirror", false}, {"points", ojson::array()}});
    f_FillList();
    f_SelectSymbol(f_Qs(l_strId));
}

void cSymbolEditor::f_DuplicateSymbol() {
    if (m_oCurrent.isEmpty()) return;
    f_Commit();
    std::string l_strId = f_Ss(m_oCurrent) + "_copy";
    while (m_jFile["symbols"].contains(l_strId)) l_strId += "_";
    m_jFile["symbols"][l_strId] = m_jFile["symbols"][f_Ss(m_oCurrent)];
    f_FillList();
    f_SelectSymbol(f_Qs(l_strId));
}

void cSymbolEditor::f_DeleteSymbol() {
    if (m_oCurrent.isEmpty()) return;
    m_jFile["symbols"].erase(f_Ss(m_oCurrent));
    m_oCurrent.clear();
    f_FillList();
    if (m_pList->count()) f_SelectSymbol(m_pList->item(0)->text());
}

void cSymbolEditor::f_RenameSymbol() {
    const std::string l_strNew = f_Ss(m_pId->text().trimmed()), l_strOld = f_Ss(m_oCurrent);
    if (l_strNew.empty() || l_strNew == l_strOld || m_oCurrent.isEmpty()) return;
    if (m_jFile["symbols"].contains(l_strNew)) { f_Say(tr("There is already a symbol \"%1\".").arg(f_Qs(l_strNew))); m_pId->setText(m_oCurrent); return; }
    f_Commit();
    f_ReadRows();
    ojson l_jNew = ojson::object();   // the same place in the list, a new name
    for (auto l_oIt = m_jFile["symbols"].begin(); l_oIt != m_jFile["symbols"].end(); ++l_oIt) l_jNew[l_oIt.key() == l_strOld ? l_strNew : l_oIt.key()] = l_oIt.value();
    m_jFile["symbols"] = l_jNew;
    for (auto& l_jRows : m_jFile["weapons"])   // the level rows follow the name
        for (auto& l_jRow : l_jRows)
            if (l_jRow.contains("symbols") && l_jRow["symbols"].contains(l_strOld)) {
                ojson l_jW = ojson::object();
                for (auto l_oIt = l_jRow["symbols"].begin(); l_oIt != l_jRow["symbols"].end(); ++l_oIt) l_jW[l_oIt.key() == l_strOld ? l_strNew : l_oIt.key()] = l_oIt.value();
                l_jRow["symbols"] = l_jW;
            }
    m_oCurrent = f_Qs(l_strNew);
    f_FillList();
    f_FillRows();
}

void cSymbolEditor::f_Try() {
    if (m_vCircles.empty()) { f_Say(tr("This symbol has no circles yet.")); return; }
    std::vector<int> l_vMs;
    for (double l_dT : m_vCircleMs) l_vMs.push_back((int)std::lround(l_dT));
    if (m_fnTry) m_fnTry(m_vCircles, l_vMs);
}

bool cSymbolEditor::f_SelectForTest(const QString& l_oId) {
    if (!m_jFile["symbols"].contains(f_Ss(l_oId))) return false;
    f_SelectSymbol(l_oId);
    return true;
}

bool cSymbolEditor::f_Load() {
    QFile l_oF(m_oPath);
    m_jFile = ojson::object();
    if (l_oF.open(QIODevice::ReadOnly)) {
        try { m_jFile = ojson::parse(l_oF.readAll().toStdString()); } catch (...) { m_jFile = ojson::object(); }
    }
    if (!m_jFile.is_object()) m_jFile = ojson::object();
    if (!m_jFile.contains("symbols") || !m_jFile["symbols"].is_object()) m_jFile["symbols"] = ojson::object();
    if (!m_jFile.contains("weapons") || !m_jFile["weapons"].is_object()) m_jFile["weapons"] = ojson::object();
    if (!m_jFile["weapons"].contains("staff")) m_jFile["weapons"]["staff"] = ojson::array();
    f_FillList();
    f_FillRows();
    if (m_pList->count()) f_SelectSymbol(m_pList->item(0)->text());
    return f_SymbolCount() > 0;
}

void cSymbolEditor::f_FillList() {
    m_bFilling = true;
    m_pList->clear();
    for (auto l_oIt = m_jFile["symbols"].begin(); l_oIt != m_jFile["symbols"].end(); ++l_oIt)
        if (!l_oIt.key().empty() && l_oIt.key()[0] != '_') m_pList->addItem(f_Qs(l_oIt.key()));
    const auto l_oFound = m_pList->findItems(m_oCurrent, Qt::MatchExactly);
    if (!l_oFound.isEmpty()) m_pList->setCurrentItem(l_oFound.front());
    m_bFilling = false;
}

void cSymbolEditor::f_SelectSymbol(const QString& l_oId) {
    if (!m_oCurrent.isEmpty() && m_oCurrent != l_oId) f_Commit();
    m_oCurrent = l_oId;
    const ojson l_jS = m_jFile["symbols"].value(f_Ss(l_oId), ojson::object());
    m_vCircles = f_PointsFrom(l_jS.value("points", ojson::array()));
    m_vCircleMs = f_TimesFrom(l_jS.value("times", ojson::array()), m_vCircles.size());
    const ojson l_jC = l_jS.value("curve", ojson::object());
    m_vCurve = f_PointsFrom(l_jC.value("points", ojson::array()));
    m_vCurveMs = f_TimesFrom(l_jC.value("times", ojson::array()), m_vCurve.size());
    m_bFilling = true;
    m_pLod->setValue(l_jC.value("lod", 3));
    m_pRotate->setChecked(l_jS.value("rotate", false));
    m_pReverse->setChecked(l_jS.value("reverse", false));
    m_pMirror->setChecked(l_jS.value("mirror", false));
    m_pId->setText(l_oId);
    const auto l_oFound = m_pList->findItems(l_oId, Qt::MatchExactly);
    if (!l_oFound.isEmpty()) m_pList->setCurrentItem(l_oFound.front());
    m_bFilling = false;
    m_iSelected = -1;
    f_FillTable();
    m_pCanvas->update();
}

void cSymbolEditor::f_Commit() {
    if (m_oCurrent.isEmpty() || m_bFilling) return;
    ojson& l_jS = m_jFile["symbols"][f_Ss(m_oCurrent)];
    if (!l_jS.is_object()) l_jS = ojson::object();
    l_jS["rotate"] = m_pRotate->isChecked();
    l_jS["reverse"] = m_pReverse->isChecked();
    l_jS["mirror"] = m_pMirror->isChecked();
    l_jS["points"] = f_PointsJson(m_vCircles);
    l_jS["times"] = f_TimesJson(m_vCircleMs);
    if (m_vCurve.empty()) l_jS.erase("curve");
    else l_jS["curve"] = ojson::object({{"lod", f_Lod()}, {"points", f_PointsJson(m_vCurve)}, {"times", f_TimesJson(m_vCurveMs)}});
    // the game lights the circles in their tap order: a time before the one ahead of it is a mistake worth seeing
    bool l_bInOrder = true;
    for (size_t l_nI = 1; l_nI < m_vCircleMs.size(); l_nI++) l_bInOrder = l_bInOrder && m_vCircleMs[l_nI] >= m_vCircleMs[l_nI - 1];
    double l_dLast = m_vCircleMs.empty() ? 0.0 : m_vCircleMs.back();
    m_pInfo->setText(tr("%1 circles, the last lit at %2 ms; the curve: %3 points, LOD %4.%5")
                         .arg(m_vCircles.size()).arg(std::lround(l_dLast)).arg(m_vCurve.size()).arg(f_Lod())
                         .arg(l_bInOrder ? QString() : tr("  ⚠ the circles' times are not in their order: a later one lights before an earlier one.")));
}

void cSymbolEditor::f_Edited() {
    f_Commit();
    f_FillTable();
    m_pCanvas->update();
}

void cSymbolEditor::f_FillTable() {
    m_bFilling = true;
    const std::vector<sSymPoint>& l_vP = f_Points();
    const std::vector<double>& l_vT = f_Times();
    m_pTable->setRowCount((int)l_vP.size());
    for (size_t l_nI = 0; l_nI < l_vP.size(); l_nI++) {
        m_pTable->setVerticalHeaderItem((int)l_nI, new QTableWidgetItem(QString::number(l_nI + 1)));
        m_pTable->setItem((int)l_nI, 0, new QTableWidgetItem(QString::number(f_Round3(l_vP[l_nI].m_dX))));
        m_pTable->setItem((int)l_nI, 1, new QTableWidgetItem(QString::number(f_Round3(l_vP[l_nI].m_dY))));
        m_pTable->setItem((int)l_nI, 2, new QTableWidgetItem(QString::number(l_nI < l_vT.size() ? std::lround(l_vT[l_nI]) : 0)));
    }
    if (m_iSelected >= 0 && m_iSelected < m_pTable->rowCount()) m_pTable->selectRow(m_iSelected);
    m_bFilling = false;
}

void cSymbolEditor::f_FillRows() {
    const ojson l_jRows = m_jFile["weapons"].value("staff", ojson::array());
    m_pRows->setRowCount(0);
    for (const auto& l_jR : l_jRows) {
        if (!l_jR.is_object() || !l_jR.contains("lv")) continue;
        const int l_iR = m_pRows->rowCount();
        m_pRows->insertRow(l_iR);
        m_pRows->setItem(l_iR, 0, new QTableWidgetItem(QString::number(l_jR.value("lv", 1))));
        m_pRows->setItem(l_iR, 1, new QTableWidgetItem(l_jR.contains("chance") ? QString::number(l_jR["chance"].get<double>()) : QString()));
        QString l_oSyms;
        const ojson l_jSyms = l_jR.value("symbols", ojson::object());
        for (auto l_oIt = l_jSyms.begin(); l_oIt != l_jSyms.end(); ++l_oIt)
            l_oSyms += (l_oSyms.isEmpty() ? QString() : QStringLiteral(", ")) + f_Qs(l_oIt.key()) + QStringLiteral(":") + QString::number(l_oIt.value().get<double>());
        m_pRows->setItem(l_iR, 2, new QTableWidgetItem(l_oSyms));
    }
}

void cSymbolEditor::f_ReadRows() {
    ojson l_jRows = ojson::array();
    for (const auto& l_jOld : m_jFile["weapons"].value("staff", ojson::array()))   // the comment rows stay first
        if (l_jOld.is_object() && !l_jOld.contains("lv")) l_jRows.push_back(l_jOld);
    for (int l_iR = 0; l_iR < m_pRows->rowCount(); l_iR++) {
        auto l_fnText = [&](int l_iC) { return m_pRows->item(l_iR, l_iC) ? m_pRows->item(l_iR, l_iC)->text().trimmed() : QString(); };
        bool l_bOk = false;
        const int l_iLv = l_fnText(0).toInt(&l_bOk);
        if (!l_bOk) continue;
        ojson l_jR = ojson::object({{"lv", std::max(1, l_iLv)}});
        const double l_dChance = l_fnText(1).toDouble(&l_bOk);
        if (l_bOk) l_jR["chance"] = l_dChance;
        ojson l_jW = ojson::object();
        for (const QString& l_oPart : l_fnText(2).split(QLatin1Char(','), Qt::SkipEmptyParts)) {
            const QStringList l_oKv = l_oPart.split(QLatin1Char(':'));
            const double l_dW = l_oKv.size() > 1 ? l_oKv[1].trimmed().toDouble() : 1.0;
            if (!l_oKv[0].trimmed().isEmpty()) l_jW[f_Ss(l_oKv[0].trimmed())] = l_dW;
        }
        if (!l_jW.empty()) l_jR["symbols"] = l_jW;
        l_jRows.push_back(l_jR);
    }
    m_jFile["weapons"]["staff"] = l_jRows;
}

bool cSymbolEditor::f_Save() {
    f_Commit();
    f_ReadRows();
    QFile l_oF(m_oPath);
    if (!l_oF.open(QIODevice::WriteOnly | QIODevice::Truncate)) { f_Say(tr("Could not write %1").arg(m_oPath)); return false; }
    l_oF.write(QByteArray::fromStdString(f_WriteSymbolsFile(m_jFile)));
    l_oF.close();
    if (m_fnSaved) m_fnSaved(m_jFile);
    f_Say(tr("Saved data/circle_symbols.json (the running game uses it now)"));
    return true;
}

}  // namespace bed
