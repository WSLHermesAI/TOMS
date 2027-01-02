// cloud_pack.cpp -- see cloud_pack.h.
#include "cloud_pack.h"

#include "field_keys.h"
#include "md5.h"
#include "names/cloud_names.h"
#include "save_names.h"

namespace toms {

std::string f_PrintOf(const sStoredSave& l_oSave) {
    const nlohmann::json l_jAll = nlohmann::json::array({l_oSave.m_mapParts, l_oSave.m_jIndex.value(field::g_pszPlayTimeSec, 0)});
    return f_Md5Hex(l_jAll.dump());
}

std::string f_PackSave(const sStoredSave& l_oSave) {
    nlohmann::json l_jPack;
    l_jPack[field::g_pszSaveVersion] = l_oSave.m_jIndex.value(field::g_pszSaveVersion, 0);
    nlohmann::json& l_jHead = l_jPack[field::g_pszCloudHeader] = nlohmann::json::object();
    for (const char* l_pszField : {field::g_pszSavedAt, field::g_pszPlayTimeSec, field::g_pszStageName})
        if (l_oSave.m_jIndex.contains(l_pszField)) l_jHead[l_pszField] = l_oSave.m_jIndex[l_pszField];
    l_jPack[field::g_pszCloudParts] = l_oSave.m_mapParts;
    return l_jPack.dump();
}

bool f_UnpackSave(const std::string& l_strText, sStoredSave& l_oOut) {
    l_oOut = sStoredSave{};
    const nlohmann::json l_jPack = nlohmann::json::parse(l_strText, nullptr, false);
    if (!l_jPack.is_object()) return false;
    const auto l_itV = l_jPack.find(field::g_pszSaveVersion), l_itH = l_jPack.find(field::g_pszCloudHeader), l_itP = l_jPack.find(field::g_pszCloudParts);
    if (l_itV == l_jPack.end() || !l_itV->is_number_integer() || l_itV->get<int>() != g_iSlotSaveVersion) return false;
    if (l_itH == l_jPack.end() || !l_itH->is_object() || l_itP == l_jPack.end() || !l_itP->is_object() || !l_itP->contains(save_file::g_pszHero)) return false;
    for (const auto& [l_strName, l_jPart] : l_itP->items()) {   // (a part's name becomes a file's: only the game's own)
        if (l_strName.rfind(save_file::g_pszStart, 0) != 0 || l_strName.find_first_of("/\\.:") != std::string::npos) return false;
        l_oOut.m_mapParts[l_strName] = l_jPart;
    }
    l_oOut.m_jIndex = *l_itH;
    l_oOut.m_jIndex[field::g_pszSaveVersion] = g_iSlotSaveVersion;
    l_oOut.m_bFound = true;
    return true;
}

eCloudStep f_CloudStep(const std::string& l_strHere, const std::string& l_strCloud, const std::string& l_strBase) {
    if (l_strHere == l_strCloud) return eCloudStep::Nothing;
    if (l_strCloud.empty()) return eCloudStep::Upload;
    if (l_strHere.empty()) return l_strCloud == l_strBase ? eCloudStep::Nothing : eCloudStep::Download;   // (the same: deleted here by the player, it does not come back)
    if (l_strCloud == l_strBase) return eCloudStep::Upload;     // only this device went on
    if (l_strHere == l_strBase) return eCloudStep::Download;    // only the other one did
    return eCloudStep::Ask;
}

}  // namespace toms
