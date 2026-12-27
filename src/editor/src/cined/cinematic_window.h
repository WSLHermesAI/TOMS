// cinematic_window.h -- cinematic_editor: a story cinematic made beside the running game (docs/gameplay/48_CINEMATIC_STORY.md §6).
//   left:   the scenes, and the open one's parts: its people, its marks, its steps
//   middle: the game's own picture of the scene at the play head (cCinemaSystem::f_Preview), play / pause, and the step's time line
//   right:  the picked part's values, and what the scene uses (red: the game does not have it)
// Every change shows in the picture at once and can be undone. Saving writes assets/data/cinematics/<folder>/<id>.json.
#pragma once
#include "scene_doc.h"

#include <QMainWindow>
#include <QTimer>

#include <memory>

class cAutoBackup;
class cBgfxViewport;
class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;
namespace bed { class cAspectBox; }
namespace toms { class cCinemaSystem; }

namespace cined {
class cCameraHand;
class cPropertyPanel;
class cTimeLine;

// What is picked in the scene
struct sPick {
    enum class eKind { Scene, Person, Mark, Step, Cue };
    eKind m_eKind = eKind::Scene;
    std::string m_strName;           // a person, a mark
    int m_iStep = 0, m_iTrack = 0, m_iCue = 0;
};

class cCinematicWindow : public QMainWindow {
    Q_OBJECT
public:
    cCinematicWindow();
    ~cCinematicWindow() override;

    bool f_Open(const QString& l_oName);
    bool f_New(const QString& l_oName);
    bool f_Save();

    // ---- the parts (the self-test and the smoke test use them too)
    void f_SetQuiet(bool l_bQ) { m_bQuiet = l_bQ; }    // no message boxes
    cSceneDoc& f_Doc() { return *m_upDoc; }
    cBgfxViewport* f_Viewport() const { return m_pView; }
    cTimeLine* f_Line() const { return m_pLine; }
    cPropertyPanel* f_Panel() const { return m_pPanel; }
    void f_Pick(const sPick& l_oP);
    const sPick& f_Picked() const { return m_oPick; }
    void f_SeekTo(int l_iMs);
    void f_Play(bool l_bOn);
    bool f_Playing() const { return m_bPlaying; }
    void f_AddCue(int l_iTrack);
    void f_AddStep();
    void f_AddPerson();
    void f_AddMark();
    void f_Duplicate();
    void f_Delete();
    void f_MoveStep(int l_iBy);
    void f_TakeView();                                 // the picture as it stands: a camera cue "free"
    int f_MissingCount() const { return m_iMissing; }
    toms::cCinemaSystem* f_Cinema() const;             // null: the game does not run yet

protected:
    void closeEvent(class QCloseEvent* l_pE) override;

private:
    void f_BuildMenus();
    QWidget* f_BuildLeft();
    QWidget* f_BuildMiddle();
    QWidget* f_BuildRight();
    void f_Changed();                                  // the scene changed: every part shows it
    void f_ShowTree();
    void f_ShowPanel();
    void f_ShowUses();
    void f_ShowPicture();                              // the game shows the play head's moment (a little later, once)
    void f_StartGame();
    void f_Tick();
    void f_SetField(const std::string& l_strKey, const ojson& l_jV);
    void f_SetWhole(const ojson& l_jV);
    ojson* f_PartOf(ojson& l_jScene, const sPick& l_oP) const;    // the picked part inside this scene; null: gone
    bool f_LetGo();                                    // unsaved changes: save, drop or stay
    void f_Say(const QString& l_oText);
    void f_Warn(const QString& l_oText);
    std::string f_FreeName(const char* l_pszStart, const ojson& l_jIn) const;

    sCatalog m_oCatalog;
    std::unique_ptr<cSceneDoc> m_upDoc;
    sPick m_oPick;
    bool m_bQuiet = false, m_bPlaying = false, m_bShowing = false, m_bGameUp = false;
    int m_iMissing = 0;
    QString m_oFloor;                                  // the floor the game stands on now
    QString m_oScratch;                                // the scenario that starts it (Build/tmp/cinematic_editor)

    cBgfxViewport* m_pView = nullptr;
    bed::cAspectBox* m_pBox = nullptr;
    cCameraHand* m_pHand = nullptr;
    cTimeLine* m_pLine = nullptr;
    cPropertyPanel* m_pPanel = nullptr;
    cAutoBackup* m_pBackup = nullptr;
    QComboBox* m_pScenes = nullptr;
    QTreeWidget* m_pTree = nullptr;
    QListWidget* m_pUses = nullptr;
    QLabel* m_pWhere = nullptr;                        // step, moment
    QLabel* m_pPlayedBy = nullptr;
    QPushButton* m_pPlay = nullptr;
    QPushButton* m_pHandButton = nullptr;
    QTimer m_oTick, m_oPicture;
};

}  // namespace cined
