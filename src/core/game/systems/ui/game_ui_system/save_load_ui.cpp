// save_load_ui.cpp -- the Save / Load screen (saveload.rml): what it shows (player_menu_ui.h), what its buttons do (game_ui_system.h).
#include "player_menu_ui.h"

#include "Audio.h"
#include "cloud/cloud_text.h"
#include "event_bus.h"
#include "field_keys.h"
#include "file_gate.h"
#include "game_events.h"
#include "game_helpers.h"
#include "localization.h"
#include "menu_state.h"
#include "res_keys.h"
#include "save_slots.h"
#include "save_state.h"
#include "shop_state.h"
#include "text_keys.h"
#include "title_screen.h"
#include "ui_state.h"

#include <algorithm>
#include <cstdio>
#include <string>

using namespace toms::game_detail;

// Its own screen over the menu: a Save tab and a Load tab over the same slot cards. Choosing a slot only
// opens a confirmation; nothing is written or loaded until the player says yes. Saving into a slot makes
// it the run's slot (autosave writes there from then on), as loading one does.

void toms::cGameUi::f_OpenSaveLoad(int l_iMode) {
    m_oMenuState.m_bSaveLoadOpen = true;
    m_oMenuState.m_iSaveLoadMode = (l_iMode == 2 && m_oFileGate.f_DebugOn(toms::field::g_pszSaveDebugTab)) ? 2 : l_iMode == 1 ? 1 : 0;   // 2: Debug (debug.json)
    m_oMenuState.m_bSaveLoadConfirm = false;
    m_oMenuState.m_vSaveLoadSlots.clear();
    const std::string l_strDir = toms::f_DefaultSaveDir();
    f_WaitSaved();
    for (int l_iI = 1; l_iI <= m_oTitle.f_SlotCount(); l_iI++) m_oMenuState.m_vSaveLoadSlots.push_back(toms::f_SummarizeSlot(l_strDir, l_iI));
    m_oMenuState.m_iSaveLoadSel = std::max(0, std::min(m_oSave.m_iActiveSlot - 1, (int)m_oMenuState.m_vSaveLoadSlots.size() - 1));
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
}

void toms::cGameUi::f_SaveLoadAsk(int l_iIndex) {
    if (l_iIndex < 0 || l_iIndex >= (int)m_oMenuState.m_vSaveLoadSlots.size()) return;
    m_oMenuState.m_iSaveLoadSel = l_iIndex;
    const bool l_bExists = m_oMenuState.m_vSaveLoadSlots[l_iIndex].m_bExists;
    if (m_oMenuState.m_iSaveLoadMode == 2) {   // Debug: "Clear" (a damaged save too); "No" preselected, as nothing comes back
        if (!l_bExists && !m_oMenuState.m_vSaveLoadSlots[l_iIndex].m_bDamaged) { m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }
        m_oMenuState.m_bSaveLoadConfirm = true;
        m_oMenuState.m_bSaveLoadConfirmYes = false;
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        return;
    }
    if (m_oMenuState.m_iSaveLoadMode == 1 && !l_bExists) { m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }   // nothing to load
    if (m_oMenuState.m_iSaveLoadMode == 0 && m_oMenuState.m_vSaveLoadSlots[l_iIndex].m_bNewer) { m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }   // a newer game's save stays
    m_oMenuState.m_bSaveLoadConfirm = true;
    // The safe answer is preselected wherever something is lost: overwriting a save, leaving the run.
    m_oMenuState.m_bSaveLoadConfirmYes = m_oMenuState.m_iSaveLoadMode == 0 && !l_bExists;
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
}

void toms::cGameUi::f_SaveLoadAnswer(bool l_bYes) {
    if (!m_oMenuState.m_bSaveLoadConfirm) return;
    m_oMenuState.m_bSaveLoadConfirm = false;
    if (!l_bYes) { m_oAudio.f_Play(toms::key::g_pszSfxCloseUi); return; }
    const int l_iSlot = m_oMenuState.m_iSaveLoadSel + 1;
    if (m_oMenuState.m_iSaveLoadMode == 2) {   // Debug: the slot's save and its backup deleted (docs/engine/26 §4.5)
        f_WaitSaved();
        toms::f_DeleteSlot(toms::f_DefaultSaveDir(), l_iSlot);
        m_oMenuState.m_vSaveLoadSlots[m_oMenuState.m_iSaveLoadSel] = toms::f_SummarizeSlot(toms::f_DefaultSaveDir(), l_iSlot);
        f_RefreshSlots();   // the title's Continue list
        m_oShop.m_strToastMsg = f_TrParam(m_oLocale.f_Tr(toms::SAVELOAD_TEXT::g_pszCleared), toms::field::g_pszSlot, std::to_string(l_iSlot));
        m_oShop.m_iToastTimer = 1600;
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        return;
    }
    if (m_oMenuState.m_iSaveLoadMode == 0) {
        m_oSave.m_iActiveSlot = l_iSlot;
        m_oSave.m_bSlotReadOnly = false;   // the Save tab never offers a newer game's slot (saveLoadAsk)
        f_SaveCurrentRun();
        f_WaitSaved();   // its card is read again below
        m_oBus.f_Publish(toms::sSlotSaved{true});   // to the cloud at once (docs/gameplay/59)
        m_oMenuState.m_vSaveLoadSlots[m_oMenuState.m_iSaveLoadSel] = toms::f_SummarizeSlot(toms::f_DefaultSaveDir(), l_iSlot);
        m_oShop.m_strToastMsg = f_TrParam(m_oLocale.f_Tr(toms::SAVELOAD_TEXT::g_pszSaved), toms::field::g_pszSlot, std::to_string(l_iSlot));
        m_oShop.m_iToastTimer = 1600;
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    } else if (!f_ContinueFromSlot(l_iSlot)) {   // loading closes the menu (applyLoadedRun)
        m_oAudio.f_Play(toms::key::g_pszSfxDeny);
    }
}

void toms::cPlayerMenuUi::f_SaveLoad(toms::sUiSaveLoad& l_oV) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oV.m_bVisible = true;
    l_oV.m_strTitle = l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszTitle);
    l_oV.m_strHint = l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszHint);
    if (const std::string l_strCloud = toms::f_CloudStatus(l_oL, m_oCloud); !l_strCloud.empty()) l_oV.m_strHint = l_oL.f_Tr(toms::CLOUD_TEXT::g_pszRow) + ": " + l_strCloud;
    l_oV.m_strCloseLabel = l_oL.f_Tr(toms::MENU_TEXT::g_pszBack);
    l_oV.m_vModes.push_back({l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszSave), m_oMenuState.m_iSaveLoadMode == 0, false});
    l_oV.m_vModes.push_back({l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszLoad), m_oMenuState.m_iSaveLoadMode == 1, false});
    const bool l_bDebug = m_oMenuState.m_iSaveLoadMode == 2;
    if (m_oFileGate.f_DebugOn(toms::field::g_pszSaveDebugTab)) l_oV.m_vModes.push_back({l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszDebug), l_bDebug, false});
    if (l_bDebug) l_oV.m_strHint = l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszDebugHint);
    for (size_t l_nI = 0; l_nI < m_oMenuState.m_vSaveLoadSlots.size(); l_nI++) {
        const toms::sSlotSummary& l_oS = m_oMenuState.m_vSaveLoadSlots[l_nI];
        toms::sUiSlot l_oC;
        l_oC.m_strTitle = l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszSlot) + " " + std::to_string(l_nI + 1);
        l_oC.m_bEmpty = !l_oS.m_bExists;
        if (l_oS.m_bExists) {
            const int l_iSec = std::max(0, l_oS.m_iPlayTimeSec);
            char l_pszT[32];
            std::snprintf(l_pszT, sizeof l_pszT, "%02d:%02d:%02d", l_iSec / 3600, (l_iSec / 60) % 60, l_iSec % 60);
            l_oC.m_strLine1 = (l_oS.m_strStageName.empty() ? l_oS.m_strStageId : l_oS.m_strStageName) + "   " + l_oL.f_Tr(toms::HUD_TEXT::g_pszLevel) + " " + std::to_string(l_oS.m_iLv) +
                      "   HP " + std::to_string(l_oS.m_iHp) + "/" + std::to_string(l_oS.m_iMaxhp) + "   " + std::to_string(l_oS.m_iGold) + "G";
            l_oC.m_strLine2 = l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszSavedAt) + " " + l_oS.m_strSavedAt + "    " + l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszPlayTime) + " " + l_pszT;
            if (l_oS.m_bFromBackup) l_oC.m_strLine2 += "    [" + l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszFromBackup) + "]";
            if (l_oS.m_bNewer) l_oC.m_strLine2 += "    [" + l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszNewer) + "]";
        } else if (l_oS.m_bDamaged) {
            l_oC.m_strLine1 = "[" + l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszDamaged) + "]";
        } else {
            l_oC.m_strLine1 = m_oMenuState.m_iSaveLoadMode == 1 ? l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszLoadEmpty) : "[" + l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszEmpty) + "]";
        }
        if ((int)l_nI + 1 == m_oSave.m_iActiveSlot) l_oC.m_strTag = l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszCurrent);
        l_oC.m_bSelected = (int)l_nI == m_oMenuState.m_iSaveLoadSel;
        l_oC.m_bEnabled = l_bDebug ? (l_oS.m_bExists || l_oS.m_bDamaged) : m_oMenuState.m_iSaveLoadMode == 0 ? !l_oS.m_bNewer : l_oS.m_bExists;
        if (l_bDebug && l_oC.m_bEnabled) l_oC.m_strAction = l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszClear);
        l_oV.m_vCards.push_back(l_oC);
    }
    if (m_oMenuState.m_bSaveLoadConfirm && m_oMenuState.m_iSaveLoadSel < (int)m_oMenuState.m_vSaveLoadSlots.size()) {
        const std::string l_strSlot = std::to_string(m_oMenuState.m_iSaveLoadSel + 1);
        const bool l_bExists = m_oMenuState.m_vSaveLoadSlots[m_oMenuState.m_iSaveLoadSel].m_bExists;
        l_oV.m_bConfirmOpen = true;
        if (l_bDebug) {   // "Clear the data of slot 2?" -- Yes / No
            l_oV.m_strConfirmQuestion = f_TrParam(l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszClearConfirm), toms::field::g_pszSlot, l_strSlot);
            l_oV.m_strConfirmBody = l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszClearBody);
            l_oV.m_strYesLabel = l_oL.f_Tr(toms::MENU_TEXT::g_pszYes);
        } else if (m_oMenuState.m_iSaveLoadMode == 1) {
            l_oV.m_strConfirmQuestion = f_TrParam(l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszLoadConfirm), toms::field::g_pszSlot, l_strSlot);
            l_oV.m_strConfirmBody = l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszLoadBody);
            l_oV.m_strYesLabel = l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszLoad);
        } else {
            l_oV.m_strConfirmQuestion = f_TrParam(l_oL.f_Tr(l_bExists ? toms::SAVELOAD_TEXT::g_pszOverwriteConfirm : toms::SAVELOAD_TEXT::g_pszSaveConfirm), toms::field::g_pszSlot, l_strSlot);
            l_oV.m_strConfirmBody = l_bExists ? l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszOverwriteBody) : "";
            l_oV.m_strYesLabel = l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszSave);
        }
        l_oV.m_strNoLabel = l_oL.f_Tr(l_bDebug ? toms::MENU_TEXT::g_pszNo : toms::SAVELOAD_TEXT::g_pszCancel);
        l_oV.m_bConfirmYes = m_oMenuState.m_bSaveLoadConfirmYes;
    }
}
