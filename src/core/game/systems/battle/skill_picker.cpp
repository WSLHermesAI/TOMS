// skill_picker.cpp -- see skill_picker.h.
#include "skill_picker.h"

#include "game_names.h"   // toms::move_use
#include "special_moves.h"

namespace toms {

std::vector<const sSpecialMove*> f_SkillPickMoves(const sSpecialMoveTable& l_oTable, const std::string& l_strWeapon,
                                                  const std::string& l_strBound) {
    std::vector<const sSpecialMove*> l_vOut;
    const sSpecialMove* l_pBound = l_strBound.empty() ? nullptr : l_oTable.f_Find(l_strBound);
    if (l_pBound) l_vOut.push_back(l_pBound);
    if (l_strWeapon.empty()) return l_vOut;
    for (const auto& [l_strId, l_oS] : l_oTable.m_mapSkills) {   // (a std::map: by id)
        if (&l_oS == l_pBound || l_oS.m_strWeapon != l_strWeapon) continue;
        if (l_oS.m_strUse == move_use::g_pszUltimate || l_oS.m_strUse == move_use::g_pszSkill) l_vOut.push_back(&l_oS);
    }
    return l_vOut;
}

}  // namespace toms
