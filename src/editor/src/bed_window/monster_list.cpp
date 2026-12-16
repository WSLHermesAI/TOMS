// monster_list.cpp -- see monster_list.h.
#include "monster_list.h"
#include "battle_party.h"   // toms::g_iMaxFoes
#include "bed_text.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

namespace bed {

namespace {
QString f_NameOf(const ojson& l_jM) {
    if (l_jM.contains("name") && l_jM["name"].is_object()) return f_Qs(l_jM["name"].value("en", l_jM["name"].value("zh_TW", std::string())));
    return QString();
}
}  // namespace

cMonsterList::cMonsterList(cBattleData& l_oData, const sHooks& l_oHooks, QWidget* l_pParent)
    : QWidget(l_pParent), m_oData(l_oData), m_oHooks(l_oHooks) {
    auto* l_pV = new QVBoxLayout(this);
    l_pV->setContentsMargins(0, 0, 0, 0);
    auto* l_pTitle = new QLabel(tr("<b>MONSTERS</b>"));
    m_pInBattleLabel = new QLabel();
    m_pSearch = new QLineEdit();
    m_pSearch->setPlaceholderText(tr("search…"));
    m_pMonsters = new QListWidget();
    m_pMonsters->setToolTip(tr("Tick + Battle for the monsters in the test battle (up to three, in the order ticked)."));
    l_pV->addWidget(l_pTitle);
    l_pV->addWidget(m_pInBattleLabel);
    l_pV->addWidget(m_pSearch);
    l_pV->addWidget(m_pMonsters, 1);
    auto* l_pRow = new QHBoxLayout();
    auto* l_pAdd = new QPushButton(tr("New"));
    auto* l_pDup = new QPushButton(tr("Duplicate"));
    auto* l_pDel = new QPushButton(tr("Delete"));
    l_pRow->addWidget(l_pAdd);
    l_pRow->addWidget(l_pDup);
    l_pRow->addWidget(l_pDel);
    l_pV->addLayout(l_pRow);
    auto* l_pAgain = new QPushButton(tr("+ Again"));
    l_pAgain->setToolTip(tr("The selected monster once more in the battle (e.g. three bats)."));
    l_pV->addWidget(l_pAgain);
    connect(l_pAgain, &QPushButton::clicked, this, [this] { if (!m_oData.m_oMonster.isEmpty()) f_AddToBattle(m_oData.m_oMonster); });
    auto* l_pRow2 = new QHBoxLayout();
    auto* l_pSave = new QPushButton(tr("Save monsters"));
    auto* l_pRevert = new QPushButton(tr("Revert"));
    l_pRow2->addWidget(l_pSave);
    l_pRow2->addWidget(l_pRevert);
    l_pV->addLayout(l_pRow2);

    connect(m_pSearch, &QLineEdit::textChanged, this, [this](const QString& l_oT) {
        for (int l_iI = 0; l_iI < m_pMonsters->count(); l_iI++) {
            QListWidgetItem* l_pIt = m_pMonsters->item(l_iI);
            l_pIt->setHidden(!l_oT.isEmpty() && !l_pIt->text().contains(l_oT, Qt::CaseInsensitive));
        }
    });
    connect(m_pMonsters, &QListWidget::currentItemChanged, this, [this](QListWidgetItem* l_pIt) {
        if (l_pIt) m_fnPicked(l_pIt->data(Qt::UserRole).toString());
    });
    connect(m_pMonsters, &QListWidget::itemChanged, this, &cMonsterList::f_Ticked);
    connect(l_pAdd, &QPushButton::clicked, this, &cMonsterList::f_New);
    connect(l_pDup, &QPushButton::clicked, this, &cMonsterList::f_Duplicate);
    connect(l_pDel, &QPushButton::clicked, this, &cMonsterList::f_Delete);
    connect(l_pSave, &QPushButton::clicked, this, [this] { m_oData.f_SaveMonsters(); });
    connect(l_pRevert, &QPushButton::clicked, this, &cMonsterList::f_Revert);
}

void cMonsterList::f_Ticked(QListWidgetItem* l_pIt) {
    if (m_bFilling) return;
    const QString l_oId = l_pIt->data(Qt::UserRole).toString();
    const bool l_bOn = l_pIt->checkState() == Qt::Checked;
    if (l_bOn != m_oInBattle.contains(l_oId) && !f_SetInBattle(l_oId, l_bOn)) {
        m_bFilling = true;
        l_pIt->setCheckState(Qt::Unchecked);
        m_bFilling = false;
    }
}

void cMonsterList::f_New() {
    const QString l_oId = QInputDialog::getText(this, tr("New monster"), tr("Its id (enemies.json key, e.g. slime_red):")).trimmed();
    if (l_oId.isEmpty()) return;
    if (m_oData.m_jEnemies.contains(f_Ss(l_oId))) { m_oHooks.m_fnWarn(tr("New monster"), tr("\"%1\" is already there.").arg(l_oId)); return; }
    ojson l_jM = ojson::object();
    ojson l_jName = ojson::object();
    l_jName["en"] = f_Ss(l_oId);
    l_jM["name"] = l_jName;
    l_jM["sprite"] = f_Ss(l_oId) + ".png";
    l_jM["hp"] = 20; l_jM["atk"] = 8; l_jM["def"] = 2; l_jM["exp"] = 5; l_jM["weaponExp"] = 1; l_jM["gold"] = 3;
    m_oData.m_jEnemies[f_Ss(l_oId)] = l_jM;
    m_oData.m_bMonstersDirty = true;
    f_Fill();
    f_Select(l_oId);
}

void cMonsterList::f_Duplicate() {
    if (m_oData.m_oMonster.isEmpty()) return;
    const QString l_oId = QInputDialog::getText(this, tr("Duplicate"), tr("The copy's id:"), QLineEdit::Normal,
                                             m_oData.m_oMonster + QStringLiteral("_2")).trimmed();
    if (l_oId.isEmpty() || m_oData.m_jEnemies.contains(f_Ss(l_oId))) return;
    m_oData.m_jEnemies[f_Ss(l_oId)] = m_oData.m_jEnemies[f_Ss(m_oData.m_oMonster)];
    m_oData.m_bMonstersDirty = true;
    f_Fill();
    f_Select(l_oId);
}

void cMonsterList::f_Delete() {
    if (m_oData.m_oMonster.isEmpty()) return;
    // which floors place it (data/stages/*.json name "monster:<id>")
    QStringList l_oFloors;
    QDirIterator l_oIt(QDir(m_oData.f_Dir()).filePath(QStringLiteral("stages")), {QStringLiteral("*.json")}, QDir::Files);
    while (l_oIt.hasNext()) {
        const QString l_oF = l_oIt.next();
        if (f_ReadText(l_oF).contains(QStringLiteral("\"monster:%1\"").arg(m_oData.m_oMonster))) l_oFloors << QFileInfo(l_oF).baseName();
    }
    QString l_oText = tr("Delete \"%1\" from enemies.json (when saved)?").arg(m_oData.m_oMonster);
    if (!l_oFloors.isEmpty()) l_oText += tr("\n\nThese floors place it: %1").arg(l_oFloors.join(QStringLiteral(", ")));
    if (!m_oHooks.m_fnAsk(tr("Delete"), l_oText)) return;
    f_SetInBattle(m_oData.m_oMonster, false);
    m_oData.m_jEnemies.erase(f_Ss(m_oData.m_oMonster));
    m_oData.m_bMonstersDirty = true;
    m_oData.m_oMonster.clear();
    f_Fill();
}

void cMonsterList::f_Revert() {
    if (m_oData.m_bMonstersDirty && !m_oHooks.m_fnAsk(tr("Revert"), tr("Drop the monster changes not saved?"))) return;
    m_oData.f_Load();
    f_Fill();
    m_fnPicked(m_oData.m_oMonster);
}

void cMonsterList::f_Fill() {
    m_bFilling = true;
    m_pMonsters->clear();
    for (auto l_oIt = m_oData.m_jEnemies.begin(); l_oIt != m_oData.m_jEnemies.end(); ++l_oIt) {
        if (l_oIt.key().empty() || l_oIt.key()[0] == '_' || !l_oIt.value().is_object()) continue;
        const QString l_oId = f_Qs(l_oIt.key());
        QString l_oLabel = l_oId;
        const QString l_oName = f_NameOf(l_oIt.value());
        if (!l_oName.isEmpty() && l_oName != l_oId) l_oLabel += QStringLiteral("  ·  ") + l_oName;
        if (l_oIt.value().value("boss", false)) l_oLabel = QStringLiteral("★ ") + l_oLabel;
        if (l_oIt.value().value("draft", false)) l_oLabel += tr("  (draft)");
        auto* l_pItem = new QListWidgetItem(l_oLabel, m_pMonsters);
        l_pItem->setData(Qt::UserRole, l_oId);
        l_pItem->setFlags(l_pItem->flags() | Qt::ItemIsUserCheckable);
        l_pItem->setCheckState(m_oInBattle.contains(l_oId) ? Qt::Checked : Qt::Unchecked);
    }
    m_bFilling = false;
    for (int l_iI = 0; l_iI < m_pMonsters->count(); l_iI++)
        if (m_pMonsters->item(l_iI)->data(Qt::UserRole).toString() == m_oData.m_oMonster) m_pMonsters->setCurrentRow(l_iI);
    f_UpdateLabel();
}

void cMonsterList::f_PickFirst() {
    if (m_pMonsters->count() == 0) return;
    m_pMonsters->setCurrentRow(0);
    f_SetInBattle(m_pMonsters->item(0)->data(Qt::UserRole).toString(), true);
}

int cMonsterList::f_Count() const { return m_pMonsters->count(); }

void cMonsterList::f_SetTick(const QString& l_oId, bool l_bOn) {
    m_bFilling = true;
    for (int l_iI = 0; l_iI < m_pMonsters->count(); l_iI++) {
        QListWidgetItem* l_pIt = m_pMonsters->item(l_iI);
        if (l_pIt->data(Qt::UserRole).toString() == l_oId) l_pIt->setCheckState(l_bOn ? Qt::Checked : Qt::Unchecked);
    }
    m_bFilling = false;
}

bool cMonsterList::f_SetInBattle(const QString& l_oId, bool l_bOn) {
    if (l_bOn) {
        if (m_oInBattle.contains(l_oId)) return true;
        return f_AddToBattle(l_oId);
    }
    m_oInBattle.removeAll(l_oId);
    f_SetTick(l_oId, false);
    f_UpdateLabel();
    return true;
}

bool cMonsterList::f_AddToBattle(const QString& l_oId) {
    if (m_oInBattle.size() >= toms::g_iMaxFoes) { m_oHooks.m_fnSay(tr("A battle has up to four monsters.")); return false; }
    if (!m_oData.m_jEnemies.contains(f_Ss(l_oId))) return false;
    m_oInBattle << l_oId;
    f_SetTick(l_oId, true);
    f_UpdateLabel();
    return true;
}

void cMonsterList::f_UpdateLabel() {
    m_pInBattleLabel->setText(tr("IN BATTLE: %1  %2").arg(m_oInBattle.size()).arg(m_oInBattle.join(QStringLiteral(" + "))));
}

bool cMonsterList::f_Select(const QString& l_oId) {
    for (int l_iI = 0; l_iI < m_pMonsters->count(); l_iI++)
        if (m_pMonsters->item(l_iI)->data(Qt::UserRole).toString() == l_oId) { m_pMonsters->setCurrentRow(l_iI); return true; }
    return false;
}

}  // namespace bed
