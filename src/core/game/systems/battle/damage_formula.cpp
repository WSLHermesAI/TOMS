// damage_formula.cpp -- see damage_formula.h (docs/gameplay/32 §9.4).
#include "damage_formula.h"

#include "field_keys.h"   // toms::field

#include <algorithm>
#include <cmath>

namespace toms {

sDamageRules f_DamageRulesFromJson(const nlohmann::json& l_j, const sDamageRules& l_oDefaults) {
    sDamageRules l_oR = l_oDefaults;
    if (!l_j.is_object()) return l_oR;
    l_oR.m_bOn = l_j.value(field::g_pszOn, l_oR.m_bOn);
    l_oR.m_fAtkDiv = std::max(0.1f, l_j.value(field::g_pszAtkDiv, l_oR.m_fAtkDiv));
    l_oR.m_fDefDiv = std::max(0.1f, l_j.value(field::g_pszDefDiv, l_oR.m_fDefDiv));
    l_oR.m_fSpread = std::clamp(l_j.value(field::g_pszSpread, l_oR.m_fSpread), 0.0f, 0.9f);
    l_oR.m_fCritBase = std::clamp(l_j.value(field::g_pszCritBase, l_oR.m_fCritBase), 0.0f, 1.0f);
    l_oR.m_fCritPerDex = std::max(0.0f, l_j.value(field::g_pszCritPerDex, l_oR.m_fCritPerDex));
    l_oR.m_fCritMax = std::clamp(l_j.value(field::g_pszCritMax, l_oR.m_fCritMax), 0.0f, 1.0f);
    l_oR.m_fCritAtkMul = std::max(0.0f, l_j.value(field::g_pszCritAtkMul, l_oR.m_fCritAtkMul));
    l_oR.m_fFoeCritBase = std::clamp(l_j.value(field::g_pszFoeCritBase, l_oR.m_fFoeCritBase), 0.0f, 1.0f);
    l_oR.m_fWeaponScale = std::clamp(l_j.value(field::g_pszWeaponScale, l_oR.m_fWeaponScale), 0.01f, 10.0f);
    return l_oR;
}

float cDamageFormula::f_HeroCritChance(int l_iDex) const {
    if (!m_oRules.m_bOn) return 0.0f;
    return std::clamp(m_oRules.m_fCritBase + m_oRules.m_fCritPerDex * (float)std::max(0, l_iDex), 0.0f, m_oRules.m_fCritMax);
}

float cDamageFormula::f_FoeCritChance(int l_iDex) const {
    if (!m_oRules.m_bOn) return 0.0f;
    return std::clamp(m_oRules.m_fFoeCritBase + m_oRules.m_fCritPerDex * (float)std::max(0, l_iDex), 0.0f, m_oRules.m_fCritMax);
}

sHitRoll cDamageFormula::f_Roll(const sHitInput& l_oIn, std::mt19937& l_oRng) const {
    sHitRoll l_oOut;
    if (!m_oRules.m_bOn) {   // the old formula
        l_oOut.m_iBase = std::max(1, l_oIn.m_iAtk - l_oIn.m_iDef);
        return l_oOut;
    }
    std::uniform_real_distribution<float> l_oU(0.0f, 1.0f);
    // 1. the dodge (always drawn, so the rolls after it stay in step whatever the evasion)
    const float l_fDodge = l_oU(l_oRng);
    if (!l_oIn.m_bNoDodge && !l_oIn.m_bForceCrit && l_fDodge < std::clamp(l_oIn.m_fEva, 0.0f, 1.0f)) { l_oOut.m_bMiss = true; return l_oOut; }
    // 2. the crit
    l_oOut.m_bCrit = l_oIn.m_bForceCrit || l_oU(l_oRng) < l_oIn.m_fCritChance;
    // 3. the base
    float l_fBase = l_oOut.m_bCrit ? (float)l_oIn.m_iAtk * m_oRules.m_fCritAtkMul
                                   : (float)l_oIn.m_iAtk / m_oRules.m_fAtkDiv - (float)l_oIn.m_iDef / m_oRules.m_fDefDiv;
    // 4. the spread
    l_fBase *= 1.0f + m_oRules.m_fSpread * (2.0f * l_oU(l_oRng) - 1.0f);
    if (l_fBase < 1.0f) l_oOut.m_iBase = l_oU(l_oRng) < 0.5f ? 0 : 1;   // too weak to hurt: 0 or 1
    else l_oOut.m_iBase = (int)std::lround(l_fBase);
    return l_oOut;
}

int cDamageFormula::f_ExpectedBase(int l_iAtk, int l_iDef) const {
    if (!m_oRules.m_bOn) return std::max(1, l_iAtk - l_iDef);
    return std::max(1, (int)std::lround((float)l_iAtk / m_oRules.m_fAtkDiv - (float)l_iDef / m_oRules.m_fDefDiv));
}

int cDamageFormula::f_WeaponHit(int l_iDmg) const {
    if (l_iDmg <= 0) return l_iDmg;
    return std::max(1, (int)std::lround((float)l_iDmg * m_oRules.m_fWeaponScale));
}

int cDamageFormula::f_MetalHit(int l_iDmg, bool l_bCrit, std::mt19937& l_oRng) {
    if (l_bCrit || l_iDmg <= 0) return l_iDmg;
    return std::uniform_int_distribution<int>(0, 1)(l_oRng);
}

float cDamageFormula::f_GroupShare(int l_iIndex, bool l_bAll) {
    static const float l_arrRow[] = {1.0f, 0.8f, 0.65f, 0.5f};
    static const float l_arrAll[] = {1.0f, 0.75f, 0.6f, 0.5f, 0.4f};
    const int l_iI = std::max(0, l_iIndex);
    return l_bAll ? l_arrAll[std::min(l_iI, 4)] : l_arrRow[std::min(l_iI, 3)];
}

}  // namespace toms
