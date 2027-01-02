// event_log.cpp -- the Events tab's list, part of cGameUi (game_ui_system.h): the chapter, the missions, the events, and how they connect.
#include "game_ui_system.h"

#include "event_files.h"
#include "field_keys.h"
#include "floor_rules.h"
#include "floor_table.h"
#include "game.h"
#include "game_art.h"
#include "game_content.h"
#include "game_helpers.h"
#include "game_names.h"
#include "localization.h"
#include "menu_rows.h"
#include "mission_system.h"
#include "res_keys.h"
#include "run_state.h"
#include "stage.h"
#include "stair_links.h"
#include "talk_system.h"
#include "text_keys.h"
#include "travel_state.h"
#include "vfs.h"

#include <json.hpp>

#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

using namespace toms::game_detail;

// The event ids a `requires` waits for: runFlagSet "event_<id>" (set when an event fires) or eventDone "<id>".
static void f_EventsWaitedFor(const nlohmann::json& l_jJ, std::vector<std::string>& l_vOut) {
    if (l_jJ.is_array()) { for (const auto& l_jX : l_jJ) f_EventsWaitedFor(l_jX, l_vOut); return; }
    if (!l_jJ.is_object()) return;
    for (const char* l_pszGroup : {toms::field::g_pszAll, toms::field::g_pszAny, toms::field::g_pszNot})
        if (l_jJ.contains(l_pszGroup)) f_EventsWaitedFor(l_jJ[l_pszGroup], l_vOut);
    const std::string l_strFlag = l_jJ.value(toms::field::g_pszFlag, std::string());
    if (l_jJ.value(toms::field::g_pszType, std::string()) == "runFlagSet" && l_strFlag.rfind(toms::key_prefix::g_pszEvent, 0) == 0) l_vOut.push_back(l_strFlag.substr(6));
    if (l_jJ.contains(toms::field::g_pszEventDone) && l_jJ[toms::field::g_pszEventDone].is_string()) l_vOut.push_back(l_jJ[toms::field::g_pszEventDone].get<std::string>());
}

std::vector<cGame::sLogEntry> toms::cGameUi::f_EventLog(bool l_bAll) const {
    std::vector<sLogEntry> l_vOpen, l_vDone;
    auto l_fnText = [&](const std::string& l_strKey) {
        const std::string l_strT = m_oLocale.f_Tr(l_strKey);
        return l_strT == l_strKey ? std::string() : l_strT;
    };
    // Chapters: listed once the player has set foot in one of their floors; finished when their last
    // floor (the boss floor) is cleared -- the chapters' exitConditions, `stageCleared <boss floor>`.
    if (f_FloorMode()) {
        const std::string l_strHere = m_oTravel.m_strCurFloorId.empty() ? m_oRun.f_Floor() : m_oTravel.m_strCurFloorId;
        std::vector<std::string> l_vActs;
        for (const toms::sFloorInfo& l_oF : m_oFloors.f_All())
            if (std::find(l_vActs.begin(), l_vActs.end(), l_oF.m_strAct) == l_vActs.end()) l_vActs.push_back(l_oF.m_strAct);
        for (const std::string& l_strAct : l_vActs) {
            bool l_bReached = false;
            std::string l_strLast, l_strKey;
            for (const toms::sFloorInfo& l_oF : m_oFloors.f_All()) {
                if (l_oF.m_strAct != l_strAct) continue;
                l_strLast = l_oF.m_strId; l_strKey = l_oF.m_strActKey;
                if (l_oF.m_strId == l_strHere || m_oRun.f_FloorCleared(l_oF.m_strId)) l_bReached = true;
            }
            if (!l_bReached) continue;
            sLogEntry l_oE;
            l_oE.m_iKind = 0;
            l_oE.m_strId = l_strAct;
            l_oE.m_strTitle = l_fnText(toms::key_prefix::g_pszStory + l_strKey + ".title");
            if (l_oE.m_strTitle.empty()) l_oE.m_strTitle = l_strAct;
            l_oE.m_strDesc = l_fnText(toms::key_prefix::g_pszStory + l_strKey + ".desc");
            l_oE.m_bDone = m_oRun.f_FloorCleared(l_strLast);
            (l_oE.m_bDone ? l_vDone : l_vOpen).push_back(l_oE);
        }
        std::reverse(l_vDone.begin(), l_vDone.end());   // the newest finished chapter first
    }
    // Story events: listed once started (met), finished once fired; only those whose kind (or own record)
    // is "inLog" and that have a pool record.
    auto l_fnEventName = [&](const std::string& l_strId) {
        auto l_itD = m_oData.m_mapEventDefs.find(l_strId);
        if (l_itD != m_oData.m_mapEventDefs.end() && !l_itD->second.m_strStairsFrom.empty())   // Q7: "Go to the stairs on floor 3"
            return toms::f_FillText(m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszGoTitle), {{toms::field::g_pszFrom, toms::f_FloorLabel(l_itD->second.m_strStairsFrom)},
                                                                  {toms::field::g_pszTo, toms::f_FloorLabel(l_itD->second.m_strStairsTo)}});
        std::string l_strT = l_itD == m_oData.m_mapEventDefs.end() ? std::string() : l_fnText(l_itD->second.m_strTitleKey);
        return l_strT.empty() ? l_strId : l_strT;
    };
    auto l_fnConnectedNames = [&](const std::vector<std::string>& l_vIds) {
        std::vector<std::string> l_vOut;
        for (const std::string& l_strC : l_vIds) {
            if (!m_oRun.f_EventStarted(l_strC)) l_vOut.push_back(m_oLocale.f_Tr(toms::EVENTS_TEXT::g_pszUnknown));   // not met yet: no spoilers
            else l_vOut.push_back(l_fnEventName(l_strC) + (m_oRun.f_EventFinished(l_strC) ? "  ✓" : ""));
        }
        return l_vOut;
    };
    for (sLogEntry& l_oE : l_vOpen) if (l_oE.m_iKind == 0) l_oE.m_vConnected = l_fnConnectedNames(m_oData.m_mapChapterEvents.count(l_oE.m_strId) ? m_oData.m_mapChapterEvents.at(l_oE.m_strId) : std::vector<std::string>{});
    for (sLogEntry& l_oE : l_vDone) if (l_oE.m_iKind == 0) l_oE.m_vConnected = l_fnConnectedNames(m_oData.m_mapChapterEvents.count(l_oE.m_strId) ? m_oData.m_mapChapterEvents.at(l_oE.m_strId) : std::vector<std::string>{});
    std::vector<sLogEntry> l_vEventsDone;
    auto l_fnEventEntry = [&](const std::string& l_strId, bool l_bIsDone) {
        sLogEntry l_oE;
        l_oE.m_iKind = 2;
        l_oE.m_strId = l_strId;
        l_oE.m_strTitle = l_fnEventName(l_strId);
        const sEventDef& l_oDef = m_oData.m_mapEventDefs.at(l_strId);
        if (!l_oDef.m_strStairsFrom.empty()) {
            l_oE.m_strDesc = toms::f_FillText(m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszGoDesc), {{toms::field::g_pszFrom, toms::f_FloorLabel(l_oDef.m_strStairsFrom)},
                                                                   {toms::field::g_pszTo, toms::f_FloorLabel(l_oDef.m_strStairsTo)}});
            // W38: where they are -- on this floor the arrow marks them; elsewhere, the floor and the spot
            if (!l_bIsDone) {
                const auto l_itSpot = m_oTravel.m_mapStairSpots.find(l_oDef.m_strStairsFrom + ">" + l_oDef.m_strStairsTo);
                if (l_oDef.m_strStairsFrom == m_oSt.m_strId) l_oE.m_strDesc += " " + m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszGoHere);
                else if (l_itSpot != m_oTravel.m_mapStairSpots.end())
                    l_oE.m_strDesc += " " + toms::f_FillText(m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszGoWhere), {{toms::field::g_pszFrom, toms::f_FloorLabel(l_oDef.m_strStairsFrom)},
                                                                                {toms::field::g_pszX, std::to_string(l_itSpot->second.first)},
                                                                                {toms::field::g_pszY, std::to_string(l_itSpot->second.second)}});
                else
                    l_oE.m_strDesc += " " + toms::f_FillText(m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszGoFloor), {{toms::field::g_pszFrom, toms::f_FloorLabel(l_oDef.m_strStairsFrom)}});
            }
        } else
            l_oE.m_strDesc = l_fnText(l_oDef.m_strDescKey);
        // Q7: an event that opens stairs says so in its description.
        if (auto l_itU = m_oData.m_mapStairUnlocks.find(l_strId); l_itU != m_oData.m_mapStairUnlocks.end())
            for (const sStairUnlock& l_oS : l_itU->second)
            {
                l_oE.m_strDesc += (l_oE.m_strDesc.empty() ? "" : " ") +
                          toms::f_FillText(m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszUnlocks), {{toms::field::g_pszFrom, toms::f_FloorLabel(l_oS.m_strFloor)}, {toms::field::g_pszTo, toms::f_FloorLabel(l_oS.m_strTo)}});
                // W38: a stair that waits for several events says how many are done
                if (const toms::sStairLink* l_pLink = m_oFloorRules.f_FindStair(l_oS.m_strFloor, l_oS.m_strTo); l_pLink && l_pLink->m_vUnlockEvents.size() > 1) {
                    int l_iDone = 0;
                    for (const std::string& l_strEv : l_pLink->m_vUnlockEvents) if (m_oRun.f_EventFinished(l_strEv)) l_iDone++;
                    l_oE.m_strDesc += " " + toms::f_FillText(m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszUnlocksCount), {{toms::field::g_pszDone, std::to_string(l_iDone)},
                                                                                       {toms::field::g_pszAll, std::to_string(l_pLink->m_vUnlockEvents.size())}});
                }
            }
        l_oE.m_bDone = l_bIsDone;
        l_oE.m_vConnected = l_fnConnectedNames(f_ConnectedEvents(l_strId));
        return l_oE;
    };
    for (const std::string& l_strId : m_oRun.f_EventsStarted()) {
        auto l_itD = m_oData.m_mapEventDefs.find(l_strId);
        if (l_itD == m_oData.m_mapEventDefs.end() || !l_itD->second.m_bInLog || m_oRun.f_EventFinished(l_strId)) continue;
        l_vOpen.push_back(l_fnEventEntry(l_strId, false));
    }
    const auto& l_vFin = m_oRun.f_EventsFinished();
    for (auto l_itIt = l_vFin.rbegin(); l_itIt != l_vFin.rend(); ++l_itIt) {   // the newest first
        auto l_itD = m_oData.m_mapEventDefs.find(*l_itIt);
        if (l_itD != m_oData.m_mapEventDefs.end() && l_itD->second.m_bInLog) l_vEventsDone.push_back(l_fnEventEntry(*l_itIt, true));
    }
    // Missions: listed once accepted; finished once the reward is claimed.
    for (const auto& [l_strId, l_oT] : m_mapMissionTrackers) {
        if (l_oT.m_eState != toms::eMissionState::Active && l_oT.m_eState != toms::eMissionState::Completed &&
            l_oT.m_eState != toms::eMissionState::Claimed) continue;
        sLogEntry l_oE;
        l_oE.m_iKind = 1;
        l_oE.m_strId = l_strId;
        l_oE.m_strTitle = l_fnText(toms::key_prefix::g_pszMission + l_strId + ".title");
        if (l_oE.m_strTitle.empty()) l_oE.m_strTitle = l_strId;
        l_oE.m_strDesc = l_fnText(toms::key_prefix::g_pszMission + l_strId + ".desc");
        l_oE.m_bDone = l_oT.m_eState == toms::eMissionState::Claimed;
        (l_oE.m_bDone ? l_vDone : l_vOpen).push_back(l_oE);
    }
    l_vDone.insert(l_vDone.end(), l_vEventsDone.begin(), l_vEventsDone.end());
    if (l_bAll) l_vOpen.insert(l_vOpen.end(), l_vDone.begin(), l_vDone.end());
    return l_vOpen;
}

// f_EventLog's entries counted, the same ones by the same rules, with none of their texts made.
size_t toms::cGameUi::f_EventLogSignature() const {
    size_t l_nSig = 0;
    if (f_FloorMode()) {   // the chapters reached; finished when their last floor is cleared
        const std::string l_strHere = m_oTravel.m_strCurFloorId.empty() ? m_oRun.f_Floor() : m_oTravel.m_strCurFloorId;
        std::vector<std::string> l_vActs;
        for (const toms::sFloorInfo& l_oF : m_oFloors.f_All())
            if (std::find(l_vActs.begin(), l_vActs.end(), l_oF.m_strAct) == l_vActs.end()) l_vActs.push_back(l_oF.m_strAct);
        for (const std::string& l_strAct : l_vActs) {
            bool l_bReached = false;
            std::string l_strLast;
            for (const toms::sFloorInfo& l_oF : m_oFloors.f_All()) {
                if (l_oF.m_strAct != l_strAct) continue;
                l_strLast = l_oF.m_strId;
                if (l_oF.m_strId == l_strHere || m_oRun.f_FloorCleared(l_oF.m_strId)) l_bReached = true;
            }
            if (l_bReached) l_nSig += m_oRun.f_FloorCleared(l_strLast) ? 1000 : 1;
        }
    }
    for (const std::string& l_strId : m_oRun.f_EventsStarted()) {   // the story events in the log, open
        auto l_itD = m_oData.m_mapEventDefs.find(l_strId);
        if (l_itD != m_oData.m_mapEventDefs.end() && l_itD->second.m_bInLog && !m_oRun.f_EventFinished(l_strId)) l_nSig += 1;
    }
    for (const std::string& l_strId : m_oRun.f_EventsFinished()) {   // ... and finished
        auto l_itD = m_oData.m_mapEventDefs.find(l_strId);
        if (l_itD != m_oData.m_mapEventDefs.end() && l_itD->second.m_bInLog) l_nSig += 1000;
    }
    for (const auto& [l_strId, l_oT] : m_mapMissionTrackers) {   // the missions taken, finished once claimed
        if (l_oT.m_eState == toms::eMissionState::Claimed) l_nSig += 1000;
        else if (l_oT.m_eState == toms::eMissionState::Active || l_oT.m_eState == toms::eMissionState::Completed) l_nSig += 1;
    }
    return l_nSig;
}

std::vector<std::string> toms::cGameUi::f_ConnectedEvents(const std::string& l_strEventId) const {
    std::vector<std::string> l_vOut;
    auto l_fnAdd = [&](const std::string& l_strId) {
        if (!l_strId.empty() && l_strId != l_strEventId && m_oData.m_mapEventDefs.count(l_strId) && std::find(l_vOut.begin(), l_vOut.end(), l_strId) == l_vOut.end()) l_vOut.push_back(l_strId);
    };
    auto l_itSelf = m_oData.m_mapEventDefs.find(l_strEventId);
    if (l_itSelf != m_oData.m_mapEventDefs.end()) {
        for (const std::string& l_strN : l_itSelf->second.m_vNext) l_fnAdd(l_strN);              // what it leads to
        std::vector<std::string> l_vWaits;
        f_EventsWaitedFor(l_itSelf->second.m_jRequires, l_vWaits);                      // what it waits for
        for (const std::string& l_strW : l_vWaits) l_fnAdd(l_strW);
    }
    for (const auto& [l_strEv, l_vList] : m_oData.m_mapStairUnlocks)                            // Q7: the stairs an event opens
        for (const sStairUnlock& l_oS : l_vList) {
            const std::string l_strGo = toms::f_GoStairsEventId(l_oS.m_strFloor, l_oS.m_strTo);
            if (l_strEv == l_strEventId) l_fnAdd(l_strGo);
            if (l_strGo == l_strEventId) l_fnAdd(l_strEv);
        }
    for (const auto& [l_strId, l_oD] : m_oData.m_mapEventDefs) {                                // what leads here, or waits for it
        if (std::find(l_oD.m_vNext.begin(), l_oD.m_vNext.end(), l_strEventId) != l_oD.m_vNext.end()) l_fnAdd(l_strId);
        std::vector<std::string> l_vWaits;
        f_EventsWaitedFor(l_oD.m_jRequires, l_vWaits);
        if (std::find(l_vWaits.begin(), l_vWaits.end(), l_strEventId) != l_vWaits.end()) l_fnAdd(l_strId);
    }
    return l_vOut;
}

std::string toms::cGameUi::f_WhatFirst(const std::string& l_strEventId) const {
    std::string l_strNow = l_strEventId;
    for (int l_iDeep = 0; l_iDeep < 20; l_iDeep++) {   // back along what each waits for, to the first one still open
        const auto l_itD = m_oData.m_mapEventDefs.find(l_strNow);
        if (l_itD == m_oData.m_mapEventDefs.end()) break;
        std::vector<std::string> l_vWaits;
        f_EventsWaitedFor(l_itD->second.m_jRequires, l_vWaits);
        const auto l_itW = std::find_if(l_vWaits.begin(), l_vWaits.end(), [this](const std::string& l_strW) { return m_oData.m_mapEventDefs.count(l_strW) && !m_oRun.f_EventFinished(l_strW); });
        if (l_itW == l_vWaits.end()) break;
        l_strNow = *l_itW;
    }
    if (l_strNow == l_strEventId) return std::string();
    const nlohmann::json l_jFloors = f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataEventFloors)).value(toms::field::g_pszEvents, nlohmann::json::object());
    const auto l_itF = l_jFloors.find(l_strNow);
    if (l_itF == l_jFloors.end() || !l_itF->is_array() || l_itF->empty()) return std::string();
    return toms::f_FillText(m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszEventFirst), {{toms::field::g_pszFloor, toms::f_FloorLabel((*l_itF)[0].get<std::string>())},
                                                                                {toms::field::g_pszName, m_oLocale.f_Tr(m_oData.m_mapEventDefs.at(l_strNow).m_strTitleKey)}});
}

void toms::cGameUi::f_LoadEventDefs() {
    // kinds.json (written by the event editor's Kinds tab): "inLog": false keeps a kind out of the log.
    std::map<std::string, bool> l_mapKindInLog;
    nlohmann::json l_jKinds = f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataEventKinds));
    if (l_jKinds.is_object())
        for (auto& [l_strK, l_jV] : l_jKinds.items())
            if (l_jV.is_object() && l_jV.contains(toms::field::g_pszInLog)) l_mapKindInLog[l_strK] = l_jV.value(toms::field::g_pszInLog, true);
    toms::cEventFiles l_oFiles;   // one file an event, its words in it
    l_oFiles.f_Load(m_oArt.f_PathOf(toms::key::g_pszFolderEvents), m_oArt.f_PathOf(toms::key::g_pszDataEventCategories));
    for (const std::string& l_strP : l_oFiles.f_Problems()) fprintf(stderr, "[assets] event file: %s\n", l_strP.c_str());
    for (const auto& [l_strKey, l_jWords] : l_oFiles.f_Words()) m_oLocale.f_AddText(l_strKey, l_jWords);
    for (const toms::sEventFile& l_oFile : l_oFiles.f_All()) {
        const nlohmann::json& l_jE = l_oFile.m_jRec;
        const std::string& l_strId = l_oFile.m_strId;
        sEventDef l_oD;
        l_oD.m_strKind = l_jE.value(toms::field::g_pszKind, std::string());
        l_oD.m_strTitleKey = l_jE.value(toms::field::g_pszTitle, l_strId + ".title");
        l_oD.m_strDescKey = l_jE.value(toms::field::g_pszDesc, l_strId + ".desc");
        if (l_jE.contains(toms::field::g_pszNext) && l_jE[toms::field::g_pszNext].is_array())
            for (const auto& l_jN : l_jE[toms::field::g_pszNext]) if (l_jN.is_string()) l_oD.m_vNext.push_back(l_jN.get<std::string>());
        if (l_jE.contains(toms::field::g_pszRequires)) l_oD.m_jRequires = l_jE[toms::field::g_pszRequires];
        if (l_jE.contains(toms::field::g_pszActions) && l_jE[toms::field::g_pszActions].is_array()) l_oD.m_jActions = l_jE[toms::field::g_pszActions];
        if (l_jE.contains(toms::field::g_pszTrigger) && l_jE[toms::field::g_pszTrigger].is_object()) {
            l_oD.m_strTrigger = l_jE[toms::field::g_pszTrigger].value(toms::field::g_pszOn, std::string(toms::event_trigger::g_pszStep));
            l_oD.m_strTriggerFloor = l_jE[toms::field::g_pszTrigger].value(toms::field::g_pszFloor, std::string());
            l_oD.m_strTriggerVar = l_jE[toms::field::g_pszTrigger].value(toms::field::g_pszVar, std::string());
        }
        l_oD.m_bOnce = l_jE.value(toms::field::g_pszOnce, true);
        l_oD.m_iMaxTimes = std::max(0, l_jE.value(toms::field::g_pszMaxTimes, 0));
        l_oD.m_strTextKey = l_jE.value(toms::field::g_pszText, l_strId + ".text");
        l_oD.m_oPickup = toms::f_EventPickup(l_jE);
        auto l_itK = l_mapKindInLog.find(l_oD.m_strKind);
        l_oD.m_bInLog = l_jE.value(toms::field::g_pszInLog, l_itK == l_mapKindInLog.end() ? true : l_itK->second);
        l_oD.m_strFolder = l_oFile.m_strFolder;
        m_oData.m_mapEventDefs[l_strId] = l_oD;
    }
    // The events bound to NPCs (trigger "talk"), in menu order (docs/gameplay/event_editor/08_NPC_DIALOGUE.md).
    m_oData.m_mapNpcTopics = toms::talk::f_CollectTopics({l_oFiles.f_Records()});
    // The chapters' story events (beats of kind "event"): a chapter's connected events in the log.
    const std::string l_strChDir = m_oArt.f_PathOf(toms::key::g_pszFolderChapters) + "/";
    for (const std::string& l_strName : toms::f_VfsListDir(l_strChDir)) {
        if (l_strName.size() < 5 || l_strName.compare(l_strName.size() - 5, 5, ".json") != 0) continue;
        nlohmann::json l_jCh = f_ReadJsonFile(l_strChDir + l_strName);
        const std::string l_strId = l_jCh.value(toms::field::g_pszId, std::string());
        if (l_strId.empty() || !l_jCh.contains(toms::field::g_pszBeats) || !l_jCh[toms::field::g_pszBeats].is_array()) continue;
        for (const auto& l_jB : l_jCh[toms::field::g_pszBeats])
            if (l_jB.value(toms::field::g_pszKind, std::string()) == toms::story_beat::g_pszEvent && l_jB.contains(toms::field::g_pszEventId)) m_oData.m_mapChapterEvents[l_strId].push_back(l_jB.value(toms::field::g_pszEventId, std::string()));
    }
    fprintf(stderr, "[assets] events: %zu files, %zu chapters with story events\n", m_oData.m_mapEventDefs.size(), m_oData.m_mapChapterEvents.size());
}
