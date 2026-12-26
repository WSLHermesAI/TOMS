// item_said.h -- what a used item says (the owner, 2026-12-26: "use item to recover hp, it should toast a message for [the]
// new hp"): each number it is for, as it is now, with what it changed: "HP 136/144 (+40)". Handed the numbers from before
// and after; the bag's Use (story_system_items.cpp) and a fight's potion (battle_system_commands.cpp) show it as a toast.
#pragma once

#include <map>
#include <string>

namespace toms {

class cLocale;
struct sStatChange;

struct sHeroNumbers {
    int m_iHp = 0, m_iMaxHp = 0, m_iMp = 0, m_iMaxMp = 0, m_iAtk = 0, m_iDef = 0, m_iGold = 0, m_iExp = 0;
    std::map<std::string, int> m_mapAttrs;
};

// The item's name and its numbers; "" when it is for none of them (a scroll). A number already full shows with no change.
std::string f_ItemSaid(const std::string& l_strName, const sStatChange& l_oFor, const sHeroNumbers& l_oWas, const sHeroNumbers& l_oNow, const cLocale& l_oLocale);

}  // namespace toms
