// overlays.cpp -- see overlays.h.
#include "overlays.h"

#include "battle_state.h"
#include "cinema_state.h"
#include "dialogue_state.h"
#include "main_screen_node.h"
#include "menu_state.h"
#include "mini_game_state.h"
#include "shop_state.h"
#include "title_screen.h"
#include "tower_state.h"
#include "town_work_state.h"
#include "travel_state.h"

bool toms::cOverlays::f_ModalActive() const { return f_OverMain() || f_MainOpen(); }
bool toms::cOverlays::f_OverMain() const { return m_oCinemaState.m_bOn || m_oWorkState.f_On() || m_oCs.m_bActive || m_oCs.m_bWon || m_oMiniGame.m_bOpen || m_oDlg.m_bInDialogue || m_oShop.m_bStoreOpen || m_oShop.m_bStoreUnlockDlg || m_oTravel.m_bStageSelectOpen || m_oTravel.m_bStairsConfirmOpen || m_oTravel.m_bCutting || m_oTitle.f_IsOpen() || m_oMenuState.m_bInGameMenuOpen || f_EndingActive() || f_NewsOpen() || m_oTower.m_oTally.m_bOpen || m_oTower.m_bNoStamina || (f_MainOpen() && (m_oMain.f_Panel() != toms::eMainPanel::None || !m_oMain.f_Confirm().empty())); }

bool toms::cOverlays::f_NewsOpen() const { return !m_oCinemaState.m_bOn && !m_oTravel.m_vNotices.empty(); }   // (a cinematic's news come after it)

bool toms::cOverlays::f_TalkShown() const { return m_oDlg.m_bInDialogue && !f_NewsOpen(); }

bool toms::cOverlays::f_StoreModal() const { return m_oShop.m_bStoreOpen || m_oShop.m_bStoreUnlockDlg; }

bool toms::cOverlays::f_EndingActive() const { return !m_strActiveEndingId.empty(); }

bool toms::cOverlays::f_MainOpen() const { return m_oMain.f_Active(); }

bool toms::cOverlays::f_MainModal() const { return f_MainOpen() || m_oTower.m_oTally.m_bOpen || m_oTower.m_bNoStamina; }
