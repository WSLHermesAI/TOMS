// monster_list.h -- the battle editor's left side (bed_window.h): the monsters of enemies.json, with a search; "+ Battle"
// ticks up to four for the test battle; New, Duplicate, Delete, Save, Revert. It tells the window which one is picked.
#pragma once
#include "battle_data.h"   // bed::sHooks

#include <QWidget>

class QHBoxLayout;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;

namespace bed {

class cMonsterList : public QWidget {
public:
    cMonsterList(cBattleData& l_oData, const sHooks& l_oHooks, QWidget* l_pParent = nullptr);
    std::function<void(const QString&)> m_fnPicked;   // a monster's id: the forms show it

    void f_Fill();                                  // from the data again
    void f_PickFirst();                             // the first one picked and in the battle (the editor just opened)
    int f_Count() const;
    bool f_Select(const QString& l_oId);
    bool f_SetInBattle(const QString& l_oId, bool l_bOn);   // the "+ Battle" tick (off: every copy of it leaves)
    bool f_AddToBattle(const QString& l_oId);               // "+ Again": one more of it
    const QStringList& f_InBattle() const { return m_oInBattle; }

private:
    void f_New();
    void f_Duplicate();
    void f_Delete();
    void f_Revert();
    void f_Ticked(QListWidgetItem* l_pIt);
    void f_SetTick(const QString& l_oId, bool l_bOn);   // its box, with no signal
    void f_UpdateLabel();

    cBattleData& m_oData;
    sHooks m_oHooks;
    QStringList m_oInBattle;
    bool m_bFilling = false;               // the list being filled: its signals are not the person's
    QLineEdit* m_pSearch = nullptr;
    QListWidget* m_pMonsters = nullptr;
    QLabel* m_pInBattleLabel = nullptr;
};

}  // namespace bed
