// scenarios_tab.h -- the battle editor's Scenarios tab (it was toms_editor's Scenarios dock until 2026-10-31;
// docs/gameplay/08_TEST_SCENARIOS.md): the test setups, tests/scenarios, the downloaded ones and a folder chosen by hand,
// with a filter. A double-click asks the window to play one.
#pragma once
#include <QString>
#include <QStringList>
#include <QWidget>

#include <functional>

class QLabel;
class QLineEdit;
class QPoint;
class QTreeWidget;
class QTreeWidgetItem;

namespace bed {

class cScenariosTab : public QWidget {
public:
    // l_oRoot: the repository's tests/scenarios; l_oSetupsDir: the battle editor's setups
    cScenariosTab(const QString& l_oRoot, const QString& l_oSetupsDir, QWidget* l_pParent = nullptr);
    std::function<void(const QString&)> m_fnPlay;   // a scenario's folder, or a setup's file

    void f_Fill();                                // the folders read again
    int f_Count() const;                          // all listed, the filter or not
    void f_SetFilter(const QString& l_oText);     // the filter box
    QStringList f_Shown() const;                  // the rows the filter leaves

private:
    void f_AddRoot(const QString& l_oDir, const QString& l_oTitle);
    void f_AddRow(QTreeWidgetItem* l_pGroup, const QString& l_oPath, bool l_bFile);
    void f_ApplyFilter();
    void f_Play(QTreeWidgetItem* l_pIt);
    void f_PlayFirstShown();
    void f_OpenFolder();
    void f_Menu(const QPoint& l_oPos);
    QString m_oRoot, m_oSetupsDir;
    QString m_oExtraDir;                          // "Open scenario folder...": a folder of scenarios outside tests/
    QTreeWidget* m_pList = nullptr;
    QLineEdit* m_pFilter = nullptr;
    QLabel* m_pCount = nullptr;
};

}  // namespace bed
