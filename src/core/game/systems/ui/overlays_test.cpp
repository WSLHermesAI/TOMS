// overlays_test.cpp -- overlays.h: what is open over the world, as an object of its own (docs/project/14 §9). No game:
// the states it is handed, made here, opened and closed one by one. Exits 0 on success.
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

#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    sCombatState l_oCs;
    toms::sMiniGameState l_oMini;
    toms::sDialogueState l_oDlg;
    toms::sShopState l_oShop;
    toms::sTravelState l_oTravel;
    toms::cTitleScreen l_oTitle;
    toms::sMenuState l_oMenu;
    std::string l_strEnding;
    toms::cMainScreenNode l_oMain;
    toms::sTowerState l_oTower;
    toms::sCinemaState l_oCinema;
    toms::sTownWorkState l_oWork;
    const toms::cOverlays l_oO{toms::cOverlays::sData{l_oCs, l_oMini, l_oDlg, l_oShop, l_oTravel, l_oTitle, l_oMenu, l_strEnding, l_oMain, l_oTower, l_oCinema, l_oWork}};

    CHECK(!l_oTitle.f_IsOpen(), "the title starts closed");
    CHECK(!l_oO.f_ModalActive(), "nothing open: the world moves");

    l_oCs.m_bActive = true;
    CHECK(l_oO.f_ModalActive(), "a battle holds the world");
    l_oCs.m_bActive = false; l_oCs.m_bWon = true;
    CHECK(l_oO.f_ModalActive(), "its result too");
    l_oCs.m_bWon = false;

    l_oDlg.m_bInDialogue = true;
    CHECK(l_oO.f_ModalActive(), "a dialogue");
    CHECK(l_oO.f_TalkShown() && !l_oO.f_NewsOpen(), "the talk shows with no news dialog open");
    l_oTravel.m_vNotices.push_back({"Got", "Iron key"});
    CHECK(l_oO.f_NewsOpen() && !l_oO.f_TalkShown() && l_oO.f_ModalActive(), "news first: the talk waits for its OK");
    l_oCinema.m_bOn = true;
    CHECK(!l_oO.f_NewsOpen() && l_oO.f_ModalActive(), "a cinematic holds the world, and the news wait for its end");
    l_oCinema.m_bOn = false;
    l_oTravel.m_vNotices.clear();
    CHECK(l_oO.f_TalkShown(), "after OK the talk shows");
    l_oDlg.m_bInDialogue = false;

    l_oShop.m_bStoreOpen = true;
    CHECK(l_oO.f_ModalActive() && l_oO.f_StoreModal(), "the store");
    l_oShop.m_bStoreOpen = false;
    CHECK(!l_oO.f_StoreModal(), "the store closed");

    l_oTravel.m_bStairsConfirmOpen = true;
    CHECK(l_oO.f_ModalActive(), "the stairs' confirm");
    l_oTravel.m_bStairsConfirmOpen = false;

    l_oMenu.m_bInGameMenuOpen = true;
    CHECK(l_oO.f_ModalActive(), "the player menu");
    l_oMenu.m_bInGameMenuOpen = false;

    l_oWork.m_ePage = toms::eWorkPage::Board;
    CHECK(l_oO.f_ModalActive() && l_oO.f_OverMain(), "the town's board");
    l_oWork.m_ePage = toms::eWorkPage::None;

    l_strEnding = "e_01";
    CHECK(l_oO.f_EndingActive() && l_oO.f_ModalActive(), "an ending");
    l_strEnding.clear();

    l_oTower.m_bNoStamina = true;
    CHECK(l_oO.f_MainModal() && l_oO.f_ModalActive(), "out of stamina: the main screen's box");
    l_oTower.m_bNoStamina = false;

    CHECK(!l_oO.f_ModalActive() && !l_oO.f_MainOpen(), "all closed again");

    if (g_iFail == 0) std::printf("overlays_test: all passed\n");
    return g_iFail == 0 ? 0 : 1;
}
