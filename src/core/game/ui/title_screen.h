// title_screen.h — the title phase (Boot screen): New Game / Continue / Settings.
//
// Owns only the *state machine* of the title phase — which page is showing, what is
// highlighted, and what the player asked for. Everything with side effects (resetting the
// player, loading a stage, loading/writing a slot, switching language) is done by Game, which
// receives a TitleAction from activate()/cancel()/clickRow() and acts on it. That split is what
// lets title_screen_test exercise the whole flow headlessly, with no renderer or UI.
//
// Pages:
//   Menu     -> New Game | Continue | Settings | the song (docs/gameplay/52)
//   Continue -> one row per save slot (data/save/slotN.json) + Back
//   Settings -> language rows, then art style rows (only when there is more than one style), the Graphics
//               quality rows, the Graphics rows, Controls + Back
//
// game_state.h already names these screens (GameState::MainMenu / GameState::Settings) and
// already allows MainMenu -> {StageSelect, Settings} and Settings -> MainMenu, so the title
// phase plugs into the existing state machine rather than inventing a parallel one — see
// Game::currentState().
#pragma once
#include "save_slots.h"
#include <string>
#include <vector>

namespace toms {

enum class eTitlePage { Menu, Continue, Settings };

inline const char* f_ToString(eTitlePage l_eP) {
    switch (l_eP) {
        case eTitlePage::Menu:     return "Menu";
        case eTitlePage::Continue: return "Continue";
        case eTitlePage::Settings: return "Settings";
    }
    return "?";
}

enum class eTitleAction {
    None,
    NewGame,        // start a fresh run (caller resets state + loads stage01)
    LoadSlot,       // resume from pendingSlot()
    OpenContinue,   // page switched to Continue
    OpenSettings,   // page switched to Settings
    SetLanguage,    // Settings: a language change was CONFIRMED, caller should apply + persist
    Back,           // left Continue/Settings, now on Menu
    // An EMPTY slot was activated: show the "start a new game in this slot?" confirm dialog
    // (the title draws it itself -- the caller has nothing to do).
    AskNewGameInSlot,
    // The dialog was answered Yes: start a fresh run in pendingSlot().
    StartNewGameInSlot,
    // The dialog was answered No (or Esc): stay on the Continue page.
    DismissNewGameConfirm,
    // A language row was activated/tapped: show the "switch to XXX?" confirm dialog (the title
    // draws it itself -- the caller has nothing to do). Mirrors AskNewGameInSlot -- selecting a
    // language used to apply instantly on a single tap, which is one wrong tap away from
    // stranding a touch/mobile player with no keyboard to undo it.
    AskLanguageChange,
    // The dialog was answered No (or Esc): stay on Settings, nothing changes.
    DismissLanguageConfirm,
    // An art style row was activated: show "switch the art style to XXX? (needs a restart)".
    AskStyleChange,
    // That dialog was answered Yes: caller persists styleIndex() (it shows after a restart).
    SetArtStyle,
    // That dialog was answered No (or Esc): nothing changes.
    DismissStyleConfirm,
    // A Graphics quality row (docs/engine/27 §1.2) that needs other downloaded files (the web): "change it to XXX? the game
    // restarts".
    AskQualityChange,
    // Answered Yes, or a row that needs no restart: the caller sets f_QualityRow()'s level.
    SetQuality,
    // Answered No (or Esc): nothing changes.
    DismissQualityConfirm,
    // The web, quality never chosen: New Game / a slot asks "which download?" before anything is downloaded (docs/engine/32 §7).
    AskFirstQuality,
    // Answered: the caller saves f_QualityRow()'s quality, then does f_AfterQuality() (what the player had asked for).
    SetFirstQuality,
    // Esc: back to the title, nothing chosen.
    DismissFirstQuality,
    // A Graphics row (docs/engine/27): the caller takes that option's next choice (f_GraphicsRow()) and saves it.
    CycleGraphics,
    // The last row, Controls (docs/gameplay/46): the caller opens its screen.
    OpenControls,
    // The menu's last row, the song (docs/gameplay/52): the caller plays or stops it, or calls f_AskSong().
    PressSong,
    // "Download the song?" answered Yes: the caller downloads and plays it. No (or Esc): nothing.
    DownloadSong,
    DismissSong,
};

class cTitleScreen {
public:
    int f_MenuItemCount() const { return m_bSongRow ? 4 : 3; }   // New Game / Continue / Settings / the song
    void f_SetSongRow(bool l_bOn) { m_bSongRow = l_bOn; }
    bool f_SongRow() const { return m_bSongRow; }
    static constexpr int m_iMaxSlots = 8;        // save slots listed on the Continue page
    static constexpr int m_iMaxLanguages = 16;

    void f_Open();                       // show the title, reset to the Menu page
    void f_Close() { m_bOpen = false; f_CloseConfirm(); f_CloseLanguageConfirm(); f_CloseStyleConfirm(); f_CloseQualityConfirm(); m_bAskFirst = m_bConfirmSong = false; }
    bool f_IsOpen() const { return m_bOpen; }

    eTitlePage f_Page() const { return m_ePage; }
    void f_SetPage(eTitlePage l_eP);
    int f_Selection() const;
    int f_MenuSelection() const { return m_iMenuSel; }
    int f_SlotSelection() const { return m_iSlotSel; }
    int f_SettingsSelection() const { return m_iSetSel; }

    int f_SlotCount() const { return m_iSlotCount; }
    void f_SetSlotCount(int l_iN);
    int f_LanguageCount() const { return m_iLangCount; }
    void f_SetLanguageCount(int l_iN);
    void f_SetLanguageIndex(int l_iI);
    int f_LanguageIndex() const { return m_iLangIdx; }
    // Art styles: rows after the languages on the Settings page. 0 = no style rows (only the
    // original art exists); otherwise the style count including the original.
    int f_StyleCount() const { return m_iStyleCount; }
    void f_SetStyleCount(int l_iN);
    void f_SetStyleIndex(int l_iI);
    int f_StyleIndex() const { return m_iStyleIdx; }        // the chosen style (persisted by Game)
    // Graphics quality (docs/engine/27 §1.2): rows after the styles, one a level (toms::gfx::eLevel). `current` = the row in
    // use (-1: none, an option was changed by itself); `restart`: the rows (bits) that ask first, for the game starts again.
    void f_SetQualityRows(int l_iCount, int l_iCurrent, unsigned l_uRestart = ~0u);
    // Never chosen: the question comes before a run starts; `suggested` = the row marked in it.
    void f_SetQualityUnchosen(bool l_bUnchosen, int l_iSuggested) { m_bQualityUnchosen = l_bUnchosen; m_iSuggested = l_iSuggested; }
    bool f_FirstQualityOpen() const { return m_bAskFirst; }
    int f_FirstQualityRow() const { return m_iFirstRow; }        // the marked one: 0 high, 1 medium, 2 low
    eTitleAction f_AnswerFirstQuality(int l_iRow);               // a click on one of them
    eTitleAction f_AfterQuality() const { return m_eAfterQuality; }
    int f_QualityCount() const { return m_iQualityCount; }
    int f_QualityRow() const { return m_iQualityRow; }         // the chosen row (after SetQuality: the new one)
    // Settings > Graphics (docs/engine/27): rows after the quality rows, one per option (toms::gfx::Option).
    void f_SetGraphicsRows(int l_iCount);
    int f_GraphicsCount() const { return m_iGfxCount; }
    int f_GraphicsRow() const { return m_iGfxRow; }          // the row CycleGraphics was about
    int f_SettingsRowCount() const { return m_iLangCount + m_iStyleCount + m_iQualityCount + m_iGfxCount + (m_bControlsRow ? 1 : 0); }
    void f_SetControlsRow(bool l_bOn) { m_bControlsRow = l_bOn; }   // Settings' last row: Controls
    bool f_ControlsRow() const { return m_bControlsRow; }

    void f_SetSummaries(std::vector<sSlotSummary> l_vS) { m_vSlots = std::move(l_vS); }
    const std::vector<sSlotSummary>& f_Summaries() const { return m_vSlots; }
    // 1-based slot number of the highlighted Continue row (even when that slot is empty).
    int f_SelectedSlotNumber() const;
    // First slot that actually has a save, or -1. Used to park the cursor on something playable.
    int f_FirstPlayableSlot() const;
    bool f_SelectedSlotExists() const;

    bool f_RunInProgress() const { return m_bRunInProgress; }
    void f_SetRunInProgress(bool l_bV);

    // Navigation, clamped per page. Return an action when the move itself was an action
    // (Settings' left/right changes the language), else None.
    eTitleAction f_MoveVertical(int l_iDelta);
    eTitleAction f_MoveHorizontal(int l_iDelta);
    // Enter/Space: performs the highlighted row. May change pages.
    eTitleAction f_Activate();
    // Esc: Continue/Settings -> Menu; on Menu it is not handled here (caller decides: desktop
    // quits, the browser build ignores it).
    eTitleAction f_Cancel();
    // Mouse/touch, by row: the UI (assets/media/ui/title.rml) lists the current page's rows in
    // the same order as the keyboard cursor. clickRow(-1) = the Back button. hoverRow() only moves
    // the highlight. answerConfirm() answers whichever confirm dialog is open.
    eTitleAction f_ClickRow(int l_iRow);
    void f_HoverRow(int l_iRow);
    eTitleAction f_AnswerConfirm(bool l_bYes);

    int f_PendingSlot() const { return m_iPendingSlot; }   // valid for LoadSlot / StartNewGameInSlot

    // ---- "Start a new game in this slot?" confirm dialog ----
    // Shown when the player activates an EMPTY slot on the Continue page (the owner's ask:
    // picking an empty slot used to do nothing visible). Yes starts a fresh run in that slot
    // instead of silently doing nothing; No/Esc returns to the list.
    bool f_NewGameConfirmOpen() const { return m_bConfirmNewGame; }
    int f_NewGameConfirmSlot() const { return m_iConfirmSlot; }
    bool f_NewGameConfirmYesSelected() const { return m_bConfirmYes; }
    void f_SetNewGameConfirmYesSelected(bool l_bYes) { m_bConfirmYes = l_bYes; }

    // ---- "Switch to XXX language?" confirm dialog ----
    // Shown when the player activates/taps a language row on the Settings page, instead of
    // applying it instantly -- a single mis-tap on a touch device (no keyboard, no Esc) used to
    // have no way back. No/Esc leaves the active language untouched.
    bool f_LanguageConfirmOpen() const { return m_bConfirmLanguage; }
    int f_LanguageConfirmIndex() const { return m_iConfirmLangIdx; }
    bool f_LanguageConfirmYesSelected() const { return m_bConfirmLangYes; }
    void f_SetLanguageConfirmYesSelected(bool l_bYes) { m_bConfirmLangYes = l_bYes; }

    // ---- "Switch the art style to XXX? It applies after a restart." confirm dialog ----
    bool f_StyleConfirmOpen() const { return m_bConfirmStyle; }
    int f_StyleConfirmIndex() const { return m_iConfirmStyleIdx; }
    bool f_StyleConfirmYesSelected() const { return m_bConfirmStyleYes; }
    // ---- "Change the graphics quality to XXX? The game restarts." confirm dialog ----
    bool f_QualityConfirmOpen() const { return m_bConfirmQuality; }
    int f_QualityConfirmRow() const { return m_iConfirmQualityRow; }
    bool f_QualityConfirmYesSelected() const { return m_bConfirmQualityYes; }
    // ---- "Download the song?" confirm dialog (docs/gameplay/52): its file is not here yet ----
    void f_AskSong() { m_bConfirmSong = m_bConfirmSongYes = true; }
    bool f_SongConfirmOpen() const { return m_bConfirmSong; }
    bool f_SongConfirmYesSelected() const { return m_bConfirmSongYes; }
    bool f_AnyConfirmOpen() const { return m_bConfirmSong || m_bConfirmNewGame || m_bConfirmLanguage || m_bConfirmStyle || m_bConfirmQuality || m_bAskFirst; }

private:
    bool m_bOpen = false;
    eTitlePage m_ePage = eTitlePage::Menu;
    int m_iMenuSel = 0;
    int m_iSlotSel = 0;
    int m_iSetSel = 0;
    int m_iSlotCount = 3;
    int m_iLangCount = 2;
    int m_iLangIdx = 0;
    int m_iPendingSlot = 0;
    bool m_bRunInProgress = false;
    std::vector<sSlotSummary> m_vSlots;
    bool m_bConfirmNewGame = false;   // dialog visible
    int m_iConfirmSlot = 0;           // slot the dialog is about (1-based)
    bool m_bConfirmYes = true;        // which answer is highlighted (Yes is the default)
    void f_CloseConfirm() { m_bConfirmNewGame = false; m_iConfirmSlot = 0; m_bConfirmYes = true; }

    bool m_bConfirmLanguage = false;  // dialog visible
    int m_iConfirmLangIdx = 0;        // language row the dialog is about
    bool m_bConfirmLangYes = true;    // which answer is highlighted (Yes is the default)
    void f_CloseLanguageConfirm() { m_bConfirmLanguage = false; m_iConfirmLangIdx = 0; m_bConfirmLangYes = true; }

    int m_iStyleCount = 0;
    int m_iStyleIdx = 0;
    bool m_bConfirmStyle = false;     // dialog visible
    int m_iConfirmStyleIdx = 0;       // style the dialog is about
    bool m_bConfirmStyleYes = true;
    void f_CloseStyleConfirm() { m_bConfirmStyle = false; m_iConfirmStyleIdx = 0; m_bConfirmStyleYes = true; }

    eTitleAction f_StartRun(eTitleAction l_eA);   // it, or the first download's question before it
    bool m_bQualityUnchosen = false, m_bAskFirst = false;
    int m_iSuggested = 0, m_iFirstRow = 0;
    eTitleAction m_eAfterQuality = eTitleAction::None;
    int m_iQualityCount = 0;
    int m_iQualityRow = 0;
    unsigned m_uQualityRestart = 0;
    static constexpr int m_iFirstRows = 3;   // the first download's question: high, medium, low
    bool m_bConfirmQuality = false;    // dialog visible
    int m_iConfirmQualityRow = 0;      // the row the dialog is about
    bool m_bConfirmQualityYes = true;
    void f_CloseQualityConfirm() { m_bConfirmQuality = false; m_iConfirmQualityRow = 0; m_bConfirmQualityYes = true; }

    bool m_bSongRow = false, m_bConfirmSong = false, m_bConfirmSongYes = true;

    int m_iGfxCount = 0;
    int m_iGfxRow = 0;
    bool m_bControlsRow = false;
};

} // namespace toms
