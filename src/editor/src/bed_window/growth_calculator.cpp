// growth_calculator.cpp -- see growth_calculator.h.
#include "growth_calculator.h"
#include "bed_text.h"

#include <QDir>
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

namespace bed {

cGrowthCalculator::cGrowthCalculator(const QString& l_oDataDir, const sHooks& l_oHooks, QWidget* l_pParent)
    : QGroupBox(tr("Growth calculator (13 §4.3): T points by level L, on a curve"), l_pParent), m_oDataDir(l_oDataDir), m_oHooks(l_oHooks) {
    auto l_fnSpin = [](int l_iLo, int l_iHi, int l_iVal) { auto* l_pS = new QSpinBox(); l_pS->setRange(l_iLo, l_iHi); l_pS->setValue(l_iVal); return l_pS; };
    auto* l_pV = new QVBoxLayout(this);
    auto* l_pRow = new QHBoxLayout();
    m_pTotal = l_fnSpin(0, 9999, 100);
    m_pLevel = l_fnSpin(2, 99, 20);
    m_pShape = new QDoubleSpinBox();
    m_pShape->setRange(0.2, 4.0);
    m_pShape->setSingleStep(0.1);
    m_pShape->setValue(1.3);
    m_pShape->setToolTip(tr("k: 1 = the same each level, above 1 = more later, below 1 = more early."));
    l_pRow->addWidget(new QLabel(tr("T")));
    l_pRow->addWidget(m_pTotal);
    l_pRow->addWidget(new QLabel(tr("by level L")));
    l_pRow->addWidget(m_pLevel);
    l_pRow->addWidget(new QLabel(tr("k")));
    l_pRow->addWidget(m_pShape);
    l_pV->addLayout(l_pRow);
    m_pTable = new QTableWidget(0, 3);
    m_pTable->setHorizontalHeaderLabels({tr("level"), tr("points"), tr("total")});
    m_pTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_pTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    l_pV->addWidget(m_pTable, 1);
    m_pSum = new QLabel();
    l_pV->addWidget(m_pSum);
    auto* l_pRow2 = new QHBoxLayout();
    auto* l_pApply = new QPushButton(tr("Apply to the test player"));
    l_pApply->setToolTip(tr("The test player at level L with T points to place."));
    auto* l_pSaveT = new QPushButton(tr("Save as the game's table"));
    l_pSaveT->setToolTip(tr("data/stats.json levelUp \"points\": neighbouring levels with the same points merged."));
    l_pRow2->addWidget(l_pApply);
    l_pRow2->addWidget(l_pSaveT);
    l_pV->addLayout(l_pRow2);

    auto l_fnRecalc = [this] { f_Calculate(m_pTotal->value(), m_pLevel->value(), m_pShape->value()); };
    connect(m_pTotal, qOverload<int>(&QSpinBox::valueChanged), this, l_fnRecalc);
    connect(m_pLevel, qOverload<int>(&QSpinBox::valueChanged), this, l_fnRecalc);
    connect(m_pShape, qOverload<double>(&QDoubleSpinBox::valueChanged), this, l_fnRecalc);
    connect(l_pApply, &QPushButton::clicked, this, [this] { m_fnApply(m_pLevel->value(), m_pTotal->value()); });
    connect(l_pSaveT, &QPushButton::clicked, this, [this] { f_Save(); });
    l_fnRecalc();
}

std::vector<int> cGrowthCalculator::f_Calculate(int l_iTotal, int l_iLevel, double l_dK) {
    const std::vector<int> l_vPer = f_LevelPoints(l_iTotal, l_iLevel, l_dK);
    m_pTable->setRowCount((int)l_vPer.size());
    int l_iRun = 0;
    for (size_t l_nI = 0; l_nI < l_vPer.size(); l_nI++) {
        l_iRun += l_vPer[l_nI];
        m_pTable->setItem((int)l_nI, 0, new QTableWidgetItem(QString::number(l_nI + 2)));
        auto* l_pBar = new QTableWidgetItem(QString::number(l_vPer[l_nI]) + QStringLiteral("  ") + QString(l_vPer[l_nI], QChar(0x2588)));
        m_pTable->setItem((int)l_nI, 1, l_pBar);
        m_pTable->setItem((int)l_nI, 2, new QTableWidgetItem(QString::number(l_iRun)));
    }
    m_pSum->setText(tr("Lv 2–%1: %2 points in all").arg(l_iLevel).arg(l_iRun));
    return l_vPer;
}

bool cGrowthCalculator::f_Save() {
    const QString l_oPath = QDir(m_oDataDir).filePath(QStringLiteral("stats.json"));
    const QString l_oText = f_ReadText(l_oPath);
    ojson l_jStats;
    if (!f_Parse(l_oText, l_jStats)) { m_oHooks.m_fnWarn(tr("Save"), tr("data/stats.json could not be read.")); return false; }
    const ojson l_jOld = l_jStats.contains("levelUp") ? l_jStats["levelUp"].value("points", ojson::array()) : ojson::array();
    const std::vector<int> l_vPer = f_Calculate(m_pTotal->value(), m_pLevel->value(), m_pShape->value());
    const ojson l_jRows = f_PointsRows(l_vPer, m_pLevel->value(), l_jOld);
    std::string l_strT = f_Ss(l_oText);
    if (!f_ReplaceLevelPoints(l_strT, l_jRows)) { m_oHooks.m_fnWarn(tr("Save"), tr("data/stats.json has no levelUp \"points\" table.")); return false; }
    if (!m_oHooks.m_fnAsk(tr("Save the growth table"), tr("Replace data/stats.json's levelUp points with these %1 rows?\n\n%2")
                                                .arg(l_jRows.size()).arg(f_Qs(l_jRows.dump()))))
        return false;
    if (!f_WriteText(l_oPath, f_Qs(l_strT))) { m_oHooks.m_fnWarn(tr("Save"), tr("Could not write %1").arg(l_oPath)); return false; }
    m_oHooks.m_fnSay(tr("Saved data/stats.json levelUp points (%1 rows)").arg(l_jRows.size()));
    return true;
}

}  // namespace bed
