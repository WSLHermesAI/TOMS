// story_talk.cpp -- dialogue and the NPCs' topics (docs/gameplay/event_editor/08_NPC_DIALOGUE.md), part of cStorySystem (story_system.h).
#include "story_system.h"
#include "story_signals.h"

#include "Audio.h"
#include "anim_clip.h"
#include "battle_tuning.h"
#include "condition.h"
#include "dialogue_state.h"
#include "event_bus.h"
#include "field_keys.h"
#include "game_art.h"
#include "game_condition.h"
#include "game_content.h"
#include "game_events.h"
#include "game_helpers.h"
#include "localization.h"
#include "mission_system.h"
#include "overlays.h"
#include "owned_gear.h"
#include "player.h"
#include "res_keys.h"
#include "run_state.h"
#include "save_system.h"
#include "talk_system.h"
#include "text_keys.h"
#include "vfs.h"

#include <json.hpp>

#include <cstdio>
#include <functional>
#include <map>
#include <random>
#include <string>
#include <utility>
#include <vector>

using namespace toms::game_detail;

// The game's answers to talk_system's questions.
namespace {
class cGameTalkQuery : public toms::talk::cTalkQuery {
public:
    cGameTalkQuery(std::function<bool(const nlohmann::json&)> l_fnHolds, const toms::cRunStoryState& l_oRun, std::mt19937& l_oRng)
        : m_fnHolds(std::move(l_fnHolds)), m_oRun(l_oRun), m_oRng(l_oRng) {}
    bool f_Holds(const nlohmann::json& l_jC) const override { return m_fnHolds(l_jC); }
    bool f_EventStarted(const std::string& l_strId) const override { return m_oRun.f_EventStarted(l_strId); }
    bool f_EventFinished(const std::string& l_strId) const override { return m_oRun.f_EventFinished(l_strId); }
    int f_EventCount(const std::string& l_strId) const override { return m_oRun.f_EventCount(l_strId); }
    int f_Random(int l_iN) override { return l_iN <= 1 ? 0 : std::uniform_int_distribution<int>(0, l_iN - 1)(m_oRng); }
private:
    std::function<bool(const nlohmann::json&)> m_fnHolds;
    const toms::cRunStoryState& m_oRun;
    std::mt19937& m_oRng;
};
}  // namespace

void toms::cStorySystem::f_StartDialogue(const std::string& l_strNpc, const tDress& l_fnDress) {
    m_oDlg.m_strDlgNpc = l_strNpc;
    m_oDlg.m_strDlgSpeaker.clear();
    m_oDlg.m_strDlgTalkNpc.clear();
    nlohmann::json l_jTalk = f_ReadDialogue(l_strNpc);
    if (l_fnDress) l_fnDress(l_jTalk);
    f_OpenDialogue(l_jTalk, eDlgMode::Plain);
}

nlohmann::json toms::cStorySystem::f_ReadDialogue(const std::string& l_strId) const {
    if (l_strId.empty()) return nlohmann::json();
    return f_ReadJsonFile(m_oArt.f_PathFor(toms::pattern::g_pszDialogue, l_strId));
}

bool toms::cStorySystem::f_Holds(const nlohmann::json& l_jCondition) const {
    return toms::f_Evaluate(l_jCondition, cGameConditionContext(m_oPl, m_oMeta, m_mapMissionTrackers, m_oRun, m_oGear.f_Equipped(), &m_strCurStage));
}

bool toms::cStorySystem::f_OpenDialogue(const nlohmann::json& l_jData, eDlgMode l_eMode) {
    m_oDlg.m_vDlgChoices.clear();
    m_oDlg.m_jDlgData = l_jData;
    m_oDlg.m_eDlgMode = l_eMode;
    if (l_eMode != eDlgMode::Topic && l_eMode != eDlgMode::After) m_oDlg.m_strDlgEvent.clear();
    m_oDlg.m_bDlgFinishOnClose = l_eMode == eDlgMode::Topic && l_jData.is_object() && l_jData.value(toms::field::g_pszFinishOnClose, false);
    cGameTalkQuery l_oQ([this](const nlohmann::json& l_jC) { return f_Holds(l_jC); }, m_oRun, m_oDlg.m_oTalkRng);
    const std::string l_strStart = toms::talk::f_StartNode(l_jData, l_oQ);
    if (l_strStart.empty()) { m_oDlg.m_bInDialogue = false; return false; }
    m_oDlg.m_bInDialogue = true;
    m_oDlg.m_strDlgNode = l_strStart;
    m_oDlg.m_iDlgSel = 0;
    f_EnterNode(m_oDlg.m_strDlgNode);
    if (m_oDlg.m_bInDialogue) m_oAudio.f_Play(toms::key::g_pszSfxDialoguePopup);
    return m_oDlg.m_bInDialogue;
}

void toms::cStorySystem::f_EnterNode(const std::string& l_strNode) {
    m_oDlg.m_vDlgChoices.clear();
    if (!m_oDlg.m_jDlgData.contains(toms::field::g_pszNodes) || !m_oDlg.m_jDlgData[toms::field::g_pszNodes].contains(l_strNode)) {
        f_EndDialogue(); return;   // missing node -> close safely (no nlohmann throw / abort)
    }
    const auto& l_jN = m_oDlg.m_jDlgData[toms::field::g_pszNodes][l_strNode];
    if (!l_jN.is_object() || !l_jN.contains(toms::field::g_pszChoices)) return;
    for (auto& l_jC : l_jN[toms::field::g_pszChoices]) {
        if (!l_jC.is_object()) continue;
        // Milestone 3: a choice's optional `requires` gates whether it appears at all, evaluated
        // via the shared Condition Evaluator (condition.h).
        if (l_jC.contains(toms::field::g_pszRequires) && !f_Holds(l_jC[toms::field::g_pszRequires])) continue;
        if (l_jC.value(toms::field::g_pszWeaponTrial, false)) {   // one "Try the ..." a weapon of data/weapon_trial.json, in its order
            for (const sTrialWeapon& l_oW : m_oTuning.m_vTrialWeapons) {
                if (!l_oW.m_bOffered || !m_oData.m_mapEquipmentDefs.count(l_oW.m_strId)) continue;   // (not offered: a store weapon; or one the items do not have)
                sDialogueChoice l_oTry;
                l_oTry.m_strLabel = m_oLocale.f_Field(l_oW.m_jLabel);
                l_oTry.m_jAction = {{toms::field::g_pszType, "tryWeapon"}, {toms::field::g_pszWeapon, l_oW.m_strId}};   // name-ok (the action's type)
                l_oTry.m_strId = l_oW.m_strId;
                m_oDlg.m_vDlgChoices.push_back(l_oTry);
            }
            continue;
        }
        sDialogueChoice l_oCh;
        l_oCh.m_strLabel = l_jC.contains(toms::field::g_pszLabel) ? m_oLocale.f_Field(l_jC[toms::field::g_pszLabel]) : "";
        l_oCh.m_strNext  = l_jC.contains(toms::field::g_pszNext) && l_jC[toms::field::g_pszNext].is_string() ? l_jC[toms::field::g_pszNext].get<std::string>() : "";
        if (l_jC.contains(toms::field::g_pszAction)) l_oCh.m_jAction = l_jC[toms::field::g_pszAction];
        if (l_jC.contains(toms::field::g_pszActions)) l_oCh.m_jActions = l_jC[toms::field::g_pszActions];
        l_oCh.m_bFinish = l_jC.value(toms::field::g_pszFinish, false);
        if (l_jC.contains(toms::field::g_pszFire) && l_jC[toms::field::g_pszFire].is_array())
            for (const auto& l_jF : l_jC[toms::field::g_pszFire]) if (l_jF.is_string()) l_oCh.m_vFire.push_back(l_jF.get<std::string>());
        l_oCh.m_strId = l_jC.value(toms::field::g_pszId, std::string());
        m_oDlg.m_vDlgChoices.push_back(l_oCh);
    }
    m_oDlg.m_iDlgSel = 0;
}

void toms::cStorySystem::f_ChooseDialogue(int l_iIdx) {
    if (!m_oDlg.m_bInDialogue) return;
    if (l_iIdx < 0 || l_iIdx >= (int)m_oDlg.m_vDlgChoices.size()) return;
    m_oBus.f_Publish(toms::sProgressChanged{});   // dialogue choices move story flags/beats, which the meta save holds
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    auto l_oCh = m_oDlg.m_vDlgChoices[l_iIdx];   // copy: runDialogueAction (e.g. enterBattle) may resize dlgChoices
    toms::f_GlobalEventBus().f_Publish(toms::sChoiceMade{m_oDlg.m_strDlgNpc, l_oCh.m_strLabel});
    if (m_oDlg.m_eDlgMode == eDlgMode::Menu) {   // the topic menu: the action says which line (openTopicMenu)
        const std::string l_strPick = l_oCh.m_jAction.value(toms::field::g_pszMenu, std::string());
        const std::string l_strNpc = m_oDlg.m_strDlgTalkNpc;
        if (l_strPick == "topic") f_OpenTopic(l_oCh.m_jAction.value(toms::field::g_pszEventId, std::string()), l_oCh.m_jAction.value(toms::field::g_pszFinished, false));
        else if (l_strPick == "chat") {
            cGameTalkQuery l_oQ([this](const nlohmann::json& l_jC) { return f_Holds(l_jC); }, m_oRun, m_oDlg.m_oTalkRng);
            const int l_iLine = toms::talk::f_NextChatLine(f_NpcDef(l_strNpc), m_oRun.f_NpcTalk(l_strNpc), l_oQ);
            if (l_iLine >= 0) f_PlayChatLine(l_strNpc, l_iLine); else f_EndDialogue();
        } else f_EndDialogue();
        return;
    }
    const std::string l_strEventId = m_oDlg.m_strDlgEvent;
    const bool l_bTopic = m_oDlg.m_eDlgMode == eDlgMode::Topic;
    // A topic's choices are remembered per event (choiceMade {eventId, id}), so later dialogues and events can ask
    // which way the player went.
    if (l_bTopic && !l_oCh.m_strId.empty()) m_oRun.f_MakeChoice(l_strEventId, l_oCh.m_strId, true);
    m_oDlg.m_bDlgReplaced = false;
    if (!l_oCh.m_jAction.is_null()) f_RunStoryActions(l_oCh.m_jAction);
    if (!l_oCh.m_jActions.is_null()) f_RunStoryActions(l_oCh.m_jActions);
    if (m_oDlg.m_bDlgReplaced) { m_oDlg.m_bDlgReplaced = false; return; }   // the choice opened another dialogue (a scene goes on): it stays
    if (l_bTopic) {   // an after-dialogue's `finish` / `fire` are ignored: the event is already finished
        for (const std::string& l_strF : l_oCh.m_vFire) f_WakeEvent(l_strF);
        if (l_oCh.m_bFinish) f_FinishTalkEvent(l_strEventId);
    }
    if (!m_oDlg.m_bInDialogue) return;    // an action (e.g. enterBattle) may have already ended the dialogue
    if (l_oCh.m_strNext.empty()) { f_EndDialogue(); return; }
    m_oDlg.m_strDlgNode = l_oCh.m_strNext; f_EnterNode(m_oDlg.m_strDlgNode);
}

void toms::cStorySystem::f_EndDialogue() {
    if (m_oDlg.m_bInDialogue && m_oDlg.m_eDlgMode == eDlgMode::Topic && m_oDlg.m_bDlgFinishOnClose && !m_oDlg.m_strDlgEvent.empty()) f_FinishTalkEvent(m_oDlg.m_strDlgEvent);
    m_oDlg.m_bInDialogue = false;
    m_oDlg.m_vDlgChoices.clear();
    m_oDlg.m_eDlgMode = eDlgMode::Plain;
    m_oDlg.m_bDlgFinishOnClose = false;
}

void toms::cStorySystem::f_LoadNpcs() {
    m_oData.m_mapNpcDefs.clear();
    const std::string l_strDir = m_oArt.f_PathOf(toms::key::g_pszFolderNpcs) + "/";
    for (const std::string& l_strName : toms::f_VfsListDir(l_strDir)) {
        if (l_strName.size() < 5 || l_strName.compare(l_strName.size() - 5, 5, ".json") != 0) continue;
        toms::talk::sNpcDef l_oD;
        std::string l_strErr;
        if (toms::talk::f_ParseNpc(f_ReadJsonFile(l_strDir + l_strName), l_oD, &l_strErr)) m_oData.m_mapNpcDefs[l_oD.m_strId] = l_oD;
        else fprintf(stderr, "[assets] npcs/%s: %s\n", l_strName.c_str(), l_strErr.c_str());
    }
    // Event variables (story/vars.json, the event editor's Variables tab): defaults and ranges.
    std::map<std::string, toms::sVarDecl> l_mapDecls;
    nlohmann::json l_jVj = f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataStoryVars));
    if (l_jVj.is_object())
        for (auto& [l_strK, l_jV] : l_jVj.items()) {
            if (l_strK.empty() || l_strK[0] == '_' || !l_jV.is_object()) continue;
            toms::sVarDecl l_oD;
            l_oD.m_iDef = toms::f_VarNumber(l_jV.value(toms::field::g_pszDefault, nlohmann::json(0)));
            if (l_jV.value(toms::field::g_pszType, std::string()) == "bool") { l_oD.m_iLo = 0; l_oD.m_iHi = 1; }
            if (l_jV.contains(toms::field::g_pszMin) && l_jV[toms::field::g_pszMin].is_number_integer()) l_oD.m_iLo = l_jV[toms::field::g_pszMin].get<int>();
            if (l_jV.contains(toms::field::g_pszMax) && l_jV[toms::field::g_pszMax].is_number_integer()) l_oD.m_iHi = l_jV[toms::field::g_pszMax].get<int>();
            l_mapDecls[l_strK] = l_oD;
        }
    m_oRun.f_SetVarDecls(l_mapDecls);
    fprintf(stderr, "[assets] npcs: %zu files, %zu with topics; %zu event variables\n", m_oData.m_mapNpcDefs.size(), m_oData.m_mapNpcTopics.size(), l_mapDecls.size());
}

const toms::talk::sNpcDef& toms::cStorySystem::f_NpcDef(const std::string& l_strNpcId) {
    auto l_itIt = m_oData.m_mapNpcDefs.find(l_strNpcId);
    if (l_itIt == m_oData.m_mapNpcDefs.end()) l_itIt = m_oData.m_mapNpcDefs.emplace(l_strNpcId, toms::talk::f_DefaultNpc(l_strNpcId, l_strNpcId)).first;   // no NPC file
    return l_itIt->second;
}

void toms::cStorySystem::f_TalkTo(const std::string& l_strNpcId) {
    if (l_strNpcId.empty() || m_oOverlays.f_ModalActive()) return;
    const toms::talk::sNpcDef& l_oNpc = f_NpcDef(l_strNpcId);
    static const std::vector<toms::talk::sTopic> l_vNone;
    auto l_itT = m_oData.m_mapNpcTopics.find(l_strNpcId);
    cGameTalkQuery l_oQ([this](const nlohmann::json& l_jC) { return f_Holds(l_jC); }, m_oRun, m_oDlg.m_oTalkRng);
    const toms::talk::sTalkPlan l_oPlan = toms::talk::f_PlanTalk(l_oNpc, l_itT == m_oData.m_mapNpcTopics.end() ? l_vNone : l_itT->second, m_oRun.f_NpcTalk(l_strNpcId), l_oQ);
    m_oBus.f_Publish(toms::sProgressChanged{});   // the talk index and count are saved with the run
    m_oDlg.m_strDlgTalkNpc = l_strNpcId;
    switch (l_oPlan.m_eKind) {
        case toms::talk::eTalkKind::Chat:  f_PlayChatLine(l_strNpcId, l_oPlan.m_iChatLine); break;
        case toms::talk::eTalkKind::Topic: f_OpenTopic(l_oPlan.m_oTopic.m_strEventId, l_oPlan.m_oTopic.m_bFinished); break;
        case toms::talk::eTalkKind::Menu:  f_OpenTopicMenu(l_strNpcId, l_oPlan.m_vMenu); break;
        case toms::talk::eTalkKind::Nothing: break;
    }
}

void toms::cStorySystem::f_PlayChatLine(const std::string& l_strNpcId, int l_iLine) {
    const toms::talk::sNpcDef& l_oNpc = f_NpcDef(l_strNpcId);
    if (l_iLine < 0 || l_iLine >= (int)l_oNpc.m_vLines.size()) { f_EndDialogue(); return; }
    const toms::talk::sChatLine& l_oL = l_oNpc.m_vLines[l_iLine];
    if (!l_oL.m_strScene.empty()) { f_EndDialogue(); m_oBus.f_Publish(sCinematicAsked{l_oL.m_strScene, l_oL.m_strDialogue}); return; }
    m_oDlg.m_strDlgNpc = l_oL.m_strDialogue;
    m_oDlg.m_strDlgSpeaker = l_oNpc.m_strNameKey.empty() ? std::string() : m_oLocale.f_Tr(l_oNpc.m_strNameKey);
    if (!l_oL.m_jActions.is_null()) f_RunStoryActions(l_oL.m_jActions);
    f_OpenDialogue(f_ReadDialogue(l_oL.m_strDialogue), eDlgMode::Chat);
}

void toms::cStorySystem::f_OpenTopic(const std::string& l_strEventId, bool l_bFinished) {
    auto l_itDef = m_oData.m_mapEventDefs.find(l_strEventId);
    if (l_strEventId.empty() || l_itDef == m_oData.m_mapEventDefs.end()) { f_EndDialogue(); return; }
    const toms::talk::sNpcDef& l_oNpc = f_NpcDef(m_oDlg.m_strDlgTalkNpc);
    m_oDlg.m_strDlgSpeaker = l_oNpc.m_strNameKey.empty() ? std::string() : m_oLocale.f_Tr(l_oNpc.m_strNameKey);
    m_oDlg.m_strDlgEvent = l_strEventId;
    std::string l_strFile;
    for (const auto& [l_strN, l_vList] : m_oData.m_mapNpcTopics)
        for (const toms::talk::sTopic& l_oT : l_vList)
            if (l_oT.m_strEventId == l_strEventId) l_strFile = l_bFinished ? l_oT.m_strAfterDialogue : l_oT.m_strDialogue;
    if (!l_bFinished) {
        m_oRun.f_MarkEventStarted(l_strEventId);   // the event log lists it as in progress until it finishes
        m_oBus.f_Publish(toms::sProgressChanged{});
    }
    nlohmann::json l_jData = f_ReadDialogue(l_strFile);
    if (l_strFile.empty() || !l_jData.is_object()) {
        // No dialogue file: the event's text as one page; OK finishes it (an after-view just closes).
        std::string l_strText = m_oLocale.f_Tr(l_itDef->second.m_strTextKey);
        if (l_strText == l_itDef->second.m_strTextKey) l_strText = l_strEventId;
        nlohmann::json l_jOk = {{toms::field::g_pszLabel, m_oLocale.f_Tr(toms::TALK_TEXT::g_pszOk)}, {toms::field::g_pszNext, nullptr}};
        if (!l_bFinished) l_jOk[toms::field::g_pszFinish] = true;
        l_jData = {{toms::field::g_pszStart, "root"}, {toms::field::g_pszNodes, {{toms::field::g_pszRoot, {{toms::field::g_pszText, l_strText}, {toms::field::g_pszChoices, nlohmann::json::array({l_jOk})}}}}}};
    }
    m_oDlg.m_strDlgNpc = l_strFile.empty() ? l_strEventId : l_strFile;
    if (!f_OpenDialogue(l_jData, l_bFinished ? eDlgMode::After : eDlgMode::Topic)) f_EndDialogue();
}

void toms::cStorySystem::f_OpenTopicMenu(const std::string& l_strNpcId, const std::vector<toms::talk::sMenuEntry>& l_vMenu) {
    const toms::talk::sNpcDef& l_oNpc = f_NpcDef(l_strNpcId);
    m_oDlg.m_strDlgSpeaker = l_oNpc.m_strNameKey.empty() ? std::string() : m_oLocale.f_Tr(l_oNpc.m_strNameKey);
    nlohmann::json l_jChoices = nlohmann::json::array();
    for (const toms::talk::sMenuEntry& l_oM : l_vMenu) {
        auto l_itD = m_oData.m_mapEventDefs.find(l_oM.m_strEventId);
        std::string l_strTitle = l_itD == m_oData.m_mapEventDefs.end() ? l_oM.m_strEventId : m_oLocale.f_Tr(l_itD->second.m_strTitleKey);
        if (l_itD != m_oData.m_mapEventDefs.end() && l_strTitle == l_itD->second.m_strTitleKey) l_strTitle = l_oM.m_strEventId;
        const std::string l_strMark = l_oM.m_bFinished ? std::string("\xE2\x9C\x93 ") : std::string();   // a check mark: done
        l_jChoices.push_back({{toms::field::g_pszLabel, l_strMark + l_strTitle}, {toms::field::g_pszNext, nullptr},
                           {toms::field::g_pszAction, {{toms::field::g_pszMenu, "topic"}, {toms::field::g_pszEventId, l_oM.m_strEventId}, {toms::field::g_pszFinished, l_oM.m_bFinished}}}});
    }
    l_jChoices.push_back({{toms::field::g_pszLabel, m_oLocale.f_Tr(toms::TALK_TEXT::g_pszJustChat)}, {toms::field::g_pszNext, nullptr}, {toms::field::g_pszAction, {{toms::field::g_pszMenu, "chat"}}}});
    l_jChoices.push_back({{toms::field::g_pszLabel, m_oLocale.f_Tr(toms::TALK_TEXT::g_pszLeave)}, {toms::field::g_pszNext, nullptr}, {toms::field::g_pszAction, {{toms::field::g_pszMenu, "leave"}}}});
    const std::string l_strGreeting = l_oNpc.m_strGreetingKey.empty() ? std::string() : m_oLocale.f_Tr(l_oNpc.m_strGreetingKey);
    nlohmann::json l_jData = {{toms::field::g_pszStart, "menu"}, {toms::field::g_pszNodes, {{toms::field::g_pszMenu, {{toms::field::g_pszText, l_strGreeting}, {toms::field::g_pszChoices, l_jChoices}}}}}};
    m_oDlg.m_strDlgNpc = l_strNpcId;
    f_OpenDialogue(l_jData, eDlgMode::Menu);
}
