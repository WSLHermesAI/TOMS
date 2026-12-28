// actor_window.h -- the actor editor's window (Qt, 中文 / English): who and which clip on the left, the picture with the time line under
// it in the middle, what is bound on the right (cActorForm). It shows cActorEditor's data and hands it what is chosen.
#pragma once
#include <QColor>
#include <QMainWindow>

#include <string>
#include <vector>

class QAction;
class QCheckBox;
class QLabel;
class QListWidget;
class QPushButton;
class QSpinBox;

namespace toms::next {
class cActorEditor;
class cActorForm;
class cActorLine;
class cActorView;
class cNameBox;
struct sPlaceMark;

class cActorWindow : public QMainWindow {
public:
    explicit cActorWindow(cActorEditor& l_oEditor);
    ~cActorWindow() override;
    bool f_Start(const std::string& l_strAssetDir, const std::string& l_strRenderer, bool l_bHidden, std::string& l_strError);
    void f_ShowAll();                                              // everything but the picture, again
    void f_PictureOnly();                                          // nothing but the picture (--no-ui)
    void f_ShowPlaces(bool l_bOn);
    QImage f_Grab(const QImage& l_oPicture);                       // the window, with that picture of bgfx's in its place

    cActorView* f_View() const { return m_pView; }
    cActorLine* f_Line() const { return m_pLine; }
    cActorForm* f_Form() const { return m_pForm; }
    void f_Undo();
    void f_Redo();
    bool f_Save();

protected:
    void closeEvent(QCloseEvent* l_pE) override;
    bool eventFilter(QObject* l_pO, QEvent* l_pE) override;       // space and the arrow keys, wherever the focus is

private:
    void f_BuildMenus();
    QWidget* f_BuildLeft();
    QWidget* f_BuildMiddle();
    void f_ShowLeft();
    void f_ShowLine();
    void f_ShowTime();                                             // each frame
    QString f_LabelOf(int l_iWho) const;
    QString f_Shown(const std::string& l_strId) const;             // a monster's or weapon's name, with its id
    std::vector<sPlaceMark> f_Marks() const;

    cActorEditor& m_oEd;
    cActorView* m_pView;
    cActorLine* m_pLine;
    cActorForm* m_pForm;
    QWidget *m_pLeft, *m_pLow, *m_pLevelRow;
    cNameBox *m_pWho, *m_pTarget;
    QSpinBox* m_pLevel;
    QLabel *m_pState, *m_pAbout, *m_pBad, *m_pTime;
    QListWidget* m_pClips;
    QPushButton* m_pPlay;
    QCheckBox* m_pPlaces;
    QAction *m_pSave, *m_pUndo, *m_pRedo;
    QString m_oSaid;                                               // why the last save failed
    bool m_bSaved = false, m_bShowsPaused = false, m_bShowing = false;
};

}  // namespace toms::next
