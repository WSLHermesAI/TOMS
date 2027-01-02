// auto_play_steps.cpp -- the Auto-play tab's steps (auto_play_tab.h): what to do, how many, which player, start; the words
// that follow the choice, and the form of a player's settings.
#include "auto_play_tab.h"
#include "auto_pilot.h"   // toms::f_AutoProfileToJson
#include "bed_auto_parts.h"
#include "bed_perf_runs.h"
#include "bed_run_logs.h"
#include "field_keys.h"
#include "play_helpers.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QSplitter>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace bed {

void cAutoPlayTab::f_BuildWhat(QVBoxLayout* l_pStepsV) {
    const QString l_oNoteStyle = QStringLiteral("color: palette(mid); margin-left: 26px;");
    auto* l_pWhat = new QGroupBox(tr("1. What do you want to do?"));
    auto* l_pWhatV = new QVBoxLayout(l_pWhat);
    auto* l_pHelpRow = new QHBoxLayout();
    l_pHelpRow->addWidget(new QLabel(tr("Pick one; the steps below follow it.")));
    l_pHelpRow->addStretch(1);
    auto* l_pHelp = new QPushButton(tr("? How to use"));
    l_pHelp->setToolTip(tr("How to use auto-play, the runs and replays (a page in your browser)"));
    connect(l_pHelp, &QPushButton::clicked, this, &cAutoPlayTab::f_OpenHelp);
    l_pHelpRow->addWidget(l_pHelp);
    l_pWhatV->addLayout(l_pHelpRow);
    m_pModes = new QButtonGroup(this);
    const struct { int m_iMode; QString m_oTitle, m_oNote; } l_arrModes[] = {
        {g_iModeHere, tr("Watch one player play, here"),
         tr("A new game in the game view on the left, played by auto-play. Watch it, change its speed, stop it. Nothing is saved: "
            "use it to see how the player behaves.")},
        {g_iModeTakeTurns, tr("Take turns: auto-play, then you, then auto-play again"),
         tr("For testing by hand. Start: auto-play plays the game in the game view (a new game the first time), fast if you like. "
            "Stop: it stops at once and the hero is yours (the keys go to the game view). Start again: auto-play goes on from "
            "where you are. Nothing is recorded or saved.")},
        {g_iModeHidden, tr("Measure: many runs, hidden (fastest)"),
         tr("Several games at once, each a different seed, nothing drawn (about 10-20 s a climb). Each is saved in the results below, "
            "with its numbers and a replay.")},
        {g_iModeShown, tr("Watch many runs, each in its own window"),
         tr("The same as Measure, but each game plays in its own window, silent, and closes at its end. Slower; saved the same way.")},
        {g_iModeEvery, tr("Compare every ready-made player, once each"),
         tr("One hidden run of each player in data/autoplay.json (beginner to master). Saved; then tick them in the results and "
            "Compare.")}};
    for (const auto& l_oM : l_arrModes) {
        auto* l_pR = new QRadioButton(l_oM.m_oTitle);
        QFont l_oBold = l_pR->font();
        l_oBold.setBold(true);
        l_pR->setFont(l_oBold);
        m_pModes->addButton(l_pR, l_oM.m_iMode);
        l_pWhatV->addWidget(l_pR);
        auto* l_pNote = new QLabel(l_oM.m_oNote);
        l_pNote->setWordWrap(true);
        l_pNote->setStyleSheet(l_oNoteStyle);
        l_pWhatV->addWidget(l_pNote);
    }
    m_pModes->button(g_iModeHidden)->setChecked(true);
    l_pStepsV->addWidget(l_pWhat);
}

void cAutoPlayTab::f_BuildHow(QVBoxLayout* l_pStepsV) {
    m_pHow = new QGroupBox();
    auto* l_pHowV = new QVBoxLayout(m_pHow);
    auto* l_pHowRow = new QHBoxLayout();
    m_pRuns = new QSpinBox();
    m_pRuns->setObjectName(QStringLiteral("autoRuns"));
    m_pRuns->setRange(1, 20);
    m_pRuns->setValue(3);
    m_pRunsLabel = new QLabel(tr("Runs:"));
    m_pHereSpeed = new QComboBox();
    for (float l_fS : toms::cAutoPanel::f_Speeds()) m_pHereSpeed->addItem(QStringLiteral("x%1").arg((double)l_fS), (double)l_fS);
    m_pHereSpeed->setCurrentIndex(std::max(0, m_pHereSpeed->findData(1.0)));
    m_pSpeedLabel = new QLabel(tr("Game speed:"));
    l_pHowRow->addWidget(m_pRunsLabel);
    l_pHowRow->addWidget(m_pRuns);
    l_pHowRow->addWidget(m_pSpeedLabel);
    l_pHowRow->addWidget(m_pHereSpeed);
    l_pHowRow->addStretch(1);
    l_pHowV->addLayout(l_pHowRow);
    // a quick check (docs/gameplay/34 §3.7): it stops, done, once the game sets this run flag
    auto* l_pTargetRow = new QHBoxLayout();
    m_pTargetLabel = new QLabel(tr("Stop when:"));
    m_pTarget = new QComboBox();
    m_pTarget->setObjectName(QStringLiteral("autoTarget"));
    m_pTarget->setEditable(true);
    m_pTarget->setMinimumContentsLength(28);
    m_pTarget->addItem(QString());
    m_pTarget->lineEdit()->setPlaceholderText(tr("(no target: it plays until it stops by itself)"));
    m_pTarget->setToolTip(tr("A run flag: chest.revealed.<id> (the chest appeared), chest.opened.<id> (it was opened), event_<id>, ..."));
    m_pChestKeys = new QCheckBox(tr("give chest keys"));
    m_pChestKeys->setToolTip(tr("Each chest's key at the start, so it opens every chest it is shown"));
    l_pTargetRow->addWidget(m_pTargetLabel);
    l_pTargetRow->addWidget(m_pTarget, 1);
    l_pTargetRow->addWidget(m_pChestKeys);
    l_pHowV->addLayout(l_pTargetRow);
    m_pHowNote = new QLabel();
    m_pHowNote->setWordWrap(true);
    l_pHowV->addWidget(m_pHowNote);
    m_pPerf = new cPerfRuns(QDir::cleanPath(QDir(m_oDataDir).filePath(QStringLiteral("../../tools/balance/make_perf_report.py"))));   // name-ok (the tool)
    connect(m_pPerf, &cPerfRuns::f_Changed, this, &cAutoPlayTab::f_UpdateSteps);
    connect(m_pPerf, &cPerfRuns::f_Done, this, &cAutoPlayTab::f_ShowPage);
    l_pHowV->addWidget(m_pPerf);
    l_pStepsV->addWidget(m_pHow);
}

// one a run
void cAutoPlayTab::f_BuildWho(QVBoxLayout* l_pStepsV) {
    m_pWho = new QGroupBox();
    auto* l_pWhoV = new QVBoxLayout(m_pWho);
    m_pPreset = new QComboBox();
    auto* l_pFirstRow = new QHBoxLayout();
    m_pFirstLabel = new QLabel(tr("Run %1:").arg(1));
    l_pFirstRow->addWidget(m_pFirstLabel);
    l_pFirstRow->addWidget(m_pPreset, 1);
    l_pWhoV->addLayout(l_pFirstRow);
    m_pPresetNote = new QLabel();
    m_pPresetNote->setWordWrap(true);
    l_pWhoV->addWidget(m_pPresetNote);
    m_pEdit = new QPushButton(tr("Change this player's settings..."));
    m_pEdit->setCheckable(true);
    l_pWhoV->addWidget(m_pEdit, 0, Qt::AlignLeft);
    auto* l_pFormW = new QWidget();
    m_pForm = new QFormLayout(l_pFormW);
    m_pFormBox = new QWidget();
    auto* l_pFormBoxV = new QVBoxLayout(m_pFormBox);
    l_pFormBoxV->setContentsMargins(0, 0, 0, 0);
    auto* l_pFormNote = new QLabel(tr("Used for the next start only: data/autoplay.json is not changed. What each setting means: ? How to use."));
    l_pFormNote->setWordWrap(true);
    l_pFormBoxV->addWidget(l_pFormNote);
    auto* l_pScroll = new QScrollArea();
    l_pScroll->setWidgetResizable(true);
    l_pScroll->setWidget(l_pFormW);
    l_pScroll->setMinimumHeight(240);
    l_pFormBoxV->addWidget(l_pScroll);
    m_pFormBox->setVisible(false);
    l_pWhoV->addWidget(m_pFormBox);
    m_pRunPlayers = new cRunPlayers();   // run 2, run 3, ...: as many as step 2's number
    l_pWhoV->addWidget(m_pRunPlayers);
    connect(m_pEdit, &QPushButton::toggled, this, [this](bool l_bOn) {
        m_pFormBox->setVisible(l_bOn);
        m_pEdit->setText(l_bOn ? tr("Hide the settings") : tr("Change this player's settings..."));
    });
    l_pStepsV->addWidget(m_pWho);
}

void cAutoPlayTab::f_BuildGo(QVBoxLayout* l_pStepsV) {
    m_pGo = new QGroupBox();
    auto* l_pGoV = new QVBoxLayout(m_pGo);
    auto* l_pGoRow = new QHBoxLayout();
    m_pStart = new QPushButton();
    m_pStart->setObjectName(QStringLiteral("autoStart"));
    m_pStart->setMinimumHeight(34);
    QFont l_oBig = m_pStart->font();
    l_oBig.setBold(true);
    m_pStart->setFont(l_oBig);
    m_pStop = new QPushButton();
    m_pStop->setMinimumHeight(34);
    m_pPause = new QPushButton(tr("❚❚ Pause"));
    m_pPause->setObjectName(QStringLiteral("autoPause"));
    m_pPause->setMinimumHeight(34);
    m_pPause->setToolTip(tr("The game waits where it is, then goes on (also the Pause key in the game view)"));
    l_pGoRow->addWidget(m_pStart, 1);
    l_pGoRow->addWidget(m_pPause);
    l_pGoRow->addWidget(m_pStop);
    l_pGoV->addLayout(l_pGoRow);
    m_pHere = new QLabel();
    m_pHere->setWordWrap(true);
    l_pGoV->addWidget(m_pHere);
    m_pLog = new QPlainTextEdit();
    m_pLog->setReadOnly(true);
    m_pLog->setMaximumBlockCount(400);
    m_pLog->setMinimumHeight(80);
    l_pGoV->addWidget(m_pLog, 1);
    m_pOff = new QLabel();
    m_pOff->setWordWrap(true);
    l_pGoV->addWidget(m_pOff);
    l_pStepsV->addWidget(m_pGo);
    l_pStepsV->addStretch(1);
}

void cAutoPlayTab::f_BuildRunLogs() {
    m_pLogsBox = new QGroupBox(tr("Runs of the last start: floors and monsters cleared"));
    auto* l_pLogsV = new QVBoxLayout(m_pLogsBox);
    m_pRunLogs = new cRunLogs();
    m_pRunLogs->f_LoadNames(m_oDataDir);
    l_pLogsV->addWidget(m_pRunLogs);
    m_pLogsBox->hide();
    m_pSplit->addWidget(m_pLogsBox);
}

void cAutoPlayTab::f_LoadPresets() {
    const QString l_oPath = QDir(m_oDataDir).filePath(QStringLiteral("autoplay.json"));
    QFile l_oF(l_oPath);
    nlohmann::json l_jAll = l_oF.open(QIODevice::ReadOnly) ? nlohmann::json::parse(l_oF.readAll().toStdString(), nullptr, false) : nlohmann::json();
    if (l_jAll.is_object()) {
        m_jDefaults = toms::f_AutoProfileToJson(toms::f_AutoProfileFromJson(l_jAll.value(toms::field::g_pszDefaults, nlohmann::json::object())));
        m_fOffscreenSpeed = l_jAll.value(toms::field::g_pszOffscreenSpeed, m_fOffscreenSpeed);
        if (l_jAll.contains(toms::field::g_pszProfiles) && l_jAll[toms::field::g_pszProfiles].is_array()) m_jPresets = l_jAll[toms::field::g_pszProfiles];
    }
    m_pPreset->addItem(tr("(the defaults)"));
    for (const auto& l_jP : m_jPresets) m_pPreset->addItem(f_Q(l_jP.value(toms::field::g_pszName, std::string("?"))));
    connect(m_pPreset, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int l_iAt) {
        f_ShowProfile(f_PresetJson(l_iAt));
        f_UpdateSteps();
    });
    QStringList l_oNames;
    for (int l_i = 0; l_i < m_pPreset->count(); l_i++) l_oNames << m_pPreset->itemText(l_i);
    m_pRunPlayers->f_SetNames(l_oNames);
    connect(m_pRunPlayers, &cRunPlayers::f_Changed, this, &cAutoPlayTab::f_UpdateSteps);
    m_pPreset->setCurrentIndex(std::min(3, (int)m_jPresets.size()));   // the average player first
    if (m_pPreset->currentIndex() == 0) f_ShowProfile(m_jDefaults);
}

nlohmann::json cAutoPlayTab::f_PresetJson(int l_iAt) const {
    if (l_iAt <= 0 || l_iAt > (int)m_jPresets.size()) return m_jDefaults;
    return toms::f_AutoProfileToJson(toms::f_AutoProfileFromJson(m_jPresets[(size_t)(l_iAt - 1)], toms::f_AutoProfileFromJson(m_jDefaults)));
}

// Each run's settings: run 1 (and "the same as run 1") as the form has them, another choice as it is ready-made; the
// seeds in a row from run 1's, so every run is its own game.
std::vector<nlohmann::json> cAutoPlayTab::f_RunProfiles() const {
    std::vector<nlohmann::json> l_vP;
    const nlohmann::json l_jFirst = f_ProfileJson();
    const uint32_t l_uSeed = l_jFirst.value(toms::field::g_pszSeed, 1u);
    for (int l_i = 0; l_i < m_pRuns->value(); l_i++) {
        const int l_iWho = m_pRunPlayers->f_Choice(l_i);
        nlohmann::json l_jP = l_iWho == cRunPlayers::g_iSameAsFirst ? l_jFirst : f_PresetJson(l_iWho);
        l_jP[toms::field::g_pszSeed] = l_uSeed + (uint32_t)l_i;
        l_vP.push_back(std::move(l_jP));
    }
    return l_vP;
}

bool cAutoPlayTab::f_SelectPreset(const QString& l_oName) {
    const int l_iAt = m_pPreset->findText(l_oName);
    if (l_iAt < 0) return false;
    m_pPreset->setCurrentIndex(l_iAt);
    return true;
}

// the form: one line a setting, its widget by its value's kind (a list or a table: its JSON)
void cAutoPlayTab::f_ShowProfile(const nlohmann::json& l_jP) {
    while (m_pForm->rowCount() > 0) m_pForm->removeRow(0);
    m_vFields.clear();
    m_jShown = l_jP;
    m_pTarget->setCurrentText(f_Q(l_jP.value(toms::field::g_pszUntil, std::string())));
    m_pChestKeys->setChecked(l_jP.value(toms::field::g_pszChestKeys, false));
    for (const auto& [l_strKey, l_jV] : l_jP.items()) {
        if (l_strKey == toms::field::g_pszUntil || l_strKey == toms::field::g_pszChestKeys) continue;   // (step 2)
        QWidget* l_pW = nullptr;
        if (l_jV.is_boolean()) { auto* l_pC = new QCheckBox(); l_pC->setChecked(l_jV.get<bool>()); l_pW = l_pC; }
        else if (l_jV.is_number_integer() || l_jV.is_number_unsigned()) { auto* l_pS = new QSpinBox(); l_pS->setRange(-1000000000, 1000000000); l_pS->setValue((int)l_jV.get<long long>()); l_pW = l_pS; }
        else if (l_jV.is_number()) { auto* l_pD = new QDoubleSpinBox(); l_pD->setRange(-1e9, 1e9); l_pD->setDecimals(3); l_pD->setSingleStep(0.05); l_pD->setValue(l_jV.get<double>()); l_pW = l_pD; }
        else if (l_jV.is_string()) l_pW = new QLineEdit(f_Q(l_jV.get<std::string>()));
        else l_pW = new QLineEdit(f_Q(l_jV.dump()));
        m_pForm->addRow(f_Q(l_strKey), l_pW);
        m_vFields.push_back({l_strKey, l_pW});
    }
}

nlohmann::json cAutoPlayTab::f_ProfileJson() const {
    nlohmann::json l_jP = m_jShown;
    for (const auto& [l_strKey, l_pW] : m_vFields) {
        if (auto* l_pC = qobject_cast<QCheckBox*>(l_pW)) l_jP[l_strKey] = l_pC->isChecked();
        else if (auto* l_pS = qobject_cast<QSpinBox*>(l_pW)) l_jP[l_strKey] = l_pS->value();
        else if (auto* l_pD = qobject_cast<QDoubleSpinBox*>(l_pW)) l_jP[l_strKey] = l_pD->value();
        else if (auto* l_pL = qobject_cast<QLineEdit*>(l_pW)) {
            if (m_jShown[l_strKey].is_string()) l_jP[l_strKey] = l_pL->text().toStdString();
            else if (const nlohmann::json l_jV = nlohmann::json::parse(l_pL->text().toStdString(), nullptr, false); !l_jV.is_discarded()) l_jP[l_strKey] = l_jV;
        }
    }
    l_jP[toms::field::g_pszUntil] = m_pTarget->currentText().trimmed().toStdString();
    l_jP[toms::field::g_pszChestKeys] = m_pChestKeys->isChecked();
    return l_jP;
}

// The steps' words follow what is chosen: step 2 and 3's parts, the Start button saying exactly what it will do.
void cAutoPlayTab::f_UpdateSteps() {
    const int l_iMode = m_pModes->checkedId();
    const nlohmann::json l_jP = f_ProfileJson();
    QString l_oName = f_Q(l_jP.value(toms::field::g_pszName, std::string("?")));
    const int l_iSeed = (int)l_jP.value(toms::field::g_pszSeed, 1u);
    const int l_iN = m_pRuns->value();
    const QString l_oSeeds = l_iN <= 1 ? QString::number(l_iSeed) : QStringLiteral("%1-%2").arg(l_iSeed).arg(l_iSeed + l_iN - 1);
    m_pPresetNote->setText(tr("Gets each battle command right %1 % of the time; goes for %2 % of the monsters it can reach safely.")
                               .arg((int)std::lround(l_jP.value(toms::field::g_pszSuccess, 0.0) * 100.0))
                               .arg((int)std::lround(l_jP.value(toms::field::g_pszDetour, 0.0) * 100.0)));
    m_pWho->setVisible(l_iMode != g_iModeEvery);
    const bool l_bHere = f_InView(), l_bMany = l_iMode == g_iModeHidden || l_iMode == g_iModeShown;
    m_pHow->setTitle(l_bHere ? tr("2. How fast?") : l_bMany ? tr("2. How many runs?") : tr("2. Which players?"));
    const bool l_bEach = l_bMany && l_iN > 1;   // a player for each run
    m_pWho->setTitle(l_bEach ? tr("3. Which player for each run?") : tr("3. Which player?"));
    m_pGo->setTitle(l_iMode == g_iModeEvery ? tr("3. Start") : tr("4. Start"));
    m_pFirstLabel->setVisible(l_bEach);
    m_pRunPlayers->f_SetRuns(l_bEach ? l_iN : 1);
    m_pRunPlayers->setVisible(l_bEach);
    if (l_bEach) {   // the players by name, each once: "average_70 x2, skilled_80"
        std::vector<std::pair<QString, int>> l_vWho;
        for (const nlohmann::json& l_jRun : f_RunProfiles()) {
            const QString l_oWho = f_Q(l_jRun.value(toms::field::g_pszName, std::string("?")));
            const auto l_oIt = std::find_if(l_vWho.begin(), l_vWho.end(), [&](const std::pair<QString, int>& l_oW) { return l_oW.first == l_oWho; });
            if (l_oIt == l_vWho.end()) l_vWho.push_back({l_oWho, 1});
            else l_oIt->second++;
        }
        if (l_vWho.size() > 1) {
            QStringList l_oParts;
            for (const auto& [l_oWho, l_iCount] : l_vWho) l_oParts << (l_iCount > 1 ? QStringLiteral("%1 x%2").arg(l_oWho).arg(l_iCount) : l_oWho);
            l_oName = l_oParts.join(QStringLiteral(", "));
        }
    }
    m_pRunsLabel->setVisible(l_bMany);
    m_pRuns->setVisible(l_bMany);
    m_pSpeedLabel->setVisible(l_bHere);
    m_pHereSpeed->setVisible(l_bHere);
    m_pTargetLabel->setVisible(l_iMode != g_iModeEvery);   // (every ready-made player: as each is written)
    m_pTarget->setVisible(l_iMode != g_iModeEvery);
    m_pChestKeys->setVisible(l_iMode != g_iModeEvery);
    m_pPause->setVisible(l_bHere);
    m_pPerf->setVisible(!l_bHere);
    m_pHowNote->setText(l_bHere ? tr("x1 is a player's real pace; change it while it plays.")
                        : l_bMany ? tr("Seeds %1: each run is a different game; the same seed and settings always play the same game.").arg(l_oSeeds)
                                  : tr("All %1 ready-made players, one hidden run each.").arg(m_jPresets.size()));
    if (l_iMode == g_iModeHere) m_pStart->setText(tr("▶ Start: watch %1 play here").arg(l_oName));
    else if (l_iMode == g_iModeTakeTurns)
        m_pStart->setText(m_bTurnsGame ? tr("▶ Auto-play from here (%1)").arg(l_oName) : tr("▶ Start: a new game, auto-played (%1)").arg(l_oName));
    else if (l_iMode == g_iModeHidden) m_pStart->setText(tr("▶ Start %1 hidden run(s) of %2 (seeds %3)").arg(l_iN).arg(l_oName, l_oSeeds));
    else if (l_iMode == g_iModeShown) m_pStart->setText(tr("▶ Start %1 run(s) of %2 in their own windows (seeds %3)").arg(l_iN).arg(l_oName, l_oSeeds));
    else m_pStart->setText(tr("▶ Start every ready-made player (%1 hidden runs)").arg(m_jPresets.size()));
    if (!l_bHere && m_pPerf->f_On())   // (shown whatever step 1 says: a hidden window is not drawn as a player's is)
        m_pStart->setText(tr("▶ Start %1 recorded run(s), one after another").arg(l_bMany ? l_iN : (int)m_jPresets.size()));
    m_pStop->setText(l_iMode == g_iModeTakeTurns ? tr("■ Stop: I play now") : l_bHere ? tr("■ Stop watching") : tr("■ Stop all runs"));
    m_pHere->setVisible(l_bHere);
    m_pLog->setVisible(l_bHere);
}

void cAutoPlayTab::f_SetModeForTest(int l_iMode) {
    if (QAbstractButton* l_pB = m_pModes->button(l_iMode)) l_pB->setChecked(true);
    f_UpdateSteps();
}

}  // namespace bed
