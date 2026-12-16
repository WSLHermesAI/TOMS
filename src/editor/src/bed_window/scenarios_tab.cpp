// scenarios_tab.cpp -- see scenarios_tab.h.
#include "scenarios_tab.h"
#include "bed_text.h"

#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>

#include <string>

namespace bed {

namespace {
QString f_PathOf(const QTreeWidgetItem* l_pIt) { return l_pIt ? l_pIt->data(0, Qt::UserRole).toString() : QString(); }
}  // namespace

cScenariosTab::cScenariosTab(const QString& l_oRoot, const QString& l_oSetupsDir, QWidget* l_pParent)
    : QWidget(l_pParent), m_oRoot(l_oRoot), m_oSetupsDir(l_oSetupsDir) {
    auto* l_pV = new QVBoxLayout(this);
    auto* l_pNote = new QLabel(tr("The test setups (free play: tools/battle_editor/setups) and every test scenario of tests/scenarios "
                               "(docs/gameplay/08). Double-click one to play it in the game view; ▶ Battle goes back to the test battle."));
    l_pNote->setWordWrap(true);
    l_pV->addWidget(l_pNote);
    auto* l_pFind = new QHBoxLayout();
    m_pFilter = new QLineEdit();
    m_pFilter->setPlaceholderText(tr("Filter: name, weapon, monster, comment… (e.g. memory blade)"));
    m_pFilter->setClearButtonEnabled(true);
    m_pFilter->setToolTip(tr("Every word typed must be in the scenario's folder name, scene, comment, the hero's weapons "
                                    "or the monster (any case). Enter plays the first one shown."));
    m_pCount = new QLabel();
    l_pFind->addWidget(m_pFilter, 1);
    l_pFind->addWidget(m_pCount);
    l_pV->addLayout(l_pFind);
    m_pList = new QTreeWidget();
    m_pList->setColumnCount(2);
    m_pList->setHeaderLabels({tr("Scenario (double-click to play)"), tr("Scene")});
    m_pList->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_pList->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_pList->header()->setStretchLastSection(false);
    m_pList->setRootIsDecorated(true);
    m_pList->setContextMenuPolicy(Qt::CustomContextMenu);
    l_pV->addWidget(m_pList, 1);
    auto* l_pRow = new QHBoxLayout();
    auto* l_pPlay = new QPushButton(tr("Play"));
    auto* l_pReload = new QPushButton(tr("Reload the list"));
    auto* l_pOpen = new QPushButton(tr("Open scenario folder..."));
    l_pRow->addWidget(l_pPlay);
    l_pRow->addWidget(l_pReload);
    l_pRow->addWidget(l_pOpen);
    l_pRow->addStretch(1);
    l_pV->addLayout(l_pRow);
    f_Fill();
    connect(m_pList, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* l_pIt, int) { f_Play(l_pIt); });
    connect(l_pPlay, &QPushButton::clicked, this, [this] { f_Play(m_pList->currentItem()); });
    connect(l_pReload, &QPushButton::clicked, this, [this] { f_Fill(); });
    connect(m_pFilter, &QLineEdit::textChanged, this, [this] { f_ApplyFilter(); });
    connect(m_pFilter, &QLineEdit::returnPressed, this, &cScenariosTab::f_PlayFirstShown);
    connect(l_pOpen, &QPushButton::clicked, this, &cScenariosTab::f_OpenFolder);
    connect(m_pList, &QWidget::customContextMenuRequested, this, &cScenariosTab::f_Menu);
}

void cScenariosTab::f_Play(QTreeWidgetItem* l_pIt) {
    const QString l_oPath = f_PathOf(l_pIt);
    if (!l_oPath.isEmpty()) m_fnPlay(l_oPath);
}

void cScenariosTab::f_PlayFirstShown() {
    for (int l_iG = 0; l_iG < m_pList->topLevelItemCount(); l_iG++)
        for (int l_iC = 0; l_iC < m_pList->topLevelItem(l_iG)->childCount(); l_iC++) {
            QTreeWidgetItem* l_pIt = m_pList->topLevelItem(l_iG)->child(l_iC);
            if (l_pIt->isHidden()) continue;
            m_pList->setCurrentItem(l_pIt);
            m_fnPlay(f_PathOf(l_pIt));
            return;
        }
}

void cScenariosTab::f_OpenFolder() {
    const QString l_oDir = QFileDialog::getExistingDirectory(this, tr("A folder of scenario folders, or one scenario"), m_oRoot);
    if (l_oDir.isEmpty()) return;
    if (QFileInfo::exists(QDir(l_oDir).filePath(QStringLiteral("scenario.json")))) { m_fnPlay(l_oDir); return; }   // one scenario
    m_oExtraDir = l_oDir;
    f_Fill();
}

void cScenariosTab::f_Menu(const QPoint& l_oPos) {
    const QString l_oPath = f_PathOf(m_pList->itemAt(l_oPos));
    QMenu l_oM(this);
    if (!l_oPath.isEmpty()) {
        l_oM.addAction(tr("Play"), this, [this, l_oPath] { m_fnPlay(l_oPath); });
        const bool l_bFile = QFileInfo(l_oPath).isFile();   // a test setup: <name>.json itself
        l_oM.addAction(tr("Open its folder"), this, [l_oPath, l_bFile] {
            QDesktopServices::openUrl(QUrl::fromLocalFile(l_bFile ? QFileInfo(l_oPath).absolutePath() : l_oPath));
        });
        l_oM.addAction(l_bFile ? tr("Edit %1").arg(QFileInfo(l_oPath).fileName()) : tr("Edit scenario.json"), this, [l_oPath, l_bFile] {
            QDesktopServices::openUrl(QUrl::fromLocalFile(l_bFile ? l_oPath : QDir(l_oPath).filePath(QStringLiteral("scenario.json"))));
        });
        l_oM.addSeparator();
    }
    l_oM.addAction(tr("Reload the list"), this, [this] { f_Fill(); });
    l_oM.exec(m_pList->viewport()->mapToGlobal(l_oPos));
}

int cScenariosTab::f_Count() const {
    int l_iN = 0;
    for (int l_iG = 0; l_iG < m_pList->topLevelItemCount(); l_iG++) l_iN += m_pList->topLevelItem(l_iG)->childCount();
    return l_iN;
}

void cScenariosTab::f_Fill() {
    m_pList->clear();
    f_AddRoot(m_oSetupsDir, tr("test setups: play freely (tools/battle_editor/setups)"));
    f_AddRoot(m_oRoot, tr("tests/scenarios"));
    f_AddRoot(QDir(m_oRoot).filePath(QStringLiteral("_cloud")), tr("downloaded (_cloud)"));
    if (!m_oExtraDir.isEmpty()) f_AddRoot(m_oExtraDir, QFileInfo(m_oExtraDir).fileName());
    if (m_pList->topLevelItemCount() == 0) {
        auto* l_pNone = new QTreeWidgetItem(m_pList, {tr("No scenarios in %1").arg(QDir::toNativeSeparators(m_oRoot))});
        l_pNone->setFirstColumnSpanned(true);
        l_pNone->setFlags(Qt::NoItemFlags);
    }
    f_ApplyFilter();
}

// One group a folder: "_shared" and other folders starting with "_" hold shared files, not scenarios; "_cloud" (downloaded
// ones, docs/gameplay/09) is listed as a group of its own when it is there.
void cScenariosTab::f_AddRoot(const QString& l_oDir, const QString& l_oTitle) {
    const QDir l_oRoot(l_oDir);
    if (!l_oRoot.exists()) return;
    auto* l_pGroup = new QTreeWidgetItem(m_pList, {l_oTitle});
    l_pGroup->setToolTip(0, QDir::toNativeSeparators(l_oRoot.absolutePath()));
    l_pGroup->setFirstColumnSpanned(true);
    // a setups folder holds <name>.json files (each one a scenario); a scenarios folder holds <name>/scenario.json
    const bool l_bFiles = l_oDir == m_oSetupsDir;
    const QFileInfoList l_oEntries = l_bFiles ? l_oRoot.entryInfoList({QStringLiteral("*.json")}, QDir::Files, QDir::Name)
                                              : l_oRoot.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QFileInfo& l_oF : l_oEntries) f_AddRow(l_pGroup, l_oF.absoluteFilePath(), l_bFiles);
    l_pGroup->setExpanded(true);
    if (l_pGroup->childCount() == 0) delete l_pGroup;
}

// One row per scenario folder (a folder holding scenario.json) or setup: its name, its scene, and its _comment as the tooltip.
void cScenariosTab::f_AddRow(QTreeWidgetItem* l_pGroup, const QString& l_oPath, bool l_bFile) {
    const QFileInfo l_oF(l_oPath);
    const QString l_oFile = l_bFile ? l_oPath : QDir(l_oPath).filePath(QStringLiteral("scenario.json"));
    if (l_oF.fileName().startsWith(QLatin1Char('_')) || !QFileInfo::exists(l_oFile)) return;
    QFile l_oIn(l_oFile);
    QJsonObject l_oJ;
    if (l_oIn.open(QIODevice::ReadOnly)) l_oJ = QJsonDocument::fromJson(l_oIn.readAll()).object();
    const QString l_oName = l_bFile ? l_oF.completeBaseName() : l_oF.fileName();
    auto* l_pIt = new QTreeWidgetItem(l_pGroup, {l_oName, l_oJ.value(QStringLiteral("scene")).toString(QStringLiteral("stage"))});
    l_pIt->setData(0, Qt::UserRole, l_oPath);
    QString l_oTip = l_oJ.value(QStringLiteral("_comment")).toString();
    if (l_oJ.isEmpty()) l_oTip = tr("scenario.json cannot be read");
    l_pIt->setToolTip(0, l_oTip.isEmpty() ? QDir::toNativeSeparators(l_oPath) : l_oTip);
    l_pIt->setToolTip(1, l_pIt->toolTip(0));
    // what the filter looks in: the folder, its scene, its _comment, the hero's weapons ("memory_blade" and
    // "memory blade") and the monster
    QString l_oFind = l_oName + (l_bFile ? QStringLiteral(" setup ") : QStringLiteral(" ")) + QLatin1Char(' ') + l_pIt->text(1) + QLatin1Char(' ') + l_oJ.value(QStringLiteral("_comment")).toString();
    for (const QJsonValue& l_oE : l_oJ.value(QStringLiteral("player")).toObject().value(QStringLiteral("equip")).toArray())
        l_oFind += QLatin1Char(' ') + l_oE.toString() + QLatin1Char(' ') + QString(l_oE.toString()).replace(QLatin1Char('_'), QLatin1Char(' '));
    l_oFind += QLatin1Char(' ') + l_oJ.value(QStringLiteral("battle")).toObject().value(QStringLiteral("enemy")).toString();
    l_pIt->setData(0, Qt::UserRole + 1, l_oFind);
}

// Hides the rows the filter box does not match (every word, any case: f_FilterMatches); a group with none left hides too.
void cScenariosTab::f_ApplyFilter() {
    const std::string l_strFilter = f_Ss(m_pFilter->text());
    int l_iShown = 0, l_iAll = 0;
    for (int l_iG = 0; l_iG < m_pList->topLevelItemCount(); l_iG++) {
        QTreeWidgetItem* l_pGroup = m_pList->topLevelItem(l_iG);
        int l_iLeft = 0;
        for (int l_iC = 0; l_iC < l_pGroup->childCount(); l_iC++) {
            QTreeWidgetItem* l_pIt = l_pGroup->child(l_iC);
            const bool l_bOn = f_FilterMatches(f_Ss(l_pIt->data(0, Qt::UserRole + 1).toString()), l_strFilter);
            l_pIt->setHidden(!l_bOn);
            l_iLeft += l_bOn ? 1 : 0;
            l_iAll++;
        }
        l_pGroup->setHidden(l_pGroup->childCount() > 0 && l_iLeft == 0);
        l_iShown += l_iLeft;
    }
    m_pCount->setText(l_strFilter.empty() ? tr("%1 scenarios").arg(l_iAll) : tr("%1 of %2").arg(l_iShown).arg(l_iAll));
}

void cScenariosTab::f_SetFilter(const QString& l_oText) {
    m_pFilter->setText(l_oText);   // textChanged applies it
}

QStringList cScenariosTab::f_Shown() const {
    QStringList l_oNames;
    for (int l_iG = 0; l_iG < m_pList->topLevelItemCount(); l_iG++)
        for (int l_iC = 0; l_iC < m_pList->topLevelItem(l_iG)->childCount(); l_iC++) {
            const QTreeWidgetItem* l_pIt = m_pList->topLevelItem(l_iG)->child(l_iC);
            if (!l_pIt->isHidden()) l_oNames << l_pIt->text(0);
        }
    return l_oNames;
}

}  // namespace bed
