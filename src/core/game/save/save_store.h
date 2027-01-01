// save_store.h -- a slot's folder on the disk (docs/gameplay/55 §3): a file per category and an index, written so that a
// power cut at any moment leaves one whole save, the new one or the one before, never a mix. Runs without the game.
//
//   1. every changed category to X.tmp.json, flushed to the disk and read back
//   2. X.json -> X.backup.json (only a file the index names, so an unfinished or damaged one never pushes out a good
//      backup), X.tmp.json -> X.json
//   3. SlotIndex.json the same way, last: it lists the save number of each file, and the save counts from here on
//
// Reading takes, for each category, the file with the number the index names, X.json or X.backup.json.
#pragma once
#include "save_parts.h"

#include <functional>
#include <json.hpp>
#include <string>

namespace toms {

constexpr int g_iSlotSaveVersion = 2;   // the folder form. Raised only when an older save can no longer be read correctly
                                        // (docs/gameplay/55 §5): until the release such a save is lost, with a dialog

struct sStoredSave {
    bool m_bFound = false;       // whole enough to load
    bool m_bDamaged = false;     // files are there, but nothing can be loaded
    bool m_bFromBackup = false;  // the last save is damaged: this is the one before, or has a part that is older
    bool m_bNewer = false;       // written by a newer version of the game
    bool m_bOld = false;         // an older format: not readable any more
    nlohmann::json m_jIndex;     // saveVersion, save, savedAt, playTimeSec, stageName, files
    tSaveParts m_mapParts;
};

sStoredSave f_ReadSaveFolder(const std::string& l_strFolder);
bool f_SaveFolderIsNewer(const std::string& l_strFolder);   // reads the index only
bool f_DeleteSaveFolder(const std::string& l_strFolder);   // only the game's own files, the index first

class cSaveStore {
public:
    // l_jHeader: savedAt, playTimeSec, stageName. Writes only the categories that changed since the folder's last save.
    bool f_Write(const std::string& l_strFolder, const nlohmann::json& l_jHeader, const tSaveParts& l_mapParts);
    int f_FilesWritten() const { return m_nWritten; }   // by the last f_Write, the index not counted

    // Tests: called before every step on the disk; true = the power goes out there.
    std::function<bool()> m_fnCut;

private:
    bool f_Cut() const { return m_fnCut && m_fnCut(); }
    bool f_Place(const std::string& l_strFolder, const std::string& l_strName, int l_iNamed);

    // what the folder's last save holds, kept so an unchanged category is not read again each time
    std::string m_strFolder;
    int m_iSave = 0;
    tSaveParts m_mapKept;
    int m_nWritten = 0;
};

}  // namespace toms
