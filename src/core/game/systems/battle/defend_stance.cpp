// defend_stance.cpp -- see defend_stance.h.
#include "defend_stance.h"

#include "field_keys.h"
#include "guard_names.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>

namespace toms {

sDefendRules f_DefendRulesFromJson(const nlohmann::json& l_jDefend) {
    sDefendRules l_oR;
    if (!l_jDefend.is_object()) return l_oR;
    l_oR.m_fDamage = std::clamp(l_jDefend.value(field::g_pszDamage, l_oR.m_fDamage), 0.0f, 1.0f);
    l_oR.m_fParry = std::max(1.0f, l_jDefend.value(field::g_pszParry, l_oR.m_fParry));
    l_oR.m_iSeconds = std::max(1, l_jDefend.value(field::g_pszSeconds, l_oR.m_iSeconds));
    l_oR.m_iMaxSeconds = std::max(l_oR.m_iSeconds, l_jDefend.value(field::g_pszMaxSeconds, l_oR.m_iMaxSeconds));
    return l_oR;
}

void cDefendStance::f_Start(int l_iMoreSeconds) {
    m_iWholeMs = m_iLeftMs = std::clamp(m_oRules.m_iSeconds + std::max(0, l_iMoreSeconds), m_oRules.m_iSeconds, m_oRules.m_iMaxSeconds) * 1000;
}

void cDefendStance::f_Update(int l_iDtMs) { m_iLeftMs = std::max(0, m_iLeftMs - std::max(0, l_iDtMs)); }

int cDefendStance::f_Damage(int l_iDmg) const { return f_On() ? (int)std::lround((float)l_iDmg * m_oRules.m_fDamage) : l_iDmg; }

}  // namespace toms
