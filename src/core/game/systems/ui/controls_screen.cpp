// controls_screen.cpp -- see controls_screen.h.
#include "controls_screen.h"

#include "controls.h"
#include "field_keys.h"
#include "game_helpers.h"
#include "game_names.h"
#include "game_settings.h"
#include "localization.h"
#include "text_keys.h"
#include "ui_names.h"
#include "ui_state.h"

#include <json.hpp>

#include <algorithm>

namespace toms {

using game_detail::f_TrParam;

std::vector<cControlsScreen::sRow> cControlsScreen::f_Rows() const {
    std::vector<sRow> l_vOut;
    static const struct { eControlPlace m_ePlace; const char* m_pszSection; } l_arrPlaces[] = {
        {eControlPlace::Walk, CONTROLS_TEXT::g_pszSectionWalk}, {eControlPlace::Battle, CONTROLS_TEXT::g_pszSectionBattle}, {eControlPlace::Always, CONTROLS_TEXT::g_pszSectionAlways}};
    const auto& l_vA = m_oControls.f_Actions();
    for (const auto& l_oP : l_arrPlaces) {
        const char* l_pszSection = l_oP.m_pszSection;
        for (size_t l_nI = 0; l_nI < l_vA.size(); l_nI++) {
            if (l_vA[l_nI].m_ePlace != l_oP.m_ePlace) continue;
            l_vOut.push_back({eRow::Action, (int)l_nI, l_pszSection});
            l_pszSection = nullptr;   // (the first row carries the heading)
        }
    }
    l_vOut.push_back({eRow::Swipe, -1, CONTROLS_TEXT::g_pszSectionTouch});
    l_vOut.push_back({eRow::TouchPad, -1, nullptr});
    l_vOut.push_back({eRow::Reset, -1, nullptr});
    return l_vOut;
}

std::string cControlsScreen::f_ActionName(int l_iAction) const {
    if (l_iAction < 0 || l_iAction >= (int)m_oControls.f_Actions().size()) return std::string();
    return m_oLocale.f_Tr(key_prefix::g_pszControlsAct + m_oControls.f_Actions()[(size_t)l_iAction].m_strId);
}

std::string cControlsScreen::f_KeysText(int l_iAction, bool l_bPad) const {
    std::string l_strOut;
    for (const std::string& l_strK : m_oControls.f_KeysOf(l_iAction, l_bPad)) l_strOut += (l_strOut.empty() ? "" : " / ") + m_oControls.f_Label(l_strK);
    return l_strOut.empty() ? m_oLocale.f_Tr(CONTROLS_TEXT::g_pszNone) : l_strOut;
}

void cControlsScreen::f_Open() {
    m_bOpen = true;
    m_bCapture = false;
    m_iRow = m_iCol = 0;
    m_strNote.clear();
    f_Tell(eControlsEvent::Picked);
}

void cControlsScreen::f_Close() {
    if (!m_bOpen) return;
    m_bOpen = m_bCapture = false;
    f_Tell(eControlsEvent::Closed);
}

void cControlsScreen::f_Move(int l_iDx, int l_iDy) {
    if (!m_bOpen || m_bCapture) return;
    const int l_iN = (int)f_Rows().size();
    if (l_iDy != 0) m_iRow = ((m_iRow + l_iDy) % l_iN + l_iN) % l_iN;
    if (l_iDx == 0) return;
    if (f_Rows()[(size_t)m_iRow].m_eKind == eRow::Action) m_iCol = l_iDx > 0 ? 1 : 0;
    else if (f_Rows()[(size_t)m_iRow].m_eKind != eRow::Reset) f_Confirm();   // an option: its next choice
}

void cControlsScreen::f_Confirm() {
    if (!m_bOpen || m_bCapture) return;
    const std::vector<sRow> l_vRows = f_Rows();
    if (m_iRow < 0 || m_iRow >= (int)l_vRows.size()) return;
    m_strNote.clear();
    switch (l_vRows[(size_t)m_iRow].m_eKind) {
        case eRow::Action: m_bCapture = true; f_Tell(eControlsEvent::Picked); return;
        case eRow::Swipe: m_oSettings.m_bSwipeReversed = !m_oSettings.m_bSwipeReversed; break;
        case eRow::TouchPad: m_oSettings.m_iTouchPad = (m_oSettings.m_iTouchPad + 1) % 3; break;
        case eRow::Reset:
            m_oControls.f_Reset();
            m_oSettings.m_bSwipeReversed = false;
            m_oSettings.m_iTouchPad = 0;
            m_oSettings.m_jControls = nlohmann::json::object();
            m_strNote = m_oLocale.f_Tr(CONTROLS_TEXT::g_pszResetDone);
            break;
    }
    f_Tell(eControlsEvent::Changed);
}

void cControlsScreen::f_Back() {
    if (m_bCapture) { m_bCapture = false; f_Tell(eControlsEvent::Picked); }
    else f_Close();
}

void cControlsScreen::f_Key(const std::string& l_strKey) {
    if (!m_bCapture) return;
    if (l_strKey == field::g_pszEsc) { f_Back(); return; }
    const std::vector<sRow> l_vRows = f_Rows();
    const int l_iAction = l_vRows[(size_t)std::clamp(m_iRow, 0, (int)l_vRows.size() - 1)].m_iAction;
    const sControlBound l_oB = m_oControls.f_Bind(l_iAction, l_strKey);
    if (l_oB.m_eDone == eControlBind::Unknown) return;   // not a key an action can have: still waiting
    m_bCapture = false;
    const bool l_bPad = cControls::f_IsPad(l_strKey);
    const std::string l_strLabel = m_oControls.f_Label(l_strKey);
    if (l_oB.m_eDone == eControlBind::Fixed) {
        m_strNote = f_TrParam(m_oLocale.f_Tr(CONTROLS_TEXT::g_pszFixed), field::g_pszKey, l_strLabel);
        f_Tell(eControlsEvent::Refused);
        return;
    }
    m_iCol = l_bPad ? 1 : 0;
    m_strNote = m_oLocale.f_Tr(l_oB.m_eDone == eControlBind::Swapped ? CONTROLS_TEXT::g_pszSwapped : CONTROLS_TEXT::g_pszBound);
    m_strNote = f_TrParam(f_TrParam(m_strNote, field::g_pszAction, f_ActionName(l_iAction)), field::g_pszKey, l_strLabel);
    if (l_oB.m_iOther >= 0) m_strNote = f_TrParam(f_TrParam(m_strNote, field::g_pszOther, f_ActionName(l_oB.m_iOther)), field::g_pszOld, f_KeysText(l_oB.m_iOther, l_bPad));
    m_oSettings.m_jControls = m_oControls.f_PlayerJson();
    f_Tell(eControlsEvent::Changed);
}

bool cControlsScreen::f_Event(const std::string& l_strName, int l_iArg) {
    if (l_strName != ui::g_pszCtlCell && l_strName != ui::g_pszCtlHover && l_strName != ui::g_pszCtlBack) return false;
    if (!m_bOpen) return true;
    if (l_strName == ui::g_pszCtlBack) { f_Back(); return true; }
    if (m_bCapture || l_iArg < 0 || l_iArg / 2 >= (int)f_Rows().size()) return true;
    m_iRow = l_iArg / 2;
    m_iCol = l_iArg % 2;
    if (l_strName == ui::g_pszCtlCell) f_Confirm();
    return true;
}

void cControlsScreen::f_Build(sUiControls& l_oOut) const {
    if (!m_bOpen) return;
    const cLocale& l_oL = m_oLocale;
    l_oOut.m_bVisible = true;
    l_oOut.m_strTitle = l_oL.f_Tr(CONTROLS_TEXT::g_pszTitle);
    l_oOut.m_strColKeys = l_oL.f_Tr(CONTROLS_TEXT::g_pszColKeys);
    l_oOut.m_strColPad = l_oL.f_Tr(CONTROLS_TEXT::g_pszColPad);
    l_oOut.m_strBack = l_oL.f_Tr(MENU_TEXT::g_pszBack);
    l_oOut.m_strNote = m_strNote.empty() ? l_oL.f_Tr(CONTROLS_TEXT::g_pszHint) : m_strNote;
    l_oOut.m_bNews = !m_strNote.empty();
    const std::vector<sRow> l_vRows = f_Rows();
    for (size_t l_nI = 0; l_nI < l_vRows.size(); l_nI++) {
        const sRow& l_oR = l_vRows[l_nI];
        sUiControlRow l_oOutRow;
        if (l_oR.m_pszSection) l_oOutRow.m_strSection = l_oL.f_Tr(l_oR.m_pszSection);
        const bool l_bHere = (int)l_nI == m_iRow;
        l_oOutRow.m_bAction = l_oR.m_eKind == eRow::Action;
        l_oOutRow.m_bSelected = l_bHere && !l_oOutRow.m_bAction;
        l_oOutRow.m_bKeysSelected = l_bHere && l_oOutRow.m_bAction && m_iCol == 0;
        l_oOutRow.m_bPadSelected = l_bHere && l_oOutRow.m_bAction && m_iCol == 1;
        switch (l_oR.m_eKind) {
            case eRow::Action:
                l_oOutRow.m_strLabel = f_ActionName(l_oR.m_iAction);
                l_oOutRow.m_strKeys = f_KeysText(l_oR.m_iAction, false);
                l_oOutRow.m_strPad = f_KeysText(l_oR.m_iAction, true);
                break;
            case eRow::Swipe:
                l_oOutRow.m_strLabel = l_oL.f_Tr(CONTROLS_TEXT::g_pszSwipe);
                l_oOutRow.m_strKeys = l_oL.f_Tr(m_oSettings.m_bSwipeReversed ? CONTROLS_TEXT::g_pszSwipeReversed : CONTROLS_TEXT::g_pszSwipeNormal);
                break;
            case eRow::TouchPad: {
                static const char* const l_arrWays[3] = {CONTROLS_TEXT::g_pszPadAuto, CONTROLS_TEXT::g_pszPadOn, CONTROLS_TEXT::g_pszPadOff};
                l_oOutRow.m_strLabel = l_oL.f_Tr(CONTROLS_TEXT::g_pszTouchPad);
                l_oOutRow.m_strKeys = l_oL.f_Tr(l_arrWays[std::clamp(m_oSettings.m_iTouchPad, 0, 2)]);
                break;
            }
            case eRow::Reset: l_oOutRow.m_strLabel = l_oL.f_Tr(CONTROLS_TEXT::g_pszReset); break;
        }
        l_oOut.m_vRows.push_back(l_oOutRow);
    }
    if (!m_bCapture) return;
    l_oOut.m_bCapture = true;
    l_oOut.m_strCaptureTitle = f_ActionName(l_vRows[(size_t)m_iRow].m_iAction);
    l_oOut.m_strCaptureBody = l_oL.f_Tr(CONTROLS_TEXT::g_pszPress);
    l_oOut.m_strCaptureCancel = l_oL.f_Tr(CONTROLS_TEXT::g_pszPressCancel);
}

}  // namespace toms
