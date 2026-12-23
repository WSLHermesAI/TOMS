// event_categories.h -- the categories of every event (docs/gameplay/event_editor/09_STORY_LINES.md §3), for the event
// editor's category list.
//
// categories.json names them, in groups. The ones "set" by "hand" (main, side, the stories) are written in the event's
// file; the others are worked out here from what the event gives, how it starts and where it is, so they are always right
// after an edit and are never saved. An object holds the result for the project as it was when it was made.
#pragma once

#include "event_project.h"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace stage {

struct sEventCategory {
    std::string m_strId, m_strColor;
    Json m_jName, m_jNote;      // {zh_TW, en}; the note may be null
    bool m_bHand = false;       // written in the event's file
};

struct sCategoryGroup {
    std::string m_strId;
    Json m_jName;
    std::vector<sEventCategory> m_vCategories;
};

// The number of the lowest tower floor where the player can meet the event (an NPC's floor for a talk); 0 = none.
double f_FirstFloor(const cEventProject& l_oP, const Json& l_jE);

class cEventCategories {
public:
    explicit cEventCategories(const cEventProject& l_oP);

    const std::vector<sCategoryGroup>& f_Groups() const { return m_vGroups; }
    const sEventCategory* f_Category(const std::string& l_strId) const;
    const std::vector<std::string>& f_Of(const std::string& l_strEventId) const;   // in the order of categories.json
    bool f_HasAll(const std::string& l_strEventId, const std::set<std::string>& l_setIds) const;
    int f_Count(const std::string& l_strId, const std::set<std::string>& l_setWith = {}) const;   // events with it and all of l_setWith
    std::vector<std::string> f_Events(const std::set<std::string>& l_setIds) const;   // the events with all of them, from the lowest floor up

private:
    void f_ReadGroups(const Json& l_jGroups);

    std::vector<sCategoryGroup> m_vGroups;
    std::map<std::string, std::vector<std::string>> m_mapOf;   // event -> its categories
    std::vector<std::string> m_vOrder;                         // the events, from the lowest floor up
};

// The event's hand-set categories with l_strId put in or taken out, in the order of categories.json. A story put on an
// event that is in neither the main story nor a side story makes it a side story too.
Json f_WithCategory(const cEventCategories& l_oC, const Json& l_jHas, const std::string& l_strId, bool l_bOn);

}  // namespace stage
