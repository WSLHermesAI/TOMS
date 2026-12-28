// weapon_info.cpp -- see weapon_info.h.
#include "weapon_info.h"

#include "equipment_actives.h"
#include "equipment_system.h"
#include "field_keys.h"
#include "game_helpers.h"
#include "game_names.h"
#include "item_book.h"
#include "localization.h"
#include "magic_book.h"
#include "play_type.h"
#include "player_stats.h"
#include "special_moves.h"
#include "text_keys.h"
#include "ui_state.h"
#include "weapon_play.h"
#include "weapon_upgrade.h"

#include <json.hpp>

#include <algorithm>
#include <cstdio>

namespace toms {

using game_detail::f_TrParam;

namespace {

std::string f_Short(float l_fValue) {
    char l_szText[24];
    std::snprintf(l_szText, sizeof(l_szText), "%g", (double)l_fValue);
    return l_szText;
}

}  // namespace

void cWeaponInfo::f_Build(const sFrame& l_oF, sUiWeaponInfo& l_oOut) const {
    if (!l_oF.m_pPlay) return;
    l_oOut.m_bVisible = true;
    l_oOut.m_strName = m_oItems.f_Name(l_oF.m_strId, m_oLocale);
    l_oOut.m_strDesc = m_oItems.f_Desc(l_oF.m_strId, m_oLocale);
    l_oOut.m_strLevel = "Lv " + std::to_string(l_oF.m_iLevel) + " / " + std::to_string(f_WeaponMaxLevel(*l_oF.m_pPlay));
    l_oOut.m_strClose = m_oLocale.f_Tr(INVENTORY_TEXT::g_pszClose);
    f_Stats(l_oF, l_oOut);
    f_Next(l_oF, l_oOut);
    f_Skills(l_oF, l_oOut);
    f_Attributes(l_oF, l_oOut);
    f_Magic(l_oF, l_oOut);
}

void cWeaponInfo::f_Stats(const sFrame& l_oF, sUiWeaponInfo& l_oOut) const {
    const sWeaponPlay& l_oPlay = *l_oF.m_pPlay;
    if (l_oF.m_pDef) {
        l_oOut.m_vStats.push_back({field::g_pszATK, "+" + std::to_string(l_oF.m_pDef->m_iStatAtk), "", 0});
        l_oOut.m_vStats.push_back({m_oLocale.f_Tr(GEAR_TEXT::g_pszMult), "×" + f_Short(l_oF.m_pDef->m_fMaxMult), "", 0});
    }
    l_oOut.m_vStats.push_back({m_oLocale.f_Tr(GEAR_TEXT::g_pszCombo), std::to_string(f_WeaponLevelEntry(l_oPlay, l_oF.m_iLevel).m_iPoints), "", 0});
    l_oOut.m_vStats.push_back({m_oLocale.f_Tr(WEAPONINFO_TEXT::g_pszWay),
                               m_oLocale.f_Tr(l_oPlay.m_strApproach == approach::g_pszShoot ? WEAPONINFO_TEXT::g_pszWayShoot : WEAPONINFO_TEXT::g_pszWayJump), "", 0});
    const ePlayType l_eType = f_PlayTypeFromString(l_oPlay.m_strPlay);
    l_oOut.m_vStats.push_back({m_oLocale.f_Tr(WEAPONINFO_TEXT::g_pszPlay),
                               m_oLocale.f_Tr(l_eType == ePlayType::eTRACK ? std::string(BATTLE_TEXT::g_pszAttackReadyHint)
                                                                           : std::string(key_prefix::g_pszBattlePlayHint) + f_PlayTypeName(l_eType)), "", 0});
}

void cWeaponInfo::f_Next(const sFrame& l_oF, sUiWeaponInfo& l_oOut) const {
    const sWeaponPlay& l_oPlay = *l_oF.m_pPlay;
    if (l_oF.m_iLevel >= f_WeaponMaxLevel(l_oPlay)) {
        l_oOut.m_strNextTitle = m_oLocale.f_Tr(GEAR_TEXT::g_pszMaxLevel);
        return;
    }
    const int l_iTo = l_oF.m_iLevel + 1;
    l_oOut.m_strNextTitle = f_TrParam(m_oLocale.f_Tr(WEAPONINFO_TEXT::g_pszNextTitle), field::g_pszN, std::to_string(l_iTo));
    bool l_bAll = l_oF.m_bSmith;
    auto l_fnNeed = [&](const std::string& l_strLabel, int l_iHave, int l_iAsked) {
        const bool l_bEnough = l_iHave >= l_iAsked;
        l_bAll = l_bAll && l_bEnough;
        l_oOut.m_vNeeds.push_back({l_strLabel, std::to_string(l_iHave) + " / " + std::to_string(l_iAsked), "", l_bEnough ? 1 : -1});
    };
    const sUpgradeCost l_oCost = f_UpgradeCost(m_oRules, l_oF.m_strId, l_iTo);
    l_fnNeed(m_oLocale.f_Tr(WEAPONINFO_TEXT::g_pszNeedExp), l_oF.m_iExp, f_WeaponExpForLevel(l_oPlay, l_iTo));
    l_fnNeed(m_oLocale.f_Tr(STATUS_TEXT::g_pszGold), l_oF.m_iGold, l_oCost.m_iGold);
    for (const auto& [l_strMaterial, l_iAsked] : l_oCost.m_vItems)
        l_fnNeed(m_oItems.f_Name(l_strMaterial, m_oLocale), l_oF.m_pInventory ? f_CountItem(*l_oF.m_pInventory, l_strMaterial) : 0, l_iAsked);
    l_oOut.m_vNeeds.push_back({m_oLocale.f_Tr(WEAPONINFO_TEXT::g_pszNeedSmith), m_oLocale.f_Tr(l_oF.m_bSmith ? WEAPONINFO_TEXT::g_pszSmithYes : WEAPONINFO_TEXT::g_pszSmithNo), "",
                               l_oF.m_bSmith ? 1 : -1});
    l_oOut.m_strNextNote = m_oLocale.f_Tr(l_bAll ? WEAPONINFO_TEXT::g_pszNextReady : WEAPONINFO_TEXT::g_pszNextShort);
}

void cWeaponInfo::f_Skills(const sFrame& l_oF, sUiWeaponInfo& l_oOut) const {
    l_oOut.m_strSkillsTitle = m_oLocale.f_Tr(WEAPONINFO_TEXT::g_pszSkillsTitle);
    for (const sSpecialMove* l_pMove : l_oF.m_vMoves) {
        sUiWeaponSkill l_oSkill;
        l_oSkill.m_strName = f_TrParam(m_oLocale.f_Tr(BATTLE_TEXT::g_pszCmdUltimate), field::g_pszName, m_oLocale.f_Tr(l_pMove->m_strName));
        l_oSkill.m_bOpen = l_oF.m_iLevel >= l_pMove->m_iWeaponLevel;
        l_oSkill.m_strState = l_oSkill.m_bOpen ? m_oLocale.f_Tr(WEAPONINFO_TEXT::g_pszSkillOpen)
                                               : f_TrParam(m_oLocale.f_Tr(BATTLE_TEXT::g_pszCmdWhyWeaponLevel), field::g_pszN, std::to_string(l_pMove->m_iWeaponLevel));
        float l_fDamage = l_pMove->m_fDamage;
        for (const auto& [l_iTurns, l_fTimes] : l_pMove->m_oPlay.m_vTurnDamage) l_fDamage = std::max(l_fDamage, l_fTimes);   // the Taichi: by the turns done
        l_fDamage *= m_oRules.f_UltimateX(l_oF.m_iLevel);
        const char* l_pszDamage = l_pMove->m_oPlay.m_vTurnDamage.empty() ? SKILLPICK_TEXT::g_pszDamage : WEAPONINFO_TEXT::g_pszDamageMost;
        l_oSkill.m_strBody = f_TrParam(m_oLocale.f_Tr(l_pszDamage), field::g_pszN, f_Short(l_fDamage)) + "  ·  " + m_oLocale.f_Tr(WEAPONINFO_TEXT::g_pszSkillUse);
        if (!l_pMove->m_strPrompt.empty()) l_oSkill.m_strBody += "\n" + m_oLocale.f_Tr(l_pMove->m_strPrompt);
        l_oOut.m_vSkills.push_back(l_oSkill);
    }
    if (l_oF.m_vMoves.empty())   // no move of its own: the gauge makes its attack a harder one (cBattleSystem::f_BattleTapSuper)
        l_oOut.m_vSkills.push_back({f_TrParam(m_oLocale.f_Tr(BATTLE_TEXT::g_pszCmdUltimate), field::g_pszName, l_oOut.m_strName), m_oLocale.f_Tr(WEAPONINFO_TEXT::g_pszSkillOpen),
                                    m_oLocale.f_Tr(WEAPONINFO_TEXT::g_pszSkillPlain), true});
    auto l_fnWords = [&](const std::map<std::string, std::string>& l_mapWords) { return m_oLocale.f_Field(nlohmann::json(l_mapWords)); };
    for (const sActiveDefinition* l_pActive : l_oF.m_vActives) {
        const std::string l_strName = l_fnWords(l_pActive->m_mapName);
        l_oOut.m_vSkills.push_back({l_strName.empty() ? l_pActive->m_strId : l_strName, m_oLocale.f_Tr(WEAPONINFO_TEXT::g_pszAbility), l_fnWords(l_pActive->m_mapDesc), true});
    }
}

void cWeaponInfo::f_Attributes(const sFrame& l_oF, sUiWeaponInfo& l_oOut) const {
    if (!l_oF.m_pStats) return;
    const cAttributeGuide& l_oGuide = l_oF.m_pStats->f_Guide();
    for (const sAttrDef& l_oA : l_oF.m_pStats->f_Defs())
        if (const sAttrUse l_oUse = l_oGuide.f_Use(l_oA.m_strId, l_oF.m_strId, l_oF.m_pPlay->m_strPlay); l_oUse.m_iRank > 0)
            l_oOut.m_vAttrs.push_back({m_oLocale.f_Tr(l_oA.m_strNameKey) + "  " + l_oA.m_strShortName, l_oGuide.f_RankText(l_oUse.m_iRank, m_oLocale),
                                       l_oGuide.f_Why(l_oUse, m_oLocale), l_oUse.m_iRank});
    std::stable_sort(l_oOut.m_vAttrs.begin(), l_oOut.m_vAttrs.end(), [](const sUiLine& l_oA, const sUiLine& l_oB) { return l_oA.m_iTone > l_oB.m_iTone; });
    if (!l_oOut.m_vAttrs.empty()) l_oOut.m_strAttrsTitle = m_oLocale.f_Tr(ATTR_GUIDE_TEXT::g_pszTitle);
}

void cWeaponInfo::f_Magic(const sFrame& l_oF, sUiWeaponInfo& l_oOut) const {
    for (const sElementDef& l_oElement : m_oMagic.f_Elements())
        for (const sSpellDef* l_pSpell : m_oMagic.f_SpellsOf(l_oElement.m_strId)) {
            if (!l_pSpell->m_bAll) continue;
            const std::string l_strMp = f_TrParam(m_oLocale.f_Tr(MAGIC_TEXT::g_pszMpCost), field::g_pszN, std::to_string(l_pSpell->m_iMp));
            const bool l_bLearned = m_oMagic.f_Learned(*l_pSpell, l_oF.m_iHeroLevel);
            const std::string l_strLearned = l_bLearned ? m_oLocale.f_Tr(WEAPONINFO_TEXT::g_pszLearned)
                                                        : f_TrParam(m_oLocale.f_Tr(WEAPONINFO_TEXT::g_pszLearnAt), field::g_pszN, std::to_string(l_pSpell->m_iLearnLv));
            l_oOut.m_vMagic.push_back({m_oLocale.f_Tr(l_oElement.m_strNameKey) + "  ·  " + m_oLocale.f_Tr(l_pSpell->m_strNameKey), l_strLearned + "  ·  " + l_strMp, "", l_bLearned ? 1 : 0});
        }
    if (!l_oOut.m_vMagic.empty()) l_oOut.m_strMagicTitle = m_oLocale.f_Tr(WEAPONINFO_TEXT::g_pszMagicTitle);
}

}  // namespace toms
