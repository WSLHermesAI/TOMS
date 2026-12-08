// overlays.h -- what is open over the world (docs/project/14 §9): a battle or its result, a dialogue, the store, Stage
// Select, the stairs' confirm, the title, the player menu, an ending, a notice, the main screen. Handed those states once;
// any system asks it before it lets the world move (f_ModalActive).
#pragma once

#include "game_types.h"   // the game's types (everything game.h knew before cGame)

namespace toms {

class cOverlays {
public:
    // The data it works on, owned by the game (or its nodes): handed in once, when the game makes it.
    struct sData {
        sCombatState& m_oCs;
        sMiniGameState& m_oMiniGame;
        toms::sDialogueState& m_oDlg;
        toms::sShopState& m_oShop;
        toms::sTravelState& m_oTravel;
        toms::cTitleScreen& m_oTitle;
        toms::sMenuState& m_oMenuState;
        std::string& m_strActiveEndingId;
        toms::cMainScreenNode& m_oMain;
        toms::sTowerState& m_oTower;
    };
    explicit cOverlays(const sData& l_oD)
        : m_oCs(l_oD.m_oCs), m_oMiniGame(l_oD.m_oMiniGame), m_oDlg(l_oD.m_oDlg), m_oShop(l_oD.m_oShop), m_oTravel(l_oD.m_oTravel), m_oTitle(l_oD.m_oTitle), m_oMenuState(l_oD.m_oMenuState), m_strActiveEndingId(l_oD.m_strActiveEndingId), m_oMain(l_oD.m_oMain), m_oTower(l_oD.m_oTower) {}

    // Milestone 7 bugfix: cs.won (the post-victory "press any key to continue" pause) must count
    // as a modal overlay too, not just cs.active -- otherwise the world underneath (movement,
    // NPC interact, the store icon, Tab/B shortcuts) keeps responding to input while the victory
    // screen is still up. See docs/project/progress_report/PROGRESS_REPORT.md's Milestone 7 log for the report this fixes.
    bool f_ModalActive() const { return m_oCs.m_bActive || m_oCs.m_bWon || m_oMiniGame.m_bOpen || m_oDlg.m_bInDialogue || m_oShop.m_bStoreOpen || m_oShop.m_bStoreUnlockDlg || m_oTravel.m_bStageSelectOpen || m_oTravel.m_bStairsConfirmOpen || m_oTitle.f_IsOpen() || m_oMenuState.m_bInGameMenuOpen || f_EndingActive() || !m_oTravel.m_vNotices.empty() || f_MainModal(); }
    bool f_StoreModal() const { return m_oShop.m_bStoreOpen || m_oShop.m_bStoreUnlockDlg; }
    bool f_EndingActive() const { return !m_strActiveEndingId.empty(); }
    bool f_MainOpen() const { return m_oMain.f_Active(); }
    bool f_MainModal() const { return f_MainOpen() || m_oTower.m_oTally.m_bOpen || m_oTower.m_bNoStamina; }

private:
    sCombatState& m_oCs;
    sMiniGameState& m_oMiniGame;
    toms::sDialogueState& m_oDlg;
    toms::sShopState& m_oShop;
    toms::sTravelState& m_oTravel;
    toms::cTitleScreen& m_oTitle;
    toms::sMenuState& m_oMenuState;
    std::string& m_strActiveEndingId;
    toms::cMainScreenNode& m_oMain;
    toms::sTowerState& m_oTower;
};

}  // namespace toms
