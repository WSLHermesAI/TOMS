// event_files.h -- the game's events, one JSON file each (docs/gameplay/event_editor/09_STORY_LINES.md §4).
//
//   assets/data/events/categories.json                "folders": the event folders, in order (a folder cannot be listed
//                                                      on Android, so a new one is added there); "groups": the editor's
//   assets/data/events/<folder>/<eventId>.json        one event, with its words in it
//
// An event's "title", "desc" and "text" are its own words ({"zh_TW": ..., "en": ...}) or the key of a line of
// text.json that several events share ("chest.event_title"). f_Load turns its own words into text keys
// ("<eventId>.title"), so the rest of the game keeps naming a line by its key; f_Words are those keys' lines, for
// cLocale::f_AddText.
#pragma once
#include <map>
#include <string>
#include <vector>

#include <json.hpp>

namespace toms {

struct sEventFile {
    std::string m_strId, m_strFolder;
    nlohmann::json m_jRec;   // the file, with "title" / "desc" / "text" as text keys
};

// "pickup": what stepping on the event's tile gives or costs, each time (an action runs once an event, and a small
// find can stand on several floors).
struct sEventPickup {
    int m_iHp = 0, m_iGold = 0;
    bool m_bShard = false;   // a memory shard
    bool f_Any() const { return m_iHp != 0 || m_iGold != 0 || m_bShard; }
};
sEventPickup f_EventPickup(const nlohmann::json& l_jRec);

class cEventFiles {
public:
    // Reads every event of `l_strDir` (data/events) in the order of `l_strFoldersFile`'s folders, by file name inside
    // one. False when there is none. A file that does not fit is left out and named in f_Problems.
    bool f_Load(const std::string& l_strDir, const std::string& l_strFoldersFile);

    const std::vector<sEventFile>& f_All() const { return m_vAll; }
    const sEventFile* f_Find(const std::string& l_strId) const;
    nlohmann::json f_Records() const;   // every record, in order, as one list
    const std::map<std::string, nlohmann::json>& f_Words() const { return m_mapWords; }   // text key -> {language: text}
    const std::vector<std::string>& f_Folders() const { return m_vFolders; }
    const std::vector<std::string>& f_Problems() const { return m_vProblems; }

private:
    void f_AddFile(const std::string& l_strPath, const std::string& l_strFolder, const std::string& l_strName);

    std::vector<sEventFile> m_vAll;
    std::map<std::string, size_t> m_mapIndex;
    std::map<std::string, nlohmann::json> m_mapWords;
    std::vector<std::string> m_vFolders, m_vProblems;
};

}  // namespace toms
