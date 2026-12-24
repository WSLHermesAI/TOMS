// auto_pilot_parts.h -- shared by cAutoPilot's files (auto_pilot.h).
#pragma once
#include "auto_pilot.h"

namespace toms {

inline bool f_Blocks(eAutoThing l_eK) {   // a thing the route cannot cross (it is bumped: a fight, a talk, a lock, a floor change)
    return l_eK == eAutoThing::Monster || l_eK == eAutoThing::Npc || l_eK == eAutoThing::Gate || l_eK == eAutoThing::Cage ||
           l_eK == eAutoThing::StairsUp || l_eK == eAutoThing::StairsDown || l_eK == eAutoThing::Door || l_eK == eAutoThing::Chest;
}
inline bool f_Covers(const sAutoThing& l_oT, int l_iX, int l_iY) {
    return l_iX >= l_oT.m_iX && l_iX < l_oT.m_iX + l_oT.m_iW && l_iY >= l_oT.m_iY && l_iY < l_oT.m_iY + l_oT.m_iH;
}

// The potion that fits the need best: the smallest that covers it, else the biggest ("" when there is none)
inline std::string f_PotionFor(const std::map<std::string, int>& l_mapHeal, int l_iNeed) {
    std::string l_strBest;
    int l_iBest = 0;
    for (const auto& [l_strId, l_iHeal] : l_mapHeal) {
        const bool l_bCovers = l_iHeal >= l_iNeed, l_bBestCovers = l_iBest >= l_iNeed;
        if (l_strBest.empty() || (l_bCovers && (!l_bBestCovers || l_iHeal < l_iBest)) || (!l_bCovers && !l_bBestCovers && l_iHeal > l_iBest)) { l_strBest = l_strId; l_iBest = l_iHeal; }
    }
    return l_strBest;
}

}  // namespace toms
