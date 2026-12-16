// player_tab.cpp -- see player_tab.h.
#include "player_tab.h"
#include "bed_text.h"
#include "growth_calculator.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QSpinBox>
#include <QVBoxLayout>

#include <algorithm>

namespace bed {

cPlayerTab::cPlayerTab(const cBattleData& l_oData, const sHooks& l_oHooks, QWidget* l_pParent) : QWidget(l_pParent), m_oHooks(l_oHooks) {
    auto* l_pV = new QVBoxLayout(this);
    auto* l_pBox = new QGroupBox(tr("The test player"));
    auto* l_pF = new QFormLayout(l_pBox);
    auto l_fnSpin = [](int l_iLo, int l_iHi, int l_iVal) { auto* l_pS = new QSpinBox(); l_pS->setRange(l_iLo, l_iHi); l_pS->setValue(l_iVal); return l_pS; };
    m_pLv = l_fnSpin(1, 99, 1);
    m_pHp = l_fnSpin(1, 99999, 120);
    m_pMaxHp = l_fnSpin(1, 99999, 120);
    m_pWeapon = new QComboBox();
    m_pWeapon->addItem(tr("(unarmed)"), QString());
    for (auto l_oIt = l_oData.m_jWeaponPlay.begin(); l_oIt != l_oData.m_jWeaponPlay.end(); ++l_oIt)
        if (!l_oIt.key().empty() && l_oIt.key()[0] != '_' && l_oIt.key() != "default" && l_oIt.key() != "unarmed")
            m_pWeapon->addItem(f_Qs(l_oIt.key()), f_Qs(l_oIt.key()));
    m_pWeapon->setCurrentIndex(std::max(0, m_pWeapon->findData(QStringLiteral("bow"))));
    m_pWeaponLevel = l_fnSpin(1, 99, 1);
    m_pWeaponLevel->setToolTip(tr("The weapon's level for this battle (the game stops at its top level). EXP per level: weapon_play.json levelExp."));
    m_pPoints = l_fnSpin(0, 9999, 0);
    l_pF->addRow(tr("level"), m_pLv);
    l_pF->addRow(tr("HP"), m_pHp);
    l_pF->addRow(tr("max HP"), m_pMaxHp);
    l_pF->addRow(tr("weapon"), m_pWeapon);
    l_pF->addRow(tr("weapon level"), m_pWeaponLevel);
    m_pUltimate = new QCheckBox(tr("ultimate ready at the start"));
    m_pUltimate->setToolTip(tr("The battle starts with the weapon's ultimate charged: press G (or its button) to use it. "
                              "In a running battle, \u26A1 Ultimate fills it again."));
    l_pF->addRow(tr("ultimate"), m_pUltimate);
    for (const QString& l_oId : l_oData.m_oAttrIds) {
        auto* l_pS = l_fnSpin(0, 999, 0);
        m_mapAttrs[l_oId] = l_pS;
        l_pF->addRow(l_oId.toUpper() + tr(" (placed)"), l_pS);
    }
    l_pF->addRow(tr("points to place"), m_pPoints);
    l_pV->addWidget(l_pBox);

    m_pCalc = new cGrowthCalculator(l_oData.f_Dir(), l_oHooks);
    m_pCalc->m_fnApply = [this](int l_iLevel, int l_iTotal) { f_TakeGrowth(l_iLevel, l_iTotal); };
    l_pV->addWidget(m_pCalc, 1);
}

void cPlayerTab::f_TakeGrowth(int l_iLevel, int l_iTotal) {
    m_pLv->setValue(l_iLevel);
    m_pPoints->setValue(l_iTotal);
    for (QSpinBox* l_pS : m_mapAttrs) l_pS->setValue(0);
    m_oHooks.m_fnSay(tr("The test player: level %1 with %2 points to place").arg(l_iLevel).arg(l_iTotal));
}

sTestPlayer cPlayerTab::f_Player() const {
    sTestPlayer l_oP;
    l_oP.m_iLv = m_pLv->value();
    l_oP.m_iHp = m_pHp->value();
    l_oP.m_iMaxhp = m_pMaxHp->value();
    l_oP.m_strWeapon = f_Ss(m_pWeapon->currentData().toString());
    l_oP.m_iWeaponLevel = m_pWeaponLevel->value();
    l_oP.m_bUltimateReady = m_pUltimate->isChecked();
    l_oP.m_iAttrPoints = m_pPoints->value();
    for (auto l_oIt = m_mapAttrs.begin(); l_oIt != m_mapAttrs.end(); ++l_oIt)
        if (l_oIt.value()->value() > 0) l_oP.m_jAttrs[f_Ss(l_oIt.key())] = l_oIt.value()->value();
    return l_oP;
}

void cPlayerTab::f_SetPlayer(const sTestPlayer& l_oP) {
    m_pLv->setValue(l_oP.m_iLv);
    m_pMaxHp->setValue(l_oP.m_iMaxhp);
    m_pHp->setValue(l_oP.m_iHp);
    m_pWeapon->setCurrentIndex(std::max(0, m_pWeapon->findData(f_Qs(l_oP.m_strWeapon))));
    m_pWeaponLevel->setValue(l_oP.m_iWeaponLevel);
    m_pUltimate->setChecked(l_oP.m_bUltimateReady);
    m_pPoints->setValue(l_oP.m_iAttrPoints);
    for (auto l_oIt = m_mapAttrs.begin(); l_oIt != m_mapAttrs.end(); ++l_oIt) l_oIt.value()->setValue(l_oP.m_jAttrs.value(f_Ss(l_oIt.key()), 0));
}

void cPlayerTab::f_UseWeapon(const QString& l_oKey) {
    const int l_iI = m_pWeapon->findData(l_oKey == QStringLiteral("unarmed") ? QString() : l_oKey);
    if (l_iI >= 0) m_pWeapon->setCurrentIndex(l_iI);
    else { m_pWeapon->addItem(l_oKey, l_oKey); m_pWeapon->setCurrentIndex(m_pWeapon->count() - 1); }
}

void cPlayerTab::f_UseStaff() {
    const int l_iStaff = m_pWeapon->findData(QStringLiteral("staff"));
    if (l_iStaff >= 0 && m_pWeapon->currentIndex() != l_iStaff) m_pWeapon->setCurrentIndex(l_iStaff);
}

}  // namespace bed
