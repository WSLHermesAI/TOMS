// floor_signals.h -- the floor rules' signals on the game's bus (floor_rules.h, game_events.h).
// Apart from its class, so a file that only sends or answers a signal does not read the whole system.
#pragma once

#include "battle_state.h"   // sEnemyInst
#include <string>
#include <vector>

struct sEntity;

namespace toms {

// The floor's signals on the game's bus (game_events.h): what a step asks of the other systems; the game answers each.
struct sFightAsked { sEnemyInst m_oEnemy; std::vector<sEnemyInst> m_vParty; };      // a monster touched: fight it (and its party)
struct sGauntletAsked { sEnemyInst m_oBoss; std::vector<sEnemyInst> m_vGuards; bool m_bRounds = true; };  // a boss with guards: its sequence (docs/gameplay/25)
struct sPacksAsked { std::vector<sEnemyInst> m_vLeads; std::vector<std::vector<sEnemyInst>> m_vParties; };   // packs near each other: one fight after another (docs/gameplay/38 §4b)
struct sGauntletEndAsked {};                                                       // any boss sequence under way is over
struct sLinkedEventsAsked { const sEntity* m_pEntity = nullptr; };                 // the events linked to a thing (a door, a gate)
struct sEventWakeAsked { std::string m_strEvent; int m_iDepth = 0; };              // an event's next one starts
struct sDialogueAsked { std::string m_strNpc; };                                   // a dialogue file opens
struct sStairsAsked { std::string m_strTo; bool m_bUp = false; };                  // the stairs: confirm the floor change
struct sQuickKillAsked { const sEnemyInst& m_oEnemy; const std::vector<sEnemyInst>& m_vParty; bool* m_pAsked = nullptr; };   // before a plain fight: far too weak for him? (docs/gameplay/58) true: the player is asked first
struct sFightPayAsked { bool* m_pPaid = nullptr; };                                // a climb's fight costs stamina: false = not enough
struct sWallBumped { int m_iX = 0, m_iY = 0; };                                     // the hero walked into a wall: a nook answers (docs/gameplay/44)
struct sHeroFaces { int m_iDx = 0, m_iDy = 0; };                                     // a step asked, taken or stopped by what stands there: he turns that way
struct sHeroStepped {};                                                           // the hero walked a tile (walking gives MP back; docs/gameplay/33)

}  // namespace toms
