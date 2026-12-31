// store.cpp -- the store, Stage Select and the System page's keys, part of cGameUi (game_ui_system.h).
#include "game_ui_system.h"

#include "controls_screen.h"
#include "Audio.h"
#include "battle_state.h"
#include "battle_system.h"
#include "dialogue_state.h"
#include "event_bus.h"
#include "field_keys.h"   // toms::field: every data field by its constant
#include "floor_table.h"
#include "game_art.h"
#include "game_content.h"   // the monsters' data (a build's monster name)
#include "game_events.h"
#include "game_helpers.h"
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "game_settings.h"
#include "gameplay_debug.h"
#include "graphics_level.h"
#include "hero_progress.h"
#include "item_book.h"
#include "localization.h"
#include "menu_rows.h"
#include "menu_state.h"
#include "mission_system.h"
#include "owned_gear.h"
#include "player.h"
#include "player_menu_rules.h"   // stacking, the grid cursor, dropping (unit-tested)
#include "res_keys.h"
#include "shop_state.h"
#include "stair_links.h"   // f_FillText, f_FloorLabel
#include "store_build.h"
#include "story_system.h"
#include "text_keys.h"   // toms::<GROUP>_TEXT: every line of text by its key
#include "title_screen.h"
#include "tower_state.h"
#include "travel_state.h"
#include "ui_signals.h"
#include "ui_state.h"
#include "vfs.h"
#include "walk_view3d.h"
#include "work_names.h"

#include <json.hpp>

#include <algorithm>
#include <map>
#include <cstdio>
#include <string>
#include <vector>

using namespace toms::game_detail;

// ---------- in-game menu (walking-phase HUD gear icon) ----------
// Save / Settings (language) / Back to Title. A lighter-weight sibling of the title's own
// Menu/Settings flow, built directly as Game state to match every other in-game modal here.

// ---------- store system ----------
void toms::cGameUi::f_LoadStore() {
    // What the store sells: ids into data/items.json, which holds every item's name, icon, stats and
    // price (loadAssets reads items.json first). An entry naming no known item is skipped.
    nlohmann::json l_jJ = f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataStore));
    if (l_jJ.is_null() || l_jJ.empty()) { return; }
    if (l_jJ.contains(toms::field::g_pszStoreTitle)) m_oShop.m_jStoreTitle = l_jJ[toms::field::g_pszStoreTitle];
    if (l_jJ.contains(toms::field::g_pszUnlockstage)) m_oShop.m_iStoreUnlockStage = l_jJ[toms::field::g_pszUnlockstage].get<int>();
    for (auto& l_jIt : l_jJ[toms::field::g_pszItems]) {
        sStoreItemDef l_oD;
        l_oD.m_strId = l_jIt.value(toms::field::g_pszItem, std::string());
        if (!m_oItems.f_Def(l_oD.m_strId)) { fprintf(stderr, "[store] '%s' is not in data/items.json, skipped\n", l_oD.m_strId.c_str()); continue; }
        l_oD.m_iPrice = std::max(0, m_oItems.f_Price(l_oD.m_strId));
        l_oD.m_iGrowth = std::max(1, l_jIt.value(toms::field::g_pszGrowth, 2));
        l_oD.m_iPurchases = 0;
        l_oD.m_oBuild = toms::f_StoreBuildFromJson(l_jIt);   // built from a material (store_build.h)
        l_oD.m_strTown = l_jIt.value(toms::field::g_pszTown, std::string());
        m_oShop.m_vStoreItems.push_back(l_oD);
    }
}

void toms::cGameUi::f_OpenStore() {
    if (!m_oShop.m_bStoreUnlocked) return;
    if (m_oTower.m_oClimb.m_bOn) {   // the shop is outside the tower (docs/gameplay/27 Q138)
        m_vNotifications.push_back({m_oLocale.f_Tr(toms::TOWER_TEXT::g_pszNoStoreInTower), 2500});
        m_oAudio.f_Play(toms::key::g_pszSfxDeny);
        return;
    }
    m_oShop.m_bStoreOpen = true;
    m_oMenuState.m_bNewsStore = false;
    m_oShop.m_iStoreSel = 0;
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
}

void toms::cGameUi::f_CloseStore() {
    m_oShop.m_bStoreOpen = false;
    m_oShop.m_iDebugBuy = -1;
    m_oAudio.f_Play(toms::key::g_pszSfxCloseUi);
    if (m_oShop.m_bStoreFromMenu) { m_oShop.m_bStoreFromMenu = false; f_OpenPlayerMenu((int)eMenuTab::System); }   // back where it was opened
}

// Milestone 5: scans data/stages/ once for every stage's id/name/index, so the Stage Select hub
// can list all of them (locked or not) without re-parsing JSON every frame.
void toms::cGameUi::f_EnsureStageListLoaded() {
    if (m_oTravel.m_bStageListLoaded) return;
    m_oTravel.m_bStageListLoaded = true;
    // S3.5 (b): when the tower data is present the hub lists the 70 floors (seq order, names from
    // the floor specs' i18n keys) instead of the eleven hand-authored files. Locking still reads
    // meta_.unlockedStages, and StageInfo::id is now a floor id, so loadStage() routes through the
    // floor table. The hand-authored stages stay on disk: they ARE the ten boss floors' maps.
    if (f_FloorMode()) {
        for (const toms::sFloorInfo& l_oF : m_oFloors.f_All()) {
            sStageInfo l_oInfo;
            l_oInfo.m_strId = l_oF.m_strId;
            l_oInfo.m_iIndex = l_oF.m_iSeq;
            l_oInfo.m_strFileStem = l_oF.m_strId;
            std::string l_strResolved = l_oF.m_strNameKey;
            if (l_strResolved.rfind(toms::key_prefix::g_pszStory, 0) == 0) {
                std::string l_strTr = m_oLocale.f_Tr(l_strResolved);
                l_strResolved = (!l_strTr.empty() && l_strTr != l_strResolved) ? l_strTr : l_oF.m_strId;
            }
            l_oInfo.m_strName = l_strResolved.empty() ? l_oF.m_strId : l_strResolved;
            // The act title is already authored (S3: story.chNN.title), so a hub row can say which
            // act it belongs to without inventing another key; falls back to the act id.
            std::string l_strActTitle = m_oLocale.f_Tr(toms::key_prefix::g_pszStory + l_oF.m_strActKey + ".title");
            l_oInfo.m_strPreview = (l_strActTitle.empty() || l_strActTitle.rfind(toms::key_prefix::g_pszStory, 0) == 0) ? l_oF.m_strAct : l_strActTitle;
            m_oTravel.m_vStageList.push_back(l_oInfo);
        }
        return;
    }
    std::string l_strDir = m_oArt.f_PathOf(toms::key::g_pszFolderStages) + "/";
    for (const std::string& l_strName : toms::f_VfsListDir(l_strDir)) {   // vfs: APK folders on Android
        if (l_strName.size() < 5 || l_strName.compare(l_strName.size() - 5, 5, ".json") != 0) continue;
        try {
            nlohmann::json l_jJ = f_ReadJsonFile(l_strDir + l_strName);
            if (l_jJ.is_null() || !l_jJ.contains(toms::field::g_pszId)) continue;
            sStageInfo l_oInfo;
            l_oInfo.m_strId = l_jJ.value(toms::field::g_pszId, std::string());
            l_oInfo.m_strName = l_jJ.contains(toms::field::g_pszName) ? m_oLocale.f_Field(l_jJ[toms::field::g_pszName]) : l_oInfo.m_strId;
            l_oInfo.m_iIndex = l_jJ.value(toms::field::g_pszIndex, 0);
            l_oInfo.m_strFileStem = l_strName.substr(0, l_strName.size() - 5);
            // Milestone 8: recommended-stats blurb, authored per stage JSON's optional top-level
            // "preview" string -- empty for a file that doesn't set one (none did before M8).
            l_oInfo.m_strPreview = l_jJ.contains(toms::field::g_pszPreview) ? m_oLocale.f_Field(l_jJ[toms::field::g_pszPreview]) : std::string();
            if (!l_oInfo.m_strId.empty()) m_oTravel.m_vStageList.push_back(l_oInfo);
        } catch (...) {}
    }
    std::sort(m_oTravel.m_vStageList.begin(), m_oTravel.m_vStageList.end(),
              [](const sStageInfo& l_oA, const sStageInfo& l_oB) { return l_oA.m_iIndex < l_oB.m_iIndex; });
}

void toms::cGameUi::f_OpenStageSelect() {
    if (m_oTower.m_oClimb.m_bOn) { m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }   // a climb stays in its chapter (docs/gameplay/27 §3.2)
    f_EnsureStageListLoaded();
    m_oTravel.m_bStageSelectOpen = true;
    m_oTravel.m_bStageSelectTest = false;
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
}

void toms::cGameUi::f_OpenStageSelectTest() {
    if (m_oMenuState.m_bInGameMenuOpen) f_CloseInGameMenu();
    f_EnsureStageListLoaded();
    m_oTravel.m_bStageSelectOpen = true;
    m_oTravel.m_bStageSelectTest = true;
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
}

void toms::cGameUi::f_CloseStageSelect() {
    m_oTravel.m_bStageSelectOpen = false;
    m_oTravel.m_bStageSelectTest = false;
    m_oAudio.f_Play(toms::key::g_pszSfxCloseUi);
}

void toms::cGameUi::f_OpenInGameMenu() {
    f_OpenPlayerMenu((int)eMenuTab::System);
}

void toms::cGameUi::f_CloseInGameMenu() {
    f_ClosePlayerMenu();
}

int toms::cGameUi::f_SettingsFirstQualityRow() const { return m_oLocale.f_LanguageCount() + f_SettingsStyleRowCount() + 4; }
int toms::cGameUi::f_SettingsFirstGraphicsRow() const { return f_SettingsFirstQualityRow() + toms::cGraphicsLevel::f_RowCount(); }

void toms::cGameUi::f_InGameMenuMove(int l_iDelta) {
    if (l_iDelta == 0 || !m_oMenuState.m_bInGameMenuOpen) return;
    if (m_oMenuState.m_bInGameLangConfirmOpen) { m_oMenuState.m_bInGameLangConfirmYes = !m_oMenuState.m_bInGameLangConfirmYes; return; }
    if (m_oMenuState.m_eInGameMenuPage == eInGameMenuPage::Main) {
        int l_iN = std::max(1, (int)f_MainMenuOrder().size());
        m_oMenuState.m_iInGameMenuSel = ((m_oMenuState.m_iInGameMenuSel + l_iDelta) % l_iN + l_iN) % l_iN;
    } else if (m_oMenuState.m_eInGameMenuPage == eInGameMenuPage::Skills) {
        int l_iN = std::max(1, (int)m_oStory.f_SkillMenuOrder().size());
        m_oMenuState.m_iInGameMenuSel = ((m_oMenuState.m_iInGameMenuSel + l_iDelta) % l_iN + l_iN) % l_iN;
    } else if (m_oMenuState.m_eInGameMenuPage == eInGameMenuPage::Forge) {
        int l_iN = std::max(1, (int)m_oStory.f_ForgeMenuOrder().size());
        m_oMenuState.m_iInGameMenuSel = ((m_oMenuState.m_iInGameMenuSel + l_iDelta) % l_iN + l_iN) % l_iN;
    } else if (m_oMenuState.m_eInGameMenuPage == eInGameMenuPage::Hub) {
        int l_iN = std::max(1, (int)m_oStory.f_HubMenuOrder().size());
        m_oMenuState.m_iInGameMenuSel = ((m_oMenuState.m_iInGameMenuSel + l_iDelta) % l_iN + l_iN) % l_iN;
    } else {
        // languages, the art style rows (none when only the original exists), reduce effects, battle speed, 3D battle, view size,
        // the Graphics quality rows, the Graphics rows (docs/engine/27)
        int l_iN = f_SettingsFirstGraphicsRow() + toms::gfx::g_iCount;
        m_oMenuState.m_iInGameMenuSel = ((m_oMenuState.m_iInGameMenuSel + l_iDelta) % l_iN + l_iN) % l_iN;
    }
}

void toms::cGameUi::f_InGameMenuActivate() {
    if (!m_oMenuState.m_bInGameMenuOpen) return;
    if (m_oMenuState.m_bInGameLangConfirmOpen) {
        const bool l_bYes = m_oMenuState.m_bInGameLangConfirmYes;
        const int l_iIdx = m_oMenuState.m_iInGameLangConfirmIdx;
        m_oMenuState.m_bInGameLangConfirmOpen = false;
        const bool l_bGiveUp = m_oMenuState.m_bInGameConfirmIsGiveUp;
        m_oMenuState.m_bInGameConfirmIsGiveUp = false;
        if (l_bGiveUp) { if (l_bYes) m_oStory.f_ClimbGiveUp(); else m_oAudio.f_Play(toms::key::g_pszSfxCloseUi); return; }   // docs/gameplay/30 §5
        if (l_bYes && m_oMenuState.m_bInGameConfirmIsQuality) { m_oMenuState.m_bInGameConfirmIsQuality = false; m_oGraphicsLevel.f_Apply(l_iIdx); }
        else if (l_bYes && m_oMenuState.m_bInGameConfirmIsStyle) f_ApplyArtStyle(l_iIdx);
        else if (l_bYes) { m_oTitle.f_SetLanguageIndex(l_iIdx); f_ApplyLanguage(); }
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        return;
    }
    if (m_oMenuState.m_eInGameMenuPage == eInGameMenuPage::Main) {
        // S5/S6: row index -> page is resolved through mainMenuOrder() (see its declaration in
        // game.h), never a hardcoded case number -- Forge/Village are each independently
        // conditional, so which literal index means what shifts depending on which are unlocked.
        auto l_vOrder = f_MainMenuOrder();
        if (m_oMenuState.m_iInGameMenuSel < 0 || m_oMenuState.m_iInGameMenuSel >= (int)l_vOrder.size()) return;
        switch (l_vOrder[m_oMenuState.m_iInGameMenuSel]) {
            case eMainMenuRow::Store:
                if (!m_oShop.m_bStoreUnlocked) { m_oAudio.f_Play(toms::key::g_pszSfxDeny); break; }
                f_ClosePlayerMenu();
                m_oShop.m_bStoreFromMenu = true;
                f_OpenStore();
                break;
            case eMainMenuRow::Fullscreen:
                m_oMenuState.m_bFullscreenRequest = true;   // the host switches (takeFullscreenRequest)
                m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
                break;
            case eMainMenuRow::Save:
                f_OpenSaveLoad(0);   // Save / Load: the player picks the slot, and confirms
                break;
            case eMainMenuRow::Settings:
                m_oMenuState.m_eInGameMenuPage = eInGameMenuPage::Settings;
                m_oMenuState.m_iInGameMenuSel = m_oLocale.f_LanguageIndex();
                m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
                break;
            case eMainMenuRow::Controls: m_oControlsScreen.f_Open(); break;   // docs/gameplay/46
            case eMainMenuRow::Debug:     // the gameplay test switches' window (docs/gameplay/29 §2): the menu closes so the game shows
                m_oGameplayDebug.f_SetShown(!m_oGameplayDebug.f_Shown());
                m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
                if (m_oGameplayDebug.f_Shown()) f_ClosePlayerMenu();
                break;
            case eMainMenuRow::Skills:
                m_oMenuState.m_eInGameMenuPage = eInGameMenuPage::Skills;
                m_oMenuState.m_iInGameMenuSel = 0;
                m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
                break;
            case eMainMenuRow::Village:   // S6
                m_oMenuState.m_eInGameMenuPage = eInGameMenuPage::Hub;
                m_oMenuState.m_iInGameMenuSel = 0;
                m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
                break;
            case eMainMenuRow::Forge:     // S5
                m_oMenuState.m_eInGameMenuPage = eInGameMenuPage::Forge;
                m_oMenuState.m_iInGameMenuSel = 0;
                m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
                break;
            case eMainMenuRow::GiveUp:    // "give up the climb?" (docs/gameplay/30 §5)
                if (!m_oTower.m_oClimb.m_bOn) break;
                m_oMenuState.m_bInGameLangConfirmOpen = true;
                m_oMenuState.m_bInGameConfirmIsGiveUp = true;
                m_oMenuState.m_bInGameConfirmIsStyle = false;
                m_oMenuState.m_bInGameConfirmIsQuality = false;
                m_oMenuState.m_bInGameLangConfirmYes = true;
                m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
                break;
            case eMainMenuRow::BackToTitle:
                f_ReturnToTitle();
                break;
        }
    } else if (m_oMenuState.m_eInGameMenuPage == eInGameMenuPage::Skills) {
        // Activating a row tries to spend a point on it -- tryUnlockSkill re-validates everything
        // (owned/cost/prerequisites) itself, so an already-owned or still-locked row is a silent,
        // safe no-op rather than something this handler needs to pre-check.
        auto l_vOrder = m_oStory.f_SkillMenuOrder();
        if (m_oMenuState.m_iInGameMenuSel >= 0 && m_oMenuState.m_iInGameMenuSel < (int)l_vOrder.size())
            m_oStory.f_TryUnlockSkill(l_vOrder[m_oMenuState.m_iInGameMenuSel]);
    } else if (m_oMenuState.m_eInGameMenuPage == eInGameMenuPage::Forge) {
        // Same reasoning as Skills above: tryCraft re-validates canCraft itself, so activating an
        // unaffordable/unknown row is a silent no-op.
        auto l_vOrder = m_oStory.f_ForgeMenuOrder();
        if (m_oMenuState.m_iInGameMenuSel >= 0 && m_oMenuState.m_iInGameMenuSel < (int)l_vOrder.size())
            m_oStory.f_TryCraft(l_vOrder[m_oMenuState.m_iInGameMenuSel]);
    } else if (m_oMenuState.m_eInGameMenuPage == eInGameMenuPage::Hub) {
        // Same reasoning again: activateHubLocation re-checks hubLocationUnlocked itself. On
        // success it closes the whole in-game menu itself (see its own comment) since it opens a
        // dialogue, which was never designed to render underneath this menu.
        auto l_vOrder = m_oStory.f_HubMenuOrder();
        if (m_oMenuState.m_iInGameMenuSel >= 0 && m_oMenuState.m_iInGameMenuSel < (int)l_vOrder.size())
            m_oStory.f_ActivateHubLocation(l_vOrder[m_oMenuState.m_iInGameMenuSel]);
    } else if (m_oMenuState.m_iInGameMenuSel >= 0 && m_oMenuState.m_iInGameMenuSel < m_oLocale.f_LanguageCount()) {
        // Settings page: activating a language row opens the "switch to XXX?" dialog,
        // mirroring the title screen's own confirm dialog (see AskLanguageChange).
        m_oMenuState.m_bInGameLangConfirmOpen = true;
        m_oMenuState.m_bInGameConfirmIsStyle = false;
        m_oMenuState.m_bInGameConfirmIsQuality = false;
        m_oMenuState.m_iInGameLangConfirmIdx = m_oMenuState.m_iInGameMenuSel;
        m_oMenuState.m_bInGameLangConfirmYes = true;
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    } else if (m_oMenuState.m_iInGameMenuSel < m_oLocale.f_LanguageCount() + f_SettingsStyleRowCount()) {
        // An art style row: same confirm dialog, which also says the new style applies on the way
        // back to the title (a run never changes look under the player; see refreshArtStyle).
        m_oMenuState.m_bInGameLangConfirmOpen = true;
        m_oMenuState.m_bInGameConfirmIsStyle = true;
        m_oMenuState.m_bInGameConfirmIsQuality = false;
        m_oMenuState.m_iInGameLangConfirmIdx = m_oMenuState.m_iInGameMenuSel - m_oLocale.f_LanguageCount();
        m_oMenuState.m_bInGameLangConfirmYes = true;
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    } else if (m_oMenuState.m_iInGameMenuSel == m_oLocale.f_LanguageCount() + f_SettingsStyleRowCount()) {
        m_oBattleSys.f_SetReduceEffects(!m_oSettings.m_bReduceEffects);   // "Reduce shaking and flashes" (docs/gameplay/15 §3.8)
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    } else if (m_oMenuState.m_iInGameMenuSel == m_oLocale.f_LanguageCount() + f_SettingsStyleRowCount() + 1) {
        m_oBattleSys.f_CycleBattleSpeed();   // docs/gameplay/17 I10
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    } else if (m_oMenuState.m_iInGameMenuSel == m_oLocale.f_LanguageCount() + f_SettingsStyleRowCount() + 2) {
        m_oBattleSys.f_CycleBattle3DMode();   // Q95: full -> light -> off
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    } else if (m_oMenuState.m_iInGameMenuSel == m_oLocale.f_LanguageCount() + f_SettingsStyleRowCount() + 3) {
        m_oWalkView.f_CycleViewScale();      // docs/gameplay/24: x1 -> x1.5 -> x2 -> x3
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    } else if (m_oMenuState.m_iInGameMenuSel < f_SettingsFirstGraphicsRow()) {
        // Graphics quality (docs/engine/27 §1.2): at once, or, when other files are to be downloaded, after "relaunch?"
        const int l_iLevel = m_oMenuState.m_iInGameMenuSel - f_SettingsFirstQualityRow();
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        if (l_iLevel == m_oGraphicsLevel.f_Current()) return;
        if (!m_oGraphicsLevel.f_NeedsRestart(l_iLevel)) { m_oGraphicsLevel.f_Apply(l_iLevel); return; }
        m_oMenuState.m_bInGameLangConfirmOpen = true;
        m_oMenuState.m_bInGameConfirmIsStyle = false;
        m_oMenuState.m_bInGameConfirmIsQuality = true;
        m_oMenuState.m_iInGameLangConfirmIdx = l_iLevel;
        m_oMenuState.m_bInGameLangConfirmYes = true;
    } else if (m_oMenuState.m_iInGameMenuSel < f_SettingsFirstGraphicsRow() + toms::gfx::g_iCount) {
        m_oWalkView.f_CycleGfx(m_oMenuState.m_iInGameMenuSel - f_SettingsFirstGraphicsRow());   // Settings > Graphics (docs/engine/27)
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    }
}

void toms::cGameUi::f_InGameMenuBack() {
    if (!m_oMenuState.m_bInGameMenuOpen) return;
    if (m_oMenuState.m_bInGameLangConfirmOpen) { m_oMenuState.m_bInGameLangConfirmOpen = false; m_oMenuState.m_bInGameConfirmIsGiveUp = false; m_oAudio.f_Play(toms::key::g_pszSfxCloseUi); return; }
    if (m_oMenuState.m_eInGameMenuPage != eInGameMenuPage::Main) {
        // Back to the list, on the row that opened the page (found by name: Forge and Village are
        // only there once unlocked, so the rows move).
        eMainMenuRow l_eFrom = eMainMenuRow::Settings;
        if (m_oMenuState.m_eInGameMenuPage == eInGameMenuPage::Skills) l_eFrom = eMainMenuRow::Skills;
        if (m_oMenuState.m_eInGameMenuPage == eInGameMenuPage::Forge)  l_eFrom = eMainMenuRow::Forge;
        if (m_oMenuState.m_eInGameMenuPage == eInGameMenuPage::Hub)    l_eFrom = eMainMenuRow::Village;
        m_oMenuState.m_iInGameMenuSel = f_MainMenuRowIndex(l_eFrom);
        m_oMenuState.m_eInGameMenuPage = eInGameMenuPage::Main;
        m_oAudio.f_Play(toms::key::g_pszSfxCloseUi);
        return;
    }
    f_ClosePlayerMenu();
}

// Saves, tears down transient modal/run-in-progress state, and reopens the title -- the
// inverse of newGame()/applyLoadedRun() (see their resets for what this mirrors). Unlike
// newGame(), this deliberately leaves pl/meta_/entityStatus_/activeSlot_/curStage alone: the
// run is only SUSPENDED, not discarded, so Continue can pick it back up.
void toms::cGameUi::f_ReturnToTitle() {
    f_SaveCurrentRun();   // flush before leaving so nothing is lost
    m_oCs = sCombatState{};
    m_oDlg.m_bInDialogue = false; m_oDlg.m_vDlgChoices.clear(); m_oDlg.m_strDlgNode = "root";
    m_oShop.m_bStoreOpen = false; m_oShop.m_bStoreUnlockDlg = false; m_oShop.m_bStoreFromMenu = false;
    m_oTravel.m_bStageSelectOpen = false; m_oTravel.m_bStairsConfirmOpen = false;
    if (m_oMenuState.m_bInGameMenuOpen) f_CloseInGameMenu();
    m_mapMissionTrackers.clear();
    m_vNotifications.clear();
    m_oTitle.f_SetRunInProgress(false);
    m_oTitle.f_Open();
    m_oBus.f_Publish(sArtStyleAsked{});   // a style chosen during the run applies now (nothing of the run is on screen)
    f_RefreshSlots();
}

void toms::cGameUi::f_StoreKey(int l_iKey) {
    // unlock dialog: Enter/Esc/Space confirms
    if (m_oShop.m_bStoreUnlockDlg) {
        if (l_iKey == 13 || l_iKey == 27 || l_iKey == 32) { m_oShop.m_bStoreUnlockDlg = false; m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick); }
        return;
    }
    if (!m_oShop.m_bStoreOpen) return;
    if (m_oShop.m_iDebugBuy >= 0) { if (l_iKey == 13 || l_iKey == 32 || l_iKey == 27) f_AnswerDebugBuy(l_iKey != 27); return; }
    // Milestone 8: storeSel_ is an index into the current tab's filtered list, not storeItems_
    // directly (see storeTabIndices()) -- map through it before buying.
    std::vector<int> l_vIdxList = f_StoreTabIndices();
    const bool l_bSell = m_oShop.m_iStoreTab == m_iStoreSellTab;   // the Sell tab (docs/gameplay/30 §3)
    int l_iN = l_bSell ? (int)f_SellRows().size() : (int)l_vIdxList.size();
    if (l_iKey == 27) { f_CloseStore(); return; }                       // Esc closes
    if (l_iKey == 13 || l_iKey == 32) {                                  // Enter/Space buys (sells)
        if (m_oShop.m_iStoreSel >= 0 && m_oShop.m_iStoreSel < l_iN) { if (l_bSell) f_SellItem(m_oShop.m_iStoreSel); else f_BuyStoreItem(l_vIdxList[m_oShop.m_iStoreSel]); }
        return;
    }
    if (l_iKey == 262 || l_iKey == 263) {                                // right/left arrow
        m_oShop.m_iStoreSel += (l_iKey == 262) ? 1 : -1;
        if (m_oShop.m_iStoreSel < 0) m_oShop.m_iStoreSel = l_iN-1; if (m_oShop.m_iStoreSel >= l_iN) m_oShop.m_iStoreSel = 0;
        return;
    }
    if (l_iKey >= '1' && l_iKey <= '9') {                                // number keys select
        int l_iSel = l_iKey - '1';
        if (l_iSel < l_iN) m_oShop.m_iStoreSel = l_iSel;
    }
}

// Run from Visual Studio: an item that cannot be bought now can be had for nothing, to test it. False: not such a run.
bool toms::cGameUi::f_AskDebugBuy(int l_iIdx) {
    if (!m_oTower.m_bDeveloper) return false;
    m_oShop.m_iDebugBuy = l_iIdx;
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    return true;
}

void toms::cGameUi::f_AnswerDebugBuy(bool l_bYes) {
    const int l_iIdx = m_oShop.m_iDebugBuy;
    m_oShop.m_iDebugBuy = -1;
    if (l_bYes && l_iIdx >= 0 && l_iIdx < (int)m_oShop.m_vStoreItems.size()) f_GetStoreItem(m_oShop.m_vStoreItems[(size_t)l_iIdx]);
    else m_oAudio.f_Play(toms::key::g_pszSfxCloseUi);
}

void toms::cGameUi::f_FillDebugBuy(toms::sUiStairs& l_oS) const {
    const sStoreItemDef& l_oD = m_oShop.m_vStoreItems[(size_t)m_oShop.m_iDebugBuy];
    std::string l_strWhy = f_StoreWaitsForTown(l_oD) ? toms::f_FillText(m_oLocale.f_Tr(toms::STORE_TEXT::g_pszTownNeedStatus), {{toms::field::g_pszName, m_oLocale.f_Field(l_oD.m_jTownTitle)}}) : f_StoreLocked(l_oD) ? f_BuildNeedLines(l_oD) : std::string();
    if (m_oPl.m_iGold < l_oD.f_LiveCost()) l_strWhy += (l_strWhy.empty() ? "" : "\n") + f_TrParam(m_oLocale.f_Tr(toms::STORE_TEXT::g_pszToastInsufficientGold), toms::field::g_pszCost, std::to_string(l_oD.f_LiveCost()));
    l_oS.m_bVisible = true;
    l_oS.m_strQuestion = m_oLocale.f_Tr(toms::STORE_TEXT::g_pszDebugBuyTitle);
    l_oS.m_strBody = toms::f_FillText(m_oLocale.f_Tr(toms::STORE_TEXT::g_pszDebugBuyBody), {{toms::field::g_pszName, m_oItems.f_Name(l_oD.m_strId, m_oLocale)}, {toms::field::g_pszLines, l_strWhy}});
    l_oS.m_strYesLabel = m_oLocale.f_Tr(toms::MENU_TEXT::g_pszYes) + " (Enter)";
    l_oS.m_strNoLabel = m_oLocale.f_Tr(toms::MENU_TEXT::g_pszNo) + " (Esc)";
}

// What a weapon still needs to be built: an item a line, and which monster has it
std::string toms::cGameUi::f_BuildNeedLines(const sStoreItemDef& l_oD) const {
    std::string l_strLines;
    for (const toms::sStoreBuildMissing& l_oM : toms::f_StoreBuildMissing(l_oD.m_oBuild, m_oPl.m_vInv)) {
        const auto l_itM = m_oData.m_mapEnemyTpl.find(l_oM.m_oNeed.m_strMonster);
        const std::string l_strMonster = l_itM != m_oData.m_mapEnemyTpl.end() && l_itM->second.contains(toms::field::g_pszName)
                                       ? m_oLocale.f_Field(l_itM->second[toms::field::g_pszName]) : l_oM.m_oNeed.m_strMonster;
        l_strLines += (l_strLines.empty() ? "" : "\n") +
                      toms::f_FillText(m_oLocale.f_Tr(toms::STORE_TEXT::g_pszBuildNeedLine),
                                       {{toms::field::g_pszMaterial, m_oItems.f_Name(l_oM.m_oNeed.m_strItem, m_oLocale)},
                                        {toms::field::g_pszCount, std::to_string(l_oM.m_oNeed.m_iCount)},
                                        {toms::field::g_pszHave, std::to_string(l_oM.m_iHave)},
                                        {toms::field::g_pszMonster, l_strMonster},
                                        {toms::field::g_pszFloor, toms::f_FloorLabel(l_oM.m_oNeed.m_strFloor)}});
    }
    return l_strLines;
}

void toms::cGameUi::f_BuyStoreItem(int l_iIdx) {
    if (l_iIdx < 0 || l_iIdx >= (int)m_oShop.m_vStoreItems.size()) return;
    sStoreItemDef& l_oD = m_oShop.m_vStoreItems[l_iIdx];
    // Gear the player already owns is not bought twice: tapping it wears it.
    if (m_oProgress.f_IsGearType(m_oItems.f_Type(l_oD.m_strId)) && std::find(m_oGear.f_Owned().begin(), m_oGear.f_Owned().end(), l_oD.m_strId) != m_oGear.f_Owned().end()) {
        m_oProgress.f_EquipGear(l_oD.m_strId);
        m_oShop.m_strToastMsg = f_TrParam(m_oLocale.f_Tr(toms::STORE_TEXT::g_pszToastPurchaseSuccess), toms::field::g_pszName, m_oItems.f_Name(l_oD.m_strId, m_oLocale));
        m_oShop.m_iToastTimer = 1200;
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        m_oBus.f_Publish(toms::sProgressChanged{});
        return;
    }
    if (f_StoreLocked(l_oD)) {   // built from items not all got yet: a dialog says each one short, and which monster has it
        if (f_AskDebugBuy(l_iIdx)) return;
        m_oAudio.f_Play(toms::key::g_pszSfxDeny);
        if (f_StoreWaitsForTown(l_oD)) {   // or sold only once a house of the town stands again (docs/gameplay/53 §4)
            m_oBus.f_Publish(toms::sAnnounce{m_oLocale.f_Tr(toms::STORE_TEXT::g_pszTownNeedTitle), toms::f_FillText(m_oLocale.f_Tr(toms::STORE_TEXT::g_pszTownNeedBody),
                                             {{toms::field::g_pszName, m_oItems.f_Name(l_oD.m_strId, m_oLocale)}, {toms::field::g_pszQuest, m_oLocale.f_Field(l_oD.m_jTownTitle)}})});
            return;
        }
        m_oBus.f_Publish(toms::sAnnounce{m_oLocale.f_Tr(toms::STORE_TEXT::g_pszBuildNeedTitle),
                                         toms::f_FillText(m_oLocale.f_Tr(toms::STORE_TEXT::g_pszBuildNeedBody),
                                                          {{toms::field::g_pszWeapon, m_oItems.f_Name(l_oD.m_strId, m_oLocale)},
                                                           {toms::field::g_pszLines, f_BuildNeedLines(l_oD)}})});
        return;
    }
    int l_iCost = l_oD.f_LiveCost();
    if (m_oPl.m_iGold < l_iCost) {
        if (f_AskDebugBuy(l_iIdx)) return;
        // not enough gold -> toast + shake (simple effect), no purchase
        m_oShop.m_strToastMsg = f_TrParam(m_oLocale.f_Tr(toms::STORE_TEXT::g_pszToastInsufficientGold), toms::field::g_pszCost, std::to_string(l_iCost));
        m_oShop.m_iToastTimer = 1600;
        m_oShop.m_iShakeTimer = 350;
        m_oAudio.f_Play(toms::key::g_pszSfxDeny);
        return;
    }
    m_oPl.m_iGold -= l_iCost;
    toms::f_StoreBuildUseMaterial(l_oD.m_oBuild, m_oPl.m_vInv);   // a weapon built from a material uses it
    l_oD.m_iPurchases++;
    f_GetStoreItem(l_oD);
}

// The item is the hero's now, paid or (a developer's test) not.
void toms::cGameUi::f_GetStoreItem(const sStoreItemDef& l_oD) {
    // A weapon / armor / talent joins the owned gear and is worn at once (the Equipment tab swaps it
    // later); a consumable is used right away, as the store always did.
    const bool l_bGear = m_oProgress.f_IsGearType(m_oItems.f_Type(l_oD.m_strId));
    if (l_bGear) m_oProgress.f_OwnGear(l_oD.m_strId, true);
    else if (m_oItems.f_Stats(l_oD.m_strId).empty()) m_oPl.m_vInv.push_back(l_oD.m_strId);   // a material: into the bag
    else m_oStory.f_ApplyStats(l_oD.m_strId, m_oItems.f_Stats(l_oD.m_strId));
    // gear is worn at once: say so, and where to change it (docs/gameplay/17 I7)
    m_oShop.m_strToastMsg = f_TrParam(m_oLocale.f_Tr(l_bGear ? toms::STORE_TEXT::g_pszToastGearWorn : toms::STORE_TEXT::g_pszToastPurchaseSuccess), toms::field::g_pszName, m_oItems.f_Name(l_oD.m_strId, m_oLocale));
    m_oShop.m_iToastTimer = l_bGear ? 2600 : 1400;
    m_oAudio.f_Play(toms::key::g_pszSfxGetItem);
    m_oBus.f_Publish(toms::sProgressChanged{});   // a purchase changes gold/stats/equipment: autosave will flush it
}

bool toms::cGameUi::f_StoreLocked(const sStoreItemDef& l_oD) const {
    const bool l_bOwned = std::find(m_oGear.f_Owned().begin(), m_oGear.f_Owned().end(), l_oD.m_strId) != m_oGear.f_Owned().end();
    return (!l_bOwned && f_StoreWaitsForTown(l_oD)) || toms::f_StoreBuildLocked(l_oD.m_oBuild, l_bOwned, m_oPl.m_vInv);
}

bool toms::cGameUi::f_StoreWaitsForTown(const sStoreItemDef& l_oD) const { return !l_oD.m_strTown.empty() && !m_oRun.f_Flag(toms::key_prefix::g_pszQuestDone + l_oD.m_strTown); }

// A monster's event ("unlockWeapon", events/weapons/): its material into the bag, and a dialog says the
// store can build the weapon now. The weapon owned already (the trial's): its "ownedGives" instead, with their own dialog
// (Q220). Nothing when the material is in the bag already.
void toms::cGameUi::f_UnlockStoreWeapon(const std::string& l_strWeapon) {
    const auto l_it = std::find_if(m_oShop.m_vStoreItems.begin(), m_oShop.m_vStoreItems.end(),
                                   [&](const sStoreItemDef& l_oD) { return l_oD.m_strId == l_strWeapon && l_oD.m_oBuild.f_On(); });
    if (l_it == m_oShop.m_vStoreItems.end()) { std::fprintf(stderr, "[store] unlockWeapon: '%s' has no \"build\" in store.json\n", l_strWeapon.c_str()); return; }
    const bool l_bOwned = std::find(m_oGear.f_Owned().begin(), m_oGear.f_Owned().end(), l_strWeapon) != m_oGear.f_Owned().end();
    const std::vector<std::string> l_vGot = toms::f_StoreBuildReward(l_it->m_oBuild, l_bOwned, m_oPl.m_vInv);
    if (l_vGot.empty()) return;
    m_oPl.m_vInv.insert(m_oPl.m_vInv.end(), l_vGot.begin(), l_vGot.end());
    m_oAudio.f_Play(toms::key::g_pszSfxWandHint);
    const std::map<std::string, std::string> l_mapVars = {{toms::field::g_pszWeapon, m_oItems.f_Name(l_strWeapon, m_oLocale)},
                                                          {toms::field::g_pszMaterial, m_oItems.f_Name(l_it->m_oBuild.m_strMaterial, m_oLocale)}};
    if (l_bOwned) {   // the weapon is had already (the trial's pick; Q220): the smith turns the material into upgrade materials
        std::string l_strItems;
        for (const auto& [l_strItem, l_iN] : l_it->m_oBuild.m_vOwnedGives)
            l_strItems += (l_strItems.empty() ? "" : ", ") + m_oItems.f_Name(l_strItem, m_oLocale) + " x" + std::to_string(l_iN);
        std::map<std::string, std::string> l_mapOwned = l_mapVars;
        l_mapOwned[toms::field::g_pszItems] = l_strItems;
        m_oBus.f_Publish(toms::sAnnounce{m_oLocale.f_Tr(toms::STORE_TEXT::g_pszBuildOwnedTitle),
                                         toms::f_FillText(m_oLocale.f_Tr(toms::STORE_TEXT::g_pszBuildOwnedBody), l_mapOwned)});
    } else {
        m_oMenuState.m_bNewsStore = true;   // the store's news dot
        std::string l_strBody = toms::f_FillText(m_oLocale.f_Tr(toms::STORE_TEXT::g_pszBuildUnlockedBody), l_mapVars);
        std::string l_strRest;   // the other items still short (Q221)
        for (const toms::sStoreBuildMissing& l_oM : toms::f_StoreBuildMissing(l_it->m_oBuild, m_oPl.m_vInv))
            l_strRest += (l_strRest.empty() ? "" : ", ") + m_oItems.f_Name(l_oM.m_oNeed.m_strItem, m_oLocale) + " x" + std::to_string(l_oM.m_oNeed.m_iCount);
        if (!l_strRest.empty())
            l_strBody += "\n" + toms::f_FillText(m_oLocale.f_Tr(toms::STORE_TEXT::g_pszBuildUnlockedMore), {{toms::field::g_pszItems, l_strRest}});
        m_oBus.f_Publish(toms::sAnnounce{m_oLocale.f_Tr(toms::STORE_TEXT::g_pszBuildUnlockedTitle), l_strBody});
    }
    m_oBus.f_Publish(toms::sProgressChanged{});
}

std::vector<std::string> toms::cGameUi::f_SellRows() const {
    std::vector<std::string> l_vOut;
    for (const toms::sStackedItem& l_oS : toms::f_StackItems(m_oPl.m_vInv)) {
        const std::string l_strType = m_oItems.f_Type(l_oS.m_strId);
        if (l_strType == toms::item_type::g_pszMaterial || l_strType == toms::item_type::g_pszJunk) l_vOut.push_back(l_oS.m_strId);
    }
    return l_vOut;
}

int toms::cGameUi::f_SellPrice(const std::string& l_strId) const {
    const nlohmann::json* l_pD = m_oItems.f_Def(l_strId);
    if (!l_pD) return 0;
    const int l_iSell = l_pD->value(toms::field::g_pszSell, -1);
    return l_iSell >= 0 ? l_iSell : std::max(0, l_pD->value(toms::field::g_pszPrice, 0) / 2);
}

void toms::cGameUi::f_SellItem(int l_iRow) {
    const std::vector<std::string> l_vRows = f_SellRows();
    if (l_iRow < 0 || l_iRow >= (int)l_vRows.size()) return;
    const std::string l_strId = l_vRows[(size_t)l_iRow];
    const auto l_itIt = std::find(m_oPl.m_vInv.begin(), m_oPl.m_vInv.end(), l_strId);
    if (l_itIt == m_oPl.m_vInv.end()) return;
    m_oPl.m_vInv.erase(l_itIt);
    const int l_iGold = f_SellPrice(l_strId);
    m_oPl.m_iGold += l_iGold;
    m_oShop.m_strToastMsg = f_TrParam(f_TrParam(m_oLocale.f_Tr(toms::STORE_TEXT::g_pszToastSold), toms::field::g_pszName, m_oItems.f_Name(l_strId, m_oLocale)), toms::field::g_pszGold, std::to_string(l_iGold));
    m_oShop.m_iToastTimer = 1400;
    m_oAudio.f_Play(toms::key::g_pszSfxGetItem);
    const int l_iLeft = (int)f_SellRows().size();
    if (m_oShop.m_iStoreSel >= l_iLeft) m_oShop.m_iStoreSel = std::max(0, l_iLeft - 1);
    m_oBus.f_Publish(toms::sProgressChanged{});
}
