// title_ui.cpp -- see title_ui.h.
#include "title_ui.h"

#include "field_keys.h"
#include "game_helpers.h"
#include "graphics_level.h"
#include "graphics_options.h"
#include "localization.h"
#include "save_slots.h"
#include "text_keys.h"
#include "time_text.h"
#include "title_screen.h"
#include "title_song.h"
#include "cloud/cloud_save.h"
#include "cloud/cloud_text.h"
#include "ui_state.h"
#include "walk_view3d.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

using namespace toms::game_detail;

void toms::cTitleUi::f_Build(toms::sUiTitle& l_oT) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oT.m_bVisible = true;
    l_oT.m_strTitle = l_oL.f_Tr(toms::GAME_TEXT::g_pszTitle);
    l_oT.m_strSubtitle = l_oL.f_Tr(toms::GAME_TEXT::g_pszSubtitle);
    l_oT.m_strVersion = m_bShowVersion ? m_strVersionLabel : std::string();
    l_oT.m_iPage = (int)m_oTitle.f_Page();
    l_oT.m_strBackLabel = l_oL.f_Tr(toms::MENU_TEXT::g_pszBack);
    l_oT.m_strYesLabel = l_oL.f_Tr(toms::MENU_TEXT::g_pszYes);
    l_oT.m_strNoLabel = l_oL.f_Tr(toms::MENU_TEXT::g_pszNo);
    switch (m_oTitle.f_Page()) {
        case toms::eTitlePage::Menu: {
            static const char* l_arrKeys[3] = {toms::MENU_TEXT::g_pszNewGame, toms::MENU_TEXT::g_pszContinue, toms::MENU_TEXT::g_pszSettings};
            for (int l_iI = 0; l_iI < 3; l_iI++)
                l_oT.m_vRows.push_back({l_oL.f_Tr(l_arrKeys[l_iI]), l_oL.f_Tr(std::string(l_arrKeys[l_iI]) + ".desc"), m_oTitle.f_MenuSelection() == l_iI, true});
            if (m_oTitle.f_SongRow()) f_Song(l_oT);
            l_oT.m_strHint = l_oL.f_Tr(toms::MENU_TEXT::g_pszHint);
            break;
        }
        case toms::eTitlePage::Continue: f_Continue(l_oT); break;
        case toms::eTitlePage::Settings: f_Settings(l_oT); break;
    }
    if (m_oTitle.f_OldSavesOpen()) {   // the save format changed: every save is lost (docs/gameplay/55 §5); one button
        l_oT.m_bConfirmOpen = l_oT.m_bConfirmYes = true;
        l_oT.m_strConfirmQuestion = l_oL.f_Tr(toms::SAVE_TEXT::g_pszOldTitle);
        l_oT.m_strConfirmBody = l_oL.f_Tr(toms::SAVE_TEXT::g_pszOldBody);
        l_oT.m_strYesLabel = l_oL.f_Tr(toms::NOTICE_TEXT::g_pszOk);
        l_oT.m_strNoLabel.clear();
        return;
    }
    if (m_oTitle.f_CloudAskOpen()) {   // which of two saves, or sign out
        const toms::sCloudQuestion l_oQ = toms::f_CloudQuestion(l_oL, m_oCloud.f_Choice());
        l_oT.m_bConfirmOpen = true;
        l_oT.m_strConfirmQuestion = l_oQ.m_strTitle;
        l_oT.m_strConfirmBody = l_oQ.m_strBody;
        l_oT.m_strYesLabel = l_oQ.m_strYes;
        l_oT.m_strNoLabel = l_oQ.m_strNo;
        l_oT.m_bConfirmTall = m_oCloud.f_Choice() != nullptr;
        l_oT.m_bConfirmYes = m_oTitle.f_CloudAskYesSelected();
        return;
    }
    if (m_oTitle.f_FirstQualityOpen()) {   // the web's first download: which quality (docs/engine/32 §7)
        l_oT.m_bConfirmOpen = true;
        l_oT.m_strConfirmQuestion = l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszDownloadFirst);
        l_oT.m_strConfirmBody = l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszDownloadFirstBody);
        l_oT.m_strYesLabel = m_oGraphicsLevel.f_Name(toms::gfx::g_iLevelHigh);
        l_oT.m_strNoLabel = m_oGraphicsLevel.f_Name(toms::gfx::g_iLevelMedium);
        l_oT.m_strThirdLabel = m_oGraphicsLevel.f_Name(toms::gfx::g_iLevelLow);
        l_oT.m_bConfirmTall = true;   // one under the other
        l_oT.m_bConfirmYes = m_oTitle.f_FirstQualityRow() == toms::gfx::g_iLevelHigh;
        l_oT.m_bConfirmThird = m_oTitle.f_FirstQualityRow() == toms::gfx::g_iLevelLow;
    }
}

void toms::cTitleUi::f_Song(toms::sUiTitle& l_oT) const {
    const toms::cLocale& l_oL = m_oLocale;
    const std::string l_strName = l_oL.f_Tr(toms::SONG_TEXT::g_pszName);
    std::string l_strLabel = l_oL.f_Tr(toms::SONG_TEXT::g_pszPlay), l_strSub = l_strName;
    switch (m_oSong.f_State()) {
        case toms::eSongState::Idle:    break;
        case toms::eSongState::Loading: l_strLabel = f_TrParam(l_oL.f_Tr(toms::SONG_TEXT::g_pszLoading), toms::field::g_pszN, std::to_string(m_oSong.f_Percent())); break;
        case toms::eSongState::Failed:  l_strLabel = l_oL.f_Tr(toms::SONG_TEXT::g_pszFailed); l_strSub = l_oL.f_Tr(toms::SONG_TEXT::g_pszAgain); break;
        case toms::eSongState::Playing: l_strLabel = l_oL.f_Tr(toms::SONG_TEXT::g_pszStop); break;
    }
    l_oT.m_vRows.push_back({l_strLabel, l_strSub, m_oTitle.f_MenuSelection() == 3, true});
    if (!m_oTitle.f_SongConfirmOpen()) return;
    char l_pszMb[32];
    std::snprintf(l_pszMb, sizeof l_pszMb, "%.1f MB", (double)m_oSong.f_Bytes() / (1024.0 * 1024.0));
    l_oT.m_bConfirmOpen = true;
    l_oT.m_strConfirmQuestion = f_TrParam(l_oL.f_Tr(toms::SONG_TEXT::g_pszAsk), toms::field::g_pszName, l_strName);
    l_oT.m_strConfirmBody = f_TrParam(l_oL.f_Tr(toms::SONG_TEXT::g_pszAskBody), toms::field::g_pszSize, l_pszMb);
    l_oT.m_bConfirmYes = m_oTitle.f_SongConfirmYesSelected();
}

void toms::cTitleUi::f_Continue(toms::sUiTitle& l_oT) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oT.m_strHeader = l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszHeader);
    const auto& l_vSums = m_oTitle.f_Summaries();
    bool l_bAny = false;
    for (int l_iI = 0; l_iI < m_oTitle.f_SlotCount(); l_iI++) {
        toms::sUiRow l_oR;
        l_oR.m_strLabel = l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszSlot) + " " + std::to_string(l_iI + 1);
        if (l_iI < (int)l_vSums.size() && l_vSums[l_iI].m_bExists) {
            const toms::sSlotSummary& l_oS = l_vSums[l_iI];
            l_bAny = true;
            l_oR.m_strLabel += "   " + (l_oS.m_strStageName.empty() ? l_oS.m_strStageId : l_oS.m_strStageName) + "   " + l_oL.f_Tr(toms::HUD_TEXT::g_pszLevel) +
                       " " + std::to_string(l_oS.m_iLv) + "   HP " + std::to_string(l_oS.m_iHp) + "/" +
                       std::to_string(l_oS.m_iMaxhp) + "   " + std::to_string(l_oS.m_iGold) + "G";
            l_oR.m_strSub = l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszSavedAt) + " " + l_oS.m_strSavedAt + "    " + l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszPlayTime) +
                    " " + toms::f_HourMinSec(l_oS.m_iPlayTimeSec);
            if (l_oS.m_bFromBackup) l_oR.m_strSub += "    [" + l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszFromBackup) + "]";
            if (l_oS.m_bNewer) l_oR.m_strSub += "    [" + l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszNewer) + "]";
        } else if (l_iI < (int)l_vSums.size() && l_vSums[l_iI].m_bDamaged) {
            l_oR.m_strLabel += "   [" + l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszDamaged) + "]";
        } else {
            l_oR.m_strLabel += "   [" + l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszEmpty) + "]";
        }
        l_oR.m_bSelected = m_oTitle.f_SlotSelection() == l_iI;
        l_oT.m_vRows.push_back(l_oR);
    }
    l_oT.m_bShowBack = true;
    l_oT.m_bShowEmptyHint = !l_bAny;
    l_oT.m_strEmptyHint = l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszHint);
    l_oT.m_strHint = l_oL.f_Tr(toms::MENU_TEXT::g_pszHint);
    if (m_oTitle.f_NewGameConfirmOpen()) {
        l_oT.m_bConfirmOpen = true;
        l_oT.m_strConfirmQuestion = f_TrParam(l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszNewGameConfirm), toms::field::g_pszSlot,
                                     std::to_string(m_oTitle.f_NewGameConfirmSlot()));
        l_oT.m_strConfirmBody = l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszNewGameConfirmBody);
        l_oT.m_bConfirmYes = m_oTitle.f_NewGameConfirmYesSelected();
    }
}

void toms::cTitleUi::f_Settings(toms::sUiTitle& l_oT) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oT.m_strHeader = l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszHeader);
    const auto& l_vLangs = l_oL.f_Languages();
    for (int l_iI = 0; l_iI < (int)l_vLangs.size(); l_iI++)
        l_oT.m_vRows.push_back({std::string(l_iI == l_oL.f_LanguageIndex() ? "[x] " : "[ ] ") + l_vLangs[l_iI].m_strName, "",
                          m_oTitle.f_SettingsSelection() == l_iI, true});
    if (!l_oT.m_vRows.empty()) l_oT.m_vRows[0].m_strSection = l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszLanguage);   // section 1: language
    {   // section 2: the graphics quality (docs/engine/27 §1.2)
        const int l_iBase = (int)l_vLangs.size();
        const size_t l_nFirst = l_oT.m_vRows.size();
        for (int l_iR = 0; l_iR < m_oTitle.f_QualityCount(); l_iR++)
            l_oT.m_vRows.push_back({m_oGraphicsLevel.f_RowText(l_iR), "",
                                    m_oTitle.f_SettingsSelection() == l_iBase + l_iR, true});
        if (l_oT.m_vRows.size() > l_nFirst) l_oT.m_vRows[l_nFirst].m_strSection = m_oGraphicsLevel.f_Section();
    }
    {   // section 3: Graphics (docs/engine/27), each row takes its option's next choice
        const int l_iBase = (int)l_vLangs.size() + m_oTitle.f_QualityCount();
        const size_t l_nFirst = l_oT.m_vRows.size();
        for (int l_iO = 0; l_iO < m_oTitle.f_GraphicsCount(); l_iO++)
            l_oT.m_vRows.push_back({m_oWalkView.f_GfxRowText(l_iO), "", m_oTitle.f_SettingsSelection() == l_iBase + l_iO, true});
        if (l_oT.m_vRows.size() > l_nFirst) l_oT.m_vRows[l_nFirst].m_strSection = l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszGraphicsSection);
    }
    if (m_oTitle.f_CloudRow()) {   // the saves in the player's Google Drive (docs/gameplay/59)
        l_oT.m_vRows.push_back({l_oL.f_Tr(toms::CLOUD_TEXT::g_pszRow), toms::f_CloudStatus(l_oL, m_oCloud), m_oTitle.f_SettingsSelection() == m_oTitle.f_CloudRowIndex(), true});
        l_oT.m_vRows.back().m_strSection = l_oL.f_Tr(toms::CLOUD_TEXT::g_pszSection);
    }
    if (m_oTitle.f_ControlsRow()) {   // the last: Controls, its own screen (docs/gameplay/46)
        l_oT.m_vRows.push_back({l_oL.f_Tr(toms::CONTROLS_TEXT::g_pszTitle), "", m_oTitle.f_SettingsSelection() == m_oTitle.f_SettingsRowCount() - 1, true});
        l_oT.m_vRows.back().m_strSection = l_oL.f_Tr(toms::CONTROLS_TEXT::g_pszDesc);
    }
    l_oT.m_bShowBack = true;
    l_oT.m_strHint = l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszHint);
    if (m_oTitle.f_QualityConfirmOpen()) {   // "Change the graphics quality to: Low?" -- the game restarts
        l_oT.m_bConfirmOpen = true;
        l_oT.m_strConfirmQuestion = f_TrParam(l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszDownloadConfirm), toms::field::g_pszName,
                                              m_oGraphicsLevel.f_Name(m_oTitle.f_QualityConfirmRow()));
        l_oT.m_strConfirmBody = l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszDownloadRelaunch);
        l_oT.m_bConfirmYes = m_oTitle.f_QualityConfirmYesSelected();
    }
    if (m_oTitle.f_LanguageConfirmOpen()) {
        const int l_iIdx = m_oTitle.f_LanguageConfirmIndex();
        l_oT.m_bConfirmOpen = true;
        l_oT.m_strConfirmQuestion = f_TrParam(l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszLanguageConfirm), toms::field::g_pszLang,
                                     (l_iIdx >= 0 && l_iIdx < (int)l_vLangs.size()) ? l_vLangs[l_iIdx].m_strName : "");
        l_oT.m_bConfirmYes = m_oTitle.f_LanguageConfirmYesSelected();
    }
}
