// game_memory.cpp -- what the game itself lets go of, and the dialog when memory is nearly full (docs/engine/33_MEMORY.md). When:
// engine/memory_keeper.h, asked by the host (src/game/src/game_session/session_memory.cpp).
#include "game_internal.h"   // game.h, game_helpers.h
#include "actor_cast.h"
#include "battle_state.h"
#include "cinema_system.h"
#include "dialogue_state.h"
#include "event_bus.h"
#include "field_keys.h"
#include "game_art.h"
#include "game_events.h"
#include "game_settings.h"
#include "graphics_level.h"
#include "localization.h"
#include "memory_keeper.h"
#include "memory_names.h"
#include "res_keys.h"
#include "resource.h"
#include "text_keys.h"
#include "title_screen.h"
#include "travel_state.h"
#include "walk_view3d.h"

using namespace toms::game_detail;

namespace {
// The level below the one in use; -1: none (Low, or Auto on a phone, which is as light)
int f_LowerLevel(int l_iNow, bool l_bPhone) {
    if (l_iNow == toms::gfx::g_iLevelLow || (l_iNow == toms::gfx::g_iLevelAuto && l_bPhone)) return -1;
    return l_iNow == toms::gfx::g_iLevelMedium ? toms::gfx::g_iLevelLow : toms::gfx::g_iLevelMedium;
}
}  // namespace

toms::sKeepRules cGame::f_MemoryRules() const {
    toms::sKeepRules l_oR;
    const nlohmann::json l_jM = f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataMemory));
    if (!l_jM.is_object()) return l_oR;
    l_oR.m_dKeepS = 60.0 * l_jM.value(toms::field::g_pszKeepMinutes, l_oR.m_dKeepS / 60.0);
    l_oR.m_dFullShare = 0.01 * l_jM.value(toms::field::g_pszReleaseAtPercent, l_oR.m_dFullShare * 100.0);
    l_oR.m_dAskShare = 0.01 * l_jM.value(toms::field::g_pszAskAtPercent, l_oR.m_dAskShare * 100.0);
    l_oR.m_dCalmShare = 0.01 * l_jM.value(toms::field::g_pszCalmAtPercent, l_oR.m_dCalmShare * 100.0);
    l_oR.m_dAgainS = l_jM.value(toms::field::g_pszReleaseAgainSeconds, l_oR.m_dAgainS);
    l_oR.m_dAskAgainS = 60.0 * l_jM.value(toms::field::g_pszAskAgainMinutes, l_oR.m_dAskAgainS / 60.0);
    return l_oR;
}

int cGame::f_ReleaseIdle(double l_dNowS, double l_dIdleS, bool l_bFloorLeft) {
    if (l_bFloorLeft) {   // the town, the title: the floor's fighters are no longer waited for
        m_oCast.f_ForgetScene();
        m_oWalkView.f_ForgetFighters();
    }
    const size_t l_nBefore = m_upRes ? m_upRes->size() : 0;
    if (m_upRes) m_upRes->f_ReleaseIdle(l_dNowS, l_dIdleS);
    const int l_iFiles = m_oCast.f_ReleaseIdle(l_dNowS, l_dIdleS);
    f_StepMemoryAsk();
    return l_iFiles + (int)(l_nBefore - (m_upRes ? m_upRes->size() : 0));
}

// Saved at once (a graphics card without memory may end the game); the dialog waits for a quiet moment
void cGame::f_MemoryFull(bool l_bVideo) {
    f_FlushSave();
    m_iMemoryAsk = l_bVideo ? 1 : 2;
}

void cGame::f_StepMemoryAsk() {
    if (m_iMemoryAsk == 0 || m_oTitle.f_IsOpen() || m_oCs.m_bActive || m_oCs.m_bWon || m_oCinemaState.m_bOn || m_oDlg.m_bInDialogue || f_NoticeOpen()) return;
    f_FlushSave();
    const bool l_bLower = f_LowerLevel(m_oGraphicsLevel.f_Current(), m_bPhone) >= 0;
    toms::sNotice l_oN;
    l_oN.m_strTitle = m_oLocale.f_Tr(m_iMemoryAsk == 1 ? toms::MEMORY_TEXT::g_pszVideoTitle : toms::MEMORY_TEXT::g_pszRamTitle);
    l_oN.m_strBody = m_oLocale.f_Tr(l_bLower ? toms::MEMORY_TEXT::g_pszBody : toms::MEMORY_TEXT::g_pszBodyLowest);
    if (l_bLower) {
        l_oN.m_strYes = m_oLocale.f_Tr(toms::MEMORY_TEXT::g_pszLower);
        l_oN.m_strOk = m_oLocale.f_Tr(toms::MEMORY_TEXT::g_pszContinue);
    }
    m_oTravel.m_vNotices.push_back(std::move(l_oN));
    m_iMemoryAsk = 0;
}

// Enter, or a news dialog's first button: with a question, its yes (only the one above asks); else OK
void cGame::f_ConfirmNotice() {
    const bool l_bYes = f_NoticeOpen() && !m_oTravel.m_vNotices.front().m_strYes.empty();
    if (l_bYes && m_oTravel.m_vNotices.front().m_fnYes) {   // a question with an answer of its own
        const std::function<void()> l_fnYes = std::move(m_oTravel.m_vNotices.front().m_fnYes);
        m_oTravel.m_vNotices.front().m_fnNo = nullptr;
        f_DismissNotice();
        l_fnYes();
        return;
    }
    f_DismissNotice();
    if (!l_bYes) return;
    const int l_iLevel = f_LowerLevel(m_oGraphicsLevel.f_Current(), m_bPhone);
    if (l_iLevel < 0) return;
    f_FlushSave();   // (the web starts again when the level has other files)
    m_oGraphicsLevel.f_Apply(l_iLevel);
    m_oBus.f_Publish(toms::sNotify{toms::f_FillText(m_oLocale.f_Tr(toms::MEMORY_TEXT::g_pszLowered), {{toms::field::g_pszName, m_oGraphicsLevel.f_Name(l_iLevel)}})});
}
