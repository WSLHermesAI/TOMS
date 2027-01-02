#include "field_keys.h"    // toms::field: every data field by its constant
#include "save_names.h"
#include "save_slots.h"
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <vector>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

namespace toms {

const std::string& f_DefaultSaveDir() {
    // An override wins on every platform -- the host sets it before the first save is touched. Android
    // needs it: the app cannot write next to its own binary and there is no relative working directory,
    // so main_sdl.cpp points it at SDL_GetPrefPath(). Desktop and web are unaffected unless someone
    // deliberately sets TOMS_SAVE_DIR. A function-local static, so it is initialised on first use, i.e.
    // after the host has had a chance to set the variable.
    static const std::string l_strDir = [] {
        if (const char* l_pszE = std::getenv("TOMS_SAVE_DIR"); l_pszE && *l_pszE) return std::string(l_pszE);
#ifdef __EMSCRIPTEN__
        // Mounted by src/game/src/main_sdl.cpp's IDBFS block; falls back to the plain (session-only)
        // MEMFS directory when IndexedDB is unavailable.
        return std::string("/save");
#else
        return std::string("save");
#endif
    }();
    return l_strDir;
}

bool f_EnsureSaveDir(const std::string& l_strSaveDir) {
    std::error_code l_oEc;
    if (std::filesystem::exists(l_strSaveDir, l_oEc)) return true;
    std::filesystem::create_directories(l_strSaveDir, l_oEc);
    if (l_oEc) { fprintf(stderr, "[save_slots] cannot create %s: %s\n", l_strSaveDir.c_str(), l_oEc.message().c_str()); return false; }
    return true;
}

void f_FlushSaveDir() {
#ifdef __EMSCRIPTEN__
    // Async: schedules an IndexedDB flush of the IDBFS mount. Safe to call after every write.
    EM_ASM({ if (typeof Module !== 'undefined' && Module.__tomsSyncfs) Module.__tomsSyncfs(false); });
#endif
}

std::string f_SlotFolder(const std::string& l_strSaveDir, int l_iSlot) {
    return l_strSaveDir + "/" + save_file::g_pszFolder + std::to_string(l_iSlot);
}

std::string f_NowStamp() {
    std::time_t l_i64T = std::time(nullptr);
    std::tm l_oTmv{};
#ifdef _WIN32
    localtime_s(&l_oTmv, &l_i64T);
#else
    localtime_r(&l_i64T, &l_oTmv);
#endif
    char l_pszBuf[32];
    std::strftime(l_pszBuf, sizeof(l_pszBuf), "%Y-%m-%d %H:%M:%S", &l_oTmv);
    return std::string(l_pszBuf);
}

bool f_SlotExists(const std::string& l_strSaveDir, int l_iSlot) {   // a damaged one too: its files are there
    const sStoredSave l_oS = f_ReadSaveFolder(f_SlotFolder(l_strSaveDir, l_iSlot));
    return l_oS.m_bFound || l_oS.m_bDamaged;
}

bool f_DeleteSlot(const std::string& l_strSaveDir, int l_iSlot) {
    const bool l_bOk = f_DeleteSaveFolder(f_SlotFolder(l_strSaveDir, l_iSlot));
    f_FlushSaveDir();
    return l_bOk;
}

// The one-file saves from before the folders ("slot1.json", its .bak and .tmp), and folders of an older format
static std::vector<std::string> f_OldFiles(const std::string& l_strSaveDir, int l_iSlot) {
    std::vector<std::string> l_vOut;
    std::error_code l_oEc;
    const std::string l_strFile = f_SlotFolder(l_strSaveDir, l_iSlot) + save_file::g_pszExt;
    for (const std::string& l_strP : {l_strFile, f_BackupPath(l_strFile), l_strFile + ".tmp"})   // name-ok
        if (std::filesystem::is_regular_file(l_strP, l_oEc)) l_vOut.push_back(l_strP);
    return l_vOut;
}

bool f_HasOldSaves(const std::string& l_strSaveDir, int l_iSlotCount) {
    for (int l_iI = 1; l_iI <= l_iSlotCount; l_iI++)
        if (!f_OldFiles(l_strSaveDir, l_iI).empty() || f_ReadSaveFolder(f_SlotFolder(l_strSaveDir, l_iI)).m_bOld) return true;
    return false;
}

void f_DeleteOldSaves(const std::string& l_strSaveDir, int l_iSlotCount) {
    std::error_code l_oEc;
    for (int l_iI = 1; l_iI <= l_iSlotCount; l_iI++) {
        for (const std::string& l_strP : f_OldFiles(l_strSaveDir, l_iI)) std::filesystem::remove(l_strP, l_oEc);
        const std::string l_strFolder = f_SlotFolder(l_strSaveDir, l_iI);
        if (f_ReadSaveFolder(l_strFolder).m_bOld) f_DeleteSaveFolder(l_strFolder);
    }
    f_FlushSaveDir();
}

bool f_SlotIsNewer(const std::string& l_strSaveDir, int l_iSlot) { return f_ReadSaveFolder(f_SlotFolder(l_strSaveDir, l_iSlot)).m_bNewer; }

bool f_WriteSlotSave(const std::string& l_strSaveDir, int l_iSlot,
                   const sMetaSaveData& l_oMeta, const sRunSaveData& l_oRun,
                   int l_iPlayTimeSec, const std::string& l_strSavedAt, const std::string& l_strStageName,
                   const sTowerOf& l_oTowerOf, cSaveStore* l_pStore) {
    if (l_iSlot <= 0) return false;
    f_EnsureSaveDir(l_strSaveDir);
    // A save from a newer version holds fields this build does not know: writing over it would lose them.
    const std::string l_strFolder = f_SlotFolder(l_strSaveDir, l_iSlot);
    if (f_SaveFolderIsNewer(l_strFolder)) {
        fprintf(stderr, "[save_slots] slot %d was saved by a newer version of the game; not overwriting it\n", l_iSlot);
        return false;
    }
    nlohmann::json l_jHeader;
    l_jHeader[toms::field::g_pszSavedAt] = l_strSavedAt.empty() ? f_NowStamp() : l_strSavedAt;
    l_jHeader[toms::field::g_pszPlayTimeSec] = l_iPlayTimeSec;
    l_jHeader[toms::field::g_pszStageName] = l_strStageName;
    cSaveStore l_oOnce;
    const bool l_bOk = (l_pStore ? *l_pStore : l_oOnce).f_Write(l_strFolder, l_jHeader, f_SplitSave(f_ToJson(l_oMeta), f_ToJson(l_oRun), l_oTowerOf));
    if (l_bOk) f_FlushSaveDir();
    return l_bOk;
}

bool f_ReadSlotSave(const std::string& l_strSaveDir, int l_iSlot,
                  sMetaSaveData& l_oMetaOut, sRunSaveData& l_oRunOut,
                  int* l_pPlayTimeSec, std::string* l_pSavedAt, sSlotLoadInfo* l_pInfo) {
    const sStoredSave l_oS = f_ReadSaveFolder(f_SlotFolder(l_strSaveDir, l_iSlot));
    if (!l_oS.m_bFound) return false;
    if (l_pInfo) { l_pInfo->m_bFromBackup = l_oS.m_bFromBackup; l_pInfo->m_bNewer = l_oS.m_bNewer; }
    nlohmann::json l_jMeta, l_jRun;
    f_JoinSave(l_oS.m_mapParts, l_jMeta, l_jRun);
    l_oMetaOut = f_MetaFromJson(l_jMeta);
    l_oRunOut  = f_RunFromJson(l_jRun);
    if (l_pPlayTimeSec) *l_pPlayTimeSec = l_oS.m_jIndex.value(toms::field::g_pszPlayTimeSec, 0);
    if (l_pSavedAt) *l_pSavedAt = l_oS.m_jIndex.value(toms::field::g_pszSavedAt, std::string());
    return true;
}

bool f_ReadSaveFile(const std::string& l_strPath, sMetaSaveData& l_oMetaOut, sRunSaveData& l_oRunOut, int* l_pPlayTimeSec) {
    nlohmann::json l_jJ = f_ReadJsonFileSafe(l_strPath);
    if (!l_jJ.is_object()) return false;
    l_oMetaOut = f_MetaFromJson(l_jJ.value(toms::field::g_pszMeta, nlohmann::json::object()));
    l_oRunOut  = f_RunFromJson(l_jJ.value(toms::field::g_pszRun, nlohmann::json::object()));
    if (l_pPlayTimeSec) *l_pPlayTimeSec = l_jJ.value(toms::field::g_pszPlayTimeSec, 0);
    return true;
}

sSlotSummary f_SummarizeSlot(const std::string& l_strSaveDir, int l_iSlot, int /*maxSlot*/) { return f_SummaryOf(f_ReadSaveFolder(f_SlotFolder(l_strSaveDir, l_iSlot)), l_iSlot); }

sSlotSummary f_SummaryOf(const sStoredSave& l_oSaved, int l_iSlot) {
    sSlotSummary l_oS;
    l_oS.m_iSlot = l_iSlot;
    // files that are there but unreadable are "damaged", never "empty" (an empty slot is offered for a new game, which
    // would write over what might still be recovered by hand)
    l_oS.m_bDamaged = l_oSaved.m_bDamaged;
    if (!l_oSaved.m_bFound) return l_oS;
    l_oS.m_bExists = true;
    l_oS.m_bFromBackup = l_oSaved.m_bFromBackup;
    l_oS.m_bNewer = l_oSaved.m_bNewer;
    l_oS.m_strSavedAt = l_oSaved.m_jIndex.value(toms::field::g_pszSavedAt, std::string());
    l_oS.m_iPlayTimeSec = l_oSaved.m_jIndex.value(toms::field::g_pszPlayTimeSec, 0);
    l_oS.m_strStageName = l_oSaved.m_jIndex.value(toms::field::g_pszStageName, std::string());
    const nlohmann::json& l_jRun = l_oSaved.m_mapParts.at(save_file::g_pszHero);
    l_oS.m_strStageId = l_jRun.value(toms::field::g_pszCurrentStageId, std::string());
    if (l_jRun.contains(toms::field::g_pszPlayer) && l_jRun[toms::field::g_pszPlayer].is_object()) {
        const auto& l_jP = l_jRun[toms::field::g_pszPlayer];
        l_oS.m_iLv = l_jP.value(toms::field::g_pszLv, 1);
        l_oS.m_iHp = l_jP.value(toms::field::g_pszHp, 0);
        l_oS.m_iMaxhp = l_jP.value(toms::field::g_pszMaxhp, 0);
        l_oS.m_iAtk = l_jP.value(toms::field::g_pszAtk, 0);
        l_oS.m_iDef = l_jP.value(toms::field::g_pszDef, 0);
        l_oS.m_iGold = l_jP.value(toms::field::g_pszGold, 0);
    }
    return l_oS;
}

int f_FirstEmptySlot(const std::string& l_strSaveDir, int l_iSlotCount) {
    for (int l_iI = 1; l_iI <= l_iSlotCount; l_iI++)
        if (!f_SlotExists(l_strSaveDir, l_iI)) return l_iI;
    return -1;
}

int f_NewestSlot(const std::string& l_strSaveDir, int l_iSlotCount) {
    int l_iBest = -1;
    std::string l_strBestStamp;
    for (int l_iI = 1; l_iI <= l_iSlotCount; l_iI++) {
        const sStoredSave l_oS = f_ReadSaveFolder(f_SlotFolder(l_strSaveDir, l_iI));
        if (!l_oS.m_bFound) continue;
        const std::string l_strStamp = l_oS.m_jIndex.value(toms::field::g_pszSavedAt, std::string());
        // Timestamps are fixed-width "YYYY-MM-DD HH:MM:SS", so a string compare is chronological.
        if (l_iBest == -1 || l_strStamp > l_strBestStamp) { l_iBest = l_iI; l_strBestStamp = l_strStamp; }
    }
    return l_iBest;
}

} // namespace toms
