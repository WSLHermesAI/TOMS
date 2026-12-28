// item_detail_ui.cpp -- see player_menu_ui.h: one item's details, beside the gear and bag grids.
#include "player_menu_ui.h"

#include "battle_system.h"
#include "battle_tuning.h"
#include "equipment_actives.h"
#include "equipment_system.h"
#include "field_keys.h"
#include "game_content.h"
#include "game_helpers.h"
#include "game_names.h"
#include "hero_progress.h"
#include "item_book.h"
#include "localization.h"
#include "menu_rows.h"
#include "menu_state.h"
#include "owned_gear.h"
#include "play_type.h"
#include "player.h"
#include "player_stats.h"
#include "power_bar.h"
#include "story_system.h"
#include "text_keys.h"
#include "ui_parts.h"
#include "ui_state.h"
#include "weapon_levels.h"
#include "weapon_play.h"
#include "weapon_upgrade.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace toms::game_detail;

toms::cPlayerMenuUi::cPlayerMenuUi(const sGameUiData& l_oD, const cGameUi& l_oUi, const cSystemPageUi& l_oSystem)
    : sGameUiData(l_oD), m_oUi(l_oUi), m_oSystem(l_oSystem), m_oWeaponInfo(m_oLocale, m_oItems, m_oData.m_oUpgrade, m_oTuning.m_oMagic) {}

void toms::cPlayerMenuUi::f_ItemDetail(toms::sUiPlayer& l_oP, const sItemCell& l_oC) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oP.m_bDetail = true;
    l_oP.m_strDIcon = m_oUi.f_ItemSprite(l_oC.m_strId);
    l_oP.m_strDName = m_oItems.f_Name(l_oC.m_strId, m_oLocale);
    l_oP.m_strDDesc = m_oItems.f_Desc(l_oC.m_strId, m_oLocale);
    if (const std::string l_strEffect = m_oUi.f_ItemEffectSummary(l_oC.m_strId); !l_strEffect.empty()) l_oP.m_vDLines.push_back({l_oL.f_Tr(toms::STORE_TEXT::g_pszEffectLabel), l_strEffect, "", 0});
    const int l_iPrice = m_oItems.f_Price(l_oC.m_strId);
    l_oP.m_vDLines.push_back({l_oL.f_Tr(toms::STORE_TEXT::g_pszPriceLabel),
                         l_iPrice >= 0 ? f_TrParam(l_oL.f_Tr(toms::ITEMS_TEXT::g_pszPriceValue), toms::field::g_pszN, std::to_string(l_iPrice)) : l_oL.f_Tr(toms::ITEMS_TEXT::g_pszNotSold), "", 0});
    l_oP.m_vDLines.push_back({l_oL.f_Tr(toms::ITEMS_TEXT::g_pszHave), std::to_string(l_oC.m_iCount), "", 0});
    if (l_oC.m_eKind == sItemCell::Gear && !f_Worn(m_oGear.f_Equipped(), l_oC.m_strId)) f_Compare(l_oP, l_oC.m_strId);
    f_Buttons(l_oP, m_oUi.f_ItemButtons(l_oC));
    if (l_oC.m_eKind == sItemCell::Key || m_oItems.f_Important(l_oC.m_strId)) l_oP.m_strDNote = l_oL.f_Tr(toms::ITEMS_TEXT::g_pszImportant);
    else if (l_oC.m_eKind == sItemCell::Gear && f_Worn(m_oGear.f_Equipped(), l_oC.m_strId)) l_oP.m_strDNote = l_oL.f_Tr(toms::ITEMS_TEXT::g_pszWorn);
    if (l_oC.m_eKind == sItemCell::Gear) f_WeaponLines(l_oP, l_oC.m_strId);
}

void toms::cPlayerMenuUi::f_Compare(toms::sUiPlayer& l_oP, const std::string& l_strId) const {
    const toms::cLocale& l_oL = m_oLocale;
    const std::string l_strNone = m_oLocale.f_Tr(toms::GEAR_TEXT::g_pszNone);
    auto l_itIt = m_oData.m_mapEquipmentDefs.find(l_strId);
    if (l_itIt == m_oData.m_mapEquipmentDefs.end() || l_itIt->second.m_eSlot == toms::eEquipmentSlot::Talent) return;
    const toms::sEquipmentDefinition& l_oD = l_itIt->second;
    const bool l_bWeapon = l_oD.m_eSlot == toms::eEquipmentSlot::Weapon;
    const std::string& l_strWornId = l_bWeapon ? m_oGear.f_Equipped().m_strWeaponId : m_oGear.f_Equipped().m_strArmorId;
    const toms::sEquipmentDefinition* l_pCur = nullptr;
    if (auto l_itW = m_oData.m_mapEquipmentDefs.find(l_strWornId); l_itW != m_oData.m_mapEquipmentDefs.end()) l_pCur = &l_itW->second;
    l_oP.m_bDCompare = true;
    l_oP.m_strDNowLabel = l_oL.f_Tr(toms::GEAR_TEXT::g_pszNow);
    l_oP.m_strDWithLabel = l_oL.f_Tr(toms::GEAR_TEXT::g_pszWith);
    auto l_fnLine = [&](const std::string& l_strLabel, double l_dNow, double l_dWith, bool l_bHigherBetter, int l_iDecimals, const std::string& l_strUnit) {
        char l_pszA[32], l_pszB[32];
        std::snprintf(l_pszA, sizeof l_pszA, "%.*f%s", l_iDecimals, l_dNow, l_strUnit.c_str());
        std::snprintf(l_pszB, sizeof l_pszB, "%.*f%s", l_iDecimals, l_dWith, l_strUnit.c_str());
        int l_iTone = 0;
        if (l_dWith > l_dNow + 1e-6) l_iTone = l_bHigherBetter ? 1 : -1;
        if (l_dWith < l_dNow - 1e-6) l_iTone = l_bHigherBetter ? -1 : 1;
        l_oP.m_vDCompareLines.push_back({l_strLabel, l_pszA, l_pszB, l_iTone});
    };
    if (l_bWeapon) {
        l_fnLine("ATK", m_oProgress.f_EffectiveAtk(), m_oProgress.f_AtkWith(l_strId), true, 0, "");   // its level and the attributes it uses too (Q310)
    } else {
        const int l_iBase = m_oProgress.f_EffectiveDef() - (l_pCur ? l_pCur->m_iStatDef : 0);
        l_fnLine("DEF", m_oProgress.f_EffectiveDef(), l_iBase + l_oD.m_iStatDef, true, 0, "");
    }
    const toms::sPowerBarParams l_oNowBar = l_pCur ? l_pCur->m_oBar : toms::sPowerBarParams{};
    l_fnLine(l_oL.f_Tr(toms::GEAR_TEXT::g_pszRamp), l_oNowBar.m_fRampTime, l_oD.m_oBar.m_fRampTime, false, 1, "s");
    l_fnLine(l_oL.f_Tr(toms::GEAR_TEXT::g_pszZone), l_oNowBar.m_fGreenHalf, l_oD.m_oBar.m_fGreenHalf, true, 0, "");
    if (l_bWeapon) l_fnLine(l_oL.f_Tr(toms::GEAR_TEXT::g_pszMult), l_pCur ? l_pCur->m_fMaxMult : 2.0f, l_oD.m_fMaxMult, true, 1, "x");   // name-ok ("x3": shown text)
    for (const sAttrDef& l_oA : m_oStats.f_Defs()) {
        if (l_bWeapon) {   // with what each weapon's level adds
            const int l_iNow = m_oProgress.f_AttrValue(l_oA.m_strId), l_iWith = m_oProgress.f_AttrValueWith(l_oA.m_strId, l_strId);
            if (l_iNow != l_iWith) l_fnLine(l_oA.m_strShortName, l_iNow, l_iWith, true, 0, "");
            continue;
        }
        const int l_iNowBonus = l_pCur && l_pCur->m_mapStats.count(l_oA.m_strId) ? l_pCur->m_mapStats.at(l_oA.m_strId) : 0;
        const int l_iNewBonus = l_oD.m_mapStats.count(l_oA.m_strId) ? l_oD.m_mapStats.at(l_oA.m_strId) : 0;
        if (l_iNowBonus == 0 && l_iNewBonus == 0) continue;
        const int l_iV = m_oProgress.f_AttrValue(l_oA.m_strId);
        l_fnLine(l_oA.m_strShortName, l_iV, l_iV - l_iNowBonus + l_iNewBonus, true, 0, "");
    }
    auto l_fnActiveNames = [&](const toms::sEquipmentDefinition* l_pE) {
        std::string l_strS;
        if (l_pE) for (const std::string& l_strA : l_pE->m_vActives) l_strS += (l_strS.empty() ? "" : ", ") + l_strA;
        return l_strS.empty() ? l_strNone : l_strS;
    };
    const std::string l_strNa = l_fnActiveNames(l_pCur), l_strNb = l_fnActiveNames(&l_oD);
    if (l_strNa != l_strNone || l_strNb != l_strNone) l_oP.m_vDCompareLines.push_back({l_oL.f_Tr(toms::GEAR_TEXT::g_pszSkill), l_strNa, l_strNb, 0});
}

void toms::cPlayerMenuUi::f_WeaponLines(toms::sUiPlayer& l_oP, const std::string& l_strId) const {
    const toms::cLocale& l_oL = m_oLocale;
    auto l_itIt = m_oData.m_mapEquipmentDefs.find(l_strId);
    if (l_itIt == m_oData.m_mapEquipmentDefs.end() || l_itIt->second.m_eSlot != toms::eEquipmentSlot::Weapon) return;
    l_oP.m_vDLines.push_back({l_oL.f_Tr(toms::ATTR_GUIDE_TEXT::g_pszDamageFrom), m_oUi.f_WeaponDamageFrom(l_strId), "", 0});   // the attributes to put points in
    const toms::sWeaponPlay& l_oWp = m_oTuning.m_oWeaponPlay.f_Get(l_strId);
    const int l_iLv = m_oWeaponLevels.f_Level(l_strId), l_iNext = toms::f_ExpToNextLevel(l_oWp, l_iLv);
    auto l_itExp = m_oWeaponLevels.f_Exp().find(l_strId);
    const int l_iLeft = std::max(0, toms::f_WeaponExpForLevel(l_oWp, l_iLv + 1) - (l_itExp == m_oWeaponLevels.f_Exp().end() ? 0 : l_itExp->second));
    l_oP.m_vDLines.push_back({l_oL.f_Tr(toms::GEAR_TEXT::g_pszWeaponLevel), "Lv " + std::to_string(l_iLv) + " / " + std::to_string(toms::f_WeaponMaxLevel(l_oWp)), "", 0});
    l_oP.m_vDLines.push_back({l_oL.f_Tr(toms::GEAR_TEXT::g_pszCombo), std::to_string(toms::f_WeaponLevelEntry(l_oWp, l_iLv).m_iPoints), "", 0});
    const std::string l_strToNext = l_iNext <= 0 ? l_oL.f_Tr(toms::GEAR_TEXT::g_pszMaxLevel)   // ready: the smith raises it (docs/gameplay/30)
        : m_oWeaponLevels.f_Ready(l_strId, m_oTuning.m_oWeaponPlay.f_Get(l_strId)) ? f_TrParam(l_oL.f_Tr(toms::GEAR_TEXT::g_pszWeaponReady), toms::field::g_pszN, std::to_string(l_iLv + 1))
        : f_TrParam(l_oL.f_Tr(toms::GEAR_TEXT::g_pszWins), toms::field::g_pszN, std::to_string(l_iLeft));
    l_oP.m_vDLines.push_back({l_oL.f_Tr(toms::GEAR_TEXT::g_pszToNext), l_strToNext, "", 0});
    // every level (docs/gameplay/30 §1b): the weapon EXP and the smith's gold and materials it needs, and what it gives
    l_oP.m_strDLevelsTitle = l_oL.f_Tr(toms::GEAR_TEXT::g_pszLevelsTitle);
    const int l_iMax = toms::f_WeaponMaxLevel(l_oWp);
    for (int l_iK = 1; l_iK <= l_iMax; l_iK++) {
        toms::sUiLine l_oLine;
        l_oLine.m_strLabel = f_TrParam(l_oL.f_Tr(l_iK == l_iLv ? toms::GEAR_TEXT::g_pszLevelNow : toms::GEAR_TEXT::g_pszLevelRow), toms::field::g_pszN, std::to_string(l_iK));
        l_oLine.m_iTone = l_iK == l_iLv ? 2 : l_iK < l_iLv ? 1 : 0;
        if (l_iK == 1) l_oLine.m_strValue = l_oL.f_Tr(toms::GEAR_TEXT::g_pszLevelStart);
        else {
            const toms::sUpgradeCost l_oC = toms::f_UpgradeCost(m_oData.m_oUpgrade, l_strId, l_iK);
            l_oLine.m_strValue = f_TrParam(l_oL.f_Tr(toms::GEAR_TEXT::g_pszLevelNeed), toms::field::g_pszN, std::to_string(toms::f_WeaponExpForLevel(l_oWp, l_iK))) +
                                 "  ·  " + f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithCost), toms::field::g_pszGold, std::to_string(l_oC.m_iGold));
            for (const auto& [l_strMat, l_iN] : l_oC.m_vItems)
                l_oLine.m_strValue += "  ·  " + f_TrParam(f_TrParam(l_oL.f_Tr(toms::GEAR_TEXT::g_pszLevelItem), toms::field::g_pszName, m_oItems.f_Name(l_strMat, m_oLocale)),
                                                          toms::field::g_pszN, std::to_string(l_iN));
        }
        const toms::sWeaponLevel& l_oE = toms::f_WeaponLevelEntry(l_oWp, l_iK);
        std::string l_strGives = f_TrParam(l_oL.f_Tr(toms::GEAR_TEXT::g_pszLevelPoints), toms::field::g_pszN, std::to_string(l_oE.m_iPoints));
        for (const auto& [l_strStat, l_iV] : l_oE.m_mapStats) {
            std::string l_strUp = l_strStat;
            for (char& l_cCh : l_strUp) l_cCh = (char)std::toupper((unsigned char)l_cCh);
            l_strGives += "  ·  " + l_strUp + " +" + std::to_string(l_iV);
        }
        const float l_fAim = l_oWp.f_AimGrowAt(l_iK);   // the long bow
        if (l_fAim > 0.0f) l_strGives += "  ·  " + f_TrParam(l_oL.f_Tr(toms::GEAR_TEXT::g_pszLevelAim), toms::field::g_pszN, std::to_string((int)std::lround(l_fAim * 100.0f)));
        const size_t l_nCues = l_oWp.f_SwipeCuesAt(l_iK).size();   // the memory blade's commands
        if (l_nCues > 0) l_strGives += "  ·  " + f_TrParam(l_oL.f_Tr(toms::GEAR_TEXT::g_pszLevelCues), toms::field::g_pszN, std::to_string(l_nCues));
        l_oLine.m_strExtra = l_strGives;
        l_oP.m_vDLevels.push_back(l_oLine);
    }
    const toms::ePlayType l_eType = toms::f_PlayTypeFromString(l_oWp.m_strPlay);
    const std::string l_strHint = l_oL.f_Tr(l_eType == toms::ePlayType::eTRACK ? std::string(toms::BATTLE_TEXT::g_pszAttackReadyHint) : std::string(toms::key_prefix::g_pszBattlePlayHint) + toms::f_PlayTypeName(l_eType));
    l_oP.m_strDNote = (l_oP.m_strDNote.empty() ? std::string() : l_oP.m_strDNote + "  ·  ") + l_oL.f_Tr(toms::GEAR_TEXT::g_pszPlay) + l_strHint;
}

void toms::cPlayerMenuUi::f_WeaponInfo(toms::sUiPlayer& l_oP) const {
    const std::string l_strId = m_oUi.f_MarkedWeapon();
    const auto l_itDef = m_oData.m_mapEquipmentDefs.find(l_strId);
    if (l_strId.empty() || l_itDef == m_oData.m_mapEquipmentDefs.end()) return;
    toms::cWeaponInfo::sFrame l_oF;
    l_oF.m_strId = l_strId;
    l_oF.m_pDef = &l_itDef->second;
    l_oF.m_pPlay = &m_oTuning.m_oWeaponPlay.f_Get(l_strId);
    l_oF.m_iLevel = m_oWeaponLevels.f_Level(l_strId);
    if (const auto l_itExp = m_oWeaponLevels.f_Exp().find(l_strId); l_itExp != m_oWeaponLevels.f_Exp().end()) l_oF.m_iExp = l_itExp->second;
    l_oF.m_iHeroLevel = m_oPl.m_iLv;
    f_GuideFacts();   // (the numbers its words show)
    l_oF.m_pStats = &m_oStats;
    l_oF.m_iGold = m_oPl.m_iGold;
    l_oF.m_pInventory = &m_oPl.m_vInv;
    l_oF.m_bSmith = m_oStory.f_SmithOpen();
    l_oF.m_vMoves = m_oBattleSys.f_WeaponMoves(l_strId);
    for (const std::string& l_strActive : l_itDef->second.m_vActives)
        if (const auto l_itActive = m_oData.m_mapActiveDefs.find(l_strActive); l_itActive != m_oData.m_mapActiveDefs.end()) l_oF.m_vActives.push_back(&l_itActive->second);
    m_oWeaponInfo.f_Build(l_oF, l_oP.m_oInfo);
    l_oP.m_oInfo.m_strIcon = m_oUi.f_ItemSprite(l_strId);
    l_oP.m_oInfo.m_iScroll = m_oMenuState.m_iWeaponInfoScroll;
}

void toms::cPlayerMenuUi::f_Buttons(toms::sUiPlayer& l_oP, const std::vector<sItemButton>& l_vBs) const {
    const toms::cLocale& l_oL = m_oLocale;
    for (const sItemButton& l_oB : l_vBs) {
        const char* l_pszKey = l_oB.m_eAction == eItemAction::Use ? toms::INVENTORY_TEXT::g_pszUse : l_oB.m_eAction == eItemAction::Equip ? toms::GEAR_TEXT::g_pszEquip
                        : l_oB.m_eAction == eItemAction::Info ? toms::WEAPONINFO_TEXT::g_pszButton : l_oB.m_eAction == eItemAction::Unequip ? toms::GEAR_TEXT::g_pszUnequip : toms::INVENTORY_TEXT::g_pszDrop;
        l_oP.m_vDButtons.push_back({l_oL.f_Tr(l_pszKey), l_oB.m_bEnabled});
    }
}
