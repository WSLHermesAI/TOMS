// weapon_levels.h -- each weapon's level and EXP, as an object of its own (the owner, 2026-12-07: "game_inventory.cpp ...
// should have its own class"; docs/project/12 §8; docs/gameplay/30).
//
// A weapon's level is the smith's: its EXP only makes it ready for the next one. Made once with the game; the save gives
// it the levels and the EXP (f_Levels, f_Exp). The weapon's own data (data/weapon_play.json) is handed in with each
// question.
#pragma once

#include "weapon_play.h"   // toms::sWeaponPlay

#include <map>
#include <string>

namespace toms {

class cWeaponLevels {
public:
    std::map<std::string, int>& f_Levels() { return m_mapLevel; }   // by weapon key; none: Lv 1
    const std::map<std::string, int>& f_Levels() const { return m_mapLevel; }
    std::map<std::string, int>& f_Exp() { return m_mapExp; }        // by weapon key
    const std::map<std::string, int>& f_Exp() const { return m_mapExp; }

    int f_Level(const std::string& l_strKey) const;                                     // the smith's level (1 at least)
    int f_ExpLevel(const std::string& l_strKey, const sWeaponPlay& l_oPlay) const;      // the level its EXP is enough for
    bool f_Ready(const std::string& l_strKey, const sWeaponPlay& l_oPlay) const;        // enough for the next: the smith can raise it
    // EXP gained; past the next level's need thrown away (unless l_bKeepExtra, weapon_upgrade.json keepExtraExp)
    void f_AddExp(const std::string& l_strKey, const sWeaponPlay& l_oPlay, int l_iGain, bool l_bKeepExtra);

private:
    std::map<std::string, int> m_mapLevel, m_mapExp;
};

}  // namespace toms
