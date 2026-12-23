// actor_panels.h -- the binding editor's windows (ImGui): who and which clip, the time line, what is bound to the clip, and how the
// weapon and the arrow sit. They only show and change cActorEditor's data; playing and drawing are its own.
#pragma once
#include "actor_editor.h"

#include <string>
#include <vector>

struct ImVec2;

namespace toms::next {

class cActorPanels {
public:
    explicit cActorPanels(cActorEditor& l_oEditor) : m_oEd(l_oEditor) {}
    void f_Draw(float l_fScale, uint32_t l_uW, uint32_t l_uH);
    const sFree& f_FreePart() const { return m_oFree; }
    void f_Shortcuts();                                            // space, the arrow keys, ctrl+S/Z/Y
    void f_Save();
    void f_AskToQuit() { m_bAskQuit = true; }                      // not saved: ask first
    bool f_Quit() const { return m_bQuit; }

private:
    void f_Left(float l_fW, float l_fH);
    void f_Right(float l_fX, float l_fW, float l_fH);
    void f_Bottom(float l_fX, float l_fW, float l_fY, float l_fH);
    void f_TimeLine(float l_fW, float l_fH);                       // (actor_timeline.cpp)
    void f_Events();
    bool f_EventRow(sActorEvent& l_oE, int l_iAt, bool& l_bDelete);
    void f_ClipNumbers();
    void f_WeaponPart();
    void f_ArrowPart();
    void f_FighterPart();
    void f_Marks();                                                // the places in the scene
    void f_QuitBox();
    bool f_Name(const char* l_pszLabel, std::string& l_strValue, const std::vector<std::string>& l_vNames, const char* l_pszEmpty);
    void f_Help(const char* l_pszText);
    std::vector<sActorEvent> f_ClipEvents() const;
    void f_SetClipEvents(std::vector<sActorEvent> l_vE);

    cActorEditor& m_oEd;
    float m_fScale = 1.0f;
    sFree m_oFree;
    int m_iPicked = -1;                                            // the event picked
    int m_iDragged = -2;                                           // on the time line: an event, -1 the blow, -2 nothing, -3 the time
    bool m_bShowPlaces = false, m_bAskQuit = false, m_bQuit = false;
    std::string m_strSaid;                                         // the last save or its error
    std::string m_strFind;                                         // in a list of names
};

}  // namespace toms::next
