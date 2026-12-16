// ui_parts.h -- the screens' small helpers (game_ui_system/*_ui.cpp).
#pragma once
#include "equipment_system.h"   // sEquippedSet

#include <algorithm>
#include <string>

namespace toms {

inline float f_Pct(float l_fNum, float l_fDen) {
    if (l_fDen <= 0.0f) return 0.0f;
    return std::max(0.0f, std::min(100.0f, 100.0f * l_fNum / l_fDen));
}

inline int f_ClampSel(int l_iSel, int l_iN) { return l_iN <= 0 ? 0 : std::max(0, std::min(l_iSel, l_iN - 1)); }

inline bool f_Worn(const sEquippedSet& l_oEq, const std::string& l_strId) {
    return !l_strId.empty() && (l_strId == l_oEq.m_strWeaponId || l_strId == l_oEq.m_strArmorId || l_strId == l_oEq.m_strTalentId);
}

}  // namespace toms
