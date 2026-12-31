// downloads.cpp -- see downloads.h (docs/engine/26_WEB_DOWNLOAD_ON_DEMAND.md §4).
#include "downloads.h"

#include "md5.h"
#include "resource.h"
#include "vfs.h"

#include <json.hpp>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <system_error>

#if defined(__EMSCRIPTEN__)
#  include <emscripten.h>
#  include <emscripten/fetch.h>
#  include <cstring>
#endif

namespace toms::dl {

namespace {

// files.json's fields (tools/web/file_plan.py writes them)
constexpr const char g_pszVersion[] = "version";
constexpr const char g_pszFiles[] = "files";
constexpr const char g_pszNeeds[] = "needs";
constexpr const char g_pszMd5[] = "md5";
constexpr const char g_pszBytes[] = "bytes";
constexpr const char g_pszVariants[] = "variants";
constexpr const char g_pszWebp[] = "webp";   // the "variants" keys end with what the device reads: "small.webp", "small.astc"
constexpr const char g_pszAstc[] = "astc";
constexpr const char g_pszIndexFile[] = "index.json";   // the cache's own list: path -> md5

constexpr int g_iMaxInFlight = 4;   // files on their way at once
constexpr int g_iMaxTries = 3;      // then the player is asked (Retry / Back to title)

cDownloads* g_pCurrent = nullptr;

bool f_VfsAllowHook(const std::string& l_strPath) {
    cDownloads* l_pD = g_pCurrent;
    return !l_pD || l_pD->f_Allow(l_strPath);
}

bool f_VfsRedirectHook(const std::string& l_strPath, std::string& l_strOut) {
    cDownloads* l_pD = g_pCurrent;
    return l_pD && l_pD->f_Redirect(l_strPath, l_strOut);
}

// Read and write without vfs.h (its hook would ask f_Allow about the cache's own files).
bool f_ReadRaw(const std::string& l_strPath, std::string& l_strOut) {
    std::ifstream l_oF(toms::f_VfsPath(l_strPath), std::ios::binary);
    if (!l_oF) return false;
    l_strOut.assign(std::istreambuf_iterator<char>(l_oF), std::istreambuf_iterator<char>());
    return true;
}

bool f_WriteRaw(const std::string& l_strPath, const std::string& l_strBytes) {
    std::error_code l_oEc;
    std::filesystem::create_directories(toms::f_VfsPath(l_strPath).parent_path(), l_oEc);
    FILE* l_pF = nullptr;
#if defined(_WIN32)
    if (_wfopen_s(&l_pF, toms::f_VfsPath(l_strPath).c_str(), L"wb") != 0) l_pF = nullptr;
#else
    l_pF = std::fopen(l_strPath.c_str(), "wb");
#endif
    if (!l_pF) return false;
    const size_t l_nW = l_strBytes.empty() ? 0 : std::fwrite(l_strBytes.data(), 1, l_strBytes.size(), l_pF);
    std::fclose(l_pF);
    return l_nW == l_strBytes.size();
}

std::string f_Join(const std::string& l_strDir, const std::string& l_strRel) {
    if (l_strDir.empty()) return l_strRel;
    return l_strDir.back() == '/' ? l_strDir + l_strRel : l_strDir + "/" + l_strRel;
}

}  // namespace

cDownloads* f_Current() { return g_pCurrent; }

// ---- FileList ----

bool sFileList::f_Parse(const std::string& l_strJson, std::string* l_pError) {
    nlohmann::json l_jJ = nlohmann::json::parse(l_strJson, nullptr, false);
    if (!l_jJ.is_object()) { if (l_pError) *l_pError = "not a JSON object"; return false; }
    m_iVersion = l_jJ.value(g_pszVersion, 0);
    m_mapFiles.clear();
    m_mapNeeds.clear();
    const nlohmann::json l_jFiles = l_jJ.value(g_pszFiles, nlohmann::json::object());   // (kept: items() of a temporary dangles)
    const nlohmann::json l_jNeeds = l_jJ.value(g_pszNeeds, nlohmann::json::object());
    const nlohmann::json l_jVariants = l_jJ.value(g_pszVariants, nlohmann::json::object());
    m_mapVariants.clear();
    for (const auto& [l_strVariant, l_jMap] : l_jVariants.items())
        if (l_jMap.is_object())
            for (const auto& [l_strFrom, l_jTo] : l_jMap.items())
                if (l_jTo.is_string()) m_mapVariants[l_strVariant][l_strFrom] = l_jTo.get<std::string>();
    for (const auto& [l_strRel, l_jE] : l_jFiles.items()) {
        if (!l_jE.is_object()) continue;
        sFileEntry l_oE;
        l_oE.m_strMd5 = l_jE.value(g_pszMd5, std::string());
        l_oE.m_u64Bytes = l_jE.value(g_pszBytes, (uint64_t)0);
        m_mapFiles[l_strRel] = l_oE;
    }
    for (const auto& [l_strPart, l_jL] : l_jNeeds.items()) {
        std::vector<std::string>& l_vOut = m_mapNeeds[l_strPart];
        if (l_jL.is_array())
            for (const auto& l_jF : l_jL) if (l_jF.is_string()) l_vOut.push_back(l_jF.get<std::string>());
    }
    return true;
}

const sFileEntry* sFileList::f_Find(const std::string& l_strRel) const {
    const auto l_itIt = m_mapFiles.find(l_strRel);
    return l_itIt == m_mapFiles.end() ? nullptr : &l_itIt->second;
}

// ---- FolderSource ----

cFolderSource::cFolderSource(std::string l_strDir, int l_iMsPerFile, double l_dBytesPerSec)
    : m_strDir(std::move(l_strDir)), m_iMsPerFile(std::max(0, l_iMsPerFile)), m_dBytesPerSec(l_dBytesPerSec) {}

void cFolderSource::f_Fetch(const std::string& l_strRel, const sFileEntry& l_oE, ProgressFn l_fnProgress, DoneFn l_fnDone) {
    sJob l_oJ;
    l_oJ.m_strRel = l_strRel;
    l_oJ.m_u64Bytes = l_oE.m_u64Bytes;
    l_oJ.m_iTotalMs = std::max(1, m_iMsPerFile + (m_dBytesPerSec > 0 ? (int)(l_oE.m_u64Bytes * 1000.0 / m_dBytesPerSec) : 0));
    l_oJ.m_fnProgress = std::move(l_fnProgress);
    l_oJ.m_fnDone = std::move(l_fnDone);
    m_vJobs.push_back(std::move(l_oJ));
}

void cFolderSource::f_Update(int l_iDtMs) {
    std::vector<sJob> l_vJobs;
    l_vJobs.swap(m_vJobs);   // a callback may start another fetch
    std::vector<sJob> l_vKeep;
    std::vector<sJob> l_vDone;
    for (sJob& l_oJ : l_vJobs) {
        l_oJ.m_iMs += std::max(0, l_iDtMs);
        if (l_oJ.m_iMs < l_oJ.m_iTotalMs) {
            if (l_oJ.m_fnProgress) l_oJ.m_fnProgress((uint64_t)(l_oJ.m_u64Bytes * ((double)l_oJ.m_iMs / l_oJ.m_iTotalMs)));
            l_vKeep.push_back(std::move(l_oJ));
        } else {
            l_vDone.push_back(std::move(l_oJ));
        }
    }
    for (sJob& l_oJ : l_vKeep) m_vJobs.push_back(std::move(l_oJ));
    for (sJob& l_oJ : l_vDone) {
        std::string l_strBytes;
        const std::string l_strPath = f_Join(m_strDir, std::string("assets/") + l_oJ.m_strRel);
        if (f_ReadRaw(l_strPath, l_strBytes)) l_oJ.m_fnDone(true, std::move(l_strBytes), std::string());
        else l_oJ.m_fnDone(false, std::string(), "not on the server: " + l_strPath);
    }
}

// ---- WebSource ----

#if defined(__EMSCRIPTEN__)
namespace {
struct sWebCall {
    cSource::ProgressFn m_fnProgress;
    cSource::DoneFn m_fnDone;
};

std::string f_UrlPath(const std::string& l_strRel) {
    static const char* const l_pszHex = "0123456789ABCDEF";
    std::string l_strOut;
    for (unsigned char l_cC : l_strRel) {
        const bool l_bKeep = (l_cC >= 'a' && l_cC <= 'z') || (l_cC >= 'A' && l_cC <= 'Z') || (l_cC >= '0' && l_cC <= '9') ||
                             l_cC == '/' || l_cC == '-' || l_cC == '_' || l_cC == '.' || l_cC == '~';
        if (l_bKeep) { l_strOut += (char)l_cC; continue; }
        l_strOut += '%';
        l_strOut += l_pszHex[l_cC >> 4];
        l_strOut += l_pszHex[l_cC & 15];
    }
    return l_strOut;
}

void f_WebSuccess(emscripten_fetch_t* l_pF) {
    sWebCall* l_pC = (sWebCall*)l_pF->userData;
    if (l_pF->status == 200) l_pC->m_fnDone(true, std::string(l_pF->data, (size_t)l_pF->numBytes), std::string());
    else l_pC->m_fnDone(false, std::string(), "HTTP " + std::to_string(l_pF->status));
    delete l_pC;
    emscripten_fetch_close(l_pF);
}

void f_WebError(emscripten_fetch_t* l_pF) {
    sWebCall* l_pC = (sWebCall*)l_pF->userData;
    l_pC->m_fnDone(false, std::string(), l_pF->status ? "HTTP " + std::to_string(l_pF->status) : std::string("no connection"));
    delete l_pC;
    emscripten_fetch_close(l_pF);
}

void f_WebProgress(emscripten_fetch_t* l_pF) {
    sWebCall* l_pC = (sWebCall*)l_pF->userData;
    if (l_pC->m_fnProgress) l_pC->m_fnProgress((uint64_t)(l_pF->dataOffset + l_pF->numBytes));
}
}  // namespace

void cWebSource::f_Fetch(const std::string& l_strRel, const sFileEntry& l_oE, ProgressFn l_fnProgress, DoneFn l_fnDone) {
    emscripten_fetch_attr_t l_oA;
    emscripten_fetch_attr_init(&l_oA);
    std::strcpy(l_oA.requestMethod, "GET");
    l_oA.attributes = EMSCRIPTEN_FETCH_LOAD_TO_MEMORY;
    l_oA.userData = new sWebCall{std::move(l_fnProgress), std::move(l_fnDone)};
    l_oA.onsuccess = f_WebSuccess;
    l_oA.onerror = f_WebError;
    l_oA.onprogress = f_WebProgress;
    const std::string l_strUrl = m_strBase + "assets/" + f_UrlPath(l_strRel) + "?h=" + l_oE.m_strMd5;
    emscripten_fetch(&l_oA, l_strUrl.c_str());
}
#endif

// ---- Downloads ----

cDownloads::cDownloads() : m_spAlive(std::make_shared<bool>(true)) {}

cDownloads::~cDownloads() { f_Stop(); }

void cDownloads::f_Start(sFileList l_oList, std::string l_strMediaRoot, std::string l_strCacheDir, std::unique_ptr<cSource> l_upSource,
                        bool l_bMaterialize) {
    m_oList = std::move(l_oList);
    m_strMediaRoot = res::cResourceManager::f_Normalize(l_strMediaRoot);
    while (m_strMediaRoot.size() > 1 && m_strMediaRoot.back() == '/') m_strMediaRoot.pop_back();
    m_strMediaKey = res::cResourceManager::f_Key(m_strMediaRoot);
    m_strCacheDir = std::move(l_strCacheDir);
    m_upSource = std::move(l_upSource);
    m_bMaterialize = l_bMaterialize;
    m_bActive = true;
    m_bReady = false;
    g_pCurrent = this;
    toms::g_pfnVfsAllow = &f_VfsAllowHook;
    toms::g_pfnVfsRedirect = &f_VfsRedirectHook;
    std::fprintf(stderr, "[download] %zu files on the server (list version %d), media at %s\n", m_oList.m_mapFiles.size(),
                 m_oList.m_iVersion, m_strMediaRoot.c_str());
}

void cDownloads::f_Stop() {
    if (g_pCurrent == this) {
        g_pCurrent = nullptr;
        toms::g_pfnVfsAllow = nullptr;
        toms::g_pfnVfsRedirect = nullptr;
    }
    m_bActive = false;
    m_spAlive = std::make_shared<bool>(true);   // callbacks still on their way find theirs gone
}

std::string cDownloads::f_VariantFor(const std::string& l_strQuality) const {
    for (const char* l_pszDevice : {g_pszAstc, g_pszWebp}) {
        if (l_pszDevice == g_pszAstc && !m_bAstc) continue;
        const std::string l_strName = l_strQuality + "." + l_pszDevice;
        if (m_oList.m_mapVariants.count(l_strName)) return l_strName;
    }
    return std::string();
}

void cDownloads::f_SetQuality(const std::string& l_strQuality, bool l_bAstc) {
    m_bAstc = l_bAstc;
    m_strVariant = f_VariantFor(l_strQuality);
    std::fprintf(stderr, "[download] quality %s, this device %s ASTC: %s\n", l_strQuality.c_str(), l_bAstc ? "reads" : "does not read",
                 m_strVariant.empty() ? "the listed files" : m_strVariant.c_str());
    std::lock_guard<std::mutex> l_oLock(m_oMutex);
    for (const std::string& l_strR : m_vQueue)
        if (const sFileEntry* l_pE = m_oList.f_Find(l_strR)) { m_iBatchFiles--; m_u64BatchBytes -= l_pE->m_u64Bytes; }
    m_vQueue.clear();
}

int cDownloads::f_OtherQualityFiles() const {
    const auto l_itV = m_oList.m_mapVariants.find(m_strVariant);
    std::set<std::string> l_setMine;
    if (l_itV != m_oList.m_mapVariants.end())
        for (const auto& [l_strRel, l_strCopy] : l_itV->second) l_setMine.insert(l_strCopy);
    std::set<std::string> l_setOther;
    std::lock_guard<std::mutex> l_oLock(m_oMutex);
    const auto l_fnCount = [&](const std::string& l_strR) {
        if (!l_setMine.count(l_strR) && (m_setHave.count(l_strR) || m_mapPending.count(l_strR))) l_setOther.insert(l_strR);
    };
    if (l_itV != m_oList.m_mapVariants.end())
        for (const auto& [l_strRel, l_strCopy] : l_itV->second) l_fnCount(l_strRel);
    for (const auto& [l_strName, l_mapCopies] : m_oList.m_mapVariants)
        if (l_strName != m_strVariant)
            for (const auto& [l_strRel, l_strCopy] : l_mapCopies) l_fnCount(l_strCopy);
    return (int)l_setOther.size();
}

std::string cDownloads::f_Variant(const std::string& l_strRel) const {
    if (m_strVariant.empty()) return l_strRel;
    const auto l_itF = m_oList.m_mapVariants.find(m_strVariant);
    if (l_itF == m_oList.m_mapVariants.end()) return l_strRel;
    const auto l_itP = l_itF->second.find(l_strRel);
    return l_itP == l_itF->second.end() ? l_strRel : l_itP->second;
}

bool cDownloads::f_Redirect(const std::string& l_strPath, std::string& l_strOut) const {
    if (!m_bActive || m_strVariant.empty()) return false;
    const std::string l_strRel = f_RelOf(l_strPath);   // (the chosen quality's copy already)
    if (l_strRel.empty() || !m_oList.f_Find(l_strRel)) return false;
    const std::string l_strPlain = res::cResourceManager::f_Normalize(l_strPath);
    if (res::cResourceManager::f_Key(f_Join(m_strMediaRoot, l_strRel)) == res::cResourceManager::f_Key(l_strPlain)) return false;   // the file itself
    // the copy: under the media root (the web), or in the cache when nothing is written there (the stream test)
    l_strOut = (m_bMaterialize || m_strCacheDir.empty()) ? f_Join(m_strMediaRoot, l_strRel) : f_Join(m_strCacheDir, l_strRel);
    return true;
}

void cDownloads::f_LoadCache() {
    if (m_strCacheDir.empty()) { m_bReady = true; return; }
    std::string l_strIndex;
    nlohmann::json l_jIndex = f_ReadRaw(f_Join(m_strCacheDir, g_pszIndexFile), l_strIndex)
                                  ? nlohmann::json::parse(l_strIndex, nullptr, false) : nlohmann::json::object();
    if (!l_jIndex.is_object()) l_jIndex = nlohmann::json::object();
    int l_iKept = 0, l_iDropped = 0;
    {
        std::lock_guard<std::mutex> l_oLock(m_oMutex);
        for (const auto& [l_strRel, l_jMd5] : l_jIndex.items()) {
            const sFileEntry* l_pE = m_oList.f_Find(l_strRel);
            const std::string l_strPath = f_Join(m_strCacheDir, l_strRel);
            std::error_code l_oEc;
            const uintmax_t l_uSize = std::filesystem::file_size(toms::f_VfsPath(l_strPath), l_oEc);
            if (l_pE && l_jMd5.is_string() && l_jMd5.get<std::string>() == l_pE->m_strMd5 && !l_oEc && l_uSize == l_pE->m_u64Bytes) {
                m_setHave.insert(l_strRel);
                l_iKept++;
                if (m_bMaterialize) {   // at its own path under the media root: a link to the kept copy (no second copy in memory)
                    const std::string l_strAt = f_Join(m_strMediaRoot, l_strRel);
                    std::filesystem::create_directories(toms::f_VfsPath(l_strAt).parent_path(), l_oEc);
                    std::filesystem::remove(toms::f_VfsPath(l_strAt), l_oEc);
                    std::filesystem::create_symlink(toms::f_VfsPath(l_strPath), toms::f_VfsPath(l_strAt), l_oEc);
                    if (l_oEc) std::filesystem::copy_file(toms::f_VfsPath(l_strPath), toms::f_VfsPath(l_strAt), l_oEc);
                }
            } else {   // changed in this release, or no longer listed: gone from the cache
                std::filesystem::remove(toms::f_VfsPath(l_strPath), l_oEc);
                l_iDropped++;
            }
        }
    }
    {   // asked for before the cache was read, and here: not part of what is downloaded now
        std::lock_guard<std::mutex> l_oLock(m_oMutex);
        std::vector<std::string> l_vStill;
        for (const std::string& l_strR : m_vQueue) {
            if (!m_setHave.count(l_strR)) { l_vStill.push_back(l_strR); continue; }
            m_iBatchFiles--;
            if (const sFileEntry* l_pE = m_oList.f_Find(l_strR)) m_u64BatchBytes -= l_pE->m_u64Bytes;
        }
        m_vQueue.swap(l_vStill);
    }
    m_bReady = true;
    if (l_iDropped) m_bDirty = true;
    std::fprintf(stderr, "[download] cache: %d files kept, %d dropped (changed or no longer listed)\n", l_iKept, l_iDropped);
}

std::vector<std::string> cDownloads::f_Need(const std::vector<std::string>& l_vParts) const {
    std::vector<std::string> l_vOut;
    std::set<std::string> l_setSeen;
    for (const std::string& l_strP : l_vParts) {
        const auto l_itIt = m_oList.m_mapNeeds.find(l_strP);
        if (l_itIt == m_oList.m_mapNeeds.end()) continue;
        for (const std::string& l_strF0 : l_itIt->second) {   // as the chosen quality has it
            const std::string l_strF = f_Variant(l_strF0);
            if (l_setSeen.insert(l_strF).second) l_vOut.push_back(l_strF);
        }
    }
    return l_vOut;
}

std::vector<std::string> cDownloads::f_Missing(const std::vector<std::string>& l_vRels) const {
    std::vector<std::string> l_vOut;
    std::lock_guard<std::mutex> l_oLock(m_oMutex);
    for (const std::string& l_strR : l_vRels)
        if (m_oList.f_Find(l_strR) && (!m_bReady || !m_setHave.count(l_strR))) l_vOut.push_back(l_strR);
    return l_vOut;
}

bool cDownloads::f_Has(const std::string& l_strRel) const {
    std::lock_guard<std::mutex> l_oLock(m_oMutex);
    return !m_oList.f_Find(l_strRel) || (m_bReady && m_setHave.count(l_strRel));
}

void cDownloads::f_RequestLocked(const std::string& l_strRel) {
    const sFileEntry* l_pE = m_oList.f_Find(l_strRel);
    if (!l_pE || m_setHave.count(l_strRel) || m_mapPending.count(l_strRel) || m_setFailed.count(l_strRel)) return;
    if (std::find(m_vQueue.begin(), m_vQueue.end(), l_strRel) != m_vQueue.end()) return;
    m_vQueue.push_back(l_strRel);
    m_iBatchFiles++;
    m_u64BatchBytes += l_pE->m_u64Bytes;
}

void cDownloads::f_Request(const std::vector<std::string>& l_vRels) {
    std::lock_guard<std::mutex> l_oLock(m_oMutex);
    for (const std::string& l_strR : l_vRels) f_RequestLocked(l_strR);
}

void cDownloads::f_RequestNow(const std::vector<std::string>& l_vRels) {
    std::lock_guard<std::mutex> l_oLock(m_oMutex);
    for (const std::string& l_strR : l_vRels) {
        f_RequestLocked(l_strR);
        if (!m_setHave.count(l_strR)) m_setNow.insert(l_strR);
    }
}

sProgress cDownloads::f_ProgressOf(const std::vector<std::string>& l_vRels) const {
    std::lock_guard<std::mutex> l_oLock(m_oMutex);
    sProgress l_oP;
    for (const std::string& l_strR : l_vRels) {
        const sFileEntry* l_pE = m_oList.f_Find(l_strR);
        if (!l_pE) continue;
        l_oP.m_iFiles++;
        l_oP.m_u64Bytes += l_pE->m_u64Bytes;
        if (m_bReady && m_setHave.count(l_strR)) { l_oP.m_iFilesDone++; l_oP.m_u64BytesDone += l_pE->m_u64Bytes; continue; }
        const auto l_itP = m_mapPending.find(l_strR);
        if (l_itP != m_mapPending.end()) l_oP.m_u64BytesDone += std::min(l_itP->second.m_u64Got, l_pE->m_u64Bytes);
        if (m_setFailed.count(l_strR)) { l_oP.m_bFailed = true; l_oP.m_strFailedFile = l_strR; l_oP.m_strError = m_strFailedError; }
    }
    return l_oP;
}

bool cDownloads::f_Busy() const {
    std::lock_guard<std::mutex> l_oLock(m_oMutex);
    return !m_vQueue.empty() || !m_mapPending.empty();
}

sProgress cDownloads::f_Progress() const {
    std::lock_guard<std::mutex> l_oLock(m_oMutex);
    sProgress l_oP;
    l_oP.m_iFiles = m_iBatchFiles;
    l_oP.m_iFilesDone = m_iBatchDone;
    l_oP.m_u64Bytes = m_u64BatchBytes;
    l_oP.m_u64BytesDone = m_u64BatchDoneBytes;
    uint64_t l_u64Newest = 0;
    for (const auto& [l_strRel, l_oP2] : m_mapPending) {
        if (!l_oP2.m_bInFlight) continue;
        l_oP.m_u64BytesDone += l_oP2.m_u64Got;
        if (l_oP2.m_u64Serial >= l_u64Newest) {
            l_u64Newest = l_oP2.m_u64Serial;
            l_oP.m_strCurrent = l_strRel;
            const sFileEntry* l_pE = m_oList.f_Find(l_strRel);
            l_oP.m_u64CurrentBytes = l_pE ? l_pE->m_u64Bytes : 0;
        }
    }
    l_oP.m_u64BytesDone = std::min(l_oP.m_u64BytesDone, l_oP.m_u64Bytes);
    l_oP.m_bFailed = !m_setFailed.empty();
    if (l_oP.m_bFailed) { l_oP.m_strFailedFile = *m_setFailed.begin(); l_oP.m_strError = m_strFailedError; }
    return l_oP;
}

void cDownloads::f_Retry() {
    std::lock_guard<std::mutex> l_oLock(m_oMutex);
    for (const std::string& l_strR : m_setFailed) m_vQueue.push_back(l_strR);   // still counted in this batch
    m_setFailed.clear();
    m_strFailedError.clear();
}

void cDownloads::f_StartFetch(const std::string& l_strRel) {
    const sFileEntry* l_pE = m_oList.f_Find(l_strRel);
    if (!l_pE || !m_upSource) return;
    {
        std::lock_guard<std::mutex> l_oLock(m_oMutex);
        sPending& l_oP = m_mapPending[l_strRel];   // (a retry keeps its count of tries)
        l_oP.m_bInFlight = true;
        l_oP.m_u64Got = 0;
        l_oP.m_u64Serial = ++m_u64Serial;
    }
    std::weak_ptr<bool> l_wpAlive = m_spAlive;
    const sFileEntry l_oE = *l_pE;
    m_upSource->f_Fetch(l_strRel, l_oE,
        [this, l_wpAlive, l_strRel](uint64_t l_u64Got) {
            if (l_wpAlive.expired()) return;
            std::lock_guard<std::mutex> l_oLock(m_oMutex);
            const auto l_itIt = m_mapPending.find(l_strRel);
            if (l_itIt != m_mapPending.end()) l_itIt->second.m_u64Got = l_u64Got;
        },
        [this, l_wpAlive, l_strRel, l_oE](bool l_bOk, std::string l_strBytes, std::string l_strError) {
            if (l_wpAlive.expired()) return;
            if (l_bOk && l_strBytes.size() != l_oE.m_u64Bytes) {
                l_bOk = false;
                l_strError = "size " + std::to_string(l_strBytes.size()) + ", the list says " + std::to_string(l_oE.m_u64Bytes);
            } else if (l_bOk && f_Md5Hex(l_strBytes) != l_oE.m_strMd5) {
                l_bOk = false;
                l_strError = "md5 differs from the list";
            }
            if (l_bOk) { f_Arrived(l_strRel, l_strBytes); return; }
            std::lock_guard<std::mutex> l_oLock(m_oMutex);
            sPending& l_oP = m_mapPending[l_strRel];
            l_oP.m_bInFlight = false;
            l_oP.m_u64Got = 0;
            if (++l_oP.m_iTries < g_iMaxTries) {
                l_oP.m_iWaitMs = 1000 << (l_oP.m_iTries - 1);   // 1 s, then 2 s
                std::fprintf(stderr, "[download] %s: %s (try %d of %d)\n", l_strRel.c_str(), l_strError.c_str(), l_oP.m_iTries, g_iMaxTries);
            } else {
                m_mapPending.erase(l_strRel);
                m_setFailed.insert(l_strRel);
                m_strFailedError = l_strError;
                std::fprintf(stderr, "[download] %s failed: %s\n", l_strRel.c_str(), l_strError.c_str());
            }
        });
}

void cDownloads::f_Arrived(const std::string& l_strRel, const std::string& l_strBytes) {
    bool l_bWritten = true;
    if (m_bMaterialize) {
        std::error_code l_oEc;
        const std::string l_strAt = f_Join(m_strMediaRoot, l_strRel);
        if (!m_strCacheDir.empty()) {
            const std::string l_strKept = f_Join(m_strCacheDir, l_strRel);
            l_bWritten = f_WriteRaw(l_strKept, l_strBytes);
            std::filesystem::create_directories(toms::f_VfsPath(l_strAt).parent_path(), l_oEc);
            std::filesystem::remove(toms::f_VfsPath(l_strAt), l_oEc);
            if (l_bWritten) std::filesystem::create_symlink(toms::f_VfsPath(l_strKept), toms::f_VfsPath(l_strAt), l_oEc);
            if (!l_bWritten || l_oEc) l_bWritten = f_WriteRaw(l_strAt, l_strBytes);   // no cache to link to: the file itself
        } else {
            l_bWritten = f_WriteRaw(l_strAt, l_strBytes);
        }
    } else if (!m_strCacheDir.empty()) {   // the stream test: the media root is the repo's; the copy is kept aside
        l_bWritten = f_WriteRaw(f_Join(m_strCacheDir, l_strRel), l_strBytes);
    }
    std::lock_guard<std::mutex> l_oLock(m_oMutex);
    const sFileEntry* l_pE = m_oList.f_Find(l_strRel);
    m_mapPending.erase(l_strRel);
    if (!l_bWritten) {
        m_setFailed.insert(l_strRel);
        m_strFailedError = "cannot write it (no room?)";
        return;
    }
    m_setHave.insert(l_strRel);
    m_setNow.erase(l_strRel);
    m_iArrived++;
    m_iBatchDone++;
    m_u64BatchDoneBytes += l_pE ? l_pE->m_u64Bytes : 0;
    m_bDirty = true;
}

void cDownloads::f_SaveIndex() const {
    if (m_strCacheDir.empty()) return;
    nlohmann::json l_jIndex = nlohmann::json::object();
    {
        std::lock_guard<std::mutex> l_oLock(m_oMutex);
        for (const std::string& l_strR : m_setHave)
            if (const sFileEntry* l_pE = m_oList.f_Find(l_strR)) l_jIndex[l_strR] = l_pE->m_strMd5;
    }
    f_WriteRaw(f_Join(m_strCacheDir, g_pszIndexFile), l_jIndex.dump());
}

void cDownloads::f_Update(int l_iDtMs) {
    if (!m_bActive) return;
    if (m_upSource) m_upSource->f_Update(l_iDtMs);
    if (!m_bReady || (m_bHeld && m_setNow.empty())) return;
    std::vector<std::string> l_vStart;
    {
        std::lock_guard<std::mutex> l_oLock(m_oMutex);
        int l_iInFlight = 0;
        for (auto& [l_strRel, l_oP] : m_mapPending) {
            if (l_oP.m_bInFlight) { l_iInFlight++; continue; }
            if ((l_oP.m_iWaitMs -= std::max(0, l_iDtMs)) <= 0) { l_vStart.push_back(l_strRel); l_iInFlight++; }   // a retry
        }
        while (l_iInFlight < g_iMaxInFlight) {
            const auto l_itNext = m_bHeld ? std::find_if(m_vQueue.begin(), m_vQueue.end(), [this](const std::string& l_strQ) { return m_setNow.count(l_strQ) > 0; }) : m_vQueue.begin();
            if (l_itNext == m_vQueue.end()) break;
            const std::string l_strR = *l_itNext;
            m_vQueue.erase(l_itNext);
            if (m_setHave.count(l_strR) || m_mapPending.count(l_strR)) continue;
            l_vStart.push_back(l_strR);
            m_mapPending[l_strR] = sPending{};
            l_iInFlight++;
        }
    }
    for (const std::string& l_strR : l_vStart) f_StartFetch(l_strR);
    bool l_bIdle, l_bSave;
    {
        std::lock_guard<std::mutex> l_oLock(m_oMutex);
        l_bIdle = m_vQueue.empty() && m_mapPending.empty();
        l_bSave = m_mapPending.empty() && (m_vQueue.empty() || m_bHeld);   // (held: what was asked for at once is here)
        if (l_bIdle && m_setFailed.empty()) { m_iBatchFiles = m_iBatchDone = 0; m_u64BatchBytes = m_u64BatchDoneBytes = 0; }
    }
    if (l_bSave && m_bDirty) {   // a batch done: the cache's index, and IndexedDB (main_sdl.cpp's Module.__tomsSyncfs)
        m_bDirty = false;
        f_SaveIndex();
#if defined(__EMSCRIPTEN__)
        EM_ASM({ if (typeof Module !== 'undefined' && Module.__tomsSyncfs) Module.__tomsSyncfs(false); });
#endif
    }
}

int cDownloads::f_TakeArrived() {
    std::lock_guard<std::mutex> l_oLock(m_oMutex);
    const int l_iN = m_iArrived;
    m_iArrived = 0;
    return l_iN;
}

std::vector<std::string> cDownloads::f_TakeUnlisted() {
    std::lock_guard<std::mutex> l_oLock(m_oMutex);
    std::vector<std::string> l_vOut;
    l_vOut.swap(m_vUnlisted);
    return l_vOut;
}

std::string cDownloads::f_RelOf(const std::string& l_strPath) const {
    const std::string l_strKey = res::cResourceManager::f_Key(l_strPath);
    if (m_strMediaKey.empty() || l_strKey.size() <= m_strMediaKey.size() + 1 || l_strKey.compare(0, m_strMediaKey.size(), m_strMediaKey) != 0 ||
        l_strKey[m_strMediaKey.size()] != '/')
        return std::string();
    const std::string l_strNorm = res::cResourceManager::f_Normalize(l_strPath);
    std::string l_strRel = l_strNorm.size() > m_strMediaRoot.size() + 1 ? l_strNorm.substr(m_strMediaRoot.size() + 1) : std::string();
    if (!l_strRel.empty() && !m_oList.f_Find(l_strRel)) {   // the .png of a page the server has as .webp (the web package)
        const std::string l_strTwin = toms::f_VfsWebpTwin(l_strRel);
        if (!l_strTwin.empty() && m_oList.f_Find(l_strTwin)) return f_Variant(l_strTwin);
    }
    return f_Variant(l_strRel);
}

bool cDownloads::f_Allow(const std::string& l_strPath) {
    if (!m_bActive) return true;
    const std::string l_strRel = f_RelOf(l_strPath);
    if (l_strRel.empty() || !m_oList.f_Find(l_strRel)) return true;   // not under the media root, or in the core
    std::lock_guard<std::mutex> l_oLock(m_oMutex);
    if (m_bReady && m_setHave.count(l_strRel)) return true;
    const bool l_bAsked = m_mapPending.count(l_strRel) || m_setFailed.count(l_strRel) ||
                          std::find(m_vQueue.begin(), m_vQueue.end(), l_strRel) != m_vQueue.end();
    if (!l_bAsked) {   // nothing asked for it: the file list does not have it under what is reading it
        m_vUnlisted.push_back(l_strRel);
        std::fprintf(stderr, "[download] %s was read before it was asked for: not in the file list's needs for this "
                             "(tools/web/file_plan.py; docs/engine/26 §4.4). Downloading it now.\n", l_strRel.c_str());
        f_RequestLocked(l_strRel);
    }
    return false;
}

}  // namespace toms::dl
