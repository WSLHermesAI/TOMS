// store_build.cpp -- see store_build.h.
#include "store_build.h"

#include "field_keys.h"

#include <json.hpp>

#include <algorithm>

toms::sStoreBuild toms::f_StoreBuildFromJson(const nlohmann::json& l_jEntry) {
    sStoreBuild l_oB;
    if (!l_jEntry.is_object() || !l_jEntry.contains(toms::field::g_pszBuild) || !l_jEntry[toms::field::g_pszBuild].is_object()) return l_oB;
    const nlohmann::json& l_jB = l_jEntry[toms::field::g_pszBuild];
    l_oB.m_strMaterial = l_jB.value(toms::field::g_pszMaterial, std::string());
    l_oB.m_strMonster = l_jB.value(toms::field::g_pszMonster, std::string());
    l_oB.m_strFloor = l_jB.value(toms::field::g_pszFloor, std::string());
    if (l_jB.contains(toms::field::g_pszOwnedGives) && l_jB[toms::field::g_pszOwnedGives].is_array())
        for (const nlohmann::json& l_jG : l_jB[toms::field::g_pszOwnedGives]) {
            const std::string l_strItem = l_jG.is_object() ? l_jG.value(toms::field::g_pszItem, std::string()) : std::string();
            if (!l_strItem.empty()) l_oB.m_vOwnedGives.push_back({l_strItem, std::max(1, l_jG.value(toms::field::g_pszCount, 1))});
        }
    return l_oB;
}

bool toms::f_StoreBuildLocked(const sStoreBuild& l_oB, bool l_bOwned, const std::vector<std::string>& l_vInv) {
    return l_oB.f_On() && !l_bOwned && std::find(l_vInv.begin(), l_vInv.end(), l_oB.m_strMaterial) == l_vInv.end();
}

std::vector<std::string> toms::f_StoreBuildReward(const sStoreBuild& l_oB, bool l_bOwned, const std::vector<std::string>& l_vInv) {
    std::vector<std::string> l_vOut;
    if (!l_oB.f_On()) return l_vOut;
    if (l_bOwned) {
        for (const auto& [l_strItem, l_iN] : l_oB.m_vOwnedGives) l_vOut.insert(l_vOut.end(), (size_t)l_iN, l_strItem);
    } else if (std::find(l_vInv.begin(), l_vInv.end(), l_oB.m_strMaterial) == l_vInv.end()) {
        l_vOut.push_back(l_oB.m_strMaterial);
    }
    return l_vOut;
}

bool toms::f_StoreBuildUseMaterial(const sStoreBuild& l_oB, std::vector<std::string>& l_vInv) {
    if (!l_oB.f_On()) return true;
    const auto l_it = std::find(l_vInv.begin(), l_vInv.end(), l_oB.m_strMaterial);
    if (l_it == l_vInv.end()) return false;
    l_vInv.erase(l_it);
    return true;
}
