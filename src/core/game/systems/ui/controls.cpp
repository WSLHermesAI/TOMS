// controls.cpp -- see controls.h.
#include "controls.h"

#include "field_keys.h"
#include "game_names.h"

#include <json.hpp>

#include <algorithm>
#include <cctype>

namespace toms {

namespace {
std::vector<std::string> f_StringsOf(const nlohmann::json& l_jList) {
    std::vector<std::string> l_vOut;
    if (l_jList.is_array()) for (const auto& l_jS : l_jList) if (l_jS.is_string()) l_vOut.push_back(l_jS.get<std::string>());
    return l_vOut;
}
int f_Order(const std::string& l_strId) {   // as Settings lists them (a json object is sorted by its names)
    int l_iAt = 0;
    for (const char* l_pszA : walk_action::g_arrAll) { if (l_strId == l_pszA) return l_iAt; l_iAt++; }
    for (const char* l_pszA : control::g_arrAll) { if (l_strId == l_pszA) return l_iAt; l_iAt++; }
    return l_iAt;
}
bool f_Has(const std::vector<std::string>& l_vList, const std::string& l_strKey) { return std::find(l_vList.begin(), l_vList.end(), l_strKey) != l_vList.end(); }
}  // namespace

const std::vector<std::string>& cControls::f_Names() {
    static const std::vector<std::string> l_vNames = [] {
        std::vector<std::string> l_vAll = {field::g_pszUp, field::g_pszDown, field::g_pszLeft, field::g_pszRight, field::g_pszEnter, field::g_pszSpace, field::g_pszEsc, field::g_pszTab,
                                        field::g_pszShift, field::g_pszBackspace,
                                        field::g_pszPadA, field::g_pszPadB, field::g_pszPadX, field::g_pszPadY, field::g_pszPadL1, field::g_pszPadR1, field::g_pszPadL2, field::g_pszPadR2,
                                        field::g_pszPadL3, field::g_pszPadR3, field::g_pszPadSelect, field::g_pszPadStart, field::g_pszPadUp, field::g_pszPadDown, field::g_pszPadLeft,
                                        field::g_pszPadRight, field::g_pszPadRsLeft, field::g_pszPadRsRight};
        for (char l_cKey = 'a'; l_cKey <= 'z'; l_cKey++) l_vAll.push_back(std::string(1, l_cKey));
        for (char l_cKey = '1'; l_cKey <= '9'; l_cKey++) { l_vAll.push_back(std::string(1, l_cKey)); l_vAll.push_back(std::string("kp") + l_cKey); }
        return l_vAll;
    }();
    return l_vNames;
}

bool cControls::f_Known(const std::string& l_strKey) { return f_Has(f_Names(), l_strKey); }
// What the player reads: keymap.json "labels" ("padL1": "LB"), else the letter itself
std::string cControls::f_Label(const std::string& l_strKey) const {
    const auto l_itLabel = m_mapLabels.find(l_strKey);
    if (l_itLabel != m_mapLabels.end()) return l_itLabel->second;
    std::string l_strOut = l_strKey;
    std::transform(l_strOut.begin(), l_strOut.end(), l_strOut.begin(), [](unsigned char l_u8Letter) { return (char)std::toupper(l_u8Letter); });
    return l_strOut;
}

bool cControls::f_IsFixed(const std::string& l_strKey) const { return f_Has(m_vFixed, l_strKey); }

void cControls::f_Load(const nlohmann::json& l_jKeyMap) {
    m_vActions.clear();
    m_vFixed.clear();
    m_mapLabels.clear();
    m_iRevision++;
    if (!l_jKeyMap.is_object()) return;
    m_vFixed = f_StringsOf(l_jKeyMap.value(field::g_pszFixed, nlohmann::json::array()));
    const nlohmann::json l_jLabels = l_jKeyMap.value(field::g_pszLabels, nlohmann::json::object());
    if (l_jLabels.is_object()) for (const auto& [l_strK, l_jL] : l_jLabels.items()) if (l_jL.is_string()) m_mapLabels[l_strK] = l_jL.get<std::string>();
    static const struct { const char* m_pszName; eControlPlace m_ePlace; } l_arrPlaces[] = {
        {field::g_pszWalk, eControlPlace::Walk}, {field::g_pszBattle, eControlPlace::Battle}, {field::g_pszAlways, eControlPlace::Always}, {field::g_pszMenu, eControlPlace::Menu}};
    for (const auto& l_oP : l_arrPlaces) {
        const nlohmann::json l_jPlace = l_jKeyMap.value(l_oP.m_pszName, nlohmann::json::object());
        if (!l_jPlace.is_object()) continue;
        for (const auto& [l_strId, l_jKeys] : l_jPlace.items()) {
            sControlAction l_oA;
            l_oA.m_strId = l_strId;
            l_oA.m_ePlace = l_oP.m_ePlace;
            for (const std::string& l_strK : f_StringsOf(l_jKeys)) if (f_Known(l_strK)) l_oA.m_vDefault.push_back(l_strK);
            l_oA.m_vKeys = l_oA.m_vDefault;
            m_vActions.push_back(l_oA);
        }
    }
    std::stable_sort(m_vActions.begin(), m_vActions.end(), [](const sControlAction& l_oA, const sControlAction& l_oB) { return f_Order(l_oA.m_strId) < f_Order(l_oB.m_strId); });
}

void cControls::f_LoadPlayer(const nlohmann::json& l_jPlayer) {
    f_Reset();
    if (!l_jPlayer.is_object()) return;
    for (sControlAction& l_oA : m_vActions) {
        const auto l_itKeys = l_jPlayer.find(l_oA.m_strId);
        if (l_itKeys == l_jPlayer.end() || !l_itKeys->is_array() || l_oA.m_ePlace == eControlPlace::Menu) continue;
        std::vector<std::string> l_vKeys;
        for (const std::string& l_strK : l_oA.m_vDefault) if (f_IsFixed(l_strK)) l_vKeys.push_back(l_strK);
        for (const std::string& l_strK : f_StringsOf(*l_itKeys)) if (f_Known(l_strK) && !f_IsFixed(l_strK) && !f_Has(l_vKeys, l_strK)) l_vKeys.push_back(l_strK);
        l_oA.m_vKeys = l_vKeys;
    }
}

nlohmann::json cControls::f_PlayerJson() const {
    nlohmann::json l_jOut = nlohmann::json::object();
    for (const sControlAction& l_oA : m_vActions) if (l_oA.m_vKeys != l_oA.m_vDefault) l_jOut[l_oA.m_strId] = l_oA.m_vKeys;
    return l_jOut;
}

void cControls::f_Reset() {
    for (sControlAction& l_oA : m_vActions) l_oA.m_vKeys = l_oA.m_vDefault;
    m_iRevision++;
}

int cControls::f_Index(const std::string& l_strId) const {
    for (size_t l_nI = 0; l_nI < m_vActions.size(); l_nI++) if (m_vActions[l_nI].m_strId == l_strId) return (int)l_nI;
    return -1;
}

std::vector<std::string> cControls::f_KeysOf(int l_iAction, bool l_bPad) const {
    std::vector<std::string> l_vOut;
    if (l_iAction < 0 || l_iAction >= (int)m_vActions.size()) return l_vOut;
    for (const std::string& l_strK : m_vActions[(size_t)l_iAction].m_vKeys) if (f_IsPad(l_strK) == l_bPad) l_vOut.push_back(l_strK);
    return l_vOut;
}

bool cControls::f_Meet(eControlPlace l_eA, eControlPlace l_eB) {
    if (l_eA == eControlPlace::Menu || l_eB == eControlPlace::Menu) return false;
    return l_eA == l_eB || l_eA == eControlPlace::Always || l_eB == eControlPlace::Always;
}

bool cControls::f_FreeFor(int l_iAction, const std::string& l_strKey) const {
    for (size_t l_nI = 0; l_nI < m_vActions.size(); l_nI++)
        if ((int)l_nI != l_iAction && f_Meet(m_vActions[l_nI].m_ePlace, m_vActions[(size_t)l_iAction].m_ePlace) && f_Has(m_vActions[l_nI].m_vKeys, l_strKey)) return false;
    return true;
}

// The key takes the place of the action's own keys of its kind (the fixed ones stay)
sControlBound cControls::f_Bind(int l_iAction, const std::string& l_strKey) {
    if (l_iAction < 0 || l_iAction >= (int)m_vActions.size() || !f_Known(l_strKey)) return {eControlBind::Unknown, -1};
    if (f_IsFixed(l_strKey)) return {eControlBind::Fixed, -1};
    sControlAction& l_oA = m_vActions[(size_t)l_iAction];
    const bool l_bPad = f_IsPad(l_strKey);
    std::string l_strOld;   // what it had: the other action may take it
    std::vector<std::string> l_vKept;
    for (const std::string& l_strK : l_oA.m_vKeys) {
        if (f_IsPad(l_strK) != l_bPad || f_IsFixed(l_strK)) l_vKept.push_back(l_strK);
        else if (l_strOld.empty() && l_strK != l_strKey) l_strOld = l_strK;
    }
    l_vKept.push_back(l_strKey);
    l_oA.m_vKeys = l_vKept;
    sControlBound l_oDone;
    for (size_t l_nI = 0; l_nI < m_vActions.size(); l_nI++) {
        sControlAction& l_oB = m_vActions[l_nI];
        if ((int)l_nI == l_iAction || !f_Meet(l_oB.m_ePlace, l_oA.m_ePlace) || !f_Has(l_oB.m_vKeys, l_strKey)) continue;
        l_oB.m_vKeys.erase(std::remove(l_oB.m_vKeys.begin(), l_oB.m_vKeys.end(), l_strKey), l_oB.m_vKeys.end());
        if (f_KeysOf((int)l_nI, l_bPad).empty() && !l_strOld.empty() && f_FreeFor((int)l_nI, l_strOld)) l_oB.m_vKeys.push_back(l_strOld);
        l_oDone = {eControlBind::Swapped, (int)l_nI};
    }
    m_iRevision++;
    return l_oDone;
}

}  // namespace toms
