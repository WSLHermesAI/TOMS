// actor_form.h -- the right side of the actor editor: what is bound to the clip that plays, the weapon in the hand, the arrow, and
// the fighter as a whole. Every row reads and writes one field of the fighter (sActorDef); what is made here goes into the file
// through cActorEditor, a field's changes in one go as one step of undo.
#pragma once
#include <QScrollArea>
#include <QTimer>

#include <functional>
#include <string>
#include <vector>

class QCheckBox;
class QComboBox;
class QFormLayout;
class QLabel;
class QListWidget;
class QPushButton;
class QToolButton;
class QVBoxLayout;

namespace toms {
struct sActorAttach;
struct sActorDef;
struct sActorEvent;
}

namespace toms::next {
class cActorEditor;
class cNumberBox;

class cActorForm : public QScrollArea {
public:
    explicit cActorForm(cActorEditor& l_oEditor);
    void f_Show();                                                 // what the fighter's data says now, in the language chosen
    std::function<void()> m_fnChanged;                             // the fighter was changed here, or another event picked

    // ---- the clip's events, also changed on the time line
    int f_Picked() const { return m_iPicked; }                     // -1: none
    void f_PickEvent(int l_iAt);
    std::vector<sActorEvent> f_Events() const;                     // of the clip that plays, by time
    void f_MoveMark(int l_iMark, int l_iMs);                       // -1: the blow
    void f_EndEdit();                                              // what comes next is a new step of undo
    static QString f_WordsFor(const sActorEvent& l_oE, bool l_bShort);

    cNumberBox* f_EventMs() const { return m_pEventMs; }           // (the self-test)
    cNumberBox* f_BlowMs() const { return m_pBlowMs; }

private:
    // A field of the fighter; null: it has none now, and its row is not shown
    template <typename T> using fnField = std::function<T*(sActorDef&)>;
    struct sRange { double m_dMin, m_dMax, m_dStep; int m_iDecimals; QString m_oBefore, m_oAfter; };

    void f_BuildClip(QVBoxLayout* l_pIn);
    void f_BuildEvent(QVBoxLayout* l_pIn);
    void f_BuildWeapon(QVBoxLayout* l_pIn);
    void f_BuildArrow(QVBoxLayout* l_pIn);
    void f_BuildFighter(QVBoxLayout* l_pIn);
    void f_ShowClip(const sActorDef& l_oD);
    QToolButton* f_Section(QVBoxLayout* l_pIn, const QString& l_oTitle, bool l_bOpen, QFormLayout*& l_pForm);

    template <typename T> cNumberBox* f_Number(QFormLayout* l_pForm, const QString& l_oLabel, const QString& l_oHelp, const sRange& l_oR, fnField<T> l_fnAt);
    void f_Three(QFormLayout* l_pForm, const QString& l_oLabel, const QString& l_oHelp, const sRange& l_oR, fnField<float> l_fnFirst);
    void f_Name(QFormLayout* l_pForm, const QString& l_oLabel, const QString& l_oHelp, std::function<std::vector<std::string>()> l_fnNames,
                std::function<QString()> l_fnEmpty, fnField<std::string> l_fnAt);
    void f_Tick(QFormLayout* l_pForm, const QString& l_oLabel, const QString& l_oHelp, fnField<bool> l_fnAt);

    void f_Change(const void* l_pField, const std::function<void(sActorDef&)>& l_fnDo);
    void f_AddEvent(const char* l_pszDo, const std::string& l_strName);
    sActorEvent* f_PickedIn(sActorDef& l_oD) const;
    sActorAttach* f_AttachIn(sActorDef& l_oD) const;
    std::string f_Clip() const;

    cActorEditor& m_oEd;
    std::vector<std::function<void(sActorDef&)>> m_vRows;          // each shows its field
    int m_iPicked = -1, m_iAttach = 0;
    bool m_bShowing = false;
    const void* m_pLastField = nullptr;
    QTimer m_oEndEdit;

    QLabel *m_pTitle, *m_pArrowLands, *m_pNoEvents, *m_pHeld, *m_pArrowModel, *m_pModel;
    QCheckBox *m_pBlow, *m_pLoops;
    cNumberBox *m_pBlowMs, *m_pStep, *m_pEventMs;
    QPushButton *m_pUseArrow, *m_pTry, *m_pRemove, *m_pNock, *m_pRelease;
    QListWidget* m_pEvents;
    QComboBox* m_pAttach;
    QWidget *m_pClipPart, *m_pEventPart, *m_pArrowRow;
    QToolButton *m_pWeaponHead, *m_pArrowHead;
};

}  // namespace toms::next
