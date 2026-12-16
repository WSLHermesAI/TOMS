// events_tab.cpp -- see events_tab.h.
#include "events_tab.h"
#include "bed_text.h"

#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace bed {

cEventsTab::cEventsTab(cBattleData& l_oData, const sHooks& l_oHooks, QWidget* l_pParent)
    : QWidget(l_pParent), m_oData(l_oData), m_oHooks(l_oHooks) {
    auto* l_pV = new QVBoxLayout(this);
    m_pMonster = new QLabel();
    l_pV->addWidget(m_pMonster);
    l_pV->addWidget(new QLabel(tr("Triggers: beforeBattle, battleStart, hpBelow, playerHpBelow, attacks, everyMs, perfectHit, falls.\n"
                               "Actions: say, stat (atk / def / interval, mul / add), transformInto (hp keepShare / full), heal, "
                               "summon, flee, anim, fx, sound, flag (13 §4.4).")));
    m_pText = new QPlainTextEdit();
    m_pText->setFont(QFont(QStringLiteral("Consolas"), 10));
    l_pV->addWidget(m_pText, 2);
    auto* l_pRow = new QHBoxLayout();
    auto* l_pApply = new QPushButton(tr("Apply"));
    l_pApply->setToolTip(tr("Check the text and keep it as the monster's events (Save monsters writes the file)."));
    auto* l_pExample = new QPushButton(tr("Insert an example"));
    l_pRow->addWidget(l_pApply);
    l_pRow->addWidget(l_pExample);
    l_pRow->addStretch(1);
    l_pV->addLayout(l_pRow);
    l_pV->addWidget(new QLabel(tr("In the running battle:")));
    m_pList = new QListWidget();
    l_pV->addWidget(m_pList, 1);
    auto* l_pFire = new QPushButton(tr("Fire now"));
    l_pFire->setToolTip(tr("Run the selected event's actions now, in the running battle (the monster must be in it)."));
    l_pV->addWidget(l_pFire);
    connect(l_pApply, &QPushButton::clicked, this, &cEventsTab::f_Apply);
    connect(l_pExample, &QPushButton::clicked, this, [this] {
        m_pText->setPlainText(QStringLiteral(
            "[\n  { \"on\": \"hpBelow\", \"value\": 50, \"do\": [ { \"say\": \"It grows angry!\" }, { \"stat\": \"atk\", \"mul\": 1.3 }, "
            "{ \"anim\": \"special\" } ] },\n  { \"on\": \"hpBelow\", \"value\": 20, \"do\": [ { \"transformInto\": \"slime\", \"hp\": \"keepShare\" } ] }\n]\n"));
    });
    connect(l_pFire, &QPushButton::clicked, this, [this] { m_fnFire(m_pList->currentRow()); });
}

void cEventsTab::f_Show() {
    const ojson l_jM = m_oData.f_Monster(m_oData.m_oMonster);
    m_pMonster->setText(tr("<b>%1</b>'s events (enemies.json \"events\")").arg(m_oData.m_oMonster));
    const ojson l_jEv = l_jM.value("events", ojson::array());
    m_pText->setPlainText(l_jEv.empty() ? QStringLiteral("[]") : f_Qs(l_jEv.dump(2)));
    m_pList->clear();
    for (const auto& l_jE : l_jEv) {
        QString l_oLine = f_Qs(l_jE.value("on", std::string()));
        if (l_jE.contains("value")) l_oLine += QStringLiteral(" ") + f_Qs(l_jE["value"].dump());
        l_oLine += QStringLiteral("  →  ") + f_Qs(l_jE.value("do", ojson::array()).dump());
        m_pList->addItem(l_oLine);
    }
}

void cEventsTab::f_Apply() {
    if (m_oData.m_oMonster.isEmpty()) return;
    ojson l_jEv;
    if (!f_Parse(m_pText->toPlainText(), l_jEv) || !l_jEv.is_array()) {
        m_oHooks.m_fnWarn(tr("Events"), tr("The events are not a JSON list: [ { \"on\": ..., \"do\": [ ... ] }, ... ]"));
        return;
    }
    for (const auto& l_jE : l_jEv)
        if (!l_jE.is_object() || !l_jE.contains("on") || !l_jE.contains("do")) {
            m_oHooks.m_fnWarn(tr("Events"), tr("Each event needs \"on\" and \"do\": %1").arg(f_Qs(l_jE.dump())));
            return;
        }
    ojson& l_jM = m_oData.m_jEnemies[f_Ss(m_oData.m_oMonster)];
    if (l_jEv.empty()) l_jM.erase("events"); else l_jM["events"] = l_jEv;
    m_oData.m_bMonstersDirty = true;
    m_fnEdited();
    f_Show();
    m_oHooks.m_fnSay(tr("Events kept for %1 (▶ Battle uses them; Save monsters writes them)").arg(m_oData.m_oMonster));
}

}  // namespace bed
