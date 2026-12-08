// hero_progress.cpp -- see hero_progress.h.
#include "hero_progress.h"
#include "res_keys.h"
#include "text_keys.h"     // toms::<GROUP>_TEXT: every line of text by its key
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_internal.h"

// ---- from game_inventory.cpp
using namespace toms::game_detail;

// ---------- items: what one does to the player ----------

// ---------- levels and attributes (toms::cPlayerStats) ----------

// ---------- weapons and gear (toms::cWeaponLevels, toms::cOwnedGear) ----------

void toms::cHeroProgress::f_GainExp(int l_iExp) {
    const toms::sLevelGains l_oG = m_oStats.f_GainExp(l_iExp, m_oPl.m_iExp, m_oPl.m_iLv, m_oPl.m_mapAttrs);
    m_oPl.m_iAtk += l_oG.m_iAtk;
    m_oPl.m_iDef += l_oG.m_iDef;
    m_oPl.m_iMaxhp += l_oG.m_iMaxhp;
    m_oPl.m_iAttrPoints += l_oG.m_iPoints;   // placed on the Status tab
    if (l_oG.m_iLevels > 0) m_oBus.f_Publish(toms::sNotify{m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszLevelup) + std::to_string(m_oPl.m_iLv)});
}

// An attribute now: the player's own, the worn gear's, the equipped weapon's level (docs/gameplay/07 phase 1)
int toms::cHeroProgress::f_AttrValue(const std::string& l_strId) const {
    const auto l_itIt = m_oPl.m_mapAttrs.find(l_strId);
    int l_iV = (l_itIt == m_oPl.m_mapAttrs.end() ? 0 : l_itIt->second) + m_oGear.f_AttrBonus(l_strId, m_oData.m_mapEquipmentDefs);
    const std::string l_strKey = m_oGear.f_WeaponKey();
    const auto& l_mapLvStats = toms::f_WeaponLevelEntry(m_oTuning.m_oWeaponPlay.f_Get(l_strKey), m_oWeaponLevels.f_Level(l_strKey)).m_mapStats;
    if (auto l_itS = l_mapLvStats.find(l_strId); l_itS != l_mapLvStats.end()) l_iV += l_itS->second;
    return l_iV;
}

float toms::cHeroProgress::f_AttrEffect(const std::string& l_strStat) const {
    return m_oStats.f_Effect(l_strStat, [this](const std::string& l_strId) { return f_AttrValue(l_strId); });
}

toms::sPowerBarParams toms::cHeroProgress::f_AttackBarParams() const {
    toms::sPowerBarParams l_oBar = toms::f_EffectiveAttackBar(m_oGear.f_Equipped(), m_oData.m_mapEquipmentDefs);
    l_oBar.m_fGreenHalf = std::max(1.0f, std::min(l_oBar.m_fBlueOuter - 1.0f, l_oBar.m_fGreenHalf + f_AttrEffect("hitZone")));   // DEX
    return l_oBar;
}

int toms::cHeroProgress::f_BarCooldownMs() const {
    return std::max(200, m_oTuning.m_iBarCooldownMs + (int)std::lround(f_AttrEffect("cooldownMs")));   // AGI (per is negative)
}

void toms::cHeroProgress::f_AddWeaponExp(const std::string& l_strKey, int l_iGain) {
    m_oWeaponLevels.f_AddExp(l_strKey, m_oTuning.m_oWeaponPlay.f_Get(l_strKey), l_iGain, m_oData.m_oUpgrade.m_bKeepExtraExp);
}

float toms::cHeroProgress::f_ComboCharge() const {
    const int l_iFull = std::max(1, m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).m_iChargeMs);
    return std::min(1.0f, float(m_oCs.m_iChargeMs) / float(l_iFull));
}

void toms::cHeroProgress::f_OwnGear(const std::string& l_strId, bool l_bEquip) {
    if (m_oData.m_mapEquipmentDefs.find(l_strId) == m_oData.m_mapEquipmentDefs.end()) return;
    if (m_oGear.f_Own(l_strId, m_oData.m_mapEquipmentDefs)) m_oMenuState.m_bNewsGear = true;
    if (l_bEquip) f_EquipGear(l_strId);
}

void toms::cHeroProgress::f_EquipGear(const std::string& l_strId) {
    if (m_oGear.f_Equip(l_strId, m_oData.m_mapEquipmentDefs)) m_oBus.f_Publish(toms::sProgressChanged{});
}
