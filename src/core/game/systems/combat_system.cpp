// combat_system.cpp -- see combat_system.h (docs/gameplay/27 §2.2).
#include "combat_system.h"

#include "field_keys.h"   // toms::field

#include <algorithm>
#include <cmath>

namespace toms {

CombatRules f_CombatRulesFromJson(const nlohmann::json& l_j, const CombatRules& l_oDefaults) {
    CombatRules l_oR = l_oDefaults;
    if (!l_j.is_object()) return l_oR;
    l_oR.m_iAttackPauseMs = std::max(0, l_j.value(field::g_pszAttackPauseMs, l_oR.m_iAttackPauseMs));
    l_oR.m_bAttackHoldsFoeFire = l_j.value(field::g_pszAttackHoldsFoeFire, l_oR.m_bAttackHoldsFoeFire);
    l_oR.m_bComboHoldsMonsters = l_j.value(field::g_pszComboHoldsMonsters, l_oR.m_bComboHoldsMonsters);
    return l_oR;
}

int CombatSystem::f_MoveMs(int l_iChargeMs, int l_iAtkIntervalMs, float l_fMoveTime, float l_fIntervalMul, bool l_bHasShape, float l_fGapScale) {
    int l_iMs = l_iChargeMs > 0 ? std::max(300, (int)std::lround(l_iChargeMs * l_fIntervalMul))   // its wind-up in ms (16 §4.1)
                                : std::max(300, (int)std::lround(std::max(500, l_iAtkIntervalMs) * l_fMoveTime * l_fIntervalMul));
    if (!l_bHasShape)   // the gap between its attacks, longer (the owner, 2026-11-28; docs/gameplay/27 Q127): its specials keep theirs
        l_iMs = (int)std::lround((float)l_iMs * std::max(0.1f, l_fGapScale));
    return l_iMs;
}

void CombatSystem::f_StartPause(CombatTiming& l_oT, bool l_bHero) const {
    l_oT.m_iAttackPauseMs = std::max(l_oT.m_iAttackPauseMs, m_oRules.m_iAttackPauseMs);
    l_oT.m_bHeroPause = l_bHero;   // (a monster's hit: both sides wait)
}

bool CombatSystem::f_StepPause(CombatTiming& l_oT, int l_iDtMs) const {
    const bool l_bPausing = l_oT.m_iAttackPauseMs > 0;
    if (l_bPausing) l_oT.m_iAttackPauseMs = std::max(0, l_oT.m_iAttackPauseMs - l_iDtMs);
    if (l_oT.m_iAttackPauseMs <= 0) l_oT.m_bHeroPause = false;
    return l_bPausing;
}

FoeStep CombatSystem::f_StepFoe(FoeClock& l_oC, int l_iDtMs, const FoeContext& l_oCtx) const {
    if (l_oC.m_iStaggerMs > 0) {   // stunned: its clock stops
        l_oC.m_iStaggerMs -= l_iDtMs;
        if (l_oC.m_iStaggerMs <= 0) { l_oC.m_iStaggerMs = 0; return FoeStep::StunOver; }
        return FoeStep::Stunned;
    }
    // (the owner 2026-10-26: they keep charging while the player's combo runs; combo_holds_monsters brings back the wait)
    if (l_oC.m_iVolleyHit > 0) {   // a run of hits (16 §4.1): the next one after its gap; the clock waits
        l_oC.m_iVolleyMs -= l_iDtMs;
        return l_oC.m_iVolleyMs <= 0 ? FoeStep::VolleyHit : FoeStep::VolleyWait;
    }
    if (m_oRules.m_bComboHoldsMonsters && l_oCtx.m_bComboRunning && !l_oCtx.m_bMoveIsJabs) return FoeStep::Waiting;
    if (l_oC.m_iPowerMs > 0) {   // its power-up: the clock waits
        l_oC.m_iPowerMs = std::max(0, l_oC.m_iPowerMs - l_iDtMs);
        return FoeStep::PoweringUp;
    }
    l_oC.m_iClockMs += l_iDtMs;
    return FoeStep::Ticked;
}

FoeFire CombatSystem::f_FoeFire(FoeClock& l_oC, const FoeContext& l_oCtx) const {
    if (l_oC.m_iClockMs < l_oC.m_iMoveMs) return FoeFire::NotYet;
    // the hero's attack is never cut off (the owner, 2026-12-03): its clock stays full and it strikes once the attack is
    // over; one monster's attack at a time: while another's beat or introduction is on, this one waits for its own
    if ((m_oRules.m_bAttackHoldsFoeFire && l_oCtx.m_bHeroBusy) || l_oCtx.m_bOtherAttackOn) {
        l_oC.m_iClockMs = l_oC.m_iMoveMs;
        return FoeFire::Held;
    }
    l_oC.m_iClockMs = 0;
    return FoeFire::Fire;
}

}  // namespace toms
