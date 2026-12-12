// game_ui.cpp -- see game_ui.h.
#include "perf.h"   // toms::perf: the performance checker (F4)
#include "ui_names.h"     // toms::ui: the names the .rml / .rcss files use
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_ui.h"

#include "game.h"
#include "rml_ui.h"

#include <RmlUi/Core.h>

#include <cstring>
#include <filesystem>

namespace toms::next {

namespace {

// Which document shows when, by its key in assets/media/resources.json (res_keys.h). Order = load order; the stacking
// itself is each document's `z-index` in its .rcss (the overlay document is always on top).
struct sDocSpec { const char* m_pszKey; bool (*m_fnVisible)(const toms::sUiState&); };
const sDocSpec g_arrDocs[] = {
    {toms::key::g_pszUiHud,          [](const toms::sUiState& l_oS) { return l_oS.m_oHud.m_bVisible; }},
    {toms::key::g_pszUiBattle,       [](const toms::sUiState& l_oS) { return l_oS.m_oBattle.m_bVisible; }},
    {toms::key::g_pszUiDialogue,     [](const toms::sUiState& l_oS) { return l_oS.m_oDialogue.m_bVisible; }},
    {toms::key::g_pszUiStore,        [](const toms::sUiState& l_oS) { return l_oS.m_oStore.m_bVisible; }},
    {toms::key::g_pszUiStageSelect,  [](const toms::sUiState& l_oS) { return l_oS.m_oStageSelect.m_bVisible; }},
    {toms::key::g_pszUiMain,         [](const toms::sUiState& l_oS) { return l_oS.m_oMain.m_bVisible; }},
    {toms::key::g_pszUiPlayer,       [](const toms::sUiState& l_oS) { return l_oS.m_oPlayer.m_bVisible; }},
    {toms::key::g_pszUiSaveload,     [](const toms::sUiState& l_oS) { return l_oS.m_oSaveload.m_bVisible; }},
    {toms::key::g_pszUiDialogs,      [](const toms::sUiState& l_oS) { return l_oS.m_oStairs.m_bVisible || l_oS.m_oStore.m_bUnlockedDialog || l_oS.m_oNotice.m_bVisible; }},
    {toms::key::g_pszUiTitle,        [](const toms::sUiState& l_oS) { return l_oS.m_oTitle.m_bVisible; }},
    {toms::key::g_pszUiEnding,       [](const toms::sUiState& l_oS) { return l_oS.m_oEnding.m_bVisible; }},
    {toms::key::g_pszUiMinigame,     [](const toms::sUiState& l_oS) { return l_oS.m_oMinigame.m_bVisible; }},
    {toms::key::g_pszUiOverlay,      [](const toms::sUiState&)   { return true; }},
};

// Registers every UiState type with the data model. Member names are the ones the .rml files use.
void f_RegisterTypes(Rml::DataModelConstructor& l_oC) {
    using namespace toms;
    l_oC.RegisterArray<std::vector<std::string>>();
    l_oC.RegisterArray<std::vector<int>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiRow>()) {
        l_oS.RegisterMember(toms::ui::g_pszLabel, &sUiRow::m_strLabel);
        l_oS.RegisterMember(toms::ui::g_pszSub, &sUiRow::m_strSub);
        l_oS.RegisterMember(toms::ui::g_pszSelected, &sUiRow::m_bSelected);
        l_oS.RegisterMember(toms::ui::g_pszEnabled, &sUiRow::m_bEnabled);
        l_oS.RegisterMember(toms::ui::g_pszSection, &sUiRow::m_strSection);
        l_oS.RegisterMember(toms::ui::g_pszExtra, &sUiRow::m_bExtra);
    }
    l_oC.RegisterArray<std::vector<sUiRow>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiBanner>()) {
        l_oS.RegisterMember(toms::ui::g_pszText, &sUiBanner::m_strText);
        l_oS.RegisterMember(toms::ui::g_pszX, &sUiBanner::m_fX);
        l_oS.RegisterMember(toms::ui::g_pszY, &sUiBanner::m_fY);
    }
    l_oC.RegisterArray<std::vector<sUiBanner>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiTitle>()) {
        l_oS.RegisterMember(toms::ui::g_pszVisible, &sUiTitle::m_bVisible);
        l_oS.RegisterMember(toms::ui::g_pszScene, &sUiTitle::m_bScene);
        l_oS.RegisterMember(toms::ui::g_pszTitle, &sUiTitle::m_strTitle);
        l_oS.RegisterMember(toms::ui::g_pszSubtitle, &sUiTitle::m_strSubtitle);
        l_oS.RegisterMember(toms::ui::g_pszVersion, &sUiTitle::m_strVersion);
        l_oS.RegisterMember(toms::ui::g_pszHint, &sUiTitle::m_strHint);
        l_oS.RegisterMember(toms::ui::g_pszPage, &sUiTitle::m_iPage);
        l_oS.RegisterMember(toms::ui::g_pszHeader, &sUiTitle::m_strHeader);
        l_oS.RegisterMember(toms::ui::g_pszSubheader, &sUiTitle::m_strSubheader);
        l_oS.RegisterMember(toms::ui::g_pszRows, &sUiTitle::m_vRows);
        l_oS.RegisterMember(toms::ui::g_pszShowBack, &sUiTitle::m_bShowBack);
        l_oS.RegisterMember(toms::ui::g_pszBackLabel, &sUiTitle::m_strBackLabel);
        l_oS.RegisterMember(toms::ui::g_pszShowEmptyHint, &sUiTitle::m_bShowEmptyHint);
        l_oS.RegisterMember(toms::ui::g_pszEmptyHint, &sUiTitle::m_strEmptyHint);
        l_oS.RegisterMember(toms::ui::g_pszConfirmOpen, &sUiTitle::m_bConfirmOpen);
        l_oS.RegisterMember(toms::ui::g_pszConfirmQuestion, &sUiTitle::m_strConfirmQuestion);
        l_oS.RegisterMember(toms::ui::g_pszConfirmBody, &sUiTitle::m_strConfirmBody);
        l_oS.RegisterMember(toms::ui::g_pszYesLabel, &sUiTitle::m_strYesLabel);
        l_oS.RegisterMember(toms::ui::g_pszNoLabel, &sUiTitle::m_strNoLabel);
        l_oS.RegisterMember(toms::ui::g_pszConfirmYes, &sUiTitle::m_bConfirmYes);
    }
    if (auto l_oS = l_oC.RegisterStruct<sUiHud>()) {
        l_oS.RegisterMember(toms::ui::g_pszVisible, &sUiHud::m_bVisible);
        l_oS.RegisterMember(toms::ui::g_pszTitleLine, &sUiHud::m_strTitleLine);
        l_oS.RegisterMember(toms::ui::g_pszHpPct, &sUiHud::m_fHpPct);
        l_oS.RegisterMember(toms::ui::g_pszHpText, &sUiHud::m_strHpText);
        l_oS.RegisterMember(toms::ui::g_pszStatsLine, &sUiHud::m_strStatsLine);
        l_oS.RegisterMember(toms::ui::g_pszResLine, &sUiHud::m_strResLine);
        l_oS.RegisterMember(toms::ui::g_pszFooter, &sUiHud::m_strFooter);
        l_oS.RegisterMember(toms::ui::g_pszMenuLabel, &sUiHud::m_strMenuLabel);
        l_oS.RegisterMember(toms::ui::g_pszMenuNews, &sUiHud::m_bMenuNews);
        l_oS.RegisterMember(toms::ui::g_pszChapterCard, &sUiHud::m_bChapterCard);
        l_oS.RegisterMember(toms::ui::g_pszChapterTitle, &sUiHud::m_strChapterTitle);
        l_oS.RegisterMember(toms::ui::g_pszChapterSub, &sUiHud::m_strChapterSub);
        l_oS.RegisterMember(toms::ui::g_pszChapterAlpha, &sUiHud::m_fChapterAlpha);
        l_oS.RegisterMember(toms::ui::g_pszBanners, &sUiHud::m_vBanners);
    }
    if (auto l_oS = l_oC.RegisterStruct<sUiPowerBar>()) {
        l_oS.RegisterMember(toms::ui::g_pszPrompt, &sUiPowerBar::m_strPrompt);
        l_oS.RegisterMember(toms::ui::g_pszButtonLabel, &sUiPowerBar::m_strButtonLabel);
        l_oS.RegisterMember(toms::ui::g_pszCooling, &sUiPowerBar::m_bCooling);
        l_oS.RegisterMember(toms::ui::g_pszRedL, &sUiPowerBar::m_fRedL);
        l_oS.RegisterMember(toms::ui::g_pszBlueL, &sUiPowerBar::m_fBlueL);
        l_oS.RegisterMember(toms::ui::g_pszGreen, &sUiPowerBar::m_fGreen);
        l_oS.RegisterMember(toms::ui::g_pszBlueR, &sUiPowerBar::m_fBlueR);
        l_oS.RegisterMember(toms::ui::g_pszRedR, &sUiPowerBar::m_fRedR);
        l_oS.RegisterMember(toms::ui::g_pszMarker, &sUiPowerBar::m_fMarker);
    }
    if (auto l_oS = l_oC.RegisterStruct<sUiComboPoint>()) {
        l_oS.RegisterMember(toms::ui::g_pszPos, &sUiComboPoint::m_fPos);
        l_oS.RegisterMember(toms::ui::g_pszHit, &sUiComboPoint::m_bHit);
        l_oS.RegisterMember(toms::ui::g_pszNear, &sUiComboPoint::m_bNear);
    }
    l_oC.RegisterArray<std::vector<sUiComboPoint>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiCombo>()) {
        l_oS.RegisterMember(toms::ui::g_pszPrompt, &sUiCombo::m_strPrompt);
        l_oS.RegisterMember(toms::ui::g_pszButtonLabel, &sUiCombo::m_strButtonLabel);
        l_oS.RegisterMember(toms::ui::g_pszLevelText, &sUiCombo::m_strLevelText);
        l_oS.RegisterMember(toms::ui::g_pszRunning, &sUiCombo::m_bRunning);
        l_oS.RegisterMember(toms::ui::g_pszCooling, &sUiCombo::m_bCooling);
        l_oS.RegisterMember(toms::ui::g_pszWaiting, &sUiCombo::m_bWaiting);
        l_oS.RegisterMember(toms::ui::g_pszChargePct, &sUiCombo::m_fChargePct);
        l_oS.RegisterMember(toms::ui::g_pszMarker, &sUiCombo::m_fMarker);
        l_oS.RegisterMember(toms::ui::g_pszPoints, &sUiCombo::m_vPoints);
    }
    if (auto l_oS = l_oC.RegisterStruct<sUiMiniGame>()) {
        l_oS.RegisterMember(toms::ui::g_pszVisible, &sUiMiniGame::m_bVisible);
        l_oS.RegisterMember(toms::ui::g_pszTitle, &sUiMiniGame::m_strTitle);
        l_oS.RegisterMember(toms::ui::g_pszText, &sUiMiniGame::m_strText);
        l_oS.RegisterMember(toms::ui::g_pszPrompt, &sUiMiniGame::m_strPrompt);
        l_oS.RegisterMember(toms::ui::g_pszButtonLabel, &sUiMiniGame::m_strButtonLabel);
        l_oS.RegisterMember(toms::ui::g_pszResult, &sUiMiniGame::m_strResult);
        l_oS.RegisterMember(toms::ui::g_pszCloseLabel, &sUiMiniGame::m_strCloseLabel);
        l_oS.RegisterMember(toms::ui::g_pszRunning, &sUiMiniGame::m_bRunning);
        l_oS.RegisterMember(toms::ui::g_pszDone, &sUiMiniGame::m_bDone);
        l_oS.RegisterMember(toms::ui::g_pszMarker, &sUiMiniGame::m_fMarker);
        l_oS.RegisterMember(toms::ui::g_pszPoints, &sUiMiniGame::m_vPoints);
    }
    if (auto l_oS = l_oC.RegisterStruct<sUiPopup>()) {
        l_oS.RegisterMember(toms::ui::g_pszText, &sUiPopup::m_strText);
        l_oS.RegisterMember(toms::ui::g_pszX, &sUiPopup::m_fX);
        l_oS.RegisterMember(toms::ui::g_pszY, &sUiPopup::m_fY);
        l_oS.RegisterMember(toms::ui::g_pszOpacity, &sUiPopup::m_fOpacity);
        l_oS.RegisterMember(toms::ui::g_pszStyle, &sUiPopup::m_strStyle);
    }
    l_oC.RegisterArray<std::vector<sUiPopup>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiGauntletStep>()) {
        l_oS.RegisterMember(toms::ui::g_pszSprite, &sUiGauntletStep::m_strSprite);
        l_oS.RegisterMember(toms::ui::g_pszName, &sUiGauntletStep::m_strName);
        l_oS.RegisterMember(toms::ui::g_pszState, &sUiGauntletStep::m_strState);
        l_oS.RegisterMember(toms::ui::g_pszBoss, &sUiGauntletStep::m_bBoss);
    }
    l_oC.RegisterArray<std::vector<sUiGauntletStep>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiBattleCell>()) {
        l_oS.RegisterMember(toms::ui::g_pszX, &sUiBattleCell::m_fX);
        l_oS.RegisterMember(toms::ui::g_pszY, &sUiBattleCell::m_fY);
        l_oS.RegisterMember(toms::ui::g_pszW, &sUiBattleCell::m_fW);
        l_oS.RegisterMember(toms::ui::g_pszH, &sUiBattleCell::m_fH);
        l_oS.RegisterMember(toms::ui::g_pszSkew, &sUiBattleCell::m_fSkew);
        l_oS.RegisterMember(toms::ui::g_pszHere, &sUiBattleCell::m_bHere);
        l_oS.RegisterMember(toms::ui::g_pszDanger, &sUiBattleCell::m_bDanger);
        l_oS.RegisterMember(toms::ui::g_pszFill, &sUiBattleCell::m_fFill);
    }
    l_oC.RegisterArray<std::vector<sUiBattleCell>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiTouchItem>()) {
        l_oS.RegisterMember(toms::ui::g_pszCls, &sUiTouchItem::m_strCls);
        l_oS.RegisterMember(toms::ui::g_pszX, &sUiTouchItem::m_fX);
        l_oS.RegisterMember(toms::ui::g_pszY, &sUiTouchItem::m_fY);
        l_oS.RegisterMember(toms::ui::g_pszW, &sUiTouchItem::m_fW);
        l_oS.RegisterMember(toms::ui::g_pszH, &sUiTouchItem::m_fH);
        l_oS.RegisterMember(toms::ui::g_pszRot, &sUiTouchItem::m_fRot);
        l_oS.RegisterMember(toms::ui::g_pszRadius, &sUiTouchItem::m_fRadius);
        l_oS.RegisterMember(toms::ui::g_pszOpacity, &sUiTouchItem::m_fOpacity);
        l_oS.RegisterMember(toms::ui::g_pszText, &sUiTouchItem::m_strText);
    }
    l_oC.RegisterArray<std::vector<sUiTouchItem>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiFoe>()) {
        l_oS.RegisterMember(toms::ui::g_pszSprite, &sUiFoe::m_strSprite);
        l_oS.RegisterMember(toms::ui::g_pszAnim, &sUiFoe::m_bAnim);
        l_oS.RegisterMember(toms::ui::g_pszHpPct, &sUiFoe::m_fHpPct);
        l_oS.RegisterMember(toms::ui::g_pszHpText, &sUiFoe::m_strHpText);
        l_oS.RegisterMember(toms::ui::g_pszName, &sUiFoe::m_strName);
        l_oS.RegisterMember(toms::ui::g_pszHpLine, &sUiFoe::m_strHpLine);
        l_oS.RegisterMember(toms::ui::g_pszTarget, &sUiFoe::m_bTarget);
        l_oS.RegisterMember(toms::ui::g_pszDown, &sUiFoe::m_bDown);
        l_oS.RegisterMember(toms::ui::g_pszIntent, &sUiFoe::m_strIntent);
        l_oS.RegisterMember(toms::ui::g_pszIntentKind, &sUiFoe::m_strIntentKind);
        l_oS.RegisterMember(toms::ui::g_pszIntentPct, &sUiFoe::m_fIntentPct);
        l_oS.RegisterMember(toms::ui::g_pszBreakPct, &sUiFoe::m_fBreakPct);
        l_oS.RegisterMember(toms::ui::g_pszMpOn, &sUiFoe::m_bMpOn);
        l_oS.RegisterMember(toms::ui::g_pszMpPct, &sUiFoe::m_fMpPct);
        l_oS.RegisterMember(toms::ui::g_pszMpReady, &sUiFoe::m_bMpReady);
        l_oS.RegisterMember(toms::ui::g_pszWarn, &sUiFoe::m_bWarn);
        l_oS.RegisterMember(toms::ui::g_pszHeadX, &sUiFoe::m_fHeadX);
        l_oS.RegisterMember(toms::ui::g_pszHeadY, &sUiFoe::m_fHeadY);
    }
    l_oC.RegisterArray<std::vector<sUiFoe>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiBattle>()) {
        l_oS.RegisterMember(toms::ui::g_pszVisible, &sUiBattle::m_bVisible);
        l_oS.RegisterMember(toms::ui::g_pszActive, &sUiBattle::m_bActive);
        l_oS.RegisterMember(toms::ui::g_pszTitle, &sUiBattle::m_strTitle);
        l_oS.RegisterMember(toms::ui::g_pszPlayerSprite, &sUiBattle::m_strPlayerSprite);
        l_oS.RegisterMember(toms::ui::g_pszPlayerAnim, &sUiBattle::m_bPlayerAnim);
        l_oS.RegisterMember(toms::ui::g_pszEnemyAnim, &sUiBattle::m_bEnemyAnim);
        l_oS.RegisterMember(toms::ui::g_pszEnemySprite, &sUiBattle::m_strEnemySprite);
        l_oS.RegisterMember(toms::ui::g_pszPlayerHpPct, &sUiBattle::m_fPlayerHpPct);
        l_oS.RegisterMember(toms::ui::g_pszEnemyHpPct, &sUiBattle::m_fEnemyHpPct);
        l_oS.RegisterMember(toms::ui::g_pszPlayerHpText, &sUiBattle::m_strPlayerHpText);
        l_oS.RegisterMember(toms::ui::g_pszEnemyHpText, &sUiBattle::m_strEnemyHpText);
        l_oS.RegisterMember(toms::ui::g_pszLog, &sUiBattle::m_strLog);
        l_oS.RegisterMember(toms::ui::g_pszContinueHint, &sUiBattle::m_strContinueHint);
        l_oS.RegisterMember(toms::ui::g_pszClockLabel, &sUiBattle::m_strClockLabel);
        l_oS.RegisterMember(toms::ui::g_pszClockPct, &sUiBattle::m_fClockPct);
        l_oS.RegisterMember(toms::ui::g_pszAttack, &sUiBattle::m_oAttack);
        l_oS.RegisterMember(toms::ui::g_pszDefense, &sUiBattle::m_oDefense);
        l_oS.RegisterMember(toms::ui::g_pszCombo, &sUiBattle::m_oCombo);
        l_oS.RegisterMember(toms::ui::g_pszShieldText, &sUiBattle::m_strShieldText);
        l_oS.RegisterMember(toms::ui::g_pszShieldArmed, &sUiBattle::m_bShieldArmed);
        l_oS.RegisterMember(toms::ui::g_pszCritArmed, &sUiBattle::m_bCritArmed);
        l_oS.RegisterMember(toms::ui::g_pszCritHint, &sUiBattle::m_strCritHint);
        l_oS.RegisterMember(toms::ui::g_pszSuperLabel, &sUiBattle::m_strSuperLabel);
        l_oS.RegisterMember(toms::ui::g_pszSuperDots, &sUiBattle::m_vSuperDots);
        l_oS.RegisterMember(toms::ui::g_pszSuperReady, &sUiBattle::m_bSuperReady);
        l_oS.RegisterMember(toms::ui::g_pszSuperOff, &sUiBattle::m_bSuperOff);
        l_oS.RegisterMember(toms::ui::g_pszSuperButton, &sUiBattle::m_strSuperButton);
        l_oS.RegisterMember(toms::ui::g_pszPlayerMpPct, &sUiBattle::m_fPlayerMpPct);
        l_oS.RegisterMember(toms::ui::g_pszPlayerMpText, &sUiBattle::m_strPlayerMpText);
        l_oS.RegisterMember(toms::ui::g_pszMagicShown, &sUiBattle::m_bMagicShown);
        l_oS.RegisterMember(toms::ui::g_pszMagicOff, &sUiBattle::m_bMagicOff);
        l_oS.RegisterMember(toms::ui::g_pszMagicButton, &sUiBattle::m_strMagicButton);
        l_oS.RegisterMember(toms::ui::g_pszMagicOpen, &sUiBattle::m_bMagicOpen);
        l_oS.RegisterMember(toms::ui::g_pszMagicTitle, &sUiBattle::m_strMagicTitle);
        l_oS.RegisterMember(toms::ui::g_pszMagicHint, &sUiBattle::m_strMagicHint);
        l_oS.RegisterMember(toms::ui::g_pszMagicBack, &sUiBattle::m_strMagicBack);
        l_oS.RegisterMember(toms::ui::g_pszMagicRows, &sUiBattle::m_vMagicRows);
        l_oS.RegisterMember(toms::ui::g_pszActiveReady, &sUiBattle::m_bActiveReady);
        l_oS.RegisterMember(toms::ui::g_pszActiveButton, &sUiBattle::m_strActiveButton);
        l_oS.RegisterMember(toms::ui::g_pszPopups, &sUiBattle::m_vPopups);
        l_oS.RegisterMember(toms::ui::g_pszCellsOn, &sUiBattle::m_bCellsOn);
        l_oS.RegisterMember(toms::ui::g_pszCellHint, &sUiBattle::m_strCellHint);
        l_oS.RegisterMember(toms::ui::g_pszTutorial, &sUiBattle::m_strTutorial);
        l_oS.RegisterMember(toms::ui::g_pszTutorialMark, &sUiBattle::m_strTutorialMark);
        l_oS.RegisterMember(toms::ui::g_pszTutorialHidden, &sUiBattle::m_bTutorialHidden);
        l_oS.RegisterMember(toms::ui::g_pszBossIntro, &sUiBattle::m_bBossIntro);
        l_oS.RegisterMember(toms::ui::g_pszHeroIntro, &sUiBattle::m_bHeroIntro);
        l_oS.RegisterMember(toms::ui::g_pszBossIntroLabel, &sUiBattle::m_strBossIntroLabel);
        l_oS.RegisterMember(toms::ui::g_pszBossIntroName, &sUiBattle::m_strBossIntroName);
        l_oS.RegisterMember(toms::ui::g_pszBossIntroX, &sUiBattle::m_fBossIntroX);
        l_oS.RegisterMember(toms::ui::g_pszTutorialScale, &sUiBattle::m_fTutorialScale);
        l_oS.RegisterMember(toms::ui::g_pszCellsScale, &sUiBattle::m_fCellsScale);
        l_oS.RegisterMember(toms::ui::g_pszCellHintY, &sUiBattle::m_fCellHintY);
        l_oS.RegisterMember(toms::ui::g_pszFocus, &sUiBattle::m_bFocus);
        l_oS.RegisterMember(toms::ui::g_pszCells, &sUiBattle::m_vCells);
        l_oS.RegisterMember(toms::ui::g_pszSteps, &sUiBattle::m_vSteps);
        l_oS.RegisterMember(toms::ui::g_pszTouchKind, &sUiBattle::m_strTouchKind);
        l_oS.RegisterMember(toms::ui::g_pszTouch, &sUiBattle::m_vTouch);
        l_oS.RegisterMember(toms::ui::g_pszSkillPrompt, &sUiBattle::m_strSkillPrompt);
        l_oS.RegisterMember(toms::ui::g_pszSkillTime, &sUiBattle::m_strSkillTime);
        l_oS.RegisterMember(toms::ui::g_pszFoes, &sUiBattle::m_vFoes);
        l_oS.RegisterMember(toms::ui::g_pszStaminaPace, &sUiBattle::m_bStaminaPace);
        for (auto [l_pszName, l_pMember] : std::initializer_list<std::pair<const char*, std::string sUiBattle::*>>{
                 {toms::field::g_pszBanner, &sUiBattle::m_strBanner}, {toms::field::g_pszBannerKind, &sUiBattle::m_strBannerKind}, {toms::field::g_pszChainText, &sUiBattle::m_strChainText},
                 {toms::field::g_pszGuardLabel, &sUiBattle::m_strGuardLabel}, {toms::field::g_pszGuardHint, &sUiBattle::m_strGuardHint},
                 {toms::field::g_pszAttackState, &sUiBattle::m_strAttackState}, {toms::field::g_pszAttackLabel, &sUiBattle::m_strAttackLabel},
                 {toms::field::g_pszAttackHint, &sUiBattle::m_strAttackHint}, {toms::field::g_pszGrade, &sUiBattle::m_strGrade}, {toms::field::g_pszResultTitle, &sUiBattle::m_strResultTitle},
                 {toms::field::g_pszResultStats, &sUiBattle::m_strResultStats}, {toms::field::g_pszResultWeapon, &sUiBattle::m_strResultWeapon},
                 {toms::field::g_pszResultProgress, &sUiBattle::m_strResultProgress}, {toms::field::g_pszResultNext, &sUiBattle::m_strResultNext},
                 {toms::field::g_pszResultGold, &sUiBattle::m_strResultGold}, {toms::field::g_pszResultCard, &sUiBattle::m_strResultCard}, {toms::field::g_pszResultDrops, &sUiBattle::m_strResultDrops},
                 {toms::field::g_pszResultLevelup, &sUiBattle::m_strResultLevelup}})
            l_oS.RegisterMember(l_pszName, l_pMember);
        l_oS.RegisterMember(toms::ui::g_pszBannerOpacity, &sUiBattle::m_fBannerOpacity);
        l_oS.RegisterMember(toms::ui::g_pszBannerShift, &sUiBattle::m_fBannerShift);
        l_oS.RegisterMember(toms::ui::g_pszAttackPct, &sUiBattle::m_fAttackPct);
        l_oS.RegisterMember(toms::ui::g_pszResultPct, &sUiBattle::m_fResultPct);
        l_oS.RegisterMember(toms::ui::g_pszGuardTiming, &sUiBattle::m_bGuardTiming);
        l_oS.RegisterMember(toms::ui::g_pszGuardLit, &sUiBattle::m_bGuardLit);
        l_oS.RegisterMember(toms::ui::g_pszGuardCooling, &sUiBattle::m_bGuardCooling);
        l_oS.RegisterMember(toms::ui::g_pszShowClock, &sUiBattle::m_bShowClock);
        l_oS.RegisterMember(toms::ui::g_pszResultShown, &sUiBattle::m_bResultShown);
        l_oS.RegisterMember(toms::ui::g_pszGradeS, &sUiBattle::m_bGradeS);
        l_oS.RegisterMember(toms::ui::g_pszAttackShort, &sUiBattle::m_bAttackShort);
        l_oS.RegisterMember(toms::ui::g_pszGuardShort, &sUiBattle::m_bGuardShort);
    }
    if (auto l_oS = l_oC.RegisterStruct<sUiDialogue>()) {
        l_oS.RegisterMember(toms::ui::g_pszVisible, &sUiDialogue::m_bVisible);
        l_oS.RegisterMember(toms::ui::g_pszSpeaker, &sUiDialogue::m_strSpeaker);
        l_oS.RegisterMember(toms::ui::g_pszText, &sUiDialogue::m_strText);
        l_oS.RegisterMember(toms::ui::g_pszChoices, &sUiDialogue::m_vChoices);
        l_oS.RegisterMember(toms::ui::g_pszScale, &sUiDialogue::m_fScale);
        l_oS.RegisterMember(toms::ui::g_pszSide, &sUiDialogue::m_fSide);
    }
    if (auto l_oS = l_oC.RegisterStruct<sUiTab>()) {
        l_oS.RegisterMember(toms::ui::g_pszLabel, &sUiTab::m_strLabel);
        l_oS.RegisterMember(toms::ui::g_pszActive, &sUiTab::m_bActive);
        l_oS.RegisterMember(toms::ui::g_pszNews, &sUiTab::m_bNews);
    }
    l_oC.RegisterArray<std::vector<sUiTab>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiCell>()) {
        l_oS.RegisterMember(toms::ui::g_pszIcon, &sUiCell::m_strIcon);
        l_oS.RegisterMember(toms::ui::g_pszName, &sUiCell::m_strName);
        l_oS.RegisterMember(toms::ui::g_pszBadge, &sUiCell::m_strBadge);
        l_oS.RegisterMember(toms::ui::g_pszSelected, &sUiCell::m_bSelected);
        l_oS.RegisterMember(toms::ui::g_pszWorn, &sUiCell::m_bWorn);
        l_oS.RegisterMember(toms::ui::g_pszLocked, &sUiCell::m_bLocked);
    }
    l_oC.RegisterArray<std::vector<sUiCell>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiLine>()) {
        l_oS.RegisterMember(toms::ui::g_pszLabel, &sUiLine::m_strLabel);
        l_oS.RegisterMember(toms::ui::g_pszValue, &sUiLine::m_strValue);
        l_oS.RegisterMember(toms::ui::g_pszExtra, &sUiLine::m_strExtra);
        l_oS.RegisterMember(toms::ui::g_pszTone, &sUiLine::m_iTone);
    }
    l_oC.RegisterArray<std::vector<sUiLine>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiButton>()) {
        l_oS.RegisterMember(toms::ui::g_pszLabel, &sUiButton::m_strLabel);
        l_oS.RegisterMember(toms::ui::g_pszEnabled, &sUiButton::m_bEnabled);
    }
    l_oC.RegisterArray<std::vector<sUiButton>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiPlayer>()) {
        l_oS.RegisterMember(toms::ui::g_pszVisible, &sUiPlayer::m_bVisible);
        l_oS.RegisterMember(toms::ui::g_pszTab, &sUiPlayer::m_iTab);
        l_oS.RegisterMember(toms::ui::g_pszTabs, &sUiPlayer::m_vTabs);
        l_oS.RegisterMember(toms::ui::g_pszHint, &sUiPlayer::m_strHint);
        l_oS.RegisterMember(toms::ui::g_pszCloseLabel, &sUiPlayer::m_strCloseLabel);
        l_oS.RegisterMember(toms::ui::g_pszLevel, &sUiPlayer::m_strLevel);
        l_oS.RegisterMember(toms::ui::g_pszHpText, &sUiPlayer::m_strHpText);
        l_oS.RegisterMember(toms::ui::g_pszExpText, &sUiPlayer::m_strExpText);
        l_oS.RegisterMember(toms::ui::g_pszHpPct, &sUiPlayer::m_fHpPct);
        l_oS.RegisterMember(toms::ui::g_pszExpPct, &sUiPlayer::m_fExpPct);
        l_oS.RegisterMember(toms::ui::g_pszCombatTitle, &sUiPlayer::m_strCombatTitle);
        l_oS.RegisterMember(toms::ui::g_pszAttrTitle, &sUiPlayer::m_strAttrTitle);
        l_oS.RegisterMember(toms::ui::g_pszAttrDesc, &sUiPlayer::m_strAttrDesc);
        l_oS.RegisterMember(toms::ui::g_pszAttrPer, &sUiPlayer::m_strAttrPer);
        l_oS.RegisterMember(toms::ui::g_pszAttrNow, &sUiPlayer::m_strAttrNow);
        l_oS.RegisterMember(toms::ui::g_pszAttrPoints, &sUiPlayer::m_strAttrPoints);
        l_oS.RegisterMember(toms::ui::g_pszAttrPointsHint, &sUiPlayer::m_strAttrPointsHint);
        l_oS.RegisterMember(toms::ui::g_pszAttrCanAdd, &sUiPlayer::m_bAttrCanAdd);
        l_oS.RegisterMember(toms::ui::g_pszAttrDraft, &sUiPlayer::m_bAttrDraft);
        l_oS.RegisterMember(toms::ui::g_pszAttrConfirm, &sUiPlayer::m_strAttrConfirm);
        l_oS.RegisterMember(toms::ui::g_pszAttrReset, &sUiPlayer::m_strAttrReset);
        l_oS.RegisterMember(toms::ui::g_pszAttrConfirmSel, &sUiPlayer::m_bAttrConfirmSel);
        l_oS.RegisterMember(toms::ui::g_pszAttrResetSel, &sUiPlayer::m_bAttrResetSel);
        l_oS.RegisterMember(toms::ui::g_pszCombat, &sUiPlayer::m_vCombat);
        l_oS.RegisterMember(toms::ui::g_pszMore, &sUiPlayer::m_vMore);
        l_oS.RegisterMember(toms::ui::g_pszAttrs, &sUiPlayer::m_vAttrs);
        l_oS.RegisterMember(toms::ui::g_pszFilters, &sUiPlayer::m_vFilters);
        l_oS.RegisterMember(toms::ui::g_pszWornTitle, &sUiPlayer::m_strWornTitle);
        l_oS.RegisterMember(toms::ui::g_pszWorn, &sUiPlayer::m_vWorn);
        l_oS.RegisterMember(toms::ui::g_pszCells, &sUiPlayer::m_vCells);
        l_oS.RegisterMember(toms::ui::g_pszEmptyText, &sUiPlayer::m_strEmptyText);
        l_oS.RegisterMember(toms::ui::g_pszDetail, &sUiPlayer::m_bDetail);
        l_oS.RegisterMember(toms::ui::g_pszSelectHint, &sUiPlayer::m_strSelectHint);
        l_oS.RegisterMember(toms::ui::g_pszDIcon, &sUiPlayer::m_strDIcon);
        l_oS.RegisterMember(toms::ui::g_pszDName, &sUiPlayer::m_strDName);
        l_oS.RegisterMember(toms::ui::g_pszDDesc, &sUiPlayer::m_strDDesc);
        l_oS.RegisterMember(toms::ui::g_pszDNote, &sUiPlayer::m_strDNote);
        l_oS.RegisterMember(toms::ui::g_pszDLines, &sUiPlayer::m_vDLines);
        l_oS.RegisterMember(toms::ui::g_pszDLevels, &sUiPlayer::m_vDLevels);
        l_oS.RegisterMember(toms::ui::g_pszDLevelsTitle, &sUiPlayer::m_strDLevelsTitle);
        l_oS.RegisterMember(toms::ui::g_pszDCompare, &sUiPlayer::m_bDCompare);
        l_oS.RegisterMember(toms::ui::g_pszDNowLabel, &sUiPlayer::m_strDNowLabel);
        l_oS.RegisterMember(toms::ui::g_pszDWithLabel, &sUiPlayer::m_strDWithLabel);
        l_oS.RegisterMember(toms::ui::g_pszDCompareLines, &sUiPlayer::m_vDCompareLines);
        l_oS.RegisterMember(toms::ui::g_pszDButtons, &sUiPlayer::m_vDButtons);
        l_oS.RegisterMember(toms::ui::g_pszConfirmOpen, &sUiPlayer::m_bConfirmOpen);
        l_oS.RegisterMember(toms::ui::g_pszConfirmQuestion, &sUiPlayer::m_strConfirmQuestion);
        l_oS.RegisterMember(toms::ui::g_pszYesLabel, &sUiPlayer::m_strYesLabel);
        l_oS.RegisterMember(toms::ui::g_pszNoLabel, &sUiPlayer::m_strNoLabel);
        l_oS.RegisterMember(toms::ui::g_pszConfirmYes, &sUiPlayer::m_bConfirmYes);
        l_oS.RegisterMember(toms::ui::g_pszEvFilters, &sUiPlayer::m_vEvFilters);
        l_oS.RegisterMember(toms::ui::g_pszEvRows, &sUiPlayer::m_vEvRows);
        l_oS.RegisterMember(toms::ui::g_pszEvDetail, &sUiPlayer::m_bEvDetail);
        l_oS.RegisterMember(toms::ui::g_pszEvEmpty, &sUiPlayer::m_strEvEmpty);
        l_oS.RegisterMember(toms::ui::g_pszEvHint, &sUiPlayer::m_strEvHint);
        l_oS.RegisterMember(toms::ui::g_pszEvKind, &sUiPlayer::m_strEvKind);
        l_oS.RegisterMember(toms::ui::g_pszEvTitle, &sUiPlayer::m_strEvTitle);
        l_oS.RegisterMember(toms::ui::g_pszEvDesc, &sUiPlayer::m_strEvDesc);
        l_oS.RegisterMember(toms::ui::g_pszEvConnectedTitle, &sUiPlayer::m_strEvConnectedTitle);
        l_oS.RegisterMember(toms::ui::g_pszEvConnected, &sUiPlayer::m_vEvConnected);
        l_oS.RegisterMember(toms::ui::g_pszSysHint, &sUiPlayer::m_strSysHint);
    }
    if (auto l_oS = l_oC.RegisterStruct<sUiSlot>()) {
        l_oS.RegisterMember(toms::ui::g_pszTitle, &sUiSlot::m_strTitle);
        l_oS.RegisterMember(toms::ui::g_pszLine1, &sUiSlot::m_strLine1);
        l_oS.RegisterMember(toms::ui::g_pszLine2, &sUiSlot::m_strLine2);
        l_oS.RegisterMember(toms::ui::g_pszTag, &sUiSlot::m_strTag);
        l_oS.RegisterMember(toms::ui::g_pszAction, &sUiSlot::m_strAction);   // the Debug tab's "Clear"
        l_oS.RegisterMember(toms::ui::g_pszEmpty, &sUiSlot::m_bEmpty);
        l_oS.RegisterMember(toms::ui::g_pszSelected, &sUiSlot::m_bSelected);
        l_oS.RegisterMember(toms::ui::g_pszEnabled, &sUiSlot::m_bEnabled);
    }
    l_oC.RegisterArray<std::vector<sUiSlot>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiSaveLoad>()) {
        l_oS.RegisterMember(toms::ui::g_pszVisible, &sUiSaveLoad::m_bVisible);
        l_oS.RegisterMember(toms::ui::g_pszTitle, &sUiSaveLoad::m_strTitle);
        l_oS.RegisterMember(toms::ui::g_pszHint, &sUiSaveLoad::m_strHint);
        l_oS.RegisterMember(toms::ui::g_pszCloseLabel, &sUiSaveLoad::m_strCloseLabel);
        l_oS.RegisterMember(toms::ui::g_pszModes, &sUiSaveLoad::m_vModes);
        l_oS.RegisterMember(toms::ui::g_pszCards, &sUiSaveLoad::m_vCards);
        l_oS.RegisterMember(toms::ui::g_pszConfirmOpen, &sUiSaveLoad::m_bConfirmOpen);
        l_oS.RegisterMember(toms::ui::g_pszConfirmQuestion, &sUiSaveLoad::m_strConfirmQuestion);
        l_oS.RegisterMember(toms::ui::g_pszConfirmBody, &sUiSaveLoad::m_strConfirmBody);
        l_oS.RegisterMember(toms::ui::g_pszYesLabel, &sUiSaveLoad::m_strYesLabel);
        l_oS.RegisterMember(toms::ui::g_pszNoLabel, &sUiSaveLoad::m_strNoLabel);
        l_oS.RegisterMember(toms::ui::g_pszConfirmYes, &sUiSaveLoad::m_bConfirmYes);
    }
    if (auto l_oS = l_oC.RegisterStruct<sUiStoreTab>()) {
        l_oS.RegisterMember(toms::ui::g_pszLabel, &sUiStoreTab::m_strLabel);
        l_oS.RegisterMember(toms::ui::g_pszActive, &sUiStoreTab::m_bActive);
    }
    l_oC.RegisterArray<std::vector<sUiStoreTab>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiStoreItem>()) {
        l_oS.RegisterMember(toms::ui::g_pszIcon, &sUiStoreItem::m_strIcon);
        l_oS.RegisterMember(toms::ui::g_pszName, &sUiStoreItem::m_strName);
        l_oS.RegisterMember(toms::ui::g_pszDesc, &sUiStoreItem::m_strDesc);
        l_oS.RegisterMember(toms::ui::g_pszEffect, &sUiStoreItem::m_strEffect);
        l_oS.RegisterMember(toms::ui::g_pszStatus, &sUiStoreItem::m_strStatus);
        l_oS.RegisterMember(toms::ui::g_pszPrice, &sUiStoreItem::m_strPrice);
        l_oS.RegisterMember(toms::ui::g_pszSelected, &sUiStoreItem::m_bSelected);
        l_oS.RegisterMember(toms::ui::g_pszEquipped, &sUiStoreItem::m_bEquipped);
    }
    l_oC.RegisterArray<std::vector<sUiStoreItem>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiStore>()) {
        l_oS.RegisterMember(toms::ui::g_pszVisible, &sUiStore::m_bVisible);
        l_oS.RegisterMember(toms::ui::g_pszTitle, &sUiStore::m_strTitle);
        l_oS.RegisterMember(toms::ui::g_pszHint, &sUiStore::m_strHint);
        l_oS.RegisterMember(toms::ui::g_pszGoldLabel, &sUiStore::m_strGoldLabel);
        l_oS.RegisterMember(toms::ui::g_pszCloseLabel, &sUiStore::m_strCloseLabel);
        l_oS.RegisterMember(toms::ui::g_pszEffectLabel, &sUiStore::m_strEffectLabel);
        l_oS.RegisterMember(toms::ui::g_pszPriceLabel, &sUiStore::m_strPriceLabel);
        l_oS.RegisterMember(toms::ui::g_pszBuyLabel, &sUiStore::m_strBuyLabel);
        l_oS.RegisterMember(toms::ui::g_pszGold, &sUiStore::m_iGold);
        l_oS.RegisterMember(toms::ui::g_pszTabs, &sUiStore::m_vTabs);
        l_oS.RegisterMember(toms::ui::g_pszItems, &sUiStore::m_vItems);
        l_oS.RegisterMember(toms::ui::g_pszUnlockedDialog, &sUiStore::m_bUnlockedDialog);
        l_oS.RegisterMember(toms::ui::g_pszUnlockedTitle, &sUiStore::m_strUnlockedTitle);
        l_oS.RegisterMember(toms::ui::g_pszUnlockedBody, &sUiStore::m_strUnlockedBody);
        l_oS.RegisterMember(toms::ui::g_pszUnlockedOk, &sUiStore::m_strUnlockedOk);
    }
    if (auto l_oS = l_oC.RegisterStruct<sUiMenu>()) {
        l_oS.RegisterMember(toms::ui::g_pszVisible, &sUiMenu::m_bVisible);
        l_oS.RegisterMember(toms::ui::g_pszPage, &sUiMenu::m_iPage);
        l_oS.RegisterMember(toms::ui::g_pszMainRows, &sUiMenu::m_vMainRows);
        l_oS.RegisterMember(toms::ui::g_pszHeader, &sUiMenu::m_strHeader);
        l_oS.RegisterMember(toms::ui::g_pszSubheader, &sUiMenu::m_strSubheader);
        l_oS.RegisterMember(toms::ui::g_pszRows, &sUiMenu::m_vRows);
        l_oS.RegisterMember(toms::ui::g_pszCloseLabel, &sUiMenu::m_strCloseLabel);
        l_oS.RegisterMember(toms::ui::g_pszConfirmOpen, &sUiMenu::m_bConfirmOpen);
        l_oS.RegisterMember(toms::ui::g_pszConfirmQuestion, &sUiMenu::m_strConfirmQuestion);
        l_oS.RegisterMember(toms::ui::g_pszConfirmBody, &sUiMenu::m_strConfirmBody);
        l_oS.RegisterMember(toms::ui::g_pszYesLabel, &sUiMenu::m_strYesLabel);
        l_oS.RegisterMember(toms::ui::g_pszNoLabel, &sUiMenu::m_strNoLabel);
        l_oS.RegisterMember(toms::ui::g_pszConfirmYes, &sUiMenu::m_bConfirmYes);
    }
    if (auto l_oS = l_oC.RegisterStruct<sUiNotice>()) {
        l_oS.RegisterMember(toms::ui::g_pszVisible, &sUiNotice::m_bVisible);
        l_oS.RegisterMember(toms::ui::g_pszTitle, &sUiNotice::m_strTitle);
        l_oS.RegisterMember(toms::ui::g_pszBody, &sUiNotice::m_strBody);
        l_oS.RegisterMember(toms::ui::g_pszOk, &sUiNotice::m_strOk);
    }
    if (auto l_oS = l_oC.RegisterStruct<sUiStairs>()) {
        l_oS.RegisterMember(toms::ui::g_pszVisible, &sUiStairs::m_bVisible);
        l_oS.RegisterMember(toms::ui::g_pszQuestion, &sUiStairs::m_strQuestion);
        l_oS.RegisterMember(toms::ui::g_pszYesLabel, &sUiStairs::m_strYesLabel);
        l_oS.RegisterMember(toms::ui::g_pszNoLabel, &sUiStairs::m_strNoLabel);
    }
    if (auto l_oS = l_oC.RegisterStruct<sUiStageSelect>()) {
        l_oS.RegisterMember(toms::ui::g_pszVisible, &sUiStageSelect::m_bVisible);
        l_oS.RegisterMember(toms::ui::g_pszTitle, &sUiStageSelect::m_strTitle);
        l_oS.RegisterMember(toms::ui::g_pszHint, &sUiStageSelect::m_strHint);
        l_oS.RegisterMember(toms::ui::g_pszCloseLabel, &sUiStageSelect::m_strCloseLabel);
        l_oS.RegisterMember(toms::ui::g_pszRows, &sUiStageSelect::m_vRows);
    }
    if (auto l_oS = l_oC.RegisterStruct<sUiTowerRow>()) {   // the main screen (docs/gameplay/27 §6)
        l_oS.RegisterMember(toms::ui::g_pszLabel, &sUiTowerRow::m_strLabel);
        l_oS.RegisterMember(toms::ui::g_pszSub, &sUiTowerRow::m_strSub);
        l_oS.RegisterMember(toms::ui::g_pszState, &sUiTowerRow::m_strState);
        l_oS.RegisterMember(toms::ui::g_pszValue, &sUiTowerRow::m_strValue);
        l_oS.RegisterMember(toms::ui::g_pszEnabled, &sUiTowerRow::m_bEnabled);
    }
    l_oC.RegisterArray<std::vector<sUiTowerRow>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiMain>()) {
        l_oS.RegisterMember(toms::ui::g_pszVisible, &sUiMain::m_bVisible);
        l_oS.RegisterMember(toms::ui::g_pszHome, &sUiMain::m_bHome);
        l_oS.RegisterMember(toms::ui::g_pszPanel, &sUiMain::m_iPanel);
        l_oS.RegisterMember(toms::ui::g_pszTitle, &sUiMain::m_strTitle);
        l_oS.RegisterMember(toms::ui::g_pszSubtitle, &sUiMain::m_strSubtitle);
        l_oS.RegisterMember(toms::ui::g_pszPanelTitle, &sUiMain::m_strPanelTitle);
        l_oS.RegisterMember(toms::ui::g_pszHeroLevel, &sUiMain::m_strHeroLevel);
        l_oS.RegisterMember(toms::ui::g_pszHeroHp, &sUiMain::m_strHeroHp);
        l_oS.RegisterMember(toms::ui::g_pszHeroHpPct, &sUiMain::m_fHeroHpPct);
        l_oS.RegisterMember(toms::ui::g_pszHeroAtk, &sUiMain::m_strHeroAtk);
        l_oS.RegisterMember(toms::ui::g_pszHeroDef, &sUiMain::m_strHeroDef);
        l_oS.RegisterMember(toms::ui::g_pszAtkLabel, &sUiMain::m_strAtkLabel);
        l_oS.RegisterMember(toms::ui::g_pszDefLabel, &sUiMain::m_strDefLabel);
        l_oS.RegisterMember(toms::ui::g_pszHpLabel, &sUiMain::m_strHpLabel);
        l_oS.RegisterMember(toms::ui::g_pszGoldText, &sUiMain::m_strGoldText);
        l_oS.RegisterMember(toms::ui::g_pszCrystalsText, &sUiMain::m_strCrystalsText);
        l_oS.RegisterMember(toms::ui::g_pszStaminaText, &sUiMain::m_strStaminaText);
        l_oS.RegisterMember(toms::ui::g_pszStaminaNext, &sUiMain::m_strStaminaNext);
        l_oS.RegisterMember(toms::ui::g_pszClimbLabel, &sUiMain::m_strClimbLabel);
        l_oS.RegisterMember(toms::ui::g_pszVillageLabel, &sUiMain::m_strVillageLabel);
        l_oS.RegisterMember(toms::ui::g_pszBagLabel, &sUiMain::m_strBagLabel);
        l_oS.RegisterMember(toms::ui::g_pszShopLabel, &sUiMain::m_strShopLabel);
        l_oS.RegisterMember(toms::ui::g_pszQuestsLabel, &sUiMain::m_strQuestsLabel);
        l_oS.RegisterMember(toms::ui::g_pszRankLabel, &sUiMain::m_strRankLabel);
        l_oS.RegisterMember(toms::ui::g_pszHeroesLabel, &sUiMain::m_strHeroesLabel);
        l_oS.RegisterMember(toms::ui::g_pszBackLabel, &sUiMain::m_strBackLabel);
        l_oS.RegisterMember(toms::ui::g_pszTower, &sUiMain::m_vTower);
        l_oS.RegisterMember(toms::ui::g_pszRows, &sUiMain::m_vRows);
        l_oS.RegisterMember(toms::ui::g_pszTally, &sUiMain::m_bTally);
        l_oS.RegisterMember(toms::ui::g_pszTallyCleared, &sUiMain::m_bTallyCleared);
        l_oS.RegisterMember(toms::ui::g_pszTallyTitle, &sUiMain::m_strTallyTitle);
        l_oS.RegisterMember(toms::ui::g_pszTallyRank, &sUiMain::m_strTallyRank);
        l_oS.RegisterMember(toms::ui::g_pszTallyScore, &sUiMain::m_strTallyScore);
        l_oS.RegisterMember(toms::ui::g_pszTallyNote, &sUiMain::m_strTallyNote);
        l_oS.RegisterMember(toms::ui::g_pszTallyRows, &sUiMain::m_vTallyRows);
        l_oS.RegisterMember(toms::ui::g_pszContinueLabel, &sUiMain::m_strContinueLabel);
        l_oS.RegisterMember(toms::ui::g_pszHomeLabel, &sUiMain::m_strHomeLabel);
        l_oS.RegisterMember(toms::ui::g_pszNoStamina, &sUiMain::m_bNoStamina);
        l_oS.RegisterMember(toms::ui::g_pszNoStaminaText, &sUiMain::m_strNoStaminaText);
        l_oS.RegisterMember(toms::ui::g_pszWaitLabel, &sUiMain::m_strWaitLabel);
        l_oS.RegisterMember(toms::ui::g_pszMainSmithOn, &sUiMain::m_bSmithOn);   // the smith, the chapter's confirm, a climb given up (docs/gameplay/30)
        l_oS.RegisterMember(toms::ui::g_pszMainSmithLabel, &sUiMain::m_strSmithLabel);
        l_oS.RegisterMember(toms::ui::g_pszMainConfirm, &sUiMain::m_bConfirm);
        l_oS.RegisterMember(toms::ui::g_pszMainConfirmText, &sUiMain::m_strConfirmText);
        l_oS.RegisterMember(toms::ui::g_pszYesLabel, &sUiMain::m_strYesLabel);
        l_oS.RegisterMember(toms::ui::g_pszNoLabel, &sUiMain::m_strNoLabel);
        l_oS.RegisterMember(toms::ui::g_pszTallyGaveUp, &sUiMain::m_bTallyGaveUp);
    }
    if (auto l_oS = l_oC.RegisterStruct<sUiEnding>()) {
        l_oS.RegisterMember(toms::ui::g_pszVisible, &sUiEnding::m_bVisible);
        l_oS.RegisterMember(toms::ui::g_pszName, &sUiEnding::m_strName);
        l_oS.RegisterMember(toms::ui::g_pszText, &sUiEnding::m_strText);
        l_oS.RegisterMember(toms::ui::g_pszHint, &sUiEnding::m_strHint);
        l_oS.RegisterMember(toms::ui::g_pszRebirth, &sUiEnding::m_bRebirth);
        l_oS.RegisterMember(toms::ui::g_pszRebirthLabel, &sUiEnding::m_strRebirthLabel);
        l_oS.RegisterMember(toms::ui::g_pszTitleLabel, &sUiEnding::m_strTitleLabel);
    }
    if (auto l_oS = l_oC.RegisterStruct<sUiOverlay>()) {
        l_oS.RegisterMember(toms::ui::g_pszToast, &sUiOverlay::m_bToast);
        l_oS.RegisterMember(toms::ui::g_pszToastText, &sUiOverlay::m_strToastText);
        l_oS.RegisterMember(toms::ui::g_pszNotifications, &sUiOverlay::m_vNotifications);
        l_oS.RegisterMember(toms::ui::g_pszLoad, &sUiOverlay::m_bLoad);   // the web downloads' box (docs/engine/26 §4.2)
        l_oS.RegisterMember(toms::ui::g_pszLoadTitle, &sUiOverlay::m_strLoadTitle);
        l_oS.RegisterMember(toms::ui::g_pszLoadFile, &sUiOverlay::m_strLoadFile);
        l_oS.RegisterMember(toms::ui::g_pszLoadBytes, &sUiOverlay::m_strLoadBytes);
        l_oS.RegisterMember(toms::ui::g_pszLoadWidth, &sUiOverlay::m_strLoadWidth);
        l_oS.RegisterMember(toms::ui::g_pszLoadFailed, &sUiOverlay::m_bLoadFailed);
        l_oS.RegisterMember(toms::ui::g_pszLoadError, &sUiOverlay::m_strLoadError);
        l_oS.RegisterMember(toms::ui::g_pszRetryLabel, &sUiOverlay::m_strRetryLabel);
        l_oS.RegisterMember(toms::ui::g_pszBackLabel, &sUiOverlay::m_strBackLabel);
    }
}

}  // namespace

bool cGameUi::f_Init(Rml::Context* l_pCtx, cGame* l_pGame, const std::string& l_strUiDir, std::string& l_strError) {
    m_pCtx = l_pCtx;
    m_pGame = l_pGame;
    // generic_string: RmlUi joins relative URLs (images, stylesheets) on '/' only.
    m_strDir = std::filesystem::path(l_strUiDir).generic_string();

    Rml::DataModelConstructor l_oC = m_pCtx->CreateDataModel(toms::ui::g_pszGame);
    if (!l_oC) { l_strError = "RmlUi: could not create the \"game\" data model"; return false; }
    m_bModel = true;
    f_RegisterTypes(l_oC);
    l_oC.Bind(toms::ui::g_pszTitle, &m_oState.m_oTitle);
    l_oC.Bind(toms::ui::g_pszHud, &m_oState.m_oHud);
    l_oC.Bind(toms::ui::g_pszBattle, &m_oState.m_oBattle);
    l_oC.Bind(toms::ui::g_pszDialogue, &m_oState.m_oDialogue);
    l_oC.Bind(toms::ui::g_pszPlayer, &m_oState.m_oPlayer);
    l_oC.Bind(toms::ui::g_pszSaveload, &m_oState.m_oSaveload);
    l_oC.Bind(toms::ui::g_pszStore, &m_oState.m_oStore);
    l_oC.Bind(toms::ui::g_pszMenu, &m_oState.m_oMenu);
    l_oC.Bind(toms::ui::g_pszStairs, &m_oState.m_oStairs);
    l_oC.Bind(toms::ui::g_pszNotice, &m_oState.m_oNotice);
    l_oC.Bind(toms::ui::g_pszStageSelect, &m_oState.m_oStageSelect);
    l_oC.Bind(toms::ui::g_pszMain, &m_oState.m_oMain);
    l_oC.Bind(toms::ui::g_pszEnding, &m_oState.m_oEnding);
    l_oC.Bind(toms::ui::g_pszMinigame, &m_oState.m_oMinigame);
    l_oC.Bind(toms::ui::g_pszOverlay, &m_oState.m_oOverlay);
    // act('name') / act('name', n): the one event every button uses. The innermost handler wins
    // (a choice inside the dialogue box must not also count as a click on the box).
    l_oC.BindEventCallback(toms::ui::g_pszAct, [this](Rml::DataModelHandle, Rml::Event& l_oEv, const Rml::VariantList& l_vArgs) {
        l_oEv.StopPropagation();
        if (l_vArgs.empty()) return;
        m_pGame->f_UiEvent(l_vArgs[0].Get<Rml::String>(), l_vArgs.size() > 1 ? l_vArgs[1].Get<int>(0) : 0);
    });

    m_pGame->f_BuildUiState(m_oState);   // the documents bind to a filled model
    f_PublishSprites();
    if (!f_LoadDocuments(l_strError)) return false;
    f_Sync();                        // show the right documents before the first frame is drawn
    return true;
}

bool cGameUi::f_LoadDocuments(std::string& l_strError) {
    m_vDocs.clear();
    for (const sDocSpec& l_oSpec : g_arrDocs) {
        sDoc l_oD;
        l_oD.m_strFile = m_pGame->f_PathOf(l_oSpec.m_pszKey);
        l_oD.m_pDoc = m_pCtx->LoadDocument(l_oD.m_strFile);
        if (!l_oD.m_pDoc) { l_strError = "RmlUi could not load " + l_oD.m_strFile + " (see the console log)"; return false; }
        if (m_strFamily != "toms") l_oD.m_pDoc->SetProperty("font-family", m_strFamily);
        // a phone (Android, a phone's browser, --phone): the .rcss "body.phone" rules make what is read and tapped bigger
        // (the design canvas is 768 on its short side everywhere: only a few centimetres on a phone)
        l_oD.m_pDoc->SetClass(toms::ui::g_pszPhone, m_pGame->f_IsPhone());
        m_vDocs.push_back(l_oD);
    }
    return true;
}

// Every document that shows sprites links "_atlas.rcss": the RmlUi @spritesheet for the atlas the
// game loaded (Game::uiSpritesheet). It is made in memory from that atlas, so the UI and the map
// always agree, and a .rml file only names sprites (<img data-attr-sprite="..."/>).
void cGameUi::f_PublishSprites() {
    m_iSpriteRevision = m_pGame->f_SpriteAtlasRevision();
    const std::string l_strSheet = m_pGame->f_UiSpritesheet();
    if (l_strSheet.empty()) Rml::Log::Message(Rml::Log::LT_ERROR, "no prebuilt sprite atlas: the UI has no icons (assets/media/atlas)");
    for (const std::string& l_strName : m_pGame->f_MissingUiSprites())
        Rml::Log::Message(Rml::Log::LT_ERROR, "sprite '%s' is used by the game data but is not in the atlas", l_strName.c_str());
    cRmlUi::f_SetVirtualFile("_atlas.rcss", l_strSheet);
}

void cGameUi::f_SetFontFamily(const std::string& l_strFamily) {
    if (l_strFamily == m_strFamily) return;
    m_strFamily = l_strFamily;
    for (sDoc& l_oD : m_vDocs)
        if (l_oD.m_pDoc) l_oD.m_pDoc->SetProperty("font-family", m_strFamily);
}

void cGameUi::f_Shutdown() {
    for (sDoc& l_oD : m_vDocs) if (l_oD.m_pDoc) l_oD.m_pDoc->Close();
    m_vDocs.clear();
    if (m_pCtx && m_bModel) m_pCtx->RemoveDataModel(toms::ui::g_pszGame);
    m_bModel = false;
    m_pCtx = nullptr;
}

void cGameUi::f_Reload() {
    if (!m_pCtx) return;
    m_bDirtiedOnce = false;   // the documents come back fresh: every screen once more (f_Sync)
    for (sDoc& l_oD : m_vDocs) if (l_oD.m_pDoc) l_oD.m_pDoc->Close();
    Rml::Factory::ClearStyleSheetCache();
    Rml::Factory::ClearTemplateCache();
    std::string l_strError;
    if (!f_LoadDocuments(l_strError)) Rml::Log::Message(Rml::Log::LT_ERROR, "%s", l_strError.c_str());
}

std::string cGameUi::f_ReloadIfChanged() {
    namespace fs = std::filesystem;
    std::error_code l_oEc;
    std::string l_strChanged;
    std::map<std::string, fs::file_time_type> l_mapNow;
    for (const fs::directory_entry& l_oE : fs::directory_iterator(fs::u8path(m_strDir), l_oEc)) {
        const std::string l_strExt = l_oE.path().extension().string();
        if (l_strExt != ".rml" && l_strExt != ".rcss") continue;
        const fs::file_time_type l_oT = l_oE.last_write_time(l_oEc);
        if (l_oEc) continue;
        const std::string l_strName = l_oE.path().filename().u8string();
        l_mapNow[l_strName] = l_oT;
        if (m_bStamped && (!m_mapStamps.count(l_strName) || m_mapStamps[l_strName] != l_oT)) l_strChanged = l_strName;
    }
    if (m_bStamped && l_strChanged.empty() && l_mapNow.size() != m_mapStamps.size()) l_strChanged = "(a file removed)";
    m_mapStamps = std::move(l_mapNow);
    m_bStamped = true;
    if (!l_strChanged.empty()) f_Reload();
    return l_strChanged;
}

void cGameUi::f_Sync() {
    if (!m_pCtx || !m_pGame) return;
    if (m_pGame->f_SpriteAtlasRevision() != m_iSpriteRevision) {   // another art style: new sheet, reload
        f_PublishSprites();
        f_Reload();
    }
    // A screen that is closing keeps its last values while it hides: its rows would otherwise
    // vanish under elements that are still bound to them (and flash empty for a frame).
    toms::sUiState l_oNext;
    { toms::perf::cScope l_oP(toms::perf::section::g_pszUpdateUiBuild); m_pGame->f_BuildUiState(l_oNext); }
    toms::perf::cScope l_oPerfSync(toms::perf::section::g_pszUpdateUiSync);
    auto l_fnTake = [](auto& l_oCur, auto& l_oNxt) { if (l_oNxt.m_bVisible) l_oCur = std::move(l_oNxt); else l_oCur.m_bVisible = false; };
    l_fnTake(m_oState.m_oTitle, l_oNext.m_oTitle);
    m_oState.m_oTitle.m_bScene = m_bTitleScene;
    l_fnTake(m_oState.m_oHud, l_oNext.m_oHud);
    l_fnTake(m_oState.m_oBattle, l_oNext.m_oBattle);
    // Where the battle screen drew the attack track's points (last frame's layout), for the track's hint particles,
    // which the game draws over the UI (Game::comboHint).
    for (size_t l_nI = 0; l_nI < m_vDocs.size() && l_nI < std::size(g_arrDocs); l_nI++) {
        if (std::strcmp(g_arrDocs[l_nI].m_pszKey, toms::key::g_pszUiBattle) != 0 || !m_vDocs[l_nI].m_pDoc || !m_vDocs[l_nI].m_bShown) continue;
        Rml::ElementList l_vPts;
        m_vDocs[l_nI].m_pDoc->QuerySelectorAll(l_vPts, ".track .pt");
        std::vector<glm::vec2> l_vAt;
        for (Rml::Element* l_pE : l_vPts) {
            const Rml::Vector2f l_oO = l_pE->GetAbsoluteOffset(Rml::BoxArea::Border), l_oSz = l_pE->GetBox().GetSize(Rml::BoxArea::Border);
            l_vAt.push_back({l_oO.x + l_oSz.x * 0.5f, l_oO.y + l_oSz.y * 0.5f});
        }
        m_pGame->f_SetComboPointsOnScreen(std::move(l_vAt));
        auto l_fnBox = [](Rml::Element* l_pE) {   // the fighters' boxes (battle.rcss #player / .foe .fbox)
            if (!l_pE) return glm::vec4(0.0f);
            const Rml::Vector2f l_oO = l_pE->GetAbsoluteOffset(Rml::BoxArea::Border), l_oSz = l_pE->GetBox().GetSize(Rml::BoxArea::Border);
            return glm::vec4(l_oO.x, l_oO.y, l_oSz.x, l_oSz.y);
        };
        Rml::ElementList l_vFb;
        m_vDocs[l_nI].m_pDoc->QuerySelectorAll(l_vFb, ".foe .fbox");
        std::vector<glm::vec4> l_vFoes;
        for (Rml::Element* l_pE : l_vFb) l_vFoes.push_back(l_fnBox(l_pE));
        const glm::vec4 l_v4Pb = l_fnBox(m_vDocs[l_nI].m_pDoc->GetElementById(toms::ui::g_pszPlayer));
        if (l_v4Pb.z > 0 && !l_vFoes.empty() && l_vFoes[0].z > 0) m_pGame->f_SetBattleBoxes(l_v4Pb, l_vFoes);
    }
    l_fnTake(m_oState.m_oDialogue, l_oNext.m_oDialogue);
    l_fnTake(m_oState.m_oPlayer, l_oNext.m_oPlayer);
    l_fnTake(m_oState.m_oSaveload, l_oNext.m_oSaveload);
    l_fnTake(m_oState.m_oMenu, l_oNext.m_oMenu);
    l_fnTake(m_oState.m_oStairs, l_oNext.m_oStairs);
    l_fnTake(m_oState.m_oNotice, l_oNext.m_oNotice);
    l_fnTake(m_oState.m_oStageSelect, l_oNext.m_oStageSelect);
    l_fnTake(m_oState.m_oMain, l_oNext.m_oMain);
    l_fnTake(m_oState.m_oEnding, l_oNext.m_oEnding);
    l_fnTake(m_oState.m_oMinigame, l_oNext.m_oMinigame);   // a reward event (docs/gameplay/07 phase 6)
    if (l_oNext.m_oStore.m_bVisible || l_oNext.m_oStore.m_bUnlockedDialog) m_oState.m_oStore = std::move(l_oNext.m_oStore);
    else { m_oState.m_oStore.m_bVisible = false; m_oState.m_oStore.m_bUnlockedDialog = false; }
    m_oState.m_oOverlay = std::move(l_oNext.m_oOverlay);
    // The screens on show are re-evaluated each frame (RmlUi only touches elements whose value changed, and data-for
    // keeps its existing elements, so this never restarts a transition). A hidden screen is left alone: re-checking
    // every binding of every document each frame (DirtyAllVariables) was most of the UI's time (docs/engine/25 §4).
    // A screen is dirtied once more the frame it closes, so it hides.
    if (Rml::DataModelHandle l_oH = m_pCtx->GetDataModel(toms::ui::g_pszGame).GetModelHandle()) {
        const struct { const char* m_pszName; bool m_bShown; } l_arrScreens[] = {
            {toms::ui::g_pszTitle, m_oState.m_oTitle.m_bVisible},       {toms::ui::g_pszHud, m_oState.m_oHud.m_bVisible},
            {toms::ui::g_pszBattle, m_oState.m_oBattle.m_bVisible},     {toms::ui::g_pszDialogue, m_oState.m_oDialogue.m_bVisible},
            {toms::ui::g_pszPlayer, m_oState.m_oPlayer.m_bVisible},     {toms::ui::g_pszSaveload, m_oState.m_oSaveload.m_bVisible},
            {toms::ui::g_pszStore, m_oState.m_oStore.m_bVisible || m_oState.m_oStore.m_bUnlockedDialog},
            {toms::ui::g_pszMenu, m_oState.m_oMenu.m_bVisible},         {toms::ui::g_pszStairs, m_oState.m_oStairs.m_bVisible},
            {toms::ui::g_pszNotice, m_oState.m_oNotice.m_bVisible},     {toms::ui::g_pszStageSelect, m_oState.m_oStageSelect.m_bVisible},
            {toms::ui::g_pszMain, m_oState.m_oMain.m_bVisible},
            {toms::ui::g_pszEnding, m_oState.m_oEnding.m_bVisible},     {toms::ui::g_pszMinigame, m_oState.m_oMinigame.m_bVisible},
        };
        static_assert(std::size(l_arrScreens) <= m_nScreens, "GameUi::m_arrWasShown: one per screen");
        for (size_t l_nI = 0; l_nI < std::size(l_arrScreens); l_nI++) {
            if (l_arrScreens[l_nI].m_bShown || m_arrWasShown[l_nI] || !m_bDirtiedOnce) l_oH.DirtyVariable(l_arrScreens[l_nI].m_pszName);
            m_arrWasShown[l_nI] = l_arrScreens[l_nI].m_bShown;
        }
        l_oH.DirtyVariable(toms::ui::g_pszOverlay);   // the toasts and notices: over every screen
        m_bDirtiedOnce = true;
    }
    {   // which entry the player menu has selected: a change (keyboard or click) scrolls it into view
        std::string l_strKey = std::to_string(m_oState.m_oPlayer.m_iTab) + "|";
        auto l_fnAt = [&](const auto& l_oV) { for (size_t l_nI = 0; l_nI < l_oV.size(); l_nI++) if (l_oV[l_nI].m_bSelected) return (int)l_nI; return -1; };
        l_strKey += std::to_string(l_fnAt(m_oState.m_oPlayer.m_vCells)) + "|" + std::to_string(l_fnAt(m_oState.m_oPlayer.m_vEvRows)) + "|" +
               std::to_string(l_fnAt(m_oState.m_oPlayer.m_vAttrs)) + "|" + std::to_string(l_fnAt(m_oState.m_oMenu.m_vRows));
        if (l_strKey != m_strPlayerSelKey) { m_strPlayerSelKey = l_strKey; m_iScrollFrames = 2; }
    }
    {   // the title's selected row: its Settings list scrolls (Graphics made it longer than the screen, docs/engine/27)
        int l_iSel = -1;
        for (size_t l_nI = 0; l_nI < m_oState.m_oTitle.m_vRows.size(); l_nI++) if (m_oState.m_oTitle.m_vRows[l_nI].m_bSelected) l_iSel = (int)l_nI;
        const std::string l_strKey = std::to_string(m_oState.m_oTitle.m_iPage) + "|" + std::to_string(l_iSel);
        if (l_strKey != m_strTitleSelKey) { m_strTitleSelKey = l_strKey; m_iTitleScrollFrames = 2; }
    }
    for (size_t l_nI = 0; l_nI < m_vDocs.size(); l_nI++) {
        sDoc& l_oD = m_vDocs[l_nI];
        if (!l_oD.m_pDoc) continue;
        const bool l_bWant = g_arrDocs[l_nI].m_fnVisible(m_oState);
        // The player menu's grids and lists scroll: an entry selected with the keyboard is scrolled
        // into view. The selection is laid out by the next context update, so this looks one frame later.
        if (l_bWant && l_oD.m_bShown && m_iScrollFrames > 0 && std::strcmp(g_arrDocs[l_nI].m_pszKey, toms::key::g_pszUiPlayer) == 0) {
            --m_iScrollFrames;
            for (Rml::Element* l_pSel : {l_oD.m_pDoc->QuerySelector(toms::ui::g_pszCellSelected), l_oD.m_pDoc->QuerySelector(toms::ui::g_pszEvrowSelected),
                                      l_oD.m_pDoc->QuerySelector(toms::ui::g_pszAttrSelected), l_oD.m_pDoc->QuerySelector(toms::ui::g_pszSysPageRowSelected)})
                if (l_pSel) l_pSel->ScrollIntoView(Rml::ScrollIntoViewOptions(Rml::ScrollAlignment::Nearest, Rml::ScrollAlignment::Nearest,
                                                                       Rml::ScrollBehavior::Instant, Rml::ScrollParentage::Closest));
        }
        if (l_bWant && l_oD.m_bShown && m_iTitleScrollFrames > 0 && std::strcmp(g_arrDocs[l_nI].m_pszKey, toms::key::g_pszUiTitle) == 0) {
            --m_iTitleScrollFrames;
            if (Rml::Element* l_pSel = l_oD.m_pDoc->QuerySelector(toms::ui::g_pszTitleRowSelected))
                l_pSel->ScrollIntoView(Rml::ScrollIntoViewOptions(Rml::ScrollAlignment::Nearest, Rml::ScrollAlignment::Nearest,
                                                                  Rml::ScrollBehavior::Instant, Rml::ScrollParentage::Closest));
        }
        if (l_bWant == l_oD.m_bShown) continue;
        if (l_bWant) l_oD.m_pDoc->Show(Rml::ModalFlag::None, Rml::FocusFlag::None);
        else l_oD.m_pDoc->Hide();
        l_oD.m_bShown = l_bWant;
    }
}

}  // namespace toms::next
