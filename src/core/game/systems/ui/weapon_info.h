// weapon_info.h -- a weapon's details, the popup of the player menu's "Info" button (the owner, 2026-12-27: "it should have
// a info button, while click it should show weapon detail"; docs/gameplay/30 §1c): what it does, what its next level needs
// and what of that the hero has, its ultimates and abilities, and the magic that hits every monster.
//
// Made once with the tables it reads; each build is given the weapon and the hero's numbers (sFrame). It changes nothing.
#pragma once

#include <string>
#include <vector>

namespace toms {

class cItemBook;
class cPlayerStats;
class cLocale;
class cMagicBook;
struct sActiveDefinition;
struct sEquipmentDefinition;
struct sSpecialMove;
struct sUiWeaponInfo;
struct sWeaponPlay;
struct sWeaponUpgradeRules;

class cWeaponInfo {
public:
    struct sFrame {
        std::string m_strId;                               // the weapon
        const sEquipmentDefinition* m_pDef = nullptr;      // its attack and power bar
        const sWeaponPlay* m_pPlay = nullptr;              // how it is played, its levels
        int m_iLevel = 1, m_iExp = 0;                      // the weapon's
        int m_iHeroLevel = 1, m_iGold = 0;
        const std::vector<std::string>* m_pInventory = nullptr;   // the materials are in it
        bool m_bSmith = false;                             // the blacksmith is rescued
        std::vector<const sSpecialMove*> m_vMoves;         // its ultimates (skill_picker.h: as the battle lists them)
        const cPlayerStats* m_pStats = nullptr;            // the attributes and their guide
        std::vector<const sActiveDefinition*> m_vActives;  // the abilities it gives while worn
    };

    cWeaponInfo(const cLocale& l_oLocale, const cItemBook& l_oItems, const sWeaponUpgradeRules& l_oRules, const cMagicBook& l_oMagic)
        : m_oLocale(l_oLocale), m_oItems(l_oItems), m_oRules(l_oRules), m_oMagic(l_oMagic) {}

    void f_Build(const sFrame& l_oF, sUiWeaponInfo& l_oOut) const;   // (its icon and m_iScroll are the caller's)

private:
    void f_Stats(const sFrame& l_oF, sUiWeaponInfo& l_oOut) const;
    void f_Next(const sFrame& l_oF, sUiWeaponInfo& l_oOut) const;     // the next level: each need, have / asked
    void f_Skills(const sFrame& l_oF, sUiWeaponInfo& l_oOut) const;
    void f_Attributes(const sFrame& l_oF, sUiWeaponInfo& l_oOut) const;   // which attributes help it, the best first
    void f_Magic(const sFrame& l_oF, sUiWeaponInfo& l_oOut) const;    // the spells that hit every monster

    const cLocale& m_oLocale;
    const cItemBook& m_oItems;
    const sWeaponUpgradeRules& m_oRules;
    const cMagicBook& m_oMagic;
};

}  // namespace toms
