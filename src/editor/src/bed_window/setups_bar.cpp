// setups_bar.cpp -- see setups_bar.h.
#include "setups_bar.h"
#include "bed_text.h"

#include <QComboBox>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>

#include <string>

namespace bed {

cSetupsBar::cSetupsBar(const QString& l_oSetupsDir, const sHooks& l_oHooks, QWidget* l_pParent)
    : QWidget(l_pParent), m_oDir(l_oSetupsDir), m_oHooks(l_oHooks) {
    auto* l_pH = new QHBoxLayout(this);
    l_pH->setContentsMargins(0, 0, 0, 0);
    l_pH->addWidget(new QLabel(tr("<b>TEST SETUPS</b> (tools/battle_editor/setups: editor files, not tests)")));
    m_pSetups = new QComboBox();
    m_pSetups->setMinimumWidth(220);
    m_pFilter = new QLineEdit();
    m_pFilter->setPlaceholderText(tr("Filter: name, weapon, monster… (e.g. memory)"));
    m_pFilter->setClearButtonEnabled(true);
    m_pFilter->setMinimumWidth(240);
    m_pFilter->setToolTip(tr("Every word typed must be in the setup's name, weapon, monsters or pace (any case). Enter loads the first one."));
    m_pCount = new QLabel();
    auto* l_pLoad = new QPushButton(tr("Load"));
    auto* l_pSave = new QPushButton(tr("+ Save current as…"));
    l_pH->addWidget(m_pFilter);
    l_pH->addWidget(m_pSetups);
    l_pH->addWidget(m_pCount);
    l_pH->addWidget(l_pLoad);
    l_pH->addWidget(l_pSave);
    l_pH->addStretch(1);
    connect(l_pLoad, &QPushButton::clicked, this, [this] { if (m_pSetups->count() && f_Load(m_pSetups->currentText())) m_fnStart(); });
    connect(m_pFilter, &QLineEdit::textChanged, this, [this] { f_Fill(); });
    connect(m_pFilter, &QLineEdit::returnPressed, l_pLoad, &QPushButton::click);
    connect(l_pSave, &QPushButton::clicked, this, [this] {
        const QString l_oName = QInputDialog::getText(this, tr("Save the setup"), tr("Its name (e.g. 3 bats Lv5 sword):"),
                                                   QLineEdit::Normal, m_pSetups->currentText()).trimmed();
        if (!l_oName.isEmpty()) f_SaveAs(l_oName);
    });
}

QString cSetupsBar::f_Name() const { return m_pSetups->currentText(); }

void cSetupsBar::f_Fill() {
    const QString l_oKeep = m_pSetups->currentText();
    m_pSetups->clear();
    const std::string l_strFilter = f_Ss(m_pFilter->text());
    int l_iAll = 0;
    for (const QFileInfo& l_oF : QDir(m_oDir).entryInfoList({QStringLiteral("*.json")}, QDir::Files, QDir::Name)) {
        ++l_iAll;
        const std::string l_strName = f_Ss(l_oF.completeBaseName());
        std::string l_strText = l_strName;
        ojson l_jJ;
        sSetup l_oS;
        if (!l_strFilter.empty() && f_Parse(f_ReadText(l_oF.filePath()), l_jJ) && f_SetupFromScenario(l_jJ, l_oS))
            l_strText = f_SetupSearchText(l_strName, l_oS);
        if (f_FilterMatches(l_strText, l_strFilter)) m_pSetups->addItem(l_oF.completeBaseName());
    }
    const int l_iI = m_pSetups->findText(l_oKeep);
    if (l_iI >= 0) m_pSetups->setCurrentIndex(l_iI);
    m_pCount->setText(l_strFilter.empty() ? tr("%1 setups").arg(l_iAll) : tr("%1 of %2").arg(m_pSetups->count()).arg(l_iAll));
}

void cSetupsBar::f_SetFilter(const QString& l_oText) {
    m_pFilter->setText(l_oText);   // textChanged refills the list
}

QStringList cSetupsBar::f_Names() const {
    QStringList l_oNames;
    for (int l_iI = 0; l_iI < m_pSetups->count(); ++l_iI) l_oNames << m_pSetups->itemText(l_iI);
    return l_oNames;
}

bool cSetupsBar::f_SaveAs(const QString& l_oName) {
    QString l_oFile = l_oName;
    l_oFile.replace(QRegularExpression(QStringLiteral("[\\\\/:*?\"<>|]")), QStringLiteral("_"));
    sSetup l_oS = m_fnCurrent();
    l_oS.m_strName = f_Ss(l_oName);
    const QString l_oPath = QDir(m_oDir).filePath(l_oFile + QStringLiteral(".json"));
    if (!f_WriteText(l_oPath, f_Qs(f_SetupToScenario(l_oS).dump(2) + "\n"))) { m_oHooks.m_fnWarn(tr("Setup"), tr("Could not write %1").arg(l_oPath)); return false; }
    f_Fill();
    m_fnSaved();
    m_pSetups->setCurrentIndex(m_pSetups->findText(l_oFile));
    m_oHooks.m_fnSay(tr("Saved the setup %1").arg(l_oPath));
    return true;
}

bool cSetupsBar::f_Load(const QString& l_oName) {
    ojson l_jJ;
    sSetup l_oS;
    const QString l_oPath = QDir(m_oDir).filePath(l_oName + QStringLiteral(".json"));
    if (!f_Parse(f_ReadText(l_oPath), l_jJ) || !f_SetupFromScenario(l_jJ, l_oS)) {
        m_oHooks.m_fnWarn(tr("Setup"), tr("%1 is not a battle editor setup.").arg(l_oPath));
        return false;
    }
    m_fnApply(l_oS);
    m_oHooks.m_fnSay(tr("Loaded the setup %1").arg(l_oName));
    return true;
}

}  // namespace bed
