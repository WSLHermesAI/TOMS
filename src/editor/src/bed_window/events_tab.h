// events_tab.h -- the battle editor's Events tab (bed_window.h): the shown monster's "events" as JSON text, checked and kept,
// and each fired by hand in the running battle (docs/gameplay/13 §4.4).
#pragma once
#include "battle_data.h"

#include <QWidget>

class QLabel;
class QListWidget;
class QPlainTextEdit;

namespace bed {

class cEventsTab : public QWidget {
public:
    cEventsTab(cBattleData& l_oData, const sHooks& l_oHooks, QWidget* l_pParent = nullptr);
    std::function<void()> m_fnEdited;      // Apply: the monster's events changed (the data has them)
    std::function<void(int)> m_fnFire;     // "Fire now": the selected event's row
    void f_Show();                         // the data's monster

private:
    void f_Apply();
    cBattleData& m_oData;
    sHooks m_oHooks;
    QLabel* m_pMonster = nullptr;
    QPlainTextEdit* m_pText = nullptr;
    QListWidget* m_pList = nullptr;
};

}  // namespace bed
