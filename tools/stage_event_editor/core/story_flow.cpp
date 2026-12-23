// story_flow.cpp -- see story_flow.h.
#include "story_flow.h"

#include "event_categories.h"   // f_FirstFloor

#include <algorithm>

namespace stage {

namespace {

constexpr double g_dAfter = 0.01;       // an event that waits for another comes just after it
constexpr double g_dSameKey = 0.001;
constexpr size_t g_nMaxChangers = 4;    // a value more events change than this (trust, potions) joins no story

std::string f_Text(const Json& l_jJ, const char* l_pszK) {
    return l_jJ.is_object() && l_jJ.contains(l_pszK) && l_jJ[l_pszK].is_string() ? l_jJ[l_pszK].get<std::string>() : std::string();
}

struct sUses { std::set<std::string> m_setChanges, m_setReads, m_setDialogues; };

void f_ReadRecord(const Json& l_jR, sUses& l_oU) {
    const std::string l_strT = f_Text(l_jR, "type");
    if (l_strT.empty()) return;
    if (l_strT == "startDialogue") { l_oU.m_setDialogues.insert(f_Text(l_jR, "dialogue")); return; }
    if (l_strT == "startMission") { l_oU.m_setChanges.insert("mission:" + f_Text(l_jR, "missionId")); return; }
    if (l_strT == "missionComplete") { l_oU.m_setReads.insert("mission:" + f_Text(l_jR, "missionId")); return; }
    if (l_strT == "hasItem") { l_oU.m_setReads.insert("item:" + f_Text(l_jR, "itemId")); return; }
    if (const std::string l_strR = f_ActRef(l_jR); !l_strR.empty()) l_oU.m_setChanges.insert(l_strR);
    if (const std::string l_strR = f_LeafRef(l_jR); !l_strR.empty()) l_oU.m_setReads.insert(l_strR);
}

void f_Walk(const Json& l_jJ, sUses& l_oU) {
    if (l_jJ.is_object()) f_ReadRecord(l_jJ, l_oU);
    if (l_jJ.is_structured()) for (const Json& l_jC : l_jJ) f_Walk(l_jC, l_oU);
}

}  // namespace

cStoryFlow::cStoryFlow(const cEventProject& l_oP) : m_oP(l_oP) {
    std::set<std::string> l_setUsed;
    for (const Json& l_jE : m_oP.m_jS["events"]) for (const Json& l_jC : l_jE["categories"]) if (l_jC.is_string()) l_setUsed.insert(l_jC.get<std::string>());
    for (const Json& l_jC : m_oP.m_jStories) {
        const std::string l_strId = f_Text(l_jC, "id");
        if (l_strId != "side" && l_setUsed.count(l_strId)) m_vStories.push_back(l_strId);
    }
    f_ReadUses();
}

void cStoryFlow::f_ReadUses() {
    std::map<std::string, std::vector<std::string>> l_mapChangers, l_mapReaders;
    for (const Json& l_jE : m_oP.m_jS["events"]) {
        const std::string l_strId = f_Text(l_jE, "id");
        sUses l_oU;
        for (const char* l_pszK : {"actions", "req", "reqRaw"}) f_Walk(l_jE[l_pszK], l_oU);
        l_oU.m_setDialogues.insert(f_Text(l_jE, "dialogue"));
        if (f_Text(l_jE["trigger"], "on") == "varChanged") l_oU.m_setReads.insert("var:" + f_Text(l_jE["trigger"], "var"));
        const std::set<std::string> l_setDialogues = l_oU.m_setDialogues;
        for (const std::string& l_strD : l_setDialogues)
            if (!l_strD.empty() && m_oP.m_jS["dialogues"].contains(l_strD)) f_Walk(m_oP.m_jS["dialogues"][l_strD], l_oU);
        for (const std::string& l_strR : l_oU.m_setChanges) l_mapChangers[l_strR].push_back(l_strId);
        for (const std::string& l_strR : l_oU.m_setReads) {
            if (l_strR.rfind("event:", 0) == 0) m_mapCauses[{l_strR.substr(6), l_strId}].push_back(l_strR);
            else l_mapReaders[l_strR].push_back(l_strId);
        }
        for (const Json& l_jN : l_jE["next"]) if (l_jN.is_string()) m_mapCauses[{l_jN.get<std::string>() == l_strId ? std::string() : l_strId, l_jN.get<std::string>()}].push_back("next");
    }
    for (const auto& [l_strR, l_vReaders] : l_mapReaders) {
        const auto l_itC = l_mapChangers.find(l_strR);
        if (l_itC == l_mapChangers.end() || l_itC->second.size() > g_nMaxChangers) continue;
        for (const std::string& l_strFrom : l_itC->second)
            for (const std::string& l_strTo : l_vReaders) if (l_strFrom != l_strTo) m_mapCauses[{l_strFrom, l_strTo}].push_back(l_strR);
    }
    for (auto l_itCause = m_mapCauses.begin(); l_itCause != m_mapCauses.end();)   // both ends are events that exist
        l_itCause = m_oP.f_Ev(l_itCause->first.first) && m_oP.f_Ev(l_itCause->first.second) ? std::next(l_itCause) : m_mapCauses.erase(l_itCause);
}

bool cStoryFlow::f_InStory(const std::string& l_strEventId, const std::string& l_strStory) const {
    const Json* l_pE = m_oP.f_Ev(l_strEventId);
    if (!l_pE || l_strStory.empty()) return false;
    const Json& l_jC = (*l_pE)["categories"];
    return std::find(l_jC.begin(), l_jC.end(), Json(l_strStory)) != l_jC.end();
}

std::string cStoryFlow::f_StoryOf(const std::string& l_strEventId) const {
    for (const std::string& l_strS : m_vStories) if (f_InStory(l_strEventId, l_strS)) return l_strS;
    return std::string();
}

const sFlowNode* cStoryFlow::f_Node(const std::string& l_strEventId) const {
    for (const sFlowNode& l_oN : m_vNodes) if (l_oN.m_strId == l_strEventId) return &l_oN;
    return nullptr;
}

void cStoryFlow::f_Build(const std::string& l_strStory, const std::string& l_strEventId) {
    m_vNodes.clear();
    m_vLinks.clear();
    for (const Json& l_jE : m_oP.m_jS["events"]) {
        const std::string l_strId = f_Text(l_jE, "id");
        if (l_strStory.empty() ? l_strId != l_strEventId : !f_InStory(l_strId, l_strStory)) continue;
        sFlowNode l_oN;
        l_oN.m_strId = l_strId;
        m_vNodes.push_back(l_oN);
    }
    const size_t l_nMembers = m_vNodes.size();
    for (const auto& [l_pairEnds, l_vRefs] : m_mapCauses) {
        const sFlowNode* l_pA = f_Node(l_pairEnds.first);
        const sFlowNode* l_pB = f_Node(l_pairEnds.second);
        const bool l_bA = l_pA && l_pA->m_bMember, l_bB = l_pB && l_pB->m_bMember;
        if (!l_bA && !l_bB) continue;
        for (const auto& [l_pHas, l_strId] : {std::pair<const sFlowNode*, std::string>{l_pA, l_pairEnds.first}, {l_pB, l_pairEnds.second}})
            if (!l_pHas) {
                sFlowNode l_oN;
                l_oN.m_strId = l_strId;
                l_oN.m_bMember = false;
                m_vNodes.push_back(l_oN);
            }
        m_vLinks.push_back({l_pairEnds.first, l_pairEnds.second, true, l_vRefs});
    }
    if (l_nMembers == 0) return;
    f_Place();
    f_AddOrder();
}

void cStoryFlow::f_Place() {
    std::map<std::string, double> l_mapKey;
    for (const sFlowNode& l_oN : m_vNodes) l_mapKey[l_oN.m_strId] = f_FirstFloor(m_oP, *m_oP.f_Ev(l_oN.m_strId));
    for (size_t l_nPass = 0; l_nPass < m_vNodes.size(); l_nPass++) {   // as many passes as the longest chain; a loop stops there
        bool l_bChanged = false;
        for (const sFlowLink& l_oL : m_vLinks) {
            const double l_dAfter = l_mapKey[l_oL.m_strFrom] + g_dAfter;
            if (l_mapKey[l_oL.m_strTo] < l_dAfter - g_dSameKey) { l_mapKey[l_oL.m_strTo] = l_dAfter; l_bChanged = true; }
        }
        if (!l_bChanged) break;
    }
    for (sFlowNode& l_oN : m_vNodes) l_oN.m_dKey = l_mapKey[l_oN.m_strId];
    std::stable_sort(m_vNodes.begin(), m_vNodes.end(), [](const sFlowNode& l_oA, const sFlowNode& l_oB) {
        return l_oA.m_dKey < l_oB.m_dKey - g_dSameKey || (l_oA.m_dKey < l_oB.m_dKey + g_dSameKey && l_oA.m_bMember && !l_oB.m_bMember);
    });
    // a column for each key; the story's own events in the upper rows, the others under all of them
    int l_iColumn = -1, l_iTop = 0;
    double l_dKey = -1;
    std::map<int, int> l_mapOthers;
    for (sFlowNode& l_oN : m_vNodes) {
        if (l_iColumn < 0 || l_oN.m_dKey > l_dKey + g_dSameKey) { l_iColumn++; l_dKey = l_oN.m_dKey; }
        l_oN.m_iColumn = l_iColumn;
        l_oN.m_iRow = l_oN.m_bMember ? f_FreeRow(l_oN) : l_mapOthers[l_iColumn]++;
        if (l_oN.m_bMember) l_iTop = std::max(l_iTop, l_oN.m_iRow + 1);
    }
    for (sFlowNode& l_oN : m_vNodes) if (!l_oN.m_bMember) l_oN.m_iRow += l_iTop;
}

// the first row where the event covers no other, and no link to it runs along the row through another event: two events
// that follow the same one are then under each other, as a branch
int cStoryFlow::f_FreeRow(const sFlowNode& l_oNew) const {
    const auto l_fnTaken = [&](int l_iRow, int l_iAfter, int l_iTo) {   // an event in the row, in a column from l_iAfter + 1 to l_iTo
        for (const sFlowNode& l_oN : m_vNodes) {
            if (&l_oN == &l_oNew) break;   // the ones after it have no place yet
            if (l_oN.m_bMember && l_oN.m_iRow == l_iRow && l_oN.m_iColumn > l_iAfter && l_oN.m_iColumn <= l_iTo) return true;
        }
        return false;
    };
    for (int l_iRow = 0;; l_iRow++) {
        bool l_bFree = !l_fnTaken(l_iRow, l_oNew.m_iColumn - 1, l_oNew.m_iColumn);
        for (const sFlowLink& l_oL : m_vLinks) {
            if (l_oL.m_strTo != l_oNew.m_strId) continue;
            const sFlowNode* l_pA = f_Node(l_oL.m_strFrom);
            if (l_pA->m_bMember && l_pA->m_iRow == l_iRow && l_fnTaken(l_iRow, l_pA->m_iColumn, l_oNew.m_iColumn - 1)) l_bFree = false;
        }
        if (l_bFree) return l_iRow;
    }
}

void cStoryFlow::f_AddOrder() {
    // an event of the story that waits for no other of them follows the ones on the nearest floor below
    std::set<std::string> l_setCaused;
    for (const sFlowLink& l_oL : m_vLinks) if (f_Node(l_oL.m_strFrom)->m_bMember && f_Node(l_oL.m_strTo)->m_bMember) l_setCaused.insert(l_oL.m_strTo);
    std::vector<sFlowLink> l_vOrder;
    for (const sFlowNode& l_oN : m_vNodes) {
        if (!l_oN.m_bMember || l_setCaused.count(l_oN.m_strId)) continue;
        int l_iBefore = -1;
        for (const sFlowNode& l_oB : m_vNodes) if (l_oB.m_bMember && l_oB.m_iColumn < l_oN.m_iColumn) l_iBefore = std::max(l_iBefore, l_oB.m_iColumn);
        for (const sFlowNode& l_oB : m_vNodes) if (l_oB.m_bMember && l_oB.m_iColumn == l_iBefore) l_vOrder.push_back({l_oB.m_strId, l_oN.m_strId, false, {}});
    }
    m_vLinks.insert(m_vLinks.begin(), l_vOrder.begin(), l_vOrder.end());
}

}  // namespace stage
