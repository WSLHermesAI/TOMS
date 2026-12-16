// monster_tab.h -- the battle editor's Monster tab (bed_window.h): one monster's names, numbers, moves and look, and what
// the last battle's log says of it.
#pragma once
#include "battle_data.h"

#include <QMap>
#include <QWidget>

#include <vector>

class QCheckBox;
class QLabel;
class QLineEdit;
class QSpinBox;

namespace toms { struct sBattleEvent; }

namespace bed {

class cMonsterTab : public QWidget {
public:
    explicit cMonsterTab(cBattleData& l_oData, QWidget* l_pParent = nullptr);
    std::function<void()> m_fnEdited;      // the form changed the monster shown (the data has it)

    void f_Show(const QString& l_oId);     // this monster, from now on the data's
    void f_SetNumber(const QString& l_oKey, int l_iValue);   // hp, atk, def, ... as typed in the form
    void f_ShowBattle(const std::vector<toms::sBattleEvent>& l_vEvents);   // how hard the monsters are for this player

private:
    void f_Edited();                       // the form -> the data
    cBattleData& m_oData;
    bool m_bFilling = false;
    QLabel* m_pId = nullptr;
    QLineEdit* m_pNameEn = nullptr;
    QLineEdit* m_pNameZh = nullptr;
    QLineEdit* m_pSprite = nullptr;
    QLineEdit* m_pLook = nullptr;
    QLineEdit* m_pMoves = nullptr;
    QLineEdit* m_pParty = nullptr;
    QCheckBox* m_pBoss = nullptr;
    QMap<QString, QSpinBox*> m_mapNumbers;   // hp, atk, def, exp, gold, atk_interval_ms, break
    QLabel* m_pReadout = nullptr;
};

}  // namespace bed
