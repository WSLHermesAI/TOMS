// tuning_tab.cpp -- see tuning_tab.h.
#include "tuning_tab.h"
#include "bed_auto_parts.h"   // cNoWheel
#include "bgfx_viewport.h"
#include "game.h"
#include "play_helpers.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace bed {

cTuningTab::cTuningTab(cBgfxViewport* l_pView, QWidget* l_pParent) : QWidget(l_pParent), m_pView(l_pView) {
    new cNoWheel(this);
    auto* l_pV = new QVBoxLayout(this);
    l_pV->addWidget(new QLabel(tr("The fight's monsters (docs/gameplay/34 §6.3): in a battle, auto-play or a replay. "
                                  "Change the New column, then Apply (this fight) or Save (enemies.json and the tuning log).")));
    auto* l_pTop = new QHBoxLayout();
    m_pPause = new QCheckBox(tr("Pause the fight"));
    m_pPause->setToolTip(tr("Everything waits (in a replay: the replay's own pause)"));
    m_pFoe = new QComboBox();
    m_pFoe->setMinimumWidth(220);
    l_pTop->addWidget(m_pPause);
    l_pTop->addWidget(new QLabel(tr("Monster")));
    l_pTop->addWidget(m_pFoe, 1);
    l_pV->addLayout(l_pTop);
    m_pState = new QLabel();
    l_pV->addWidget(m_pState);
    m_pTable = new QTableWidget(0, 4);
    m_pTable->setHorizontalHeaderLabels({tr("Field"), tr("In this fight"), tr("enemies.json"), tr("New")});
    m_pTable->horizontalHeader()->setStretchLastSection(true);
    m_pTable->verticalHeader()->hide();
    l_pV->addWidget(m_pTable, 1);
    m_pWhy = new QLineEdit();
    m_pWhy->setPlaceholderText(tr("Why (written into the tuning log)"));
    l_pV->addWidget(m_pWhy);
    auto* l_pButtons = new QHBoxLayout();
    auto* l_pApply = new QPushButton(tr("Apply to this fight"));
    auto* l_pSave = new QPushButton(tr("Save to enemies.json"));
    auto* l_pReset = new QPushButton(tr("Reset"));
    l_pReset->setToolTip(tr("New = enemies.json again"));
    l_pButtons->addWidget(l_pApply);
    l_pButtons->addWidget(l_pSave);
    l_pButtons->addWidget(l_pReset);
    l_pButtons->addStretch(1);
    l_pV->addLayout(l_pButtons);
    m_pLast = new QLabel();
    m_pLast->setWordWrap(true);
    l_pV->addWidget(m_pLast);

    connect(m_pPause, &QCheckBox::toggled, this, [this](bool l_bOn) {
        cGame* l_pG = f_Game();
        if (m_bFilling || !l_pG) return;
        if (l_pG->f_ReplayCtl().f_Active()) l_pG->f_ReplayCtl().f_SetPaused(l_bOn);
        else l_pG->f_SetTunePaused(l_bOn);
    });
    connect(m_pFoe, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { if (!m_bFilling) f_FillTable(); });
    connect(m_pTable, &QTableWidget::itemChanged, this, [this](QTableWidgetItem* l_pI) {
        const toms::sTuneFoe* l_pF = f_Foe();
        if (m_bFilling || !l_pF || l_pI->column() != 3) return;
        bool l_bOk = false;
        const double l_dV = l_pI->text().toDouble(&l_bOk);
        if (l_bOk) m_mapEdit[l_pF->m_strId][m_pTable->item(l_pI->row(), 0)->text().toStdString()] = l_dV;
    });
    connect(l_pApply, &QPushButton::clicked, this, [this] {
        const toms::sTuneFoe* l_pF = f_Foe();
        if (cGame* l_pG = f_Game(); l_pG && l_pF) l_pG->f_TuneApply(l_pF->m_iIndex, m_mapEdit[l_pF->m_strId]);
        f_Tick();
    });
    connect(l_pSave, &QPushButton::clicked, this, [this] {
        const toms::sTuneFoe* l_pF = f_Foe();
        cGame* l_pG = f_Game();
        if (!l_pG || !l_pF) return;
        const std::string l_strId = l_pF->m_strId;
        l_pG->f_TuneSave(l_strId, m_mapEdit[l_strId], m_pWhy->text().toStdString());
        f_Tick();
        Q_EMIT f_Saved(f_Q(l_strId));
    });
    connect(l_pReset, &QPushButton::clicked, this, [this] {
        if (const toms::sTuneFoe* l_pF = f_Foe()) m_mapEdit[l_pF->m_strId] = l_pF->m_mapFile;
        f_FillTable();
    });
    m_oTimer.setInterval(300);
    connect(&m_oTimer, &QTimer::timeout, this, &cTuningTab::f_Tick);
    m_oTimer.start();
}

cGame* cTuningTab::f_Game() const { return m_pView->f_Session().f_Game(); }

const toms::sTuneFoe* cTuningTab::f_Foe() const {
    const int l_iAt = m_pFoe->currentIndex();
    return l_iAt >= 0 && l_iAt < (int)m_oFrame.m_vFoes.size() ? &m_oFrame.m_vFoes[(size_t)l_iAt] : nullptr;
}

void cTuningTab::f_Tick() {
    cGame* l_pG = f_Game();
    if (!l_pG || !isVisible()) return;
    m_oFrame = l_pG->f_TuneFrame();
    std::string l_strKey;
    for (const toms::sTuneFoe& l_oF : m_oFrame.m_vFoes) l_strKey += l_oF.m_strId + "|";
    m_bFilling = true;
    m_pPause->setChecked(m_oFrame.m_bPaused);
    if (l_strKey != m_strFightKey) {   // another fight: its monsters, their New values from the file
        m_strFightKey = l_strKey;
        m_mapEdit.clear();
        m_pFoe->clear();
        for (const toms::sTuneFoe& l_oF : m_oFrame.m_vFoes) {
            m_pFoe->addItem(QStringLiteral("%1 (%2)").arg(f_Q(l_oF.m_strName), f_Q(l_oF.m_strId)));
            m_mapEdit[l_oF.m_strId] = l_oF.m_mapFile;
        }
    }
    m_bFilling = false;
    m_pState->setText(!m_oFrame.m_bInBattle ? tr("No fight now: start one (▶ Battle), or play auto-play or a replay to a fight.")
                                            : tr("%n monster(s) in the fight", nullptr, (int)m_oFrame.m_vFoes.size()));
    m_pLast->setText(f_Q(m_oFrame.m_strLastSave));
    f_FillTable();
}

void cTuningTab::f_FillTable() {
    const toms::sTuneFoe* l_pF = f_Foe();
    if (!l_pF) { m_pTable->setRowCount(0); return; }
    QWidget* l_pFocus = QApplication::focusWidget();
    if (l_pFocus && l_pFocus != m_pTable && m_pTable->isAncestorOf(l_pFocus)) return;   // a cell being typed in: not under the person's typing
    m_bFilling = true;
    const toms::tTuneValues& l_mapNew = m_mapEdit[l_pF->m_strId];
    m_pTable->setRowCount((int)l_pF->m_mapFile.size());
    int l_iRow = 0;
    for (const auto& [l_strField, l_dFile] : l_pF->m_mapFile) {
        const auto l_itFight = l_pF->m_mapFight.find(l_strField);
        const auto l_itNew = l_mapNew.find(l_strField);
        const double l_dNew = l_itNew != l_mapNew.end() ? l_itNew->second : l_dFile;
        m_pTable->setItem(l_iRow, 0, f_Cell(f_Q(l_strField)));
        m_pTable->setItem(l_iRow, 1, f_Cell(l_itFight != l_pF->m_mapFight.end() ? QString::number(l_itFight->second) : QString()));
        m_pTable->setItem(l_iRow, 2, f_Cell(QString::number(l_dFile)));
        auto* l_pNew = new QTableWidgetItem(QString::number(l_dNew));
        if (l_dNew != l_dFile) l_pNew->setForeground(QColor(230, 170, 40));
        m_pTable->setItem(l_iRow, 3, l_pNew);
        l_iRow++;
    }
    m_bFilling = false;
}

}  // namespace bed
