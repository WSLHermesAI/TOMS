// bed_main.cpp -- battle_editor: tune the battle beside the running game (docs/gameplay/13_BATTLE_EDITOR.md).
//   battle_editor                  the editor
//   battle_editor --selftest       -platform offscreen: the logic and the files, no GPU (exit 0 = ok)
//   battle_editor --smoke=<png>    with a GPU: three monsters ticked, â–¶ Battle, the log fills, an edit reaches the running
//                                  battle, Win now wins, and the battle starts again by itself (exit 0 = ok)
#include "bed_logic.h"
#include "bed_perf_runs.h"
#include "bed_window.h"
#include "bed_play_tools.h"
#include "bed_play_tools/replay_bar.h"
#include "bed_play_tools/replay_tab.h"
#include "bed_play_tools/tuning_tab.h"
#include "bed_play_tools/auto_play_tab.h"
#include "bgfx_renderer.h"
#include <QStandardPaths>
#include "bgfx_viewport.h"
#include "game.h"
#include "battle_commands.h"
#include "Language.h"
#include "object.h"
#include "singletons.h"

#include <QApplication>
#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QPushButton>
#include <QSpinBox>
#include <QEventLoop>
#include <QTimer>

#include <cmath>
#include <cstdio>

namespace {

int g_iFailed = 0;

void f_Check(bool l_bOk, const char* l_pszWhat) {
    std::printf("%s %s\n", l_bOk ? "ok  " : "FAIL", l_pszWhat);
    if (!l_bOk) g_iFailed++;
}

QString f_ReadFile(const QString& l_oPath) {
    QFile l_oF(l_oPath);
    return l_oF.open(QIODevice::ReadOnly) ? QString::fromUtf8(l_oF.readAll()) : QString();
}

void f_LogicTests(const QString& l_oDataDir) {
    using bed::ojson;
    // the growth calculator: the doc's example (13 Â§4.3)
    const std::vector<int> l_vP = bed::f_LevelPoints(100, 20, 1.3);
    const std::vector<int> l_vWant = {2, 3, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 7, 7, 7};
    f_Check(l_vP == l_vWant, "T 100 by Lv 20, k 1.3: the doc's 2, 3, 4, 4, 4, 5, ... 7");
    int l_iSum = 0;
    for (int l_iV : bed::f_LevelPoints(37, 9, 0.7)) l_iSum += l_iV;
    f_Check(l_iSum == 37, "any curve adds up to exactly T");
    f_Check(bed::f_LevelPoints(10, 1, 1.0).empty(), "level 1: no levels to give points");
    const std::vector<int> l_vFlat = bed::f_LevelPoints(30, 11, 1.0);
    f_Check(l_vFlat.size() == 10 && l_vFlat.front() == 3 && l_vFlat.back() == 3, "k 1: the same each level");
    // its table: neighbours merged, the old table going on after L
    const ojson l_jOld = ojson::parse(R"([{ "from": 2, "points": 3 }, { "from": 20, "points": 4 }, { "from": 50, "points": 5 }])");
    const ojson l_jRows = bed::f_PointsRows({2, 2, 3, 3}, 5, l_jOld);
    f_Check(l_jRows.size() == 4 && l_jRows[0]["from"] == 2 && l_jRows[0]["points"] == 2 && l_jRows[1]["from"] == 4 && l_jRows[1]["points"] == 3 &&
              l_jRows[2]["from"] == 20 && l_jRows[3]["from"] == 50, "rows merged (2: 2, 4: 3), then the old table's 20 and 50");
    f_Check(bed::f_PointsAt(l_jRows, 6) == 3 && bed::f_PointsAt(l_jRows, 60) == 5, "after L the old table's values go on (Lv 6: 3, Lv 60: 5)");
    f_Check(bed::f_PointsAt(bed::f_PointsRows({1}, 2, l_jOld), 3) == 3, "a row at L + 1 brings back the old value (Lv 3: 3)");
    // stats.json's points replaced in its text, the rest untouched
    std::string l_strStats = "{\n  \"a\": 1,\n  \"levelUp\": {\n    \"maxLevel\": 99,\n    \"points\": [\n      { \"from\": 2, \"points\": 3 }\n    ]\n  }\n}\n";
    f_Check(bed::f_ReplaceLevelPoints(l_strStats, ojson::parse(R"([{ "from": 2, "points": 5 }, { "from": 9, "points": 6 }])")) &&
              l_strStats.find("      { \"from\": 9, \"points\": 6 }\n    ]") != std::string::npos && l_strStats.find("\"a\": 1") != std::string::npos,
          "stats.json: only the points array is rewritten");
    // moves text
    f_Check(bed::f_MovesToText(bed::f_MovesFromText("strike, heavy:2 , guard")) == "strike, heavy:2, guard", "moves text both ways");
    // the staff's symbols: the curve as the FM79979 engine has it, the sampling, the times, the file written back
    {
        const std::vector<bed::sSymPoint> l_vC = {{0, 0}, {1, 0}, {1, 1}};
        f_Check(bed::f_CurveLod(l_vC, 1).size() == 3 && bed::f_CurveLod(l_vC, 2).size() == 6 && bed::f_CurveLod(l_vC, 3).size() == 12,
                "LOD: the points, then each pass two a segment between the kept ends");
        const std::vector<bed::sSymPoint> l_vL2 = bed::f_CurveLod(l_vC, 2);
        f_Check(std::abs(l_vL2[1].m_dX - 0.25) < 1e-9 && std::abs(l_vL2[2].m_dX - 0.75) < 1e-9 && l_vL2.back().m_dY == 1.0, "corners cut at a quarter and three quarters");
        const bed::sSymPoint l_oMid = bed::f_CurveAt(l_vC, {0, 100, 300}, 200);
        f_Check(std::abs(l_oMid.m_dX - 1.0) < 1e-9 && std::abs(l_oMid.m_dY - 0.5) < 1e-9, "the place at a time: between its two points");
        std::vector<bed::sSymPoint> l_vP;
        std::vector<double> l_vT;
        bed::f_CurveSample(l_vC, {0, 100, 300}, 5, l_vP, l_vT);
        f_Check(l_vP.size() == 5 && std::abs(l_vP[2].m_dX - 1.0) < 1e-9 && std::abs(l_vT[2] - 100.0) < 1e-9 && std::abs(l_vT[4] - 300.0) < 1e-9,
                "5 circles evenly along the curve, each with its time there");
        const std::vector<double> l_vD = bed::f_TimesByDistance({{0, 0}, {0.25, 0}, {1, 0}}, 1000);
        f_Check(std::abs(l_vD[1] - 250.0) < 1e-9 && std::abs(l_vD[2] - 1000.0) < 1e-9, "times by distance: an even speed");
        const std::string l_strFile = bed::f_WriteSymbolsFile(ojson::parse(R"({ "_comment": ["a"], "symbols": { "s": { "points": [[0, 1], [0.5, 0.5]], "times": [0, 300] } },
                                                                         "weapons": { "staff": [ { "lv": 1, "chance": 20 } ] } })"));
        f_Check(ojson::parse(l_strFile)["symbols"]["s"]["times"][1] == 300 && l_strFile.find("[[0,1], [0.5,0.5]]") != std::string::npos,
                "circle_symbols.json written in its layout, read back the same");
    }
    // a setup as a scenario and back
    bed::sSetup l_oS;
    l_oS.m_strName = "two bats";
    l_oS.m_vFoes = {{"bat", ojson::parse(R"({ "hp": 30 })")}, {"bat", ojson::object()}};
    l_oS.m_oPlayer.m_iLv = 5;
    l_oS.m_oPlayer.m_strWeapon = "sword";
    l_oS.m_oPlayer.m_iWeaponLevel = 4;
    l_oS.m_strPace = "stamina";
    const ojson l_jSc = bed::f_SetupToScenario(l_oS);
    f_Check(l_jSc["scene"] == "battle" && l_jSc["battle"]["enemy"] == "bat" && l_jSc["battle"]["hp"] == 30 &&
              l_jSc["battle"]["party"].size() == 1 && l_jSc["battle"]["pace"] == "stamina" && l_jSc["player"]["equip"][0] == "sword" &&
              l_jSc["player"]["weaponLevel"]["sword"] == 4, "a setup is a battle scenario");
    bed::sSetup l_oBack;
    f_Check(bed::f_SetupFromScenario(l_jSc, l_oBack) && l_oBack.m_strName == "two bats" && l_oBack.m_vFoes.size() == 2 && l_oBack.m_oPlayer.m_iLv == 5 &&
              l_oBack.m_strPace == "stamina", "and loads back");
    // the data files written back in their own layout: enemies.json unchanged by a round trip
    const QString l_oEnemies = f_ReadFile(QDir(l_oDataDir).filePath(QStringLiteral("enemies.json")));
    const ojson l_jEj = ojson::parse(l_oEnemies.toStdString(), nullptr, false);
    f_Check(!l_jEj.is_discarded() && QString::fromStdString(bed::f_DumpCompact(l_jEj)) == QString(l_oEnemies).replace(QStringLiteral("\r\n"), QStringLiteral("\n")),
          "enemies.json written back is the same text");
    const QString l_oWp = f_ReadFile(QDir(l_oDataDir).filePath(QStringLiteral("weapon_play.json")));
    const ojson l_jWj = ojson::parse(l_oWp.toStdString(), nullptr, false);
    f_Check(!l_jWj.is_discarded() && QString::fromStdString(l_jWj.dump(2) + "\n") == QString(l_oWp).replace(QStringLiteral("\r\n"), QStringLiteral("\n")),
          "weapon_play.json written back is the same text");
}

}  // namespace

namespace bed { int f_AutoTabTest(cBgfxViewport* l_pView, const QString& l_oDataDir); }   // bed_auto_tab_test.cpp

int main(int l_iArgc, char** l_pArgv) {
    int l_iRc = 0;
    {
        QApplication l_oApp(l_iArgc, l_pArgv);
        QApplication::setApplicationName(QStringLiteral("TOMS Battle Editor"));
        QApplication::setOrganizationName(QStringLiteral("TOMS"));
        Language::f_Init();
        bool l_bSelftest = false, l_bMuted = false, l_bAutoTabTest = false;
        QString l_oSmoke, l_oGrabWeapon, l_oGrabSymbols, l_oReplayCheck, l_oReplay, l_oReplayShot, l_oAutoTabShot, l_oBattleShot;
        for (const QString& l_oA : QApplication::arguments()) {
            if (l_oA == QStringLiteral("--selftest")) l_bSelftest = true;
            else if (l_oA.startsWith(QStringLiteral("--smoke="))) l_oSmoke = l_oA.mid(8);
            // a run's record played to its end in the editor's game view (replay mode: 1280 x 720, as it was made); exit 0 when
            // the game went the same way, 4 when not, 3 when it could not start (docs/gameplay/34 Â§6.6)
            else if (l_oA.startsWith(QStringLiteral("--replay-check="))) l_oReplayCheck = l_oA.mid(15);
            // the editor opened on the Replay tab: a run's folder plays it, a folder of runs lists them
            else if (l_oA.startsWith(QStringLiteral("--replay="))) l_oReplay = l_oA.mid(9);
            else if (l_oA == QStringLiteral("--muted")) l_bMuted = true;   // a scripted look at it: no sound (CLAUDE.md)
            // with --replay=<run>: after 8 s, <prefix>_window.png (the editor, by Qt) and <prefix>_game.png (the game view), then quit
            else if (l_oA.startsWith(QStringLiteral("--replay-shot="))) l_oReplayShot = l_oA.mid(14);
            // <setup>:<png>: that saved setup's battle (3D), Attack chosen, then <png> (the editor) and <png>_game.png; no sound
            else if (l_oA.startsWith(QStringLiteral("--battle-shot="))) l_oBattleShot = l_oA.mid(14);
            else if (l_oA.startsWith(QStringLiteral("--grab-symbols="))) l_oGrabSymbols = l_oA.mid(15);   // <symbol>:<png>
            else if (l_oA.startsWith(QStringLiteral("--grab-weapon="))) l_oGrabWeapon = l_oA.mid(14);   // <weapon>:<png>; with -platform offscreen: no window
            // the Auto-play tab's picture: [<mode 0-3>:]<png>; with -platform offscreen: no window
            else if (l_oA == QStringLiteral("--auto-tab-test")) l_bAutoTabTest = true;   // bed_auto_tab_test.cpp
            else if (l_oA.startsWith(QStringLiteral("--auto-tab-shot="))) l_oAutoTabShot = l_oA.mid(16);
        }

        cBattleEditorWindow l_oW;
        if (l_bSelftest) {
            l_oW.f_SetQuiet(true);
            f_LogicTests(l_oW.f_DataDir());
            {   // the Symbols tab reads the shipped file, and writing it back changes nothing it does not edit
                QFile l_oF(QDir(l_oW.f_DataDir()).filePath(QStringLiteral("circle_symbols.json")));
                f_Check(l_oF.open(QIODevice::ReadOnly), "data/circle_symbols.json is there");
                const bed::ojson l_jShipped = bed::ojson::parse(l_oF.readAll().toStdString());
                f_Check(bed::ojson::parse(bed::f_WriteSymbolsFile(l_jShipped)) == l_jShipped, "circle_symbols.json: written back, the same data");
            }
            f_Check(l_oW.f_MonsterCount() >= 7, "the monsters of enemies.json are listed");
            f_Check(l_oW.f_InBattle() == QStringList({QStringLiteral("slime")}), "the first one starts ticked");
            f_Check(l_oW.f_SetInBattle(QStringLiteral("bat"), true) && l_oW.f_SetInBattle(QStringLiteral("golem"), true) &&
                      !l_oW.f_SetInBattle(QStringLiteral("wraith"), true) && l_oW.f_InBattle().size() == 3, "up to three in the battle");
            f_Check(l_oW.f_SelectMonster(QStringLiteral("bat")), "a monster selected");
            l_oW.f_SetMonsterNumber(QStringLiteral("hp"), 77);
            const bed::sSetup l_oS = l_oW.f_CurrentSetup();
            f_Check(l_oS.m_vFoes.size() == 3 && l_oS.m_vFoes[1].m_strId == "bat" && l_oS.m_vFoes[1].m_jOverrides.value("hp", 0) == 77,
                  "an edit not saved goes into the battle as an override");
            f_Check(l_oW.f_IsDirty(), "and marks the monsters changed");
            const std::vector<int> l_vC = l_oW.f_Calculate(100, 20, 1.3);
            f_Check(l_vC.size() == 19, "the calculator's table");
            f_Check(l_oW.f_LoadSetup(QStringLiteral("3 bats Lv5 sword")) &&
                      l_oW.f_InBattle() == QStringList({QStringLiteral("bat"), QStringLiteral("bat"), QStringLiteral("bat")}) &&
                      l_oW.f_CurrentSetup().m_oPlayer.m_strWeapon == "sword" && l_oW.f_CurrentSetup().m_oPlayer.m_iLv == 5,
                  "a saved setup loads (three of the same monster, the sword, Lv 5)");
            l_oW.f_SetSetupFilter(QStringLiteral("MEMORY slime"));
            f_Check(l_oW.f_SetupNames() == QStringList({QStringLiteral("slime Lv1 memory blade")}), "the setups filter: every word, any case");
            l_oW.f_SetSetupFilter(QStringLiteral("bat"));
            f_Check(l_oW.f_SetupNames() == QStringList({QStringLiteral("3 bats Lv5 sword")}), "and by a monster");
            l_oW.f_SetSetupFilter(QString());
            f_Check(l_oW.f_SetupNames().size() >= 3, "an empty filter lists them all");
            f_Check(l_oW.f_SetInBattle(QStringLiteral("bat"), false) && l_oW.f_InBattle().isEmpty(), "untick: every copy leaves");
            f_Check(l_oW.f_SelectWeapon(QStringLiteral("staff")) && l_oW.f_SetWeaponLevelCell(9, QStringLiteral("points"), 7) && l_oW.f_SetWeaponLevelCell(9, QStringLiteral("int"), 99) &&
                      l_oW.f_WeaponLevelsJson(QStringLiteral("staff")).contains(QStringLiteral("\"lv\":9,\"points\":7")), "a level's detail edited on the Weapon tab");
            f_Check(l_oW.f_ScenarioCount() >= 20, "the Scenarios tab lists tests/scenarios");
            l_oW.f_SetScenarioFilter(QStringLiteral("Memory Blade"));
            const QStringList l_oMem = l_oW.f_ShownScenarios();
            f_Check(l_oMem.contains(QStringLiteral("battle_play_recall")) && l_oMem.contains(QStringLiteral("battle_ultimate_sigil_full")) &&
                      !l_oMem.contains(QStringLiteral("battle_sword")) &&
                      l_oMem.contains(QStringLiteral("slime Lv1 memory blade")), "the Scenarios filter: the memory blade's scenarios, not the sword's");
            l_oW.f_SetScenarioFilter(QString());
            f_Check(l_oW.f_ShownScenarios().size() == l_oW.f_ScenarioCount(), "an empty filter shows them all");
            // the auto-play tools (docs/gameplay/34 Â§6.6): Replay, Tuning (F9), Auto-play (F7)
            f_Check(bed::f_SliderOfSpeed(1.0f) == 40 && bed::f_SliderOfSpeed(32.0f) == 140 && std::abs(bed::f_SpeedOfSlider(60) - 2.0f) < 1e-4f &&
                      bed::f_SliderOfSpeed(bed::f_SpeedOfSlider(17)) == 17, "the speed slider: x0.25 to x32, x2 every 20 steps");
            f_Check(bed::f_Clock(3723000) == QStringLiteral("1:02:03") && bed::f_Clock(125000) == QStringLiteral("2:05"), "the replay's clock");
            {   // the Replay tab lists a folder of runs: one with a record, one without
                const QString l_oTmp = QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation)).filePath(QStringLiteral("toms_bed_replay_test"));
                QDir(l_oTmp).removeRecursively();
                const QString l_oA = QDir(l_oTmp).filePath(QStringLiteral("20261214_101500_1_average_70_s3")), l_oB = QDir(l_oTmp).filePath(QStringLiteral("20261214_101500_2_novice_60_s1"));
                QDir().mkpath(l_oA);
                QDir().mkpath(l_oB);
                auto l_fnWrite = [](const QString& l_oPath, const QByteArray& l_oText) { QFile l_oF(l_oPath); if (l_oF.open(QIODevice::WriteOnly)) l_oF.write(l_oText); };
                l_fnWrite(QDir(l_oA).filePath(QStringLiteral("result.json")), R"({"params":{"name":"average_70","seed":3},"result":{"gameMs":61000,"maxFloor":4,"lv":3,"stop":"stopAt F04"}})");
                l_fnWrite(QDir(l_oA).filePath(QStringLiteral("run.sqlite")), "x");
                l_fnWrite(QDir(l_oB).filePath(QStringLiteral("result.json")), R"({"params":{"name":"novice_60","seed":1},"result":{"gameMs":1000,"maxFloor":1,"lv":1,"stop":"dead"}})");
                l_oW.f_ReplayTab()->f_SetRoot(l_oTmp);
                f_Check(l_oW.f_ReplayTab()->f_RowCount() == 2, "the Replay tab lists the folder's runs");
                QString l_oErr;
                f_Check(!l_oW.f_ReplayTab()->f_Play(l_oB, l_oErr) && l_oErr.contains(QStringLiteral("run.sqlite")), "a run with no record is not played (and it says why)");
                QDir(l_oTmp).removeRecursively();
            }
            {   // the timeline: x to update, both ends
                bed::cReplayTimeline l_oT;
                l_oT.resize(612, 64);
                l_oT.f_SetRun({}, 1000, 33);
                f_Check(l_oT.f_UpdateAtX(6.0) == 0 && l_oT.f_UpdateAtX(606.0) == 1000 && l_oT.f_UpdateAtX(306.0) == 500 && l_oT.f_UpdateAtX(-50.0) == 0,
                      "the timeline: a place on it is a moment of the run");
            }
            f_Check(l_oW.f_TuningTab()->f_FoeCount() == 0, "the Tuning tab: no fight, no monsters");
            f_Check(l_oW.f_AutoPlayTab()->f_PresetCount() >= 7 && l_oW.f_AutoPlayTab()->f_SelectPreset(QStringLiteral("average_70")) &&
                      std::abs(l_oW.f_AutoPlayTab()->f_ProfileJson().value("success", 0.0) - 0.7) < 1e-6, "the Auto-play tab: autoplay.json's settings in its form");
            std::printf(g_iFailed ? "battle_editor selftest: %d failed\n" : "battle_editor selftest: all passed\n", g_iFailed);
            l_iRc = g_iFailed ? 1 : 0;
        } else if (l_bAutoTabTest) {
            l_oW.f_SetQuiet(true);
            l_iRc = bed::f_AutoTabTest(l_oW.f_Viewport(), l_oW.f_DataDir());
        } else if (!l_oReplayCheck.isEmpty()) {
            l_oW.f_SetQuiet(true);
            l_oW.f_Viewport()->f_SetScripted(true);
            l_oW.show();
            QTimer l_oPoll;
            QTimer::singleShot(500, &l_oW, [&l_oW, &l_oPoll, &l_iRc, l_oReplayCheck] {
                QString l_oErr;
                if (!l_oW.f_ReplayTab()->f_Play(l_oReplayCheck, l_oErr)) {
                    std::printf("[replay] %s\n", l_oErr.toStdString().c_str());
                    l_iRc = 3;
                    QApplication::quit();
                    return;
                }
                cGame* l_pG = l_oW.f_Viewport()->f_Session().f_Game();
                l_pG->f_ReplayCheckStart();
                QObject::connect(&l_oPoll, &QTimer::timeout, &l_oW, [&l_oW, &l_iRc] {
                    cGame* l_pG = l_oW.f_Viewport()->f_Session().f_Game();
                    if (!l_pG || !l_pG->f_ReplayCheckStep()) return;
                    const std::string l_strWhy = l_pG->f_ReplayCheckResult();
                    std::printf("[replay] %s\n", l_strWhy.empty() ? "the game went the same way to the end (in the battle editor)" : ("the game went another way: " + l_strWhy).c_str());
                    l_iRc = l_strWhy.empty() ? 0 : 4;
                    QApplication::quit();
                });
                l_oPoll.start(200);
            });
            QApplication::exec();
        } else if (!l_oBattleShot.isEmpty()) {
            const QString l_oPng = l_oBattleShot.section(QLatin1Char(':'), 1);
            l_oW.f_SetQuiet(true);
            l_oW.f_Viewport()->f_SetScripted(true);
            l_oW.setAttribute(Qt::WA_ShowWithoutActivating);
            l_oW.move(-8000, 0);   // (off the screen, still drawn)
            l_oW.show();
            QTimer l_oPoll;
            int l_iWaited = 0;
            f_Check(l_oW.f_LoadSetup(l_oBattleShot.section(QLatin1Char(':'), 0, 0)) && l_oW.f_StartBattle(), "the setup's battle starts");
            QObject::connect(&l_oPoll, &QTimer::timeout, &l_oW, [&l_oW, &l_oPoll, &l_iWaited, l_oPng] {
                cGame* l_pG = l_oW.f_Viewport()->f_Session().f_Game();
                if (l_pG && l_pG->f_BattleCommands().f_Choosing()) {   // his turn: Attack, on the first monster
                    l_oPoll.stop();
                    l_pG->f_BattleCommands().f_PickFoe(0);
                    QTimer::singleShot(1500, &l_oW, [&l_oW, l_oPng] {
                        l_oW.grab().save(l_oPng);
                        if (auto* l_pR = l_oW.f_Viewport()->f_Session().f_Renderer()) l_pR->f_SavePNG((l_oPng + QStringLiteral("_game.png")).toStdString());
                        cGame* l_pGame = l_oW.f_Viewport()->f_Session().f_Game();
                        f_Check(l_pGame && l_pGame->f_Battle3DStage(), "the battle is on its 3D stage");
                        QTimer::singleShot(1000, &l_oW, [] { QApplication::exit(g_iFailed ? 1 : 0); });
                    });
                } else if (++l_iWaited > 200) { f_Check(false, "the hero's turn within 40 s"); QApplication::exit(1); }
            });
            l_oPoll.start(200);
            l_iRc = l_oApp.exec();
        } else if (!l_oGrabSymbols.isEmpty()) {
            l_oW.f_SetQuiet(true);
            l_iRc = l_oW.f_GrabSymbolsTab(l_oGrabSymbols.section(QLatin1Char(':'), 1), l_oGrabSymbols.section(QLatin1Char(':'), 0, 0)) ? 0 : 1;
        } else if (!l_oAutoTabShot.isEmpty()) {
            l_oW.f_SetQuiet(true);
            if (QApplication::arguments().contains(QStringLiteral("--auto-tab-go"))) {   // Start pressed first (real hidden runs): the picture 3 s later
                l_oW.f_AutoPlayTab()->findChild<QPushButton*>(QStringLiteral("autoStart"))->click();
                QEventLoop l_oWait;
                QTimer::singleShot(3000, &l_oWait, &QEventLoop::quit);
                l_oWait.exec();
            }
            if (QApplication::arguments().contains(QStringLiteral("--auto-tab-perf"))) {   // two recorded runs of a minute, for real: each one's page (docs/engine/35)
                auto* l_pTab = l_oW.f_AutoPlayTab();
                l_pTab->f_SetModeForTest(1);
                l_pTab->findChild<QSpinBox*>(QStringLiteral("autoRuns"))->setValue(2);
                l_pTab->findChild<QCheckBox*>(QStringLiteral("autoPerf"))->setChecked(true);
                l_pTab->findChild<QSpinBox*>(QStringLiteral("autoPerfMinutes"))->setValue(1);
                l_pTab->findChild<QPushButton*>(QStringLiteral("autoStart"))->click();
                QEventLoop l_oWait;
                int l_iPages = 0;
                QObject::connect(l_pTab->findChild<bed::cPerfRuns*>(), &bed::cPerfRuns::f_Done, &l_oWait, [&](bool l_bOk, const QString& l_oText) {
                    std::printf("%s: %s\n", l_bOk ? "page" : "FAILED", l_oText.toUtf8().constData());
                    if (++l_iPages == 2) l_oWait.quit();
                });
                QTimer::singleShot(240000, &l_oWait, &QEventLoop::quit);
                l_oWait.exec();
            }
            const bool l_bMode = l_oAutoTabShot.size() > 2 && l_oAutoTabShot[1] == QLatin1Char(':') && l_oAutoTabShot[0].isDigit();
            l_iRc = l_oW.f_GrabAutoPlayTab(l_bMode ? l_oAutoTabShot.mid(2) : l_oAutoTabShot, l_bMode ? l_oAutoTabShot[0].digitValue() : -1) ? 0 : 1;
        } else if (!l_oGrabWeapon.isEmpty()) {
            l_oW.f_SetQuiet(true);
            const QString l_oKey = l_oGrabWeapon.section(QLatin1Char(':'), 0, 0), l_oPng = l_oGrabWeapon.section(QLatin1Char(':'), 1);
            l_iRc = l_oW.f_SelectWeapon(l_oKey) && l_oW.f_GrabWeaponTab(l_oPng) ? 0 : 1;
            std::printf("%s\n", l_oW.f_WeaponLevelsJson(l_oKey).toStdString().c_str());
            l_oW.f_SetWeaponLevelCell(9, QStringLiteral("points"), 7);
            std::printf("after an edit: %s\n", l_oW.f_WeaponLevelsJson(l_oKey).toStdString().c_str());
        } else if (!l_oSmoke.isEmpty()) {
            l_oW.f_SetQuiet(true);
            l_oW.show();
            l_oW.f_SetInBattle(QStringLiteral("bat"), true);
            l_oW.f_SetInBattle(QStringLiteral("golem"), true);
            f_Check(l_oW.f_StartBattle(), "â–¶ Battle starts the battle");
            cBgfxViewport* l_pView = l_oW.f_Viewport();
            QTimer::singleShot(4000, &l_oW, [&l_oW, l_pView, l_oSmoke] {
                l_oW.f_RefreshLog();
                f_Check(l_oW.f_LogText().contains(QStringLiteral("start (slime + bat + golem")), "the log shows the battle's start");
                cGame* l_pG = l_pView->f_Session().f_Game();
                f_Check(l_pG && l_pG->f_BattleFoeCount() == 3, "three monsters in the battle");
                // an edit while it fights: the bat (the second) attacks every 1.5 s from now on (its move's wind-up)
                const int l_iBefore = l_pG ? l_pG->f_BattleFoeMoveMs(1) : 0;
                l_oW.f_SelectMonster(QStringLiteral("bat"));
                l_oW.f_SetMonsterNumber(QStringLiteral("atk_interval_ms"), 1500);
                const int l_iAfter = l_pG ? l_pG->f_BattleFoeMoveMs(1) : 0;
                f_Check(l_iBefore > 0 && l_iAfter > 0 && l_iAfter < l_iBefore && l_iAfter <= 1500 * 2,
                      "an attack interval typed in the form changes the running battle at once");
                l_pView->f_RunSmokeTest(l_pView->f_FrameCount() + 10, l_oSmoke);
            });
            QObject::connect(l_pView, &cBgfxViewport::f_SmokeTestDone, &l_oW, [&l_oW, l_pView, l_oSmoke] {
                l_oW.grab().save(QString(l_oSmoke).replace(QStringLiteral(".png"), QStringLiteral("_window.png")));
                if (cGame* l_pG = l_pView->f_Session().f_Game()) l_pG->f_DebugForceWin();
                QTimer::singleShot(500, &l_oW, [&l_oW] {
                    l_oW.f_RefreshLog();
                    f_Check(l_oW.f_LogText().contains(QStringLiteral(": win")), "Win now wins (the log)");
                    // auto restart: the same three monsters again, a moment later
                    QTimer::singleShot(cBattleEditorWindow::m_iAutoRestartMs + 2500, &l_oW, [&l_oW] {
                        l_oW.f_RefreshLog();
                        cGame* l_pG = l_oW.f_Viewport()->f_Session().f_Game();
                        f_Check(l_pG && l_pG->f_BattleFoeCount() == 3 && !l_oW.f_LogText().contains(QStringLiteral(": win")),
                              "the battle starts again by itself (auto restart)");
                        std::printf(g_iFailed ? "battle_editor smoke: %d failed\n" : "battle_editor smoke: all passed\n", g_iFailed);
                        QApplication::exit(g_iFailed ? 1 : 0);
                    });
                });
            });
            QTimer::singleShot(60000, &l_oW, [] { f_Check(false, "finished within 60 s"); QApplication::exit(1); });
            l_iRc = l_oApp.exec();
        } else {
            l_oW.f_Viewport()->f_SetScripted(l_bMuted);
            l_oW.show();
            if (!l_oReplay.isEmpty()) QTimer::singleShot(300, &l_oW, [&l_oW, l_oReplay] { l_oW.f_OpenReplay(l_oReplay); });
            if (!l_oReplayShot.isEmpty()) {
                l_oW.f_Viewport()->f_SetScripted(true);
                QTimer::singleShot(8000, &l_oW, [&l_oW, l_oReplayShot] {
                    l_oW.grab().save(l_oReplayShot + QStringLiteral("_window.png"));
                    if (auto* l_pR = l_oW.f_Viewport()->f_Session().f_Renderer()) l_pR->f_SavePNG((l_oReplayShot + QStringLiteral("_game.png")).toStdString());
                    QTimer::singleShot(1500, &l_oW, [] { QApplication::quit(); });
                });
            }
            l_iRc = l_oApp.exec();
        }
        Language::f_Shutdown();
    }
    toms::f_ReleaseSingletons();
    cObject::f_DumpLeaks();
    return l_iRc;
}
