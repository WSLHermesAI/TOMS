// graphics_level.h -- Settings > Graphics quality (the owner, 2026-12-28; docs/engine/27 §1.2): High, Medium, Low, Auto. One
// choice sets every option of Settings > Graphics (toms::gfx::f_LevelChoice) and, where the game downloads its files (the
// web), which of the three downloads comes: the title's Settings, the player menu's, and the first download's question.
// Made once by the game and handed its data.
#pragma once

#include "game_fwd.h"

#include <string>

namespace toms {

struct sGraphicsLevelData {
    toms::sGameSettings& m_oSettings;
    toms::cTitleScreen& m_oTitle;
    toms::cFileGate& m_oFileGate;
    toms::cLocale& m_oLocale;
    bool& m_bPhone;
};

class cGraphicsLevel : private sGraphicsLevelData {
public:
    using sData = sGraphicsLevelData;
    explicit cGraphicsLevel(const sData& l_oD) : sGraphicsLevelData(l_oD) {}

    static int f_RowCount();          // one a level (toms::gfx::eLevel)
    int f_Current() const;            // the level in use, or toms::gfx::g_iLevelCustom
    std::string f_Name(int l_iLevel) const;
    std::string f_Label(int l_iLevel, bool l_bWithHere = true) const;   // where the game downloads: with its size
    std::string f_RowText(int l_iLevel) const;                          // "[x] High (61.0 MB)"
    std::string f_Section() const;    // the rows' heading; it says so when the level is custom
    bool f_NeedsRestart(int l_iLevel) const;   // other files are downloaded for it: the game starts again
    void f_Apply(int l_iLevel);       // sets, saves; with other files the game relaunches
    void f_RefreshTitle();            // the title's rows and its question, after any change of the settings

private:
    int f_Download(int l_iLevel) const;   // cFileGate::f_DownloadQualities' index for a level
};

}  // namespace toms
