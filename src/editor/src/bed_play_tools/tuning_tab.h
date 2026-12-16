// tuning_tab.h -- the battle editor's Tuning tab (F9): the fight's monsters, their numbers tried in the fight or saved to
// enemies.json and the tuning log (docs/gameplay/34 §6.3).
#pragma once
#include "monster_tuner.h"   // toms::sTuneFrame

#include <QString>
#include <QTimer>
#include <QWidget>

#include <map>
#include <string>

class cBgfxViewport;
class cGame;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QTableWidget;

namespace bed {

class cTuningTab : public QWidget {
    Q_OBJECT
public:
    explicit cTuningTab(cBgfxViewport* l_pView, QWidget* l_pParent = nullptr);
    int f_FoeCount() const { return (int)m_oFrame.m_vFoes.size(); }
    void f_Tick();   // (tests: at once)
signals:
    void f_Saved(const QString& l_oId);   // enemies.json changed on disk: the editor reads it again
private:
    void f_FillTable();
    cGame* f_Game() const;
    const toms::sTuneFoe* f_Foe() const;
    cBgfxViewport* m_pView = nullptr;
    QCheckBox* m_pPause = nullptr;
    QComboBox* m_pFoe = nullptr;
    QTableWidget* m_pTable = nullptr;
    QLineEdit* m_pWhy = nullptr;
    QLabel* m_pState = nullptr;
    QLabel* m_pLast = nullptr;
    QTimer m_oTimer;
    toms::sTuneFrame m_oFrame;
    std::string m_strFightKey;
    std::map<std::string, toms::tTuneValues> m_mapEdit;   // the New column by monster id
    bool m_bFilling = false;
};

}  // namespace bed
