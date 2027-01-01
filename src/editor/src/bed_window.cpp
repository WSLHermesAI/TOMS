// bed_window.cpp -- see bed_window.h: the parts put together, and what passes between them. Each part is its own object in
// bed_window/ (monster_list, battle_bar, monster_tab, weapon_tab, player_tab with growth_calculator, events_tab,
// scenarios_tab, setups_bar; battle_data: the files they edit), given its data once; it tells the window by a callback.
#include "bed_window.h"
#include "bed_play_tools/auto_play_tab.h"
#include "bed_play_tools/replay_bar.h"
#include "bed_play_tools/replay_tab.h"
#include "bed_play_tools/tuning_tab.h"
#include "bed_symbols.h"
#include "bed_text.h"
#include "bed_window/battle_bar.h"
#include "bed_window/battle_data.h"
#include "bed_window/events_tab.h"
#include "bed_window/growth_calculator.h"
#include "bed_window/monster_list.h"
#include "bed_window/monster_tab.h"
#include "bed_window/player_tab.h"
#include "bed_window/scenarios_tab.h"
#include "bed_window/setups_bar.h"
#include "bed_window/weapon_tab.h"

#include "battle_party.h"
#include "bgfx_viewport.h"
#include "game.h"

#include <QCloseEvent>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QShortcut>
#include <QSplitter>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTabWidget>
#include <QTextCursor>
#include <QVBoxLayout>

#include <cstdio>
#include <functional>
#include <vector>

using bed::f_Qs;
using bed::f_Ss;

cBattleEditorWindow::cBattleEditorWindow() {
    setWindowTitle(tr("TOMS Battle Editor"));
    resize(1600, 940);
    m_pView = new cBgfxViewport();
    const QString l_oDataDir = QDir::cleanPath(QDir(m_pView->f_AssetDir()).filePath(QStringLiteral("../data")));
    m_oSetupsDir = QDir::cleanPath(QDir(m_pView->f_AssetDir()).filePath(QStringLiteral("../../tools/battle_editor/setups")));
    const QString l_oFxFile = QDir(m_pView->f_AssetDir()).filePath(QStringLiteral("fx/battle.particle"));
    m_oScratchDir = QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation)).filePath(QStringLiteral("toms_battle_editor"));
    QDir().mkpath(QDir(m_oScratchDir).filePath(QStringLiteral("current")));
    QDir().mkpath(m_oSetupsDir);
    const bed::sHooks l_oHooks{[this](const QString& l_oText) { f_Say(l_oText); },
                               [this](const QString& l_oTitle, const QString& l_oText) { f_Warn(l_oTitle, l_oText); },
                               [this](const QString& l_oTitle, const QString& l_oText) { return f_Ask(l_oTitle, l_oText); }};
    m_upData = std::make_unique<bed::cBattleData>(l_oDataDir, l_oFxFile, l_oHooks);
    m_upData->f_Load();
    f_MakeParts(l_oHooks);
    f_WireParts();

    auto* l_pSplit = new QSplitter(Qt::Horizontal);
    l_pSplit->addWidget(m_pList);
    l_pSplit->addWidget(m_pBar);
    m_pTabs = new QTabWidget();
    m_pTabs->addTab(m_pMonsterTab, tr("Monster"));
    m_pTabs->addTab(m_pWeaponTab, tr("Weapon"));
    m_pTabs->addTab(m_pPlayerTab, tr("Player"));
    m_pTabs->addTab(m_pEventsTab, tr("Events"));
    m_pTabs->addTab(f_BuildLogTab(), tr("Log"));
    m_pTabs->addTab(m_pScenarios, tr("Scenarios"));
    m_pTabs->addTab(m_pSymbols, tr("Symbols"));
    m_pTabs->addTab(m_pReplay, tr("Replay"));
    m_pTabs->addTab(m_pTuning, tr("Tuning (F9)"));
    m_pTabs->addTab(m_pAutoPlay, tr("Auto-play (F7)"));
    f_BuildPlayTools();
    l_pSplit->addWidget(m_pTabs);
    l_pSplit->setStretchFactor(0, 0);
    l_pSplit->setStretchFactor(1, 1);
    l_pSplit->setStretchFactor(2, 0);
    l_pSplit->setSizes({240, 860, 480});

    auto* l_pCentral = new QWidget();
    auto* l_pV = new QVBoxLayout(l_pCentral);
    l_pV->setContentsMargins(4, 4, 4, 4);
    l_pV->addWidget(l_pSplit, 1);
    l_pV->addWidget(m_pSetups);
    setCentralWidget(l_pCentral);
    statusBar()->showMessage(tr("Tick up to three monsters (+ Battle), then ▶ Battle."));
    connect(m_pView, &cBgfxViewport::f_StatusMessage, this, [this](const QString& l_oT) { statusBar()->showMessage(l_oT, 4000); });

    m_pList->f_Fill();
    m_pList->f_PickFirst();
    m_pWeaponTab->f_PickFirst();
    m_pSetups->f_Fill();
    m_oLogTimer.setInterval(250);
    connect(&m_oLogTimer, &QTimer::timeout, this, &cBattleEditorWindow::f_RefreshLog);
    m_oLogTimer.start();
}

cBattleEditorWindow::~cBattleEditorWindow() = default;

void cBattleEditorWindow::f_MakeParts(const bed::sHooks& l_oHooks) {
    // the auto-play runs' folder: the repo's log/autoplay (the game's offscreen runs write there)
    const QString l_oAutoRoot = QDir::cleanPath(QDir(m_pView->f_AssetDir()).filePath(QStringLiteral("../../log/autoplay")));
    m_pReplay = new bed::cReplayTab(m_pView, l_oAutoRoot);   // (before the centre: its bar goes under the game view)
    m_pTuning = new bed::cTuningTab(m_pView);
    m_pAutoPlay = new bed::cAutoPlayTab(m_pView, m_upData->f_Dir(), l_oAutoRoot);
    m_pList = new bed::cMonsterList(*m_upData, l_oHooks);
    m_pBar = new bed::cBattleBar(m_pView, m_pReplay->f_Bar(), l_oHooks, m_iAutoRestartMs);
    m_pMonsterTab = new bed::cMonsterTab(*m_upData);
    m_pWeaponTab = new bed::cWeaponTab(*m_upData, l_oHooks);
    m_pPlayerTab = new bed::cPlayerTab(*m_upData, l_oHooks);
    m_pEventsTab = new bed::cEventsTab(*m_upData, l_oHooks);
    // tests/scenarios/ of the repository: the assets folder is <repo>/assets/media
    m_pScenarios = new bed::cScenariosTab(QDir::cleanPath(QDir(m_pView->f_AssetDir()).filePath(QStringLiteral("../../tests/scenarios"))), m_oSetupsDir);
    f_MakeSymbolsTab();
    m_pSetups = new bed::cSetupsBar(m_oSetupsDir, l_oHooks);
}

void cBattleEditorWindow::f_WireParts() {
    auto l_fnChanged = [this] {   // an edit reaches the window's title, and the battle that is running
        setWindowTitle(tr("TOMS Battle Editor *"));
        f_ApplyToRunningBattle(m_upData->m_oMonster);
    };
    m_pList->m_fnPicked = [this](const QString& l_oId) {
        m_pMonsterTab->f_Show(l_oId);
        m_pEventsTab->f_Show();
    };
    m_pBar->m_fnBattle = [this] { f_StartBattle(); };
    m_pMonsterTab->m_fnEdited = l_fnChanged;
    m_pEventsTab->m_fnEdited = l_fnChanged;
    m_pEventsTab->m_fnFire = [this](int l_iEvent) {
        cGame* l_pG = m_pView->f_Session().f_Game();
        const int l_iFoe = m_pList->f_InBattle().indexOf(m_upData->m_oMonster);
        if (!l_pG || l_iFoe < 0 || l_pG->f_BattleFoeCount() == 0) { f_Say(tr("Start a battle with this monster in it first.")); return; }
        l_pG->f_DebugFireFoeEvent(l_iFoe, l_iEvent);
    };
    m_pWeaponTab->m_fnEdited = [this] { setWindowTitle(tr("TOMS Battle Editor *")); };
    m_pWeaponTab->m_fnUse = [this](const QString& l_oKey) { m_pPlayerTab->f_UseWeapon(l_oKey); };
    m_pScenarios->m_fnPlay = [this](const QString& l_oPath) { f_PlayScenario(l_oPath); };
    m_pSetups->m_fnCurrent = [this] { return f_CurrentSetup(); };
    m_pSetups->m_fnApply = [this](const bed::sSetup& l_oS) { f_ApplySetup(l_oS); };
    m_pSetups->m_fnStart = [this] { f_StartBattle(); };
    m_pSetups->m_fnSaved = [this] { m_pScenarios->f_Fill(); };   // the Scenarios tab lists the setups too
}

// ---------------------------------------------------------------- the auto-play tools (docs/gameplay/34 §6.6)

void cBattleEditorWindow::f_BuildPlayTools() {
    // a replay pins the view to 16:9 (the run's canvas, canvas.h g_oReplayCanvas, letterboxed in any shape) and gives it back after
    connect(m_pReplay, &bed::cReplayTab::f_ReplayMode, this, [this](bool l_bOn) {
        if (l_bOn) {
            m_pBar->f_PinShape((double)cBgfxViewport::m_uReplayW / cBgfxViewport::m_uReplayH);
            f_Say(tr("Replay mode: the game at %1 x %2, as the run was made. Space play / pause, Left / Right floors, + / - speed.").arg(cBgfxViewport::m_uReplayW).arg(cBgfxViewport::m_uReplayH));
        } else {
            m_pBar->f_UnpinShape();
            f_Say(tr("Replay mode off."));
        }
    });
    connect(m_pAutoPlay, &bed::cAutoPlayTab::f_AutoPlayHere, this, [this] {   // the test battle's auto restart would replace that game
        m_pBar->f_SetAutoRestart(false);
        m_bRestartPending = false;
    });
    connect(m_pAutoPlay, &bed::cAutoPlayTab::f_ReplayRequest, this, [this](const QString& l_oDir) {
        m_pTabs->setCurrentWidget(m_pReplay);
        QString l_oErr;
        if (!m_pReplay->f_Play(l_oDir, l_oErr)) f_Warn(tr("Replay"), l_oErr);
    });
    connect(m_pTuning, &bed::cTuningTab::f_Saved, this, &cBattleEditorWindow::f_EnemiesChangedOnDisk);
    // the replay's keys, while one plays (a text box keeps its own: Qt gives it Space and the arrows first)
    struct sKey { QKeySequence m_oKey; std::function<void()> m_fn; };
    const std::vector<sKey> l_vKeys = {
        {QKeySequence(Qt::Key_Space), [this] { m_pReplay->f_TogglePause(); }},
        {QKeySequence(Qt::Key_Left), [this] { m_pReplay->f_JumpFloor(false); }},
        {QKeySequence(Qt::Key_Right), [this] { m_pReplay->f_JumpFloor(true); }},
        {QKeySequence(Qt::Key_Plus), [this] { m_pReplay->f_SpeedStep(true); }},
        {QKeySequence(Qt::Key_Equal), [this] { m_pReplay->f_SpeedStep(true); }},
        {QKeySequence(Qt::Key_Minus), [this] { m_pReplay->f_SpeedStep(false); }}};
    for (const sKey& l_oK : l_vKeys) {
        auto* l_pS = new QShortcut(l_oK.m_oKey, this);
        l_pS->setEnabled(false);
        connect(l_pS, &QShortcut::activated, this, l_oK.m_fn);
        connect(m_pReplay, &bed::cReplayTab::f_ReplayMode, l_pS, &QShortcut::setEnabled);
    }
}

void cBattleEditorWindow::f_OpenReplay(const QString& l_oPath) {
    m_pTabs->setCurrentWidget(m_pReplay);
    if (!QFileInfo::exists(QDir(l_oPath).filePath(QStringLiteral("run.sqlite")))) { m_pReplay->f_SetRoot(l_oPath); return; }
    QString l_oErr;
    if (!m_pReplay->f_Play(l_oPath, l_oErr)) f_Warn(tr("Replay"), l_oErr);
}

void cBattleEditorWindow::f_EnemiesChangedOnDisk(const QString& l_oId) {
    if (m_upData->m_bMonstersDirty) {   // the form's own changes are not thrown away
        f_Say(tr("%1 saved to enemies.json by the Tuning tab; the Monster tab has unsaved changes, so it was not read again.").arg(l_oId));
        return;
    }
    m_upData->f_Load();
    m_pList->f_Fill();
    if (!m_upData->m_oMonster.isEmpty()) m_pList->f_Select(m_upData->m_oMonster);
    f_Say(tr("%1 saved to enemies.json (and the tuning log); the Monster tab read it again.").arg(l_oId));
}

// ---------------------------------------------------------------- the test battle

bed::sSetup cBattleEditorWindow::f_CurrentSetup() const {
    bed::sSetup l_oS;
    l_oS.m_strName = f_Ss(m_pSetups->f_Name());
    l_oS.m_strPace = f_Ss(m_pBar->f_Pace());
    for (const QString& l_oId : m_pList->f_InBattle()) {
        bed::sSetupFoe l_oF;
        l_oF.m_strId = f_Ss(l_oId);
        // the monster as edited here, saved or not: the scenario's overrides (enemyFromData reads them)
        const bed::ojson& l_jM = m_upData->m_jEnemies[f_Ss(l_oId)];
        for (const char* l_pszK : {"hp", "atk", "def", "atk_interval_ms", "moves", "look", "break", "events"})
            if (l_jM.contains(l_pszK)) l_oF.m_jOverrides[l_pszK] = l_jM[l_pszK];
        l_oS.m_vFoes.push_back(l_oF);
    }
    l_oS.m_oPlayer = m_pPlayerTab->f_Player();
    return l_oS;
}

void cBattleEditorWindow::f_ApplySetup(const bed::sSetup& l_oS) {
    for (const QString& l_oId : QStringList(m_pList->f_InBattle())) f_SetInBattle(l_oId, false);
    for (const bed::sSetupFoe& l_oF : l_oS.m_vFoes) f_AddToBattle(f_Qs(l_oF.m_strId));
    m_pPlayerTab->f_SetPlayer(l_oS.m_oPlayer);
    f_SetPace(f_Qs(l_oS.m_strPace));
}

bool cBattleEditorWindow::f_StartBattle() {
    if (m_pList->f_InBattle().isEmpty()) { f_Warn(tr("Battle"), tr("Tick a monster (+ Battle) first.")); return false; }
    const QString l_oDir = QDir(m_oScratchDir).filePath(QStringLiteral("current"));
    const QString l_oFile = QDir(l_oDir).filePath(QStringLiteral("scenario.json"));
    if (!bed::f_WriteText(l_oFile, f_Qs(bed::f_SetupToScenario(f_CurrentSetup()).dump(2) + "\n"))) {
        f_Warn(tr("Battle"), tr("Could not write %1").arg(l_oFile));
        return false;
    }
    QString l_oErr;
    if (!m_pView->f_StartScenario(l_oDir, l_oErr)) {
        f_Warn(tr("Battle"), tr("The battle could not start:\n%1").arg(l_oErr));
        return false;
    }
    m_iLogShown = -1;
    m_pAutoPlay->f_ForgetGame();   // (the view's game is the test battle now)
    if (m_upData->m_bWeaponsDirty) f_Say(tr("Battle started -- the weapon changes are used once saved"));
    else f_Say(tr("Battle: %1").arg(m_pList->f_InBattle().join(QStringLiteral(" + "))));
    m_pView->setFocus();
    return true;
}

// An edit reaches the battle that is running at once (every monster of that kind in it), not only the next ▶ Battle.
void cBattleEditorWindow::f_ApplyToRunningBattle(const QString& l_oId) {
    cGame* l_pG = m_pView->f_Session().f_Game();
    if (!l_pG || l_pG->f_BattleFoeCount() == 0 || !m_upData->f_HasMonster(l_oId)) return;
    l_pG->f_DebugUpdateMonster(f_Ss(l_oId), nlohmann::json::parse(m_upData->m_jEnemies[f_Ss(l_oId)].dump()));
}

bool cBattleEditorWindow::f_PlayScenario(const QString& l_oPath) {
    // the test battle's auto restart would replace the scenario when its battle ends: off while a scenario plays
    m_pBar->f_SetAutoRestart(false);
    m_bRestartPending = false;
    QString l_oErr;
    if (!m_pView->f_StartScenario(l_oPath, l_oErr)) {
        f_Warn(tr("The scenario could not start"), l_oErr + tr("\n\nSee docs/gameplay/08_TEST_SCENARIOS.md"));
        return false;
    }
    m_pAutoPlay->f_ForgetGame();
    f_Say(tr("Scenario %1: playing (auto restart off). ▶ Battle goes back to the test battle.").arg(QFileInfo(l_oPath).fileName()));
    m_pView->setFocus();
    return true;
}

// ---------------------------------------------------------------- Log

QWidget* cBattleEditorWindow::f_BuildLogTab() {
    auto* l_pW = new QWidget();
    auto* l_pV = new QVBoxLayout(l_pW);
    m_pLog = new QPlainTextEdit();
    m_pLog->setReadOnly(true);
    m_pLog->setFont(QFont(QStringLiteral("Consolas"), 10));
    l_pV->addWidget(new QLabel(tr("Every event of the running battle, with its time (13 §4.5).")));
    l_pV->addWidget(m_pLog, 1);
    return l_pW;
}

void cBattleEditorWindow::f_RefreshLog() {
    cGame* l_pG = m_pView->f_Session().f_Game();
    if (!l_pG) return;
    // the battle ended (won or lost): start it again, after a moment to see how it ended
    const bool l_bRunning = l_pG->f_BattleFoeCount() > 0;
    if (m_bBattleRunning && !l_bRunning && m_pBar->f_AutoRestart() && !m_bRestartPending && !m_pView->f_ReplayMode() &&
        !l_pG->f_AutoRunning()) {   // (never in a replay or auto-play: their fights are theirs)
        m_bRestartPending = true;
        f_Say(tr("The battle is over -- again in %1 s (auto restart)").arg(m_iAutoRestartMs / 1000.0));
        QTimer::singleShot(m_iAutoRestartMs, this, [this] {
            m_bRestartPending = false;
            if (m_pBar->f_AutoRestart() && !m_pList->f_InBattle().isEmpty()) f_StartBattle();
        });
    }
    m_bBattleRunning = l_bRunning;
    const std::vector<toms::sBattleEvent>& l_vEv = l_pG->f_BattleEvents();
    if ((int)l_vEv.size() == m_iLogShown) return;
    m_iLogShown = (int)l_vEv.size();
    const std::vector<std::string> l_vIds = l_pG->f_BattleFoeIds();
    QString l_oText;
    for (const toms::sBattleEvent& l_oE : l_vEv) l_oText += f_Qs(toms::f_BattleEventLine(l_oE, l_vIds)) + QLatin1Char('\n');
    m_pLog->setPlainText(l_oText);
    m_pLog->moveCursor(QTextCursor::End);
    m_pMonsterTab->f_ShowBattle(l_vEv);
}

QString cBattleEditorWindow::f_LogText() const { return m_pLog->toPlainText(); }

// ---------------------------------------------------------------- the rest

void cBattleEditorWindow::f_Say(const QString& l_oText) { statusBar()->showMessage(l_oText, 6000); }

// The staff's circles as symbols (bed_symbols.h; docs/gameplay/22 §5.1): Save hands the file to the running game, Try
// starts the test battle with the staff and shows the symbol on every attack.
void cBattleEditorWindow::f_MakeSymbolsTab() {
    m_pSymbols = new bed::cSymbolEditor(m_upData->f_Dir());
    m_pSymbols->m_fnSay = [this](const QString& l_oText) { f_Say(l_oText); };
    m_pSymbols->m_fnSaved = [this](const bed::ojson& l_jFile) {
        if (cGame* l_pG = m_pView->f_Session().f_Game()) l_pG->f_DebugSetCircleSymbols(nlohmann::json::parse(l_jFile.dump()));
    };
    m_pSymbols->m_fnTry = [this](const std::vector<bed::sSymPoint>& l_vPoints, const std::vector<int>& l_vMs) {
        std::vector<glm::vec2> l_vP;
        for (const bed::sSymPoint& l_oP : l_vPoints) l_vP.push_back({(float)l_oP.m_dX, (float)l_oP.m_dY});
        if (l_vP.empty()) {
            if (cGame* l_pG = m_pView->f_Session().f_Game()) l_pG->f_DebugForceCircleSymbol({}, {});
            f_Say(tr("Back to the symbols' own chances"));
            return;
        }
        m_pPlayerTab->f_UseStaff();
        if (!f_StartBattle()) return;   // (it says what is missing: a monster ticked)
        if (cGame* l_pG = m_pView->f_Session().f_Game()) l_pG->f_DebugForceCircleSymbol(l_vP, l_vMs);
        f_Say(tr("Trying the symbol: every staff attack shows it (Stop trying: back to the chances)"));
    };
}

bool cBattleEditorWindow::f_Ask(const QString& l_oTitle, const QString& l_oText) {
    if (m_bQuiet) return true;
    return QMessageBox::question(this, l_oTitle, l_oText) == QMessageBox::Yes;
}

void cBattleEditorWindow::f_Warn(const QString& l_oTitle, const QString& l_oText) {
    if (m_bQuiet) { std::fprintf(stderr, "[battle_editor] %s: %s\n", f_Ss(l_oTitle).c_str(), f_Ss(l_oText).c_str()); return; }
    QMessageBox::warning(this, l_oTitle, l_oText);
}

void cBattleEditorWindow::closeEvent(QCloseEvent* l_pE) {
    if (f_IsDirty() && !m_bQuiet) {
        const auto l_eB = QMessageBox::question(this, tr("Unsaved changes"),
                                             tr("Save the changed monsters and weapons before closing?"),
                                             QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        if (l_eB == QMessageBox::Cancel) { l_pE->ignore(); return; }
        if (l_eB == QMessageBox::Save) {
            if (m_upData->m_bMonstersDirty && !m_upData->f_SaveMonsters()) { l_pE->ignore(); return; }
            if (m_upData->m_bWeaponsDirty && !m_upData->f_SaveWeapons()) { l_pE->ignore(); return; }
        }
    }
    l_pE->accept();
}

// ---------------------------------------------------------------- for the tests: each asks the part it is about

QString cBattleEditorWindow::f_DataDir() const { return m_upData->f_Dir(); }
bool cBattleEditorWindow::f_IsDirty() const { return m_upData->m_bMonstersDirty || m_upData->m_bWeaponsDirty; }
int cBattleEditorWindow::f_MonsterCount() const { return m_pList->f_Count(); }
bool cBattleEditorWindow::f_SetInBattle(const QString& l_oId, bool l_bOn) { return m_pList->f_SetInBattle(l_oId, l_bOn); }
bool cBattleEditorWindow::f_AddToBattle(const QString& l_oId) { return m_pList->f_AddToBattle(l_oId); }
QStringList cBattleEditorWindow::f_InBattle() const { return m_pList->f_InBattle(); }
bool cBattleEditorWindow::f_SelectMonster(const QString& l_oId) { return m_pList->f_Select(l_oId); }
QString cBattleEditorWindow::f_CurrentMonster() const { return m_upData->m_oMonster; }
void cBattleEditorWindow::f_SetMonsterNumber(const QString& l_oKey, int l_iValue) { m_pMonsterTab->f_SetNumber(l_oKey, l_iValue); }
bool cBattleEditorWindow::f_SelectWeapon(const QString& l_oKey) {
    if (!m_pWeaponTab->f_Select(l_oKey)) return false;
    m_pTabs->setCurrentWidget(m_pWeaponTab);
    return true;
}
bool cBattleEditorWindow::f_SetWeaponLevelCell(int l_iLv, const QString& l_oColumn, int l_iValue) { return m_pWeaponTab->f_SetLevelCell(l_iLv, l_oColumn, l_iValue); }
QString cBattleEditorWindow::f_WeaponLevelsJson(const QString& l_oKey) const { return m_pWeaponTab->f_LevelsJson(l_oKey); }
void cBattleEditorWindow::f_SetPace(const QString& l_oPace) { m_pBar->f_SetPace(l_oPace); }
std::vector<int> cBattleEditorWindow::f_Calculate(int l_iTotal, int l_iLevel, double l_dK) { return m_pPlayerTab->f_Calculator()->f_Calculate(l_iTotal, l_iLevel, l_dK); }
bool cBattleEditorWindow::f_SaveSetupAs(const QString& l_oName) { return m_pSetups->f_SaveAs(l_oName); }
bool cBattleEditorWindow::f_LoadSetup(const QString& l_oName) { return m_pSetups->f_Load(l_oName); }
void cBattleEditorWindow::f_SetSetupFilter(const QString& l_oText) { m_pSetups->f_SetFilter(l_oText); }
QStringList cBattleEditorWindow::f_SetupNames() const { return m_pSetups->f_Names(); }
int cBattleEditorWindow::f_ScenarioCount() const { return m_pScenarios->f_Count(); }
void cBattleEditorWindow::f_SetScenarioFilter(const QString& l_oText) { m_pScenarios->f_SetFilter(l_oText); }
QStringList cBattleEditorWindow::f_ShownScenarios() const { return m_pScenarios->f_Shown(); }

bool cBattleEditorWindow::f_GrabSymbolsTab(const QString& l_oPng, const QString& l_oSymbol) {
    m_pTabs->setCurrentWidget(m_pSymbols);
    if (!l_oSymbol.isEmpty() && !m_pSymbols->f_SelectForTest(l_oSymbol)) return false;
    m_pTabs->resize(1100, 900);
    return m_pTabs->grab().save(l_oPng);
}

bool cBattleEditorWindow::f_GrabAutoPlayTab(const QString& l_oPng, int l_iMode) {
    m_pTabs->setCurrentWidget(m_pAutoPlay);
    if (l_iMode >= 0) m_pAutoPlay->f_SetModeForTest(l_iMode);
    m_pTabs->resize(900, 1250);
    return m_pTabs->grab().save(l_oPng);
}

bool cBattleEditorWindow::f_GrabWeaponTab(const QString& l_oPng) {
    resize(1500, 1000);
    m_pTabs->setCurrentWidget(m_pWeaponTab);
    m_pTabs->resize(760, 980);
    return m_pTabs->grab().save(l_oPng);
}
