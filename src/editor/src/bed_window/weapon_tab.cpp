// weapon_tab.cpp -- see weapon_tab.h.
#include "weapon_tab.h"
#include "bed_text.h"
#include "weapon_play.h"   // toms::f_ExpToNextLevel

#include <QColor>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>

namespace bed {

cWeaponTab::cWeaponTab(cBattleData& l_oData, const sHooks& l_oHooks, QWidget* l_pParent)
    : QWidget(l_pParent), m_oData(l_oData), m_oHooks(l_oHooks) {
    auto* l_pV = new QVBoxLayout(this);
    m_pWeapons = new QListWidget();
    m_pWeapons->setMaximumHeight(130);
    for (auto l_oIt = m_oData.m_jWeaponPlay.begin(); l_oIt != m_oData.m_jWeaponPlay.end(); ++l_oIt)
        if (!l_oIt.key().empty() && l_oIt.key()[0] != '_') m_pWeapons->addItem(f_Qs(l_oIt.key()));
    l_pV->addWidget(new QLabel(tr("<b>weapon_play.json</b>")));
    l_pV->addWidget(m_pWeapons);
    auto* l_pUse = new QPushButton(tr("Use this weapon in the battle"));
    l_pV->addWidget(l_pUse);
    m_pLabel = new QLabel();
    l_pV->addWidget(m_pLabel);
    f_BuildForm(l_pV);
    f_BuildLevels(l_pV);
    f_BuildResults(l_pV);
    connect(m_pWeapons, &QListWidget::currentTextChanged, this, [this](const QString& l_oK) { f_Show(l_oK); });
    connect(l_pUse, &QPushButton::clicked, this, [this] {
        if (m_oCurrent == QStringLiteral("default")) { m_oHooks.m_fnSay(tr("\"default\" is the settings of weapons without their own.")); return; }
        m_fnUse(m_oCurrent);
        m_oHooks.m_fnSay(tr("The test player uses %1 (▶ Battle to try it)").arg(m_oCurrent));
    });
}

void cWeaponTab::f_BuildForm(QVBoxLayout* l_pV) {
    auto* l_pForm = new QFormLayout();
    for (const char* l_pszK : {"sweepMs", "chargeMs", "hitWindowMs", "lateMs"}) {
        auto* l_pSb = new QSpinBox();
        l_pSb->setRange(0, 10000);
        m_mapNumbers[QString::fromLatin1(l_pszK)] = l_pSb;
        l_pForm->addRow(QString::fromLatin1(l_pszK), l_pSb);
        connect(l_pSb, qOverload<int>(&QSpinBox::valueChanged), this, [this] { f_Edited(); });
    }
    m_pPace = new QComboBox();
    m_pPace->addItem(tr("(the battle's)"), QString());
    m_pPace->addItem(QStringLiteral("cooldown"), QStringLiteral("cooldown"));
    m_pPace->addItem(QStringLiteral("stamina"), QStringLiteral("stamina"));
    l_pForm->addRow(tr("pace"), m_pPace);
    connect(m_pPace, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { f_Edited(); });
    m_pExpFirst = new QSpinBox();
    m_pExpFirst->setRange(1, 1000000);
    m_pExpFirst->setToolTip(tr("Weapon EXP from Lv 1 to Lv 2 (levelExp first)."));
    l_pForm->addRow(tr("EXP to Lv 2"), m_pExpFirst);
    m_pExpScale = new QDoubleSpinBox();
    m_pExpScale->setRange(1.0, 10.0);
    m_pExpScale->setSingleStep(0.1);
    m_pExpScale->setToolTip(tr("Each next level needs this many times the last (levelExp scale)."));
    l_pForm->addRow(tr("EXP growth x"), m_pExpScale);
    connect(m_pExpFirst, qOverload<int>(&QSpinBox::valueChanged), this, [this] { f_Edited(); f_ShowLevelExp(); });
    connect(m_pExpScale, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this] { f_Edited(); f_ShowLevelExp(); });
    l_pV->addLayout(l_pForm);
}

void cWeaponTab::f_BuildLevels(QVBoxLayout* l_pV) {
    l_pV->addWidget(new QLabel(tr("<b>Levels</b>: points = the prompts or circles of an attack; the rest = what the level adds to the player's attributes.")));
    QStringList l_oLevelHeads{tr("Lv"), tr("EXP to next"), QStringLiteral("points")};
    for (const QString& l_oId : m_oData.m_oAttrIds) l_oLevelHeads << l_oId;
    m_pLevels = new QTableWidget(0, l_oLevelHeads.size());
    m_pLevels->setHorizontalHeaderLabels(l_oLevelHeads);
    m_pLevels->verticalHeader()->setVisible(false);
    m_pLevels->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    l_pV->addWidget(m_pLevels, 2);
    connect(m_pLevels, &QTableWidget::cellChanged, this, [this] { f_Edited(); });
}

void cWeaponTab::f_BuildResults(QVBoxLayout* l_pV) {
    l_pV->addWidget(new QLabel(tr("<b>Results</b> by points matched (13 §4.2): the highest row reached applies; hits \"all\" = every point. "
                               "A particle not in battle.particle is red.")));
    m_pResults = new QTableWidget(0, 8);
    m_pResults->setHorizontalHeaderLabels({tr("hits"), tr("name"), tr("damage"), tr("fx"), tr("sound"), tr("stunMs"),
                                         tr("pushMs"), tr("breakAdd")});
    m_pResults->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    l_pV->addWidget(m_pResults, 1);
    auto* l_pRow = new QHBoxLayout();
    auto* l_pAddRow = new QPushButton(tr("+ Row"));
    auto* l_pDelRow = new QPushButton(tr("− Row"));
    auto* l_pSave = new QPushButton(tr("Save weapons"));
    l_pRow->addWidget(l_pAddRow);
    l_pRow->addWidget(l_pDelRow);
    l_pRow->addStretch(1);
    l_pRow->addWidget(l_pSave);
    l_pV->addLayout(l_pRow);
    connect(m_pResults, &QTableWidget::cellChanged, this, [this] { f_Edited(); });
    connect(l_pAddRow, &QPushButton::clicked, this, &cWeaponTab::f_AddRow);
    connect(l_pDelRow, &QPushButton::clicked, this, [this] {
        if (m_pResults->currentRow() >= 0) { m_pResults->removeRow(m_pResults->currentRow()); f_Edited(); }
    });
    connect(l_pSave, &QPushButton::clicked, this, [this] { m_oData.f_SaveWeapons(); });
}

void cWeaponTab::f_AddRow() {
    m_bFilling = true;
    const int l_iR = m_pResults->rowCount();
    m_pResults->insertRow(l_iR);
    for (int l_iC = 0; l_iC < m_pResults->columnCount(); l_iC++) m_pResults->setItem(l_iR, l_iC, new QTableWidgetItem());
    m_pResults->item(l_iR, 0)->setText(QStringLiteral("all"));
    m_pResults->item(l_iR, 2)->setText(QStringLiteral("1"));
    m_bFilling = false;
    f_Edited();
}

void cWeaponTab::f_PickFirst() {
    if (m_pWeapons->count() > 0) m_pWeapons->setCurrentRow(0);
}

void cWeaponTab::f_Show(const QString& l_oKey) {
    m_oCurrent = l_oKey;
    m_bFilling = true;
    const ojson l_jW = m_oData.m_jWeaponPlay.value(f_Ss(l_oKey), ojson::object());
    const ojson l_jDef = m_oData.m_jWeaponPlay.value("default", ojson::object());
    for (auto l_oIt = m_mapNumbers.begin(); l_oIt != m_mapNumbers.end(); ++l_oIt)
        l_oIt.value()->setValue(l_jW.value(f_Ss(l_oIt.key()), l_jDef.value(f_Ss(l_oIt.key()), 0)));
    m_pPace->setCurrentIndex(std::max(0, m_pPace->findData(f_Qs(l_jW.value("pace", std::string())))));
    const bool l_bOwn = l_jW.contains("results");
    m_pLabel->setText(l_bOwn ? tr("Its own results:") : tr("No results of its own: the default's apply (adding a row gives it its own)."));
    f_ShowLevels(l_jW);
    f_ShowResults(l_bOwn ? l_jW["results"] : ojson::array());
    m_bFilling = false;
}

// each level: a sparse list in the file shows every level, each with what it has from the entry at or below it
void cWeaponTab::f_ShowLevels(const ojson& l_jW) {
    const ojson l_jLevels = l_jW.value("levels", ojson::array());
    const ojson l_jExp = l_jW.value("levelExp", ojson::object());
    m_pExpFirst->setValue(l_jExp.value("first", 5));
    m_pExpScale->setValue(l_jExp.value("scale", 2.0));
    int l_iTop = 10;
    for (const auto& l_jL : l_jLevels) l_iTop = std::max(l_iTop, l_jL.value("lv", 1));
    m_pLevels->setRowCount(l_iTop);
    for (int l_iLv = 1; l_iLv <= l_iTop; l_iLv++) {
        ojson l_jAt = ojson::object();
        for (const auto& l_jL : l_jLevels) if (l_jL.value("lv", 1) <= l_iLv) l_jAt = l_jL;
        auto l_fnSet = [&](int l_iC, const QString& l_oT, bool l_bEditable) {
            auto* l_pIt = new QTableWidgetItem(l_oT);
            l_pIt->setTextAlignment(Qt::AlignCenter);
            if (!l_bEditable) { l_pIt->setFlags(l_pIt->flags() & ~Qt::ItemIsEditable); l_pIt->setForeground(QColor(120, 120, 120)); }
            m_pLevels->setItem(l_iLv - 1, l_iC, l_pIt);
        };
        l_fnSet(0, QString::number(l_iLv), false);
        l_fnSet(1, QString(), false);
        l_fnSet(2, QString::number(l_jAt.value("points", 3)), true);
        const ojson l_jStat = l_jAt.value("stats", ojson::object());
        for (int l_iA = 0; l_iA < m_oData.m_oAttrIds.size(); l_iA++) l_fnSet(3 + l_iA, QString::number(l_jStat.value(f_Ss(m_oData.m_oAttrIds[l_iA]), 0)), true);
    }
    f_ShowLevelExp();
}

void cWeaponTab::f_ShowResults(const ojson& l_jRows) {
    m_pResults->setRowCount(0);
    for (const auto& l_jR : l_jRows) {
        const int l_iI = m_pResults->rowCount();
        m_pResults->insertRow(l_iI);
        auto l_fnCell = [&](int l_iC, const QString& l_oT) { m_pResults->setItem(l_iI, l_iC, new QTableWidgetItem(l_oT)); };
        l_fnCell(0, l_jR.contains("hits") ? (l_jR["hits"].is_string() ? f_Qs(l_jR["hits"].get<std::string>()) : QString::number(l_jR["hits"].get<int>())) : QString());
        l_fnCell(1, f_Qs(l_jR.value("name", std::string())));
        l_fnCell(2, QString::number(l_jR.value("damage", 1.0)));
        l_fnCell(3, f_Qs(l_jR.value("fx", std::string())));
        l_fnCell(4, f_Qs(l_jR.value("sound", std::string())));
        l_fnCell(5, QString::number(l_jR.value("stunMs", 0)));
        l_fnCell(6, QString::number(l_jR.value("pushMs", 0)));
        l_fnCell(7, QString::number(l_jR.value("breakAdd", 0.0)));
        const QString l_oFx = f_Qs(l_jR.value("fx", std::string()));
        if (!l_oFx.isEmpty() && !m_oData.m_oEffects.contains(l_oFx)) m_pResults->item(l_iI, 3)->setBackground(QColor(255, 200, 200));
    }
}

void cWeaponTab::f_ShowLevelExp() {
    const bool l_bWasFilling = m_bFilling;
    m_bFilling = true;
    toms::sWeaponPlay l_oW;
    l_oW.m_iLevelExpFirst = m_pExpFirst->value();
    l_oW.m_fLevelExpScale = (float)m_pExpScale->value();
    if (const std::string l_strId = f_Ss(m_oCurrent); m_oData.m_jWeaponPlay.contains(l_strId) && m_oData.m_jWeaponPlay[l_strId].contains("levelExp"))
        l_oW.m_vLevelExpMore = m_oData.m_jWeaponPlay[l_strId]["levelExp"].value("more", std::vector<int>{});
    toms::sWeaponLevel l_oTop;
    l_oTop.m_iLv = m_pLevels->rowCount();
    l_oW.m_vLevels.push_back(l_oTop);
    for (int l_iR = 0; l_iR < m_pLevels->rowCount(); l_iR++) {
        const int l_iNeed = toms::f_ExpToNextLevel(l_oW, l_iR + 1);
        if (QTableWidgetItem* l_pIt = m_pLevels->item(l_iR, 1)) l_pIt->setText(l_iNeed > 0 ? QString::number(l_iNeed) : tr("top"));
    }
    m_bFilling = l_bWasFilling;
}

bool cWeaponTab::f_Select(const QString& l_oKey) {
    const auto l_oFound = m_pWeapons->findItems(l_oKey, Qt::MatchExactly);
    if (l_oFound.isEmpty()) return false;
    m_pWeapons->setCurrentItem(l_oFound.first());
    return m_oCurrent == l_oKey;
}

bool cWeaponTab::f_SetLevelCell(int l_iLv, const QString& l_oColumn, int l_iValue) {
    const int l_iC = l_oColumn == QStringLiteral("points") ? 2 : m_oData.m_oAttrIds.indexOf(l_oColumn) < 0 ? -1 : 3 + (int)m_oData.m_oAttrIds.indexOf(l_oColumn);
    QTableWidgetItem* l_pIt = l_iC >= 0 && l_iLv >= 1 && l_iLv <= m_pLevels->rowCount() ? m_pLevels->item(l_iLv - 1, l_iC) : nullptr;
    if (!l_pIt) return false;
    l_pIt->setText(QString::number(l_iValue));
    return true;
}

QString cWeaponTab::f_LevelsJson(const QString& l_oKey) const {
    return f_Qs(m_oData.m_jWeaponPlay.value(f_Ss(l_oKey), ojson::object()).value("levels", ojson::array()).dump());
}

// the results as the table has them (a particle not in battle.particle is marked red on the way)
ojson cWeaponTab::f_ResultRows() {
    ojson l_jRows = ojson::array();
    for (int l_iR = 0; l_iR < m_pResults->rowCount(); l_iR++) {
        auto l_fnText = [&](int l_iC) { QTableWidgetItem* l_pIt = m_pResults->item(l_iR, l_iC); return l_pIt ? l_pIt->text().trimmed() : QString(); };
        ojson l_jRow = ojson::object();
        bool l_bNum = false;
        const int l_iHits = l_fnText(0).toInt(&l_bNum);
        l_jRow["hits"] = l_bNum ? ojson(l_iHits) : ojson("all");
        if (!l_fnText(1).isEmpty()) l_jRow["name"] = f_Ss(l_fnText(1));
        l_jRow["damage"] = l_fnText(2).isEmpty() ? 1.0 : l_fnText(2).toDouble();
        if (!l_fnText(3).isEmpty()) l_jRow["fx"] = f_Ss(l_fnText(3));
        if (!l_fnText(4).isEmpty()) l_jRow["sound"] = f_Ss(l_fnText(4));
        if (l_fnText(5).toInt() > 0) l_jRow["stunMs"] = l_fnText(5).toInt();
        if (l_fnText(6).toInt() > 0) l_jRow["pushMs"] = l_fnText(6).toInt();
        if (l_fnText(7).toDouble() > 0) l_jRow["breakAdd"] = l_fnText(7).toDouble();
        l_jRows.push_back(l_jRow);
        if (QTableWidgetItem* l_pFx = m_pResults->item(l_iR, 3)) {
            m_bFilling = true;
            l_pFx->setBackground(!l_fnText(3).isEmpty() && !m_oData.m_oEffects.contains(l_fnText(3)) ? QColor(255, 200, 200) : QColor(Qt::white));
            m_bFilling = false;
        }
    }
    return l_jRows;
}

// each level, every one written out; a stat at 0 is left out
ojson cWeaponTab::f_LevelRows() const {
    ojson l_jLevels = ojson::array();
    for (int l_iR = 0; l_iR < m_pLevels->rowCount(); l_iR++) {
        auto l_fnNum = [&](int l_iC) { QTableWidgetItem* l_pIt = m_pLevels->item(l_iR, l_iC); return l_pIt ? l_pIt->text().trimmed().toInt() : 0; };
        ojson l_jLv = ojson::object();
        l_jLv["lv"] = l_iR + 1;
        l_jLv["points"] = std::max(1, l_fnNum(2));
        ojson l_jStat = ojson::object();
        for (int l_iA = 0; l_iA < m_oData.m_oAttrIds.size(); l_iA++) if (l_fnNum(3 + l_iA) != 0) l_jStat[f_Ss(m_oData.m_oAttrIds[l_iA])] = l_fnNum(3 + l_iA);
        if (!l_jStat.empty()) l_jLv["stats"] = l_jStat;
        l_jLevels.push_back(l_jLv);
    }
    return l_jLevels;
}

void cWeaponTab::f_Edited() {
    if (m_bFilling || m_oCurrent.isEmpty()) return;
    ojson& l_jW = m_oData.m_jWeaponPlay[f_Ss(m_oCurrent)];
    if (!l_jW.is_object()) l_jW = ojson::object();
    for (auto l_oIt = m_mapNumbers.begin(); l_oIt != m_mapNumbers.end(); ++l_oIt) l_jW[f_Ss(l_oIt.key())] = l_oIt.value()->value();
    if (m_pPace->currentData().toString().isEmpty()) l_jW.erase("pace"); else l_jW["pace"] = f_Ss(m_pPace->currentData().toString());
    const ojson l_jRows = f_ResultRows(), l_jLevels = f_LevelRows();
    if (l_jRows.empty()) l_jW.erase("results"); else l_jW["results"] = l_jRows;
    if (!l_jLevels.empty()) l_jW["levels"] = l_jLevels;
    ojson l_jExp = l_jW.value("levelExp", ojson::object());   // ("more", the last levels' own needs, stays as the file has it)
    if (!l_jExp.is_object()) l_jExp = ojson::object();
    l_jExp["first"] = m_pExpFirst->value();
    l_jExp["scale"] = m_pExpScale->value();
    l_jW["levelExp"] = l_jExp;
    m_oData.m_bWeaponsDirty = true;
    m_fnEdited();
}

}  // namespace bed
