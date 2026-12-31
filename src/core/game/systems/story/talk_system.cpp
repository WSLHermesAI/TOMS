// talk_system.cpp -- see talk_system.h.
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "talk_system.h"

#include <algorithm>
#include <set>

namespace toms::talk {

namespace {
std::string f_Str(const nlohmann::json& l_jJ, const char* l_pszKey) {
    auto l_oIt = l_jJ.find(l_pszKey);
    return l_oIt != l_jJ.end() && l_oIt->is_string() ? l_oIt->get<std::string>() : std::string();
}
} // namespace

bool f_ParseNpc(const nlohmann::json& l_jJ, sNpcDef& l_oOut, std::string* l_pErr) {
    auto l_fnFail = [&](const char* l_pszWhy) { if (l_pErr) *l_pErr = l_pszWhy; return false; };
    if (!l_jJ.is_object()) return l_fnFail("not an object");
    l_oOut = sNpcDef{};
    l_oOut.m_strId = f_Str(l_jJ, toms::field::g_pszNpcId);
    if (l_oOut.m_strId.empty()) return l_fnFail("no npcId");
    l_oOut.m_strNameKey = f_Str(l_jJ, toms::field::g_pszName);
    l_oOut.m_strGreetingKey = f_Str(l_jJ, toms::field::g_pszGreeting);
    l_oOut.m_strSprite = f_Str(l_jJ, toms::field::g_pszSprite);
    if (l_jJ.contains(toms::field::g_pszLook) && l_jJ[toms::field::g_pszLook].is_object()) l_oOut.m_jLook = l_jJ[toms::field::g_pszLook];
    const nlohmann::json l_jChat = l_jJ.value(toms::field::g_pszChat, nlohmann::json::object());
    if (l_jChat.contains(toms::field::g_pszLines) && l_jChat[toms::field::g_pszLines].is_array())
        for (const auto& l_jL : l_jChat[toms::field::g_pszLines]) {
            sChatLine l_oLine;
            if (l_jL.is_string()) l_oLine.m_strDialogue = l_jL.get<std::string>();
            else if (l_jL.is_object()) {
                l_oLine.m_strDialogue = f_Str(l_jL, toms::field::g_pszDialogue);
                l_oLine.m_strScene = f_Str(l_jL, toms::field::g_pszScene);
                if (l_jL.contains(toms::field::g_pszRequires)) l_oLine.m_jRequires = l_jL[toms::field::g_pszRequires];
                if (l_jL.contains(toms::field::g_pszActions)) l_oLine.m_jActions = l_jL[toms::field::g_pszActions];
            }
            if (!l_oLine.m_strDialogue.empty()) l_oOut.m_vLines.push_back(l_oLine);
        }
    if (l_oOut.m_vLines.empty()) return l_fnFail("no chat line");
    const std::string l_strOrder = f_Str(l_jChat, toms::field::g_pszOrder);
    l_oOut.m_eOrder = l_strOrder == "stay" ? eChatOrder::Stay : l_strOrder == "random" ? eChatOrder::Random : eChatOrder::Loop;
    if (l_jJ.contains(toms::field::g_pszTopics) && l_jJ[toms::field::g_pszTopics].is_object()) l_oOut.m_bMenuAlways = f_Str(l_jJ[toms::field::g_pszTopics], "menu") == "always";   // name-ok: a talk's topic menu, not the mini map's
    return true;
}

sNpcDef f_DefaultNpc(const std::string& l_strNpcId, const std::string& l_strDialogue) {
    sNpcDef l_oD;
    l_oD.m_strId = l_strNpcId;
    l_oD.m_vLines.push_back({l_strDialogue, nlohmann::json(), nlohmann::json()});
    return l_oD;
}

std::map<std::string, std::vector<sTopic>> f_CollectTopics(const std::vector<nlohmann::json>& l_vPools) {
    std::map<std::string, std::vector<sTopic>> l_mapOut;
    std::set<std::string> l_setWoken;   // events some other event names in `next`
    for (const auto& l_jPool : l_vPools)
        if (l_jPool.is_array())
            for (const auto& l_jE : l_jPool)
                if (l_jE.is_object() && l_jE.contains(toms::field::g_pszNext) && l_jE[toms::field::g_pszNext].is_array())
                    for (const auto& l_jN : l_jE[toms::field::g_pszNext]) if (l_jN.is_string()) l_setWoken.insert(l_jN.get<std::string>());
    int l_iSeq = 0;
    for (const auto& l_jPool : l_vPools) {
        if (!l_jPool.is_array()) continue;
        for (const auto& l_jE : l_jPool) {
            if (!l_jE.is_object()) continue;
            ++l_iSeq;
            const nlohmann::json l_jTrig = l_jE.value(toms::field::g_pszTrigger, nlohmann::json());
            if (!l_jTrig.is_object() || f_Str(l_jTrig, toms::field::g_pszOn) != toms::event_trigger::g_pszTalk) continue;
            sTopic l_oT;
            l_oT.m_strEventId = f_Str(l_jE, toms::field::g_pszEventId);
            l_oT.m_strNpc = f_Str(l_jTrig, toms::field::g_pszNpc);
            if (l_oT.m_strEventId.empty() || l_oT.m_strNpc.empty()) continue;
            l_oT.m_strTitleKey = l_jE.value(toms::field::g_pszTitle, l_oT.m_strEventId + ".title");
            l_oT.m_strDialogue = f_Str(l_jE, toms::field::g_pszDialogue);
            l_oT.m_strAfterDialogue = f_Str(l_jE, toms::field::g_pszAfterDialogue);
            if (l_jE.contains(toms::field::g_pszRequires)) l_oT.m_jRequires = l_jE[toms::field::g_pszRequires];
            if (l_jE.contains(toms::field::g_pszTopicOrder) && l_jE[toms::field::g_pszTopicOrder].is_number_integer()) l_oT.m_iOrder = l_jE[toms::field::g_pszTopicOrder].get<int>();
            l_oT.m_bRepeatable = !l_jE.value(toms::field::g_pszOnce, true);
            if (l_jE.contains(toms::field::g_pszMaxTimes) && l_jE[toms::field::g_pszMaxTimes].is_number_integer()) l_oT.m_iMaxTimes = std::max(0, l_jE[toms::field::g_pszMaxTimes].get<int>());
            l_oT.m_iSeq = l_iSeq;
            l_oT.m_bNeedsWake = l_setWoken.count(l_oT.m_strEventId) > 0;
            l_mapOut[l_oT.m_strNpc].push_back(l_oT);
        }
    }
    for (auto& [l_strNpc, l_vList] : l_mapOut)
        std::stable_sort(l_vList.begin(), l_vList.end(), [](const sTopic& l_oA, const sTopic& l_oB) {
            return l_oA.m_iOrder != l_oB.m_iOrder ? l_oA.m_iOrder < l_oB.m_iOrder : l_oA.m_iSeq < l_oB.m_iSeq;
        });
    return l_mapOut;
}

std::vector<sMenuEntry> f_MenuTopics(const std::vector<sTopic>& l_vTopics, const cTalkQuery& l_oQ) {
    std::vector<sMenuEntry> l_vOpen, l_vDone;
    for (const sTopic& l_oT : l_vTopics) {
        const bool l_bRunsLeft = l_oT.m_bRepeatable && (l_oT.m_iMaxTimes == 0 || l_oQ.f_EventCount(l_oT.m_strEventId) < l_oT.m_iMaxTimes);
        if (l_oQ.f_EventFinished(l_oT.m_strEventId) && !l_bRunsLeft) {
            if (!l_oT.m_strAfterDialogue.empty()) l_vDone.push_back({l_oT.m_strEventId, true});
        } else if ((!l_oT.m_bNeedsWake || l_oQ.f_EventStarted(l_oT.m_strEventId)) && l_oQ.f_Holds(l_oT.m_jRequires)) {
            l_vOpen.push_back({l_oT.m_strEventId, false});
        }
    }
    l_vOpen.insert(l_vOpen.end(), l_vDone.begin(), l_vDone.end());
    return l_vOpen;
}

std::vector<int> f_AvailableLines(const sNpcDef& l_oNpc, const cTalkQuery& l_oQ) {
    std::vector<int> l_vOut;
    for (int l_iI = 0; l_iI < (int)l_oNpc.m_vLines.size(); ++l_iI)
        if (l_oQ.f_Holds(l_oNpc.m_vLines[l_iI].m_jRequires)) l_vOut.push_back(l_iI);
    return l_vOut;
}

int f_NextChatLine(const sNpcDef& l_oNpc, sNpcTalkState& l_oState, cTalkQuery& l_oQ) {
    const std::vector<int> l_vAvail = f_AvailableLines(l_oNpc, l_oQ);
    if (l_vAvail.empty()) return -1;
    const int l_iN = (int)l_vAvail.size();
    if (l_iN == 1) {   // one line: always it; the index still moves, so a line that joins later comes up in turn
        if (l_oNpc.m_eOrder == eChatOrder::Loop) ++l_oState.m_iIndex;
        return l_vAvail[0];
    }
    if (l_oNpc.m_eOrder == eChatOrder::Random) {
        int l_iPick = l_oQ.f_Random(l_iN);
        if (l_vAvail[l_iPick] == l_oState.m_iLastRandom) l_iPick = (l_iPick + 1 + l_oQ.f_Random(l_iN - 1)) % l_iN;   // never twice in a row
        l_oState.m_iLastRandom = l_vAvail[l_iPick];
        return l_vAvail[l_iPick];
    }
    int l_iAt = l_oState.m_iIndex;
    if (l_oNpc.m_eOrder == eChatOrder::Stay) l_iAt = std::min(l_iAt, l_iN - 1);
    const int l_iLine = l_vAvail[l_iAt % l_iN];
    if (l_oNpc.m_eOrder == eChatOrder::Loop || l_oState.m_iIndex < l_iN - 1) ++l_oState.m_iIndex;
    return l_iLine;
}

sTalkPlan f_PlanTalk(const sNpcDef& l_oNpc, const std::vector<sTopic>& l_vTopics, sNpcTalkState& l_oState, cTalkQuery& l_oQ) {
    sTalkPlan l_oPlan;
    l_oPlan.m_vMenu = f_MenuTopics(l_vTopics, l_oQ);
    const int l_iOpen = (int)std::count_if(l_oPlan.m_vMenu.begin(), l_oPlan.m_vMenu.end(), [](const sMenuEntry& l_oM) { return !l_oM.m_bFinished; });
    if (l_oPlan.m_vMenu.empty()) {
        l_oPlan.m_iChatLine = f_NextChatLine(l_oNpc, l_oState, l_oQ);
        l_oPlan.m_eKind = l_oPlan.m_iChatLine >= 0 ? eTalkKind::Chat : eTalkKind::Nothing;
    } else if (l_oPlan.m_vMenu.size() == 1 && l_iOpen == 1 && !l_oNpc.m_bMenuAlways) {
        l_oPlan.m_eKind = eTalkKind::Topic;
        l_oPlan.m_oTopic = l_oPlan.m_vMenu[0];
        l_oPlan.m_vMenu.clear();
    } else {
        l_oPlan.m_eKind = eTalkKind::Menu;
    }
    ++l_oState.m_iCount;
    return l_oPlan;
}

std::string f_StartNode(const nlohmann::json& l_jDialogue, const cTalkQuery& l_oQ) {
    if (!l_jDialogue.is_object() || !l_jDialogue.contains(toms::field::g_pszStart)) return std::string();
    const nlohmann::json& l_jS = l_jDialogue[toms::field::g_pszStart];
    if (l_jS.is_string()) return l_jS.get<std::string>();
    if (l_jS.is_array())
        for (const auto& l_jC : l_jS)
            if (l_jC.is_object() && l_oQ.f_Holds(l_jC.value(toms::field::g_pszRequires, nlohmann::json()))) return f_Str(l_jC, toms::field::g_pszNode);
    return std::string();
}

} // namespace toms::talk
