// chest_book.cpp -- see chest_book.h.
#include "chest_book.h"

#include "field_keys.h"
#include "game_names.h"

#include <json.hpp>

#include <algorithm>
#include <cctype>
#include <cstdio>

namespace {
std::vector<toms::sChestItem> f_ItemsOf(const nlohmann::json& l_jItems) {
    std::vector<toms::sChestItem> l_vOut;
    if (l_jItems.is_array())
        for (const auto& l_jI : l_jItems) {
            if (!l_jI.is_object() || l_jI.value(toms::field::g_pszItem, std::string()).empty()) continue;
            l_vOut.push_back({l_jI.value(toms::field::g_pszItem, std::string()), std::max(1, l_jI.value(toms::field::g_pszCount, 1))});
        }
    return l_vOut;
}
}  // namespace

void toms::cChestBook::f_Load(const nlohmann::json& l_jJ) {
    m_mapChests.clear();
    m_vLevels.clear();
    m_strSound.clear();
    if (!l_jJ.is_object()) return;
    const nlohmann::json l_jLevels = l_jJ.value(toms::field::g_pszLevels, nlohmann::json::array());
    if (l_jLevels.is_array())
        for (const auto& l_jL : l_jLevels) {
            if (!l_jL.is_object()) continue;
            sChestLevel l_oL;
            l_oL.m_iLevel = l_jL.value(toms::field::g_pszLevel, 0);
            l_oL.m_strNameKey = l_jL.value(toms::field::g_pszName, std::string());
            l_oL.m_strKey = l_jL.value(toms::field::g_pszKey, std::string());
            l_oL.m_vItems = f_ItemsOf(l_jL.value(toms::field::g_pszItems, nlohmann::json()));
            const nlohmann::json l_jCol = l_jL.value(toms::field::g_pszColor, nlohmann::json());
            if (l_jCol.is_array() && l_jCol.size() >= 3)
                for (int l_iI = 0; l_iI < 3; ++l_iI) if (l_jCol[(size_t)l_iI].is_number()) l_oL.m_arrColor[l_iI] = l_jCol[(size_t)l_iI].get<float>();
            if (l_oL.m_iLevel > 0) m_vLevels.push_back(l_oL);
        }
    m_iGoldPerFloor = std::max(0, l_jJ.value(toms::field::g_pszGoldPerFloor, 100));
    m_strSound = l_jJ.value(toms::field::g_pszSound, std::string());
    const nlohmann::json l_jList = l_jJ.value(toms::field::g_pszChests, nlohmann::json::object());
    if (!l_jList.is_object()) return;
    for (const auto& [l_strId, l_jC] : l_jList.items()) {
        if (!l_jC.is_object()) continue;   // a "_comment"
        sChestDef l_oC;
        l_oC.m_strFloor = l_jC.value(toms::field::g_pszFloor, std::string());
        if (f_Read(l_strId, l_jC, l_oC)) m_mapChests[l_strId] = l_oC;
    }
}

void toms::cChestBook::f_SetFloor(const std::string& l_strFloor, const nlohmann::json& l_jChests) {
    m_mapFloorChests.clear();
    if (!l_jChests.is_object()) return;
    for (const auto& [l_strId, l_jC] : l_jChests.items()) {
        if (!l_jC.is_object()) continue;
        sChestDef l_oC;
        l_oC.m_strFloor = l_strFloor;
        l_oC.m_bShown = true;
        if (f_Read(l_strId, l_jC, l_oC)) m_mapFloorChests[l_strId] = l_oC;
    }
}

bool toms::cChestBook::f_Read(const std::string& l_strId, const nlohmann::json& l_jC, sChestDef& l_oC) const {
    l_oC.m_strId = l_strId;
    const nlohmann::json l_jAt = l_jC.value(toms::field::g_pszAt, nlohmann::json());
    if (l_jAt.is_array() && l_jAt.size() == 2 && l_jAt[0].is_number_integer() && l_jAt[1].is_number_integer()) {
        l_oC.m_iX = l_jAt[0].get<int>();
        l_oC.m_iY = l_jAt[1].get<int>();
    }
    const nlohmann::json l_jKeys = l_jC.value(toms::field::g_pszKeys, nlohmann::json::array());
    if (l_jKeys.is_array())
        for (const auto& l_jK : l_jKeys) if (l_jK.is_string() && !l_jK.get<std::string>().empty()) l_oC.m_vKeys.push_back(l_jK.get<std::string>());
    l_oC.m_strSpot = l_jC.value(toms::field::g_pszSpot, std::string());
    l_oC.m_iLevel = l_jC.value(toms::field::g_pszLevel, 1);
    const bool l_bNoKey = l_oC.m_bShown && l_jC.contains(toms::field::g_pszKeys) && l_oC.m_vKeys.empty();   // it stands open to all
    if (const sChestLevel* l_pL = f_Level(l_oC.m_iLevel)) {
        if (!l_bNoKey && l_oC.m_vKeys.empty() && !l_pL->m_strKey.empty()) l_oC.m_vKeys.push_back(l_pL->m_strKey);
        l_oC.m_vItems = l_pL->m_vItems;
        l_oC.m_strNameKey = l_pL->m_strNameKey;
        for (int l_iI = 0; l_iI < 3; ++l_iI) l_oC.m_arrColor[l_iI] = l_pL->m_arrColor[l_iI];
    }
    l_oC.m_iGold = l_jC.contains(toms::field::g_pszGold) ? std::max(0, l_jC.value(toms::field::g_pszGold, 0)) : f_FloorNumber(l_oC.m_strFloor) * m_iGoldPerFloor;
    if (l_jC.contains(toms::field::g_pszItems)) l_oC.m_vItems = f_ItemsOf(l_jC[toms::field::g_pszItems]);
    if (l_oC.m_strFloor.empty() || l_oC.m_iX < 0 || l_oC.m_iY < 0 || (l_oC.m_vKeys.empty() && !l_bNoKey)) {
        std::fprintf(stderr, "[chests] %s: needs a floor, a tile and a key: left out\n", l_strId.c_str());
        return false;
    }
    return true;
}

const toms::sChestLevel* toms::cChestBook::f_Level(int l_iLevel) const {
    for (const sChestLevel& l_oL : m_vLevels) if (l_oL.m_iLevel == l_iLevel) return &l_oL;
    return nullptr;
}

const toms::sChestDef* toms::cChestBook::f_Find(const std::string& l_strId) const {
    if (const auto l_itF = m_mapFloorChests.find(l_strId); l_itF != m_mapFloorChests.end()) return &l_itF->second;
    auto l_it = m_mapChests.find(l_strId);
    return l_it == m_mapChests.end() ? nullptr : &l_it->second;
}

std::vector<const toms::sChestDef*> toms::cChestBook::f_OnFloor(const std::string& l_strFloor) const {
    std::vector<const sChestDef*> l_vOut;
    for (const auto& [l_strId, l_oC] : m_mapChests) if (l_oC.m_strFloor == l_strFloor) l_vOut.push_back(&l_oC);
    for (const auto& [l_strId, l_oC] : m_mapFloorChests) if (l_oC.m_strFloor == l_strFloor) l_vOut.push_back(&l_oC);
    return l_vOut;
}

std::string toms::cChestBook::f_KeyHeld(const sChestDef& l_oC, const std::vector<std::string>& l_vInv) {
    for (const std::string& l_strK : l_oC.m_vKeys)
        if (std::find(l_vInv.begin(), l_vInv.end(), l_strK) != l_vInv.end()) return l_strK;
    return std::string();
}

int toms::cChestBook::f_Region(int l_iX, int l_iY, int l_iW, int l_iH) {
    const int l_iCol = l_iW > 0 ? std::clamp(l_iX * 3 / l_iW, 0, 2) : 1;
    const int l_iRow = l_iH > 0 ? std::clamp(l_iY * 3 / l_iH, 0, 2) : 1;
    return l_iRow * 3 + l_iCol;
}

int toms::cChestBook::f_FloorNumber(const std::string& l_strFloor) {
    int l_iN = 0;
    bool l_bAny = false;
    for (char l_cC : l_strFloor) {
        if (std::isdigit((unsigned char)l_cC)) { l_iN = l_iN * 10 + (l_cC - '0'); l_bAny = true; }
        else if (l_bAny) break;
    }
    return l_iN;
}

std::string toms::cChestBook::f_RevealFlag(const std::string& l_strId) { return std::string(toms::key_prefix::g_pszChestRevealed) + l_strId; }
std::string toms::cChestBook::f_OpenedFlag(const std::string& l_strId) { return std::string(toms::key_prefix::g_pszChestOpened) + l_strId; }

std::string toms::cChestBook::f_Kind(const std::string& l_strId) { return std::string(toms::key_prefix::g_pszChest) + l_strId; }
