// player_tab.h -- the battle editor's Player tab (bed_window.h): the test player, with the growth calculator under it.
#pragma once
#include "battle_data.h"

#include <QMap>
#include <QWidget>

class QCheckBox;
class QComboBox;
class QSpinBox;

namespace bed {

class cGrowthCalculator;

class cPlayerTab : public QWidget {
public:
    cPlayerTab(const cBattleData& l_oData, const sHooks& l_oHooks, QWidget* l_pParent = nullptr);
    sTestPlayer f_Player() const;
    void f_SetPlayer(const sTestPlayer& l_oP);
    void f_UseWeapon(const QString& l_oKey);   // a weapon_play.json key ("unarmed" too)
    void f_UseStaff();                         // the Symbols tab's Try
    cGrowthCalculator* f_Calculator() const { return m_pCalc; }

private:
    void f_TakeGrowth(int l_iLevel, int l_iTotal);   // the calculator's "Apply to the test player"
    sHooks m_oHooks;
    cGrowthCalculator* m_pCalc = nullptr;
    QSpinBox* m_pLv = nullptr;
    QSpinBox* m_pHp = nullptr;
    QSpinBox* m_pMaxHp = nullptr;
    QComboBox* m_pWeapon = nullptr;
    QSpinBox* m_pWeaponLevel = nullptr;
    QCheckBox* m_pUltimate = nullptr;      // the battle starts with the ultimate ready
    QSpinBox* m_pPoints = nullptr;
    QMap<QString, QSpinBox*> m_mapAttrs;
};

}  // namespace bed
