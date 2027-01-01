// screens_ui.cpp -- see screens_ui.h.
#include "screens_ui.h"

#include "dialogue_state.h"
#include "ending_system.h"
#include "field_keys.h"
#include "game_content.h"
#include "game_helpers.h"
#include "game_names.h"
#include "hero_progress.h"
#include "item_book.h"
#include "localization.h"
#include "menu_state.h"
#include "mini_game.h"
#include "mini_game_state.h"
#include "overlays.h"
#include "owned_gear.h"
#include "player.h"
#include "render_iface.h"
#include "run_state.h"
#include "save_system.h"
#include "screen_size.h"
#include "shop_state.h"
#include "stair_links.h"   // f_FillText
#include "store_build.h"
#include "stage.h"
#include "story_system.h"
#include "text_keys.h"
#include "travel_state.h"
#include "ui_parts.h"
#include "ui_state.h"
#include "walk_state.h"
#include "walk_view3d.h"
#include "weapon_upgrade.h"

#include <glm/glm.hpp>

#include <algorithm>
#include <string>
#include <vector>

using namespace toms::game_detail;

void toms::cScreensUi::f_Ending(toms::sUiEnding& l_oE) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oE.m_bVisible = true;
    const toms::sEndingDefinition* l_pDef = nullptr;
    for (auto& l_oD : m_oData.m_oEndingsTable.m_vEndings) if (l_oD.m_strId == m_strActiveEndingId) { l_pDef = &l_oD; break; }
    l_oE.m_strName = l_pDef ? l_oL.f_Tr(l_pDef->m_strNameKey) : m_strActiveEndingId;
    l_oE.m_strText = l_pDef ? l_oL.f_Tr(l_pDef->m_strTextKey) : "";
    l_oE.m_bRebirth = m_oStory.f_RebirthOffered();
    l_oE.m_strRebirthLabel = l_oL.f_Tr(toms::ENDING_TEXT::g_pszRebirthButton);
    l_oE.m_strTitleLabel = l_oL.f_Tr(toms::ENDING_TEXT::g_pszTitleButton);
    l_oE.m_strHint = l_oL.f_Tr(toms::ENDING_TEXT::g_pszDismissHint);
}

void toms::cScreensUi::f_Hud(toms::sUiHud& l_oH) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oH.m_bVisible = !m_oMenuState.m_bInGameMenuOpen && !m_oOverlays.f_MainOpen();   // the player menu covers the screen; the main screen and its town are no floor
    l_oH.m_strTitleLine = l_oL.f_Tr(toms::GAME_TEXT::g_pszTitle) + " — " + m_oSt.m_strName + " (" + std::to_string(m_oSt.m_iIndex) + "/" +
                   std::to_string(m_iTotalStages) + ")";
    l_oH.m_fHpPct = f_Pct((float)m_oPl.m_iHp, (float)m_oProgress.f_EffectiveMaxHp());
    l_oH.m_strHpText = "HP " + std::to_string(m_oPl.m_iHp) + "/" + std::to_string(m_oProgress.f_EffectiveMaxHp());
    l_oH.m_strStatsLine = "ATK " + std::to_string(m_oProgress.f_EffectiveAtk()) + "   DEF " + std::to_string(m_oProgress.f_EffectiveDef()) + "   LV " + std::to_string(m_oPl.m_iLv);
    l_oH.m_strResLine = "GOLD " + std::to_string(m_oPl.m_iGold) + "   " + l_oL.f_Tr(toms::HUD_TEXT::g_pszCrystals) + " " + std::to_string(m_oPl.m_iCrystals) +
                 "   EXP " + std::to_string(m_oPl.m_iExp) + "   " + l_oL.f_Tr(toms::HUD_TEXT::g_pszKeys) +
                 " Y" + std::to_string(m_oPl.m_iKeyYellow) + " B" + std::to_string(m_oPl.m_iKeyBlue) + " R" +
                 std::to_string(m_oPl.m_iKeyRed);
    // The floor's story line: its intro, then its ambient lines as the player moves.
    l_oH.m_strFooter = m_oSt.m_strStoryNote;
    if (!m_oTravel.m_strStoryIntroKey.empty()) {
        const int l_iIdx = m_oUi.f_StoryLineIndex();
        const std::string& l_strKey = (l_iIdx == 0 || m_oTravel.m_vStoryAmbientKeys.empty())
                                 ? m_oTravel.m_strStoryIntroKey : m_oTravel.m_vStoryAmbientKeys[(size_t)(l_iIdx - 1) % m_oTravel.m_vStoryAmbientKeys.size()];
        std::string l_strTr = l_oL.f_Tr(l_strKey);
        if (!l_strTr.empty() && l_strTr.rfind(toms::key_prefix::g_pszStory, 0) != 0) l_oH.m_strFooter = l_strTr;
    }
    l_oH.m_strMenuLabel = l_oL.f_Tr(toms::INGAME_MENU_TEXT::g_pszTitle);
    l_oH.m_bMenuNews = m_oMenuState.m_bNewsStore || m_oMenuState.m_bNewsGear || m_oMenuState.m_bNewsEvents || m_oRun.f_SkillPoints() > 0;
    if (m_oTravel.m_fChapterCardMs > 0.0f && !m_oTravel.m_strChapterCardTitle.empty()) {
        l_oH.m_bChapterCard = true;
        l_oH.m_strChapterTitle = m_oTravel.m_strChapterCardTitle;
        l_oH.m_strChapterSub = m_oSt.m_strName;
        l_oH.m_fChapterAlpha = std::min(1.0f, m_oTravel.m_fChapterCardMs / 600.0f);
    }
    f_NamePlates(l_oH);
}

// Name plates over bosses and roamers: over the head of its sprite standing on the 3D floor.
void toms::cScreensUi::f_NamePlates(toms::sUiHud& l_oH) const {
    const glm::vec2 l_v2Screen = toms::f_ScreenSize(m_pRen);
    const float l_fScreenW = l_v2Screen.x, l_fScreenH = l_v2Screen.y;
    for (const auto& l_oE : m_oSt.m_vEntities) {
        if (!m_oWalk.m_bWalk3DOn || l_oE.m_bConsumed || !(l_oE.m_oFp.f_BossTier() || l_oE.m_bRoamer)) continue;
        if (m_oWalkView.f_FogSight(l_oE.m_iX + l_oE.m_oFp.m_iW * 0.5f, l_oE.m_iY + l_oE.m_oFp.m_iH * 0.5f) < 0.5f) continue;   // in the fog (docs/gameplay/28)
        const float l_fTall = m_oWalkView.f_Walk3DHeight("monster") * (float)l_oE.m_oFp.m_iH + 0.1f;
        bool l_bOk = false;
        const glm::vec2 l_v2P = m_oWalkView.f_Walk3DToDesign(glm::vec3(l_oE.m_iX + l_oE.m_oFp.m_iW * 0.5f, l_fTall, l_oE.m_iY + l_oE.m_oFp.m_iH - 0.45f), l_bOk);
        if (!l_bOk || l_v2P.x < 0 || l_v2P.x > l_fScreenW || l_v2P.y < 0 || l_v2P.y > l_fScreenH) continue;
        l_oH.m_vBanners.push_back({l_oE.m_strDisplayName.empty() ? l_oE.m_strId : l_oE.m_strDisplayName, l_v2P.x, l_v2P.y});
    }
}

void toms::cScreensUi::f_Stairs(toms::sUiStairs& l_oS) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oS.m_bVisible = true;
    l_oS.m_strQuestion = l_oL.f_Tr(m_oTravel.m_bStairsConfirmIsUp ? toms::STAIRS_TEXT::g_pszConfirmUp : toms::STAIRS_TEXT::g_pszConfirmDown);
    l_oS.m_strYesLabel = l_oL.f_Tr(toms::MENU_TEXT::g_pszYes) + " (Enter)";
    l_oS.m_strNoLabel = l_oL.f_Tr(toms::MENU_TEXT::g_pszNo) + " (Esc)";
}

void toms::cScreensUi::f_StageSelect(toms::sUiStageSelect& l_oS) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oS.m_bVisible = true;
    l_oS.m_strTitle = l_oL.f_Tr(toms::STAGESELECT_TEXT::g_pszTitle);
    l_oS.m_strHint = l_oL.f_Tr(m_oTravel.m_bStageSelectTest ? toms::STAGESELECT_TEXT::g_pszTestHint : toms::STAGESELECT_TEXT::g_pszHint);
    l_oS.m_strCloseLabel = l_oL.f_Tr(toms::INVENTORY_TEXT::g_pszClose);
    for (size_t l_nI = 0; l_nI < m_oTravel.m_vStageList.size(); l_nI++) {
        const sStageInfo& l_oInfo = m_oTravel.m_vStageList[l_nI];
        auto l_fnHas = [&](const std::string& l_strId) {
            return std::find(m_oMeta.m_vUnlockedStages.begin(), m_oMeta.m_vUnlockedStages.end(), l_strId) != m_oMeta.m_vUnlockedStages.end();
        };
        const bool l_bReached = l_fnHas(l_oInfo.m_strId);
        const bool l_bLocked = !m_oTravel.m_bStageSelectTest && l_oInfo.m_iIndex > 1 && l_nI > 0 && !l_fnHas(m_oTravel.m_vStageList[l_nI - 1].m_strId);
        toms::sUiRow l_oR;
        l_oR.m_strLabel = std::to_string(l_oInfo.m_iIndex) + ". " + l_oInfo.m_strName;
        if (l_bReached) l_oR.m_strLabel += "  " + l_oL.f_Tr(toms::STAGESELECT_TEXT::g_pszReachedTag);
        else if (!l_bLocked) l_oR.m_strLabel += "  " + l_oL.f_Tr(toms::STAGESELECT_TEXT::g_pszNewTag);
        l_oR.m_bEnabled = !l_bLocked;
        l_oR.m_strSub = l_bLocked ? f_TrParam(l_oL.f_Tr(toms::STAGESELECT_TEXT::g_pszLockedHint), toms::field::g_pszFloor, std::to_string(l_oInfo.m_iIndex - 1)) : "";
        if (!l_oInfo.m_strPreview.empty()) l_oR.m_strSub += (l_oR.m_strSub.empty() ? "" : "   ") + l_oInfo.m_strPreview;
        l_oS.m_vRows.push_back(l_oR);
    }
}

void toms::cScreensUi::f_MiniGame(toms::sUiMiniGame& l_oM) const {
    const toms::cLocale& l_oL = m_oLocale;
    if (const toms::sMiniGameDef* l_pDef = m_oMiniGames.f_Find(m_oMiniGame.m_strId)) {
        l_oM.m_bVisible = true;
        l_oM.m_strTitle = l_oL.f_Field(l_pDef->m_jTitle);
        l_oM.m_strText = l_oL.f_Field(l_pDef->m_jText);
        l_oM.m_bRunning = m_oMiniGame.m_iPhase == 1;
        l_oM.m_bDone = m_oMiniGame.m_iPhase == 2;
        const std::string l_strUnit = l_oL.f_Tr(l_pDef->m_strCurrency == "crystals" ? toms::MINIGAME_TEXT::g_pszCrystals : toms::MINIGAME_TEXT::g_pszGold);
        const bool l_bStory = !l_pDef->m_jWonDo.is_null();   // the story goes on by it: nothing is earned
        const bool l_bWon = m_oStory.f_MiniGameWon();
        l_oM.m_strPrompt = l_oM.m_bRunning ? l_oL.f_Tr(toms::BATTLE_TEXT::g_pszComboPromptRun)
                             : l_bStory ? l_oL.f_Tr(toms::MINIGAME_TEXT::g_pszHoldRule)
                             : f_TrParam(f_TrParam(f_TrParam(l_oL.f_Tr(toms::MINIGAME_TEXT::g_pszRule), toms::field::g_pszN, std::to_string(l_pDef->m_iPerHit)), toms::field::g_pszUnit, l_strUnit),
                                       "bonus", std::to_string(l_pDef->m_iBonusAll));
        l_oM.m_strButtonLabel = l_oL.f_Tr(l_oM.m_bDone ? toms::MINIGAME_TEXT::g_pszClose : l_oM.m_bRunning ? toms::BATTLE_TEXT::g_pszComboTap : toms::MINIGAME_TEXT::g_pszStart);
        l_oM.m_strCloseLabel = l_oL.f_Tr(toms::MINIGAME_TEXT::g_pszClose);
        if (l_oM.m_bDone)
            l_oM.m_strResult = l_bStory ? l_oL.f_Tr(l_bWon ? toms::MINIGAME_TEXT::g_pszHeld : toms::MINIGAME_TEXT::g_pszSlipped)
                : m_oMiniGame.m_iReward > 0
                ? f_TrParam(f_TrParam(l_oL.f_Tr(toms::MINIGAME_TEXT::g_pszResult), toms::field::g_pszN, std::to_string(m_oMiniGame.m_iReward)), toms::field::g_pszUnit, l_strUnit)
                : l_oL.f_Tr(toms::MINIGAME_TEXT::g_pszResultNone);
        if (l_oM.m_bRunning) {
            l_oM.m_fMarker = 100.0f * m_oMiniGame.m_oPlay.f_Marker();
            for (size_t l_nI = 0; l_nI < m_oMiniGame.m_oPlay.f_PointsAt().size(); l_nI++)
                l_oM.m_vPoints.push_back({100.0f * m_oMiniGame.m_oPlay.f_PointsAt()[l_nI], (bool)m_oMiniGame.m_oPlay.f_PointsHit()[l_nI]});
        } else {
            const int l_iN = l_pDef->m_oPlay.m_iPoints;
            for (int l_iI = 0; l_iI < l_iN; l_iI++)
                l_oM.m_vPoints.push_back({100.0f * float(l_iI + 1) / float(l_iN + 1), l_oM.m_bDone && l_iI < m_oMiniGame.m_oPlay.f_Result().m_iHits});
        }
    }
}

void toms::cScreensUi::f_Dialogue(toms::sUiDialogue& l_oD) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oD.m_bVisible = true;
    l_oD.m_fScale = m_fUiScale;
    // The box spans the canvas width minus 40 px a side and scales about its bottom centre; scaled up (phones) it is
    // narrowed first, so it keeps that width on screen instead of running off both edges.
    const float l_fCw = toms::f_ScreenSize(m_pRen).x;
    l_oD.m_fSide = (l_fCw - (l_fCw - 80.0f) / std::max(1.0f, m_fUiScale)) * 0.5f;
    l_oD.m_strSpeaker = m_oDlg.m_strDlgSpeaker;
    if (m_oDlg.m_jDlgData.contains(toms::field::g_pszNodes) && m_oDlg.m_jDlgData[toms::field::g_pszNodes].contains(m_oDlg.m_strDlgNode) && m_oDlg.m_jDlgData[toms::field::g_pszNodes][m_oDlg.m_strDlgNode].contains(toms::field::g_pszText))
        l_oD.m_strText = f_TrParam(l_oL.f_Field(m_oDlg.m_jDlgData[toms::field::g_pszNodes][m_oDlg.m_strDlgNode][toms::field::g_pszText]),
                                   toms::field::g_pszWeapons, m_oStory.f_TrialWeaponsAbout());   // {weapons}: the trial's weapons, one a line
    for (size_t l_nI = 0; l_nI < m_oDlg.m_vDlgChoices.size(); l_nI++)
        l_oD.m_vChoices.push_back({m_oDlg.m_vDlgChoices[l_nI].m_strLabel, "", (int)l_nI == m_oDlg.m_iDlgSel, true});
}

void toms::cScreensUi::f_Store(toms::sUiStore& l_oS) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oS.m_bVisible = true;
    l_oS.m_strTitle = l_oL.f_Field(m_oShop.m_jStoreTitle);
    l_oS.m_strHint = l_oL.f_Tr(toms::STORE_TEXT::g_pszControlsHint);
    l_oS.m_strGoldLabel = l_oL.f_Tr(toms::STORE_TEXT::g_pszGoldLabel);
    l_oS.m_strCloseLabel = l_oL.f_Tr(toms::INVENTORY_TEXT::g_pszClose);
    l_oS.m_strEffectLabel = l_oL.f_Tr(toms::STORE_TEXT::g_pszEffectLabel);
    l_oS.m_strPriceLabel = l_oL.f_Tr(toms::STORE_TEXT::g_pszPriceLabel);
    l_oS.m_strBuyLabel = l_oL.f_Tr(toms::STORE_TEXT::g_pszBuyButton);
    l_oS.m_iGold = m_oPl.m_iGold;
    static const char* l_arrTabKeys[5] = {toms::STORE_TEXT::g_pszTabPotion, toms::STORE_TEXT::g_pszTabWeapon, toms::STORE_TEXT::g_pszTabArmor, toms::STORE_TEXT::g_pszTabTalent,
                                          toms::STORE_TEXT::g_pszTabSell};
    for (int l_iI = 0; l_iI < 5; l_iI++) l_oS.m_vTabs.push_back({l_oL.f_Tr(l_arrTabKeys[l_iI]), l_iI == m_oShop.m_iStoreTab});
    if (m_oShop.m_iStoreTab == cGameUi::m_iStoreSellTab) {   // the Sell tab (docs/gameplay/30 §3): what is carried, its count, its price
        l_oS.m_strBuyLabel = l_oL.f_Tr(toms::STORE_TEXT::g_pszSell);
        const std::vector<std::string> l_vSell = m_oUi.f_SellRows();
        if (l_vSell.empty()) l_oS.m_strHint = l_oL.f_Tr(toms::STORE_TEXT::g_pszSellEmpty);
        for (size_t l_nI = 0; l_nI < l_vSell.size(); l_nI++) {
            toms::sUiStoreItem l_oIt;
            l_oIt.m_strIcon = m_oUi.f_ItemSprite(l_vSell[l_nI]);
            l_oIt.m_strName = m_oItems.f_Name(l_vSell[l_nI], m_oLocale);
            l_oIt.m_strDesc = m_oItems.f_Desc(l_vSell[l_nI], m_oLocale);
            l_oIt.m_strStatus = f_TrParam(l_oL.f_Tr(toms::STORE_TEXT::g_pszOwned), toms::field::g_pszN, std::to_string(toms::f_CountItem(m_oPl.m_vInv, l_vSell[l_nI])));
            l_oIt.m_strPrice = std::to_string(m_oUi.f_SellPrice(l_vSell[l_nI]));
            l_oIt.m_bSelected = (int)l_nI == m_oShop.m_iStoreSel;
            l_oS.m_vItems.push_back(l_oIt);
        }
    }
    const std::vector<int> l_vIdx = m_oUi.f_StoreTabIndices();
    for (size_t l_nI = 0; l_nI < l_vIdx.size(); l_nI++) {
        const sStoreItemDef& l_oD = m_oShop.m_vStoreItems[l_vIdx[l_nI]];
        const bool l_bGear = m_oProgress.f_IsGearType(m_oItems.f_Type(l_oD.m_strId));
        const bool l_bOwned = l_bGear && std::find(m_oGear.f_Owned().begin(), m_oGear.f_Owned().end(), l_oD.m_strId) != m_oGear.f_Owned().end();
        toms::sUiStoreItem l_oIt;
        l_oIt.m_strIcon = m_oUi.f_ItemSprite(l_oD.m_strId);
        l_oIt.m_strName = m_oItems.f_Name(l_oD.m_strId, m_oLocale);
        l_oIt.m_strDesc = m_oItems.f_Desc(l_oD.m_strId, m_oLocale);
        l_oIt.m_strEffect = m_oUi.f_ItemEffectSummary(l_oD.m_strId);
        if (const std::string l_strFrom = m_oUi.f_WeaponDamageFrom(l_oD.m_strId); !l_strFrom.empty())
            l_oIt.m_strEffect += (l_oIt.m_strEffect.empty() ? "" : " • ") + l_oL.f_Tr(toms::ATTR_GUIDE_TEXT::g_pszDamageFrom) + ": " + l_strFrom;
        l_oIt.m_bEquipped = l_bGear && (l_oD.m_strId == m_oGear.f_Equipped().m_strWeaponId || l_oD.m_strId == m_oGear.f_Equipped().m_strArmorId || l_oD.m_strId == m_oGear.f_Equipped().m_strTalentId);
        l_oIt.m_strStatus = l_bGear ? l_oL.f_Tr(l_oIt.m_bEquipped ? toms::STORE_TEXT::g_pszEquipped : toms::STORE_TEXT::g_pszTapToEquip)
                         : l_oL.f_Tr(toms::STORE_TEXT::g_pszPurchasedLabel) + " x" + std::to_string(l_oD.m_iPurchases);
        l_oIt.m_strPrice = l_bOwned ? "-" : std::to_string(l_oD.f_LiveCost());
        l_oIt.m_bLocked = m_oUi.f_StoreLocked(l_oD);   // built from a material not got yet (store_build.h): what it needs
        if (l_oIt.m_bLocked && m_oUi.f_StoreWaitsForTown(l_oD)) l_oIt.m_strStatus = toms::f_FillText(l_oL.f_Tr(toms::STORE_TEXT::g_pszTownNeedStatus), {{toms::field::g_pszName, l_oL.f_Field(l_oD.m_jTownTitle)}});
        else if (l_oIt.m_bLocked) {   // the first item short, and how many more kinds (Q221)
            const std::vector<toms::sStoreBuildMissing> l_vMiss = toms::f_StoreBuildMissing(l_oD.m_oBuild, m_oPl.m_vInv);
            const std::string l_strFirst = l_vMiss.empty() ? std::string() : m_oItems.f_Name(l_vMiss.front().m_oNeed.m_strItem, m_oLocale);
            l_oIt.m_strStatus = l_vMiss.size() > 1
                ? toms::f_FillText(l_oL.f_Tr(toms::STORE_TEXT::g_pszBuildNeedStatusMore), {{toms::field::g_pszMaterial, l_strFirst}, {toms::field::g_pszCount, std::to_string(l_vMiss.size())}})
                : toms::f_FillText(l_oL.f_Tr(toms::STORE_TEXT::g_pszBuildNeedStatus), {{toms::field::g_pszMaterial, l_strFirst}});
        }
        l_oIt.m_bSelected = (int)l_nI == m_oShop.m_iStoreSel;
        l_oS.m_vItems.push_back(l_oIt);
    }
}
