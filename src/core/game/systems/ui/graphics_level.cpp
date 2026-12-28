// graphics_level.cpp -- see graphics_level.h.
#include "graphics_level.h"

#include "file_gate.h"
#include "game_settings.h"
#include "localization.h"
#include "save_slots.h"
#include "save_system.h"
#include "text_keys.h"
#include "title_screen.h"

int toms::cGraphicsLevel::f_RowCount() { return toms::gfx::g_iLevelCount; }

int toms::cGraphicsLevel::f_Download(int l_iLevel) const {
    if (l_iLevel == toms::gfx::g_iLevelAuto) return m_bPhone ? toms::gfx::g_iLevelLow : toms::gfx::g_iLevelMedium;
    return l_iLevel;   // (the same order)
}

int toms::cGraphicsLevel::f_Current() const {
    const int l_iLevel = toms::gfx::f_LevelOf(m_oSettings.m_arrGfx.data(), m_oSettings.m_iBattle3D);
    // (Auto with a download chosen before there were levels stays Auto)
    const bool l_bOtherFiles = l_iLevel >= 0 && l_iLevel != toms::gfx::g_iLevelAuto && f_NeedsRestart(l_iLevel);
    return l_bOtherFiles ? toms::gfx::g_iLevelCustom : l_iLevel;
}

std::string toms::cGraphicsLevel::f_Name(int l_iLevel) const {
    static const char* const l_arrKeys[toms::gfx::g_iLevelCount] = {toms::SETTINGS_TEXT::g_pszLevelHigh, toms::SETTINGS_TEXT::g_pszLevelMedium,
                                                                    toms::SETTINGS_TEXT::g_pszLevelLow, toms::SETTINGS_TEXT::g_pszLevelAuto};
    return l_iLevel >= 0 && l_iLevel < f_RowCount() ? m_oLocale.f_Tr(l_arrKeys[l_iLevel]) : std::string();
}

std::string toms::cGraphicsLevel::f_Label(int l_iLevel, bool l_bWithHere) const {
    return l_iLevel == toms::gfx::g_iLevelAuto ? f_Name(l_iLevel) : m_oFileGate.f_DownloadLabel(f_Name(l_iLevel), f_Download(l_iLevel), l_bWithHere);
}

std::string toms::cGraphicsLevel::f_RowText(int l_iLevel) const { return (l_iLevel == f_Current() ? "[x] " : "[ ] ") + f_Label(l_iLevel); }

std::string toms::cGraphicsLevel::f_Section() const {
    return m_oLocale.f_Tr(f_Current() == toms::gfx::g_iLevelCustom ? toms::SETTINGS_TEXT::g_pszLevelCustom : toms::SETTINGS_TEXT::g_pszLevelSection);
}

bool toms::cGraphicsLevel::f_NeedsRestart(int l_iLevel) const {
    return m_oFileGate.f_SettingsDownloadRowCount() > 0 && !m_oFileGate.f_DownloadUnchosen() && f_Download(l_iLevel) != m_oFileGate.f_DownloadQualityIndex();
}

void toms::cGraphicsLevel::f_Apply(int l_iLevel) {
    if (l_iLevel < 0 || l_iLevel >= f_RowCount()) return;
    const bool l_bFiles = m_oFileGate.f_DownloadUnchosen() || f_NeedsRestart(l_iLevel);
    for (int l_iO = 0; l_iO < toms::gfx::g_iCount; ++l_iO)
        if (l_iO != toms::gfx::g_iTextSize) m_oSettings.m_arrGfx[(size_t)l_iO] = toms::gfx::f_LevelChoice(l_iLevel, l_iO);
    m_oSettings.m_iBattle3D = toms::gfx::f_LevelBattle3D(l_iLevel);
    toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
    toms::f_SaveGameSettings(toms::f_SettingsPath(), m_oSettings);
    if (l_bFiles) m_oFileGate.f_ApplyDownloadQuality(f_Download(l_iLevel));
    f_RefreshTitle();
}

void toms::cGraphicsLevel::f_RefreshTitle() {
    unsigned l_uRestart = 0;
    for (int l_iL = 0; l_iL < f_RowCount(); ++l_iL) if (f_NeedsRestart(l_iL)) l_uRestart |= 1u << l_iL;
    m_oTitle.f_SetQualityRows(f_RowCount(), f_Current(), l_uRestart);
    // never chosen: asked before the first download, the low one marked on a phone, the medium one on a computer
    m_oTitle.f_SetQualityUnchosen(m_oFileGate.f_DownloadUnchosen(), f_Download(toms::gfx::g_iLevelAuto));
}
