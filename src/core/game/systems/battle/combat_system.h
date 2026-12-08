// combat_system.h -- a fight's timing rules, as pure logic (no Game, no screen, no sound): when each monster's attack
// comes round, when it must wait, when it may strike, and the pauses an attack makes. The game (game_combat*.cpp)
// asks it each frame and does what it answers: the effects, the sounds, the beats and the damage stay the game's.
//
// The rules (the owner):
//   - a monster's clock fills towards its move's time (enemies.json atk_interval_ms x moves.json "time" x battle.json
//     attackGapScale; a move with "chargeMs" takes that);
//   - while stunned its clock stops; while it powers up for a special, its clock waits; a run of hits goes on at its gaps;
//   - 2026-12-03: "when player is start to attack, monster can't interrupt the attack process, but monsters can still
//     update to fill next time to attack": a full clock waits for the hero's attack (and his own hits' pauses) to end;
//   - one monster's attack at a time: a full clock also waits while another's beat or introduction is on;
//   - an attack makes a pause (battle.json attack_pause_ms); the hero's own hit's pause is part of his attack, so the
//     monsters' clocks fill on through it;
//   - 2026-12-08, the other way round: "while monster is attacking player still charge its power bar to reduce wait
//     time": a monster's attack (its hit's pause, its beat) cannot be cut into, but the hero's attack bar cools down
//     and charges on through it (f_HeroFillsInPause); he starts no attack until it is over.
//   - 2026-12-08: a monster's special warning (its danger cells, the fight's first one's moment, its power-up) does not
//     start in the hero's attack either: its clock counts on to full and waits for the attack to end; then the warning
//     shows and it strikes as soon as its power-up is over (cBattleSystem::f_StepFoes).
#pragma once

#include <json.hpp>

namespace toms {

// A monster's attack clock. (CombatState::Foe is one: these are its fields.)
struct sFoeClock {
    int m_iClockMs = 0;       // counts up to moveMs, then it does its move and starts again
    int m_iMoveMs = 4000;     // its next move's time (f_MoveMs)
    int m_iPowerMs = 0;       // a special's power-up: its time left (the clock waits)
    int m_iStaggerMs = 0;     // stunned (a parry, a break, a result's stun): its clock stops
    // its move's rhythm (docs/gameplay/16 §4.1): the hit of a run of hits (0: none running) and the time to it
    int m_iVolleyHit = 0, m_iVolleyMs = 0;
};

// The fight's pause after an attack. (CombatState is one.)
struct sCombatTiming {
    // Phase 0 (docs/gameplay/07_GAMEPLAY_PLAN.md §4, the owner's rule 2026-10-20): while the player or the enemy is attacking,
    // BOTH attack clocks pause -- the bars do not move or cool down and the enemy's clock does not run -- until the
    // attack is over. Set by an attack (data/battle.json "attack_pause_ms"), counted down each frame.
    int m_iAttackPauseMs = 0;
    // ...a pause from the hero's own hit (attack_holds_foe_fire): part of his attack, the monsters' clocks run on through it
    bool m_bHeroPause = false;
    // ...a pause from a monster's hit: part of its attack, the hero's attack bar cools down and charges on through it
    bool m_bFoePause = false;
};

// battle.json's timing rules.
struct sCombatRules {
    int m_iAttackPauseMs = 450;          // "attack_pause_ms": each attack's pause (0: off)
    bool m_bAttackHoldsFoeFire = true;   // "attack_holds_foe_fire": attacks take turns, the other side's bar fills on:
                                         // a full monster waits for the hero's attack to end, and the hero's bar cools down
                                         // through a monster's attack (false: every attack stops both sides, as before)
    bool m_bComboHoldsMonsters = false;  // "combo_holds_monsters": the clocks wait for a running combo (quick jabs never)
};
// Reads them from battle.json (or a scenario's "rules"); a field missing keeps l_oDefaults'.
sCombatRules f_CombatRulesFromJson(const nlohmann::json& l_j, const sCombatRules& l_oDefaults = sCombatRules{});

// What a monster's clock did this frame (CombatSystem::f_StepFoe).
enum class eFoeStep {
    Stunned,      // its stun goes on (its clock stopped)
    StunOver,     // its stun ended this frame
    VolleyWait,   // a run of hits: waiting for the next
    VolleyHit,    // a run of hits: the next one lands now
    Waiting,      // its clock waits for a running combo (combo_holds_monsters)
    PoweringUp,   // its special's power-up: its clock waits
    Ticked,       // its clock moved on: next, the game's per-tick work, then f_FoeFire
};

// What a monster with a full clock does (CombatSystem::f_FoeFire).
enum class eFoeFire {
    NotYet,   // its clock is not full
    Held,     // full, and it waits (the hero's attack, or another monster's beat); its clock stays full
    Fire,     // it strikes now; its clock starts again
};

// What the world is like for one monster this frame (the game fills it).
struct sFoeContext {
    bool m_bComboRunning = false;   // the hero's attack is running (Game::f_AttackRunning)
    bool m_bMoveIsJabs = false;     // its move is quick jabs (they never wait for a combo)
    bool m_bHeroBusy = false;       // the hero's attack, its hit's pause included (CombatSystem::f_HeroBusy)
    bool m_bOtherAttackOn = false;  // another monster's beat or introduction is on
};

class cCombatSystem {
public:
    sCombatRules m_oRules;

    // A move's time to come round, in ms: its "chargeMs" if it has one, else the monster's interval x the move's "time";
    // both x its events' interval change; a move without a danger shape also x attackGapScale (Q127). At least 300.
    static int f_MoveMs(int l_iChargeMs, int l_iAtkIntervalMs, float l_fMoveTime, float l_fIntervalMul, bool l_bHasShape, float l_fGapScale);

    // An attack's pause: as long as the rules say (a longer one running is kept). l_bHero: the hero's own hit (the
    // monsters fill on through it); else a monster's hit (the hero's attack bar fills on through it).
    void f_StartPause(sCombatTiming& l_oT, bool l_bHero) const;
    // One frame of it: true when a pause was running at its start (both sides' bars wait this frame).
    bool f_StepPause(sCombatTiming& l_oT, int l_iDtMs) const;
    // The monsters' clocks fill on in this pause (the hero's own hit's, with attack_holds_foe_fire).
    bool f_FoesFillInPause(const sCombatTiming& l_oT) const { return l_oT.m_bHeroPause && m_oRules.m_bAttackHoldsFoeFire; }
    // The hero's attack bar cools down and charges on in this pause (a monster's hit's, with attack_holds_foe_fire).
    bool f_HeroFillsInPause(const sCombatTiming& l_oT) const { return l_oT.m_bFoePause && m_oRules.m_bAttackHoldsFoeFire; }
    // The hero's attack, its hit's pause included: no monster strikes in it.
    bool f_HeroBusy(const sCombatTiming& l_oT, bool l_bAttackRunning) const { return l_bAttackRunning || (l_oT.m_bHeroPause && l_oT.m_iAttackPauseMs > 0); }

    // One frame of a standing monster's clock (the game skips the fallen and the tutorial's held ones).
    eFoeStep f_StepFoe(sFoeClock& l_oC, int l_iDtMs, const sFoeContext& l_oCtx) const;
    // After a Ticked step: does it strike now, wait full, or not yet?
    eFoeFire f_FoeFire(sFoeClock& l_oC, const sFoeContext& l_oCtx) const;
    // It is ready to strike (full and held, or in a run of hits): the hero's next attack waits for it.
    bool f_FoeReady(const sFoeClock& l_oC) const {
        return m_oRules.m_bAttackHoldsFoeFire && l_oC.m_iStaggerMs <= 0 && (l_oC.m_iVolleyHit > 0 || (l_oC.m_iMoveMs > 0 && l_oC.m_iClockMs >= l_oC.m_iMoveMs));
    }
};

}  // namespace toms
