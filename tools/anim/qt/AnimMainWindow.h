#pragma once

#include <QMainWindow>

class cAnimEditor;
class QAction;

// The thin host: a QMainWindow that installs the AnimEditor, adds the theme switch, keeps the
// window title / geometry and asks the editor before closing. Phase 2 replaces it with the studio
// app's plugin host.
class cAnimMainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit cAnimMainWindow(QWidget* l_pParent = nullptr);
    cAnimEditor* f_Editor() const { return m_pEditor; }
    void f_SetDarkTheme(bool l_bDark);

protected:
    void closeEvent(QCloseEvent* l_pE) override;

private:
    void f_UpdateTitle();

    cAnimEditor* m_pEditor;
    QAction *m_pDarkAct, *m_pLightAct;
};
