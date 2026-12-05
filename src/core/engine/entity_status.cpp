#include "entity_status.h"

namespace toms {

const char* f_ToString(eEntityStatus l_eS) {
    switch (l_eS) {
        case eEntityStatus::Untouched: return "Untouched";
        case eEntityStatus::Engaged:   return "Engaged";
        case eEntityStatus::Defeated:  return "Defeated";
        case eEntityStatus::Collected: return "Collected";
        case eEntityStatus::Opened:    return "Opened";
        case eEntityStatus::Hidden:    return "Hidden";
    }
    return "Untouched";
}

eEntityStatus f_FromString(const std::string& l_strS) {
    if (l_strS == "Engaged")   return eEntityStatus::Engaged;
    if (l_strS == "Defeated")  return eEntityStatus::Defeated;
    if (l_strS == "Collected") return eEntityStatus::Collected;
    if (l_strS == "Opened")    return eEntityStatus::Opened;
    if (l_strS == "Hidden")    return eEntityStatus::Hidden;
    return eEntityStatus::Untouched;
}

std::string f_EntityStatusKey(const std::string& l_strStageId, int l_iX, int l_iY) {
    return l_strStageId + "|" + std::to_string(l_iX) + "," + std::to_string(l_iY);
}

std::string f_EntityStatusKey(const std::string& l_strStageId, int l_iX, int l_iY, const std::string& l_strUid) {
    return l_strUid.empty() ? f_EntityStatusKey(l_strStageId, l_iX, l_iY) : l_strStageId + "#" + l_strUid;
}

eEntityStatus f_GetEntityStatus(const std::map<std::string, std::string>& l_mapStatusMap, const std::string& l_strKey) {
    auto l_itIt = l_mapStatusMap.find(l_strKey);
    return l_itIt == l_mapStatusMap.end() ? eEntityStatus::Untouched : f_FromString(l_itIt->second);
}

void f_SetEntityStatus(std::map<std::string, std::string>& l_mapStatusMap, const std::string& l_strKey, eEntityStatus l_eS) {
    l_mapStatusMap[l_strKey] = f_ToString(l_eS);
}

} // namespace toms
