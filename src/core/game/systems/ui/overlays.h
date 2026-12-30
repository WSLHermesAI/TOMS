// overlays.h -- what is open over the world (docs/project/14 §9): a battle or its result, a dialogue, the store, Stage
// Select, the stairs' confirm, the title, the player menu, an ending, a notice, the main screen. Handed those states once;
// any system asks it before it lets the world move (f_ModalActive).
#pragma once

#include "game_fwd.h"   // every type below by name only; the .cpp includes what it looks into

#include <string>

namespace toms {

// The data cOverlays works on, owned by the game (or its nodes): handed in once, when the game makes it.
struct sOverlaysData {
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
    toms::sCinemaState& m_oCinemaState;
    toms::sTownWorkState& m_oWorkState;
};

class cOverlays : private sOverlaysData {
public:
    using sData = sOverlaysData;
    explicit cOverlays(const sData& l_oD) : sOverlaysData(l_oD) {}

    // Milestone 7 bugfix: cs.won (the post-victory "press any key to continue" pause) must count
    // as a modal overlay too, not just cs.active -- otherwise the world underneath (movement,
    // NPC interact, the store icon, Tab/B shortcuts) keeps responding to input while the victory
    // screen is still up. See docs/project/progress_report/PROGRESS_REPORT.md's Milestone 7 log for the report this fixes.
    bool f_ModalActive() const;
    bool f_OverMain() const;   // ...not counting the main screen itself: a list, a menu, a talk, the title, ... over it
    bool f_StoreModal() const;
    bool f_EndingActive() const;
    bool f_MainOpen() const;
    bool f_MainModal() const;
    // A news dialog (announce.h) comes first, alone: a talk, a mini-game, a yes/no box or the store's "open!" box opened
    // with it waits, unseen, until its OK (the owner, 2026-12-21: "show talking UI after click confirm").
    bool f_NewsOpen() const;
    bool f_TalkShown() const;

};

}  // namespace toms
