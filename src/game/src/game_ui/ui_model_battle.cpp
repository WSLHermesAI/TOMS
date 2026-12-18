// ui_model_battle.cpp -- see ui_model.h: the title, the HUD and the battle.
#include "ui_model.h"

#include "field_keys.h"
#include "ui_names.h"   // toms::ui: the names the .rml / .rcss files use
#include "ui_state.h"

#include <RmlUi/Core.h>

namespace toms::next {

void f_RegisterCommonTypes(Rml::DataModelConstructor& l_oC) {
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
}

void f_RegisterBattleTypes(Rml::DataModelConstructor& l_oC) {
    using namespace toms;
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
        l_oS.RegisterMember(toms::ui::g_pszSkillShown, &sUiBattle::m_bSkillShown);   // the skill picker (Q37)
        l_oS.RegisterMember(toms::ui::g_pszSkillOff, &sUiBattle::m_bSkillOff);
        l_oS.RegisterMember(toms::ui::g_pszSkillOpen, &sUiBattle::m_bSkillOpen);
        l_oS.RegisterMember(toms::ui::g_pszSkillButton, &sUiBattle::m_strSkillButton);
        l_oS.RegisterMember(toms::ui::g_pszSkillTitle, &sUiBattle::m_strSkillTitle);
        l_oS.RegisterMember(toms::ui::g_pszSkillHint, &sUiBattle::m_strSkillHint);
        l_oS.RegisterMember(toms::ui::g_pszSkillBack, &sUiBattle::m_strSkillBack);
        l_oS.RegisterMember(toms::ui::g_pszSkillRows, &sUiBattle::m_vSkillRows);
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
}

}  // namespace toms::next
