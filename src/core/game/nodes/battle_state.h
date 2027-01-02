// battle_state.h -- a fight's state: its monsters and everything that runs while it lasts. Owned by the battle node
// (toms::cBattleNode, battle_node.h; docs/project/14_GAME_NODES.md), moved out of game.h on 2026-12-07 as it was.
#pragma once

#include "foe_traits.h"
#include "object.h"          // cTrackable, TOMS_OBJECT
#include "game_names.h"      // toms::move_kind, toms::pop_style
#include "combat_system.h"   // toms::sCombatTiming, sFoeClock
#include "battle_rules.h"    // toms::sMoveChoice, sMonsterEvent, sMonsterMpRules, ePace
#include "battle_party.h"    // toms::sBattleEvent
#include "combo_play.h"      // toms::cComboPlay
#include "touch_play.h"      // toms::cTouchPlay
#include "equipment_actives.h"   // toms::sActiveRuntime, sActiveStatusEffects
#include "special_moves.h"   // toms::sSpecialMove, sShowBeat
#include "magic_book.h"      // toms::sSpellDef, sMagicResist (docs/gameplay/33)
#include "particle_fx.h"     // toms::fx::cEffectInstance
#include "fx_place.h"        // toms::sFxPlace: an effect of a 3D fighter
#include "tween.h"           // toms::cTween

#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include <json.hpp>

struct sEnemyInst : public cTrackable {
    std::string m_strId; std::string m_strName; int m_iHp, m_iAtk, m_iDef, m_iExp, m_iGold; int m_iX, m_iY; bool m_bBoss=false;
    int m_iWeaponExp = 1;   // what beating it gives the weapon used (enemies.json "weaponExp")
    // the damage pipeline (systems/battle/damage_formula.h; docs/gameplay/32 §9.4), enemies.json:
    float m_fEva = 0.0f;    // "eva": its chance (0-1) to dodge the hero's attack
    int m_iDex = 0;         // "dex": raises its crit chance
    bool m_bMetal = false;  // "metal": a hit that is not critical does 0 or 1
    toms::sMagicResist m_oMagic;   // "magic": its resistance to each element, its INT (magic_book.h; docs/gameplay/33)
    std::vector<std::string> m_vStageParty;   // the stage's own company for it (objects."x,y".party); empty: enemies.json "party"
    // Battle System v2 (docs/design/BATTLE_SYSTEM_V2_PROPOSALS.md): how often, in ms, this enemy attacks
    // on its own real-time clock -- independent of anything the player does. Read from
    // data/enemies.json's "atk_interval_ms" (engageMonster()); defaults to 4000 when absent.
    int m_iAtkIntervalMs = 4000;
    // The battle's rules for it (docs/gameplay/13; enemies.json, a scenario's "battle" can override each):
    std::string m_strMapId;                       // the map monster's id (a transformed monster keeps it: its tile is cleared)
    int m_iCellCols = 0, m_iCellRows = 0;         // "cellGrid": [cols, rows], its own grid (0: battle.json's)
    std::string m_strLook = "monster";            // "look": its status map in data/looks.json
    std::vector<toms::sMoveChoice> m_vMoves;     // "moves": what it may do next (data/moves.json); none: a plain strike
    int m_iBreakPoints = 0;                     // "break": matched points that break it (0: data/battle.json's)
    nlohmann::json m_jMp;                       // "mp": its MP (a number: max, or {max, start, regen}); null: battle.json monsterMp
    nlohmann::json m_jEvents = nlohmann::json::array();   // "events": its monster events (13 §4.4)
    uint32_t m_uTraits = 0u;                    // "traits": its specials, bits (foe_traits.h; docs/gameplay/34 §2.5)
    toms::sWeaponResist m_oWeaponResist;        // "weaponResist": what each kind of weapon does to it (foe_traits.h; 17 §10)
    std::string m_strSureDrop;                  // an item it always drops (a maze's elite, docs/gameplay/38 §4)
    bool m_bEcho = false;                       // a remembered monster: it sees through a move done again and again (memory_echo.h)
    TOMS_OBJECT(EnemyInst)
};

// The battle's monsters (docs/gameplay/13 §4.6; the owner 2026-10-25: one to three): [0] the lead (the map's
// monster, whose tile a win clears), then its party. Each has its own HP and its own attack clock.
// Its attack clock (m_iClockMs, m_iMoveMs, m_iPowerMs, m_iStaggerMs, m_iVolleyHit / m_iVolleyMs) is a toms::FoeClock:
// toms::CombatSystem steps it (combat_system.h).
struct sBattleFoe : public toms::sFoeClock {
    sEnemyInst m_oEnemy;
    int m_iHp = 0;
    // Its next move (docs/gameplay/13 §6.1): shown over it with the time left (its intent).
    std::string m_strMove = toms::move_kind::g_pszStrike;
    uint32_t m_uDanger = 0u;         // the cells its coming hit covers, lit (battle_cells.h); 0: not yet
    // A special attack's wind-up (battle.json feelFx "specialAttack", when its danger cells light): first its power-up
    // (the "power" clip, the camera on it; its clock waits powerMs), then it charges (the "charge" clip, energy drawn
    // in) until the hit, which goes off with a burst and its shout (f_UnleashFoePower).
    // What it started is bound to it (CLAUDE.md "Battle effects belong to their monster"): its particle emitters
    // (f_PlayBattleFx with it: its power-up, charge and release, its cast, its look's) and its sounds (f_PlayFoeSound).
    // When it falls each is checked (f_FoeEffectsOnDeath, battle.json "onFoeDeath"): stopped at once, faded, or kept
    // playing to its end. (Its animation is its rig's: it plays "die".)
    struct sOwnedFx { std::string m_strName; toms::fx::cEffectInstance m_oFx; toms::sFxPlace m_oPlace; };
    struct sOwnedSound { uint32_t m_uId = 0; std::string m_strKey; };
    std::vector<sOwnedFx> m_vFx;
    std::vector<sOwnedSound> m_vSounds;
    bool m_bPowered = false;         // powering up or charging: its next hit is the special one
    int m_iChargeFxMs = 0;           // the next charge particles
    float m_fStaggerDamage = 1.0f;   // while stunned (FoeClock::m_iStaggerMs), hits on it do this much more
    bool m_bBroken = false;          // the stun came from its break gauge (the intent shows "Broken!")
    float m_fBreakGauge = 0.0f;      // matched points so far (13 §6.4)
    toms::sMonsterMpRules m_oMp;      // its MP's rules (battle.json monsterMp, its own "mp" over them)
    float m_fMp = 0.0f;              // its MP now: a move costing more is left out of its roll (f_ChooseFoeMove)
    float m_fAtkMul = 1.0f, m_fDefMul = 1.0f, m_fIntervalMul = 1.0f;   // monster events' stat changes
    int m_iAttacks = 0;              // its attacks so far (the "attacks" event)
    bool m_bStruck = false;          // it has attacked since the hero's last command: it waits for his next (docs/gameplay/41)
    bool m_bOpener = false;          // a boss's opening special: it comes before the hero's first command
    bool m_bUltimateLow = false;     // it did its ultimate because it was badly hurt (once a fight; docs/gameplay/56)
    bool m_bShellCracked = false, m_bRaging = false;   // its specials (foe_traits.h): the shell is broken, the rage is on
    bool m_bFled = false;            // left the battle (no reward for it)
    std::vector<toms::sMonsterEvent> m_vEvents;
    float m_fDodgeShare = -1.0f;     // the damage an ultimate's dodge game left (0 dodged .. 1; -1: none played): docs/gameplay/57
    float m_fGuardShare = -1.0f;     // a special guard play's result for the hit waiting on it (-1: none played)
    // Poisoned by the hero's spell (docs/gameplay/33 §5): a tick every magic.json poison.tickMs, so many left
    const toms::sSpellDef* m_pPoison = nullptr;
    int m_iPoisonTicks = 0, m_iPoisonMs = 0;
    bool f_Down() const { return m_iHp <= 0; }
};

// Battle System v2 (docs/design/BATTLE_SYSTEM_V2_PROPOSALS.md): replaces the old strictly-alternating
// "Attack Bar then Defense Bar, press-and-hold-to-charge" round with three real-time clocks
// running simultaneously and independently for the whole fight:
//  - The Attack and Defense bars each move on their own, continuously, forever -- there is no
//    "your turn"; tapping either one (battleTapAttack/battleTapDefense) freezes its marker where
//    it is, resolves that action immediately from the current position, then that bar cools down
//    for kBarCooldownMs before resuming. Both are always available and independent of each other
//    (genuinely concurrent -- a two-finger tap on both at once, on touch, resolves both).
//  - A Defense tap doesn't need an incoming hit to exist yet: it immediately banks whatever power
//    it lands on as a "shield" (shieldBanked/shieldPower). The enemy's clock spends and clears it
//    whenever it next fires; a second tap before that just overwrites the banked value.
//  - The enemy fires on its own fixed timer (enemy.atkIntervalMs), ticked by enemyClockMs,
//    completely independent of either bar's state -- see Game::update()/resolveEnemyClockFire().
struct sCombatState : public cTrackable, public toms::sCombatTiming {   // (its attack pause: combat_system.h)
    // One auto-moving bar's live state. Reuses the exact same cubic ease-in speed curve and zone
    // geometry (toms::PowerBarParams) that today's Power Bar formulas already use -- only how the
    // marker is driven changes (auto-bounce + tap-to-freeze instead of hold-to-charge).
    struct sAutoBar {
        float m_fPos = 0.0f;     // marker position, in the bar's own [0, 2*redOuter] units
        int m_iDir = 1;          // +1 or -1
        float m_fLegMs = 0.0f;   // ms since the marker's current leg (one edge-to-edge sweep) began
        bool m_bCooling = false; // true while frozen after a tap, waiting to resume auto-moving
        int m_iCooldownMs = 0;   // ms remaining in that cooldown
    };
    static constexpr int m_iBarCooldownMs = 1500;   // default for data/battle.json "bar_cooldown_ms"

    using sFoe = sBattleFoe;   // a monster of the battle (above)
    std::vector<sFoe> m_vFoes;
    int m_iTarget = 0;            // the foe the player's attacks go to (tap a monster, or Left / Right)
    int m_iPlayerHP = 0;
    // The magic (docs/gameplay/33): the hero poisoned by a monster's spell (as a monster's m_pPoison)
    const toms::sSpellDef* m_pHeroPoison = nullptr;
    int m_iHeroPoisonTicks = 0, m_iHeroPoisonMs = 0, m_iHeroPoisonFrom = -1;   // ...from: the monster that cast it
    sFoe& f_Lead() { return m_vFoes.front(); }
    const sFoe& f_Lead() const { return m_vFoes.front(); }
    std::vector<int> f_FoeHp() const { std::vector<int> l_vV; for (const sFoe& l_oF : m_vFoes) l_vV.push_back(l_oF.m_iHp); return l_vV; }
    // What happened, in order (battle_party.h): the battle editor's log, and what monster events will listen to.
    std::vector<toms::sBattleEvent> m_vEvents;
    int m_iClockMs = 0;           // battle time (while it is active)
    // The pace (docs/gameplay/13 §6.3): cooldowns after a tap (as before), or stamina that both actions spend.
    toms::ePace m_ePace = toms::ePace::Cooldown;
    float m_fStamina = 0.0f;
    bool m_bActive = false;
    std::string m_strLog;          // last exchange text
    bool m_bWon = false;

    sAutoBar m_oAtkBar, m_oDefBar;
    // Battle v3 (docs/gameplay/07 phase 1): the attack is the point play. While the attack waits (not cooling, no combo), charge
    // builds up (chargeMs); the first tap starts the combo with it.
    toms::cComboPlay m_oCombo;
    // each weapon's own play (touch_play.h; weapon_play.json "play"): armed over the target when the attack is ready,
    // started by its first touch, which takes the charge so far (touchCharge) and the stamina (touchPaid)
    toms::cTouchPlay m_oTouch;
    float m_fTouchCharge = 0.0f;
    bool m_bTouchPaid = false;
    int m_iChargeMs = 0;
    bool m_bShieldBanked = false;
    float m_fShieldPower = 0.0f;

    // Super-Attack Gauge: +1 per successful Attack tap, unlocks a guaranteed strong hit
    // (battleTapSuper()) at RunStoryState::superMax() (M8: per-run, halved by rebirth() -- no
    // longer a compile-time constant here), then resets.
    int m_iSuperCharge = 0;

    // Equipment actives (2026-09-17: rewired onto the richer equipment_actives.h pure-logic
    // layer -- real per-active uses-per-battle + cooldown + st_echo/st_silence status hooks,
    // reconciled from a parallel branch's implementation of the same S7 slice this session's own
    // active_system.h had stubbed more simply). activeRuntime is reset fresh every battle by
    // toms::makeBattleRuntime(activeDefs_); activeStatus is reset too since nothing anywhere sets
    // st_echo/st_silence yet (a real, still-open gap, not this rewire's job to close).
    std::map<std::string, toms::sActiveRuntime> m_mapActiveRuntime;
    toms::sActiveStatusEffects m_oActiveStatus;
    // "Armed" state for the two effect kinds this project's actives use -- guaranteedCrit arms the
    // NEXT attack (consumed by resolveAttackTap()), surviveLethal arms against the NEXT lethal hit
    // (consumed by resolveEnemyClockFire()). Both come from toms::ActiveEffect, not stored there
    // directly, since CombatState -- not equipment_actives.h -- owns how/when an effect actually
    // applies to this game's specific attack/defense-tap combat model.
    bool m_bNextAttackGuaranteedCrit = false;
    float m_fNextAttackCritDamageMult = 1.0f;
    bool m_bSurvivalArmed = false;

    // resultPauseMs: only needed for a LOSE (finishCombatLose() sets active=false immediately,
    // but the "you fell" message should stay on screen briefly rather than vanish the same
    // frame) -- a WIN uses `won` to stay open until dismissed instead. See draw()'s showBattle.
    int m_iResultPauseMs = 0;
    // (the pause after an attack, m_iAttackPauseMs / m_bHeroPause: its toms::CombatTiming, combat_system.h)
    // Damage numbers rising over a fighter: added when the hit lands (a safe timer after the attack starts).
    // A damage number or a word rising over a fighter. who: -1 the player, 0.. a foe. style: battle.rcss's .popup.<style>
    // (hit, great, perfect, miss, guard; the words parry, block, early, chain, move-<tier>); lift: words sit higher.
    struct sPopup { std::string m_strText; int m_iWho = 0; std::string m_strStyle = toms::pop_style::g_pszHit; int m_iLift = 0; int m_iAgeMs = 0; toms::cTween m_oRise; };
    std::vector<sPopup> m_vPopups;
    // ---- the revamp (docs/gameplay/15_BATTLE_REVAMP.md) ----
    int m_iFrameDt = 0;               // the battle's time this frame: 0 in a hit stop, slower in the last hit's slow motion
    int m_iFoeAttackDt = 0;           // the time of a monster's attack beat this frame (the fight waits, the hero's attack bar fills on)
    int m_iHitStopMs = 0;             // both sides freeze (15 §3.8)
    int m_iCellIntroMs = 0;           // the first danger's moment: time left; everything waits, only the monster moves
    // A special attack's introduction (the owner, 2026-11-20: every special attack, the hero's or a monster's, has the same
    // rundown: its play, then this, then the attack; docs/gameplay/22 §4.2): the boss banner, the label and the attack's
    // name typed in, the camera on whoever makes it. A move's "intro" beat, or a monster's special attack (f_StartFoeIntro).
    int m_iHeroIntroMs = 0, m_iHeroIntroMsMax = 0;   // time left / in all
    int m_iIntroOwner = -1;                          // -1 the hero (his colours, from the right); 0.. that monster (a boss's look, from the left)
    std::string m_strHeroIntroLabel, m_strIntroName; // the label's text key; the attack's name (already in the player's language)
    int m_iIntroFoeFire = -1;                        // a monster's special attack waits for its introduction, then lands (f_StartFoeIntro)
    // A monster attack's beat (the owner, 2026-11-28; docs/gameplay/27 §2): the camera in on it, its pose and the player's
    // answer (guard, dodge, tap, taps, shape, move), then the result; everything else waits. battle.json "attackMoment",
    // enemies.json "attacks". f_StartAttackMoment / f_StepAttackMoment (game_moment.cpp).
    // (a monster attack's beat: cGame::m_oAttackMoment, toms::cAttackMoment)
    int m_iMomentOutcome = -1;                       // f_ResolveEnemyClockFire: the beat's answer (as Moment::m_iOutcome)
    float m_fMomentDamage = 1.0f;                    // ...and its share of the damage (move: the waves not dodged)
    std::string m_strMomentClip;                     // ...and its attack's own clip (enemies.json "attacks" "clip"; empty: "attack")
    int m_iRevealMs = 0, m_iRevealMsMax = 0, m_iRevealFoe = -1;   // a boss's arrival: dark, then its colours come, then its banner
    int m_iPhaseOwner = -1;           // a boss in the short scene of its new phase (everything waits; m_iHeroIntroMs is its time)
    int m_iTravelMs = 0, m_iTravelMsMax = 0;   // a boss sequence: the stage travelling to the next monster (everything waits)
    int m_iBossIntroMs = 0, m_iBossIntroMsMax = 0;   // a boss's introduction (f_StartBossIntro): time left; everything waits the same way
    // (it is armed first: it waits for the battle's first drawn frame, then startDelayMs, so loading never eats it)
    int m_iBossIntroFoe = -1, m_iBossIntroWaitMs = 0, m_iBossIntroFrames = 0;
    bool m_bCellIntroStarted = false, m_bCellsShown = false;   // (the cells stay hidden until it reveals them)
    int m_iCellsPopMs = 0;            // how long since they popped up
    int m_iCellsIdleMs = 1 << 20;     // how long no monster's danger has been lit (the cells hide: CellRules m_iHideAfterMs)
    bool m_bCellsOn = false;          // a monster here has moves with a danger shape: the hero moves between cells (docs/gameplay/19 §2.1)
    int m_iHeroCell = 4;
    int m_iCellCols = 3, m_iCellRows = 2;   // this fight's grid
    int m_iSlowMs = 0;                // the last hit in slow motion, then the win
    int m_iEndLeftMs = 0;             // the longest the end may still wait for its clips (battle.json feel.endMaxMs)
    bool m_bLosePending = false;      // m_bWinPending's end is a loss: the hero falls, then finishCombatLose
    bool m_bEndClipDone = false;      // the end clip played out (or there is none to play)
    float m_fSlowScale = 1.0f, m_fSlowCarry = 0.0f;
    bool m_bWinPending = false;       // won, the slow motion still running (finishCombatWin follows)
    float m_fShakePx = 0.0f;          // the screen shakes this far, fading over shakeMsMax
    int m_iShakeMs = 0, m_iShakeMsMax = 1;
    int m_iDimMs = 0;                 // a break dims the screen a moment
    std::string m_strBanner, m_strBannerKind;   // across the screen: "BREAK!" (break), a monster's line (line), the ultimate (ultimate)
    int m_iBannerMs = 0, m_iBannerMsMax = 1;
    int m_iComboCount = 0;   // hits in a row: which comboTiers row plays (docs/gameplay/17 §19)
    int m_iChain = 0, m_iBestChain = 0;  // perfects in a row (15 §3.4); a miss resets it
    int m_iPerfects = 0, m_iAttacksDone = 0, m_iDamageTaken = 0;   // for the grade
    // the attacks made in this fight, by kind (the auto-play records, docs/gameplay/34 §3.3): the hero's weapon attacks, ultimates, spells;
    // the monsters' moves: a plain hit, a special (powered up, or with a guard play), a spell
    int m_iHeroNormal = 0, m_iHeroSpecial = 0, m_iHeroMagic = 0, m_iFoeNormal = 0, m_iFoeSpecial = 0, m_iFoeMagic = 0;
    int m_iGuardAtMs = -1;            // the timed guard: when it was pressed (battle time), -1 none
    int m_iGuardCdMs = 0;
    int m_iGuardLockMs = 0;           // the "warn" guard pressed with no "!": locked a moment (docs/gameplay/16 §4.2)
    bool m_bUltimate = false;         // the running combo is the ultimate
    int m_iPlayDealt = 0;             // what the running play's answers dealt at once (its finish deals the rest; 16 §3)
    // A skill running (docs/gameplay/16 §6; special_moves.json): the player's move, or a monster's special guard play.
    struct sSkillRun {
        bool m_bOn = false;
        const toms::sSpecialMove* m_pDef = nullptr;   // in Game::specialMoves_
        int m_iOwner = -1;                        // -1: the player's move; 0..: the monster whose hit it answers
        enum class ePhase { Demo, Play, Finish } m_ePhase = ePhase::Demo;
        int m_iPhaseMs = 0;
        int m_iSteps = 0;                         // steps done in the play
        int m_iCut = 0;                           // a chained ultimate: only so many steps were charged (0: all the move's)
        int m_iPlayMs = 0;                        // the play's whole time (a cut chain has less)
        int f_Points() const { return m_iCut > 0 ? m_iCut : m_pDef ? m_pDef->m_oPlay.m_iPoints : 1; }
        float m_fShare = 0.0f;                    // steps / all, when the play ended
        int m_iHitsLeft = 0, m_iHitGapMs = 0, m_iHitMs = 0, m_iHitDmg = 0;   // the finish's hits
        std::string m_strHitClip, m_strHitFx;   // ...each hit's clip (from its start) and effect on the hero (a "hits" beat's clip, fx)
        float m_fHitClipSpeed = 1.0f;           // ...that clip this many times faster (its "speed")
        int m_iGuideMs = 0;                     // spin: since the last guide particles
        const toms::sShowBeat* m_pRain = nullptr;  // the "hits" beat whose projectiles fall (its projectile, impact, flight, extra)
        int m_iRainLeft = 0, m_iRainMs = 0;     // ...still to launch; until the next launch
        const toms::sSpellDef* m_pSpell = nullptr;   // the hero's spell (docs/gameplay/33): its damage is the magic's, not the weapon's
        int m_iSpellRaw = 0;                    // ...its power for this cast, times the share drawn, before each target's resistance
    } m_oSkill;
    // the battle camera's close-up (16 §6.1): zoom on a fighter, eased in and out
    float m_fCamZoom = 1.0f;
    int m_iCamMs = 0, m_iCamMsMax = 0, m_iCamOn = -1;
    // The hero knocked down by a monster's special attack (battle.json feelFx "specialAttack" "downMs"): his "hurt_big"
    // clip plays and no attack can start (the track, the weapon's play, the ultimate, the active) until this is 0.
    int m_iHeroDownMs = 0;
    std::string m_strCamMove;   // on a 3D stage: "" push in, "orbit" (special_moves.json camera "move")
    float m_fCamDeg = 30.0f;
    float m_fCamPan = 0.0f;     // in 2D: the close-up also moves its fighter this share of the way to the screen's middle (a camera beat's "value")
    // The result screen of a win (15 §3.6): filled by finishCombatWin.
    struct sResult {
        bool m_bValid = false;
        std::string m_strGrade;         // S / A / B / C
        int m_iScore = 0;
        float m_fSeconds = 0.0f;
        int m_iGold = 0, m_iExp = 0;
        std::string m_strCard;          // its line ("New card: Slime"), or ""
        std::string m_strWeapon;        // the weapon's key in weapon_play.json
        int m_iLvBefore = 1, m_iLvAfter = 1, m_iWeaponExp = 0, m_iWeaponExpGained = 0;
        bool m_bReady = false;          // the EXP just reached the next level: the smith raises it (docs/gameplay/30)
        std::vector<std::string> m_vDrops;   // the items the monsters dropped
    } m_oResult;
    TOMS_OBJECT(CombatState)
};
