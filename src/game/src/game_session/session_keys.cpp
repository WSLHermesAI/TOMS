// session_keys.cpp -- see game_session.h: the keys read each frame, by the screen on show; data/keymap.json's names.
#include "game_session.h"

#include "battle_commands.h"
#include "bgfx_host.h"
#include "bgfx_renderer.h"
#include "cinema_system.h"
#include "controls.h"
#include "controls_screen.h"
#include "game.h"
#include "game_ui.h"
#include "rml_ui.h"
#include "town_work.h"
#include "ui_names.h"

#include <algorithm>
#include <cstdio>

namespace toms::next {

bool f_KeyFromName(const std::string& l_strN, eKey& l_eOut) {
    static const struct { const char* m_pszName; eKey m_eKey; } l_arrTable[] = {
        {toms::field::g_pszUp, eKey::Up}, {toms::field::g_pszDown, eKey::Down}, {toms::field::g_pszLeft, eKey::Left}, {toms::field::g_pszRight, eKey::Right},
        {toms::field::g_pszW, eKey::W}, {toms::field::g_pszA, eKey::A}, {toms::field::g_pszS, eKey::S}, {toms::field::g_pszD, eKey::D},
        {toms::field::g_pszEnter, eKey::Enter}, {toms::field::g_pszSpace, eKey::Space}, {toms::field::g_pszEsc, eKey::Escape}, {toms::field::g_pszTab, eKey::Tab},
        {toms::field::g_pszF1, eKey::F1}, {toms::field::g_pszF2, eKey::F2}, {toms::field::g_pszF4, eKey::F4}, {toms::field::g_pszCtrl, eKey::Ctrl}, {toms::field::g_pszPlus, eKey::Plus}, {toms::field::g_pszMinus, eKey::Minus}, {toms::field::g_pszF5, eKey::F5}, {toms::field::g_pszF7, eKey::F7}, {toms::field::g_pszF8, eKey::F8}, {toms::field::g_pszF9, eKey::F9},
        {toms::field::g_pszI, eKey::I}, {toms::field::g_pszB, eKey::B}, {toms::field::g_pszC, eKey::C}, {toms::field::g_pszQ, eKey::Q}, {toms::field::g_pszE, eKey::E},
        {toms::field::g_pszF, eKey::F}, {toms::field::g_pszG, eKey::G}, {toms::field::g_pszH, eKey::H},   // the battle: guard, super, the active
        {"1", eKey::Num1}, {"2", eKey::Num2}, {"3", eKey::Num3}, {"4", eKey::Num4}, {"5", eKey::Num5}, {"6", eKey::Num6},   // the top row
        {"7", eKey::Num7}, {"8", eKey::Num8}, {"9", eKey::Num9},
        {toms::field::g_pszKp1, eKey::Kp1}, {toms::field::g_pszKp2, eKey::Kp2}, {toms::field::g_pszKp3, eKey::Kp3},   // the numpad (docs/gameplay/29)
        {toms::field::g_pszKp4, eKey::Kp4}, {toms::field::g_pszKp5, eKey::Kp5}, {toms::field::g_pszKp6, eKey::Kp6},
        {toms::field::g_pszKp7, eKey::Kp7}, {toms::field::g_pszKp8, eKey::Kp8}, {toms::field::g_pszKp9, eKey::Kp9},
        {toms::field::g_pszShift, eKey::Shift}, {toms::field::g_pszBackspace, eKey::Backspace},
        {toms::field::g_pszPadA, eKey::PadA}, {toms::field::g_pszPadB, eKey::PadB}, {toms::field::g_pszPadX, eKey::PadX}, {toms::field::g_pszPadY, eKey::PadY},
        {toms::field::g_pszPadL1, eKey::PadL1}, {toms::field::g_pszPadR1, eKey::PadR1}, {toms::field::g_pszPadL2, eKey::PadL2}, {toms::field::g_pszPadR2, eKey::PadR2},
        {toms::field::g_pszPadL3, eKey::PadL3}, {toms::field::g_pszPadR3, eKey::PadR3}, {toms::field::g_pszPadSelect, eKey::PadSelect}, {toms::field::g_pszPadStart, eKey::PadStart},
        {toms::field::g_pszPadUp, eKey::PadUp}, {toms::field::g_pszPadDown, eKey::PadDown}, {toms::field::g_pszPadLeft, eKey::PadLeft}, {toms::field::g_pszPadRight, eKey::PadRight},
        {toms::field::g_pszPadRsLeft, eKey::PadRsLeft}, {toms::field::g_pszPadRsRight, eKey::PadRsRight},
    };
    static const struct { char m_cName; eKey m_eKey; } l_arrLetters[] = {{'j', eKey::J}, {'k', eKey::K}, {'l', eKey::L}, {'m', eKey::M}, {'n', eKey::N}, {'o', eKey::O}, {'p', eKey::P},
        {'r', eKey::R}, {'t', eKey::T}, {'u', eKey::U}, {'v', eKey::V}, {'x', eKey::X}, {'y', eKey::Y}, {'z', eKey::Z}};
    if (l_strN.size() == 1) for (const auto& l_oL : l_arrLetters) if (l_strN[0] == l_oL.m_cName) { l_eOut = l_oL.m_eKey; return true; }
    for (auto& l_oE : l_arrTable) if (l_strN == l_oE.m_pszName) { l_eOut = l_oE.m_eKey; return true; }
    return false;
}

bool cGameSession::f_KeyPressed(const sInputState& l_oIn, eKey l_eK) {
    const bool l_bNow = l_oIn.f_IsDown(l_eK);
    const bool l_bFired = l_bNow && !m_arrKeyWas[(size_t)l_eK];
    m_arrKeyWas[(size_t)l_eK] = l_bNow;
    return l_bFired;
}

// ---- update: the keys -------------------------------------------------------------------------------------------------
// Each key is read once a frame at most: f_KeyPressed is an edge (it keeps the key's state), so the same key read twice
// would only fire the first time. Which keys are read depends on the screen (the title, the game, a download's box).

cGameSession::sFrameKeys cGameSession::f_FrameKeys(const sInputState& l_oIn) {
    sFrameKeys l_oK;
    // "(Press any key to continue)" after a win means any key: one that just went down, read before the edge
    // triggers below take their state (it changes none of it).
    for (size_t l_nK = 0; l_nK < (size_t)eKey::Count; l_nK++)
        if (l_oIn.f_IsDown((eKey)l_nK) && !m_arrKeyWas[l_nK] && (eKey)l_nK != eKey::F3 && (eKey)l_nK != eKey::F4 &&
            (eKey)l_nK != eKey::Ctrl && (eKey)l_nK != eKey::Plus && (eKey)l_nK != eKey::Minus) l_oK.m_bAny = true;
    l_oK.m_bUp    = f_KeyPressed(l_oIn, eKey::Up)    || f_KeyPressed(l_oIn, eKey::W);
    l_oK.m_bDown  = f_KeyPressed(l_oIn, eKey::Down)  || f_KeyPressed(l_oIn, eKey::S);
    l_oK.m_bLeft  = f_KeyPressed(l_oIn, eKey::Left)  || f_KeyPressed(l_oIn, eKey::A);
    l_oK.m_bRight = f_KeyPressed(l_oIn, eKey::Right) || f_KeyPressed(l_oIn, eKey::D);
    l_oK.m_bEnter = f_KeyPressed(l_oIn, eKey::Enter);
    l_oK.m_bSpace = f_KeyPressed(l_oIn, eKey::Space);
    l_oK.m_bEsc   = f_KeyPressed(l_oIn, eKey::Escape);
    return l_oK;
}

bool cGameSession::f_ReadKeys(const sInputState& l_oRaw, int l_iDtMs) {
    cGame& l_oG = *m_upGame;
    f_RefreshActionKeys();
    if (l_oG.f_ControlsScreen().f_IsOpen()) {   // Settings > Controls: the keys are its own
        f_KeysControls(l_oRaw);
        m_arrRawWas = l_oRaw.m_arrDown;
        m_arrKeyWas.fill(true);                 // (what is held as it closes is no press for the screen under it)
        return true;
    }
    const sInputState l_oIn = f_MapKeys(l_oRaw);   // the plain keys, held by whatever the player chose for them (docs/gameplay/46)
    sFrameKeys l_oK = f_FrameKeys(l_oIn);
    f_KeysAnywhere(l_oIn, l_iDtMs);
    bool l_bKeepRunning = true;
    if (l_oG.f_TitleOpen() && !l_oG.f_ReplayBrowsing()) l_bKeepRunning = f_KeysTitle(l_oK);   // (the list of runs: its own keys)
    // A screen opened by this frame's key (Enter on the System tab's Store row) does not also take
    // that key: the store only reads keys when it was already open at the start of the frame.
    const bool l_bStoreWasOpen = l_oG.f_StoreModal();
    // While the web downloads a floor's or a battle's files (docs/engine/26 §4.2) the game takes no keys: only the box's
    // buttons (Retry / Back to the title), through the UI.
    // a replay or the tuning pause: the game is not the player's (only the keys above: F9, F7, ...)
    if (l_oG.f_CinemaShows() && !l_oG.f_TitleOpen()) {   // a story cinematic (docs/gameplay/48): on, the answers, Escape held skips
        toms::cCinemaSystem& l_oScene = l_oG.f_Cinema();
        l_oScene.f_HoldSkip(l_oIn.f_IsDown(eKey::Escape));
        if (l_oK.m_bUp || l_oK.m_bDown) l_oScene.f_MoveChoice(l_oK.m_bUp ? -1 : 1);
        if (l_oK.m_bEnter || l_oK.m_bSpace) l_oScene.f_Press();
        l_oG.f_SetMoveHeldX(0);
        l_oG.f_SetMoveHeldY(0);
    } else if (l_oG.f_WorkOn()) {   // the town's board or a job (docs/gameplay/50)
        toms::cTownWork& l_oWork = l_oG.f_Work();
        l_oG.f_SetMoveHeldX(0);
        l_oG.f_SetMoveHeldY(0);
        l_oG.f_TownHold(0, 0, 0);
        l_oWork.f_Steer((l_oIn.f_IsDown(eKey::Right) || l_oIn.f_IsDown(eKey::D) ? 1 : 0) - (l_oIn.f_IsDown(eKey::Left) || l_oIn.f_IsDown(eKey::A) ? 1 : 0));
        l_oWork.f_Move((l_oK.m_bRight ? 1 : 0) - (l_oK.m_bLeft ? 1 : 0), (l_oK.m_bDown ? 1 : 0) - (l_oK.m_bUp ? 1 : 0));
        l_oWork.f_Tilt(l_oRaw.m_bHasTilt, l_oRaw.m_fTilt);
        if (l_oK.m_bEnter || l_oK.m_bSpace) l_oWork.f_Confirm();
        l_oWork.f_HoldKey(l_oIn.f_IsDown(eKey::Enter) || l_oIn.f_IsDown(eKey::Space));
        for (int l_iK = 0; l_iK < 3; l_iK++) if (f_KeyPressed(l_oIn, (eKey)((int)eKey::Num1 + l_iK))) l_oWork.f_ChooseLevel(l_iK + 1);
        if (l_oK.m_bEsc) l_oWork.f_Back();
    } else if (!l_oG.f_TitleOpen() && !l_oG.f_FileGateOn() && !l_oG.f_Replaying() && !l_oG.f_TunePaused() && !l_oG.f_AutoPaused()) {
        f_KeysMenus(l_oIn, l_oK);
        f_KeysWalk(l_oRaw);
        if (f_KeysPlay(l_oRaw, l_iDtMs)) l_oK.m_bUp = l_oK.m_bDown = l_oK.m_bLeft = l_oK.m_bRight = l_oK.m_bEnter = l_oK.m_bSpace = false;   // the play's
        f_KeysConfirm(l_oK);
        f_KeysBattle(l_oIn, l_oK);
        f_KeysScreens(l_oIn, l_oK, l_bStoreWasOpen);
    }
    m_arrRawWas = l_oRaw.m_arrDown;
    return l_bKeepRunning;
}

// The debug keys, on every screen (each switched on in debug.json) and the UI files watched
void cGameSession::f_KeysAnywhere(const sInputState& l_oIn, int l_iDtMs) {
    cGame& l_oG = *m_upGame;
    if (f_KeyPressed(l_oIn, eKey::F5) && l_oG.f_DebugOn(toms::field::g_pszF5UiReload)) m_upUi->f_Reload();              // re-read assets/media/ui/*.rml/.rcss
    if (m_bWatchUi && (m_iUiWatchMs += std::max(l_iDtMs, 1)) >= 500) {   // hot reload: a saved .rml / .rcss shows at once
        m_iUiWatchMs = 0;
        const std::string l_strChanged = m_upUi->f_ReloadIfChanged();
        if (!l_strChanged.empty()) l_oG.f_ShowNotice("UI reloaded: " + l_strChanged);
    }
    if (f_KeyPressed(l_oIn, eKey::F8) && l_oG.f_DebugOn(toms::field::g_pszF8UiInspector)) m_upRml->f_ToggleDebugger();     // RmlUi's element/style inspector
    if (f_KeyPressed(l_oIn, eKey::F7) && l_oG.f_DebugOn(toms::field::g_pszF7AutoPlay)) l_oG.f_AutoPanelShown() = !l_oG.f_AutoPanelShown();   // the Auto-play panel (docs/gameplay/34 §3.5)
    if (f_KeyPressed(l_oIn, eKey::Pause) && l_oG.f_AutoRunning()) l_oG.f_AutoSetPaused(!l_oG.f_AutoPaused());   // auto-play waits / goes on (34 §3.5)
    if (f_KeyPressed(l_oIn, eKey::F9) && l_oG.f_DebugOn(toms::field::g_pszF9TunePause)) l_oG.f_ToggleTunePause();   // the fight paused, its monsters tuned (34 §6.3)
    if (f_KeyPressed(l_oIn, eKey::F4) && l_oG.f_DebugOn(toms::field::g_pszF4Perf)) l_oG.f_SetPerfShown(!l_oG.f_PerfShown());   // the performance checker
    {   // Ctrl + / Ctrl -: its text larger / smaller (each key read once a frame: f_KeyPressed is an edge)
        const bool l_bPlus = f_KeyPressed(l_oIn, eKey::Plus), l_bMinus = f_KeyPressed(l_oIn, eKey::Minus);
        if (l_oG.f_PerfShown() && l_oIn.f_IsDown(eKey::Ctrl) && (l_bPlus || l_bMinus)) m_oPerfWindow.f_StepFont(l_bPlus ? 1 : -1);
    }
    if (f_KeyPressed(l_oIn, eKey::F3) && l_oG.f_DebugOn(toms::field::g_pszF3Hud)) {   // the HUD
        m_bShowHud = !m_bShowHud;
        f_BgfxHostSetHud(m_bShowHud);
    }
}

// The title's menu. False: Escape on its first page (quit).
bool cGameSession::f_KeysTitle(const sFrameKeys& l_oK) {
    cGame& l_oG = *m_upGame;
    if (l_oK.m_bUp)    l_oG.f_TitleMove(0, -1);
    if (l_oK.m_bDown)  l_oG.f_TitleMove(0,  1);
    if (l_oK.m_bLeft)  l_oG.f_TitleMove(-1, 0);
    if (l_oK.m_bRight) l_oG.f_TitleMove( 1, 0);
    if (l_oK.m_bEnter || l_oK.m_bSpace) l_oG.f_TitleConfirm();
    if (l_oK.m_bEsc) {
        if (l_oG.f_Title().f_Page() == toms::eTitlePage::Menu) return false;
        l_oG.f_TitleCancel();
    }
    return true;
}

// The debug windows (F1, F2), Escape (back / the player menu), Tab (the stage list), the menu's tabs (Q / E, C)
void cGameSession::f_KeysMenus(const sInputState& l_oIn, const sFrameKeys& l_oK) {
    cGame& l_oG = *m_upGame;
    if (f_KeyPressed(l_oIn, eKey::F1) && l_oG.f_DebugOn(toms::field::g_pszF1DebugWindow)) m_bShowDebugOverlay = !m_bShowDebugOverlay;
    if (f_KeyPressed(l_oIn, eKey::F2) && l_oG.f_DebugOn(toms::field::g_pszF2StylingSpike)) m_bShowStylingSpike = !m_bShowStylingSpike;
    if (l_oK.m_bEsc) {
        if (l_oG.f_EndingActive()) l_oG.f_DismissEndingScreen();
        else if (l_oG.f_NoticeOpen()) l_oG.f_DismissNotice();   // (a mini-game opened with it waits)
        else if (l_oG.f_MiniGameOpen()) l_oG.f_CloseMiniGame();
        else if (l_oG.f_StoreModal()) l_oG.f_StoreKey(27);
        else if (l_oG.f_StairsConfirmOpen()) l_oG.f_CancelStageTransition();
        else if (l_oG.f_StageSelectOpen()) l_oG.f_CloseStageSelect();
        else if (l_oG.f_PlayerMenuOpen()) l_oG.f_PlayerMenuBack();
        else if (l_oG.f_TownPlays()) l_oG.f_UiEvent(toms::ui::g_pszMainTownLeave, 0);
        else if (l_oG.f_TownShown()) l_oG.f_UiEvent(toms::ui::g_pszMainBack, 0);   // the list open over it
        else if (l_oG.f_CombatActive() && l_oG.f_BattleCommands().f_Back()) {}   // the battle's command menu: a page back
        else if (!l_oG.f_ModalActive()) { l_oG.f_CancelWalk(); l_oG.f_OpenPlayerMenu(); }
    }
    if (f_KeyPressed(l_oIn, eKey::Tab)) {
        if (l_oG.f_PlayerMenuOpen()) l_oG.f_PlayerMenuTab(1);
        else if (l_oG.f_StageSelectOpen()) l_oG.f_CloseStageSelect();
        else if (l_oG.f_TownPlays()) l_oG.f_UiEvent(toms::ui::g_pszMainTownView, 0);   // the whole town / behind the hero
        else if (!l_oG.f_ModalActive()) l_oG.f_OpenStageSelect();
    }
    if (l_oG.f_PlayerMenuOpen() && f_KeyPressed(l_oIn, eKey::Q)) l_oG.f_PlayerMenuTab(-1);
    if (l_oG.f_PlayerMenuOpen() && f_KeyPressed(l_oIn, eKey::E)) l_oG.f_PlayerMenuTab(1);
    if (f_KeyPressed(l_oIn, eKey::X) && l_oG.f_PlayerMenuOpen()) l_oG.f_UiEvent(toms::ui::g_pszPmInfo, 0);   // the marked weapon's details (docs/gameplay/30 §1c)
    if (f_KeyPressed(l_oIn, eKey::C)) {   // the Status tab (closes the menu when it is already there)
        using Tab = ::cGame::eMenuTab;
        if (l_oG.f_PlayerMenuOpen() && l_oG.f_PlayerMenuTab() == Tab::Status) l_oG.f_ClosePlayerMenu();
        else if (l_oG.f_PlayerMenuOpen() || !l_oG.f_ModalActive()) { l_oG.f_CancelWalk(); l_oG.f_OpenPlayerMenu((int)Tab::Status); }
    }
}

// The walking actions, by the real keys (data/keymap.json "walk", the player's own: f_ActionHeld). The steps go
// f_SetMoveHeldX / Y (held: they repeat, level state, not edge); a key just pressed lights its action's button and does it.
// (The menus' own keys stay theirs: the menu's Q / E switch its tabs.)
void cGameSession::f_KeysWalk(const sInputState& l_oRaw) {
    cGame& l_oG = *m_upGame;
    namespace act = toms::walk_action;
    auto l_fnHeld = [&](const char* l_pszA) { return f_ActionHeld(l_oRaw, l_pszA) ? 1 : 0; };
    if (l_oG.f_TownPlays()) {   // the 3D town (docs/gameplay/39): the steps walk as the camera looks, the turns turn it
        l_oG.f_TownHold(l_fnHeld(act::g_pszRight) - l_fnHeld(act::g_pszLeft), l_fnHeld(act::g_pszBack) - l_fnHeld(act::g_pszForward),
                        l_fnHeld(act::g_pszTurnRight) - l_fnHeld(act::g_pszTurnLeft));
        if (f_ActionPressed(l_oRaw, act::g_pszCamera)) l_oG.f_UiEvent(toms::ui::g_pszMainTownView, 0);   // the whole town / behind the hero
        return;
    }
    int l_iPadDx = 0, l_iPadDy = 0;   // a step arrow on the screen held down counts as its key (phones)
    l_oG.f_FpPadHeldDir(l_iPadDx, l_iPadDy);
    l_oG.f_SetMoveHeldY(l_fnHeld(act::g_pszForward) ? -1 : l_fnHeld(act::g_pszBack) ? 1 : l_iPadDy);
    l_oG.f_SetMoveHeldX(l_fnHeld(act::g_pszLeft) ? -1 : l_fnHeld(act::g_pszRight) ? 1 : l_iPadDx);
    if (l_oG.f_PlayerMenuOpen() || l_oG.f_ModalActive()) return;
    for (const char* l_pszA : act::g_arrAll) if (f_ActionPressed(l_oRaw, l_pszA)) l_oG.f_FpPadAction(l_pszA);
}

// The talk's choices (up / down), "press any key" after a win, and Enter / Space: what it means on the screen now
void cGameSession::f_KeysConfirm(const sFrameKeys& l_oK) {
    cGame& l_oG = *m_upGame;
    if (l_oG.f_InDialogueFlag() && !l_oG.f_NoticeOpen()) {
        if (l_oK.m_bUp)   l_oG.f_DlgMoveSel(-1);
        if (l_oK.m_bDown) l_oG.f_DlgMoveSel(1);
    }
    if (l_oG.f_CombatWon() && l_oK.m_bAny && !(l_oK.m_bEnter || l_oK.m_bSpace)) l_oG.f_DismissVictory();   // any key, as it says
    if (!(l_oK.m_bEnter || l_oK.m_bSpace)) return;
    if (l_oG.f_EndingActive()) { if (!l_oG.f_Rebirth()) l_oG.f_DismissEndingScreen(); }
    else if (l_oG.f_NoticeOpen()) l_oG.f_ConfirmNotice();
    else if (l_oG.f_PlayerMenuOpen()) l_oG.f_PlayerMenuActivate();
    else if (l_oG.f_TownPlays()) l_oG.f_TownEnter();
    else if (l_oG.f_StairsConfirmOpen()) l_oG.f_ConfirmStageTransition();
    else if (l_oG.f_MiniGameOpen()) l_oG.f_MiniGameTap();
    else if (l_oG.f_CombatWon()) l_oG.f_DismissVictory();
    else if (l_oG.f_CombatActive()) l_oG.f_BattleTapAttack();
    else if (l_oG.f_InDialogueFlag()) l_oG.f_ChooseDialogue(l_oG.f_DialogueSel());
    else l_oG.f_Interact();
}

// The battle: guard (F), the cells or the target (the arrows), the super (G), the active (H)
void cGameSession::f_KeysBattle(const sInputState& l_oIn, const sFrameKeys& l_oK) {
    cGame& l_oG = *m_upGame;
    if (f_KeyPressed(l_oIn, eKey::F) && l_oG.f_CombatActive()) l_oG.f_BattleTapDefense();
    if (toms::cBattleCommands& l_oMenu = l_oG.f_BattleCommands(); l_oG.f_CombatActive() && l_oMenu.f_Choosing()) {
        // the command menu (docs/gameplay/41): the arrows move its mark (the monsters: left / right too), 1-4 its commands
        const bool l_bTarget = l_oMenu.f_Page() == toms::eCommandPage::Target;
        if (l_oK.m_bUp || (l_bTarget && l_oK.m_bLeft)) l_oMenu.f_Move(-1);
        else if (l_oK.m_bDown || (l_bTarget && l_oK.m_bRight)) l_oMenu.f_Move(1);
        else if (l_oK.m_bLeft) l_oMenu.f_Back();
        else if (l_oK.m_bEnter || l_oK.m_bSpace || l_oK.m_bRight) l_oMenu.f_Confirm();
        const eKey l_arrNum[] = {eKey::Num1, eKey::Num2, eKey::Num3, eKey::Num4};
        for (int l_iN = 0; l_iN < 4; l_iN++) if (f_KeyPressed(l_oIn, l_arrNum[l_iN])) l_oMenu.f_PickMain(l_iN);
    } else if (l_oG.f_BattleCellsOn()) {   // the arrows move the hero between the cells (docs/gameplay/19 §2.1); a monster is targeted by tapping it
        if (l_oK.m_bLeft || l_oK.m_bRight) l_oG.f_BattleStepCell(l_oK.m_bLeft ? -1 : 1, 0);
        if (l_oK.m_bUp || l_oK.m_bDown) l_oG.f_BattleStepCell(0, l_oK.m_bUp ? -1 : 1);
    } else if (l_oG.f_CombatActive() && (l_oK.m_bLeft || l_oK.m_bRight)) {
        l_oG.f_BattleCycleTarget(l_oK.m_bLeft ? -1 : 1);   // the target
    }
    if (f_KeyPressed(l_oIn, eKey::G) && l_oG.f_CombatActive()) l_oG.f_BattleTapSuper();
    if (f_KeyPressed(l_oIn, eKey::H) && l_oG.f_CombatActive()) l_oG.f_BattleTapActive();
}

// The bag (I), the store (B), the player menu's arrows, the store's keys
void cGameSession::f_KeysScreens(const sInputState& l_oIn, const sFrameKeys& l_oK, bool l_bStoreWasOpen) {
    cGame& l_oG = *m_upGame;
    if (f_KeyPressed(l_oIn, eKey::I)) l_oG.f_ToggleInventory();
    if (f_KeyPressed(l_oIn, eKey::B) && !l_oG.f_ModalActive()) l_oG.f_OpenStore();
    if (l_oG.f_PlayerMenuOpen()) {
        if (l_oK.m_bUp)    l_oG.f_PlayerMenuMove(0, -1);
        if (l_oK.m_bDown)  l_oG.f_PlayerMenuMove(0,  1);
        if (l_oK.m_bLeft)  l_oG.f_PlayerMenuMove(-1, 0);
        if (l_oK.m_bRight) l_oG.f_PlayerMenuMove( 1, 0);
    }
    if (l_oG.f_StoreModal() && l_bStoreWasOpen) {
        for (int l_iK = 0; l_iK < 9; ++l_iK)
            if (f_KeyPressed(l_oIn, (eKey)((int)eKey::Num1 + l_iK))) l_oG.f_StoreKey((char)('1' + l_iK));
        if (l_oK.m_bEnter) l_oG.f_StoreKey(13);
        if (l_oK.m_bLeft)  l_oG.f_StoreKey(263);
        if (l_oK.m_bRight) l_oG.f_StoreKey(262);
    }
}

}  // namespace toms::next
