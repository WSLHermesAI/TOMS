// foe_traits.cpp -- see foe_traits.h.
#include "foe_traits.h"

#include "field_keys.h"
#include "text_keys.h"
#include "trait_names.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <string>

namespace toms {

namespace {
struct sTraitRow { uint32_t m_uBit; const char* m_pszId; sTraitText m_oText; };
const sTraitRow g_arrTraits[] = {
    {eTRAIT_SHELL, foe_trait::g_pszShell, {BATTLE_TEXT::g_pszTraitShell, BATTLE_TEXT::g_pszTraitShellTip}},
    {eTRAIT_THORNS, foe_trait::g_pszThorns, {BATTLE_TEXT::g_pszTraitThorns, BATTLE_TEXT::g_pszTraitThornsTip}},
    {eTRAIT_REGEN, foe_trait::g_pszRegen, {BATTLE_TEXT::g_pszTraitRegen, BATTLE_TEXT::g_pszTraitRegenTip}},
    {eTRAIT_RAGE, foe_trait::g_pszRage, {BATTLE_TEXT::g_pszTraitRage, BATTLE_TEXT::g_pszTraitRageTip}},
    {eTRAIT_DRAIN, foe_trait::g_pszDrain, {BATTLE_TEXT::g_pszTraitDrain, BATTLE_TEXT::g_pszTraitDrainTip}},
};

int f_Back(int l_iHp, int l_iMaxHp, float l_fHeal) {   // healed, never over its whole HP; the fallen stay down
    if (l_iHp <= 0 || l_iHp >= l_iMaxHp || l_fHeal <= 0.0f) return 0;
    return std::min(l_iMaxHp - l_iHp, std::max(1, (int)std::lround(l_fHeal)));
}
}  // namespace

sTraitRules f_TraitRulesFromJson(const nlohmann::json& l_jTraits) {
    sTraitRules l_oR;
    if (!l_jTraits.is_object()) return l_oR;
    const auto l_fnNumber = [&l_jTraits](const char* l_pszTrait, const char* l_pszField, float l_fElse) {
        const auto l_it = l_jTraits.find(l_pszTrait);
        return l_it != l_jTraits.end() && l_it->is_object() ? std::max(0.0f, l_it->value(l_pszField, l_fElse)) : l_fElse;
    };
    l_oR.m_fThorns = l_fnNumber(foe_trait::g_pszThorns, field::g_pszShare, l_oR.m_fThorns);
    l_oR.m_fRegen = l_fnNumber(foe_trait::g_pszRegen, field::g_pszShare, l_oR.m_fRegen);
    l_oR.m_fRageBelow = l_fnNumber(foe_trait::g_pszRage, field::g_pszBelow, l_oR.m_fRageBelow);
    l_oR.m_fRageAtk = std::max(1.0f, l_fnNumber(foe_trait::g_pszRage, field::g_pszAtk, l_oR.m_fRageAtk));
    l_oR.m_fShell = std::min(1.0f, l_fnNumber(foe_trait::g_pszShell, field::g_pszDamage, l_oR.m_fShell));
    l_oR.m_fDrain = l_fnNumber(foe_trait::g_pszDrain, field::g_pszShare, l_oR.m_fDrain);
    return l_oR;
}

uint32_t f_TraitsFromJson(const nlohmann::json& l_jNames) {
    uint32_t l_uOut = 0u;
    if (!l_jNames.is_array()) return l_uOut;
    for (const nlohmann::json& l_jN : l_jNames) {
        const std::string l_strN = l_jN.is_string() ? l_jN.get<std::string>() : std::string();
        const auto l_pRow = std::find_if(std::begin(g_arrTraits), std::end(g_arrTraits), [&l_strN](const sTraitRow& l_oR) { return l_strN == l_oR.m_pszId; });
        if (l_pRow != std::end(g_arrTraits)) l_uOut |= l_pRow->m_uBit;
        else std::fprintf(stderr, "[battle] enemies.json traits: no such special '%s'\n", l_strN.c_str());
    }
    return l_uOut;
}

std::vector<sTraitText> f_TraitTexts(uint32_t l_uTraits) {
    std::vector<sTraitText> l_vOut;
    for (const sTraitRow& l_oR : g_arrTraits) if (l_uTraits & l_oR.m_uBit) l_vOut.push_back(l_oR.m_oText);
    return l_vOut;
}

float sWeaponResist::f_Of(const std::string& l_strKind) const {
    return l_strKind == weapon_kind::g_pszMelee ? m_fMelee : l_strKind == weapon_kind::g_pszRanged ? m_fRanged : l_strKind == weapon_kind::g_pszMagic ? m_fMagic : 1.0f;
}

int sWeaponResist::f_Hit(const std::string& l_strKind, int l_iDmg) const {
    return l_iDmg <= 0 ? l_iDmg : std::max(1, (int)std::lround((float)l_iDmg * f_Of(l_strKind)));
}

sWeaponResist f_WeaponResistFromJson(const nlohmann::json& l_jResist) {
    sWeaponResist l_oR;
    if (!l_jResist.is_object()) return l_oR;
    l_oR.m_fMelee = std::max(0.0f, l_jResist.value(weapon_kind::g_pszMelee, 1.0f));
    l_oR.m_fRanged = std::max(0.0f, l_jResist.value(weapon_kind::g_pszRanged, 1.0f));
    l_oR.m_fMagic = std::max(0.0f, l_jResist.value(weapon_kind::g_pszMagic, 1.0f));
    return l_oR;
}

std::vector<const char*> f_ResistMarks(const sWeaponResist& l_oR) {
    std::vector<const char*> l_vOut;
    if (l_oR.m_fMelee < 1.0f) l_vOut.push_back(BATTLE_TEXT::g_pszResistMelee);
    if (l_oR.m_fRanged < 1.0f) l_vOut.push_back(BATTLE_TEXT::g_pszResistRanged);
    if (l_oR.m_fMagic < 1.0f) l_vOut.push_back(BATTLE_TEXT::g_pszResistMagic);
    if (l_oR.m_fMelee > 1.0f) l_vOut.push_back(BATTLE_TEXT::g_pszWeakMelee);
    if (l_oR.m_fRanged > 1.0f) l_vOut.push_back(BATTLE_TEXT::g_pszWeakRanged);
    if (l_oR.m_fMagic > 1.0f) l_vOut.push_back(BATTLE_TEXT::g_pszWeakMagic);
    return l_vOut;
}

int cFoeTraits::f_Prick(uint32_t l_uTraits, int l_iItsBlow, int l_iHeroHp) const {
    if (!(l_uTraits & eTRAIT_THORNS) || l_iItsBlow <= 0) return 0;
    return std::min(std::max(0, l_iHeroHp - 1), std::max(1, (int)std::lround((float)l_iItsBlow * m_oRules.m_fThorns)));
}

int cFoeTraits::f_Regen(uint32_t l_uTraits, int l_iHp, int l_iMaxHp, bool l_bPoisoned) const {
    return (l_uTraits & eTRAIT_REGEN) && !l_bPoisoned ? f_Back(l_iHp, l_iMaxHp, (float)l_iMaxHp * m_oRules.m_fRegen) : 0;
}

bool cFoeTraits::f_Rages(uint32_t l_uTraits, int l_iHp, int l_iMaxHp) const {
    return (l_uTraits & eTRAIT_RAGE) && l_iHp > 0 && (float)l_iHp <= (float)l_iMaxHp * m_oRules.m_fRageBelow;
}

int cFoeTraits::f_OnShell(uint32_t l_uTraits, bool l_bCracked, int l_iDmg) const {
    if (!(l_uTraits & eTRAIT_SHELL) || l_bCracked || l_iDmg <= 0) return l_iDmg;
    return std::max(1, (int)std::lround((float)l_iDmg * m_oRules.m_fShell));
}

int cFoeTraits::f_Drain(uint32_t l_uTraits, int l_iHp, int l_iMaxHp, int l_iDone) const {
    return (l_uTraits & eTRAIT_DRAIN) && l_iDone > 0 ? f_Back(l_iHp, l_iMaxHp, (float)l_iDone * m_oRules.m_fDrain) : 0;
}

}  // namespace toms
