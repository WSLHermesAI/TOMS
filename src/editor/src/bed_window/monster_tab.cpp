// monster_tab.cpp -- see monster_tab.h.
#include "monster_tab.h"
#include "battle_party.h"   // toms::sBattleEvent
#include "bed_text.h"

#include <QCheckBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>

#include <algorithm>

namespace bed {

cMonsterTab::cMonsterTab(cBattleData& l_oData, QWidget* l_pParent) : QWidget(l_pParent), m_oData(l_oData) {
    auto* l_pF = new QFormLayout(this);
    m_pId = new QLabel();
    m_pNameEn = new QLineEdit();
    m_pNameZh = new QLineEdit();
    m_pSprite = new QLineEdit();
    m_pLook = new QLineEdit();
    m_pLook->setToolTip(tr("Its status map in data/looks.json (empty: \"monster\")."));
    m_pMoves = new QLineEdit();
    m_pMoves->setToolTip(tr("What it may do next (data/moves.json), e.g. \"strike, heavy:2, guard\" (id:weight). "
                           "Empty: a plain strike."));
    m_pParty = new QLineEdit();
    m_pParty->setToolTip(tr("Monsters that fight beside it when met on a floor, e.g. \"bat, bat\" (up to two)."));
    m_pBoss = new QCheckBox(tr("boss"));
    l_pF->addRow(tr("id"), m_pId);
    l_pF->addRow(tr("name (en)"), m_pNameEn);
    l_pF->addRow(tr("name (zh_TW)"), m_pNameZh);
    l_pF->addRow(tr("sprite"), m_pSprite);
    struct sN { const char* m_pszKey; const char* m_pszLabel; int m_iMax; };
    for (const sN& l_oN : {sN{"hp", "HP", 99999}, sN{"atk", "ATK", 9999}, sN{"def", "DEF", 9999},
                       sN{"atk_interval_ms", "attack interval (ms)", 60000}, sN{"break", "break points (0: battle.json)", 999},
                       sN{"exp", "EXP", 99999}, sN{"weaponExp", "weapon EXP", 9999}, sN{"gold", "gold", 99999}}) {
        auto* l_pSb = new QSpinBox();
        l_pSb->setRange(0, l_oN.m_iMax);
        m_mapNumbers[QString::fromLatin1(l_oN.m_pszKey)] = l_pSb;
        l_pF->addRow(tr(l_oN.m_pszLabel), l_pSb);
        connect(l_pSb, qOverload<int>(&QSpinBox::valueChanged), this, [this] { f_Edited(); });
    }
    l_pF->addRow(tr("moves"), m_pMoves);
    l_pF->addRow(tr("look"), m_pLook);
    l_pF->addRow(tr("party"), m_pParty);
    l_pF->addRow(QString(), m_pBoss);
    m_pReadout = new QLabel();
    m_pReadout->setWordWrap(true);
    m_pReadout->setStyleSheet(QStringLiteral("color: #555;"));
    l_pF->addRow(tr("last battle"), m_pReadout);
    for (QLineEdit* l_pE : {m_pNameEn, m_pNameZh, m_pSprite, m_pLook, m_pMoves, m_pParty})
        connect(l_pE, &QLineEdit::textEdited, this, [this] { f_Edited(); });
    connect(m_pBoss, &QCheckBox::toggled, this, [this] { f_Edited(); });
}

void cMonsterTab::f_Show(const QString& l_oId) {
    m_oData.m_oMonster = l_oId;
    m_bFilling = true;
    const bool l_bHas = m_oData.f_HasMonster(l_oId);
    const ojson l_jM = m_oData.f_Monster(l_oId);
    m_pId->setText(l_oId);
    m_pNameEn->setText(l_bHas && l_jM.contains("name") ? f_Qs(l_jM["name"].value("en", std::string())) : QString());
    m_pNameZh->setText(l_bHas && l_jM.contains("name") ? f_Qs(l_jM["name"].value("zh_TW", std::string())) : QString());
    m_pSprite->setText(f_Qs(l_jM.value("sprite", std::string())));
    for (auto l_oIt = m_mapNumbers.begin(); l_oIt != m_mapNumbers.end(); ++l_oIt)
        l_oIt.value()->setValue(l_jM.value(f_Ss(l_oIt.key()), l_oIt.key() == QStringLiteral("atk_interval_ms") ? 4000 : 0));
    m_pMoves->setText(f_Qs(f_MovesToText(l_jM.value("moves", ojson::array()))));
    m_pLook->setText(f_Qs(l_jM.value("look", std::string())));
    m_pParty->setText(f_Qs(f_IdsToText(l_jM.value("party", ojson::array()))));
    m_pBoss->setChecked(l_jM.value("boss", false));
    m_bFilling = false;
}

void cMonsterTab::f_SetNumber(const QString& l_oKey, int l_iValue) {
    if (QSpinBox* l_pSb = m_mapNumbers.value(l_oKey)) l_pSb->setValue(l_iValue);
}

void cMonsterTab::f_Edited() {
    if (m_bFilling || !m_oData.f_HasMonster(m_oData.m_oMonster)) return;
    ojson& l_jM = m_oData.m_jEnemies[f_Ss(m_oData.m_oMonster)];
    if (!l_jM.contains("name") || !l_jM["name"].is_object()) l_jM["name"] = ojson::object();
    l_jM["name"]["en"] = f_Ss(m_pNameEn->text());
    if (!m_pNameZh->text().isEmpty()) l_jM["name"]["zh_TW"] = f_Ss(m_pNameZh->text());
    l_jM["sprite"] = f_Ss(m_pSprite->text());
    for (auto l_oIt = m_mapNumbers.begin(); l_oIt != m_mapNumbers.end(); ++l_oIt) {
        const std::string l_strK = f_Ss(l_oIt.key());
        const int l_iV = l_oIt.value()->value();
        const bool l_bOptional = l_strK == "atk_interval_ms" || l_strK == "break";   // left out when it is the default
        if (l_bOptional && (l_iV == 0 || (l_strK == "atk_interval_ms" && l_iV == 4000) )) l_jM.erase(l_strK);
        else l_jM[l_strK] = l_iV;
    }
    auto l_fnSetOrErase = [&l_jM](const char* l_pszK, const ojson& l_jV) { if (l_jV.empty()) l_jM.erase(l_pszK); else l_jM[l_pszK] = l_jV; };
    l_fnSetOrErase("moves", f_MovesFromText(f_Ss(m_pMoves->text())));
    l_fnSetOrErase("party", f_IdsFromText(f_Ss(m_pParty->text())));
    if (m_pLook->text().trimmed().isEmpty()) l_jM.erase("look"); else l_jM["look"] = f_Ss(m_pLook->text().trimmed());
    if (m_pBoss->isChecked()) l_jM["boss"] = true; else l_jM.erase("boss");
    m_oData.m_bMonstersDirty = true;
    m_fnEdited();
}

// The last battle's numbers from its log: how hard the monsters are for this player (13 §4.1's readout).
void cMonsterTab::f_ShowBattle(const std::vector<toms::sBattleEvent>& l_vEv) {
    int l_iDealt = 0, l_iDealtN = 0, l_iTaken = 0, l_iTakenN = 0, l_iEndMs = 0;
    for (const toms::sBattleEvent& l_oE : l_vEv) {
        if (l_oE.m_strType == "hit" && l_oE.m_iWho < 0) { l_iDealt += l_oE.m_iValue; l_iDealtN++; }
        if (l_oE.m_strType == "hit" && l_oE.m_iWho >= 0) { l_iTaken += l_oE.m_iValue; l_iTakenN++; }
        l_iEndMs = std::max(l_iEndMs, l_oE.m_iMs);
    }
    if (l_vEv.empty()) { m_pReadout->setText(tr("(no battle yet)")); return; }
    m_pReadout->setText(tr("you hit %1 times, %2 on average; the monsters hit %3 times, %4 on average; %5 s")
                          .arg(l_iDealtN).arg(l_iDealtN ? l_iDealt / l_iDealtN : 0).arg(l_iTakenN).arg(l_iTakenN ? l_iTaken / l_iTakenN : 0)
                          .arg(l_iEndMs / 1000.0, 0, 'f', 1));
}

}  // namespace bed
