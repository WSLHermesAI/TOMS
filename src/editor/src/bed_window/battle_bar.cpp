// battle_bar.cpp -- see battle_bar.h.
#include "battle_bar.h"
#include "aspect_box.h"
#include "bed_text.h"
#include "bgfx_viewport.h"
#include "game.h"

#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>

namespace bed {

cBattleBar::cBattleBar(cBgfxViewport* l_pView, QWidget* l_pReplayBar, const sHooks& l_oHooks, int l_iAutoRestartMs, QWidget* l_pParent)
    : QWidget(l_pParent), m_pView(l_pView), m_oHooks(l_oHooks) {
    auto* l_pV = new QVBoxLayout(this);
    l_pV->setContentsMargins(0, 0, 0, 0);
    auto* l_pBar = new QHBoxLayout();
    f_BuildButtons(l_pBar);
    m_pAutoRestart->setToolTip(tr("When the battle ends (every monster down, Win now, or a loss), the same setup starts "
                                "again after %1 s.").arg(l_iAutoRestartMs / 1000.0));
    l_pV->addLayout(l_pBar);
    m_pViewBox = new cAspectBox();
    m_pViewBox->f_SetChild(m_pView);
    l_pV->addWidget(m_pViewBox, 1);
    l_pV->addWidget(l_pReplayBar);   // a replay's bar (shown while one plays)
    f_Wire();
}

void cBattleBar::f_BuildButtons(QHBoxLayout* l_pBar) {
    m_pBattle = new QPushButton(tr("▶ Battle"));
    m_pBattle->setToolTip(tr("Start the test battle with the ticked monsters and the test player (again: restart it)."));
    m_pBattle->setStyleSheet(QStringLiteral("font-weight: bold;"));
    m_pPause = new QPushButton(tr("⏸ Pause"));
    m_pPause->setCheckable(true);
    m_pSpeed = new QComboBox();
    m_pSpeed->addItem(QStringLiteral("×0.5"), 0.5);
    m_pSpeed->addItem(QStringLiteral("×1"), 1.0);
    m_pSpeed->addItem(QStringLiteral("×2"), 2.0);
    m_pSpeed->setCurrentIndex(1);
    m_pPace = new QComboBox();
    m_pPace->addItem(tr("pace: from the data"), QString());
    m_pPace->addItem(tr("pace: cooldown"), QStringLiteral("cooldown"));
    m_pPace->addItem(tr("pace: stamina"), QStringLiteral("stamina"));
    m_pPace->setToolTip(tr("Cooldown: each bar waits after a tap. Stamina: no waits, attacks and guards cost stamina. "
                         "Switches the running battle too (docs/gameplay/13 §6.3)."));
    m_pWin = new QPushButton(tr("Win now"));
    m_pLose = new QPushButton(tr("Lose now"));
    m_pUlt = new QPushButton(tr("⚡ Ultimate"));
    m_pUlt->setToolTip(tr("Fill the ultimate's charge in the running battle; then press G (or its button) to use it. "
                        "Again after each one, to try it as often as you like."));
    m_pAutoRestart = new QCheckBox(tr("auto restart"));
    m_pAutoRestart->setChecked(true);
    m_pShape = new QComboBox();
    m_pShape->addItem(tr("fill"), 0.0);
    m_pShape->addItem(tr("4:3 landscape"), 4.0 / 3.0);
    m_pShape->addItem(tr("16:9 landscape"), 16.0 / 9.0);
    m_pShape->addItem(tr("3:4 portrait"), 3.0 / 4.0);
    m_pShape->addItem(tr("phone portrait"), 9.0 / 19.5);
    m_pShape->setToolTip(tr("The game view's shape: the battle screen's landscape and portrait layouts (docs/gameplay/12)."));
    l_pBar->addWidget(m_pBattle);
    l_pBar->addWidget(m_pPause);
    l_pBar->addWidget(m_pSpeed);
    l_pBar->addWidget(m_pPace);
    l_pBar->addWidget(m_pWin);
    l_pBar->addWidget(m_pLose);
    l_pBar->addWidget(m_pUlt);
    l_pBar->addWidget(m_pAutoRestart);
    l_pBar->addStretch(1);
    l_pBar->addWidget(m_pShape);
}

void cBattleBar::f_Wire() {
    connect(m_pBattle, &QPushButton::clicked, this, [this] { m_fnBattle(); });
    connect(m_pPause, &QPushButton::toggled, this, [this](bool l_bOn) {
        m_pView->f_SetTimeScale(l_bOn ? 0.0 : m_pSpeed->currentData().toDouble());
    });
    connect(m_pSpeed, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] {
        if (!m_pPause->isChecked()) m_pView->f_SetTimeScale(m_pSpeed->currentData().toDouble());
    });
    connect(m_pPace, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] {
        if (cGame* l_pG = m_pView->f_Session().f_Game()) l_pG->f_SetBattlePace(f_Ss(m_pPace->currentData().toString()));
    });
    connect(m_pWin, &QPushButton::clicked, this, [this] { if (cGame* l_pG = m_pView->f_Session().f_Game()) l_pG->f_DebugForceWin(); });
    connect(m_pLose, &QPushButton::clicked, this, [this] { if (cGame* l_pG = m_pView->f_Session().f_Game()) l_pG->f_DebugForceLose(); });
    connect(m_pUlt, &QPushButton::clicked, this, [this] {
        cGame* l_pG = m_pView->f_Session().f_Game();
        if (!l_pG || !l_pG->f_DebugFillUltimate()) { m_oHooks.m_fnSay(tr("Start a battle first (▶ Battle).")); return; }
        m_oHooks.m_fnSay(tr("The ultimate is ready: press G (or its button) in the battle"));
        m_pView->setFocus();
    });
    connect(m_pShape, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] {
        m_pViewBox->f_SetAspect(m_pShape->currentData().toDouble());
    });
}

QString cBattleBar::f_Pace() const { return m_pPace->currentData().toString(); }

void cBattleBar::f_SetPace(const QString& l_oPace) {
    const int l_iI = m_pPace->findData(l_oPace);
    if (l_iI >= 0) m_pPace->setCurrentIndex(l_iI);
}

bool cBattleBar::f_AutoRestart() const { return m_pAutoRestart->isChecked(); }
void cBattleBar::f_SetAutoRestart(bool l_bOn) { m_pAutoRestart->setChecked(l_bOn); }

void cBattleBar::f_PinShape(double l_dWOverH) {
    if (m_iShapeBefore < 0) m_iShapeBefore = m_pShape->currentIndex();
    m_pShape->setCurrentIndex(m_pShape->findData(l_dWOverH));
}

void cBattleBar::f_UnpinShape() {
    if (m_iShapeBefore >= 0) m_pShape->setCurrentIndex(m_iShapeBefore);
    m_iShapeBefore = -1;
}

}  // namespace bed
