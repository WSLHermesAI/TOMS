// event_store.cpp -- see event_store.h.
#include "event_store.h"

#include <algorithm>
#include <filesystem>

namespace fs = std::filesystem;

namespace stage {

const char* const g_arrEventWords[3] = {"title", "desc", "text"};

bool sEventStore::f_Read(const std::string& l_strTomsRoot, std::string& l_strErr) {
    m_jFolders = Json::array();
    m_jGroups = Json::array();
    m_jStories = Json::array();
    m_vEvents.clear();
    Json l_jCat;
    if (!f_ReadJson(l_strTomsRoot + "/assets/data/events/categories.json", l_jCat, nullptr, &l_strErr)) return false;
    if (l_jCat.contains("folders") && l_jCat["folders"].is_array()) m_jFolders = l_jCat["folders"];
    if (l_jCat.contains("groups") && l_jCat["groups"].is_array()) m_jGroups = l_jCat["groups"];
    for (const Json& l_jG : m_jGroups)
        if (l_jG.is_object() && l_jG.value("id", std::string()) == "story" && l_jG.contains("categories") && l_jG["categories"].is_array()) m_jStories = l_jG["categories"];
    for (const Json& l_jF : m_jFolders) {
        const std::string l_strFolder = l_jF.is_object() ? l_jF.value("id", std::string()) : std::string();
        if (l_strFolder.empty()) continue;
        std::vector<std::string> l_vNames;
        std::error_code l_oEc;
        for (const auto& l_oE : fs::directory_iterator(fs::u8path(l_strTomsRoot + "/assets/data/events/" + l_strFolder), l_oEc))
            if (l_oE.is_regular_file(l_oEc) && l_oE.path().extension() == ".json") l_vNames.push_back(l_oE.path().filename().u8string());
        std::sort(l_vNames.begin(), l_vNames.end());
        for (const std::string& l_strName : l_vNames) {
            sStoredEvent l_oE;
            l_oE.m_strFolder = l_strFolder;
            l_oE.m_strPath = "assets/data/events/" + l_strFolder + "/" + l_strName;
            if (!f_ReadJson(l_strTomsRoot + "/" + l_oE.m_strPath, l_oE.m_jFile, nullptr, &l_strErr)) return false;
            if (!l_oE.m_jFile.is_object() || !l_oE.m_jFile.contains("eventId") || !l_oE.m_jFile["eventId"].is_string()) continue;
            m_vEvents.push_back(std::move(l_oE));
        }
    }
    return true;
}

std::string f_EventPath(const std::string& l_strFolder, const std::string& l_strId) { return "assets/data/events/" + l_strFolder + "/" + l_strId + ".json"; }

std::string f_EventWordKey(const Json& l_jFile, const char* l_pszField) {
    auto l_itV = l_jFile.find(l_pszField);
    if (l_itV != l_jFile.end() && l_itV->is_string()) return l_itV->get<std::string>();
    return l_jFile.value("eventId", std::string()) + "." + l_pszField;
}

Json f_EventWords(const Json& l_jFile, const char* l_pszField) {
    auto l_itV = l_jFile.find(l_pszField);
    return l_itV != l_jFile.end() && l_itV->is_object() ? *l_itV : Json();
}

}  // namespace stage
