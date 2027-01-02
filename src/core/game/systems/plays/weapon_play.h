// weapon_play.h -- each weapon's play settings, from data/weapon_play.json (docs/gameplay/07_GAMEPLAY_PLAN.md §5.6).
//
// The owner's rule (2026-10-20): a miss sends the combo back to an earlier step, and how far depends on the weapon and
// its level -- e.g. Lv 5 back to the start, Lv 10 back 5 points, Lv 15 back 4. Every weapon's values live in the file,
// so they change without code. The file also holds each weapon's other play settings (the wait after a miss ...);
// later phases add to it.
//
// Pure content + pure functions, no Game dependency (the same shape as skill_system.h / hub_system.h).
#pragma once
#include "hint_bar.h"
#include "json_fwd.h"
#include <map>
#include <string>
#include <vector>

namespace toms {

struct sMissBackRule {
    int m_iLv = 1;           // applies from this weapon level up (the highest lv at or below the level wins)
    int m_iBack = -1;        // points the combo goes back; -1: to the start
};

// One weapon level (docs/gameplay/07 phase 1, the owner 2026-10-22): how many points the combo track has, and the attribute
// bonuses the weapon gives at that level (data/stats.json ids: "str", "agi", ...).
struct sWeaponLevel {
    int m_iLv = 1;
    int m_iPoints = 3;                       // the prompts or circles of an attack, at least 1 (from the file, no upper limit)
    std::map<std::string, int> m_mapStats;
};

// The battle's particles for a weapon level and up (the owner 2026-10-24: a higher level attacks with bigger effects).
// Effect names in media/fx/battle.particle; "" = none at that moment.
struct sWeaponFx {
    int m_iLv = 1;
    std::string m_strRelease;   // at the player when the attack goes off
    std::string m_strHit;       // at the monster when the hit lands (with the damage number)
};

// What an attack does by how many points it matched (docs/gameplay/13 §4.2, the owner 2026-10-25): the highest row the
// result reaches applies. hits: the points matched (-1 = all of them).
struct sWeaponResult {
    int m_iHits = 0;
    std::string m_strName;            // "perfect", "great", ... (the log and the editor)
    float m_fDamage = 1.0f;         // times the hit's damage
    std::string m_strFx;              // replaces the level's hit effect ("" = the level's)
    std::string m_strAnim;            // the player's clip for it ("" = attack)
    std::string m_strSound;           // "" = the usual
    std::string m_strMove;            // its named move (a text.json key, docs/gameplay/07 §5.4, 15 §3.3): "Tiger Wind" ...
    int m_iStunMs = 0;              // the monster stops this long
    int m_iPushMs = 0;              // its attack clock goes back this much
    float m_fBreakAdd = 0.0f;       // more on its break gauge (13 §6.4)
};

// How the combo grows (docs/gameplay/17 §19): from this many hits in a row on, this clip, hit effect and feel.
struct sComboTier { int m_iFrom = 1; std::string m_strClip, m_strFx, m_strFeel; };

struct sWeaponPlay {
    std::string m_strId;                       // an items.json weapon id, "unarmed", or "default"
    float m_fAtkScale = 1.0f;                // "atkScale": times the hero's whole ATK while he holds it (0.7: 30 % less)
    std::vector<sMissBackRule> m_vMissBack;   // sorted by lv
    int m_iMissWaitMs = 0;                   // after a miss, the wait before the next tap counts (the sword's "put back")
    int m_iMissFail = 2;                     // this many misses in a row fail the attack
    std::string m_strSlash;                  // ...with this cut on it, turned another way each time ("": none)
    bool m_bTapHits = false;                 // the track: each point matched cuts the monster at once (qingxiao, docs/gameplay/47)
    // Battle v3's point play (docs/gameplay/07 §4, §5.1): the marker sweeps a track with the level's points.
    std::vector<sWeaponLevel> m_vLevels;      // sorted by lv; empty: Lv 1 with 3 points, no bonus
    int m_iLevelExpFirst = 5;                // weapon EXP from Lv 1 to 2 ("levelExp"; monsters give it: enemies.json "weaponExp")
    std::vector<int> m_vLevelExpMore;        // "more": the last levels' own needs, the last one of them for the top level
    float m_fLevelExpScale = 2.0f;           // each next level needs this many times the last; the level stops at levels.back()
    bool m_bTurnBack = true;                 // the marker turns back at the ends (a missed point can be saved); false: one sweep
    int m_iSweepMs = 1600;                   // one end-to-end sweep with no charge
    int m_iMaxSweeps = 3;                    // turning back: the combo ends after this many sweeps
    int m_iChargeMs = 2000;                  // waiting this long fills the charge
    float m_fChargeSpeedUp = 1.0f;           // a full charge makes the marker this much faster (1: twice as fast)
    float m_fChargeDamage = 1.0f;            // a full charge adds this much damage (1: twice the damage)
    float m_fHitWindow = 0.07f;              // how close (a fraction of the track) a tap must be to a point
    int m_iHitWindowMs = 140;                // ...but never shorter than this in time (the marker's speed; combo_play.h)
    int m_iLateMs = 80;                      // a tap this long after the marker passed a point still hits it
    std::vector<sWeaponFx> m_vFx;             // sorted by lv; empty: the "default" entry's
    std::vector<sWeaponResult> m_vResults;    // by points matched (13 §4.2); empty: the "default" entry's, else none
    std::string m_strPace;                     // "cooldown" / "stamina": this weapon's pace ("" = the battle's; 13 §6.3)
    std::string m_strPlay = "track";           // its attack: a play type's data name (play_type.h, docs/gameplay/17 §4.1)
    float m_fQuicken = 1.0f;                   // the track's gaps: each this many times the one before (combo_play.h)
    sHintBarSettings m_oHintBar;               // the hint bar's timing (play "hintBar", docs/gameplay/54)
    float m_fAnswerShare = 0.5f;               // a play whose answers hit at once: they deal this share of the attack, its end the rest
    float m_fComboDamage = 0.0f;               // each answer in a row is worth this much more than the first (0.5: 1, 1.5, 2 ...); their sum stays the same
    std::string m_strAround = "hero";          // where its play shows: "hero" (over his head), "between" (him and the monster), "monster" (round it), "center" (the screen's middle: the staff, 2026-11-27)
    std::string m_strKind = "melee";          // "kind": melee, ranged or magic: what a monster may resist (docs/gameplay/17 §10)
    std::string m_strApproach = "jump";        // how he attacks (docs/gameplay/41): "shoot" from his place, the camera behind him; "jump": close to it
    std::vector<sComboTier> m_vComboTiers;      // sorted by from; empty: the plain attack clip
    bool m_bComboKeep = false;                 // the count goes on from attack to attack until a miss (the bow: one arrow an attack)
    const sComboTier* f_ComboTierAt(int l_iCount) const;   // the highest reached; null: none
    std::string m_strUltimate;                 // its ultimate: a special_moves.json id (17 §16 Q49); "": the move naming this weapon, else a harder play
    // the swipe prompts by level (docs/gameplay/17 §4.2): from `lv` on, its last prompts ask for these gestures
    struct sSwipeCues { int m_iLv = 1; std::vector<std::string> m_vCues; };
    std::vector<sSwipeCues> m_vSwipeCues;     // sorted by lv
    std::vector<std::string> f_SwipeCuesAt(int l_iLv) const;
    // what each kind of command is worth when cut (the memory blade, the owner 2026-11-27: "harder object to draw get higher
    // damage"): "way", "circle", "square" ... times its share; unlisted: 1
    std::map<std::string, float> m_mapCueDamage;
    // its own chain is a memory play (the memory blade, the owner 2026-11-27: "after the first direction is drawn the hints
    // disappear"): all its commands show until the first is done, then the rest are drawn from memory
    bool m_bChainMemory = false;
    float f_CueDamage(const std::string& l_strKind) const { const auto l_it = m_mapCueDamage.find(l_strKind); return l_it == m_mapCueDamage.end() ? 1.0f : l_it->second; }
    // the memory blade's timing by level (docs/gameplay/22 §2, play "swipeRecall"): each row from `lv` on sets the keys it
    // has, the rows below it the rest; a key no row sets keeps data/battle.json "plays" (-1 here)
    struct sRecall { int m_iLv = 1; int m_iShowMs = -1, m_iAnswerMs = -1, m_iPerCueMs = -1; float m_fReverse = -1.0f; };
    std::vector<sRecall> m_vRecall;           // sorted by lv
    sRecall f_RecallAt(int l_iLv) const;
    // the long bow (docs/gameplay/26): its aim line grows this share of the target's distance a second, by level
    struct sAimGrow { int m_iLv = 1; float m_fPerSec = 0.0f; };
    std::vector<sAimGrow> m_vAimGrow;           // sorted by lv; empty: the bow's classic pull
    float f_AimGrowAt(int l_iLv) const;        // the row at or under that level (0: none)
};

struct sWeaponPlayTable {
    std::map<std::string, sWeaponPlay> m_mapWeapons;
    // The weapon's settings: its own entry, else "default", else built-in (a miss goes back to the start).
    const sWeaponPlay& f_Get(const std::string& l_strWeaponId) const;
};

sWeaponPlay f_WeaponPlayFromJson(const std::string& l_strId, const nlohmann::json& l_jJ);
// data/weapon_play.json; a missing or broken file gives an empty table (every weapon on the built-in rule).
sWeaponPlayTable f_LoadWeaponPlay(const std::string& l_strPath);

// The level entry for a weapon level: the highest at or below it (a built-in Lv 1, 3 points, when none).
const sWeaponLevel& f_WeaponLevelEntry(const sWeaponPlay& l_oW, int l_iWeaponLevel);
// The weapon level reached with this much weapon EXP (Lv 1 at 0; capped at the last level entry).
int f_WeaponLevelFromExp(const sWeaponPlay& l_oW, int l_iExp);
// The weapon EXP from `weaponLevel` to the next level; 0 at the top.
int f_ExpToNextLevel(const sWeaponPlay& l_oW, int l_iWeaponLevel);
// The whole weapon EXP that reaches this level (Lv 1: 0).
int f_WeaponExpForLevel(const sWeaponPlay& l_oW, int l_iWeaponLevel);
// The highest level the weapon can reach.
int f_WeaponMaxLevel(const sWeaponPlay& l_oW);

// The battle particles for a weapon level: the highest fx entry at or below it (null: none; below every entry: the first).
const sWeaponFx* f_WeaponFxEntry(const sWeaponPlay& l_oW, int l_iWeaponLevel);

// The result row for a combo that matched `hits` of `points` (failed: none); null when no row is reached.
const sWeaponResult* f_WeaponResultFor(const sWeaponPlay& l_oW, int l_iHits, int l_iPoints, bool l_bFailed);

// The rule for a weapon level: how many points a miss goes back (-1: to the start).
int f_MissBackPoints(const sWeaponPlay& l_oW, int l_iWeaponLevel);
// The combo step after a miss at `step` (0 = the start): never below the start.
int f_StepAfterMiss(const sWeaponPlay& l_oW, int l_iWeaponLevel, int l_iStep);

} // namespace toms
