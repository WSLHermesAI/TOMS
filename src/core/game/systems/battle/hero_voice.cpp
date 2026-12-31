// hero_voice.cpp -- see hero_voice.h.
#include "hero_voice.h"

#include "field_keys.h"
#include "climb_names.h"

#include <json.hpp>

#include <algorithm>

void toms::cHeroVoice::f_SetRules(const nlohmann::json& l_jVoice) {
    m_mapCries.clear();
    m_mapWeapons.clear();
    if (!l_jVoice.is_object() || l_jVoice.value(field::g_pszOff, false)) return;
    m_fVolume = std::clamp(l_jVoice.value(field::g_pszCryVolume, 1.0f), 0.0f, 2.0f);
    m_mapCries = l_jVoice.value(field::g_pszAttackCry, m_mapCries);
    m_mapWeapons = l_jVoice.value(field::g_pszWeapons, m_mapWeapons);
}

std::string toms::cHeroVoice::f_Attack(const std::string& l_strWeapon) {
    if (m_bHeard) return {};
    const auto l_itW = m_mapWeapons.find(l_strWeapon);
    const auto l_itC = m_mapCries.find(l_itW == m_mapWeapons.end() ? l_strWeapon : l_itW->second);
    if (l_itC == m_mapCries.end()) return {};
    std::vector<std::string> l_vOf;
    for (const std::string& l_strKey : l_itC->second) if (l_itC->second.size() == 1 || l_strKey != m_strLast) l_vOf.push_back(l_strKey);
    if (l_vOf.empty()) return {};
    m_bHeard = true;
    m_strLast = l_vOf[m_oDice() % l_vOf.size()];
    return m_strLast;
}
