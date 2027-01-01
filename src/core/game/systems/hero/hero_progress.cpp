// hero_progress.cpp -- see hero_progress.h.
#include "hero_progress.h"

#include "battle_state.h"
#include "battle_tuning.h"
#include "equipment_system.h"
#include "event_bus.h"
#include "field_keys.h"   // toms::field: every data field by its constant
#include "game_content.h"
#include "game_events.h"
#include "game_helpers.h"
#include "game_names.h"
#include "item_said.h"
#include "localization.h"
#include "magic_book.h"
#include "menu_state.h"
#include "owned_gear.h"
#include "player.h"
#include "player_stats.h"
#include "power_bar.h"
#include "run_state.h"
#include "save_system.h"
#include "skill_system.h"
#include "text_keys.h"   // toms::<GROUP>_TEXT: every line of text by its key
#include "weapon_levels.h"
#include "weapon_play.h"

#include <algorithm>
#include <cmath>
#include <string>

using namespace toms::game_detail;

// ---------- weapons and gear (toms::cWeaponLevels, toms::cOwnedGear) ----------

void toms::cHeroProgress::f_GainExp(int l_iExp) {
    const int l_iLvBefore = m_oPl.m_iLv;
    const toms::sLevelGains l_oG = m_oStats.f_GainExp(l_iExp, m_oPl.m_iExp, m_oPl.m_iLv, m_oPl.m_mapAttrs);
    m_oPl.m_iAtk += l_oG.m_iAtk;
    m_oPl.m_iDef += l_oG.m_iDef;
    m_oPl.m_iMaxhp += l_oG.m_iMaxhp;
    m_oPl.m_iAttrPoints += l_oG.m_iPoints;   // placed on the Status tab
    if (l_oG.m_iLevels > 0) {
        m_oBus.f_Publish(toms::sNotify{m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszLevelup) + std::to_string(m_oPl.m_iLv)});
        if (m_oTuning.m_oMagic.f_Rules().m_bLevelUpRefill) m_oPl.m_iMp = -1;   // the MP full again (docs/gameplay/33 §2)
        for (int l_iLv = l_iLvBefore + 1; l_iLv <= m_oPl.m_iLv; l_iLv++)       // a spell learned at a level reached
            for (const toms::sSpellDef* l_pS : m_oTuning.m_oMagic.f_NewAt(l_iLv))
                m_oBus.f_Publish(toms::sAnnounce{m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszLearnedTitle), f_TrParam(m_oLocale.f_Tr(toms::MAGIC_TEXT::g_pszLearned), toms::field::g_pszName, m_oLocale.f_Tr(l_pS->m_strNameKey))});   // (a dialog: announce.h)
    }
}

int toms::cHeroProgress::f_MaxMp() const { return m_oTuning.m_oMagic.f_MaxMp(m_oPl.m_iLv, f_AttrEffect(toms::stat_effect::g_pszMaxMp)); }

int toms::cHeroProgress::f_Mp() const { return m_oPl.m_iMp < 0 ? f_MaxMp() : std::min(m_oPl.m_iMp, f_MaxMp()); }

void toms::cHeroProgress::f_SetMp(int l_iMp) { m_oPl.m_iMp = std::clamp(l_iMp, 0, f_MaxMp()); }

toms::sHeroNumbers toms::cHeroProgress::f_Numbers() const {
    toms::sHeroNumbers l_oN;
    l_oN.m_iHp = m_oPl.m_iHp; l_oN.m_iMaxHp = f_EffectiveMaxHp();
    l_oN.m_iMp = f_Mp(); l_oN.m_iMaxMp = f_MaxMp();
    l_oN.m_iAtk = f_EffectiveAtk(); l_oN.m_iDef = f_EffectiveDef();
    l_oN.m_iGold = m_oPl.m_iGold; l_oN.m_iExp = m_oPl.m_iExp;
    l_oN.m_mapAttrs.insert(m_oPl.m_mapAttrs.begin(), m_oPl.m_mapAttrs.end());
    return l_oN;
}

void toms::cHeroProgress::f_GainMp(int l_iMp) {
    if (l_iMp <= 0 || m_oPl.m_iMp < 0) return;
    f_SetMp(f_Mp() + l_iMp);
    if (f_Mp() >= f_MaxMp()) m_oPl.m_iMp = -1;
}

bool toms::cHeroProgress::f_SpendMp(int l_iMp) {
    if (l_iMp > f_Mp()) return false;
    f_SetMp(f_Mp() - std::max(0, l_iMp));
    return true;
}

void toms::cHeroProgress::f_StepMp() {
    const toms::sMagicRules& l_oR = m_oTuning.m_oMagic.f_Rules();
    if (m_oPl.m_iMp < 0) return;   // (full already: nothing to give)
    if (!l_oR.m_vWalkWeapons.empty()   // Q181a: only a magic weapon in hand draws MP from walking
        && std::find(l_oR.m_vWalkWeapons.begin(), l_oR.m_vWalkWeapons.end(), m_oGear.f_WeaponKey()) == l_oR.m_vWalkWeapons.end()) return;
    if (++m_iMpSteps < l_oR.m_iWalkSteps) return;
    m_iMpSteps = 0;
    f_GainMp(l_oR.m_iWalkMp);
}

// An attribute now: the player's own, the worn gear's, the equipped weapon's level (docs/gameplay/07 phase 1)
int toms::cHeroProgress::f_AttrValue(const std::string& l_strId) const { return f_AttrValueWith(l_strId, m_oGear.f_WeaponKey()); }

int toms::cHeroProgress::f_AttrValueWith(const std::string& l_strId, const std::string& l_strWeapon) const {
    const auto l_itIt = m_oPl.m_mapAttrs.find(l_strId);
    int l_iV = (l_itIt == m_oPl.m_mapAttrs.end() ? 0 : l_itIt->second) + m_oGear.f_AttrBonusWith(l_strWeapon, l_strId, m_oData.m_mapEquipmentDefs);
    const auto& l_mapLvStats = toms::f_WeaponLevelEntry(m_oTuning.m_oWeaponPlay.f_Get(l_strWeapon), m_oWeaponLevels.f_Level(l_strWeapon)).m_mapStats;
    if (auto l_itS = l_mapLvStats.find(l_strId); l_itS != l_mapLvStats.end()) l_iV += l_itS->second;
    return l_iV;
}

float toms::cHeroProgress::f_AttrEffect(const std::string& l_strStat) const {
    return m_oStats.f_Effect(l_strStat, [this](const std::string& l_strId) { return f_AttrValue(l_strId); }, m_oGear.f_WeaponKey());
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

// ---- short answers (the header has only their lines: it names the types, it does not read them) ----

float toms::cHeroProgress::f_SkillEffectScale() const { return (m_oMeta.m_iCycleIndex > 1 ? m_oData.m_oCyclesConfig.m_fSkillEffectScale : 1.0f) * (1.0f + f_AttrEffect("skillPower") / 100.0f); }

int toms::cHeroProgress::f_EffectiveAtk() const { return f_AtkWith(m_oGear.f_WeaponKey()); }

int toms::cHeroProgress::f_AtkWith(const std::string& l_strWeapon) const {
    int l_iAtk = m_oPl.m_iAtk, l_iDef = m_oPl.m_iDef;
    toms::sEquippedSet l_oWorn = m_oGear.f_Equipped();
    l_oWorn.m_strWeaponId = l_strWeapon;
    toms::f_ApplyEquipmentStats(l_oWorn, m_oData.m_mapEquipmentDefs, l_iAtk, l_iDef);
    toms::f_ApplySkillEffects(m_oData.m_mapSkillDefs, m_oRun.f_SkillsOwned(), l_iAtk, l_iDef, f_SkillEffectScale());
    const int l_iWhole = l_iAtk + (int)std::floor(m_oStats.f_Effect(toms::field::g_pszAtk, [&](const std::string& l_strId) { return f_AttrValueWith(l_strId, l_strWeapon); }, l_strWeapon));
    return (int)std::lround((float)l_iWhole * m_oTuning.m_oWeaponPlay.f_Get(l_strWeapon).m_fAtkScale);   // (weapon_play.json: an easy weapon hits less hard)
}

int toms::cHeroProgress::f_EffectiveDef() const { int l_iA=m_oPl.m_iAtk,l_iD=m_oPl.m_iDef; toms::f_ApplyEquipmentStats(m_oGear.f_Equipped(),m_oData.m_mapEquipmentDefs,l_iA,l_iD); toms::f_ApplySkillEffects(m_oData.m_mapSkillDefs, m_oRun.f_SkillsOwned(), l_iA, l_iD, f_SkillEffectScale()); return l_iD + (int)std::floor(f_AttrEffect("def")); }

int toms::cHeroProgress::f_EffectiveMaxHp() const { return std::max(1, m_oPl.m_iMaxhp + (int)std::floor(f_AttrEffect("maxhp"))); }

void toms::cHeroProgress::f_FillMp() { m_oPl.m_iMp = -1; }

float toms::cHeroProgress::f_MagicPower() const { return f_AttrEffect(toms::stat_effect::g_pszMagicPower); }

int toms::cHeroProgress::f_MpSteps() const { return m_iMpSteps; }

void toms::cHeroProgress::f_SetMpSteps(int l_iN) { m_iMpSteps = l_iN; }
