// event_files.cpp -- see event_files.h.
#include "event_files.h"

#include "field_keys.h"
#include "vfs.h"

#include <algorithm>

namespace toms {

namespace {

constexpr const char g_pszJsonEnd[] = ".json";
constexpr size_t g_nJsonEnd = sizeof(g_pszJsonEnd) - 1;

nlohmann::json f_ReadFile(const std::string& l_strPath) {
    std::string l_strText;
    if (!f_VfsReadAll(l_strPath, l_strText)) return nlohmann::json();
    nlohmann::json l_jJ = nlohmann::json::parse(l_strText, nullptr, false);
    return l_jJ.is_discarded() ? nlohmann::json() : l_jJ;
}

int f_Whole(const nlohmann::json& l_jJ, const char* l_pszKey) {
    auto l_itV = l_jJ.find(l_pszKey);
    return l_itV != l_jJ.end() && l_itV->is_number_integer() ? l_itV->get<int>() : 0;
}

}  // namespace

sEventPickup f_EventPickup(const nlohmann::json& l_jRec) {
    sEventPickup l_oP;
    if (!l_jRec.is_object()) return l_oP;
    auto l_itP = l_jRec.find(toms::field::g_pszPickup);
    if (l_itP == l_jRec.end() || !l_itP->is_object()) return l_oP;
    l_oP.m_iHp = f_Whole(*l_itP, toms::field::g_pszHp);
    l_oP.m_iGold = f_Whole(*l_itP, toms::field::g_pszGold);
    auto l_itS = l_itP->find(toms::field::g_pszShard);
    l_oP.m_bShard = l_itS != l_itP->end() && l_itS->is_boolean() && l_itS->get<bool>();
    return l_oP;
}

bool cEventFiles::f_Load(const std::string& l_strDir, const std::string& l_strFoldersFile) {
    *this = cEventFiles();
    const nlohmann::json l_jCat = f_ReadFile(l_strFoldersFile);
    if (!l_jCat.is_object() || !l_jCat.contains(toms::field::g_pszFolders) || !l_jCat[toms::field::g_pszFolders].is_array()) {
        m_vProblems.push_back(l_strFoldersFile + ": no list of folders");
        return false;
    }
    for (const nlohmann::json& l_jF : l_jCat[toms::field::g_pszFolders]) {
        const std::string l_strFolder = l_jF.is_object() ? l_jF.value(toms::field::g_pszId, std::string()) : std::string();
        if (l_strFolder.empty()) continue;
        m_vFolders.push_back(l_strFolder);
        std::vector<std::string> l_vNames = f_VfsListDir(l_strDir + "/" + l_strFolder);
        std::sort(l_vNames.begin(), l_vNames.end());
        for (const std::string& l_strName : l_vNames)
            if (l_strName.size() > g_nJsonEnd && l_strName.compare(l_strName.size() - g_nJsonEnd, g_nJsonEnd, g_pszJsonEnd) == 0)
                f_AddFile(l_strDir + "/" + l_strFolder + "/" + l_strName, l_strFolder, l_strName);
    }
    return !m_vAll.empty();
}

void cEventFiles::f_AddFile(const std::string& l_strPath, const std::string& l_strFolder, const std::string& l_strName) {
    sEventFile l_oE;
    l_oE.m_strFolder = l_strFolder;
    l_oE.m_jRec = f_ReadFile(l_strPath);
    auto l_itId = l_oE.m_jRec.is_object() ? l_oE.m_jRec.find(toms::field::g_pszEventId) : l_oE.m_jRec.end();
    if (!l_oE.m_jRec.is_object() || l_itId == l_oE.m_jRec.end() || !l_itId->is_string()) { m_vProblems.push_back(l_strPath + ": not an event"); return; }
    l_oE.m_strId = l_itId->get<std::string>();
    if (l_oE.m_strId + g_pszJsonEnd != l_strName) { m_vProblems.push_back(l_strPath + ": its eventId is " + l_oE.m_strId + ", not the file's name"); return; }
    if (m_mapIndex.count(l_oE.m_strId)) { m_vProblems.push_back(l_strPath + ": a second " + l_oE.m_strId); return; }
    for (const char* l_pszField : {toms::field::g_pszTitle, toms::field::g_pszDesc, toms::field::g_pszText}) {
        const std::string l_strKey = l_oE.m_strId + "." + l_pszField;
        auto l_itW = l_oE.m_jRec.find(l_pszField);
        if (l_itW != l_oE.m_jRec.end() && l_itW->is_string()) continue;   // a shared line of text.json
        if (l_itW != l_oE.m_jRec.end() && l_itW->is_object()) m_mapWords[l_strKey] = *l_itW;
        l_oE.m_jRec[l_pszField] = l_strKey;
    }
    m_mapIndex[l_oE.m_strId] = m_vAll.size();
    m_vAll.push_back(std::move(l_oE));
}

const sEventFile* cEventFiles::f_Find(const std::string& l_strId) const {
    auto l_itI = m_mapIndex.find(l_strId);
    return l_itI == m_mapIndex.end() ? nullptr : &m_vAll[l_itI->second];
}

nlohmann::json cEventFiles::f_Records() const {
    nlohmann::json l_jOut = nlohmann::json::array();
    for (const sEventFile& l_oE : m_vAll) l_jOut.push_back(l_oE.m_jRec);
    return l_jOut;
}

}  // namespace toms
