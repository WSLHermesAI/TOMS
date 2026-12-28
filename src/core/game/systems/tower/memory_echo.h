// memory_echo.h -- remembered monsters (docs/gameplay/49_TEN_YEARS_LATER.md §6.4): the new tower is built from every monster Leo ever
// beat, so an old monster stands there again, stronger, and it has seen his moves.
//
// sEcho: a stage file's "echoes": {"<monster>": {"as": "<monster>", "hp", "atk", "def", "exp", "gold", "atk_interval_ms"}}: on that floor the monster keeps its
// own look, attacks and drops, and has the numbers of another one ("as"), or its own here. The chapter's level comes on top (monster_level.h).
//
// cMemoryGuard: in a fight with one, the same command again and again is seen through: after "after" times in a row the next ones do only
// "damage" of theirs, until the hero does something else (battle.json "memory"). Pure logic: no game (memory_echo_test.cpp).
#pragma once
#include "json_fwd.h"

#include <map>
#include <string>

namespace toms {

struct sEcho {
    std::string m_strAs;                                                   // "": its own numbers
    int m_iHp = -1, m_iAtk = -1, m_iDef = -1, m_iExp = -1, m_iGold = -1;   // -1: "as"'s
    int m_iWeaponExp = -1;                                                 // what the weapon learns from it; -1: "as"'s
    int m_iIntervalMs = -1;                                                // the time between its attacks; -1: its own as ever
};
using tEchoes = std::map<std::string, sEcho>;   // by the monster's id

tEchoes f_EchoesFromJson(const nlohmann::json& l_jEchoes);
// What an echo changes in its record of enemies.json: {"hp", "atk", "def", "exp", "gold", "weaponExp", "atk_interval_ms"}. l_pAs: the record of "as" (nullptr: none)
nlohmann::json f_EchoNumbers(const sEcho& l_oE, const nlohmann::json* l_pAs);

struct sMemoryRules {
    int m_iAfter = 3;          // so many times the same in a row
    float m_fDamage = 0.5f;    // then the next ones do this much of their damage
};
sMemoryRules f_MemoryRulesFromJson(const nlohmann::json& l_jMemory);

class cMemoryGuard {
public:
    void f_SetRules(const sMemoryRules& l_oR) { m_oR = l_oR; }
    void f_Start(bool l_bOn);                         // a new fight; l_bOn: somebody in it remembers
    bool f_On() const { return m_bOn; }
    void f_Command(const std::string& l_strWhat);     // the hero does this now ("": something that breaks the row)
    bool f_SeenThrough() const { return m_bOn && m_iRow > m_oR.m_iAfter; }   // the one that runs now
    bool f_Knows() const { return m_bOn && m_iRow >= m_oR.m_iAfter; }        // the same once more would be seen through
    bool f_Warn();                                    // true once a row: tell the player
    int f_Damage(int l_iDmg) const;                   // to one that remembers

private:
    sMemoryRules m_oR;
    bool m_bOn = false, m_bWarned = false;
    std::string m_strLast;
    int m_iRow = 0;
};

}  // namespace toms
