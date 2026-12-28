// owned_gear.h -- the weapons, armor and talents the player owns and wears, as an object of its own (the owner,
// 2026-12-07: "game_inventory.cpp ... should have its own class"; docs/project/12 §8).
//
// Made once with the game; the save gives it what is owned and worn (f_Owned, f_Equipped). The gear's definitions
// (data/equipment.json) are handed in with each call.
#pragma once

#include "equipment_system.h"   // toms::sEquippedSet, toms::sEquipmentDefinition

#include <map>
#include <string>
#include <vector>

namespace toms {

class cOwnedGear {
public:
    using tDefs = std::map<std::string, sEquipmentDefinition>;

    std::vector<std::string>& f_Owned() { return m_vOwned; }      // in the order they were got
    const std::vector<std::string>& f_Owned() const { return m_vOwned; }
    sEquippedSet& f_Equipped() { return m_oEquipped; }
    const sEquippedSet& f_Equipped() const { return m_oEquipped; }

    // Owned from now (bought, forged, found). True: new (the menu's "new" mark). An unknown id is not owned.
    bool f_Own(const std::string& l_strId, const tDefs& l_mapDefs);
    // Worn in its slot. False: no such gear.
    bool f_Equip(const std::string& l_strId, const tDefs& l_mapDefs);
    // The worn weapon's key in weapon_play.json ("unarmed" for none)
    std::string f_WeaponKey() const;
    // What the worn gear adds to an attribute (its "stats")
    int f_AttrBonus(const std::string& l_strAttr, const tDefs& l_mapDefs) const { return f_AttrBonusWith(m_oEquipped.m_strWeaponId, l_strAttr, l_mapDefs); }
    int f_AttrBonusWith(const std::string& l_strWeapon, const std::string& l_strAttr, const tDefs& l_mapDefs) const;   // ...were that weapon in hand

private:
    std::vector<std::string> m_vOwned;
    sEquippedSet m_oEquipped;
};

}  // namespace toms
