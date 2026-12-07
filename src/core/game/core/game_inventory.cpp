// game_inventory.cpp -- items, levels, attributes, weapon levels and gear: the game's side. Each is an object of its own
// (the owner, 2026-12-07; docs/project/12 §8), in systems/: toms::cItemBook (items.json, m_oItems), toms::cPlayerStats
// (stats.json and the Status tab's points, m_oStats), toms::cWeaponLevels (m_oWeaponLevels), toms::cOwnedGear (m_oGear).
// Here the game only hands them the player's numbers and answers: it applies what they work out to the player, plays
// the sounds, saves, and shows the notices. The screens that show them are the player menu's tabs (game_player_menu.cpp).
#include "res_keys.h"
#include "text_keys.h"     // toms::<GROUP>_TEXT: every line of text by its key
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_internal.h"

using namespace toms::game_detail;

// ---------- items: what one does to the player ----------

void cGame::f_ApplyStats(const std::string& l_strId, const nlohmann::json& l_jEff) {
    const toms::sStatChange l_oC = toms::cItemBook::f_StatChange(l_jEff, m_oStats.f_AttrIds());
    if (l_oC.m_bHasHp)    m_oPl.m_iHp = std::min(f_EffectiveMaxHp(), m_oPl.m_iHp + l_oC.m_iHp);
    if (l_oC.m_bHasMaxhp) { m_oPl.m_iMaxhp += l_oC.m_iMaxhp; m_oPl.m_iHp += l_oC.m_iMaxhp; }
    m_oPl.m_iAtk += l_oC.m_iAtk;
    m_oPl.m_iDef += l_oC.m_iDef;
    m_oPl.m_iGold += l_oC.m_iGold;
    m_oPl.m_iKeyYellow += l_oC.m_iKeyYellow;
    m_oPl.m_iKeyBlue   += l_oC.m_iKeyBlue;
    m_oPl.m_iKeyRed    += l_oC.m_iKeyRed;
    for (const auto& [l_strA, l_iN] : l_oC.m_mapAttrs) m_oPl.m_mapAttrs[l_strA] += l_iN;
    if (l_oC.m_bHasExp) f_GainExp(l_oC.m_iExp);
    if (l_oC.m_bWarp) {
        const std::string l_strDst = m_oItems.f_WarpTo(l_strId);
        if (!l_strDst.empty() && toms::f_VfsExists(f_PathFor(toms::pattern::g_pszStage, l_strDst))) f_LoadStage(l_strDst);
    }
}

void cGame::f_ApplyItem(const std::string& l_strId) {
    if (!m_oItems.f_Def(l_strId)) return;
    f_ApplyStats(l_strId, m_oItems.f_Stats(l_strId));
    m_oAudio.f_Play(toms::key::g_pszSfxGetItem);
}

void cGame::f_ReceiveItem(const std::string& l_strId) {
    if (!m_oItems.f_Def(l_strId)) { m_oPl.m_vInv.push_back(l_strId); return; }
    const std::string l_strType = m_oItems.f_Type(l_strId);
    if (l_strType == toms::item_type::g_pszKey || m_oItems.f_AutoUse(l_strId)) f_ApplyItem(l_strId);
    else if (f_IsGearType(l_strType)) { f_OwnGear(l_strId, false); m_oAudio.f_Play(toms::key::g_pszSfxGetItem); }
    else m_oPl.m_vInv.push_back(l_strId);
}

void cGame::f_DebugGive(const std::string& l_strId) {
    if (l_strId.rfind("gold:", 0) == 0) { m_oPl.m_iGold += std::atoi(l_strId.c_str() + 5); return; }
    if (l_strId.rfind("crystals:", 0) == 0) { m_oPl.m_iCrystals += std::max(0, std::atoi(l_strId.c_str() + 9)); return; }
    if (l_strId.rfind("exp:", 0) == 0) { f_GainExp(std::atoi(l_strId.c_str() + 4)); return; }
    if (l_strId.rfind("points:", 0) == 0) { m_oPl.m_iAttrPoints += std::max(0, std::atoi(l_strId.c_str() + 7)); return; }
    f_ReceiveItem(l_strId);
}

// ---------- levels and attributes (toms::cPlayerStats) ----------

void cGame::f_GainExp(int l_iExp) {
    const toms::sLevelGains l_oG = m_oStats.f_GainExp(l_iExp, m_oPl.m_iExp, m_oPl.m_iLv, m_oPl.m_mapAttrs);
    m_oPl.m_iAtk += l_oG.m_iAtk;
    m_oPl.m_iDef += l_oG.m_iDef;
    m_oPl.m_iMaxhp += l_oG.m_iMaxhp;
    m_oPl.m_iAttrPoints += l_oG.m_iPoints;   // placed on the Status tab
    if (l_oG.m_iLevels > 0) f_PushNotification(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszLevelup) + std::to_string(m_oPl.m_iLv));
}

void cGame::f_ResetAttrs() { m_oStats.f_ResetAttrs(m_oPl.m_mapAttrs, m_oPl.m_iLv); }

// An attribute now: the player's own, the worn gear's, the equipped weapon's level (docs/gameplay/07 phase 1)
int cGame::f_AttrValue(const std::string& l_strId) const {
    const auto l_itIt = m_oPl.m_mapAttrs.find(l_strId);
    int l_iV = (l_itIt == m_oPl.m_mapAttrs.end() ? 0 : l_itIt->second) + m_oGear.f_AttrBonus(l_strId, m_oData.m_mapEquipmentDefs);
    const std::string l_strKey = m_oGear.f_WeaponKey();
    const auto& l_mapLvStats = toms::f_WeaponLevelEntry(m_oTuning.m_oWeaponPlay.f_Get(l_strKey), m_oWeaponLevels.f_Level(l_strKey)).m_mapStats;
    if (auto l_itS = l_mapLvStats.find(l_strId); l_itS != l_mapLvStats.end()) l_iV += l_itS->second;
    return l_iV;
}

float cGame::f_AttrEffect(const std::string& l_strStat) const {
    return m_oStats.f_Effect(l_strStat, [this](const std::string& l_strId) { return f_AttrValue(l_strId); });
}

toms::sPowerBarParams cGame::f_AttackBarParams() const {
    toms::sPowerBarParams l_oBar = toms::f_EffectiveAttackBar(m_oGear.f_Equipped(), m_oData.m_mapEquipmentDefs);
    l_oBar.m_fGreenHalf = std::max(1.0f, std::min(l_oBar.m_fBlueOuter - 1.0f, l_oBar.m_fGreenHalf + f_AttrEffect("hitZone")));   // DEX
    return l_oBar;
}

int cGame::f_BarCooldownMs() const {
    return std::max(200, m_oTuning.m_iBarCooldownMs + (int)std::lround(f_AttrEffect("cooldownMs")));   // AGI (per is negative)
}

// The Status tab's points (the owner 2026-10-24): + and - only move points in a draft, which the screen shows; Confirm
// makes them the attributes and saves the run at once, Reset (or closing the menu) drops them.
void cGame::f_SpendAttrPoint(int l_iIndex) {
    m_oAudio.f_Play(m_oStats.f_Spend(l_iIndex, m_oPl.m_iAttrPoints) ? toms::key::g_pszSfxConfirmClick : toms::key::g_pszSfxDeny);
}

void cGame::f_UnspendAttrPoint(int l_iIndex) {
    if (l_iIndex < 0 || l_iIndex >= (int)m_oStats.f_Defs().size()) return;
    m_oAudio.f_Play(m_oStats.f_Unspend(l_iIndex) ? toms::key::g_pszSfxConfirmClick : toms::key::g_pszSfxDeny);
}

void cGame::f_ConfirmAttrPoints() {
    if (m_oStats.f_Confirm(m_oPl.m_mapAttrs, m_oPl.m_iAttrPoints) <= 0) { m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }
    f_MarkProgressDirty();
    f_SaveCurrentRun();   // kept now, not at the next autosave
    f_PushNotification(m_oLocale.f_Tr(toms::STATUS_TEXT::g_pszPointsSaved));
    m_oAudio.f_Play(toms::key::g_pszSfxGetItem);
}

void cGame::f_ResetAttrDraft() {
    if (m_oStats.f_ResetDraft()) m_oAudio.f_Play(toms::key::g_pszSfxCloseUi);
}

// ---------- weapons and gear (toms::cWeaponLevels, toms::cOwnedGear) ----------

void cGame::f_AddWeaponExp(const std::string& l_strKey, int l_iGain) {
    m_oWeaponLevels.f_AddExp(l_strKey, m_oTuning.m_oWeaponPlay.f_Get(l_strKey), l_iGain, m_oData.m_oUpgrade.m_bKeepExtraExp);
}

float cGame::f_ComboCharge() const {
    const int l_iFull = std::max(1, m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).m_iChargeMs);
    return std::min(1.0f, float(m_oCs.m_iChargeMs) / float(l_iFull));
}

void cGame::f_OwnGear(const std::string& l_strId, bool l_bEquip) {
    if (m_oData.m_mapEquipmentDefs.find(l_strId) == m_oData.m_mapEquipmentDefs.end()) return;
    if (m_oGear.f_Own(l_strId, m_oData.m_mapEquipmentDefs)) m_oMenuState.m_bNewsGear = true;
    if (l_bEquip) f_EquipGear(l_strId);
}

void cGame::f_EquipGear(const std::string& l_strId) {
    if (m_oGear.f_Equip(l_strId, m_oData.m_mapEquipmentDefs)) f_MarkProgressDirty();
}
