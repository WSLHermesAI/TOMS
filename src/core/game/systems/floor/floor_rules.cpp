// floor_rules.cpp -- game_input.cpp's code, part of cFloorRules (see floor_rules.h).
#include "floor_rules.h"

#include "Audio.h"
#include "anim_clip.h"
#include "battle_party.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "condition.h"
#include "dialogue_state.h"
#include "encounter.h"
#include "entity_status.h"
#include "event_bus.h"
#include "field_keys.h"   // toms::field: every data field by its constant
#include "floor_signals.h"
#include "floor_table.h"
#include "footprint.h"
#include "game_condition.h"
#include "game_content.h"
#include "game_events.h"
#include "game_helpers.h"
#include "game_names.h"   // toms::behavior, toms::carry, ...
#include "item_book.h"
#include "localization.h"
#include "map_objects.h"
#include "mission_system.h"
#include "overlays.h"
#include "owned_gear.h"
#include "player.h"
#include "res_keys.h"
#include "roamer.h"
#include "run_state.h"
#include "save_system.h"
#include "stage.h"
#include "stair_links.h"
#include "text_keys.h"   // toms::<GROUP>_TEXT: every line of text by its key
#include "travel_state.h"

#include <json.hpp>

#include "door_gate.h"
#include <algorithm>
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include <vector>

using namespace toms::game_detail;

// ---- Walking by the player's input: toms::cHeroMover (hero_mover.h) holds the arrows and the click-to-move route; the
// game hands it the floor (f_MoveGrid) and moves the hero by its rules when it asks (its events) ----

void toms::cFloorRules::f_OpenDoor(int l_iX, int l_iY, char l_cC) {
    if (l_cC == 'y') m_oPl.m_iKeyYellow--;
    if (l_cC == 'b') m_oPl.m_iKeyBlue--;
    if (l_cC == 'r') m_oPl.m_iKeyRed--;
    const sDoorGate l_oGate = f_DoorGateAt(m_oSt, l_iX, l_iY);   // the whole gate at once, for the one key (door_gate.h)
    std::vector<sEntity> l_vOpened;                              // (copies: a linked event may change the floor)
    for (int l_iK = 0; l_iK < l_oGate.m_iLength; l_iK++) {
        const int l_iTx = l_oGate.f_TileX(l_iK), l_iTy = l_oGate.f_TileY(l_iK);
        m_oSt.m_vTiles[l_iTy][l_iTx] = '.';
        for (auto& l_oE : m_oSt.m_vEntities)   // the door's own map entry ("door:yellow" in the legend) no longer blocks or draws
            if (!l_oE.m_bConsumed && l_oE.m_iX == l_iTx && l_oE.m_iY == l_iTy && l_oE.m_strKind.rfind(toms::key_prefix::g_pszDoor, 0) == 0) { l_oE.m_bConsumed = true; l_vOpened.push_back(l_oE); }
        toms::f_SetEntityStatus(m_mapEntityStatus, f_StatusKeyAt(l_iTx, l_iTy), toms::eEntityStatus::Opened);
    }
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    if (auto* l_pDoor = dynamic_cast<cDoorObject*>(m_oFloor.f_ObjectAt(l_oGate.m_iX, l_oGate.m_iY, toms::key_prefix::g_pszDoor))) {   // one clip, over the whole gate
        l_pDoor->f_SetGate(l_oGate.m_iLength, l_oGate.m_bAlongX);
        l_pDoor->f_Play(toms::state::g_pszOpening);
    }
    for (const sEntity& l_oE : l_vOpened) m_oBus.f_Publish(sLinkedEventsAsked{&l_oE});
}

// A floor just loaded: the gates opened on an earlier visit are floor again. One tile of a gate opened is the whole gate
// (a save from before a gate opened at once: its other half goes too).
void toms::cFloorRules::f_ApplyOpenedDoors() {
    for (int l_iY = 0; l_iY < (int)m_oSt.m_vTiles.size(); ++l_iY)
        for (int l_iX = 0; l_iX < (int)m_oSt.m_vTiles[l_iY].size(); ++l_iX) {
            const sDoorGate l_oGate = f_DoorGateAt(m_oSt, l_iX, l_iY);
            bool l_bOpened = false;
            for (int l_iK = 0; l_iK < l_oGate.m_iLength; l_iK++)
                l_bOpened = l_bOpened || toms::f_GetEntityStatus(m_mapEntityStatus, f_StatusKeyAt(l_oGate.f_TileX(l_iK), l_oGate.f_TileY(l_iK))) == toms::eEntityStatus::Opened;
            if (!l_bOpened) continue;
            for (int l_iK = 0; l_iK < l_oGate.m_iLength; l_iK++) {
                const int l_iTx = l_oGate.f_TileX(l_iK), l_iTy = l_oGate.f_TileY(l_iK);
                m_oSt.m_vTiles[l_iTy][l_iTx] = '.';
                for (auto& l_oE : m_oSt.m_vEntities) if (l_oE.m_iX == l_iTx && l_oE.m_iY == l_iTy && l_oE.m_strKind.rfind(toms::key_prefix::g_pszDoor, 0) == 0) l_oE.m_bConsumed = true;
            }
        }
}

void toms::cFloorRules::f_MovePlayer(int l_iDx, int l_iDy) {
    if (m_oOverlays.f_ModalActive()) return;   // any modal overlay (combat/dialogue/inventory) blocks world input
    if (l_iDx != 0 || l_iDy != 0) m_oBus.f_Publish(sHeroFaces{l_iDx, l_iDy});
    int l_iNx = m_oPl.m_iX + l_iDx, l_iNy = m_oPl.m_iY + l_iDy;
    char l_cC = m_oSt.f_At(l_iNx, l_iNy);
    if (l_cC == '#') { m_oBus.f_Publish(sWallBumped{l_iNx, l_iNy}); return; }
    if (l_iDx != 0 && l_iDy != 0 && (m_oSt.f_At(l_iNx, m_oPl.m_iY) == '#' || m_oSt.f_At(m_oPl.m_iX, l_iNy) == '#')) return;   // no corner is cut
    // Doors need keys -- gate routed through the shared Condition Evaluator (condition.h) so
    // this uses the same "can the player do X" engine as dialogue `requires` gating, per
    // Milestone 3's retrofit. Same outcome as the three bespoke inline checks this replaces:
    // each door color needs >=1 of its matching key, expressed declaratively instead.
    static const std::map<char, std::string> l_mapDoorKeyItem = {
        {'y', "key_yellow"}, {'b', "key_blue"}, {'r', "key_red"}
    };
    if (auto l_itDoorIt = l_mapDoorKeyItem.find(l_cC); l_itDoorIt != l_mapDoorKeyItem.end()) {
        nlohmann::json l_jReq = { {toms::field::g_pszType, toms::condition_type::g_pszItemHeld}, {toms::field::g_pszItemId, l_itDoorIt->second}, {toms::field::g_pszCount, 1} };
        if (!toms::f_Evaluate(l_jReq, cGameConditionContext(m_oPl, m_oMeta, m_mapMissionTrackers, m_oRun, m_oGear.f_Equipped()))) return;
        f_OpenDoor(l_iNx, l_iNy, l_cC);   // uses the key; the door opens and vanishes; the player stays put this turn
        return;
    }
    // Something that is bumped instead of stepped onto (a gate: it opens for its key; the player stays put).
    for (const auto& l_spO : m_oFloor.f_Objects())
        if (l_spO->f_BumpBeforeStep(l_iNx, l_iNy)) return;
    const toms::sStairLink* l_pS = toms::f_StairAt(m_oSt.m_vStairs, l_iNx, l_iNy);
    if (l_pS && l_pS->m_bUp) f_NoteStairReached(m_oSt.m_strId);
    // Q7: a locked stair is not stepped on: it says which event opens it.
    if (l_pS && f_StairLocked(*l_pS)) {
        const std::string l_strGuard = l_pS->m_bUp ? f_StairGuard() : std::string();
        bool l_bEventsDone = true;
        for (const std::string& l_strE : l_pS->m_vUnlockEvents) l_bEventsDone = l_bEventsDone && m_oRun.f_EventFinished(l_strE);
        if (!l_strGuard.empty() && l_bEventsDone) {   // its boss first (f_StairGuard)
            const std::string l_strMsg = f_TrParam(m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszGuarded), toms::field::g_pszName, f_EnemyDisplayName(l_strGuard));
            if (m_vNotifications.empty() || m_vNotifications.back().first != l_strMsg) m_vNotifications.push_back({l_strMsg, 3200});
            m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
            return;
        }
        f_BumpLockedStairs(*l_pS);
        return;
    }
    // A monster is not walked into; it is fought from the adjacent tile, big or not (cMonsterObject::f_BumpBig).
    for (const auto& l_spO : m_oFloor.f_Objects())
        if (l_spO->f_BumpBig(l_iNx, l_iNy)) return;
    m_oPl.m_iX = l_iNx; m_oPl.m_iY = l_iNy;
    m_oAudio.f_Play(toms::key::g_pszSfxWalk);
    m_oBus.f_Publish(sHeroStepped{});
    // The player acted -> the world takes its turn (roamers step once; S1).
    f_AdvanceRoamers();
    // What is on the new cell, in the stage file's order: each object does what its kind does (a monster's battle,
    // an item picked up, an event, an NPC's talk, a stair); Stop ends the step. A copy of the list, and a stop if the
    // floor changed under it (an event's action, a stair).
    const int l_iFloorGen = m_oFloor.f_Generation();
    const std::vector<std::shared_ptr<cMapObject>> l_vHere = m_oFloor.f_Objects();
    for (const auto& l_spO : l_vHere) {
        const sEntity* l_pE = l_spO->f_Entity();
        if (!l_pE || l_pE->m_bConsumed || !l_spO->f_Covers(l_iNx, l_iNy)) continue;
        if (l_spO->f_OnTouch(l_iNx, l_iNy) == cMapObject::eTouch::Stop || m_oFloor.f_Generation() != l_iFloorGen) return;
    }
    // stairs check (cell char)
    ++m_oTravel.m_iStoryTurns;                 // S3.5 (c): the footer line rotates with movement, not with time
    f_StepOntoStairs(l_iNx, l_iNy);
}

// Q7 (stair_links.h): the stair under (x, y) leads where its link says; a locked one is never reached here
// (movePlayer stops at it).
bool toms::cFloorRules::f_StepOntoStairs(int l_iX, int l_iY) {
    const toms::sStairLink* l_pS = toms::f_StairAt(m_oSt.m_vStairs, l_iX, l_iY);
    if (!l_pS || l_pS->m_strTo.empty() || f_StairLocked(*l_pS)) return false;
    m_oBus.f_Publish(sStairsAsked{l_pS->m_strTo, l_pS->m_bUp});
    m_oTravel.m_strStairsConfirmGoEvent = toms::f_GoStairsEventId(m_oSt.m_strId, l_pS->m_strTo);
    return true;
}

std::string toms::cFloorRules::f_StairGuard() const {
    for (const sEntity& l_oE : m_oSt.m_vEntities) {
        if (l_oE.m_bConsumed || l_oE.m_strKind.rfind(toms::key_prefix::g_pszMonster, 0) != 0) continue;
        if (l_oE.m_strId == m_oSt.m_strBoss) return l_oE.m_strId;   // the floor names its boss itself (a dungeon tower's: docs/gameplay/38)
        const auto l_itT = m_oData.m_mapEnemyTpl.find(l_oE.m_strId);
        if (l_itT != m_oData.m_mapEnemyTpl.end() && l_itT->second.value(toms::field::g_pszGuardsStairs, false)) return l_oE.m_strId;
    }
    return std::string();
}

toms::cFloorRules::eFloorBoss toms::cFloorRules::f_FloorBoss() const {
    eFloorBoss l_eBoss = eFloorBoss::None;
    for (const sEntity& l_oE : m_oSt.m_vEntities) {
        if (l_oE.m_strKind.rfind(toms::key_prefix::g_pszMonster, 0) != 0) continue;
        bool l_bBoss = l_oE.m_strId == m_oSt.m_strBoss || l_oE.m_oFp.m_iW > 1;
        if (const auto l_itT = m_oData.m_mapEnemyTpl.find(l_oE.m_strId); !l_bBoss && l_itT != m_oData.m_mapEnemyTpl.end())
            l_bBoss = l_itT->second.value(toms::field::g_pszGuardsStairs, false) || l_itT->second.value(toms::field::g_pszBoss, false);
        if (!l_bBoss) continue;
        if (!l_oE.m_bConsumed) return eFloorBoss::Standing;
        l_eBoss = eFloorBoss::Beaten;
    }
    return l_eBoss;
}

void toms::cFloorRules::f_NoteStairReached(const std::string& l_strStageId, bool l_bReached) {
    m_oRun.f_SetFlag(toms::key_prefix::g_pszStairReached + l_strStageId, l_bReached);
}

bool toms::cFloorRules::f_FloorCleared() const {
    const eFloorBoss l_eBoss = f_FloorBoss();
    if (l_eBoss != eFloorBoss::None) return l_eBoss == eFloorBoss::Beaten;
    if (std::any_of(m_oSt.m_vStairs.begin(), m_oSt.m_vStairs.end(), [](const toms::sStairLink& l_oS) { return l_oS.m_bUp && l_oS.m_iX >= 0; }))
        return m_oRun.f_Flag(toms::key_prefix::g_pszStairReached + m_oSt.m_strId);
    return std::none_of(m_oSt.m_vEntities.begin(), m_oSt.m_vEntities.end(), [](const sEntity& l_oE) {
        return !l_oE.m_bConsumed && l_oE.m_strKind.rfind(toms::key_prefix::g_pszMonster, 0) == 0;
    });
}

std::string toms::cFloorRules::f_EnemyDisplayName(const std::string& l_strId) const {
    const auto l_itT = m_oData.m_mapEnemyTpl.find(l_strId);
    const std::string l_strName = l_itT != m_oData.m_mapEnemyTpl.end() && l_itT->second.contains(toms::field::g_pszName) ? m_oLocale.f_Field(l_itT->second[toms::field::g_pszName]) : l_strId;
    return m_oSt.m_mapEchoes.count(l_strId) ? toms::f_FillText(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszEchoName), {{toms::field::g_pszName, l_strName}}) : l_strName;   // (remembered: memory_echo.h)
}

void toms::cFloorRules::f_BumpLockedStairs(const toms::sStairLink& l_oS) {
    // W38: the events still to finish, each by name -- "???" for one not met yet (a spoiler; the event log hides it too)
    std::string l_strNames;
    int l_iLeft = 0;
    for (const std::string& l_strEv : l_oS.m_vUnlockEvents) {
        if (m_oRun.f_EventFinished(l_strEv)) continue;
        auto l_itD = m_oData.m_mapEventDefs.find(l_strEv);
        std::string l_strName = l_itD == m_oData.m_mapEventDefs.end() ? std::string() : m_oLocale.f_Tr(l_itD->second.m_strTitleKey);
        if (l_strName.empty() || (l_itD != m_oData.m_mapEventDefs.end() && l_strName == l_itD->second.m_strTitleKey)) l_strName = l_strEv;
        if (!m_oRun.f_EventStarted(l_strEv)) l_strName = m_oLocale.f_Tr(toms::EVENTS_TEXT::g_pszUnknown);
        l_strNames += (l_strNames.empty() ? "" : ", ") + ("\"" + l_strName + "\"");
        l_iLeft++;
    }
    const std::string l_strMsg = l_iLeft > 1
        ? toms::f_FillText(m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszLockedMany), {{toms::field::g_pszEvents, l_strNames}, {toms::field::g_pszN, std::to_string(l_iLeft)}})
        : toms::f_FillText(m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszLocked), {{toms::field::g_pszEvent, l_strNames.size() >= 2 ? l_strNames.substr(1, l_strNames.size() - 2) : l_strNames}});
    if (m_vNotifications.empty() || m_vNotifications.back().first != l_strMsg) m_vNotifications.push_back({l_strMsg, 3200});
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
}

const toms::sStairLink* toms::cFloorRules::f_FindStair(const std::string& l_strFloor, const std::string& l_strTo) const {
    if (m_oSt.m_strId == l_strFloor)
        for (const toms::sStairLink& l_oS : m_oSt.m_vStairs) if (l_oS.m_strTo == l_strTo) return &l_oS;
    if (const toms::sFloorInfo* l_pF = m_oFloors.f_Find(l_strFloor))
        for (const toms::sStairLink& l_oS : l_pF->m_vStairs) if (l_oS.m_strTo == l_strTo) return &l_oS;
    return nullptr;
}

bool toms::cFloorRules::f_StairJustOpened(const std::string& l_strFloor, const toms::sStairLink& l_oS) const {
    if (l_oS.m_vUnlockEvents.empty() || f_StairLocked(l_oS)) return false;
    const std::string l_strGo = toms::f_GoStairsEventId(l_strFloor, l_oS.m_strTo);
    return m_oRun.f_EventStarted(l_strGo) && !m_oRun.f_EventFinished(l_strGo);
}

void toms::cFloorRules::f_FinishEvent(const std::string& l_strEvId, int l_iDepth) {
    const bool l_bAlready = m_oRun.f_EventFinished(l_strEvId);
    m_oRun.f_SetFlag(toms::key_prefix::g_pszEvent + l_strEvId, true);
    m_oRun.f_MarkEventFinished(l_strEvId);
    auto l_itDef = m_oData.m_mapEventDefs.find(l_strEvId);
    if (l_itDef != m_oData.m_mapEventDefs.end() && !l_bAlready)
        for (const std::string& l_strN : l_itDef->second.m_vNext) m_oBus.f_Publish(sEventWakeAsked{l_strN, l_iDepth});   // started; a "chain" event runs now
    // Q7 / W38: the stairs this event helps open. When it was the last of a stair's events, a dialog names the stair
    // and where it is (an arrow marks it on the map), and its "go to the stairs" event starts. When others are still
    // to do, a short note says how many.
    if (auto l_itU = m_oData.m_mapStairUnlocks.find(l_strEvId); l_itU != m_oData.m_mapStairUnlocks.end() && !l_bAlready)
        for (const sStairUnlock& l_oS : l_itU->second) {
            const toms::sStairLink* l_pLink = f_FindStair(l_oS.m_strFloor, l_oS.m_strTo);
            int l_iLeft = 0;
            if (l_pLink) for (const std::string& l_strE : l_pLink->m_vUnlockEvents) if (!m_oRun.f_EventFinished(l_strE)) l_iLeft++;
            const std::map<std::string, std::string> l_mapVars = {{toms::field::g_pszFrom, toms::f_FloorLabel(l_oS.m_strFloor)}, {toms::field::g_pszTo, toms::f_FloorLabel(l_oS.m_strTo)},
                                                             {toms::field::g_pszN, std::to_string(l_iLeft)}};
            if (l_iLeft > 0) {
                m_oBus.f_Publish(toms::sAnnounce{m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszProgressTitle), toms::f_FillText(m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszProgress), l_mapVars)});   // (a dialog: announce.h)
                continue;
            }
            m_oRun.f_MarkEventStarted(toms::f_GoStairsEventId(l_oS.m_strFloor, l_oS.m_strTo));
            std::string l_strBody = toms::f_FillText(m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszUnlockedBody), l_mapVars);
            l_strBody += " " + toms::f_FillText(m_oLocale.f_Tr(l_oS.m_strFloor == m_oSt.m_strId ? toms::STAIRS_TEXT::g_pszUnlockedHere : toms::STAIRS_TEXT::g_pszUnlockedThere), l_mapVars);
            m_oTravel.m_vNotices.push_back({m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszUnlockedTitle), l_strBody});
        }
    m_oBus.f_Publish(toms::sProgressChanged{});
}

void toms::cFloorRules::f_BumpGate(sEntity& l_oGate) {
    const std::string& l_strKeyId = l_oGate.m_strId;
    auto l_itIt = std::find(m_oPl.m_vInv.begin(), m_oPl.m_vInv.end(), l_strKeyId);
    const std::map<std::string, std::string> l_mapVars = {{toms::field::g_pszItem, m_oItems.f_Name(l_strKeyId, m_oLocale)}};
    if (l_itIt == m_oPl.m_vInv.end()) {
        const std::string l_strMsg = toms::f_FillText(m_oLocale.f_Tr(toms::GATE_TEXT::g_pszLocked), l_mapVars);
        if (m_vNotifications.empty() || m_vNotifications.back().first != l_strMsg) m_vNotifications.push_back({l_strMsg, 3200});
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        return;
    }
    m_oPl.m_vInv.erase(l_itIt);   // the key goes into the lock
    l_oGate.m_bConsumed = true;
    m_oSt.m_vTiles[l_oGate.m_iY][l_oGate.m_iX] = '.';
    toms::f_SetEntityStatus(m_mapEntityStatus, f_StatusKeyAt(l_oGate.m_iX, l_oGate.m_iY), toms::eEntityStatus::Opened);
    m_oBus.f_Publish(sLinkedEventsAsked{&l_oGate});
    m_oBus.f_Publish(toms::sAnnounce{m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszProgressTitle), toms::f_FillText(m_oLocale.f_Tr(toms::GATE_TEXT::g_pszOpened), l_mapVars)});
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    m_oBus.f_Publish(toms::sProgressChanged{});   // (GateObject plays its opening clip)
}

void toms::cFloorRules::f_DismissNotice() {
    if (m_oTravel.m_vNotices.empty()) return;
    const std::function<void()> l_fnNo = m_oTravel.m_vNotices.front().m_fnNo;
    m_oTravel.m_vNotices.erase(m_oTravel.m_vNotices.begin());
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    if (l_fnNo) l_fnNo();   // a question answered no
}

void toms::cFloorRules::f_LoadStairLocks() {
    m_oData.m_mapStairUnlocks.clear();
    for (auto l_itIt = m_oData.m_mapEventDefs.begin(); l_itIt != m_oData.m_mapEventDefs.end();)
        l_itIt = l_itIt->second.m_strStairsFrom.empty() ? std::next(l_itIt) : m_oData.m_mapEventDefs.erase(l_itIt);
    for (const toms::sFloorInfo& l_oF : m_oFloors.f_All())
        for (const toms::sStairLink& l_oS : l_oF.m_vStairs) {
            if (l_oS.m_vUnlockEvents.empty()) continue;
            for (const std::string& l_strEv : l_oS.m_vUnlockEvents) m_oData.m_mapStairUnlocks[l_strEv].push_back({l_oF.m_strId, l_oS.m_strTo});
            sEventDef l_oD;
            l_oD.m_strKind = "stairs";
            l_oD.m_strStairsFrom = l_oF.m_strId;
            l_oD.m_strStairsTo = l_oS.m_strTo;
            m_oData.m_mapEventDefs[toms::f_GoStairsEventId(l_oF.m_strId, l_oS.m_strTo)] = l_oD;
        }
}

void toms::cFloorRules::f_Interact() {
    if (m_oOverlays.f_ModalActive()) return;   // any modal overlay blocks world interaction
    // what can be talked to on the player's tile or beside it (an NPC)
    for (const auto& l_spO : m_oFloor.f_Objects())
        if (l_spO->f_OnInteract()) return;
}

// S1: one turn for every room-wandering event monster. Walkability is answered here (the roamer
// class stays pure logic -- see roamer.h) and excludes tiles held by other live entities, so two
// roamers cannot stack and a roamer cannot walk into the player or an item.
void toms::cFloorRules::f_AdvanceRoamers() {
    if (m_vRoamers.empty()) return;
    const int l_iGw = (int)m_oSt.m_iWidth, l_iGh = (int)m_oSt.m_iHeight;
    for (auto& [l_iEntIndex, l_oBrain] : m_vRoamers) {
        if (l_iEntIndex < 0 || l_iEntIndex >= (int)m_oSt.m_vEntities.size()) continue;
        const sEntity& l_oSelf = m_oSt.m_vEntities[l_iEntIndex];
        if (l_oSelf.m_bConsumed) continue;   // fought and cleared: it stops roaming
        struct sQuery : toms::cGridQuery {
            const sStage& m_oS; const sEntity& m_oMe; int m_iMyIndex; int m_iPx, m_iPy;
            sQuery(const sStage& l_oS, const sEntity& l_oMe, int l_iIdx, int l_iPx, int l_iPy)
                : m_oS(l_oS), m_oMe(l_oMe), m_iMyIndex(l_iIdx), m_iPx(l_iPx), m_iPy(l_iPy) {}
            bool f_Walkable(int l_iX, int l_iY) const override {
                if (m_oS.f_At(l_iX, l_iY) == '#') return false;
                if (l_iX == m_iPx && l_iY == m_iPy) return false;   // the player blocks (captured by value:
                                                        // the world doesn't move mid-turn)
                for (int l_iI = 0; l_iI < (int)m_oS.m_vEntities.size(); ++l_iI) {
                    const sEntity& l_oO = m_oS.m_vEntities[l_iI];
                    if (l_iI == m_iMyIndex || l_oO.m_bConsumed) continue;
                    if (l_oO.m_strKind.rfind(toms::key_prefix::g_pszMonster, 0) != 0) continue;   // items/NPCs are not obstacles
                    if (toms::f_FootprintCovers(l_oO.m_iX, l_oO.m_iY, l_oO.m_oFp, l_iX, l_iY)) return false;
                }
                (void)m_oMe;
                return true;
            }
        } l_oQuery(m_oSt, l_oSelf, l_iEntIndex, m_oPl.m_iX, m_oPl.m_iY);
        l_oBrain.f_Step(l_oQuery, m_oPl.m_iX, m_oPl.m_iY, l_iGw, l_iGh);
        // The brain owns the position; write it back so drawing, blocking and bump-to-fight all see
        // the roamer where it actually is.
        m_oSt.m_vEntities[l_iEntIndex].m_iX = l_oBrain.f_X();
        m_oSt.m_vEntities[l_iEntIndex].m_iY = l_oBrain.f_Y();
    }
}

// Shared by movePlayer() (bumping a monster tile) and debugStartNearestBattle() (verification
// harnesses): builds the EnemyInst from the entity and starts the fight -- or its dialogue gate.
void toms::cFloorRules::f_EngageMonster(const sEntity& l_oE, bool l_bAsk) {
    sEnemyInst l_oEn;
    if (!f_FoeOf(l_oE, l_oEn)) return;
    if (l_bAsk && !l_oEn.m_bEcho && l_oE.m_strId != m_oSt.m_strBoss && l_oE.m_oFp.m_iW == 1 && !f_IsGauntletBoss(l_oEn.m_strId)
        && toms::f_ResolveEncounterKind(l_oE.m_strKind, l_oE.m_strEncounterOverride) == toms::eEncounterKind::DirectBattle) {
        const std::vector<sEnemyInst> l_vParty = f_PartyOf(l_oEn);
        bool l_bAsked = false;
        m_oBus.f_Publish(sQuickKillAsked{l_oEn, l_vParty, &l_bAsked});
        if (l_bAsked) return;
    }
    bool l_bPaid = true;
    m_oBus.f_Publish(sFightPayAsked{&l_bPaid});
    if (!l_bPaid) return;   // a climb: each fight costs stamina (docs/gameplay/27 §3.5)
    // Milestone 4 (Encounter Resolution): resolveEncounterKind returns DirectBattle for every
    // monster tile in every shipped stage today (no stage sets encounter_overrides yet), so this is
    // byte-for-byte the same behavior as before unless/until a stage opts a tile into dialogue_gate.
    toms::eEncounterKind l_eEk = toms::f_ResolveEncounterKind(l_oE.m_strKind, l_oE.m_strEncounterOverride);
    if (l_eEk == toms::eEncounterKind::DialogueGate) {
        m_oPendingEncounterEnemy = l_oEn;
        m_bHasPendingEncounter = true;
        m_oDlg.m_strDlgNpc = "enemy_" + l_oE.m_strId;   // so ChoiceMade{dlgNpc,...} carries the right id
        m_oBus.f_Publish(sDialogueAsked{m_oDlg.m_strDlgNpc});
    } else if (f_IsGauntletBoss(l_oEn.m_strId)) {   // a boss: its guards one at a time, then it (game_gauntlet.cpp)
        const std::vector<sEnemyInst> l_vGuards = f_GauntletGuards(l_oEn, l_oE.m_vGauntlet);
        if (l_vGuards.empty()) { m_oBus.f_Publish(sGauntletEndAsked{}); m_oBus.f_Publish(sFightAsked{l_oEn, {}}); }
        else m_oBus.f_Publish(sGauntletAsked{l_oEn, l_vGuards, l_oE.m_bRounds});
    } else {
        m_oBus.f_Publish(sGauntletEndAsked{});
        sPacksAsked l_oPacks{{l_oEn}, {f_PartyOf(l_oEn)}};   // a maze: the packs near him join, as the next fights
        for (int l_iI : f_PacksNear()) {
            const sEntity& l_oNext = m_oSt.m_vEntities[(size_t)l_iI];
            sEnemyInst l_oFoe;
            if (&l_oNext == &l_oE || (int)l_oPacks.m_vLeads.size() >= m_oSt.m_iJoinMax || !f_FoeOf(l_oNext, l_oFoe)) continue;
            l_oPacks.m_vParties.push_back(f_PartyOf(l_oFoe));
            l_oPacks.m_vLeads.push_back(l_oFoe);
        }
        if (l_oPacks.m_vLeads.size() > 1) m_oBus.f_Publish(l_oPacks);
        else m_oBus.f_Publish(sFightAsked{l_oEn, l_oPacks.m_vParties.front()});
    }
}

bool toms::cFloorRules::f_FoeOf(const sEntity& l_oE, sEnemyInst& l_oOut) const {
    if (!f_EnemyFromData(l_oE.m_strId, nlohmann::json::object(), l_oOut)) return false;   // enemies.json, with its moves, look and events
    l_oOut.m_iX = l_oE.m_iX; l_oOut.m_iY = l_oE.m_iY;
    l_oOut.m_vStageParty = l_oE.m_vParty;
    if (!l_oE.m_jElite.is_object()) return true;
    const auto l_fnTimes = [&](int& l_iOf, const char* l_pszKey) { l_iOf = (int)std::lround((float)l_iOf * std::max(0.0f, l_oE.m_jElite.value(l_pszKey, 1.0f))); };
    l_fnTimes(l_oOut.m_iHp, toms::field::g_pszHp);
    l_oOut.m_iHp = std::max(1, l_oOut.m_iHp);
    l_fnTimes(l_oOut.m_iAtk, toms::field::g_pszAtk);
    l_fnTimes(l_oOut.m_iDef, toms::field::g_pszDef);
    l_fnTimes(l_oOut.m_iGold, toms::field::g_pszPay);
    l_fnTimes(l_oOut.m_iExp, toms::field::g_pszPay);
    l_oOut.m_strSureDrop = l_oE.m_jElite.value(toms::field::g_pszDrop, std::string());
    if (l_oE.m_jElite.contains(toms::field::g_pszName))
        l_oOut.m_strName = toms::f_FillText(m_oLocale.f_Tr(toms::MAZE_TEXT::g_pszElite), {{toms::field::g_pszName, m_oLocale.f_Field(l_oE.m_jElite[toms::field::g_pszName])}, {toms::field::g_pszMonster, l_oOut.m_strName}});
    return true;
}

// The monsters fighting beside a map monster: the stage's for this one, else enemies.json "party" (up to two ids; docs/gameplay/13 §4.6, 19 §2.0).
std::vector<sEnemyInst> toms::cFloorRules::f_PartyOf(const sEnemyInst& l_oLead) {
    std::vector<sEnemyInst> l_vParty;
    if (!l_oLead.m_vStageParty.empty()) {
        for (const std::string& l_strId : l_oLead.m_vStageParty) {
            sEnemyInst l_oM;
            if (f_EnemyFromData(l_strId, nlohmann::json::object(), l_oM)) l_vParty.push_back(l_oM);
            if ((int)l_vParty.size() + 1 >= toms::g_iMaxFoes) break;
        }
        return l_vParty;
    }
    auto l_itT = m_oData.m_mapEnemyTpl.find(l_oLead.m_strId);
    if (l_itT == m_oData.m_mapEnemyTpl.end() || !l_itT->second.contains(toms::field::g_pszParty) || !l_itT->second[toms::field::g_pszParty].is_array()) return l_vParty;
    for (const auto& l_jId : l_itT->second[toms::field::g_pszParty]) {
        sEnemyInst l_oM;
        if (l_jId.is_string() && f_EnemyFromData(l_jId.get<std::string>(), nlohmann::json::object(), l_oM)) l_vParty.push_back(l_oM);
        if ((int)l_vParty.size() + 1 >= toms::g_iMaxFoes) break;
    }
    return l_vParty;
}

// The stb_image implementation is in engine/stb_image_impl.cpp.

std::string toms::cFloorRules::f_StatusKeyAt(int l_iX, int l_iY) const {
    for (const sEntity& l_oE : m_oSt.m_vEntities)
        if (l_oE.m_iX == l_iX && l_oE.m_iY == l_iY && !l_oE.m_strUid.empty()) return toms::f_EntityStatusKey(m_oSt.m_strId, l_iX, l_iY, l_oE.m_strUid);
    // a monster that moved (docs/gameplay/31): its status stays at the tile the stage file put it on
    for (const sEntity& l_oE : m_oSt.m_vEntities)
        if (l_oE.m_iX == l_iX && l_oE.m_iY == l_iY && !l_oE.m_bConsumed && l_oE.m_iHomeX >= 0 && (l_oE.m_iHomeX != l_iX || l_oE.m_iHomeY != l_iY))
            return toms::f_EntityStatusKey(m_oSt.m_strId, l_oE.m_iHomeX, l_oE.m_iHomeY);
    return toms::f_EntityStatusKey(m_oSt.m_strId, l_iX, l_iY);
}

bool toms::cFloorRules::f_IsGauntletBoss(const std::string& l_strId) const {
    const auto l_itT = m_oData.m_mapEnemyTpl.find(l_strId);
    return l_itT != m_oData.m_mapEnemyTpl.end() && l_itT->second.value(toms::field::g_pszIntro, false);
}

std::vector<sEnemyInst> toms::cFloorRules::f_GauntletGuards(const sEnemyInst& l_oBoss, const std::vector<std::string>& l_vStageList) {
    const nlohmann::json l_jG = m_oTuning.m_jBattleJson.value(toms::field::g_pszGauntlet, nlohmann::json::object());
    std::vector<std::string> l_vIds = l_vStageList;
    const auto l_itT = m_oData.m_mapEnemyTpl.find(l_oBoss.m_strId);
    if (l_vIds.empty() && l_itT != m_oData.m_mapEnemyTpl.end())
        for (const char* l_pszKey : {toms::field::g_pszGauntlet, toms::field::g_pszParty}) {
            if (!l_vIds.empty()) break;
            for (const auto& l_jId : l_itT->second.value(l_pszKey, nlohmann::json::array())) if (l_jId.is_string()) l_vIds.push_back(l_jId.get<std::string>());
        }
    if (l_vIds.empty() && l_jG.value(toms::field::g_pszFromFloor, true)) {   // the floor's other monsters, each kind once, in the map's order
        const int l_iCount = std::clamp(l_jG.value(toms::field::g_pszCount, 3), 0, 8);
        for (const sEntity& l_oE : m_oSt.m_vEntities) {
            if ((int)l_vIds.size() >= l_iCount) break;
            if (l_oE.m_strKind.rfind(toms::key_prefix::g_pszMonster, 0) != 0 || l_oE.m_strId == l_oBoss.m_strId || f_IsGauntletBoss(l_oE.m_strId)) continue;
            if (std::find(l_vIds.begin(), l_vIds.end(), l_oE.m_strId) == l_vIds.end()) l_vIds.push_back(l_oE.m_strId);
        }
    }
    std::vector<sEnemyInst> l_vOut;
    for (const std::string& l_strId : l_vIds) {
        sEnemyInst l_oM;
        if (f_EnemyFromData(l_strId, nlohmann::json::object(), l_oM)) l_vOut.push_back(l_oM);   // (not on the map: x, y -1)
    }
    return l_vOut;
}

// ---- short answers (the header has only their lines: it names the types, it does not read them) ----

bool toms::cFloorRules::f_StairLocked(const toms::sStairLink& l_oS) const {
    for (const std::string& l_strE : l_oS.m_vUnlockEvents) if (!m_oRun.f_EventFinished(l_strE)) return true;
    const bool l_bHere = !m_oSt.m_vStairs.empty() && &l_oS >= &m_oSt.m_vStairs.front() && &l_oS <= &m_oSt.m_vStairs.back();
    return l_bHere && l_oS.m_bUp && !f_StairGuard().empty();
}

bool toms::cFloorRules::f_EntityCovers(const sEntity& l_oE, int l_iX, int l_iY) { return toms::f_FootprintCovers(l_oE.m_iX, l_oE.m_iY, l_oE.m_oFp, l_iX, l_iY); }
