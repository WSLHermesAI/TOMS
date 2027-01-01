// save_parts.cpp -- see save_parts.h.
#include "save_parts.h"

#include "field_keys.h"
#include "game_names.h"
#include "save_names.h"

#include <algorithm>
#include <cstring>
#include <utility>
#include <vector>

namespace toms {

namespace {

// Whose file a field of the run goes into. What is not here (or split by tower below) goes into the
// shared file, so no field is ever left out.
struct sRoute { const char* m_pszField; const char* m_pszFile; };
constexpr sRoute g_arrRoutes[] = {
    {field::g_pszPlayer, save_file::g_pszHero},         {field::g_pszSkillPoints, save_file::g_pszHero},
    {field::g_pszSkillsOwned, save_file::g_pszHero},    {field::g_pszSuperMax, save_file::g_pszHero},
    {field::g_pszShards, save_file::g_pszHero},         {field::g_pszDeathsTotal, save_file::g_pszHero},
    {field::g_pszDeathsNonBoss, save_file::g_pszHero},  {field::g_pszFloor, save_file::g_pszHero},
    {field::g_pszCurrentStageId, save_file::g_pszHero}, {field::g_pszSchemaVersion, save_file::g_pszHero},
};

const char* f_FileOf(const std::string& l_strField) {
    for (const sRoute& l_oR : g_arrRoutes) if (l_strField == l_oR.m_pszField) return l_oR.m_pszFile;
    return save_file::g_pszShared;
}

bool f_ByFloor(const std::string& l_strField) {   // {floor or floor's thing: ...}
    return l_strField == field::g_pszEntityStatus || l_strField == field::g_pszFogSeen || l_strField == field::g_pszWalked;
}

bool f_ByName(const std::string& l_strField) {    // {a name the story gave: ...}
    return l_strField == field::g_pszFlags || l_strField == field::g_pszVars || l_strField == field::g_pszChoices ||
           l_strField == field::g_pszCounters || l_strField == field::g_pszSideStories;
}

bool f_IsEventList(const std::string& l_strField) { return l_strField == field::g_pszEventsStarted || l_strField == field::g_pszEventsFinished; }

bool f_IsTown(const std::string& l_strKey) { return l_strKey.rfind(key_prefix::g_pszTownData, 0) == 0; }

// One field of a category into the whole: objects and lists of several categories join
void f_Merge(nlohmann::json& l_jTo, const nlohmann::json& l_jPart) {
    if (!l_jPart.is_object()) return;
    for (const auto& [l_strK, l_jV] : l_jPart.items()) {
        const auto l_it = l_jTo.find(l_strK);
        if (l_it != l_jTo.end() && l_it->is_object() && l_jV.is_object()) l_it->update(l_jV);
        else if (l_it != l_jTo.end() && l_it->is_array() && l_jV.is_array()) l_it->insert(l_it->end(), l_jV.begin(), l_jV.end());
        else l_jTo[l_strK] = l_jV;
    }
}

// The event lists of all the towers as one, in the order it happened (the event log shows the newest first)
void f_JoinEventLists(const tSaveParts& l_mapParts, nlohmann::json& l_jRun) {
    for (const char* l_pszList : {field::g_pszEventsStarted, field::g_pszEventsFinished}) {
        std::vector<std::pair<size_t, nlohmann::json>> l_vAll;
        for (const auto& [l_strName, l_jPart] : l_mapParts) {
            if (!l_jPart.is_object() || !l_jPart.contains(l_pszList) || !l_jPart[l_pszList].is_array()) continue;
            const nlohmann::json l_jNone = nlohmann::json::array();
            const nlohmann::json& l_jOrder = l_jPart.contains(field::g_pszListOrder) ? l_jPart[field::g_pszListOrder] : l_jNone;
            const nlohmann::json& l_jAt = l_jOrder.is_object() && l_jOrder.contains(l_pszList) ? l_jOrder[l_pszList] : l_jNone;
            const nlohmann::json& l_jList = l_jPart[l_pszList];
            for (size_t l_nI = 0; l_nI < l_jList.size(); l_nI++)
                l_vAll.emplace_back(l_nI < l_jAt.size() && l_jAt[l_nI].is_number_unsigned() ? l_jAt[l_nI].get<size_t>() : l_nI, l_jList[l_nI]);
        }
        if (l_vAll.empty()) continue;
        std::stable_sort(l_vAll.begin(), l_vAll.end(), [](const auto& l_oA, const auto& l_oB) { return l_oA.first < l_oB.first; });
        nlohmann::json& l_jTo = l_jRun[l_pszList] = nlohmann::json::array();
        for (auto& l_oOne : l_vAll) l_jTo.push_back(std::move(l_oOne.second));
    }
    l_jRun.erase(field::g_pszListOrder);
}

}  // namespace

tSaveParts f_SplitSave(const nlohmann::json& l_jMeta, const nlohmann::json& l_jRun, const sTowerOf& l_oTowerOf) {
    tSaveParts l_mapOut;
    l_mapOut[save_file::g_pszMeta] = l_jMeta;
    const auto l_fnFile = [&](const char* l_pszFile, const tTowerOf& l_fnTower, const std::string& l_strId) -> nlohmann::json& {
        const std::string l_strTower = l_fnTower ? l_fnTower(l_strId) : std::string();
        return l_mapOut[l_pszFile + (l_strTower.empty() ? std::string(tower_id::g_pszFirst) : l_strTower)];
    };
    const auto l_fnStage = [&](const std::string& l_strKey) -> nlohmann::json& {   // "F03", "F03#o12", "F03|4,5"
        return l_fnFile(save_file::g_pszStage, l_oTowerOf.m_fnFloor, l_strKey.substr(0, l_strKey.find_first_of("#|")));
    };
    const auto l_fnEvent = [&](const std::string& l_strId) -> nlohmann::json& { return l_fnFile(save_file::g_pszEvent, l_oTowerOf.m_fnEvent, l_strId); };
    const auto l_fnNamed = [&](const std::string& l_strName) -> nlohmann::json& {   // "event_<id>" goes with its event
        const size_t l_nEvent = std::strlen(key_prefix::g_pszEvent);
        if (l_strName.compare(0, l_nEvent, key_prefix::g_pszEvent) == 0) return l_fnEvent(l_strName.substr(l_nEvent));
        return l_fnFile(save_file::g_pszEvent, l_oTowerOf.m_fnData, l_strName);
    };
    const std::string l_strTown = std::string(save_file::g_pszTown) + tower_id::g_pszFirst;   // one town so far (docs/gameplay/55 §2)
    if (!l_jRun.is_object()) return l_mapOut;
    for (const auto& [l_strK, l_jV] : l_jRun.items()) {
        if (f_ByFloor(l_strK) && l_jV.is_object()) {
            for (const auto& [l_strId, l_jOne] : l_jV.items()) l_fnStage(l_strId)[l_strK][l_strId] = l_jOne;
        } else if (l_strK == field::g_pszClearedFloors && l_jV.is_array()) {
            for (const auto& l_jOne : l_jV) l_fnStage(l_jOne.is_string() ? l_jOne.get<std::string>() : std::string())[l_strK].push_back(l_jOne);
        } else if (l_strK == field::g_pszDungeon) {
            l_mapOut[std::string(save_file::g_pszStage) + tower_id::g_pszDungeon][l_strK] = l_jV;
        } else if (f_ByName(l_strK) && l_jV.is_object()) {
            for (const auto& [l_strId, l_jOne] : l_jV.items()) (f_IsTown(l_strId) ? l_mapOut[l_strTown] : l_fnNamed(l_strId))[l_strK][l_strId] = l_jOne;
        } else if (l_strK == field::g_pszEventCounts && l_jV.is_object()) {
            for (const auto& [l_strId, l_jOne] : l_jV.items()) l_fnEvent(l_strId)[l_strK][l_strId] = l_jOne;
        } else if (f_IsEventList(l_strK) && l_jV.is_array()) {   // with its place in the whole list: an event of one tower changes no other tower's file
            for (size_t l_nI = 0; l_nI < l_jV.size(); l_nI++) {
                nlohmann::json& l_jFile = l_fnEvent(l_jV[l_nI].is_string() ? l_jV[l_nI].get<std::string>() : std::string());
                l_jFile[l_strK].push_back(l_jV[l_nI]);
                l_jFile[field::g_pszListOrder][l_strK].push_back(l_nI);
            }
        } else {
            l_mapOut[f_FileOf(l_strK)][l_strK] = l_jV;
        }
    }
    return l_mapOut;
}

void f_JoinSave(const tSaveParts& l_mapParts, nlohmann::json& l_jMeta, nlohmann::json& l_jRun) {
    l_jMeta = nlohmann::json::object();
    l_jRun = nlohmann::json::object();
    for (const auto& [l_strName, l_jPart] : l_mapParts) {
        if (l_strName == save_file::g_pszMeta) { if (l_jPart.is_object()) l_jMeta = l_jPart; }
        else f_Merge(l_jRun, l_jPart);
    }
    f_JoinEventLists(l_mapParts, l_jRun);
}

}  // namespace toms
