// system_page_ui.cpp -- see system_page_ui.h.
#include "system_page_ui.h"

#include "field_keys.h"
#include "file_gate.h"
#include "forge_system.h"
#include "game_content.h"
#include "game_helpers.h"
#include "game_names.h"
#include "game_settings.h"
#include "gameplay_debug.h"
#include "hub_system.h"
#include "localization.h"
#include "menu_rows.h"
#include "menu_state.h"
#include "player.h"
#include "run_state.h"
#include "save_system.h"
#include "shop_state.h"
#include "skill_system.h"
#include "story_system.h"
#include "text_keys.h"
#include "ui_state.h"
#include "walk_view3d.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

using namespace toms::game_detail;

bool toms::cSystemPageUi::f_RowLit(size_t l_nRow) const { return (int)l_nRow == m_oMenuState.m_iInGameMenuSel; }

void toms::cSystemPageUi::f_Build(toms::sUiMenu& l_oM) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oM.m_bVisible = true;
    l_oM.m_strYesLabel = l_oL.f_Tr(toms::MENU_TEXT::g_pszYes);
    l_oM.m_strNoLabel = l_oL.f_Tr(toms::MENU_TEXT::g_pszNo);
    l_oM.m_strCloseLabel = l_oL.f_Tr(toms::MENU_TEXT::g_pszBack);
    f_MainRows(l_oM);
    switch (m_oMenuState.m_eInGameMenuPage) {
        case eInGameMenuPage::Main: l_oM.m_strCloseLabel = l_oL.f_Tr(toms::INVENTORY_TEXT::g_pszClose); break;   // (page 0)
        case eInGameMenuPage::Settings: f_Settings(l_oM); break;
        case eInGameMenuPage::Skills: f_Skills(l_oM); break;
        case eInGameMenuPage::Forge: f_Forge(l_oM); break;
        case eInGameMenuPage::Hub: f_Village(l_oM); break;
    }
    f_Question(l_oM);
}

// The left list is always there; a page (Settings, Skills, Forge, Village) opens on the right,
// and while it is open the keyboard moves on its rows and the row that opened it stays lit.
void toms::cSystemPageUi::f_MainRows(toms::sUiMenu& l_oM) const {
    const toms::cLocale& l_oL = m_oLocale;
    auto l_vOrder = m_oUi.f_MainMenuOrder();
    int l_iLit = m_oMenuState.m_iInGameMenuSel;
    if (m_oMenuState.m_eInGameMenuPage == eInGameMenuPage::Settings) l_iLit = m_oUi.f_MainMenuRowIndex(eMainMenuRow::Settings);
    if (m_oMenuState.m_eInGameMenuPage == eInGameMenuPage::Skills)   l_iLit = m_oUi.f_MainMenuRowIndex(eMainMenuRow::Skills);
    if (m_oMenuState.m_eInGameMenuPage == eInGameMenuPage::Forge)    l_iLit = m_oUi.f_MainMenuRowIndex(eMainMenuRow::Forge);
    if (m_oMenuState.m_eInGameMenuPage == eInGameMenuPage::Hub)      l_iLit = m_oUi.f_MainMenuRowIndex(eMainMenuRow::Village);
    for (size_t l_nI = 0; l_nI < l_vOrder.size(); l_nI++) {
        toms::sUiRow l_oR;
        switch (l_vOrder[l_nI]) {
            case eMainMenuRow::Store:
                l_oR.m_strLabel = l_oL.f_Tr(toms::STORE_TEXT::g_pszIconLabel);
                l_oR.m_bEnabled = m_oShop.m_bStoreUnlocked;
                if (!m_oShop.m_bStoreUnlocked) l_oR.m_strSub = l_oL.f_Tr(toms::SYSTEM_TEXT::g_pszLocked);
                else if (m_oMenuState.m_bNewsStore) l_oR.m_strSub = "•";
                break;
            case eMainMenuRow::Save:        l_oR.m_strLabel = l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszRow); break;
            case eMainMenuRow::Settings:    l_oR.m_strLabel = l_oL.f_Tr(toms::MENU_TEXT::g_pszSettings); break;
            case eMainMenuRow::Debug:   // its window over the game (docs/gameplay/29 §2): on / off
                l_oR.m_strLabel = l_oL.f_Tr(toms::MENU_TEXT::g_pszDebugGameplay);
                l_oR.m_strSub = l_oL.f_Tr(m_oGameplayDebug.f_Shown() ? toms::SYSTEM_TEXT::g_pszOn : toms::SYSTEM_TEXT::g_pszOff);
                break;
            case eMainMenuRow::Skills:
                l_oR.m_strLabel = l_oL.f_Tr(toms::INGAME_MENU_TEXT::g_pszSkills);
                if (m_oRun.f_SkillPoints() > 0) l_oR.m_strSub = f_TrParam(l_oL.f_Tr(toms::SKILL_TEXT::g_pszPointsLabel), toms::field::g_pszN, std::to_string(m_oRun.f_SkillPoints()));
                break;
            case eMainMenuRow::Village:     l_oR.m_strLabel = l_oL.f_Tr(toms::INGAME_MENU_TEXT::g_pszVillage); break;
            case eMainMenuRow::Forge:       l_oR.m_strLabel = l_oL.f_Tr(toms::INGAME_MENU_TEXT::g_pszForge); break;
            case eMainMenuRow::Fullscreen:
                l_oR.m_strLabel = l_oL.f_Tr(toms::SYSTEM_TEXT::g_pszFullscreen);
                l_oR.m_strSub = l_oL.f_Tr(m_oMenuState.m_bFullscreenOn ? toms::SYSTEM_TEXT::g_pszOn : toms::SYSTEM_TEXT::g_pszOff);
                break;
            case eMainMenuRow::GiveUp: l_oR.m_strLabel = l_oL.f_Tr(toms::MENU_TEXT::g_pszGiveUp); break;
            case eMainMenuRow::BackToTitle: l_oR.m_strLabel = l_oL.f_Tr(toms::INGAME_MENU_TEXT::g_pszBackToTitle); break;
        }
        l_oR.m_bSelected = (int)l_nI == l_iLit;
        l_oM.m_vMainRows.push_back(l_oR);
    }
}

void toms::cSystemPageUi::f_Settings(toms::sUiMenu& l_oM) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oM.m_iPage = 1;
    l_oM.m_strHeader = l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszHeader);
    const auto& l_vLangs = l_oL.f_Languages();
    for (size_t l_nI = 0; l_nI < l_vLangs.size(); l_nI++)
        l_oM.m_vRows.push_back({std::string((int)l_nI == l_oL.f_LanguageIndex() ? "[x] " : "[ ] ") + l_vLangs[l_nI].m_strName, "", f_RowLit(l_nI), true});
    if (!l_oM.m_vRows.empty()) l_oM.m_vRows[0].m_strSection = l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszLanguage);   // section: language
    m_oUi.f_AppendArtStyleRows(l_oM.m_vRows, m_oMenuState.m_iInGameMenuSel - (int)l_vLangs.size());       // section: art style
    const size_t l_nCam = l_oM.m_vRows.size() - 1;                                  // section: other (from the next row)
    l_oM.m_vRows.push_back({l_oL.f_Tr(m_oSettings.m_bReduceEffects ? toms::SETTINGS_TEXT::g_pszReduceEffectsOn : toms::SETTINGS_TEXT::g_pszReduceEffectsOff),
                      "", f_RowLit(l_nCam + 1), true});   // docs/gameplay/15 §3.8
    l_oM.m_vRows[l_nCam + 1].m_strSection = l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszOtherSection);
    {   // the battle speed (17 I10): activating the row takes the next step
        char l_pszSpeed[16];
        std::snprintf(l_pszSpeed, sizeof l_pszSpeed, "%g", m_oSettings.m_fBattleSpeed);
        l_oM.m_vRows.push_back({f_TrParam(l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszBattleSpeed), toms::field::g_pszX, l_pszSpeed), "", f_RowLit(l_nCam + 2), true});
    }
    {   // the 3D battle (Q95): activating the row takes the next mode
        static const char* const l_arrKeys[3] = {toms::SETTINGS_TEXT::g_pszBattle3dFull, toms::SETTINGS_TEXT::g_pszBattle3dLight, toms::SETTINGS_TEXT::g_pszBattle3dOff};
        l_oM.m_vRows.push_back({l_oL.f_Tr(l_arrKeys[std::clamp(m_oSettings.m_iBattle3D, 0, 2)]), "", f_RowLit(l_nCam + 3), true});
    }
    {   // the view size (docs/gameplay/24): activating the row takes the next step
        char l_pszView[16];
        std::snprintf(l_pszView, sizeof l_pszView, "%g", m_oSettings.m_fViewScale);
        l_oM.m_vRows.push_back({f_TrParam(l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszViewScale), toms::field::g_pszX, l_pszView), "", f_RowLit(l_nCam + 4), true});
    }
    {   // section: Graphics (docs/engine/27), each row takes its option's next choice
        const size_t l_nFirst = l_oM.m_vRows.size();
        for (int l_iO = 0; l_iO < toms::gfx::g_iCount; l_iO++)
            l_oM.m_vRows.push_back({m_oWalkView.f_GfxRowText(l_iO), "", f_RowLit(l_nCam + 5 + (size_t)l_iO), true});
        l_oM.m_vRows[l_nFirst].m_strSection = l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszGraphicsSection);
    }
    // (the gameplay test switches: System > Debug: gameplay, its window over the game: f_DrawGameplayDebug)
    if (m_oFileGate.f_SettingsDownloadRowCount() > 0) {   // section: download format (the web, docs/engine/26 §4.6)
        static const char* const l_arrNames[3] = {toms::SETTINGS_TEXT::g_pszDownloadWebp, toms::SETTINGS_TEXT::g_pszDownloadAstc8,
                                                  toms::SETTINGS_TEXT::g_pszDownloadAstc6};
        const size_t l_nFirst = l_oM.m_vRows.size();
        const std::vector<int> l_vFormats = m_oFileGate.f_DownloadRows();   // a format this GPU cannot use is not a row
        for (size_t l_nR = 0; l_nR < l_vFormats.size(); l_nR++) {
            const int l_iF = std::clamp(l_vFormats[l_nR], 0, 2);
            l_oM.m_vRows.push_back({std::string(l_iF == m_oFileGate.f_DownloadFormatIndex() ? "[x] " : "[ ] ") + l_oL.f_Tr(l_arrNames[l_iF]),
                                    "", f_RowLit(l_nCam + 5 + toms::gfx::g_iCount + l_nR), true});
        }
        l_oM.m_vRows[l_nFirst].m_strSection = l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszDownloadSection);
    }
}

void toms::cSystemPageUi::f_Skills(toms::sUiMenu& l_oM) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oM.m_iPage = 2;
    l_oM.m_strHeader = l_oL.f_Tr(toms::INGAME_MENU_TEXT::g_pszSkills);
    l_oM.m_strSubheader = f_TrParam(l_oL.f_Tr(toms::SKILL_TEXT::g_pszPointsLabel), toms::field::g_pszN, std::to_string(m_oRun.f_SkillPoints()));
    auto l_vOrder = m_oStory.f_SkillMenuOrder();
    for (size_t l_nI = 0; l_nI < l_vOrder.size(); l_nI++) {
        const auto& l_oDef = m_oData.m_mapSkillDefs.at(l_vOrder[l_nI]);
        const bool l_bOwned = m_oRun.f_HasSkill(l_vOrder[l_nI]);
        const bool l_bUnlockable = !l_bOwned && toms::f_CanUnlockSkill(m_oData.m_mapSkillDefs, m_oRun.f_SkillsOwned(), m_oRun.f_SkillPoints(), l_vOrder[l_nI]);
        const std::string l_strMark = l_bOwned ? "[x] " : (l_bUnlockable ? "[ ] " : "[--] ");
        const std::string l_strName = l_oL.f_Field(l_oDef.m_jName);
        l_oM.m_vRows.push_back({l_bOwned ? l_strMark + l_strName
                                : f_TrParam(l_strMark + l_strName + " (" + l_oL.f_Tr(toms::SKILL_TEXT::g_pszCostSuffix) + ")", toms::field::g_pszN, std::to_string(l_oDef.m_iCost)),
                          "", f_RowLit(l_nI), l_bOwned || l_bUnlockable});
    }
}

void toms::cSystemPageUi::f_Forge(toms::sUiMenu& l_oM) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oM.m_iPage = 3;
    l_oM.m_strHeader = l_oL.f_Tr(toms::INGAME_MENU_TEXT::g_pszForge);
    l_oM.m_strSubheader = f_TrParam(l_oL.f_Tr(toms::FORGE_TEXT::g_pszGoldLabel), toms::field::g_pszN, std::to_string(m_oPl.m_iGold));
    auto l_vOrder = m_oStory.f_ForgeMenuOrder();
    for (size_t l_nI = 0; l_nI < l_vOrder.size(); l_nI++) {
        const auto& l_oDef = m_oData.m_mapForgeDefs.at(l_vOrder[l_nI]);
        const bool l_bKnown = std::find(m_oMeta.m_vForgeRecipesKnown.begin(), m_oMeta.m_vForgeRecipesKnown.end(), l_vOrder[l_nI]) !=
                           m_oMeta.m_vForgeRecipesKnown.end();
        const bool l_bCraftable = l_bKnown && toms::f_CanCraft(m_oData.m_mapForgeDefs, m_oMeta.m_vForgeRecipesKnown, m_oPl.m_vInv, m_oPl.m_iGold, l_vOrder[l_nI]);
        std::string l_strLabel = std::string(!l_bKnown ? "[--] " : (l_bCraftable ? "[ ] " : "[!] ")) +
                            (l_bKnown ? l_oL.f_Field(l_oDef.m_jName) : l_oL.f_Tr(toms::FORGE_TEXT::g_pszUnknownRecipe));
        if (l_bKnown) l_strLabel += " (" + std::to_string(l_oDef.m_iCostGold) + "g)";
        l_oM.m_vRows.push_back({l_strLabel, "", f_RowLit(l_nI), l_bCraftable});
    }
}

void toms::cSystemPageUi::f_Village(toms::sUiMenu& l_oM) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oM.m_iPage = 4;
    l_oM.m_strHeader = l_oL.f_Tr(toms::INGAME_MENU_TEXT::g_pszVillage);
    auto l_vOrder = m_oStory.f_HubMenuOrder();
    auto l_fnHasFlag = [this](const std::string& l_strF) { return m_oRun.f_Flag(l_strF); };
    for (size_t l_nI = 0; l_nI < l_vOrder.size(); l_nI++) {
        const bool l_bUnlocked = toms::f_HubLocationUnlocked(m_oData.m_mapHubDefs, l_fnHasFlag, l_vOrder[l_nI]);
        l_oM.m_vRows.push_back({std::string(l_bUnlocked ? "[ ] " : "[--] ") +
                          (l_bUnlocked ? l_oL.f_Field(m_oData.m_mapHubDefs.at(l_vOrder[l_nI]).m_jName) : l_oL.f_Tr(toms::HUB_TEXT::g_pszUnknownLocation)),
                          "", f_RowLit(l_nI), l_bUnlocked});
    }
}

void toms::cSystemPageUi::f_Question(toms::sUiMenu& l_oM) const {
    const toms::cLocale& l_oL = m_oLocale;
    if (m_oMenuState.m_bInGameLangConfirmOpen && m_oMenuState.m_bInGameConfirmIsGiveUp) {   // "give up this climb?" (docs/gameplay/30 §5)
        l_oM.m_bConfirmOpen = true;
        l_oM.m_strConfirmQuestion = l_oL.f_Tr(toms::MENU_TEXT::g_pszGiveUp);
        l_oM.m_strConfirmBody = l_oL.f_Tr(toms::MENU_TEXT::g_pszGiveUpConfirm);
        l_oM.m_bConfirmYes = m_oMenuState.m_bInGameLangConfirmYes;
    } else if (m_oMenuState.m_bInGameLangConfirmOpen && m_oMenuState.m_bInGameConfirmIsFormat) {   // "Download pictures as ASTC 6x6?" -- the game relaunches
        static const char* const l_arrNames[3] = {toms::SETTINGS_TEXT::g_pszDownloadWebp, toms::SETTINGS_TEXT::g_pszDownloadAstc8,
                                                  toms::SETTINGS_TEXT::g_pszDownloadAstc6};
        l_oM.m_bConfirmOpen = true;
        l_oM.m_strConfirmQuestion = f_TrParam(l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszDownloadConfirm), toms::field::g_pszFormat,
                                              l_oL.f_Tr(l_arrNames[std::clamp(m_oMenuState.m_iInGameLangConfirmIdx, 0, 2)]));
        l_oM.m_strConfirmBody = l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszDownloadRelaunch);
        l_oM.m_bConfirmYes = m_oMenuState.m_bInGameLangConfirmYes;
    } else if (m_oMenuState.m_bInGameLangConfirmOpen && m_oMenuState.m_bInGameConfirmIsStyle) {
        l_oM.m_bConfirmOpen = true;
        l_oM.m_strConfirmQuestion = f_TrParam(l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszStyleConfirm), toms::field::g_pszStyle, m_oUi.f_ArtStyleName(m_oMenuState.m_iInGameLangConfirmIdx));
        l_oM.m_strConfirmBody = l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszStyleApplyTitle);   // a run never changes look under the player
        l_oM.m_bConfirmYes = m_oMenuState.m_bInGameLangConfirmYes;
    } else if (m_oMenuState.m_bInGameLangConfirmOpen) {
        const auto& l_vLangs = l_oL.f_Languages();
        l_oM.m_bConfirmOpen = true;
        l_oM.m_strConfirmQuestion = f_TrParam(l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszLanguageConfirm), toms::field::g_pszLang,
                                     (m_oMenuState.m_iInGameLangConfirmIdx >= 0 && m_oMenuState.m_iInGameLangConfirmIdx < (int)l_vLangs.size())
                                     ? l_vLangs[m_oMenuState.m_iInGameLangConfirmIdx].m_strName : "");
        l_oM.m_bConfirmYes = m_oMenuState.m_bInGameLangConfirmYes;
    }
}
