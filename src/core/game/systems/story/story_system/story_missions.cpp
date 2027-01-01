// story_missions.cpp -- the quests, their rewards, and the endings, part of cStorySystem (story_system.h).
#include "story_system.h"
#include "story_signals.h"

#include "battle_signals.h"
#include "entity_status.h"
#include "equipment_system.h"
#include "event_bus.h"
#include "field_keys.h"
#include "floor_rules.h"
#include "game_content.h"
#include "game_events.h"
#include "game_helpers.h"
#include "game_names.h"
#include "hero_progress.h"
#include "localization.h"
#include "mission_system.h"
#include "new_run.h"
#include "overlays.h"
#include "owned_gear.h"
#include "player.h"
#include "player_stats.h"
#include "run_state.h"
#include "save_system.h"
#include "stage.h"
#include "stair_links.h"
#include "story_controller.h"
#include "text_keys.h"
#include "walk_state.h"
#include "weapon_levels.h"

#include <algorithm>
#include <string>
#include <vector>

using namespace toms::game_detail;

void toms::cStorySystem::f_StartMission(const std::string& l_strId) {
    auto& l_oT = m_mapMissionTrackers[l_strId];   // creates a fresh (Locked, progress=0) tracker if absent
    if (l_oT.m_strMissionId.empty()) l_oT.m_strMissionId = l_strId;
    if (l_oT.m_eState == toms::eMissionState::Completed || l_oT.m_eState == toms::eMissionState::Claimed) return;   // (asked again: no restart)
    l_oT.m_eState = toms::eMissionState::Active;
    m_oBus.f_Publish(toms::sAnnounce{m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszProgressTitle), toms::f_FillText(m_oLocale.f_Tr(toms::MISSION_TEXT::g_pszStarted), {{toms::field::g_pszTitle, f_MissionTitle(l_strId)}})});   // (a dialog: announce.h)
    // a "flag" quest whose flag is already set (the villager already home) is done at once (23 §7)
    auto l_itDef = m_oData.m_mapMissionDefs.find(l_strId);
    if (l_itDef != m_oData.m_mapMissionDefs.end() && l_itDef->second.m_oObjective.m_strType == toms::mission::g_pszFlag &&
        (m_oRun.f_Flag(l_itDef->second.m_oObjective.m_strTargetId) || toms::f_HasStoryFlag(m_oMeta, l_itDef->second.m_oObjective.m_strTargetId)))
        f_MissionProgress(toms::mission::g_pszFlag, l_itDef->second.m_oObjective.m_strTargetId);
    m_oBus.f_Publish(toms::sProgressChanged{});
}

void toms::cStorySystem::f_StartFloorMissions(const std::string& l_strFloor) {
    if (l_strFloor.empty()) return;
    for (const auto& [l_strId, l_oDef] : m_oData.m_mapMissionDefs) {
        if (l_oDef.m_strStartOnFloor != l_strFloor) continue;
        const auto l_it = m_mapMissionTrackers.find(l_strId);
        if (l_it != m_mapMissionTrackers.end() && l_it->second.m_eState != toms::eMissionState::Locked && l_it->second.m_eState != toms::eMissionState::Available) continue;
        f_StartMission(l_strId);
    }
}

bool toms::cStorySystem::f_QuestTarget(const std::string& l_strEnemyId) const {
    for (const auto& [l_strId, l_oT] : m_mapMissionTrackers) {
        if (l_oT.m_eState != toms::eMissionState::Active) continue;
        const auto l_it = m_oData.m_mapMissionDefs.find(l_strId);
        if (l_it != m_oData.m_mapMissionDefs.end() && l_it->second.m_oObjective.m_strType == toms::mission::g_pszDefeat &&
            l_it->second.m_oObjective.m_strTargetId == l_strEnemyId) return true;
    }
    return false;
}

void toms::cStorySystem::f_MissionProgress(const std::string& l_strType, const std::string& l_strTarget) {
    std::vector<std::string> l_vClaim;   // done quests with no giver: their reward at once (after the loop: claiming changes trackers)
    for (auto& [l_strId, l_oTracker] : m_mapMissionTrackers) {
        auto l_itIt = m_oData.m_mapMissionDefs.find(l_strId);
        if (l_itIt == m_oData.m_mapMissionDefs.end()) continue;
        const toms::eMissionState l_eBefore = l_oTracker.m_eState;
        toms::f_ApplyProgressEvent(l_oTracker, l_itIt->second, l_strType, l_strTarget);
        if (l_eBefore != toms::eMissionState::Completed && l_oTracker.m_eState == toms::eMissionState::Completed) {   // done: go back to its giver
            if (l_itIt->second.m_bAutoClaim) { l_vClaim.push_back(l_strId); continue; }
            m_oBus.f_Publish(toms::sAnnounce{m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszProgressTitle), toms::f_FillText(m_oLocale.f_Tr(toms::MISSION_TEXT::g_pszReady), {{toms::field::g_pszTitle, f_MissionTitle(l_strId)}})});
            m_oBus.f_Publish(toms::sProgressChanged{});
        }
    }
    for (const std::string& l_strId : l_vClaim) f_ClaimMission(l_strId);
}

std::string toms::cStorySystem::f_MissionTitle(const std::string& l_strId) const {
    const std::string l_strKey = toms::key_prefix::g_pszMission + l_strId + ".title";
    return m_oLocale.f_Has(l_strKey) ? m_oLocale.f_Tr(l_strKey) : l_strId;
}

void toms::cStorySystem::f_RescueNpc(const std::string& l_strNpc) { f_RescueNpc(l_strNpc, toms::VILLAGE_TEXT::g_pszRescued); }

void toms::cStorySystem::f_RescueNpc(const std::string& l_strNpc, const std::string& l_strTextKey) {
    if (l_strNpc.empty() || m_oRun.f_Flag(toms::key_prefix::g_pszHome + l_strNpc)) return;   // (freed once)
    m_oRun.f_SetFlag(toms::key_prefix::g_pszHome + l_strNpc, true);
    // freed: the villager leaves this floor (as a finished event leaves its tile)
    for (sEntity& l_oE : m_oSt.m_vEntities) {
        const bool l_bCage = l_oE.m_strKind == toms::key_prefix::g_pszCage + l_strNpc;   // its cage opens too (docs/gameplay/30 §2)
        if (l_oE.m_bConsumed || (l_oE.m_strKind != toms::key_prefix::g_pszNpc + l_strNpc && !l_bCage)) continue;
        if (l_bCage) m_oWalk.m_mapCageLift[l_strNpc] = m_oWalk.m_dIdleClockMs;   // the bars lift away
        l_oE.m_bConsumed = true;
        if (l_oE.m_iY >= 0 && l_oE.m_iY < (int)m_oSt.m_vTiles.size() && l_oE.m_iX >= 0 && l_oE.m_iX < (int)m_oSt.m_vTiles[(size_t)l_oE.m_iY].size())
            m_oSt.m_vTiles[(size_t)l_oE.m_iY][(size_t)l_oE.m_iX] = '.';
        toms::f_SetEntityStatus(m_mapEntityStatus, m_oFloorRules.f_StatusKeyAt(l_oE.m_iX, l_oE.m_iY), toms::eEntityStatus::Collected);
    }
    const std::string l_strKey = "npc." + l_strNpc + ".name";
    const std::string l_strName = m_oLocale.f_Has(l_strKey) ? m_oLocale.f_Tr(l_strKey) : l_strNpc;
    m_oBus.f_Publish(toms::sAnnounce{m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszProgressTitle), toms::f_FillText(m_oLocale.f_Tr(l_strTextKey.empty() ? std::string(toms::VILLAGE_TEXT::g_pszRescued) : l_strTextKey), {{toms::field::g_pszName, l_strName}})});
    f_MissionProgress(toms::mission::g_pszFlag, toms::key_prefix::g_pszHome + l_strNpc);
    m_oBus.f_Publish(toms::sProgressChanged{});
    m_oBus.f_Publish(sSaveAsked{});
}

// Milestone 8: grants the reward and flips Completed -> Claimed. Strictly gated on the tracker
// already being Completed, so a dialogue choice that stays visible after claiming (see the
// `requires: missionComplete` convention used in this session's authored content -- missionComplete()
// returns true for both Completed and Claimed) can never grant the reward twice.
void toms::cStorySystem::f_ClaimMission(const std::string& l_strId) {
    auto l_itTrackerIt = m_mapMissionTrackers.find(l_strId);
    if (l_itTrackerIt == m_mapMissionTrackers.end() || l_itTrackerIt->second.m_eState != toms::eMissionState::Completed) return;
    auto l_itDefIt = m_oData.m_mapMissionDefs.find(l_strId);
    if (l_itDefIt != m_oData.m_mapMissionDefs.end()) {
        const toms::sMissionDefinition& l_oDef = l_itDefIt->second;
        m_oPl.m_iGold += l_oDef.m_iRewardGold;
        // Mirrors movePlayer()'s item-pickup split: keys/coins apply immediately, everything
        // else (gems/potions/exp/scroll) goes into the inventory to be used later, not consumed
        // on the spot -- a reward potion should sit in the backpack like a picked-up one would.
        if (!l_oDef.m_strRewardItemId.empty()) f_ReceiveItem(l_oDef.m_strRewardItemId);
        m_oProgress.f_GainExp(l_oDef.m_iRewardExp);
    }
    l_itTrackerIt->second.m_eState = toms::eMissionState::Claimed;
    m_oBus.f_Publish(toms::sAnnounce{m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszProgressTitle), toms::f_FillText(m_oLocale.f_Tr(toms::MISSION_TEXT::g_pszClaimed), {{toms::field::g_pszTitle, f_MissionTitle(l_strId)}})});
    m_oBus.f_Publish(toms::sProgressChanged{});
    m_oBus.f_Publish(sSaveAsked{});   // a reward is kept at once
}

// Subscribes mission-progress handlers to the global EventBus once (called from loadAssets).
// missionDefs_ is empty until Milestone 8 loads data/missions.json, so these handlers are inert
// today -- they become live the moment content defines a matching objective, with zero coupling
// back into Battle/Item code (which only ever calls publish(), unchanged since Milestone 1).
void toms::cStorySystem::f_PushNotification(const std::string& l_strMsg) {
    m_vNotifications.push_back({l_strMsg, 3000});   // 3 seconds on screen
}

void toms::cStorySystem::f_RollDailyMissions() {
    std::string l_strToday = f_TodayDateStringLocal();
    for (auto& [l_strId, l_oTracker] : m_mapMissionTrackers) {
        auto l_itIt = m_oData.m_mapMissionDefs.find(l_strId);
        if (l_itIt == m_oData.m_mapMissionDefs.end() || l_itIt->second.m_eKind != toms::eMissionKind::Daily) continue;
        toms::eMissionState l_eBefore = l_oTracker.m_eState;
        toms::f_RollDailyReset(l_oTracker, l_itIt->second, l_strToday);
        if (l_oTracker.m_eState == toms::eMissionState::Available && l_eBefore != toms::eMissionState::Available)
            m_oBus.f_Publish(toms::sNotify{m_oLocale.f_Tr(toms::MISSION_TEXT::g_pszDailyResetPrefix) + l_strId});
    }
}

// M7 (first slice): the one path that can end a run. Not re-validated against the resolver here
// (unlike tryUnlockSkill/tryCraft/activateHubLocation) -- the caller (finishCombatLose(), the only
// call site today) already re-checked checkNamedEndings() itself, and there is no player-facing
// "activate an ending" action to guard against a stale/duplicate click the way those three do.
void toms::cStorySystem::f_TriggerEnding(const std::string& l_strEndingId) {
    if (std::find(m_oMeta.m_vEndingsSeen.begin(), m_oMeta.m_vEndingsSeen.end(), l_strEndingId) == m_oMeta.m_vEndingsSeen.end())
        m_oMeta.m_vEndingsSeen.push_back(l_strEndingId);
    f_MarkEndedChapters();
    m_oBus.f_Publish(sSaveAsked{});   // a run ending is significant enough to flush immediately, not just markProgressDirty()
    std::string l_strScene;
    for (const toms::sEndingDefinition& l_oE : m_oData.m_oEndingsTable.m_vEndings) if (l_oE.m_strId == l_strEndingId) l_strScene = l_oE.m_strScene;
    if (l_strScene.empty()) f_ShowEnding(l_strEndingId);
    else m_oBus.f_Publish(sEndingSceneAsked{l_strEndingId, l_strScene});   // (the game shows it, then the page: f_ShowEnding)
}

void toms::cStorySystem::f_ShowEnding(const std::string& l_strEndingId) { m_strActiveEndingId = l_strEndingId; }

// An ending finishes its chapter: the hero never walks up its last stairs, so without this what opens after it would stay shut.
// Also after a save is loaded: one from before this rule knows the ending it saw, not the chapter.
void toms::cStorySystem::f_MarkEndedChapters() {
    for (const toms::sEndingDefinition& l_oE : m_oData.m_oEndingsTable.m_vEndings)
        if (!l_oE.m_strChapter.empty() && std::find(m_oMeta.m_vEndingsSeen.begin(), m_oMeta.m_vEndingsSeen.end(), l_oE.m_strId) != m_oMeta.m_vEndingsSeen.end())
            m_oRun.f_SetFlag(std::string(toms::key_prefix::g_pszTowerCleared) + l_oE.m_strChapter);
}

bool toms::cStorySystem::f_RebirthOffered() const {
    if (!m_oOverlays.f_EndingActive()) return false;
    if (m_oMeta.m_iCycleIndex >= m_oData.m_oCyclesConfig.m_iMaxCycles) return false;   // STORY_BIBLE.md §8: capped at 9
    for (auto& l_oE : m_oData.m_oEndingsTable.m_vEndings)
        if (l_oE.m_strId == m_strActiveEndingId) return l_oE.m_bAllowsRebirth;
    return false;   // an unknown ending id (content bug) never offers a rebirth it can't carry out
}

// The "start over" exit -- always available, and the only one when rebirthOffered() is false.
void toms::cStorySystem::f_DismissEndingScreen() {
    if (!m_oOverlays.f_EndingActive()) return;
    m_strActiveEndingId.clear();
    m_oBus.f_Publish(sTitleAsked{});
}

// M8 (first slice): docs/story/STORY_BIBLE.md §8.1's "入輪迴" -- carries skills (at half effect --
// see skillEffectScale()), memory shards (already reset(keepShards=true)'s job), skill points and
// the Super gauge cap (both halved-and-floored), and cycleIndex (+1) forward; resets everything
// else (equipment to the starting weapon, consumables/materials/gold/keys, main-line flags/choices/
// counters/side-stories, floor back to F01). Forge blueprints and known actives need no code here
// at all -- they already live on meta_, which this never touches except cycleIndex/endingsSeen.
bool toms::cStorySystem::f_Rebirth() {
    if (!f_RebirthOffered()) return false;

    // Capture what carries forward BEFORE the wipe below destroys it.
    std::vector<std::string> l_vKeptSkills = m_oRun.f_SkillsOwned();
    int l_iHalvedSkillPoints = m_oRun.f_SkillPoints() / 2;               // floor: non-negative int division
    int l_iHalvedSuperMax = std::max(1, m_oRun.f_SuperMax() / 2);
    const toms::sStartStats l_oStart = m_oStats.f_Start({toms::g_iStartAtk, toms::g_iStartDef, toms::g_iStartHp});   // the level table's Lv 1
    int l_iOldAtkBonus = m_oPl.m_iAtk - l_oStart.m_iAtk, l_iOldDefBonus = m_oPl.m_iDef - l_oStart.m_iDef;

    m_oRun.f_Reset(/*keepShards=*/true);   // the full wipe (see its own comment); shards survive
    for (auto& l_strId : l_vKeptSkills) m_oRun.f_UnlockSkill(l_strId, 0);   // restore ownership at zero cost
    m_oRun.f_AddSkillPoints(l_iHalvedSkillPoints);
    m_oRun.f_SetSuperMax(l_iHalvedSuperMax);

    m_oMeta.m_iCycleIndex += 1;

    m_oPl.m_iAtk = l_oStart.m_iAtk + l_iOldAtkBonus / 2;
    m_oPl.m_iDef = l_oStart.m_iDef + l_iOldDefBonus / 2;
    m_oPl.m_iMaxhp = l_oStart.m_iMaxhp; m_oPl.m_iHp = l_oStart.m_iMaxhp;
    m_oPl.m_iGold = 0; m_oPl.m_iExp = 0; m_oPl.m_iLv = 1;
    m_oPl.m_iCrystals = 0;
    m_oPl.m_iKeyYellow = m_oPl.m_iKeyBlue = m_oPl.m_iKeyRed = 0;
    m_oPl.m_vInv.clear();
    f_ResetAttrs();
    m_oGear.f_Equipped() = toms::sEquippedSet{};
    m_oGear.f_Owned().clear();
    m_oWeaponLevels.f_Exp().clear();
    m_oWeaponLevels.f_Levels().clear();
    m_oProgress.f_OwnGear(toms::g_pszStartWeapon, true);

    m_strActiveEndingId.clear();
    m_mapEntityStatus.clear();
    m_mapFogSeen.clear();   // rebirth: the floors in the fog again
    m_mapWalked.clear();
    m_mapWalkedWidth.clear();
    m_mapFogSeenWidth.clear();
    m_oWalk.m_iFogSeenVersion++;
    m_mapMissionTrackers.clear();
    m_oBus.f_Publish(sFloorAsked{"F01"});
    m_oBus.f_Publish(sSaveAsked{});
    return true;
}
