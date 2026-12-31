#include "title_screen.h"
#include <algorithm>

namespace toms {

// ---------------------------------------------------------------- state machine

void cTitleScreen::f_Open() {
    m_bOpen = true;
    m_ePage = eTitlePage::Menu;
    m_iMenuSel = 0;
    m_iSlotSel = 0;
    m_iSetSel = 0;
    m_iPendingSlot = 0;
    f_CloseConfirm();
    f_CloseLanguageConfirm();
    f_CloseStyleConfirm();
    f_CloseQualityConfirm();
    m_bAskFirst = m_bConfirmSong = false;
}

void cTitleScreen::f_SetPage(eTitlePage l_eP) {
    m_ePage = l_eP;
    f_CloseConfirm();          // never carry a dialog across pages
    f_CloseLanguageConfirm();
    f_CloseStyleConfirm();
    f_CloseQualityConfirm();
    m_bAskFirst = false;
    if (l_eP == eTitlePage::Continue) {
        int l_iFirst = f_FirstPlayableSlot();
        m_iSlotSel = (l_iFirst > 0) ? l_iFirst - 1 : 0;   // park on something the player can actually load
        if (m_iSlotSel >= m_iSlotCount) m_iSlotSel = std::max(0, m_iSlotCount - 1);
    } else if (l_eP == eTitlePage::Settings) {
        m_iSetSel = m_iLangIdx;
        if (m_iSetSel >= m_iLangCount) m_iSetSel = std::max(0, m_iLangCount - 1);
    }
}

int cTitleScreen::f_Selection() const {
    switch (m_ePage) {
        case eTitlePage::Menu:     return m_iMenuSel;
        case eTitlePage::Continue: return m_iSlotSel;
        case eTitlePage::Settings: return m_iSetSel;
    }
    return 0;
}

void cTitleScreen::f_SetSlotCount(int l_iN) {
    m_iSlotCount = std::max(1, std::min(l_iN, m_iMaxSlots));
    if (m_iSlotSel >= m_iSlotCount) m_iSlotSel = m_iSlotCount - 1;
}

void cTitleScreen::f_SetLanguageCount(int l_iN) {
    m_iLangCount = std::max(1, std::min(l_iN, m_iMaxLanguages));
    if (m_iLangIdx >= m_iLangCount) m_iLangIdx = m_iLangCount - 1;
    if (m_iSetSel >= m_iLangCount) m_iSetSel = m_iLangCount - 1;
}

void cTitleScreen::f_SetLanguageIndex(int l_iI) {
    if (l_iI < 0 || l_iI >= m_iLangCount) return;
    m_iLangIdx = l_iI;
    m_iSetSel = l_iI;
}

void cTitleScreen::f_SetStyleCount(int l_iN) {
    m_iStyleCount = l_iN > 1 ? l_iN : 0;              // one style = just the original: no rows to pick from
    if (m_iStyleIdx >= std::max(1, m_iStyleCount)) m_iStyleIdx = 0;
    if (m_iSetSel >= f_SettingsRowCount()) m_iSetSel = std::max(0, f_SettingsRowCount() - 1);
}

void cTitleScreen::f_SetQualityRows(int l_iCount, int l_iCurrent, unsigned l_uRestart) {
    m_iQualityCount = l_iCount > 1 ? l_iCount : 0;     // one quality = nothing to choose: no rows
    m_iQualityRow = (l_iCurrent >= 0 && l_iCurrent < m_iQualityCount) ? l_iCurrent : -1;
    m_uQualityRestart = l_uRestart;
    if (m_iSetSel >= f_SettingsRowCount()) m_iSetSel = std::max(0, f_SettingsRowCount() - 1);
}

void cTitleScreen::f_SetGraphicsRows(int l_iCount) {
    m_iGfxCount = std::max(0, l_iCount);
    if (m_iSetSel >= f_SettingsRowCount()) m_iSetSel = std::max(0, f_SettingsRowCount() - 1);
}

void cTitleScreen::f_SetStyleIndex(int l_iI) {
    if (l_iI < 0 || l_iI >= std::max(1, m_iStyleCount)) return;
    m_iStyleIdx = l_iI;
}

int cTitleScreen::f_SelectedSlotNumber() const { return m_iSlotSel + 1; }

int cTitleScreen::f_FirstPlayableSlot() const {
    for (size_t l_nI = 0; l_nI < m_vSlots.size(); l_nI++)
        if (m_vSlots[l_nI].m_bExists) return (int)l_nI + 1;
    return -1;
}

bool cTitleScreen::f_SelectedSlotExists() const {
    int l_iI = m_iSlotSel;
    return l_iI >= 0 && l_iI < (int)m_vSlots.size() && m_vSlots[l_iI].m_bExists;
}

void cTitleScreen::f_SetRunInProgress(bool l_bV) { m_bRunInProgress = l_bV; }

eTitleAction cTitleScreen::f_MoveVertical(int l_iDelta) {
    if (l_iDelta == 0) return eTitleAction::None;
    // Confirm dialogs are 2-button prompts: any direction toggles which answer is armed. (The first download's has three.)
    if (m_bAskFirst) { m_iFirstRow = ((m_iFirstRow + l_iDelta) % m_iFirstRows + m_iFirstRows) % m_iFirstRows; return eTitleAction::None; }
    if (m_bConfirmNewGame) { m_bConfirmYes = !m_bConfirmYes; return eTitleAction::None; }
    if (m_bConfirmLanguage) { m_bConfirmLangYes = !m_bConfirmLangYes; return eTitleAction::None; }
    if (m_bConfirmStyle) { m_bConfirmStyleYes = !m_bConfirmStyleYes; return eTitleAction::None; }
    if (m_bConfirmQuality) { m_bConfirmQualityYes = !m_bConfirmQualityYes; return eTitleAction::None; }
    if (m_bConfirmSong) { m_bConfirmSongYes = !m_bConfirmSongYes; return eTitleAction::None; }
    switch (m_ePage) {
        case eTitlePage::Menu: {
            int l_iN = f_MenuItemCount();
            m_iMenuSel = ((m_iMenuSel + l_iDelta) % l_iN + l_iN) % l_iN;   // menus wrap
            return eTitleAction::None;
        }
        case eTitlePage::Continue: {
            int l_iN = std::max(1, m_iSlotCount);
            m_iSlotSel = std::max(0, std::min(m_iSlotSel + l_iDelta, l_iN - 1));   // lists clamp
            return eTitleAction::None;
        }
        case eTitlePage::Settings: {
            // Just moves the highlight now -- activate()/tap opens the confirm dialog below,
            // which is what actually applies the language (see AskLanguageChange).
            int l_iN = std::max(1, f_SettingsRowCount());
            m_iSetSel = ((m_iSetSel + l_iDelta) % l_iN + l_iN) % l_iN;
            return eTitleAction::None;
        }
    }
    return eTitleAction::None;
}

eTitleAction cTitleScreen::f_MoveHorizontal(int l_iDelta) {
    if (l_iDelta == 0) return eTitleAction::None;
    if (m_bAskFirst) return f_MoveVertical(l_iDelta);
    if (m_bConfirmNewGame) { m_bConfirmYes = !m_bConfirmYes; return eTitleAction::None; }
    if (m_bConfirmLanguage) { m_bConfirmLangYes = !m_bConfirmLangYes; return eTitleAction::None; }
    if (m_bConfirmStyle) { m_bConfirmStyleYes = !m_bConfirmStyleYes; return eTitleAction::None; }
    if (m_bConfirmQuality) { m_bConfirmQualityYes = !m_bConfirmQualityYes; return eTitleAction::None; }
    if (m_bConfirmSong) { m_bConfirmSongYes = !m_bConfirmSongYes; return eTitleAction::None; }
    // Only the Settings page uses left/right: it is a 2-4 option picker, not a list.
    if (m_ePage != eTitlePage::Settings) return eTitleAction::None;
    return f_MoveVertical(l_iDelta);
}

eTitleAction cTitleScreen::f_StartRun(eTitleAction l_eA) {
    if (!m_bQualityUnchosen) return l_eA;
    m_eAfterQuality = l_eA;
    m_bAskFirst = true;
    m_iFirstRow = m_iSuggested;
    return eTitleAction::AskFirstQuality;
}

eTitleAction cTitleScreen::f_Activate() {
    // Confirm dialogs first: they are the topmost thing on screen.
    if (m_bAskFirst) {
        m_bAskFirst = m_bQualityUnchosen = false;
        m_iQualityRow = m_iFirstRow;
        return eTitleAction::SetFirstQuality;
    }
    if (m_bConfirmNewGame) {
        const bool l_bYes = m_bConfirmYes;
        const int l_iSlot = m_iConfirmSlot;
        f_CloseConfirm();
        if (l_bYes) { m_iPendingSlot = l_iSlot; return f_StartRun(eTitleAction::StartNewGameInSlot); }
        return eTitleAction::DismissNewGameConfirm;
    }
    if (m_bConfirmLanguage) {
        const bool l_bYes = m_bConfirmLangYes;
        const int l_iIdx = m_iConfirmLangIdx;
        f_CloseLanguageConfirm();
        if (l_bYes) { m_iLangIdx = l_iIdx; return eTitleAction::SetLanguage; }
        return eTitleAction::DismissLanguageConfirm;
    }
    if (m_bConfirmStyle) {
        const bool l_bYes = m_bConfirmStyleYes;
        const int l_iIdx = m_iConfirmStyleIdx;
        f_CloseStyleConfirm();
        if (l_bYes) { m_iStyleIdx = l_iIdx; return eTitleAction::SetArtStyle; }
        return eTitleAction::DismissStyleConfirm;
    }
    if (m_bConfirmQuality) {
        const bool l_bYes = m_bConfirmQualityYes;
        const int l_iRow = m_iConfirmQualityRow;
        f_CloseQualityConfirm();
        if (l_bYes) { m_iQualityRow = l_iRow; return eTitleAction::SetQuality; }
        return eTitleAction::DismissQualityConfirm;
    }
    if (m_bConfirmSong) {
        m_bConfirmSong = false;
        return m_bConfirmSongYes ? eTitleAction::DownloadSong : eTitleAction::DismissSong;
    }
    switch (m_ePage) {
        case eTitlePage::Menu:
            switch (m_iMenuSel) {
                case 0: return f_StartRun(eTitleAction::NewGame);
                case 1: f_SetPage(eTitlePage::Continue); return eTitleAction::OpenContinue;
                case 2: f_SetPage(eTitlePage::Settings); return eTitleAction::OpenSettings;
                case 3: return eTitleAction::PressSong;
                default: return eTitleAction::None;
            }
        case eTitlePage::Continue: {
            if (m_iSlotSel < 0 || m_iSlotSel >= m_iSlotCount) return eTitleAction::None;
            const int l_iSlot = m_iSlotSel + 1;
            // damaged: nothing loads, and a new game must not write over what may still be recovered from the file
            if (m_iSlotSel < (int)m_vSlots.size() && m_vSlots[m_iSlotSel].m_bDamaged) return eTitleAction::None;
            if (!f_SelectedSlotExists()) {
                // Empty slot: ask before starting a new game here (owner's report: this used to
                // do nothing at all, which read as a broken button).
                m_bConfirmNewGame = true;
                m_iConfirmSlot = l_iSlot;
                m_bConfirmYes = true;      // "Yes, start a new game" is the default action
                m_iPendingSlot = l_iSlot;
                return eTitleAction::AskNewGameInSlot;
            }
            m_iPendingSlot = l_iSlot;
            return f_StartRun(eTitleAction::LoadSlot);
        }
        case eTitlePage::Settings: {
            if (m_iSetSel < 0 || m_iSetSel >= f_SettingsRowCount()) return eTitleAction::None;
            if (m_bControlsRow && m_iSetSel == f_SettingsRowCount() - 1) return eTitleAction::OpenControls;
            if (m_iSetSel >= m_iLangCount + m_iStyleCount + m_iQualityCount) {   // a Graphics row: its next choice, at once
                m_iGfxRow = m_iSetSel - m_iLangCount - m_iStyleCount - m_iQualityCount;
                return eTitleAction::CycleGraphics;
            }
            if (m_iSetSel >= m_iLangCount + m_iStyleCount) {   // a Graphics quality row: the current one does nothing
                const int l_iRow = m_iSetSel - m_iLangCount - m_iStyleCount;
                if (l_iRow == m_iQualityRow) return eTitleAction::None;
                if (l_iRow >= 32 || !(m_uQualityRestart & (1u << l_iRow))) { m_iQualityRow = l_iRow; return eTitleAction::SetQuality; }
                m_bConfirmQuality = true;
                m_iConfirmQualityRow = l_iRow;
                m_bConfirmQualityYes = true;
                return eTitleAction::AskQualityChange;
            }
            if (m_iSetSel >= m_iLangCount) {   // an art style row
                m_bConfirmStyle = true;
                m_iConfirmStyleIdx = m_iSetSel - m_iLangCount;
                m_bConfirmStyleYes = true;
                return eTitleAction::AskStyleChange;
            }
            m_bConfirmLanguage = true;
            m_iConfirmLangIdx = m_iSetSel;
            m_bConfirmLangYes = true;      // "Yes, switch" is the default action
            return eTitleAction::AskLanguageChange;
        }
    }
    return eTitleAction::None;
}

eTitleAction cTitleScreen::f_Cancel() {
    if (m_bAskFirst) { m_bAskFirst = false; return eTitleAction::DismissFirstQuality; }
    if (m_bConfirmNewGame) { f_CloseConfirm(); return eTitleAction::DismissNewGameConfirm; }
    if (m_bConfirmLanguage) { f_CloseLanguageConfirm(); return eTitleAction::DismissLanguageConfirm; }
    if (m_bConfirmStyle) { f_CloseStyleConfirm(); return eTitleAction::DismissStyleConfirm; }
    if (m_bConfirmQuality) { f_CloseQualityConfirm(); return eTitleAction::DismissQualityConfirm; }
    if (m_bConfirmSong) { m_bConfirmSong = false; return eTitleAction::DismissSong; }
    if (m_ePage == eTitlePage::Continue || m_ePage == eTitlePage::Settings) {
        m_ePage = eTitlePage::Menu;
        return eTitleAction::Back;
    }
    return eTitleAction::None;   // caller decides what Esc means on the Menu page
}

// A tap on row `row` of the current page (-1 = the Back button). The UI draws the rows in the
// same order as rows()/the keyboard cursor, so a row index is all a click needs.
eTitleAction cTitleScreen::f_ClickRow(int l_iRow) {
    if (f_AnyConfirmOpen()) return eTitleAction::None;   // a dialog is up: answer it
    if (l_iRow < 0) return m_ePage == eTitlePage::Menu ? eTitleAction::None : f_Cancel();
    switch (m_ePage) {
        case eTitlePage::Menu:
            if (l_iRow >= f_MenuItemCount()) return eTitleAction::None;
            m_iMenuSel = l_iRow;
            return f_Activate();
        case eTitlePage::Continue:
            if (l_iRow >= m_iSlotCount) return eTitleAction::None;
            m_iSlotSel = l_iRow;
            return f_Activate();
        case eTitlePage::Settings:
            if (l_iRow >= f_SettingsRowCount()) return eTitleAction::None;
            m_iSetSel = l_iRow;
            return f_Activate();
    }
    return eTitleAction::None;
}

void cTitleScreen::f_HoverRow(int l_iRow) {
    if (f_AnyConfirmOpen() || l_iRow < 0) return;
    switch (m_ePage) {
        case eTitlePage::Menu:     if (l_iRow < f_MenuItemCount()) m_iMenuSel = l_iRow; break;
        case eTitlePage::Continue: if (l_iRow < m_iSlotCount) m_iSlotSel = l_iRow; break;
        case eTitlePage::Settings: if (l_iRow < f_SettingsRowCount()) m_iSetSel = l_iRow; break;
    }
}

eTitleAction cTitleScreen::f_AnswerFirstQuality(int l_iRow) {
    if (!m_bAskFirst || l_iRow < 0 || l_iRow >= m_iFirstRows) return eTitleAction::None;
    m_iFirstRow = l_iRow;
    return f_Activate();
}

eTitleAction cTitleScreen::f_AnswerConfirm(bool l_bYes) {
    if (m_bAskFirst) { m_iFirstRow = l_bYes ? 0 : 1; return f_Activate(); }
    if (m_bConfirmNewGame) { m_bConfirmYes = l_bYes; return f_Activate(); }
    if (m_bConfirmLanguage) { m_bConfirmLangYes = l_bYes; return f_Activate(); }
    if (m_bConfirmStyle) { m_bConfirmStyleYes = l_bYes; return f_Activate(); }
    if (m_bConfirmQuality) { m_bConfirmQualityYes = l_bYes; return f_Activate(); }
    if (m_bConfirmSong) { m_bConfirmSongYes = l_bYes; return f_Activate(); }
    return eTitleAction::None;
}

} // namespace toms
