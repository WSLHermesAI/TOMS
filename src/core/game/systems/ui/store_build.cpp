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
    if (l_jB.contains(toms::field::g_pszNeeds) && l_jB[toms::field::g_pszNeeds].is_array())
        for (const nlohmann::json& l_jN : l_jB[toms::field::g_pszNeeds]) {
            if (!l_jN.is_object() || l_jN.value(toms::field::g_pszItem, std::string()).empty()) continue;
            l_oB.m_vNeeds.push_back({l_jN.value(toms::field::g_pszItem, std::string()), std::max(1, l_jN.value(toms::field::g_pszCount, 1)),
                                     l_jN.value(toms::field::g_pszMonster, std::string()), l_jN.value(toms::field::g_pszFloor, std::string())});
        }
    if (l_jB.contains(toms::field::g_pszOwnedGives) && l_jB[toms::field::g_pszOwnedGives].is_array())
        for (const nlohmann::json& l_jG : l_jB[toms::field::g_pszOwnedGives]) {
            const std::string l_strItem = l_jG.is_object() ? l_jG.value(toms::field::g_pszItem, std::string()) : std::string();
            if (!l_strItem.empty()) l_oB.m_vOwnedGives.push_back({l_strItem, std::max(1, l_jG.value(toms::field::g_pszCount, 1))});
        }
    return l_oB;
}

std::vector<toms::sStoreBuildMissing> toms::f_StoreBuildMissing(const sStoreBuild& l_oB, const std::vector<std::string>& l_vInv) {
    std::vector<sStoreBuildMissing> l_vOut;
    if (!l_oB.f_On()) return l_vOut;
    auto l_fnHave = [&](const std::string& l_strItem) { return (int)std::count(l_vInv.begin(), l_vInv.end(), l_strItem); };
    if (l_fnHave(l_oB.m_strMaterial) < 1) l_vOut.push_back({{l_oB.m_strMaterial, 1, l_oB.m_strMonster, l_oB.m_strFloor}, 0});
    for (const sStoreBuildNeed& l_oN : l_oB.m_vNeeds) {
        const int l_iHave = l_fnHave(l_oN.m_strItem);
        if (l_iHave < l_oN.m_iCount) l_vOut.push_back({l_oN, l_iHave});
    }
    return l_vOut;
}

bool toms::f_StoreBuildLocked(const sStoreBuild& l_oB, bool l_bOwned, const std::vector<std::string>& l_vInv) {
    return l_oB.f_On() && !l_bOwned && !f_StoreBuildMissing(l_oB, l_vInv).empty();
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
    if (!f_StoreBuildMissing(l_oB, l_vInv).empty()) return false;
    auto l_fnTake = [&](const std::string& l_strItem, int l_iN) {
        for (int l_iI = 0; l_iI < l_iN; l_iI++) l_vInv.erase(std::find(l_vInv.begin(), l_vInv.end(), l_strItem));
    };
    l_fnTake(l_oB.m_strMaterial, 1);
    for (const sStoreBuildNeed& l_oN : l_oB.m_vNeeds) l_fnTake(l_oN.m_strItem, l_oN.m_iCount);
    return true;
}
