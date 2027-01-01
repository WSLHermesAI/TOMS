// real_look.cpp -- see real_look.h.
#include "real_look.h"

#include "field_keys.h"   // toms::field: every data field by its constant
#include "names/real_names.h"
#include "wall_growth.h"

#include <utility>

namespace toms {

nlohmann::json f_RealRow(nlohmann::json l_jRow, bool l_bOn) {
    const auto l_itR = l_jRow.is_object() ? l_jRow.find(field::g_pszReal) : l_jRow.end();
    if (!l_jRow.is_object() || l_itR == l_jRow.end()) return l_jRow;
    const nlohmann::json l_jReal = *l_itR;
    l_jRow.erase(l_itR);
    if (l_bOn && l_jReal.is_object()) l_jRow.merge_patch(l_jReal);
    return l_jRow;
}

void f_RealScenery(nlohmann::json& l_jRow, nlohmann::json& l_jFloor, nlohmann::json& l_jProps, const std::vector<glm::ivec2>& l_vBare) {
    const auto l_fnTake = [&](const char* l_pszKey) {
        const auto l_itV = l_jRow.find(l_pszKey);
        if (l_itV == l_jRow.end()) return nlohmann::json();
        nlohmann::json l_jV = std::move(*l_itV);
        l_jRow.erase(l_itV);
        return l_jV;
    };
    const nlohmann::json l_jRelief = l_fnTake(field::g_pszRelief), l_jKit = l_fnTake(field::g_pszKit), l_jSea = l_fnTake(field::g_pszSeaLook), l_jGrowth = l_fnTake(field::g_pszGrowth);
    if (l_jRelief.is_object() && l_jFloor.contains(field::g_pszRelief)) l_jFloor[field::g_pszRelief].merge_patch(l_jRelief);
    for (nlohmann::json& l_jP : l_jProps) {
        if (l_jKit.is_string() && l_jP.contains(field::g_pszScatter)) l_jP[field::g_pszModel] = l_jKit;
        if (l_jSea.is_object() && l_jP.contains(field::g_pszSea)) l_jP[field::g_pszSea][field::g_pszLiquid].merge_patch(l_jSea);
    }
    const nlohmann::json l_jGrown = l_jKit.is_string() ? f_GrowOnWalls(l_jGrowth, l_jFloor, l_vBare) : nlohmann::json();
    if (!l_jGrown.empty()) l_jProps.push_back({{field::g_pszModel, l_jKit}, {field::g_pszScatter, l_jGrown}});
}

}  // namespace toms
