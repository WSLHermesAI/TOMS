// battle_node.h -- a fight as a node of its own (the owner, 2026-12-07: "a battle manager has the combat system inside and
// the resources shown on the screen"; docs/project/14_GAME_NODES.md). A child of the stage: the floor stays loaded under it.
//
// It owns:
//   * the fight's state (sCombatState, battle_state.h): its monsters, the hero's side, the plays, the moments, the result;
//   * its systems: the timing rules (cCombatSystem), a monster attack's beat (cAttackMoment), the special moves
//     (special_moves.json), the cells (battle.json "cells"), the touch plays' settings (battle.json "plays");
//   * its art: the battle's particle file and the floor's backdrop clip, held while it is loaded. It is a Keep node:
//     fights come often, so its art stays between them and goes only when the game asks (f_Unload).
//
// Step 1 (2026-12-07): the state, systems and art live here; the fight's functions are still cGame's (game_combat*.cpp),
// reaching them through references. Step 2 moves those functions in (docs/project/14 §5).
#pragma once

#include "game_node.h"
#include "battle_state.h"     // sCombatState, sEnemyInst
#include "combat_system.h"    // toms::cCombatSystem
#include "attack_moment.h"    // toms::cAttackMoment
#include "special_moves.h"    // toms::sSpecialMoveTable
#include "battle_cells.h"     // toms::sCellRules
#include "touch_play.h"       // toms::sTouchPlaySettings
#include "resource_types.h"   // toms::res::cParticleRes, cAnimRes

#include <memory>

namespace toms {

namespace res { class cResourceManager; }

class cBattleNode : public cGameNode {
public:
    cBattleNode();

    // ---- its state and systems ----
    ::sCombatState& f_State() { return m_oState; }
    cCombatSystem& f_Combat() { return m_oCombat; }
    cAttackMoment& f_Moment() { return m_oMoment; }
    sSpecialMoveTable& f_SpecialMoves() { return m_oSpecialMoves; }
    sCellRules& f_CellRules() { return m_oCellRules; }
    sTouchPlaySettings& f_TouchSettings() { return m_oTouchSettings; }

    // ---- its art ----
    // The battle's particles (media/fx/battle.particle): loaded once, then kept while the node is loaded. A file that did
    // not load is not asked for again until f_RetryFx (the web: its files may arrive later).
    bool f_LoadFx(res::cResourceManager& l_oRm, const char* l_pszKey);
    void f_RetryFx() { if (!m_spFx) m_bFxTried = false; }
    const std::shared_ptr<res::cParticleRes>& f_Fx() const { return m_spFx; }
    // The floor's backdrop clip (battle.json "backdrops"), held while the node is loaded
    void f_SetBackdrop(std::shared_ptr<res::cAnimRes> l_spA) { m_spBackdrop = std::move(l_spA); }
    const std::shared_ptr<res::cAnimRes>& f_Backdrop() const { return m_spBackdrop; }

protected:
    void f_OnUnload() override;   // its art let go (the game frees what nobody else holds)

private:
    ::sCombatState m_oState;
    cCombatSystem m_oCombat;
    cAttackMoment m_oMoment;
    sSpecialMoveTable m_oSpecialMoves;
    sCellRules m_oCellRules;
    sTouchPlaySettings m_oTouchSettings;
    std::shared_ptr<res::cParticleRes> m_spFx;
    bool m_bFxTried = false;
    std::shared_ptr<res::cAnimRes> m_spBackdrop;
};

}  // namespace toms
