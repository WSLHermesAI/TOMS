// ui_model_menus.cpp -- see ui_model.h: the menus and the other screens.
#include "ui_model.h"
#include "hero_names.h"

#include "cinema_names.h"
#include "field_keys.h"
#include "bond_names.h"
#include "work_names.h"
#include "ui_names.h"   // toms::ui: the names the .rml / .rcss files use
#include "ui_state.h"

#include <RmlUi/Core.h>

namespace toms::next {

void f_RegisterMenuTypes(Rml::DataModelConstructor& l_oC) {
    using namespace toms;
    if (auto l_oS = l_oC.RegisterStruct<sUiControlRow>()) {
        l_oS.RegisterMember(toms::ui::g_pszSection, &sUiControlRow::m_strSection);
        l_oS.RegisterMember(toms::ui::g_pszLabel, &sUiControlRow::m_strLabel);
        l_oS.RegisterMember(toms::ui::g_pszKeys, &sUiControlRow::m_strKeys);
        l_oS.RegisterMember(toms::ui::g_pszPad, &sUiControlRow::m_strPad);
        l_oS.RegisterMember(toms::ui::g_pszAction, &sUiControlRow::m_bAction);
        l_oS.RegisterMember(toms::ui::g_pszSelected, &sUiControlRow::m_bSelected);
        l_oS.RegisterMember(toms::ui::g_pszKeysSelected, &sUiControlRow::m_bKeysSelected);
        l_oS.RegisterMember(toms::ui::g_pszPadSelected, &sUiControlRow::m_bPadSelected);
    }
    l_oC.RegisterArray<std::vector<sUiControlRow>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiControls>()) {
        l_oS.RegisterMember(toms::ui::g_pszVisible, &sUiControls::m_bVisible);
        l_oS.RegisterMember(toms::ui::g_pszTitle, &sUiControls::m_strTitle);
        l_oS.RegisterMember(toms::ui::g_pszColKeys, &sUiControls::m_strColKeys);
        l_oS.RegisterMember(toms::ui::g_pszColPad, &sUiControls::m_strColPad);
        l_oS.RegisterMember(toms::ui::g_pszBack, &sUiControls::m_strBack);
        l_oS.RegisterMember(toms::ui::g_pszNote, &sUiControls::m_strNote);
        l_oS.RegisterMember(toms::ui::g_pszNews, &sUiControls::m_bNews);
        l_oS.RegisterMember(toms::ui::g_pszRows, &sUiControls::m_vRows);
        l_oS.RegisterMember(toms::ui::g_pszCapture, &sUiControls::m_bCapture);
        l_oS.RegisterMember(toms::ui::g_pszCaptureTitle, &sUiControls::m_strCaptureTitle);
        l_oS.RegisterMember(toms::ui::g_pszCaptureBody, &sUiControls::m_strCaptureBody);
        l_oS.RegisterMember(toms::ui::g_pszCaptureCancel, &sUiControls::m_strCaptureCancel);
    }
    if (auto l_oS = l_oC.RegisterStruct<sUiSceneSign>()) {   // a story cinematic (docs/gameplay/48)
        l_oS.RegisterMember(toms::ui::g_pszText, &sUiSceneSign::m_strText);
        l_oS.RegisterMember(toms::ui::g_pszX, &sUiSceneSign::m_fX);
        l_oS.RegisterMember(toms::ui::g_pszY, &sUiSceneSign::m_fY);
    }
    l_oC.RegisterArray<std::vector<sUiSceneSign>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiWorkRow>()) {
        l_oS.RegisterMember(toms::ui::g_pszSection, &sUiWorkRow::m_strSection);
        l_oS.RegisterMember(toms::ui::g_pszPic, &sUiWorkRow::m_strPic);
        l_oS.RegisterMember(toms::ui::g_pszWorkLook, &sUiWorkRow::m_strLook);
        l_oS.RegisterMember(toms::ui::g_pszTitle, &sUiWorkRow::m_strTitle);
        l_oS.RegisterMember(toms::ui::g_pszDesc, &sUiWorkRow::m_strDesc);
        l_oS.RegisterMember(toms::ui::g_pszGoal, &sUiWorkRow::m_strGoal);
        l_oS.RegisterMember(toms::ui::g_pszReward, &sUiWorkRow::m_strReward);
        l_oS.RegisterMember(toms::ui::g_pszState, &sUiWorkRow::m_strState);
        l_oS.RegisterMember(toms::ui::g_pszButton, &sUiWorkRow::m_strButton);
        l_oS.RegisterMember(toms::ui::g_pszBar, &sUiWorkRow::m_strBar);
        l_oS.RegisterMember(toms::field::g_pszLevels, &sUiWorkRow::m_vLevels);
        l_oS.RegisterMember(toms::ui::g_pszSelected, &sUiWorkRow::m_bSelected);
    }
    l_oC.RegisterArray<std::vector<sUiWorkRow>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiWork>()) {
        l_oS.RegisterMember(toms::ui::g_pszVisible, &sUiWork::m_bVisible);
        l_oS.RegisterMember(toms::ui::g_pszPage, &sUiWork::m_iPage);
        l_oS.RegisterMember(toms::ui::g_pszTitle, &sUiWork::m_strTitle);
        l_oS.RegisterMember(toms::ui::g_pszNoteLine, &sUiWork::m_strNoteLine);
        l_oS.RegisterMember(toms::ui::g_pszCloseText, &sUiWork::m_strCloseText);
        l_oS.RegisterMember(toms::ui::g_pszDebugText, &sUiWork::m_strDebugText);
        l_oS.RegisterMember(toms::ui::g_pszDebugOn, &sUiWork::m_bDebugOn);
        l_oS.RegisterMember(toms::ui::g_pszDebugLevels, &sUiWork::m_vDebugLevels);
        l_oS.RegisterMember(toms::ui::g_pszBackText, &sUiWork::m_strBackText);
        l_oS.RegisterMember(toms::ui::g_pszTabs, &sUiWork::m_vTabs);
        l_oS.RegisterMember(toms::ui::g_pszRows, &sUiWork::m_vRows);
        l_oS.RegisterMember(toms::ui::g_pszPlace, &sUiWork::m_strPlace);
        l_oS.RegisterMember(toms::ui::g_pszHowText, &sUiWork::m_strHowText);
        l_oS.RegisterMember(toms::ui::g_pszInfo, &sUiWork::m_strInfo);
        l_oS.RegisterMember(toms::ui::g_pszCount, &sUiWork::m_strCount);
        l_oS.RegisterMember(toms::ui::g_pszShout, &sUiWork::m_strShout);
        l_oS.RegisterMember(toms::ui::g_pszShoutGood, &sUiWork::m_bShoutGood);
        l_oS.RegisterMember(toms::ui::g_pszShoutSize, &sUiWork::m_fShoutSize);
        l_oS.RegisterMember(toms::ui::g_pszResultTitle, &sUiWork::m_strResultTitle);
        l_oS.RegisterMember(toms::ui::g_pszResultScore, &sUiWork::m_strResultScore);
        l_oS.RegisterMember(toms::ui::g_pszResultLines, &sUiWork::m_strResultLines);
        l_oS.RegisterMember(toms::ui::g_pszAgainText, &sUiWork::m_strAgainText);
        l_oS.RegisterMember(toms::ui::g_pszNextText, &sUiWork::m_strNextText);
    }
    if (auto l_oS = l_oC.RegisterStruct<sUiCinema>()) {
        l_oS.RegisterMember(toms::ui::g_pszVisible, &sUiCinema::m_bVisible);
        l_oS.RegisterMember(toms::ui::g_pszBars, &sUiCinema::m_bBars);
        l_oS.RegisterMember(toms::ui::g_pszBlack, &sUiCinema::m_fBlack);
        l_oS.RegisterMember(toms::ui::g_pszTitleCard, &sUiCinema::m_strTitleCard);
        l_oS.RegisterMember(toms::ui::g_pszSpeaker, &sUiCinema::m_strSpeaker);
        l_oS.RegisterMember(toms::ui::g_pszColor, &sUiCinema::m_strColor);
        l_oS.RegisterMember(toms::ui::g_pszText, &sUiCinema::m_strText);
        l_oS.RegisterMember(toms::ui::g_pszKeyMark, &sUiCinema::m_bKeyMark);
        l_oS.RegisterMember(toms::ui::g_pszChoices, &sUiCinema::m_vChoices);
        l_oS.RegisterMember(toms::ui::g_pszSigns, &sUiCinema::m_vSigns);
        l_oS.RegisterMember(toms::ui::g_pszPlayOn, &sUiCinema::m_bPlay);
        l_oS.RegisterMember(toms::ui::g_pszPlayText, &sUiCinema::m_strPlayText);
        l_oS.RegisterMember(toms::ui::g_pszPlayMark, &sUiCinema::m_strPlayMark);
        l_oS.RegisterMember(toms::ui::g_pszPlayGoodAt, &sUiCinema::m_strPlayGoodAt);
        l_oS.RegisterMember(toms::ui::g_pszPlayGoodW, &sUiCinema::m_strPlayGoodW);
        l_oS.RegisterMember(toms::ui::g_pszSkipLabel, &sUiCinema::m_strSkipLabel);
        l_oS.RegisterMember(toms::ui::g_pszSkipShare, &sUiCinema::m_strSkipShare);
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
    if (auto l_oS = l_oC.RegisterStruct<sUiWeaponSkill>()) {
        l_oS.RegisterMember(toms::ui::g_pszName, &sUiWeaponSkill::m_strName);
        l_oS.RegisterMember(toms::ui::g_pszState, &sUiWeaponSkill::m_strState);
        l_oS.RegisterMember(toms::ui::g_pszBody, &sUiWeaponSkill::m_strBody);
        l_oS.RegisterMember(toms::ui::g_pszOpen, &sUiWeaponSkill::m_bOpen);
    }
    l_oC.RegisterArray<std::vector<sUiWeaponSkill>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiWeaponInfo>()) {   // a weapon's details (weapon_info.h)
        l_oS.RegisterMember(toms::ui::g_pszVisible, &sUiWeaponInfo::m_bVisible);
        l_oS.RegisterMember(toms::ui::g_pszIcon, &sUiWeaponInfo::m_strIcon);
        l_oS.RegisterMember(toms::ui::g_pszName, &sUiWeaponInfo::m_strName);
        l_oS.RegisterMember(toms::ui::g_pszLevel, &sUiWeaponInfo::m_strLevel);
        l_oS.RegisterMember(toms::ui::g_pszDesc, &sUiWeaponInfo::m_strDesc);
        l_oS.RegisterMember(toms::ui::g_pszCloseLabel, &sUiWeaponInfo::m_strClose);
        l_oS.RegisterMember(toms::ui::g_pszStats, &sUiWeaponInfo::m_vStats);
        l_oS.RegisterMember(toms::ui::g_pszNextTitle, &sUiWeaponInfo::m_strNextTitle);
        l_oS.RegisterMember(toms::ui::g_pszNextNote, &sUiWeaponInfo::m_strNextNote);
        l_oS.RegisterMember(toms::ui::g_pszNeeds, &sUiWeaponInfo::m_vNeeds);
        l_oS.RegisterMember(toms::ui::g_pszSkillsTitle, &sUiWeaponInfo::m_strSkillsTitle);
        l_oS.RegisterMember(toms::ui::g_pszSkills, &sUiWeaponInfo::m_vSkills);
        l_oS.RegisterMember(toms::ui::g_pszAttrsTitle, &sUiWeaponInfo::m_strAttrsTitle);
        l_oS.RegisterMember(toms::ui::g_pszAttrs, &sUiWeaponInfo::m_vAttrs);
        l_oS.RegisterMember(toms::ui::g_pszMagicTitle, &sUiWeaponInfo::m_strMagicTitle);
        l_oS.RegisterMember(toms::ui::g_pszMagic, &sUiWeaponInfo::m_vMagic);
    }
    if (auto l_oS = l_oC.RegisterStruct<sUiPlayer>()) {
        l_oS.RegisterMember(toms::ui::g_pszInfo, &sUiPlayer::m_oInfo);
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
        l_oS.RegisterMember(toms::ui::g_pszAttrUse, &sUiPlayer::m_strAttrUse);
        l_oS.RegisterMember(toms::ui::g_pszAttrUseRank, &sUiPlayer::m_iAttrUseRank);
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
}

void f_RegisterScreenTypes(Rml::DataModelConstructor& l_oC) {
    using namespace toms;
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
        l_oS.RegisterMember(toms::ui::g_pszLocked, &sUiStoreItem::m_bLocked);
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
        l_oS.RegisterMember(toms::ui::g_pszYesLabel, &sUiNotice::m_strYesLabel);
    }
    if (auto l_oS = l_oC.RegisterStruct<sUiStairs>()) {
        l_oS.RegisterMember(toms::ui::g_pszVisible, &sUiStairs::m_bVisible);
        l_oS.RegisterMember(toms::ui::g_pszQuestion, &sUiStairs::m_strQuestion);
        l_oS.RegisterMember(toms::ui::g_pszBody, &sUiStairs::m_strBody);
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
    if (auto l_oS = l_oC.RegisterStruct<sUiTownSign>()) {   // the 3D town's signs (docs/gameplay/39)
        l_oS.RegisterMember(toms::ui::g_pszLabel, &sUiTownSign::m_strLabel);
        l_oS.RegisterMember(toms::ui::g_pszX, &sUiTownSign::m_fX);
        l_oS.RegisterMember(toms::ui::g_pszY, &sUiTownSign::m_fY);
        l_oS.RegisterMember(toms::ui::g_pszTownPlot, &sUiTownSign::m_iPlot);
        l_oS.RegisterMember(toms::ui::g_pszTownYou, &sUiTownSign::m_bYou);
    }
    l_oC.RegisterArray<std::vector<sUiTownSign>>();
    if (auto l_oS = l_oC.RegisterStruct<sUiTownPerson>()) {   // the people in its streets (docs/gameplay/40)
        l_oS.RegisterMember(toms::ui::g_pszName, &sUiTownPerson::m_strName);
        l_oS.RegisterMember(toms::ui::g_pszTownSay, &sUiTownPerson::m_strSay);
        l_oS.RegisterMember(toms::ui::g_pszX, &sUiTownPerson::m_fX);
        l_oS.RegisterMember(toms::ui::g_pszY, &sUiTownPerson::m_fY);
        l_oS.RegisterMember(toms::ui::g_pszTownWho, &sUiTownPerson::m_iWho);
        l_oS.RegisterMember(toms::ui::g_pszTownNew, &sUiTownPerson::m_bNew);
    }
    l_oC.RegisterArray<std::vector<sUiTownPerson>>();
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
        l_oS.RegisterMember(toms::ui::g_pszMainConfirmHigh, &sUiMain::m_strConfirmHigh);
        l_oS.RegisterMember(toms::ui::g_pszMainConfirmHint, &sUiMain::m_strConfirmHint);
        l_oS.RegisterMember(toms::ui::g_pszYesLabel, &sUiMain::m_strYesLabel);
        l_oS.RegisterMember(toms::ui::g_pszNoLabel, &sUiMain::m_strNoLabel);
        l_oS.RegisterMember(toms::ui::g_pszTallyGaveUp, &sUiMain::m_bTallyGaveUp);
        l_oS.RegisterMember(toms::ui::g_pszTownHas, &sUiMain::m_bTownHas);
        l_oS.RegisterMember(toms::ui::g_pszTownLocked, &sUiMain::m_bTownLocked);
        l_oS.RegisterMember(toms::ui::g_pszTownOn, &sUiMain::m_bTown);
        l_oS.RegisterMember(toms::ui::g_pszTownNearer, &sUiMain::m_bTownNearer);
        l_oS.RegisterMember(toms::ui::g_pszTownFarther, &sUiMain::m_bTownFarther);
        l_oS.RegisterMember(toms::ui::g_pszTownLabel, &sUiMain::m_strTownLabel);
        l_oS.RegisterMember(toms::ui::g_pszTownViewLabel, &sUiMain::m_strTownViewLabel);
        l_oS.RegisterMember(toms::ui::g_pszTownLeaveLabel, &sUiMain::m_strTownLeaveLabel);
        l_oS.RegisterMember(toms::ui::g_pszTownHint, &sUiMain::m_strTownHint);
        l_oS.RegisterMember(toms::ui::g_pszTownEnter, &sUiMain::m_strTownEnter);
        l_oS.RegisterMember(toms::ui::g_pszTownAsk, &sUiMain::m_strTownAsk);
        l_oS.RegisterMember(toms::ui::g_pszTownSigns, &sUiMain::m_vTownSigns);
        l_oS.RegisterMember(toms::ui::g_pszTownPeople, &sUiMain::m_vTownPeople);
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
        l_oS.RegisterMember(toms::ui::g_pszToastGood, &sUiOverlay::m_bToastGood);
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

}  // namespace toms::next
