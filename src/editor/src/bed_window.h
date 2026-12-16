// bed_window.h -- battle_editor: tune the battle beside the running game (docs/gameplay/13_BATTLE_EDITOR.md).
//   left:   the monsters (search; tick "+ Battle" for up to three; New, Duplicate, Delete)
//   middle: the battle bar (Battle / Restart, Pause, speed, the pace, Win / Lose now, the view's shape) over the game
//   right:  Monster | Weapon | Player (with the growth calculator) | Events | Log | Scenarios (every test scenario,
//           double-click to play it in the game view; docs/gameplay/08) | Symbols | Replay | Tuning (F9) | Auto-play (F7)
//           (bed_play_tools.h; docs/gameplay/34 §6.6: a replay's bar goes under the game view)
//   bottom: the test setups (tools/battle_editor/setups/<name>.json: editor files, not tests)
// Saving writes the game's own files: data/enemies.json, data/weapon_play.json, data/stats.json.
#pragma once
#include <QMainWindow>
#include <QString>
#include <QStringList>
#include <QTimer>

#include <memory>
#include <vector>

class cBgfxViewport;
class QPlainTextEdit;
class QTabWidget;

namespace bed {
struct sHooks;
struct sSetup;
class cAutoPlayTab;
class cBattleBar;
class cBattleData;
class cEventsTab;
class cMonsterList;
class cMonsterTab;
class cPlayerTab;
class cReplayTab;
class cScenariosTab;
class cSetupsBar;
class cSymbolEditor;
class cTuningTab;
class cWeaponTab;
}  // namespace bed

class cBattleEditorWindow : public QMainWindow {
    Q_OBJECT
public:
    cBattleEditorWindow();
    ~cBattleEditorWindow() override;

    // ---- for the self-test and the smoke test ----
    void f_SetQuiet(bool l_bQ) { m_bQuiet = l_bQ; }          // no message boxes
    QString f_DataDir() const;
    QString f_SetupsDir() const { return m_oSetupsDir; }
    int f_MonsterCount() const;
    bool f_SetInBattle(const QString& l_oId, bool l_bOn);  // the "+ Battle" tick (off: every copy of it leaves)
    bool f_AddToBattle(const QString& l_oId);           // "+ Again": one more of it (three bats), up to three in all
    QStringList f_InBattle() const;
    bool f_SelectMonster(const QString& l_oId);
    bool f_SelectWeapon(const QString& l_oKey);                                       // on the Weapon tab
    bool f_SetWeaponLevelCell(int l_iLv, const QString& l_oColumn, int l_iValue);     // "points" or an attribute id, as typed
    QString f_WeaponLevelsJson(const QString& l_oKey) const;                          // its "levels" as they stand, not saved
    bool f_GrabSymbolsTab(const QString& l_oPng, const QString& l_oSymbol);   // a picture of the Symbols tab with that symbol
    bool f_GrabWeaponTab(const QString& l_oPng);                                      // a picture of the tab (no window needed)
    QString f_CurrentMonster() const;
    void f_SetMonsterNumber(const QString& l_oKey, int l_iValue);   // hp, atk, def, ... as typed in the form
    bed::sSetup f_CurrentSetup() const;
    bool f_StartBattle();                             // ▶ Battle (and Restart)
    cBgfxViewport* f_Viewport() const { return m_pView; }
    void f_RefreshLog();
    QString f_LogText() const;
    bool f_SaveSetupAs(const QString& l_oName);
    bool f_LoadSetup(const QString& l_oName);
    void f_SetSetupFilter(const QString& l_oText);    // the filter box beside the setups list
    QStringList f_SetupNames() const;                 // the setups the list shows now
    bool f_IsDirty() const;
    static constexpr int m_iAutoRestartMs = 1500;   // the end of a battle stays on screen this long
    void f_SetPace(const QString& l_oPace);              // "", "cooldown", "stamina"
    // the growth calculator's table for (total, level, k), as shown
    std::vector<int> f_Calculate(int l_iTotal, int l_iLevel, double l_dK);
    // the Scenarios tab: start a scenario (a folder with scenario.json, or the file) in the game view; how many are listed
    bool f_PlayScenario(const QString& l_oPath);
    // the auto-play tools (bed_play_tools.h; docs/gameplay/34 §6.6): Replay, Tuning (F9), Auto-play (F7)
    bed::cReplayTab* f_ReplayTab() const { return m_pReplay; }
    bed::cTuningTab* f_TuningTab() const { return m_pTuning; }
    bed::cAutoPlayTab* f_AutoPlayTab() const { return m_pAutoPlay; }
    bool f_GrabAutoPlayTab(const QString& l_oPng, int l_iMode);   // --auto-tab-shot: the Auto-play tab's picture (mode -1: as it opens)
    void f_OpenReplay(const QString& l_oPath);   // --replay=: the Replay tab, on a folder of runs or playing a run
    int f_ScenarioCount() const;                  // all listed, the filter or not
    void f_SetScenarioFilter(const QString& l_oText);  // the Scenarios tab's filter box
    QStringList f_ShownScenarios() const;         // the scenario rows the filter leaves

protected:
    void closeEvent(class QCloseEvent* l_pE) override;

private:
    void f_MakeParts(const bed::sHooks& l_oHooks);
    void f_WireParts();                    // what passes between them
    void f_MakeSymbolsTab();               // the staff's circles as symbols (bed_symbols.h)
    void f_BuildPlayTools();               // Replay, Tuning and Auto-play wired (after the tabs exist)
    QWidget* f_BuildLogTab();
    void f_EnemiesChangedOnDisk(const QString& l_oId);   // the Tuning tab saved: enemies.json again
    void f_ApplySetup(const bed::sSetup& l_oS);          // a loaded setup: the monsters, the player, the pace
    void f_ApplyToRunningBattle(const QString& l_oId);
    void f_Say(const QString& l_oText);       // the status line
    bool f_Ask(const QString& l_oTitle, const QString& l_oText);
    void f_Warn(const QString& l_oTitle, const QString& l_oText);

    QString m_oSetupsDir, m_oScratchDir;
    std::unique_ptr<bed::cBattleData> m_upData;   // enemies.json and weapon_play.json as they stand here
    bool m_bQuiet = false;
    cBgfxViewport* m_pView = nullptr;
    QTabWidget* m_pTabs = nullptr;
    // the parts (bed_window/, each its own object)
    bed::cMonsterList* m_pList = nullptr;
    bed::cBattleBar* m_pBar = nullptr;
    bed::cMonsterTab* m_pMonsterTab = nullptr;
    bed::cWeaponTab* m_pWeaponTab = nullptr;
    bed::cPlayerTab* m_pPlayerTab = nullptr;
    bed::cEventsTab* m_pEventsTab = nullptr;
    bed::cScenariosTab* m_pScenarios = nullptr;
    bed::cSetupsBar* m_pSetups = nullptr;
    bed::cSymbolEditor* m_pSymbols = nullptr;
    bed::cReplayTab* m_pReplay = nullptr;
    bed::cTuningTab* m_pTuning = nullptr;
    bed::cAutoPlayTab* m_pAutoPlay = nullptr;
    // the log
    QPlainTextEdit* m_pLog = nullptr;
    QTimer m_oLogTimer;
    int m_iLogShown = -1;
    bool m_bBattleRunning = false;         // seen running at the last check (f_RefreshLog)
    bool m_bRestartPending = false;
};
