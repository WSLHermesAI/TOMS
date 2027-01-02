// game_cloud.cpp -- the game's side of the cloud saves (cloud/cloud_save.h; docs/gameplay/59): a slot read and written, the run loaded
// again when the cloud's save is picked, the question asked when nothing else is on the screen.
#include "game_internal.h"   // game.h, game_helpers.h
#include "battle_state.h"
#include "cinema_state.h"
#include "cloud/cloud_platform.h"
#include "cloud/cloud_save.h"
#include "cloud/cloud_text.h"
#include "dialogue_state.h"
#include "event_bus.h"
#include "field_keys.h"
#include "game_art.h"
#include "game_events.h"
#include "game_ui_system.h"
#include "localization.h"
#include "names/cloud_names.h"
#include "res_keys.h"
#include "save_slots.h"
#include "save_state.h"
#include "stair_links.h"   // f_FillText
#include "text_keys.h"
#include "title_screen.h"
#include "travel_state.h"

#include <chrono>

namespace {

constexpr int g_iCloseMaxMs = 4000;   // the game ends: at most this long for the last changes (what is not sent goes at the next start)
int64_t f_NowMs() { return (int64_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

bool f_WriteStored(const std::string& l_strFolder, const toms::sStoredSave& l_oSave) {
    nlohmann::json l_jHeader;
    for (const char* l_pszField : {toms::field::g_pszSavedAt, toms::field::g_pszPlayTimeSec, toms::field::g_pszStageName})
        if (l_oSave.m_jIndex.contains(l_pszField)) l_jHeader[l_pszField] = l_oSave.m_jIndex[l_pszField];
    return toms::cSaveStore().f_Write(l_strFolder, l_jHeader, l_oSave.m_mapParts);
}

}  // namespace

void cGame::f_StartCloud(const std::string& l_strRules) {
    const nlohmann::json l_jRules = toms::game_detail::f_ReadJsonFile(l_strRules.empty() ? m_oArt.f_PathOf(toms::key::g_pszDataCloud) : l_strRules);
    const std::string l_strDir = toms::f_DefaultSaveDir();
    toms::sCloudHooks l_oH;
    l_oH.m_fnRead = [this, l_strDir](int l_iSlot) { m_oUi.f_WaitSaved(); return toms::f_ReadSaveFolder(toms::f_SlotFolder(l_strDir, l_iSlot)); };
    l_oH.m_fnWrite = [this, l_strDir](int l_iSlot, const toms::sStoredSave& l_oSave) { m_oUi.f_WaitSaved(); return f_WriteStored(toms::f_SlotFolder(l_strDir, l_iSlot), l_oSave); };
    l_oH.m_fnKeep = [l_strDir](int l_iSlot, const toms::sStoredSave& l_oSave) { f_WriteStored(toms::f_SlotFolder(l_strDir + "/" + toms::cloud::g_pszKeptFolder, l_iSlot), l_oSave); };
    l_oH.m_fnInUse = [this](int l_iSlot) { return !m_oTitle.f_IsOpen() && m_oSave.m_iActiveSlot == l_iSlot; };
    l_oH.m_fnTaken = [this](int l_iSlot) {
        if (!m_oTitle.f_IsOpen() && m_oSave.m_iActiveSlot == l_iSlot) m_oUi.f_ContinueFromSlot(l_iSlot);   // the run he was in goes on from the cloud's
        m_oUi.f_RefreshSlots();
        m_oBus.f_Publish(toms::sNotify{toms::f_FillText(m_oLocale.f_Tr(toms::CLOUD_TEXT::g_pszTaken), {{toms::field::g_pszSlot, std::to_string(l_iSlot)}})});
    };
    const std::string l_strPage = "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>TOMS</title></head><body style=\"font:20px sans-serif;text-align:center;margin-top:20vh\">" +   // name-ok
                                  m_oLocale.f_Tr(toms::CLOUD_TEXT::g_pszPageDone) + "</body></html>";
    m_oCloud.f_Start(l_jRules, l_strPage, m_oTitle.f_SlotCount(), l_strDir, toms::f_MakeCloudPlatform(), std::move(l_oH));
    m_oTitle.f_SetCloudRow(m_oCloud.f_State() != toms::eCloudState::Off);
}

void cGame::f_CloseCloud() { m_oCloud.f_Close(g_iCloseMaxMs); }

void cGame::f_StepCloud() {
    m_oCloud.f_Update(f_NowMs());
    const toms::sCloudChoice* l_pC = m_oCloud.f_Choice();
    if (m_oTitle.f_IsOpen()) {
        m_bCloudAsked = false;
        if (l_pC && !m_oTitle.f_AnyConfirmOpen()) m_oTitle.f_AskCloud(l_pC->f_CloudLonger());   // the one played longer is marked
        return;
    }
    if (!l_pC || m_bCloudAsked || m_oCs.m_bActive || m_oCs.m_bWon || m_oCinemaState.m_bOn || m_oDlg.m_bInDialogue || f_NoticeOpen() || f_AutoRunning()) return;
    const toms::sCloudQuestion l_oQ = toms::f_CloudQuestion(m_oLocale, l_pC);
    toms::sNotice l_oN;
    l_oN.m_strTitle = l_oQ.m_strTitle;
    l_oN.m_strBody = l_oQ.m_strBody;
    l_oN.m_strYes = l_oQ.m_strYes;
    l_oN.m_strOk = l_oQ.m_strNo;   // (Esc too: he plays on with the one he is in)
    l_oN.m_fnYes = [this] { f_ChooseCloud(true); };
    l_oN.m_fnNo = [this] { f_ChooseCloud(false); };
    m_oTravel.m_vNotices.push_back(std::move(l_oN));
    m_bCloudAsked = true;
}

void cGame::f_ChooseCloud(bool l_bCloud) {
    m_bCloudAsked = false;
    if (!l_bCloud && !m_oTitle.f_IsOpen()) f_FlushSave();
    m_oCloud.f_Choose(f_NowMs(), l_bCloud);
}
