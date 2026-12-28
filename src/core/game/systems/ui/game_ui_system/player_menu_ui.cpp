// player_menu_ui.cpp -- see player_menu_ui.h: the menu and its tabs.
#include "player_menu_ui.h"

#include "battle_system.h"
#include "battle_tuning.h"
#include "card_collection.h"
#include "damage_formula.h"
#include "field_keys.h"
#include "game_art.h"
#include "game_content.h"
#include "game_helpers.h"
#include "game_names.h"
#include "hero_progress.h"
#include "item_book.h"
#include "localization.h"
#include "menu_rows.h"
#include "menu_state.h"
#include "hero_names.h"
#include "owned_gear.h"
#include "player.h"
#include "player_stats.h"
#include "run_state.h"
#include "save_system.h"
#include "stage.h"
#include "system_page_ui.h"
#include "text_keys.h"
#include "ui_parts.h"
#include "ui_state.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace toms::game_detail;

namespace {

std::string f_Signed(int l_iV) { return (l_iV >= 0 ? "+" : "") + std::to_string(l_iV); }

}  // namespace

void toms::cPlayerMenuUi::f_Build(toms::sUiState& l_oU) const {
    const toms::cLocale& l_oL = m_oLocale;
    toms::sUiPlayer& l_oP = l_oU.m_oPlayer;
    l_oP.m_bVisible = true;
    l_oP.m_iTab = (int)m_oMenuState.m_eMenuTab;
    l_oP.m_strHint = l_oL.f_Tr(m_oUi.f_MarkedWeapon().empty() ? toms::PLAYER_TEXT::g_pszHint : toms::WEAPONINFO_TEXT::g_pszHint);
    l_oP.m_strCloseLabel = l_oL.f_Tr(toms::INVENTORY_TEXT::g_pszClose);
    static const char* l_arrTabKeys[cGameUi::m_iMenuTabs] = {toms::PLAYER_TEXT::g_pszTabStatus, toms::PLAYER_TEXT::g_pszTabGear, toms::PLAYER_TEXT::g_pszTabItems, toms::PLAYER_TEXT::g_pszTabEvents,
                                              toms::PLAYER_TEXT::g_pszTabCards, toms::PLAYER_TEXT::g_pszTabSystem};
    const bool l_arrTabNews[cGameUi::m_iMenuTabs] = {false, m_oMenuState.m_bNewsGear, false, m_oMenuState.m_bNewsEvents, m_oMenuState.m_bNewsCards, m_oMenuState.m_bNewsStore || m_oRun.f_SkillPoints() > 0};
    for (int l_iI = 0; l_iI < cGameUi::m_iMenuTabs; l_iI++) l_oP.m_vTabs.push_back({l_oL.f_Tr(l_arrTabKeys[l_iI]), l_iI == (int)m_oMenuState.m_eMenuTab, l_arrTabNews[l_iI] && l_iI != (int)m_oMenuState.m_eMenuTab});

    // Status, Events and System are filled every frame whichever tab shows: their lists sit in
    // documents that stay bound while hidden. Equipment and Items share one block, filled for the tab shown.
    f_Status(l_oP);
    f_Attributes(l_oP);
    f_Events(l_oP);
    m_oSystem.f_Build(l_oU.m_oMenu);
    l_oP.m_strSysHint = l_oL.f_Tr(toms::SYSTEM_TEXT::g_pszSelect);
    if (m_oMenuState.m_bSaveLoadOpen) f_SaveLoad(l_oU.m_oSaveload);
    switch (m_oMenuState.m_eMenuTab) {
        case eMenuTab::Gear: f_Gear(l_oP); break;
        case eMenuTab::Items: f_Items(l_oP); break;
        case eMenuTab::Cards: f_Cards(l_oP); break;
        default: break;
    }
    if (m_oMenuState.m_bWeaponInfoOpen) f_WeaponInfo(l_oP);
}

void toms::cPlayerMenuUi::f_Status(toms::sUiPlayer& l_oP) const {
    const toms::cLocale& l_oL = m_oLocale;
    const std::string l_strNone = m_oLocale.f_Tr(toms::GEAR_TEXT::g_pszNone);
    const int l_iNeed = m_oPl.m_iLv * std::max(1, m_oStats.f_LevelUp().m_iExpPerLevel);
    l_oP.m_strLevel = "Lv " + std::to_string(m_oPl.m_iLv);
    const int l_iMaxHp = m_oProgress.f_EffectiveMaxHp();
    l_oP.m_strHpText = "HP " + std::to_string(m_oPl.m_iHp) + " / " + std::to_string(l_iMaxHp);
    l_oP.m_fHpPct = std::max(0.0f, std::min(100.0f, 100.0f * m_oPl.m_iHp / l_iMaxHp));
    l_oP.m_strExpText = "EXP " + std::to_string(m_oPl.m_iExp) + " / " + std::to_string(l_iNeed);
    l_oP.m_fExpPct = std::max(0.0f, std::min(100.0f, 100.0f * m_oPl.m_iExp / l_iNeed));
    l_oP.m_strCombatTitle = l_oL.f_Tr(toms::STATUS_TEXT::g_pszCombat);
    auto l_fnWithBonus = [&](int l_iEff, int l_iBase) { return std::to_string(l_iEff) + (l_iEff != l_iBase ? "  (" + f_Signed(l_iEff - l_iBase) + ")" : ""); };
    l_oP.m_vCombat.push_back({toms::field::g_pszATK, l_fnWithBonus(m_oProgress.f_EffectiveAtk(), m_oPl.m_iAtk), "", 0});
    l_oP.m_vCombat.push_back({toms::field::g_pszDEF, l_fnWithBonus(m_oProgress.f_EffectiveDef(), m_oPl.m_iDef), "", 0});
    l_oP.m_vCombat.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszGold), std::to_string(m_oPl.m_iGold), "", 0});
    l_oP.m_vCombat.push_back({l_oL.f_Tr(toms::HUD_TEXT::g_pszKeys), "Y " + std::to_string(m_oPl.m_iKeyYellow) + "   B " + std::to_string(m_oPl.m_iKeyBlue) +
                        "   R " + std::to_string(m_oPl.m_iKeyRed), "", 0});
    l_oP.m_vCombat.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszFloor), m_oSt.m_strName + " (" + std::to_string(m_oSt.m_iIndex) + "/" + std::to_string(m_iTotalStages) + ")", "", 0});
    for (const sLogEntry& l_oE : m_oUi.f_EventLog(false))
        if (l_oE.m_iKind == 0) { l_oP.m_vCombat.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszChapter), l_oE.m_strTitle, "", 0}); break; }
    auto l_fnGearName = [&](const std::string& l_strId) { return l_strId.empty() ? l_strNone : m_oItems.f_Name(l_strId, m_oLocale); };
    l_oP.m_vMore.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszWeapon), l_fnGearName(m_oGear.f_Equipped().m_strWeaponId), "", 0});
    l_oP.m_vMore.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszArmor), l_fnGearName(m_oGear.f_Equipped().m_strArmorId), "", 0});
    std::string l_strSkills;
    for (const std::string& l_strId : m_oRun.f_SkillsOwned()) {
        auto l_itIt = m_oData.m_mapSkillDefs.find(l_strId);
        l_strSkills += (l_strSkills.empty() ? "" : " · ") + (l_itIt == m_oData.m_mapSkillDefs.end() ? l_strId : l_oL.f_Field(l_itIt->second.m_jName));
    }
    l_oP.m_vMore.push_back({l_oL.f_Tr(toms::INGAME_MENU_TEXT::g_pszSkills), l_strSkills.empty() ? l_strNone : l_strSkills, "", 0});
    l_oP.m_vMore.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszShards), std::to_string(m_oRun.f_ShardCount()), "", 0});
    std::string l_strMind;
    for (const auto& [l_strName, l_jLabel] : m_oData.m_mapCounterLabels)
        if (m_oRun.f_CounterVisible(l_strName)) l_strMind += (l_strMind.empty() ? "" : " · ") + l_oL.f_Field(l_jLabel);
    if (!l_strMind.empty()) l_oP.m_vMore.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszStory), l_strMind, "", 0});
}

// The crit chance is battle.json's (critPerDex), not an effect of stats.json; the draft's points count, as after Confirm
std::vector<toms::sAttrFact> toms::cPlayerMenuUi::f_GuideFacts() const {
    const nlohmann::json& l_jBattle = m_oTuning.m_jBattleJson;
    if (!l_jBattle.is_object()) return {};
    if (const auto l_it = l_jBattle.find(toms::field::g_pszPlays); l_it != l_jBattle.end() && l_it->is_object())
        for (const char* l_pszName : {toms::field::g_pszDexWindowMs, toms::field::g_pszBowHoldPerStr}) m_oStats.f_Guide().f_SetNumber(l_pszName, l_it->value(l_pszName, 0.0f));
    toms::cDamageFormula l_oDamage;
    l_oDamage.m_oRules = toms::f_DamageRulesFromJson(l_jBattle.value(toms::field::g_pszDamageFormula, nlohmann::json::object()));
    if (!l_oDamage.m_oRules.m_bOn) return {};
    const auto l_itDraft = m_oStats.f_Draft().find(toms::field::g_pszDex);
    const int l_iDex = m_oProgress.f_AttrValue(toms::field::g_pszDex) + (l_itDraft == m_oStats.f_Draft().end() ? 0 : l_itDraft->second);
    return {{toms::field::g_pszDex, toms::stat_effect::g_pszCritChance, l_oDamage.m_oRules.m_fCritPerDex * 100.0f, l_oDamage.f_HeroCritChance(l_iDex) * 100.0f}};
}

void toms::cPlayerMenuUi::f_Attributes(toms::sUiPlayer& l_oP) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oP.m_strAttrTitle = l_oL.f_Tr(toms::STATUS_TEXT::g_pszAttributes);
    const toms::cAttributeGuide& l_oGuide = m_oStats.f_Guide();
    const std::vector<toms::sAttrFact> l_vFacts = f_GuideFacts();
    const std::string l_strWeapon = m_oGear.f_WeaponKey(), l_strPlay = m_oTuning.m_oWeaponPlay.f_Get(l_strWeapon).m_strPlay;
    auto l_fnDraft = [&](const std::string& l_strId) { const auto l_it = m_oStats.f_Draft().find(l_strId); return l_it == m_oStats.f_Draft().end() ? 0 : l_it->second; };
    for (size_t l_nI = 0; l_nI < m_oStats.f_Defs().size(); l_nI++) {
        const sAttrDef& l_oA = m_oStats.f_Defs()[l_nI];
        const int l_iBase = m_oPl.m_mapAttrs.count(l_oA.m_strId) ? m_oPl.m_mapAttrs.at(l_oA.m_strId) : 0, l_iV = m_oProgress.f_AttrValue(l_oA.m_strId);
        const int l_iDraft = l_fnDraft(l_oA.m_strId);
        toms::sUiRow l_oR;
        l_oR.m_strLabel = l_oA.m_strShortName + "   " + l_oL.f_Tr(l_oA.m_strNameKey);
        l_oR.m_strSub = std::to_string(l_iV) + (l_iV != l_iBase ? "  (" + f_Signed(l_iV - l_iBase) + ")" : "") +
                (l_iDraft > 0 ? "  → " + std::to_string(l_iV + l_iDraft) : "");   // what Confirm makes it
        l_oR.m_bExtra = l_iDraft > 0;   // its - button
        l_oR.m_bSelected = (int)l_nI == m_oMenuState.m_iAttrSel;
        const std::string l_strPer = l_oGuide.f_PerPoint(m_oStats.f_ForWeapon(l_oA, l_strWeapon), l_vFacts, l_oL);   // always there, not only when marked (the owner, 2026-12-28)
        l_oR.m_strNote = l_strPer.empty() ? l_oL.f_Tr(toms::STATUS_TEXT::g_pszAttrNone) : f_TrParam(l_oL.f_Tr(toms::STATUS_TEXT::g_pszAttrPer), toms::field::g_pszX, l_strPer);
        l_oR.m_iTone = l_oGuide.f_Use(l_oA.m_strId, l_strWeapon, l_strPlay).m_iRank;
        if (l_oR.m_iTone > 0) l_oR.m_strTag = l_oGuide.f_RankText(l_oR.m_iTone, l_oL);
        l_oP.m_vAttrs.push_back(l_oR);
    }
    l_oP.m_strAttrDesc = l_oL.f_Tr(toms::STATUS_TEXT::g_pszAttrHint);
    if (m_oMenuState.m_iAttrSel >= 0 && m_oMenuState.m_iAttrSel < (int)m_oStats.f_Defs().size()) {   // what it does: per point, in total now, and for the weapon in his hand
        const sAttrDef& l_oA = m_oStats.f_Defs()[m_oMenuState.m_iAttrSel];
        l_oP.m_strAttrDesc.clear();   // (its name is on the marked row)
        l_oP.m_strAttrPer = l_oP.m_vAttrs[(size_t)m_oMenuState.m_iAttrSel].m_strNote;
        const std::string l_strNow = l_oGuide.f_Total(m_oStats.f_ForWeapon(l_oA, l_strWeapon), m_oProgress.f_AttrValue(l_oA.m_strId) + l_fnDraft(l_oA.m_strId) - l_oA.m_iBase, l_vFacts, l_oL);   // as it will be after Confirm
        l_oP.m_strAttrNow = l_strNow.empty() ? "" : f_TrParam(l_oL.f_Tr(toms::STATUS_TEXT::g_pszAttrNow), toms::field::g_pszX, l_strNow);
        const toms::sAttrUse l_oUse = l_oGuide.f_Use(l_oA.m_strId, l_strWeapon, l_strPlay);
        l_oP.m_iAttrUseRank = l_oUse.m_iRank;
        if (l_oUse.m_iRank > 0)
            l_oP.m_strAttrUse = f_TrParam(f_TrParam(f_TrParam(l_oL.f_Tr(toms::ATTR_GUIDE_TEXT::g_pszWith), toms::field::g_pszName, m_oItems.f_Name(l_strWeapon, m_oLocale)), toms::field::g_pszRank,
                                                    l_oGuide.f_RankText(l_oUse.m_iRank, l_oL)), toms::field::g_pszX, l_oGuide.f_Why(l_oUse, l_oL));
    }
    const int l_iLeft = m_oPl.m_iAttrPoints - m_oStats.f_DraftTotal();
    if (m_oPl.m_iAttrPoints > 0) {
        l_oP.m_bAttrCanAdd = l_iLeft > 0;
        l_oP.m_strAttrPoints = f_TrParam(l_oL.f_Tr(toms::STATUS_TEXT::g_pszPoints), toms::field::g_pszN, std::to_string(l_iLeft));
        l_oP.m_strAttrPointsHint = l_oL.f_Tr(m_oStats.f_Draft().empty() ? toms::STATUS_TEXT::g_pszPointsHint : toms::STATUS_TEXT::g_pszPointsConfirmHint);
    }
    l_oP.m_bAttrDraft = !m_oStats.f_Draft().empty();
    l_oP.m_bAttrConfirmSel = l_oP.m_bAttrDraft && m_oMenuState.m_iAttrSel == (int)m_oStats.f_Defs().size();
    l_oP.m_bAttrResetSel = l_oP.m_bAttrDraft && m_oMenuState.m_iAttrSel == (int)m_oStats.f_Defs().size() + 1;
    l_oP.m_strAttrConfirm = l_oL.f_Tr(toms::STATUS_TEXT::g_pszConfirm);
    l_oP.m_strAttrReset = l_oL.f_Tr(toms::STATUS_TEXT::g_pszReset);
}

void toms::cPlayerMenuUi::f_Events(toms::sUiPlayer& l_oP) const {
    const toms::cLocale& l_oL = m_oLocale;
    auto l_fnKindKey = [](int l_iK) { return l_iK == 0 ? toms::EVENTS_TEXT::g_pszKindChapter : l_iK == 1 ? toms::EVENTS_TEXT::g_pszKindMission : toms::EVENTS_TEXT::g_pszKindEvent; };
    const auto l_vUnfinished = m_oUi.f_EventLog(false), l_vAll = m_oUi.f_EventLog(true);
    l_oP.m_vEvFilters.push_back({l_oL.f_Tr(toms::EVENTS_TEXT::g_pszUnfinished) + " (" + std::to_string(l_vUnfinished.size()) + ")", m_oMenuState.m_iEventFilter == 0, false});
    l_oP.m_vEvFilters.push_back({l_oL.f_Tr(toms::EVENTS_TEXT::g_pszAll) + " (" + std::to_string(l_vAll.size()) + ")", m_oMenuState.m_iEventFilter == 1, false});
    const auto& l_vLog = m_oMenuState.m_iEventFilter == 1 ? l_vAll : l_vUnfinished;
    const int l_iSel = f_ClampSel(m_oMenuState.m_iEventSel, (int)l_vLog.size());
    for (size_t l_nI = 0; l_nI < l_vLog.size(); l_nI++) {
        const sLogEntry& l_oE = l_vLog[l_nI];
        toms::sUiRow l_oR;
        l_oR.m_strLabel = std::string(l_oE.m_bDone ? "✓ " : (l_oE.m_iKind == 0 ? "★ " : l_oE.m_iKind == 1 ? "◆ " : "● ")) + l_oE.m_strTitle;
        l_oR.m_strSub = l_oE.m_bDone ? l_oL.f_Tr(toms::EVENTS_TEXT::g_pszDone) : l_oL.f_Tr(l_fnKindKey(l_oE.m_iKind));
        l_oR.m_bEnabled = !l_oE.m_bDone;
        l_oR.m_bSelected = (int)l_nI == l_iSel;
        l_oP.m_vEvRows.push_back(l_oR);
    }
    l_oP.m_strEvEmpty = l_oL.f_Tr(m_oMenuState.m_iEventFilter == 1 ? toms::EVENTS_TEXT::g_pszEmptyAll : toms::EVENTS_TEXT::g_pszEmptyUnfinished);
    l_oP.m_strEvHint = l_oL.f_Tr(toms::EVENTS_TEXT::g_pszSelect);
    if (!l_vLog.empty()) {
        const sLogEntry& l_oE = l_vLog[l_iSel];
        l_oP.m_bEvDetail = true;
        l_oP.m_strEvKind = l_oL.f_Tr(l_fnKindKey(l_oE.m_iKind)) + (l_oE.m_bDone ? "  ·  " + l_oL.f_Tr(toms::EVENTS_TEXT::g_pszDone) : "");
        l_oP.m_strEvTitle = l_oE.m_strTitle;
        l_oP.m_strEvDesc = l_oE.m_strDesc;
        l_oP.m_strEvConnectedTitle = l_oL.f_Tr(toms::EVENTS_TEXT::g_pszConnected);   // shown only when there are connected events
        l_oP.m_vEvConnected = l_oE.m_vConnected;
    }
}

void toms::cPlayerMenuUi::f_Gear(toms::sUiPlayer& l_oP) const {
    const toms::cLocale& l_oL = m_oLocale;
    const std::string l_strNone = m_oLocale.f_Tr(toms::GEAR_TEXT::g_pszNone);
    l_oP.m_vFilters.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszWeapon), m_oMenuState.m_iGearSlot == 0, false});
    l_oP.m_vFilters.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszArmor), m_oMenuState.m_iGearSlot == 1, false});
    l_oP.m_vFilters.push_back({l_oL.f_Tr(toms::STORE_TEXT::g_pszTabTalent), m_oMenuState.m_iGearSlot == 2, false});
    l_oP.m_strWornTitle = l_oL.f_Tr(toms::GEAR_TEXT::g_pszWorn);
    l_oP.m_vWorn.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszWeapon), m_oGear.f_Equipped().m_strWeaponId.empty() ? l_strNone : m_oItems.f_Name(m_oGear.f_Equipped().m_strWeaponId, m_oLocale), "", m_oMenuState.m_iGearSlot == 0 ? 1 : 0});
    l_oP.m_vWorn.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszArmor), m_oGear.f_Equipped().m_strArmorId.empty() ? l_strNone : m_oItems.f_Name(m_oGear.f_Equipped().m_strArmorId, m_oLocale), "", m_oMenuState.m_iGearSlot == 1 ? 1 : 0});
    l_oP.m_vWorn.push_back({l_oL.f_Tr(toms::STORE_TEXT::g_pszTabTalent), m_oGear.f_Equipped().m_strTalentId.empty() ? l_strNone : m_oItems.f_Name(m_oGear.f_Equipped().m_strTalentId, m_oLocale), "", m_oMenuState.m_iGearSlot == 2 ? 1 : 0});
    const auto l_vCells = m_oUi.f_GearCells();
    const int l_iSel = f_ClampSel(m_oMenuState.m_iGearSel, (int)l_vCells.size());
    for (size_t l_nI = 0; l_nI < l_vCells.size(); l_nI++)
        l_oP.m_vCells.push_back({m_oUi.f_ItemSprite(l_vCells[l_nI]), m_oItems.f_Name(l_vCells[l_nI], m_oLocale), "", (int)l_nI == l_iSel, f_Worn(m_oGear.f_Equipped(), l_vCells[l_nI]), false});
    if (l_vCells.empty()) l_oP.m_strEmptyText = f_TrParam(l_oL.f_Tr(toms::GEAR_TEXT::g_pszEmpty), toms::field::g_pszSlot, l_oL.f_Tr(m_oMenuState.m_iGearSlot == 0 ? toms::STATUS_TEXT::g_pszWeapon : m_oMenuState.m_iGearSlot == 1 ? toms::STATUS_TEXT::g_pszArmor : toms::STORE_TEXT::g_pszTabTalent));
    l_oP.m_strSelectHint = l_oL.f_Tr(toms::GEAR_TEXT::g_pszSelect);
    if (!l_vCells.empty()) {
        const sItemCell l_oC{sItemCell::Gear, l_vCells[l_iSel], 1};
        l_oP.m_bDetail = true;
        l_oP.m_strDIcon = m_oUi.f_ItemSprite(l_oC.m_strId);
        l_oP.m_strDName = m_oItems.f_Name(l_oC.m_strId, m_oLocale);
        l_oP.m_strDDesc = m_oItems.f_Desc(l_oC.m_strId, m_oLocale);
        if (!f_Worn(m_oGear.f_Equipped(), l_oC.m_strId)) f_Compare(l_oP, l_oC.m_strId);
        else l_oP.m_strDNote = l_oL.f_Tr(toms::GEAR_TEXT::g_pszWorn);
        f_WeaponLines(l_oP, l_oC.m_strId);
        std::vector<sItemButton> l_vBs;
        for (const sItemButton& l_oB : m_oUi.f_ItemButtons(l_oC)) if (l_oB.m_eAction != eItemAction::Drop) l_vBs.push_back(l_oB);
        f_Buttons(l_oP, l_vBs);
    }
}

void toms::cPlayerMenuUi::f_Items(toms::sUiPlayer& l_oP) const {
    const toms::cLocale& l_oL = m_oLocale;
    static const char* l_arrFilters[4] = {toms::ITEMS_TEXT::g_pszAll, toms::ITEMS_TEXT::g_pszUse, toms::PLAYER_TEXT::g_pszTabGear, toms::HUD_TEXT::g_pszKeys};
    for (int l_iI = 0; l_iI < 4; l_iI++) l_oP.m_vFilters.push_back({l_oL.f_Tr(l_arrFilters[l_iI]), l_iI == m_oMenuState.m_iItemFilter, false});
    const auto l_vCells = m_oUi.f_ItemCells();
    const int l_iSel = f_ClampSel(m_oMenuState.m_iItemSel, (int)l_vCells.size());
    for (size_t l_nI = 0; l_nI < l_vCells.size(); l_nI++) {
        const sItemCell& l_oC = l_vCells[l_nI];
        l_oP.m_vCells.push_back({m_oUi.f_ItemSprite(l_oC.m_strId), m_oItems.f_Name(l_oC.m_strId, m_oLocale), l_oC.m_iCount > 1 ? "x" + std::to_string(l_oC.m_iCount) : "", (int)l_nI == l_iSel,   // name-ok ("x3": shown text)
                           l_oC.m_eKind == sItemCell::Gear && f_Worn(m_oGear.f_Equipped(), l_oC.m_strId), l_oC.m_eKind == sItemCell::Key || m_oItems.f_Important(l_oC.m_strId)});
    }
    if (l_vCells.empty()) l_oP.m_strEmptyText = l_oL.f_Tr(toms::INVENTORY_TEXT::g_pszEmptyTitle);
    l_oP.m_strSelectHint = l_oL.f_Tr(toms::ITEMS_TEXT::g_pszSelect);
    if (!l_vCells.empty()) f_ItemDetail(l_oP, l_vCells[l_iSel]);
    if (m_oMenuState.m_bDropConfirmOpen && !l_vCells.empty()) {
        l_oP.m_bConfirmOpen = true;
        l_oP.m_strConfirmQuestion = f_TrParam(l_oL.f_Tr(toms::ITEMS_TEXT::g_pszDropConfirm), toms::field::g_pszName, m_oItems.f_Name(l_vCells[l_iSel].m_strId, m_oLocale));
        l_oP.m_strYesLabel = l_oL.f_Tr(toms::INVENTORY_TEXT::g_pszDrop);
        l_oP.m_strNoLabel = l_oL.f_Tr(toms::MENU_TEXT::g_pszBack);
        l_oP.m_bConfirmYes = m_oMenuState.m_bDropConfirmYes;
    }
}

void toms::cPlayerMenuUi::f_Cards(toms::sUiPlayer& l_oP) const {
    const toms::cLocale& l_oL = m_oLocale;
    const auto l_vCells = m_oUi.f_CardCells();
    const int l_iSel = f_ClampSel(m_oMenuState.m_iCardSel, (int)l_vCells.size());
    int l_iHeld = 0;
    for (const auto& [l_strId, l_oR] : m_oMeta.m_mapCards) if (l_oR.m_iCopies > 0 && m_oData.m_mapEnemyTpl.count(l_strId)) l_iHeld++;
    l_oP.m_strWornTitle = f_TrParam(f_TrParam(l_oL.f_Tr(toms::CARDS_TEXT::g_pszCount), toms::field::g_pszN, std::to_string(l_iHeld)), toms::field::g_pszAll, std::to_string(m_oData.m_mapEnemyTpl.size()));
    for (size_t l_nI = 0; l_nI < l_vCells.size(); l_nI++) {
        const toms::sCardRecord& l_oR = m_oMeta.m_mapCards.at(l_vCells[l_nI]);
        const auto& l_jT = m_oData.m_mapEnemyTpl.at(l_vCells[l_nI]);
        l_oP.m_vCells.push_back({m_oArt.f_UiSprite(m_oArt.f_TypeSprite("monster", l_vCells[l_nI])), m_oLocale.f_Field(l_jT[toms::field::g_pszName]),
                           l_oR.m_iCopies > 1 ? "x" + std::to_string(l_oR.m_iCopies) : "", (int)l_nI == l_iSel, false, l_oR.m_iCopies == 0});   // name-ok ("x3": shown text)
    }
    if (l_vCells.empty()) l_oP.m_strEmptyText = l_oL.f_Tr(toms::CARDS_TEXT::g_pszEmpty);
    l_oP.m_strSelectHint = l_oL.f_Tr(toms::CARDS_TEXT::g_pszSelect);
    if (!l_vCells.empty()) {
        const std::string& l_strId = l_vCells[l_iSel];
        const toms::sCardRecord& l_oR = m_oMeta.m_mapCards.at(l_strId);
        const auto& l_jT = m_oData.m_mapEnemyTpl.at(l_strId);
        l_oP.m_bDetail = true;
        l_oP.m_strDIcon = m_oArt.f_UiSprite(m_oArt.f_TypeSprite("monster", l_strId));
        l_oP.m_strDName = m_oLocale.f_Field(l_jT[toms::field::g_pszName]);
        l_oP.m_strDDesc = l_oR.m_iCopies > 0 ? l_oL.f_Tr(toms::CARDS_TEXT::g_pszHave) : l_oL.f_Tr(toms::CARDS_TEXT::g_pszNotYet);
        l_oP.m_vDLines.push_back({l_oL.f_Tr(toms::CARDS_TEXT::g_pszCopies), std::to_string(l_oR.m_iCopies), "", 0});
        l_oP.m_vDLines.push_back({l_oL.f_Tr(toms::CARDS_TEXT::g_pszDefeated), std::to_string(l_oR.m_iDefeated), "", 0});
        l_oP.m_vDLines.push_back({l_oL.f_Tr(toms::CARDS_TEXT::g_pszDefeatedBy), std::to_string(l_oR.m_iDefeatedBy), "", 0});
        l_oP.m_vDLines.push_back({toms::field::g_pszHP, std::to_string(l_jT.value(toms::field::g_pszHp, 0)), "", 0});
        l_oP.m_vDLines.push_back({toms::field::g_pszATK, std::to_string(l_jT.value(toms::field::g_pszAtk, 0)), "", 0});
        l_oP.m_vDLines.push_back({toms::field::g_pszDEF, std::to_string(l_jT.value(toms::field::g_pszDef, 0)), "", 0});
        // the training ground (docs/gameplay/16 §5): spend its card for fights in a row, a few runs a day
        const int l_iLeft = m_oBattleSys.f_TrainingRunsLeft();
        l_oP.m_vDButtons.push_back({f_TrParam(l_oL.f_Tr(l_iLeft > 0 ? toms::CARDS_TEXT::g_pszTrain : toms::CARDS_TEXT::g_pszTrainNone), toms::field::g_pszN, std::to_string(l_iLeft)),
                               l_oR.m_iCopies > 0 && l_iLeft > 0});
    }
}
