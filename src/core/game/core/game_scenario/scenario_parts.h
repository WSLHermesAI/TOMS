// scenario_parts.h -- what starting a test scenario and checking one share. Only the files of game_scenario/ include it.
#pragma once

#include <json.hpp>

#include <string>
#include <vector>

namespace toms::scenario {

// A field that is one string or a list of them.
inline std::vector<std::string> f_Strings(const nlohmann::json& l_jJ, const char* l_pszKey) {
    std::vector<std::string> l_vOut;
    if (!l_jJ.contains(l_pszKey)) return l_vOut;
    const nlohmann::json& l_jV = l_jJ[l_pszKey];
    if (l_jV.is_string()) l_vOut.push_back(l_jV.get<std::string>());
    else if (l_jV.is_array()) for (const auto& l_jS : l_jV) if (l_jS.is_string()) l_vOut.push_back(l_jS.get<std::string>());
    return l_vOut;
}

inline int f_MenuTabIndex(const std::string& l_strName) {
    static const char* l_arrTabs[] = {"status", "gear", "items", "events", "cards", "system"};   // Game::MenuTab order  // name-ok
    for (int l_iI = 0; l_iI < 6; ++l_iI) if (l_strName == l_arrTabs[l_iI]) return l_iI;
    return -1;
}

}  // namespace toms::scenario

namespace toms {

// What a scenario's check found: every "expect" that does not hold, a line each.
struct sScenarioReport {
    bool m_bOk = true;
    std::string m_strOut;
    void f_Fail(const std::string& l_strWhy) { m_bOk = false; m_strOut += "\n  " + l_strWhy; }
};

}  // namespace toms
