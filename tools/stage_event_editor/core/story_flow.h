// story_flow.h -- a whole story as a flow of events (docs/gameplay/event_editor/09_STORY_LINES.md §6c), for the editor's
// "Story flow" tab.
//
// A story is a category of the group "story" (main, liora, bell ...). Its events are joined in two ways:
//   Cause   an event changes a flag, variable, counter, mission or item that a later one reads (in its own data or in the
//           dialogue it opens), waits for the other to be done, or is started by its "next" list
//   Order   nothing but the tower: the event is on the next floor up
// Events of other stories that cause or follow one of the story's events are shown too (m_bMember false).
#pragma once

#include "event_project.h"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace stage {

struct sFlowNode {
    std::string m_strId;
    bool m_bMember = true;     // of the story shown
    double m_dKey = 0;         // where on the way up: its floor's number, or just after what it waits for
    int m_iColumn = 0, m_iRow = 0;
};

struct sFlowLink {
    std::string m_strFrom, m_strTo;
    bool m_bCause = false;                // false: only the order of the floors
    std::vector<std::string> m_vRefs;     // Cause: "flag:c1.spared_soldier", "event:ev_bell_rope", "next" ...
};

class cStoryFlow {
public:
    static constexpr const char* m_pszMain = "main";

    explicit cStoryFlow(const cEventProject& l_oP);

    // the stories that have events, in the order of categories.json ("side" is left out: it is every side story at once)
    const std::vector<std::string>& f_Stories() const { return m_vStories; }
    std::string f_StoryOf(const std::string& l_strEventId) const;   // the main story first; "" = it belongs to none
    bool f_InStory(const std::string& l_strEventId, const std::string& l_strStory) const;

    // l_strStory "": only l_strEventId and what it is joined to
    void f_Build(const std::string& l_strStory, const std::string& l_strEventId);
    const std::vector<sFlowNode>& f_Nodes() const { return m_vNodes; }
    const std::vector<sFlowLink>& f_Links() const { return m_vLinks; }
    const sFlowNode* f_Node(const std::string& l_strEventId) const;

private:
    void f_ReadUses();
    void f_Place();
    int f_FreeRow(const sFlowNode& l_oNew) const;
    void f_AddOrder();

    const cEventProject& m_oP;
    std::vector<std::string> m_vStories;
    std::map<std::pair<std::string, std::string>, std::vector<std::string>> m_mapCauses;   // (from, to) -> refs, of all events
    std::vector<sFlowNode> m_vNodes;
    std::vector<sFlowLink> m_vLinks;
};

}  // namespace stage
