// card_collection.h -- monster cards: a collection (docs/gameplay/07_GAMEPLAY_PLAN.md §3, the owner's decision 2026-10-20).
//
// For now cards are only a collection. Per monster the player has a record: how many times they defeated it, how
// many times it defeated them, and how many copies of its card they hold. Defeating a monster may give its card:
// the first copy and further copies have their own chance, set per monster in data/enemies.json:
//
//   "slime": { ..., "card": { "chance": 1.0, "repeatChance": 0.5 } }      (missing: 1.0 and 0.5)
//
// The records live in the meta save, so they survive runs and rebirths. Merging cards is a later idea (§3.1).
// Pure data + pure functions, no Game dependency (the same shape as skill_system.h / weapon_play.h).
#pragma once
#include "json_fwd.h"
#include <map>
#include <string>

namespace toms {

struct sCardRecord {
    int m_iCopies = 0;        // cards of this monster held
    int m_iDefeated = 0;      // times the player defeated it
    int m_iDefeatedBy = 0;    // times it defeated the player
};
using CardBook = std::map<std::string, sCardRecord>;   // monster id -> its record

struct sCardChance {
    float m_fFirst = 1.0f;    // "chance": the card when the player has none yet
    float m_fRepeat = 0.5f;   // "repeatChance": another copy
};

// The monster's "card" settings from its enemies.json entry (defaults for anything missing; clamped to 0..1).
sCardChance f_CardChanceFromJson(const nlohmann::json& l_jEnemyEntry);

// A win against `monster`: counts it, then gives a card when roll01 (a random number in [0, 1)) is under the chance
// for the copies held. Returns true when a card was given.
bool f_RecordCardWin(CardBook& l_mapBook, const std::string& l_strMonster, const sCardChance& l_oChance, float l_fRoll01);
// A loss against `monster`: counted.
void f_RecordCardLoss(CardBook& l_mapBook, const std::string& l_strMonster);

nlohmann::json f_CardBookToJson(const CardBook& l_mapBook);
// Unknown or broken entries are skipped; negative numbers read as 0.
CardBook f_CardBookFromJson(const nlohmann::json& l_jJ);

} // namespace toms
