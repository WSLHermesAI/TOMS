// battle_tuning.h -- the battle's data, read once at load: data/battle.json's tuning and rules, looks.json, moves.json,
// weapon_play.json, circle_symbols.json, weapon_trial.json (cGame::m_oTuning). A scenario's "rules" patch it.
// One of cGame's state groups (docs/project/14_GAME_NODES.md §8).
#pragma once

#include "battle_state.h"     // sCombatState::m_iBarCooldownMs
#include "battle_rules.h"     // toms::sLooksTable, sMovesTable, sPaceSettings, sBreakSettings, sMonsterMpRules, sFeelSettings, ...
#include "weapon_play.h"      // toms::sWeaponPlayTable
#include "magic_book.h"       // toms::cMagicBook
#include "circle_symbols.h"   // toms::sCircleSymbolTable

#include <string>
#include <vector>
#include <json.hpp>

namespace toms {

// data/weapon_trial.json: one weapon the weapon trial offers, with its choice, its line and how it plays
struct sTrialWeapon { std::string m_strId; nlohmann::json m_jLabel, m_jAbout, m_jHowTo; bool m_bOffered = true; };   // m_bOffered: a trial choice ("offered"); false = its how-to only

struct sBattleTuning {
    // The battle scene's tuning, from data/battle.json (loadAssets). Without the file or a key, the defaults below.
    // A bar starts slow (v0) and speeds up to its top speed (vmax) on a cubic curve (power_bar.h); the two are scaled apart.
    float m_fBarSlowScale = 1.0f;                           // "bar_slow_speed_scale": multiplies the slow start (v0)
    float m_fBarFastScale = 1.0f;                           // "bar_fast_speed_scale": multiplies the top speed (vmax)
    int m_iBarCooldownMs = sCombatState::m_iBarCooldownMs;  // "bar_cooldown_ms": the wait after a tap before a bar moves again
    int m_iHitNumberDelayMs = 180;  // "hit_number_delay_ms": the damage number appears this long after the attack starts
    sPaceSettings m_oPaceSettings;    // "pace", "stamina"
    sBreakSettings m_oBreakSettings;  // "break"
    sMonsterMpRules m_oMonsterMp;     // "monsterMp": a monster's MP by default
    sFeelSettings m_oFeel;            // "feel" (docs/gameplay/15 §3.8)
    sGradeSettings m_oGrade;          // "grade" (§3.6)
    sGuardSettings m_oGuard;          // "guard" (§3.2): the timed button, or the bar
    std::vector<float> m_vBattleSpeeds{0.75f, 1.0f, 1.25f, 1.5f};   // "battleSpeeds"
    bool m_bComboRunsThroughAttacks = true;   // "combo_runs_through_attacks": a combo's marker keeps moving in an attack pause
    nlohmann::json m_jBattleJson = nlohmann::json::object();   // data/battle.json as read (a scenario's "rules" patch it)
    nlohmann::json m_jFeelFx = nlohmann::json::object();   // "feelFx", as the battle's rules have it (a scenario patches them)
    // "bodyScale": a monster's body type (enemies.json "body", 1..5) -> how many times the stage's monster height
    nlohmann::json m_jBodyScale = nlohmann::json::object();
    nlohmann::json m_jOnFoeDeath = nlohmann::json::object();   // "onFoeDeath": "fxRules" / "soundRules": name -> stop, fade, keep
    sBattleTutorial m_oTutorial;      // "tutorial" (docs/gameplay/19 B6)
    // the other battle data files
    sLooksTable m_oLooks;             // data/looks.json: the status map (docs/gameplay/11 §4.2)
    sMovesTable m_oMoves;             // data/moves.json: the monsters' moves (docs/gameplay/13 §6.1)
    sWeaponPlayTable m_oWeaponPlay;   // data/weapon_play.json
    cMagicBook m_oMagic;              // data/magic.json: the elements, the spells, MP, resistances (docs/gameplay/33)
    sCircleSymbolTable m_oCircleSymbols;   // data/circle_symbols.json: the staff's circles as symbols, by level
    std::vector<sTrialWeapon> m_vTrialWeapons;   // data/weapon_trial.json, in order
};

}  // namespace toms
