// owned_gear.cpp -- the gear the player owns and wears (owned_gear.h)
#include "owned_gear.h"

#include "field_keys.h"   // toms::field::g_pszUnarmed

#include <algorithm>

namespace toms {

bool cOwnedGear::f_Own(const std::string& l_strId, const tDefs& l_mapDefs) {
    if (l_mapDefs.find(l_strId) == l_mapDefs.end()) return false;
    if (std::find(m_vOwned.begin(), m_vOwned.end(), l_strId) != m_vOwned.end()) return false;
    m_vOwned.push_back(l_strId);
    return true;
}

bool cOwnedGear::f_Equip(const std::string& l_strId, const tDefs& l_mapDefs) {
    const auto l_itIt = l_mapDefs.find(l_strId);
    if (l_itIt == l_mapDefs.end()) return false;
    switch (l_itIt->second.m_eSlot) {
        case eEquipmentSlot::Weapon: m_oEquipped.m_strWeaponId = l_strId; break;
        case eEquipmentSlot::Armor:  m_oEquipped.m_strArmorId  = l_strId; break;
        case eEquipmentSlot::Talent: m_oEquipped.m_strTalentId = l_strId; break;
    }
    return true;
}

std::string cOwnedGear::f_WeaponKey() const {
    return m_oEquipped.m_strWeaponId.empty() ? std::string(field::g_pszUnarmed) : m_oEquipped.m_strWeaponId;
}

int cOwnedGear::f_AttrBonusWith(const std::string& l_strWeapon, const std::string& l_strAttr, const tDefs& l_mapDefs) const {
    int l_iV = 0;
    for (const std::string& l_strG : {l_strWeapon, m_oEquipped.m_strArmorId, m_oEquipped.m_strTalentId}) {
        const auto l_itE = l_mapDefs.find(l_strG);
        if (l_itE == l_mapDefs.end()) continue;
        const auto l_itS = l_itE->second.m_mapStats.find(l_strAttr);
        if (l_itS != l_itE->second.m_mapStats.end()) l_iV += l_itS->second;
    }
    return l_iV;
}

}  // namespace toms
