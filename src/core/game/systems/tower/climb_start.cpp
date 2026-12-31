// climb_start.cpp -- see climb_start.h.
#include "climb_start.h"

#include "climb_names.h"
#include "work_names.h"   // toms::key_prefix::g_pszQuestDone
#include "run_state.h"
#include "tower_run.h"

#include <algorithm>

namespace toms {

bool cClimbStart::f_Open() const { return m_oRules.m_strHighQuest.empty() || m_oRun.f_Flag(key_prefix::g_pszQuestDone + m_oRules.m_strHighQuest); }

void cClimbStart::f_Reached(const std::string& l_strChapter, const std::vector<std::string>& l_vFloors, const std::string& l_strFloor) {
    const auto l_it = std::find(l_vFloors.begin(), l_vFloors.end(), l_strFloor);
    if (l_it == l_vFloors.end()) return;
    const std::string l_strVar = key_prefix::g_pszBestFloor + l_strChapter;
    const int l_iAt = (int)(l_it - l_vFloors.begin()) + 1;
    if (l_iAt > m_oRun.f_Var(l_strVar)) m_oRun.f_SetVar(l_strVar, l_iAt);
}

sClimbChoice cClimbStart::f_Choice(const std::string& l_strChapter, const std::vector<std::string>& l_vFloors, bool l_bCleared, const std::function<bool(const std::string&)>& l_fnSeen) const {
    sClimbChoice l_oC;
    if (l_vFloors.empty()) return l_oC;
    l_oC.m_strFirst = l_vFloors.front();
    int l_iBest = l_bCleared ? (int)l_vFloors.size() : m_oRun.f_Var(key_prefix::g_pszBestFloor + l_strChapter);
    for (int l_iK = (int)l_vFloors.size(); l_iK > l_iBest && l_fnSeen; l_iK--) if (l_fnSeen(l_vFloors[(size_t)l_iK - 1])) l_iBest = l_iK;
    l_iBest = std::min(l_iBest, (int)l_vFloors.size());
    if (l_iBest <= 1) return l_oC;
    if (f_Open()) l_oC.m_strHigh = l_vFloors[(size_t)l_iBest - 1];
    else l_oC.m_strHint = m_oRules.m_strHighHint;
    return l_oC;
}

}  // namespace toms
