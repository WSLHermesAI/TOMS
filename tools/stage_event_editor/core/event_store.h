// event_store.h -- the event files as both editors read them (docs/gameplay/event_editor/09_STORY_LINES.md §4):
//   assets/data/events/categories.json          "folders": the event folders, in order
//   assets/data/events/<folder>/<eventId>.json  one event; "title" / "desc" / "text" are its own words by language, or
//                                               the key of a shared line of text.json
// The game's reader is src/core/game/systems/story/event_files.h; the order here is the same.
#pragma once

#include "stage_project.h"   // Json

#include <string>
#include <vector>

namespace stage {

struct sStoredEvent {
    std::string m_strFolder, m_strPath;   // "ch01", "assets/data/events/ch01/ev_c1_hairpin.json"
    Json m_jFile;
};

struct sEventStore {
    Json m_jFolders = Json::array();   // categories.json "folders": {id, name, note}
    Json m_jGroups = Json::array();    // "groups": the categories, in groups (event_categories.h)
    Json m_jStories = Json::array();   // its group "story": {id, name, color, note}, in order
    std::vector<sStoredEvent> m_vEvents;

    bool f_Read(const std::string& l_strTomsRoot, std::string& l_strErr);
};

extern const char* const g_arrEventWords[3];   // "title", "desc", "text"
std::string f_EventPath(const std::string& l_strFolder, const std::string& l_strId);
std::string f_EventWordKey(const Json& l_jFile, const char* l_pszField);     // its shared key, or "<eventId>.<field>"
Json f_EventWords(const Json& l_jFile, const char* l_pszField);              // its own words, or null

}  // namespace stage
