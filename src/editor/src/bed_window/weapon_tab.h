// weapon_tab.h -- the battle editor's Weapon tab (bed_window.h): one weapon of weapon_play.json, its times, its levels, and
// its results by points matched.
#pragma once
#include "battle_data.h"

#include <QMap>
#include <QWidget>

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QListWidget;
class QSpinBox;
class QTableWidget;
class QVBoxLayout;

namespace bed {

class cWeaponTab : public QWidget {
public:
    cWeaponTab(cBattleData& l_oData, const sHooks& l_oHooks, QWidget* l_pParent = nullptr);
    std::function<void()> m_fnEdited;                  // the form changed the weapon shown (the data has it)
    std::function<void(const QString&)> m_fnUse;       // "Use this weapon in the battle": its key

    void f_PickFirst();
    bool f_Select(const QString& l_oKey);
    bool f_SetLevelCell(int l_iLv, const QString& l_oColumn, int l_iValue);   // "points" or an attribute id, as typed
    QString f_LevelsJson(const QString& l_oKey) const;                        // its "levels" as they stand, not saved

private:
    void f_BuildForm(QVBoxLayout* l_pV);               // the times, the pace, the EXP
    void f_BuildLevels(QVBoxLayout* l_pV);
    void f_BuildResults(QVBoxLayout* l_pV);
    void f_Show(const QString& l_oKey);
    void f_ShowLevels(const ojson& l_jW);
    void f_ShowResults(const ojson& l_jRows);
    void f_ShowLevelExp();                             // the table's EXP column, from levelExp
    void f_AddRow();
    void f_Edited();                                   // the form -> the data
    ojson f_ResultRows();
    ojson f_LevelRows() const;

    cBattleData& m_oData;
    sHooks m_oHooks;
    QString m_oCurrent;
    bool m_bFilling = false;                           // the form being filled: its signals are not edits
    QListWidget* m_pWeapons = nullptr;
    QMap<QString, QSpinBox*> m_mapNumbers;             // sweepMs, chargeMs, hitWindowMs, lateMs
    QComboBox* m_pPace = nullptr;
    QTableWidget* m_pResults = nullptr;
    QLabel* m_pLabel = nullptr;
    QTableWidget* m_pLevels = nullptr;                 // each level: its EXP to the next, points, attribute bonuses
    QSpinBox* m_pExpFirst = nullptr;                   // levelExp: Lv 1 to 2
    QDoubleSpinBox* m_pExpScale = nullptr;             // levelExp: each next level this many times the last
};

}  // namespace bed
