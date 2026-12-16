// setups_bar.h -- the battle editor's bottom bar (bed_window.h): the test setups (tools/battle_editor/setups/<name>.json:
// editor files, not tests), filtered, loaded and saved.
#pragma once
#include "battle_data.h"   // bed::sHooks

#include <QWidget>

class QComboBox;
class QLabel;
class QLineEdit;

namespace bed {

class cSetupsBar : public QWidget {
public:
    cSetupsBar(const QString& l_oSetupsDir, const sHooks& l_oHooks, QWidget* l_pParent = nullptr);
    std::function<sSetup()> m_fnCurrent;               // the setup as the window has it now
    std::function<void(const sSetup&)> m_fnApply;      // a loaded setup: into the window
    std::function<void()> m_fnStart;                   // Load starts its battle
    std::function<void()> m_fnSaved;                   // one more file

    void f_Fill();
    QString f_Name() const;                            // the one chosen
    void f_SetFilter(const QString& l_oText);          // the filter box beside the list
    QStringList f_Names() const;                       // the setups the list shows now
    bool f_SaveAs(const QString& l_oName);
    bool f_Load(const QString& l_oName);

private:
    QString m_oDir;
    sHooks m_oHooks;
    QComboBox* m_pSetups = nullptr;
    QLineEdit* m_pFilter = nullptr;
    QLabel* m_pCount = nullptr;
};

}  // namespace bed
