// menu_state.h -- the player menu (docs/gameplay/03_PLAYER_MENU.md): its tabs' selections, the Save / Load screen, the
// System tab's pages and dialogs, the news dots, fullscreen (cGame::m_oMenuState).
// One of cGame's state groups (docs/project/14_GAME_NODES.md §8).
#pragma once

#include "save_slots.h"   // toms::sSlotSummary

#include <cstddef>
#include <random>
#include <vector>

namespace toms {

enum class eMenuTab { Status, Gear, Items, Events, Cards, System };   // player.rml shows them by number
enum class eInGameMenuPage { Main, Settings, Skills, Forge, Hub };

struct sMenuState {
    // ---- the player menu's state (m_bInGameMenuOpen = it is open) ----
    eMenuTab m_eMenuTab = eMenuTab::Status;
    int m_iAttrSel = -1;          // Status: the attribute whose description shows (-1 none)
    // (Status: the points placed with + / - but not confirmed yet: m_oStats.f_Draft())
    int m_iGearSlot = 0;          // Equipment: 0 weapon, 1 armor
    int m_iGearSel = 0;
    int m_iItemFilter = 0;        // Items: 0 all, 1 consumables, 2 gear, 3 keys
    int m_iItemSel = 0;
    int m_iCardSel = 0;          // the Cards tab's selected card
    bool m_bNewsCards = false;   // a dot on the Cards tab: a card was got since it was last opened
    std::mt19937 m_oCardRng{20261021u};   // card drops (fixed seed: scripted test runs repeat)
    int m_iEventFilter = 0;       // Events: 0 unfinished, 1 all
    int m_iEventSel = 0;
    bool m_bDropConfirmOpen = false;
    bool m_bDropConfirmYes = false;
    bool m_bWeaponInfoOpen = false;   // the marked weapon's details, over the menu (weapon_info.h, docs/gameplay/30 §1c)
    int m_iWeaponInfoScroll = 0;      // up / down pressed in it: how many steps
    // Save / Load: its own screen over the menu
    bool m_bSaveLoadOpen = false;
    int m_iSaveLoadMode = 0;         // 0 save, 1 load
    int m_iSaveLoadSel = 0;          // the slot (0-based)
    bool m_bSaveLoadConfirm = false, m_bSaveLoadConfirmYes = false;
    std::vector<sSlotSummary> m_vSaveLoadSlots;   // read from disk when the screen opens and after a save
    // "Something new inside" dots on ≡ and on a tab.
    bool m_bNewsStore = false, m_bNewsGear = false, m_bNewsEvents = false;
    size_t m_nEventLogSeen = 0;      // the event log's last count (+1; 0 = take it without news), update()
    int m_iEventLogCheckMs = 0;      // since the Events tab's news dot last looked at the log (f_Update)

    // ---- the System tab (the old in-game menu): Save / Settings (language) / Back to Title, ... ----
    bool m_bInGameMenuOpen = false;
    eInGameMenuPage m_eInGameMenuPage = eInGameMenuPage::Main;
    int m_iInGameMenuSel = 0;               // highlighted row on whichever page (keyboard nav)
    bool m_bInGameLangConfirmOpen = false;  // "switch to XXX?" sub-dialog, mirrors the title's own
    int m_iInGameLangConfirmIdx = 0;
    bool m_bInGameLangConfirmYes = true;
    bool m_bInGameConfirmIsStyle = false;   // that dialog is about an art style (idx = style index)
    bool m_bInGameConfirmIsQuality = false;  // that dialog is about the download quality (idx = f_DownloadQualities() index)
    bool m_bInGameConfirmIsGiveUp = false;  // that dialog is "give up the climb?" (docs/gameplay/30 §5)
    // Fullscreen lives on the host: whether it can, whether it is on, the player's request (System tab); and the
    // relaunch a new download quality asks for (f_TakeRelaunchRequest).
    bool m_bFullscreenAvailable = false, m_bFullscreenOn = false, m_bFullscreenRequest = false;
    bool m_bRelaunchRequest = false;
};

}  // namespace toms
