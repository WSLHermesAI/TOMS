// memory_echo.cpp -- see memory_echo.h.
#include "memory_echo.h"

#include "field_keys.h"
#include "tower_names.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>

namespace toms {

tEchoes f_EchoesFromJson(const nlohmann::json& l_jEchoes) {
    tEchoes l_mapOut;
    if (!l_jEchoes.is_object()) return l_mapOut;
    for (const auto& [l_strId, l_jE] : l_jEchoes.items()) {
        if (!l_jE.is_object()) continue;
        sEcho l_oE;
        l_oE.m_strAs = l_jE.value(field::g_pszAs, std::string());
        l_oE.m_iHp = l_jE.value(field::g_pszHp, -1);
        l_oE.m_iAtk = l_jE.value(field::g_pszAtk, -1);
        l_oE.m_iDef = l_jE.value(field::g_pszDef, -1);
        l_oE.m_iExp = l_jE.value(field::g_pszExp, -1);
        l_oE.m_iGold = l_jE.value(field::g_pszGold, -1);
        l_oE.m_iWeaponExp = l_jE.value(field::g_pszWeaponExp, -1);
        l_oE.m_iIntervalMs = l_jE.value(field::g_pszAtkIntervalMs, -1);
        l_mapOut[l_strId] = l_oE;
    }
    return l_mapOut;
}

nlohmann::json f_EchoNumbers(const sEcho& l_oE, const nlohmann::json* l_pAs) {
    nlohmann::json l_jOut = nlohmann::json::object();
    if (l_pAs)
        for (const char* l_pszK : {field::g_pszHp, field::g_pszAtk, field::g_pszDef, field::g_pszExp, field::g_pszGold, field::g_pszWeaponExp})
            if (l_pAs->contains(l_pszK)) l_jOut[l_pszK] = (*l_pAs)[l_pszK];
    const auto l_fnOwn = [&](const char* l_pszK, int l_iV) { if (l_iV >= 0) l_jOut[l_pszK] = l_iV; };
    l_fnOwn(field::g_pszHp, l_oE.m_iHp);
    l_fnOwn(field::g_pszAtk, l_oE.m_iAtk);
    l_fnOwn(field::g_pszDef, l_oE.m_iDef);
    l_fnOwn(field::g_pszExp, l_oE.m_iExp);
    l_fnOwn(field::g_pszGold, l_oE.m_iGold);
    l_fnOwn(field::g_pszWeaponExp, l_oE.m_iWeaponExp);
    l_fnOwn(field::g_pszAtkIntervalMs, l_oE.m_iIntervalMs);
    return l_jOut;
}

sMemoryRules f_MemoryRulesFromJson(const nlohmann::json& l_jMemory) {
    sMemoryRules l_oR;
    if (!l_jMemory.is_object()) return l_oR;
    l_oR.m_iAfter = std::max(1, l_jMemory.value(field::g_pszAfter, l_oR.m_iAfter));
    l_oR.m_fDamage = std::clamp(l_jMemory.value(field::g_pszDamage, l_oR.m_fDamage), 0.0f, 1.0f);
    return l_oR;
}

void cMemoryGuard::f_Start(bool l_bOn) {
    m_bOn = l_bOn;
    m_bWarned = false;
    m_strLast.clear();
    m_iRow = 0;
}

void cMemoryGuard::f_Command(const std::string& l_strWhat) {
    if (l_strWhat.empty() || l_strWhat != m_strLast) { m_iRow = 0; m_bWarned = false; }
    m_strLast = l_strWhat;
    if (!l_strWhat.empty()) m_iRow++;
}

bool cMemoryGuard::f_Warn() {
    if (!f_Knows() || m_bWarned) return false;
    m_bWarned = true;
    return true;
}

int cMemoryGuard::f_Damage(int l_iDmg) const {
    if (!f_SeenThrough() || l_iDmg <= 0) return l_iDmg;
    return std::max(1, (int)std::lround((float)l_iDmg * m_oR.m_fDamage));
}

}  // namespace toms
