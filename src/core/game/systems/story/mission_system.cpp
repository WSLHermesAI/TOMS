#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "mission_system.h"

namespace toms {

const char* f_ToString(eMissionKind l_eK) {
    switch (l_eK) {
        case eMissionKind::Side:  return "side";
        case eMissionKind::Daily: return toms::mission::g_pszDaily;
        case eMissionKind::Once:  return toms::mission::g_pszOnce;
    }
    return "side";
}

eMissionKind f_MissionKindFromString(const std::string& l_strS) {
    if (l_strS == toms::mission::g_pszDaily) return eMissionKind::Daily;
    if (l_strS == toms::mission::g_pszOnce)  return eMissionKind::Once;
    return eMissionKind::Side;
}

const char* f_ToString(eMissionState l_eS) {
    switch (l_eS) {
        case eMissionState::Locked:    return toms::mission::g_pszLocked;
        case eMissionState::Available: return toms::mission::g_pszAvailable;
        case eMissionState::Active:    return toms::mission::g_pszActive;
        case eMissionState::Completed: return toms::mission::g_pszCompleted;
        case eMissionState::Claimed:   return toms::mission::g_pszClaimed;
    }
    return toms::mission::g_pszLocked;
}

eMissionState f_MissionStateFromString(const std::string& l_strS) {
    if (l_strS == toms::mission::g_pszAvailable) return eMissionState::Available;
    if (l_strS == toms::mission::g_pszActive)    return eMissionState::Active;
    if (l_strS == toms::mission::g_pszCompleted) return eMissionState::Completed;
    if (l_strS == toms::mission::g_pszClaimed)   return eMissionState::Claimed;
    return eMissionState::Locked;
}

nlohmann::json f_ToJson(const sMissionDefinition& l_oD) {
    nlohmann::json l_jJ;
    l_jJ[toms::field::g_pszMissionId] = l_oD.m_strMissionId;
    l_jJ[toms::field::g_pszKind] = f_ToString(l_oD.m_eKind);
    l_jJ[toms::field::g_pszGiver] = l_oD.m_strGiver;
    l_jJ[toms::field::g_pszPrerequisites] = l_oD.m_jPrerequisites;
    l_jJ[toms::field::g_pszObjective] = { {toms::field::g_pszType, l_oD.m_oObjective.m_strType}, {toms::field::g_pszTargetId, l_oD.m_oObjective.m_strTargetId}, {toms::field::g_pszCount, l_oD.m_oObjective.m_iCount} };
    l_jJ[toms::field::g_pszRewardExp] = l_oD.m_iRewardExp;
    l_jJ[toms::field::g_pszRewardGold] = l_oD.m_iRewardGold;
    l_jJ[toms::field::g_pszRewardItemId] = l_oD.m_strRewardItemId;
    if (!l_oD.m_strStartOnFloor.empty()) l_jJ[toms::field::g_pszStartOnFloor] = l_oD.m_strStartOnFloor;
    if (l_oD.m_bAutoClaim) l_jJ[toms::field::g_pszAutoClaim] = true;
    return l_jJ;
}

sMissionDefinition f_MissionDefinitionFromJson(const nlohmann::json& l_jJ) {
    sMissionDefinition l_oD;
    if (!l_jJ.is_object()) return l_oD;
    l_oD.m_strMissionId = l_jJ.value(toms::field::g_pszMissionId, std::string());
    l_oD.m_eKind = f_MissionKindFromString(l_jJ.value(toms::field::g_pszKind, std::string("side")));
    l_oD.m_strGiver = l_jJ.value(toms::field::g_pszGiver, std::string());
    l_oD.m_jPrerequisites = l_jJ.contains(toms::field::g_pszPrerequisites) ? l_jJ[toms::field::g_pszPrerequisites] : nlohmann::json();
    if (l_jJ.contains(toms::field::g_pszObjective) && l_jJ[toms::field::g_pszObjective].is_object()) {
        auto& l_jO = l_jJ[toms::field::g_pszObjective];
        l_oD.m_oObjective.m_strType = l_jO.value(toms::field::g_pszType, std::string());
        l_oD.m_oObjective.m_strTargetId = l_jO.value(toms::field::g_pszTargetId, std::string());
        l_oD.m_oObjective.m_iCount = l_jO.value(toms::field::g_pszCount, 1);
    }
    l_oD.m_iRewardExp = l_jJ.value(toms::field::g_pszRewardExp, 0);
    l_oD.m_iRewardGold = l_jJ.value(toms::field::g_pszRewardGold, 0);
    l_oD.m_strRewardItemId = l_jJ.value(toms::field::g_pszRewardItemId, std::string());
    l_oD.m_strStartOnFloor = l_jJ.value(toms::field::g_pszStartOnFloor, std::string());
    l_oD.m_bAutoClaim = l_jJ.value(toms::field::g_pszAutoClaim, false);
    return l_oD;
}

nlohmann::json f_ToJson(const sMissionTracker& l_oT) {
    nlohmann::json l_jJ;
    l_jJ[toms::field::g_pszMissionId] = l_oT.m_strMissionId;
    l_jJ[toms::field::g_pszState] = f_ToString(l_oT.m_eState);
    l_jJ[toms::field::g_pszProgress] = l_oT.m_iProgress;
    l_jJ[toms::field::g_pszLastResetDate] = l_oT.m_strLastResetDate;
    return l_jJ;
}

sMissionTracker f_MissionTrackerFromJson(const nlohmann::json& l_jJ) {
    sMissionTracker l_oT;
    if (!l_jJ.is_object()) return l_oT;
    l_oT.m_strMissionId = l_jJ.value(toms::field::g_pszMissionId, std::string());
    l_oT.m_eState = f_MissionStateFromString(l_jJ.value(toms::field::g_pszState, std::string(toms::mission::g_pszLocked)));
    l_oT.m_iProgress = l_jJ.value(toms::field::g_pszProgress, 0);
    l_oT.m_strLastResetDate = l_jJ.value(toms::field::g_pszLastResetDate, std::string());
    return l_oT;
}

void f_RollDailyReset(sMissionTracker& l_oTracker, const sMissionDefinition& l_oDef, const std::string& l_strToday) {
    if (l_oDef.m_eKind != eMissionKind::Daily) return;           // side/once missions never reset
    if (l_oTracker.m_strLastResetDate == l_strToday) return;             // already rolled for today
    l_oTracker.m_iProgress = 0;
    l_oTracker.m_eState = eMissionState::Available;
    l_oTracker.m_strLastResetDate = l_strToday;
}

void f_ApplyProgressEvent(sMissionTracker& l_oTracker, const sMissionDefinition& l_oDef,
                         const std::string& l_strEventType, const std::string& l_strTargetId) {
    if (l_oTracker.m_eState != eMissionState::Active) return;      // only active missions gain progress
    if (l_oDef.m_oObjective.m_strType != l_strEventType) return;
    if (l_oDef.m_oObjective.m_strTargetId != l_strTargetId) return;
    if (l_oTracker.m_iProgress >= l_oDef.m_oObjective.m_iCount) return;    // already capped
    l_oTracker.m_iProgress++;
    if (l_oTracker.m_iProgress >= l_oDef.m_oObjective.m_iCount) l_oTracker.m_eState = eMissionState::Completed;
}

} // namespace toms
