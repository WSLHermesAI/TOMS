// weapon_levels.cpp -- each weapon's level and EXP (weapon_levels.h)
#include "weapon_levels.h"

#include "weapon_upgrade.h"   // toms::f_GainWeaponExp

#include <algorithm>

namespace toms {

int cWeaponLevels::f_Level(const std::string& l_strKey) const {
    const auto l_itIt = m_mapLevel.find(l_strKey);
    return l_itIt == m_mapLevel.end() ? 1 : std::max(1, l_itIt->second);
}

int cWeaponLevels::f_ExpLevel(const std::string& l_strKey, const sWeaponPlay& l_oPlay) const {
    const auto l_itIt = m_mapExp.find(l_strKey);
    return f_WeaponLevelFromExp(l_oPlay, l_itIt == m_mapExp.end() ? 0 : l_itIt->second);
}

bool cWeaponLevels::f_Ready(const std::string& l_strKey, const sWeaponPlay& l_oPlay) const {
    const int l_iLv = f_Level(l_strKey);
    return f_ExpToNextLevel(l_oPlay, l_iLv) > 0 && f_ExpLevel(l_strKey, l_oPlay) > l_iLv;
}

void cWeaponLevels::f_AddExp(const std::string& l_strKey, const sWeaponPlay& l_oPlay, int l_iGain, bool l_bKeepExtra) {
    const int l_iLv = f_Level(l_strKey);
    // the cap: what the next level needs (none at the top level, or with keepExtraExp)
    const int l_iCap = l_bKeepExtra || f_ExpToNextLevel(l_oPlay, l_iLv) <= 0 ? -1 : f_WeaponExpForLevel(l_oPlay, l_iLv + 1);
    int& l_iExp = m_mapExp[l_strKey];
    l_iExp = f_GainWeaponExp(l_iExp, l_iGain, l_iCap);
}

}  // namespace toms
