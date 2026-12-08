// combat_system_test.cpp -- combat_system.h: a fight's timing rules (when a monster's attack comes round, when it waits,
// the pauses). Plain numbers, no game. Exits 0 on success.
#include "combat_system.h"

#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

using toms::cCombatSystem; using toms::sFoeClock; using toms::sFoeContext; using toms::eFoeStep; using toms::eFoeFire; using toms::sCombatTiming;

int main() {
    // ---- the rules from battle.json ----
    {
        const toms::sCombatRules l_oR = toms::f_CombatRulesFromJson(nlohmann::json::parse(R"({"attack_pause_ms": 300, "attack_holds_foe_fire": false})"));
        CHECK(l_oR.m_iAttackPauseMs == 300 && !l_oR.m_bAttackHoldsFoeFire && !l_oR.m_bComboHoldsMonsters, "rules read, missing ones default");
        CHECK(toms::f_CombatRulesFromJson(nlohmann::json::parse(R"({"attack_pause_ms": -5})")).m_iAttackPauseMs == 0, "a negative pause is 0");
        toms::sCombatRules l_oD; l_oD.m_iAttackPauseMs = 999;
        CHECK(toms::f_CombatRulesFromJson(nlohmann::json::object(), l_oD).m_iAttackPauseMs == 999, "a missing field keeps the defaults given");
    }
    // ---- a move's time ----
    CHECK(cCombatSystem::f_MoveMs(0, 1000, 1.0f, 1.0f, false, 2.0f) == 2000, "interval x time x attackGapScale");
    CHECK(cCombatSystem::f_MoveMs(0, 1000, 0.8f, 1.0f, false, 1.0f) == 800, "a quicker move");
    CHECK(cCombatSystem::f_MoveMs(1600, 1000, 1.0f, 1.0f, true, 2.0f) == 1600, "chargeMs, a danger shape: no gap scale");
    CHECK(cCombatSystem::f_MoveMs(1600, 1000, 1.0f, 1.0f, false, 2.0f) == 3200, "chargeMs without a shape: gap scale");
    CHECK(cCombatSystem::f_MoveMs(0, 100, 1.0f, 1.0f, true, 1.0f) == 500, "the interval is at least 500");
    CHECK(cCombatSystem::f_MoveMs(100, 0, 1.0f, 1.0f, true, 1.0f) == 300, "a move takes at least 300");

    cCombatSystem l_oSys;
    // ---- the clock fills, and it strikes when full ----
    {
        sFoeClock l_oC; l_oC.m_iMoveMs = 100;
        sFoeContext l_oCtx;
        CHECK(l_oSys.f_StepFoe(l_oC, 60, l_oCtx) == eFoeStep::Ticked && l_oC.m_iClockMs == 60, "the clock fills");
        CHECK(l_oSys.f_FoeFire(l_oC, l_oCtx) == eFoeFire::NotYet, "not full: not yet");
        l_oSys.f_StepFoe(l_oC, 60, l_oCtx);
        CHECK(l_oSys.f_FoeReady(l_oC), "full: ready");
        CHECK(l_oSys.f_FoeFire(l_oC, l_oCtx) == eFoeFire::Fire && l_oC.m_iClockMs == 0, "full: it strikes, the clock starts again");
    }
    // ---- the hero's attack is never cut off; the clock still fills ----
    {
        sFoeClock l_oC; l_oC.m_iMoveMs = 100;
        sFoeContext l_oCtx; l_oCtx.m_bHeroBusy = true;
        for (int l_iK = 0; l_iK < 5; l_iK++) { l_oSys.f_StepFoe(l_oC, 50, l_oCtx); l_oSys.f_FoeFire(l_oC, l_oCtx); }
        CHECK(l_oC.m_iClockMs == 100, "it filled during the attack and holds full");
        CHECK(l_oSys.f_FoeFire(l_oC, l_oCtx) == eFoeFire::Held, "the hero busy: held");
        CHECK(l_oSys.f_FoeReady(l_oC), "held: ready (the next attack waits for it)");
        l_oCtx.m_bHeroBusy = false;
        CHECK(l_oSys.f_FoeFire(l_oC, l_oCtx) == eFoeFire::Fire, "the attack over: it strikes");
        cCombatSystem l_oOld; l_oOld.m_oRules.m_bAttackHoldsFoeFire = false;
        sFoeClock l_oC2; l_oC2.m_iMoveMs = 100; l_oC2.m_iClockMs = 100;
        sFoeContext l_oBusy; l_oBusy.m_bHeroBusy = true;
        CHECK(l_oOld.f_FoeFire(l_oC2, l_oBusy) == eFoeFire::Fire, "attack_holds_foe_fire false: it strikes mid-attack");
        CHECK(!l_oOld.f_FoeReady(l_oC2), "attack_holds_foe_fire false: never holds the next attack");
    }
    // ---- one monster's attack at a time ----
    {
        sFoeClock l_oC; l_oC.m_iMoveMs = 100; l_oC.m_iClockMs = 100;
        sFoeContext l_oCtx; l_oCtx.m_bOtherAttackOn = true;
        CHECK(l_oSys.f_FoeFire(l_oC, l_oCtx) == eFoeFire::Held, "another's beat on: held");
        cCombatSystem l_oOld; l_oOld.m_oRules.m_bAttackHoldsFoeFire = false;
        CHECK(l_oOld.f_FoeFire(l_oC, l_oCtx) == eFoeFire::Held, "...whatever attack_holds_foe_fire says");
    }
    // ---- stunned, a run of hits, a power-up ----
    {
        sFoeClock l_oC; l_oC.m_iMoveMs = 100; l_oC.m_iStaggerMs = 50;
        sFoeContext l_oCtx;
        CHECK(l_oSys.f_StepFoe(l_oC, 30, l_oCtx) == eFoeStep::Stunned && l_oC.m_iClockMs == 0, "stunned: the clock stops");
        CHECK(l_oSys.f_StepFoe(l_oC, 30, l_oCtx) == eFoeStep::StunOver && l_oC.m_iStaggerMs == 0, "the stun ends");
        l_oC.m_iClockMs = 100; l_oC.m_iStaggerMs = 10;
        CHECK(!l_oSys.f_FoeReady(l_oC), "stunned: not ready");
        l_oC.m_iStaggerMs = 0; l_oC.m_iClockMs = 0;
        l_oC.m_iVolleyHit = 1; l_oC.m_iVolleyMs = 40;
        CHECK(l_oSys.f_FoeReady(l_oC), "a run of hits: ready");
        CHECK(l_oSys.f_StepFoe(l_oC, 30, l_oCtx) == eFoeStep::VolleyWait, "a run's gap");
        CHECK(l_oSys.f_StepFoe(l_oC, 30, l_oCtx) == eFoeStep::VolleyHit && l_oC.m_iClockMs == 0, "the run's next hit; the clock waited");
        l_oC.m_iVolleyHit = 0; l_oC.m_iPowerMs = 50;
        CHECK(l_oSys.f_StepFoe(l_oC, 30, l_oCtx) == eFoeStep::PoweringUp && l_oC.m_iPowerMs == 20 && l_oC.m_iClockMs == 0, "a power-up: the clock waits");
        l_oSys.f_StepFoe(l_oC, 30, l_oCtx);
        CHECK(l_oC.m_iPowerMs == 0 && l_oSys.f_StepFoe(l_oC, 30, l_oCtx) == eFoeStep::Ticked, "after the power-up the clock goes on");
    }
    // ---- combo_holds_monsters: they wait for a running combo, quick jabs never ----
    {
        cCombatSystem l_oHold; l_oHold.m_oRules.m_bComboHoldsMonsters = true;
        sFoeClock l_oC;
        sFoeContext l_oCtx; l_oCtx.m_bComboRunning = true;
        CHECK(l_oHold.f_StepFoe(l_oC, 30, l_oCtx) == eFoeStep::Waiting && l_oC.m_iClockMs == 0, "a combo running: waits");
        l_oCtx.m_bMoveIsJabs = true;
        CHECK(l_oHold.f_StepFoe(l_oC, 30, l_oCtx) == eFoeStep::Ticked, "jabs never wait");
        CHECK(l_oSys.f_StepFoe(l_oC, 30, sFoeContext{true, false, false, false}) == eFoeStep::Ticked, "off (the default): it fills");
    }
    // ---- the pause after an attack ----
    {
        sCombatTiming l_oT;
        l_oSys.f_StartPause(l_oT, true);
        CHECK(l_oT.m_iAttackPauseMs == 450 && l_oT.m_bHeroPause, "the hero's hit: a pause of his");
        CHECK(l_oSys.f_FoesFillInPause(l_oT) && l_oSys.f_HeroBusy(l_oT, false), "the monsters fill on; the hero still busy");
        CHECK(l_oSys.f_StepPause(l_oT, 400) && l_oT.m_iAttackPauseMs == 50, "a frame of it");
        CHECK(l_oSys.f_StepPause(l_oT, 400) && l_oT.m_iAttackPauseMs == 0 && !l_oT.m_bHeroPause, "its last frame: over, not the hero's any more");
        CHECK(!l_oSys.f_StepPause(l_oT, 16) && !l_oSys.f_HeroBusy(l_oT, false), "no pause: nothing waits");
        CHECK(l_oSys.f_HeroBusy(l_oT, true), "an attack running: busy");
        l_oSys.f_StartPause(l_oT, true);
        l_oSys.f_StartPause(l_oT, false);
        CHECK(!l_oT.m_bHeroPause && !l_oSys.f_FoesFillInPause(l_oT), "a monster's hit: the monsters wait");
        CHECK(l_oT.m_bFoePause && l_oSys.f_HeroFillsInPause(l_oT) && !l_oSys.f_HeroBusy(l_oT, false), "a monster's hit: the hero's bar fills on");
        l_oT.m_iAttackPauseMs = 1200;
        l_oSys.f_StartPause(l_oT, false);
        CHECK(l_oT.m_iAttackPauseMs == 1200, "a longer pause running is kept");
        CHECK(l_oSys.f_StepPause(l_oT, 1200) && !l_oT.m_bFoePause && !l_oSys.f_HeroFillsInPause(l_oT), "over: not the monster's any more");
        toms::cCombatSystem l_oOld; l_oOld.m_oRules.m_bAttackHoldsFoeFire = false;
        l_oOld.f_StartPause(l_oT, false);
        CHECK(!l_oOld.f_HeroFillsInPause(l_oT), "attack_holds_foe_fire off: a monster's hit stops both sides, as before");
    }

    if (g_iFail == 0) std::printf("combat_system_test: all passed\n");
    return g_iFail == 0 ? 0 : 1;
}
