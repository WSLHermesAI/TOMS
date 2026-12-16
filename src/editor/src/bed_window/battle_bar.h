// battle_bar.h -- the battle editor's middle (bed_window.h): the battle's buttons (Battle / Restart, Pause, speed, the pace,
// Win / Lose now, Ultimate, auto restart, the view's shape) over the game view, and a replay's bar under it.
#pragma once
#include "battle_data.h"   // bed::sHooks

#include <QWidget>

class cBgfxViewport;
class QCheckBox;
class QComboBox;
class QHBoxLayout;
class QPushButton;

namespace bed {

class cAspectBox;

class cBattleBar : public QWidget {
public:
    // l_pReplayBar: shown under the view while a replay plays
    cBattleBar(cBgfxViewport* l_pView, QWidget* l_pReplayBar, const sHooks& l_oHooks, int l_iAutoRestartMs, QWidget* l_pParent = nullptr);
    std::function<void()> m_fnBattle;      // ▶ Battle (and Restart)

    QString f_Pace() const;                // "", "cooldown", "stamina"
    void f_SetPace(const QString& l_oPace);
    bool f_AutoRestart() const;            // a battle that ends starts again
    void f_SetAutoRestart(bool l_bOn);
    void f_PinShape(double l_dWOverH);     // the view at this shape for a while (a replay: 16:9)
    void f_UnpinShape();                   // and as the person had it

private:
    void f_BuildButtons(QHBoxLayout* l_pBar);
    void f_Wire();
    cBgfxViewport* m_pView = nullptr;
    sHooks m_oHooks;
    cAspectBox* m_pViewBox = nullptr;
    QPushButton* m_pBattle = nullptr;
    QPushButton* m_pPause = nullptr;
    QPushButton* m_pWin = nullptr;
    QPushButton* m_pLose = nullptr;
    QPushButton* m_pUlt = nullptr;
    QComboBox* m_pSpeed = nullptr;
    QComboBox* m_pPace = nullptr;
    QComboBox* m_pShape = nullptr;
    QCheckBox* m_pAutoRestart = nullptr;
    int m_iShapeBefore = -1;               // the view's shape before f_PinShape
};

}  // namespace bed
