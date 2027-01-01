// save_store.cpp -- see save_store.h.
#include "save_store.h"

#include "field_keys.h"
#include "save_names.h"
#include "save_system.h"   // f_ReadJsonFileSafe

#include <cstdio>
#include <filesystem>
#include <set>
#include <system_error>
#include <vector>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

namespace toms {

namespace {

namespace fs = std::filesystem;

std::string f_PathOf(const std::string& l_strFolder, const std::string& l_strName, const char* l_pszEnd) { return l_strFolder + "/" + l_strName + l_pszEnd; }
bool f_Exists(const std::string& l_strPath) { std::error_code l_oEc; return fs::exists(l_strPath, l_oEc); }
nlohmann::json f_ReadIfThere(const std::string& l_strPath) { return f_Exists(l_strPath) ? f_ReadJsonFileSafe(l_strPath) : nlohmann::json(); }

int f_IntOf(const nlohmann::json& l_jJ, const char* l_pszField) {   // 0: not there, or not a number (a damaged file)
    if (!l_jJ.is_object()) return 0;
    const auto l_it = l_jJ.find(l_pszField);
    return l_it != l_jJ.end() && l_it->is_number_integer() ? l_it->get<int>() : 0;
}
int f_SaveOf(const nlohmann::json& l_jJ) { return f_IntOf(l_jJ, field::g_pszSave); }

bool f_IsIndex(const nlohmann::json& l_jJ) {
    return f_SaveOf(l_jJ) > 0 && f_IntOf(l_jJ, field::g_pszSaveVersion) > 0 && l_jJ.contains(field::g_pszSaveFiles) && l_jJ[field::g_pszSaveFiles].is_object();
}
int f_NumberOf(const nlohmann::json& l_jIndex, const std::string& l_strName) {   // 0: the index does not name this file
    return f_IsIndex(l_jIndex) ? f_IntOf(l_jIndex[field::g_pszSaveFiles], l_strName.c_str()) : 0;
}

bool f_Rename(const std::string& l_strFrom, const std::string& l_strTo) {   // replaces l_strTo in one step
    std::error_code l_oEc;
    fs::rename(l_strFrom, l_strTo, l_oEc);
    if (l_oEc) fprintf(stderr, "[save_store] rename %s -> %s failed: %s\n", l_strFrom.c_str(), l_strTo.c_str(), l_oEc.message().c_str());
    return !l_oEc;
}

// Written, flushed to the disk itself (a rename may reach it before the data does), and read back
bool f_WriteChecked(const std::string& l_strPath, const nlohmann::json& l_jJ) {
    const std::string l_strText = l_jJ.dump(2);
    FILE* l_pF = std::fopen(l_strPath.c_str(), "wb");
    if (!l_pF) { fprintf(stderr, "[save_store] cannot open %s for write\n", l_strPath.c_str()); return false; }
    bool l_bOk = std::fwrite(l_strText.data(), 1, l_strText.size(), l_pF) == l_strText.size() && std::fflush(l_pF) == 0;
#ifdef _WIN32
    l_bOk = l_bOk && _commit(_fileno(l_pF)) == 0;
#elif !defined(__EMSCRIPTEN__)   // (the web: the file is in memory; IndexedDB gets it after the save, save_slots.cpp f_FlushSaveDir)
    l_bOk = l_bOk && fsync(fileno(l_pF)) == 0;
#endif
    l_bOk = std::fclose(l_pF) == 0 && l_bOk;
    l_bOk = l_bOk && f_ReadJsonFileSafe(l_strPath) == l_jJ;
    if (!l_bOk) fprintf(stderr, "[save_store] write failed for %s\n", l_strPath.c_str());
    return l_bOk;
}

// What a file holds under the number the index names: the file itself, or its backup when a save was cut off
nlohmann::json f_ReadNamed(const std::string& l_strFolder, const std::string& l_strName, int l_iNamed) {
    for (const char* l_pszEnd : {save_file::g_pszExt, save_file::g_pszBackup}) {
        nlohmann::json l_jJ = f_ReadIfThere(f_PathOf(l_strFolder, l_strName, l_pszEnd));
        if (l_iNamed > 0 && f_SaveOf(l_jJ) == l_iNamed && l_jJ.contains(field::g_pszSaveData)) return l_jJ[field::g_pszSaveData];
    }
    return {};
}

// Every category of an index; false: one is missing or damaged
bool f_ReadParts(const std::string& l_strFolder, const nlohmann::json& l_jIndex, tSaveParts& l_mapOut) {
    l_mapOut.clear();
    bool l_bAll = true;
    for (const auto& [l_strName, l_jNumber] : l_jIndex[field::g_pszSaveFiles].items()) {
        nlohmann::json l_jD = f_ReadNamed(l_strFolder, l_strName, f_NumberOf(l_jIndex, l_strName));
        if (l_jD.is_null()) l_bAll = false;
        else l_mapOut[l_strName] = std::move(l_jD);
    }
    return l_bAll;
}

// The game's own files of a slot ("Slot*.json"): the rest of a folder is never touched
std::vector<fs::path> f_OwnFiles(const std::string& l_strFolder) {
    std::vector<fs::path> l_vOut;
    std::error_code l_oEc;
    for (fs::directory_iterator l_it(l_strFolder, l_oEc), l_itEnd; !l_oEc && l_it != l_itEnd; l_it.increment(l_oEc)) {
        const std::string l_strFile = l_it->path().filename().string();
        if (l_strFile.rfind(save_file::g_pszStart, 0) == 0 && l_it->path().extension() == save_file::g_pszExt) l_vOut.push_back(l_it->path());
    }
    return l_vOut;
}

}  // namespace

sStoredSave f_ReadSaveFolder(const std::string& l_strFolder) {
    sStoredSave l_oS;
    const nlohmann::json l_jNow = f_ReadIfThere(f_PathOf(l_strFolder, save_file::g_pszIndex, save_file::g_pszExt));
    const nlohmann::json l_jBefore = f_ReadIfThere(f_PathOf(l_strFolder, save_file::g_pszIndex, save_file::g_pszBackup));
    const bool l_bNow = f_IsIndex(l_jNow), l_bBefore = f_IsIndex(l_jBefore);
    if (!l_bNow && !l_bBefore) { l_oS.m_bDamaged = !f_OwnFiles(l_strFolder).empty(); return l_oS; }
    // the last save; else, when it is damaged, the one before; else the last one with the parts that still read
    if (l_bNow && f_ReadParts(l_strFolder, l_jNow, l_oS.m_mapParts)) l_oS.m_jIndex = l_jNow;
    else if (l_bBefore && f_ReadParts(l_strFolder, l_jBefore, l_oS.m_mapParts)) {
        l_oS.m_jIndex = l_jBefore;
        l_oS.m_bFromBackup = f_Exists(f_PathOf(l_strFolder, save_file::g_pszIndex, save_file::g_pszExt));   // (not there: a save cut off between its two renames)
    } else {
        l_oS.m_jIndex = l_bNow ? l_jNow : l_jBefore;
        l_oS.m_bFromBackup = true;
        f_ReadParts(l_strFolder, l_oS.m_jIndex, l_oS.m_mapParts);
        for (const auto& [l_strName, l_jNumber] : l_oS.m_jIndex[field::g_pszSaveFiles].items())
            for (const char* l_pszEnd : {save_file::g_pszExt, save_file::g_pszBackup}) {   // any version of it
                if (l_oS.m_mapParts.count(l_strName)) break;
                nlohmann::json l_jJ = f_ReadIfThere(f_PathOf(l_strFolder, l_strName, l_pszEnd));
                if (f_SaveOf(l_jJ) > 0 && l_jJ.contains(field::g_pszSaveData)) l_oS.m_mapParts[l_strName] = l_jJ[field::g_pszSaveData];
            }
    }
    const int l_iVersion = f_IntOf(l_oS.m_jIndex, field::g_pszSaveVersion);
    l_oS.m_bNewer = l_iVersion > g_iSlotSaveVersion;
    l_oS.m_bOld = l_iVersion < g_iSlotSaveVersion;
    l_oS.m_bFound = !l_oS.m_bOld && l_oS.m_mapParts.count(save_file::g_pszHero) > 0;   // no hero, no save
    l_oS.m_bDamaged = !l_oS.m_bFound && !l_oS.m_bOld;
    return l_oS;
}

bool f_SaveFolderIsNewer(const std::string& l_strFolder) {
    for (const char* l_pszEnd : {save_file::g_pszExt, save_file::g_pszBackup}) {
        const nlohmann::json l_jIndex = f_ReadIfThere(f_PathOf(l_strFolder, save_file::g_pszIndex, l_pszEnd));
        if (f_IsIndex(l_jIndex)) return f_IntOf(l_jIndex, field::g_pszSaveVersion) > g_iSlotSaveVersion;
    }
    return false;
}

bool f_DeleteSaveFolder(const std::string& l_strFolder) {
    std::error_code l_oEc;
    bool l_bOk = true;
    const auto l_fnRemove = [&](const fs::path& l_oP) { fs::remove(l_oP, l_oEc); if (l_oEc) l_bOk = false; };
    l_fnRemove(f_PathOf(l_strFolder, save_file::g_pszIndex, save_file::g_pszBackup));   // (the backup first: it must not come back alone)
    l_fnRemove(f_PathOf(l_strFolder, save_file::g_pszIndex, save_file::g_pszExt));
    for (const fs::path& l_oP : f_OwnFiles(l_strFolder)) l_fnRemove(l_oP);
    fs::remove(l_strFolder, l_oEc);   // only when empty: a file somebody else put there stays, and its folder
    return l_bOk;
}

// Step 2 for one file: its tmp into place, the one there to the backup when the index names it
bool cSaveStore::f_Place(const std::string& l_strFolder, const std::string& l_strName, int l_iNamed) {
    const std::string l_strPath = f_PathOf(l_strFolder, l_strName, save_file::g_pszExt);
    if (l_iNamed > 0 && f_SaveOf(f_ReadIfThere(l_strPath)) == l_iNamed) {
        if (f_Cut() || !f_Rename(l_strPath, f_PathOf(l_strFolder, l_strName, save_file::g_pszBackup))) return false;
    }
    return !f_Cut() && f_Rename(f_PathOf(l_strFolder, l_strName, save_file::g_pszTmp), l_strPath);
}

bool cSaveStore::f_Write(const std::string& l_strFolder, const nlohmann::json& l_jHeader, const tSaveParts& l_mapParts) {
    m_nWritten = 0;
    std::error_code l_oEc;
    fs::create_directories(l_strFolder, l_oEc);
    nlohmann::json l_jOld = f_ReadIfThere(f_PathOf(l_strFolder, save_file::g_pszIndex, save_file::g_pszExt));
    const bool l_bIndexGood = f_IsIndex(l_jOld);
    if (!l_bIndexGood) l_jOld = f_ReadIfThere(f_PathOf(l_strFolder, save_file::g_pszIndex, save_file::g_pszBackup));
    const int l_iOld = f_IsIndex(l_jOld) ? f_SaveOf(l_jOld) : 0;
    if (m_strFolder != l_strFolder || m_iSave != l_iOld) m_mapKept.clear();   // another folder, or not what this object wrote last
    m_strFolder.clear();   // until this save is whole

    const int l_iSave = l_iOld + 1;
    nlohmann::json l_jIndex = l_jHeader;
    l_jIndex[field::g_pszSaveVersion] = g_iSlotSaveVersion;
    l_jIndex[field::g_pszSave] = l_iSave;
    nlohmann::json& l_jFiles = l_jIndex[field::g_pszSaveFiles] = nlohmann::json::object();
    std::vector<std::string> l_vChanged;
    for (const auto& [l_strName, l_jData] : l_mapParts) {
        const int l_iNamed = f_NumberOf(l_jOld, l_strName);
        const auto l_itKept = m_mapKept.find(l_strName);
        const bool l_bSame = l_iNamed > 0 && (l_itKept != m_mapKept.end() ? l_itKept->second == l_jData : f_ReadNamed(l_strFolder, l_strName, l_iNamed) == l_jData);
        l_jFiles[l_strName] = l_bSame ? l_iNamed : l_iSave;
        if (!l_bSame) l_vChanged.push_back(l_strName);
    }
    // 1. all the new files, beside the old ones
    for (const std::string& l_strName : l_vChanged) {
        const nlohmann::json l_jFile = {{field::g_pszSave, l_iSave}, {field::g_pszSaveData, l_mapParts.at(l_strName)}};
        if (f_Cut() || !f_WriteChecked(f_PathOf(l_strFolder, l_strName, save_file::g_pszTmp), l_jFile)) return false;
    }
    if (f_Cut() || !f_WriteChecked(f_PathOf(l_strFolder, save_file::g_pszIndex, save_file::g_pszTmp), l_jIndex)) return false;
    // 2. into place, 3. the index last
    for (const std::string& l_strName : l_vChanged) if (!f_Place(l_strFolder, l_strName, f_NumberOf(l_jOld, l_strName))) return false;
    if (!f_Place(l_strFolder, save_file::g_pszIndex, l_bIndexGood ? l_iOld : 0)) return false;
    m_nWritten = (int)l_vChanged.size();
    m_strFolder = l_strFolder;
    m_iSave = l_iSave;
    m_mapKept = l_mapParts;

    // what neither this save nor the one before names (another run's, or left by a power cut)
    std::set<std::string> l_setNamed{save_file::g_pszIndex};
    for (const nlohmann::json* l_pJ : {&l_jIndex, &l_jOld})
        if (f_IsIndex(*l_pJ)) for (const auto& [l_strName, l_jNumber] : (*l_pJ)[field::g_pszSaveFiles].items()) l_setNamed.insert(l_strName);
    for (const fs::path& l_oP : f_OwnFiles(l_strFolder)) {
        const std::string l_strFile = l_oP.filename().string();
        const std::string l_strName = l_strFile.substr(0, l_strFile.find('.'));
        if (!l_setNamed.count(l_strName) || l_strFile == l_strName + save_file::g_pszTmp) fs::remove(l_oP, l_oEc);
    }
    return true;
}

}  // namespace toms
