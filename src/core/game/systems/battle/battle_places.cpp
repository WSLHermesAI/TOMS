// battle_places.cpp -- see battle_places.h.
#include "battle_places.h"

#include "field_keys.h"   // toms::field: every data field by its constant
#include "real_look.h"

#include <algorithm>

namespace {
const nlohmann::json* f_ById(const std::vector<nlohmann::json>& l_vRows, const std::string& l_strId) {
    if (l_strId.empty()) return nullptr;
    for (const nlohmann::json& l_jR : l_vRows) if (l_jR.value(toms::field::g_pszId, std::string()) == l_strId) return &l_jR;
    return nullptr;
}
}  // namespace

void toms::cBattlePlaces::f_SetRows(const nlohmann::json& l_jRows) {
    m_vRows = f_Whole(l_jRows, false);
    m_vRealRows = f_Whole(l_jRows, true);
}

std::vector<nlohmann::json> toms::cBattlePlaces::f_Whole(const nlohmann::json& l_jRows, bool l_bReal) {
    std::vector<nlohmann::json> l_vOut;
    if (!l_jRows.is_array()) return l_vOut;
    for (const nlohmann::json& l_jR : l_jRows) {   // (a base comes before the rows made from it)
        if (!l_jR.is_object()) continue;
        const nlohmann::json l_jOwn = f_RealRow(l_jR, l_bReal);
        nlohmann::json l_jFull = l_jOwn;
        if (const nlohmann::json* l_pBase = f_ById(l_vOut, l_jR.value(field::g_pszBase, std::string()))) {
            l_jFull = *l_pBase;
            for (const char* l_pszWhere : {field::g_pszLooks, field::g_pszFrom, field::g_pszTo}) l_jFull.erase(l_pszWhere);   // where the base is used is its own
            l_jFull.merge_patch(l_jOwn);
        }
        const auto l_oItMore = l_jFull.find(field::g_pszMoreProps);
        if (l_oItMore != l_jFull.end()) {
            nlohmann::json l_jProps = l_jFull.value(field::g_pszProps, nlohmann::json::array());
            for (const nlohmann::json& l_jP : *l_oItMore) l_jProps.push_back(l_jP);
            l_jFull.erase(field::g_pszMoreProps);
            l_jFull[field::g_pszProps] = std::move(l_jProps);
        }
        l_vOut.push_back(std::move(l_jFull));
    }
    return l_vOut;
}

const nlohmann::json* toms::cBattlePlaces::f_Pick(const std::string& l_strLook, int l_iFloor, const std::string& l_strOwn) const {
    const std::vector<nlohmann::json>& l_vRows = m_fnReal && m_fnReal() ? m_vRealRows : m_vRows;
    if (const nlohmann::json* l_pOwn = f_ById(l_vRows, l_strOwn)) return l_pOwn;
    for (const nlohmann::json& l_jR : l_vRows) {
        const auto l_oItLooks = l_jR.find(field::g_pszLooks);
        if (!l_strLook.empty() && l_oItLooks != l_jR.end() && std::find(l_oItLooks->begin(), l_oItLooks->end(), l_strLook) != l_oItLooks->end()) return &l_jR;
    }
    for (const nlohmann::json& l_jR : l_vRows)
        if (l_jR.contains(field::g_pszFrom) && l_iFloor >= l_jR.value(field::g_pszFrom, 1) && l_iFloor <= l_jR.value(field::g_pszTo, 9999)) return &l_jR;
    return nullptr;
}
